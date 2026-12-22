#!/usr/bin/env python3
"""Cross-check a change against the Mac binary's symbols and code.

Reads the added and edited lines of .h/.cpp files under src/ and include/ and compares every address
comment, declaration and function body they touch with config/BW1M119 (Creature Isle: BW1MCI119).

ERROR (exit 1):
  missing-slot   an added address comment (`// BW1W...`, `win1.41`) has no BW1M119 address, `null` or `inlined`
  bad-address    the Mac address is no symbol there, or a function comment points at data (or the reverse)
  name           the Mac symbol at that address has another class or function name
  signature      it has other parameters or const-ness
  false-null     `null`/`inlined`, but BW1M119 (BW1WCI comments: BW1MCI119) has the function or data, in the main
                 symbols.txt or any module's. Looked up by the declaration's class and name and by the name the
                 Windows symbols.txt has at that address, so a placeholder on one side does not hide it. An overload,
                 a template instance or a C function that only shares the name is told apart by its signature.
REVIEW (exit 0, or 1 with --strict):
  false-null     the same, where only the name agrees: another template instance, or parameters that do not fit
  unparsed       `null`/`inlined` on something this script cannot name: check it by hand
  moved          `null`/`inlined`, but a similarly named class or function on Mac is still unclaimed
  signature      a type this script cannot resolve, or `uint32_t`/`int32_t`/... where Mac has a `long`
  callees        functions the Mac body calls and ours does not name, and the reverse
  untouched      the same faults on lines of a touched file that the change did not edit: never fail; the first few
                 of the unit's own header are listed, the rest counted (-v lists all)
CHECKLIST        names Mac cannot confirm (`null` functions, new #defines): list them in the PR description

  python tools/decomp-workflow/mac-crosscheck.py                       # working tree vs merge-base(origin/main)
  python tools/decomp-workflow/mac-crosscheck.py --repo path/to/worktree --base origin/main
  python tools/decomp-workflow/mac-crosscheck.py --commit 39165fc3
  python tools/decomp-workflow/mac-crosscheck.py --range origin/main..my-branch
  python tools/decomp-workflow/mac-crosscheck.py --all --no-callees    # audit the whole tree

Symbols and the Mac binary always come from the checkout on disk (a linked worktree without orig/ uses the main
checkout's; without a Mac binary the callee check is skipped and says so); with --commit/--range the sources and
Windows symbols come from that revision. Virtual calls go through a vtable on Mac and are not named there, so an
unqualified call of any `virtual` name is never reported as absent.
"""

import argparse
import bisect
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
import importlib.util
from pathlib import Path
import re
import struct
import subprocess
import sys
import time

sys.dont_write_bytecode = True  # importing tools/mac-disasm.py leaves nothing in the checkout

REPO = Path(__file__).resolve().parents[2]
CPP = (".h", ".hpp", ".inl", ".cpp", ".c")
VENDORED = ("src/GameSpy/", "src/zlib/", "src/jpeg/", "src/mpg123/", "src/bink/", "src/IFC/")
WORDS = ("inlined", "purecall", "null")
MAC_OF = {"BW1WCI": "BW1MCI119"}  # every other Windows version pairs with BW1M119
MAC_BINARY = {"BW1M119": "orig/BW1M119/Black & White", "BW1MCI119": "orig/BW1MCI119/Creature Isle"}

COMMENT = re.compile(r"^\s*//\s*(?P<win>BW1W(?:\d{3}|CI)|win1\.\d+)\s+(?P<waddr>\S+)(?P<rest>.*)$")
MAC_SLOT = re.compile(r"\b(?P<ver>BW1M(?:CI)?\d{3})\s+(?P<addr>[0-9a-fA-F]{8}|inlined|purecall|null)\b(?:\s*\((?P<mod>[^)]+)\))?")


# ---------------------------------------------------------------- git

def git(repo, *args, ok=(0,)):
    result = subprocess.run(["git", "-c", "core.quotepath=off", *args], cwd=repo, capture_output=True)
    if result.returncode not in ok:
        sys.exit(f"git {' '.join(args)}: {result.stderr.decode(errors='replace').strip()}")
    return result.stdout.decode("utf-8", errors="replace")


def ours(path):
    return path.startswith(("src/", "include/")) and path.lower().endswith(CPP) and not path.startswith(VENDORED)


class Tree:
    """File contents at a revision, or in the working tree (rev None)."""

    def __init__(self, repo, rev):
        self.repo, self.rev, self.cache = repo, rev, {}

    def load(self, paths):
        paths = [p for p in dict.fromkeys(paths) if p not in self.cache]
        if not paths:
            return
        if self.rev is None:
            for path in paths:
                file = self.repo / path
                self.cache[path] = file.read_text(encoding="utf-8", errors="replace") if file.is_file() else ""
            return
        data = subprocess.run(["git", "cat-file", "--batch"], cwd=self.repo, capture_output=True, check=True,
                              input="".join(f"{self.rev}:{p}\n" for p in paths).encode()).stdout
        at = 0
        for path in paths:
            end = data.index(b"\n", at)
            head = data[at:end].split()
            at = end + 1
            if head[-1] == b"missing":
                self.cache[path] = ""
                continue
            size = int(head[-1])
            self.cache[path] = data[at:at + size].decode("utf-8", errors="replace").replace("\r\n", "\n")
            at += size + 1

    def text(self, path):
        self.load([path])
        return self.cache[path]

    def grep(self, *args, paths=("src", "include")):
        rev = [self.rev] if self.rev else ["--untracked"]
        cut = len(self.rev) + 1 if self.rev else 0
        if self.rev is None:
            args = (*rev, *args)
            rev = []
        out = git(self.repo, "grep", *args, *rev, "--", *paths, ok=(0, 1))
        return [line[cut:] if "-h" not in args else line for line in out.splitlines()]


def strip_line_comment(line):
    return re.sub(r"//.*", "", line).strip()


def changed_lines(repo, old, new):
    """{path: (added line numbers, {line after which code was deleted})}, {path: [added text]}"""
    # The prefixes are spelled out: diff.noprefix or diff.mnemonicPrefix in a user's config would hide every file.
    args = ["diff", "-U0", "-M", "--no-color", "--no-ext-diff", "--src-prefix=a/", "--dst-prefix=b/", old] + ([new] if new else [])
    touched, path, name, line, prev = {}, None, "", 0, 0
    for text in git(repo, *args, "--", "src", "include").split("\n"):
        if text.startswith("+++ "):
            name = text[4:].strip()
            path = name[2:] if name.startswith("b/") and ours(name[2:]) else None
            if path:
                touched[path] = (set(), set())
        elif text.startswith("diff --git "):
            path, name = None, text.rpartition(" b/")[2]
        elif text.startswith(("rename to ", "new mode ")):  # perhaps nothing else: seen, with no edited line
            if ours(name):
                touched[name] = (set(), set())
        elif path is None or text.startswith("--- "):
            continue
        elif text.startswith("@@"):
            m = re.match(r"@@ -\S+ \+(\d+)(?:,(\d+))? @@", text)
            line = int(m.group(1))
            prev = line if m.group(2) == "0" else line - 1
        elif text.startswith("+"):
            touched[path][0].add(line)
            line += 1
        elif text.startswith("-") and strip_line_comment(text[1:]):
            touched[path][1].add(prev)
    if new is None:
        for path in git(repo, "ls-files", "--others", "--exclude-standard", "--", "src", "include").splitlines():
            if ours(path):
                count = (repo / path).read_text(encoding="utf-8", errors="replace").count("\n") + 1
                touched[path] = (set(range(1, count + 1)), set())
    return touched


# ---------------------------------------------------------------- types

BUILTIN = {"void", "bool", "char", "short", "int", "long", "float", "double", "signed", "unsigned", "wchar_t", "__int64"}
TYPEDEFS = {
    "bool32_t": "int", "BOOL": "int", "INT": "int", "int32_t": "int", "UINT": "unsigned int", "uint32_t": "unsigned int",
    "int16_t": "short", "SHORT": "short", "uint16_t": "unsigned short", "WORD": "unsigned short",
    "int8_t": "signed char", "uint8_t": "unsigned char", "BYTE": "unsigned char", "UCHAR": "unsigned char",
    "DWORD": "unsigned long", "ULONG": "unsigned long", "COLORREF": "unsigned long", "LONG": "long",
    "HRESULT": "long", "LPARAM": "long", "WPARAM": "unsigned int", "size_t": "unsigned long", "time_t": "long",
    "char16_t": "wchar_t", "WCHAR": "wchar_t", "int64_t": "long long", "uint64_t": "unsigned long long",
    "CHAR": "char", "FLOAT": "float", "LPSTR": "char*", "LPCSTR": "char const*", "LPVOID": "void*", "HANDLE": "void*",
}
FIXED = re.compile(r"\bu?int32_t\b")
# Mac spellings of a type or class whose Windows name (RTTI, SDK, standard library) is settled and differs.
ALIASES = {"FixedObject": "Fixed", "LHReleasedOSFile": "LHOSFile", "basic_string": "string", "basic_istream": "istream",
           "basic_ostream": "ostream", "basic_fstream": "fstream", "basic_ifstream": "ifstream", "basic_ofstream": "ofstream"}
GAME_MODULES = (None, "LHCombined Release")  # the other fragments are Mac support code
# Modules that hold no code of the game: Apple samples, Metrowerks' runtime, the porting layer. A bare name there
# (DeleteDirectory, Encode) proves nothing without a matching signature or C linkage on both sides.
FOREIGN_MODULES = {"FindErrorLib1", "HMRuntimeMSL Release", "IndirectX 7 Release", "Macdoze Release", "MoreFiles Release", "RezLib",
                   "Sam's Utilities Release", "ZonicLib Release"}
CW_BASE = {"v": "void", "b": "bool", "c": "char", "s": "short", "i": "int", "l": "long", "x": "long long", "f": "float",
           "d": "double", "r": "long double", "w": "wchar_t", "e": "..."}
FNPTR = "<function>"
OPERATORS = {
    "()": "__cl", "[]": "__vc", "=": "__as", "==": "__eq", "!=": "__ne", "<": "__lt", ">": "__gt", "<=": "__le",
    ">=": "__ge", "+": "__pl", "-": "__mi", "*": "__ml", "/": "__dv", "%": "__md", "+=": "__apl", "-=": "__ami",
    "*=": "__amu", "/=": "__adv", "++": "__pp", "--": "__mm", "->": "__rf", "<<": "__ls", ">>": "__rs", "&": "__ad",
    "<<=": "__als", ">>=": "__ars", "%=": "__amd", "->*": "__rm", ",": "__cm", "|": "__or", "^": "__er", "&=": "__aad", "|=": "__aor", "!": "__nt", "~": "__co", "&&": "__aa", "||": "__oo",
    "new": "__nw", "delete": "__dl", "new[]": "__nwa", "delete[]": "__dla",
}


class Mangled(Exception):
    pass


class Demangler:
    """CodeWarrior mangling, as config/BW1M119 has it: name__[class][C]F<params>."""

    def __init__(self, text):
        self.s, self.i = text, 0

    def peek(self):
        return self.s[self.i] if self.i < len(self.s) else ""

    def name(self):
        m = re.compile(r"\d+").match(self.s, self.i)
        if not m:
            raise Mangled(self.s)
        start, size = m.end(), int(m.group())
        if start + size > len(self.s) or size == 0:
            raise Mangled(self.s)
        self.i = start + size
        return self.s[start:self.i]

    def scope(self):
        if self.peek() == "Q":
            count = self.s[self.i + 1:self.i + 2]
            if not count.isdigit():
                raise Mangled(self.s)
            self.i += 2
            return [self.name() for _ in range(int(count))]
        return [self.name()]

    def type(self):
        c = self.peek()
        self.i += 1
        if c in ("P", "R"):
            return self.type() + ("*" if c == "P" else "&")
        if c == "C":
            inner = self.type()
            return inner if inner.endswith(" const") else inner + " const"
        if c == "V":
            return self.type() + " volatile"
        if c in ("U", "S"):
            base = CW_BASE.get(self.peek())
            self.i += 1
            if base is None:
                raise Mangled(self.s)
            return ("unsigned " if c == "U" else "signed ") + base
        if c in CW_BASE:
            return CW_BASE[c]
        if c == "Q" or c.isdigit():
            self.i -= 1
            return "::".join(self.scope())
        if c == "A":
            m = re.compile(r"\d+_").match(self.s, self.i)
            if not m:
                raise Mangled(self.s)
            self.i = m.end()
            return self.type() + "[]"
        if c == "M":
            self.scope() if self.peek() in "Q0123456789" else None
            self.type()
            return FNPTR
        if c == "F":
            while self.peek() not in ("_", ""):
                self.type()
            if self.peek() == "_":
                self.i += 1
                self.type()
            return FNPTR
        raise Mangled(self.s)


class MacName:
    """A demangled symbol: scope tuple, name (`__ct`, `__dt` and operators as mangled), const, params or None."""

    __slots__ = ("raw", "scope", "name", "const", "params", "template")

    def __init__(self, raw):
        self.raw, self.scope, self.const, self.params = raw, (), False, None
        text = raw[1:] if raw.startswith(".") else raw
        self.name, self.template = text, False
        depth = 0
        for i in range(len(text) - 2):
            c = text[i]
            depth += (c == "<") - (c == ">")
            if depth or i == 0 or c != "_" or text[i + 1] != "_":
                continue
            parser = Demangler(text)
            parser.i = i + 2
            try:
                scope = parser.scope() if parser.peek() in tuple("Q0123456789") else []
                const = parser.peek() == "C"
                parser.i += const
                if parser.peek() == "S":  # static, on some data
                    parser.i += 1
                params = None
                if parser.peek() == "F":
                    parser.i += 1
                    params = []
                    while parser.peek():
                        params.append(parser.type())
                elif parser.peek() or not scope:
                    continue
            except Mangled:
                continue
            self.name, self.scope, self.const = text[:i], tuple(scope), const
            self.params = [] if params == ["void"] else params
            break
        self.template = "<" in self.name or any("<" in part for part in self.scope)
        self.name = base_name(self.name)

    def __str__(self):
        scope = "::".join(self.scope)
        plain = base_name(self.scope[-1]) if self.scope else ""
        name = {"__ct": plain, "__dt": "~" + plain}.get(self.name, self.name)
        name = next((f"operator {op}" if op[0].isalpha() else f"operator{op}" for op, mangled in OPERATORS.items() if mangled == self.name), name)
        params = "" if self.params is None else "(" + ", ".join(self.params) + ")"
        return (scope + "::" if scope else "") + name + params + (" const" if self.const else "")


def base_name(name):
    return name.split("<", 1)[0]


def same_scope(ours, mac):
    """Class names compared without template arguments; CodeWarrior sees some nested classes as Outer_Inner."""
    ours, mac = ([ALIASES.get(base_name(p), base_name(p)) for p in scope] for scope in (ours, mac))
    return ours == mac or re.sub("_+", "_", "_".join(ours)) == re.sub("_+", "_", "_".join(mac))


def type_name(name):
    name = re.sub(r"^(?:_+|tag)(?=[A-Z])", "", base_name(name))
    return ALIASES.get(name, name)


def template_args(name):
    """Comparable template arguments of a class name, ours (`Foo<Bar *>`) or Mac's (`Foo<P3Bar>`); None if unreadable."""
    at = name.find("<")
    if at < 0 or name.startswith(FNPTR):
        return None
    out = []
    for arg in split_args(name[at + 1:name.rindex(">")]):
        if not re.fullmatch(r"-?\w*", arg) or re.match(r"[PRCQUS]*\d+[A-Za-z_]", arg) or arg in CW_BASE:
            try:
                parser = Demangler(arg)
                kind = parser.type()
                if not parser.peek():
                    arg = kind
            except (Mangled, TypeError):
                pass
        arg = re.sub(r"^const(?=\w)|\bconst\b|\b(?:struct|class|enum)\b|const$", "", arg)
        inner = template_args(arg)
        arg = re.sub(r"\s", "", base_name(arg) if inner is not None else arg)
        base = re.match(r"[\w:]*", arg).group()
        base, tail = TYPEDEFS.get(base, base).replace(" ", "").replace("long", "int"), arg[len(base):]
        out.append(base + (f"<{','.join(inner)}>" if inner is not None else "") + tail)
    return out


TOKEN = re.compile(r"[A-Za-z_]\w*(?:\s*::\s*[A-Za-z_~]\w*)*|\.\.\.|[<>(),*&\[\]=]|\S")


def split_args(text):
    out, depth, start = [], 0, 0
    for i, c in enumerate(text):
        if c in "(<[{":
            depth += 1
        elif c in ")>]}":
            depth -= 1
        elif c == "," and depth == 0:
            out.append(text[start:i])
            start = i + 1
    out.append(text[start:])
    return [a.strip() for a in out if a.strip() and a.strip() != "void"]


def cpp_type(param):
    """Canonical type of a C++ parameter, spelled the way Demangler.type spells it."""
    param = re.sub(r"\[[^\]]*\]", "[]", param.split("=", 1)[0]).strip()
    if "(" in param:
        return FNPTR
    if param == "...":
        return param
    # Fold template arguments into the name they follow.
    folded, depth = "", 0
    for c in param:
        depth += c == "<"
        folded += "\0" if depth and c.isspace() else c
        depth -= c == ">"
    tokens = re.findall(r"(?:::\s*)?[A-Za-z_]\w*(?:<[^ ]*>)?(?:\s*::\s*[A-Za-z_]\w*(?:<[^ ]*>)?)*|[*&]|\[\]", folded)
    tokens = [re.sub(r"\s|\0", "", t) for t in tokens if t not in ("struct", "class", "enum", "union", "register", "typename")]
    array = tokens.count("[]")
    tokens = [t for t in tokens if t != "[]"]
    first = next((i for i, t in enumerate(tokens) if t in "*&"), len(tokens))
    head, tail = tokens[:first], tokens[first:]
    const = "const" in head
    names = [t for t in head if t not in ("const", "volatile")]
    if tail:
        while tail and tail[-1] not in ("*", "&", "const"):
            tail.pop()
    if any(t in BUILTIN for t in names):
        words = [t for t in names if t in BUILTIN]
        unsigned, signed = "unsigned" in words, "signed" in words
        core = [w for w in words if w not in ("signed", "unsigned")]
        if "short" in core:
            base = "short"
        elif core.count("long") == 2 or "__int64" in core:
            base = "long long"
        elif "long" in core and "double" not in core:
            base = "long"
        else:
            base = core[0] if core else "int"
        base = ("unsigned " if unsigned else "signed " if signed and base == "char" else "") + base
    elif names:
        base = TYPEDEFS.get(names[0], names[0].lstrip(":"))
    else:
        raise Mangled(param)
    out = base + (" const" if const else "")
    for t in tail:
        out += " const" if t == "const" else t
    return out + "*" * array


def split_scope(name):
    parts, depth, at = [], 0, 0
    for i, c in enumerate(name):
        depth += (c == "<") - (c == ">")
        if depth == 0 and name.startswith("::", i):
            parts.append(name[at:i])
            at = i + 2
    return parts + [name[at:]]


def strip_top_const(t):
    return t[:-6] if t.endswith(" const") else t


def compare_type(cpp, mac, fixed=False):
    """None when they agree, else ("error"|"review", why). fixed: ours is spelled int32_t or uint32_t."""
    cpp, mac = strip_top_const(cpp), strip_top_const(mac.replace("[]", "*"))
    if cpp == mac:
        return None
    shape = re.compile(r"^(.*?)((?: const| volatile|[*&])*)$")
    cpp_base, cpp_tail = shape.match(cpp).groups()
    mac_base, mac_tail = shape.match(mac).groups()
    if FNPTR in (cpp_base, mac_base):
        # Two function types are not compared further, and a typedef may hide one.
        return ("error", "type") if cpp_base != mac_base and cpp_base.split()[-1] in BUILTIN else None
    cpp_known = cpp_base in TYPEDEFS.values() or cpp_base in BUILTIN or cpp_base.split()[-1] in BUILTIN
    mac_known = mac_base.split()[-1] in BUILTIN
    if cpp_tail != mac_tail:
        if not cpp_known and mac_base != cpp_base and "".join(cpp_tail) == "":
            return "review", "unresolved typedef?"
        if cpp_tail.replace(" const", "") == mac_tail.replace(" const", ""):
            return "error", "const"
        if cpp_tail.replace(" const", "").replace("&", "*") == mac_tail.replace(" const", "").replace("&", "*"):
            return "error", "pointer vs reference"
        return "error", "indirection"
    if cpp_known and mac_known:
        if cpp_base.replace("long", "int") == mac_base.replace("long", "int"):
            return ("review", "32-bit typedef for a long") if fixed else ("error", "int vs long")
        return "error", "type"
    if cpp_known != mac_known:
        return "review", "enum or typedef vs built-in type"
    a, b = [type_name(p) for p in split_scope(cpp_base)], [type_name(p) for p in split_scope(mac_base)]
    if "_".join(a) == "_".join(b) or a[-len(b):] == b or b[-len(a):] == a:
        return None  # one side leaves the enclosing class out, or spells template arguments differently
    if mac_base.startswith("@"):
        return None
    return "error", "type"


# ---------------------------------------------------------------- C++ scanner

PP_IF, PP_ELSE, PP_END = "\x01", "\x02", "\x03"


def mask(text):
    """Blank comments, literals and preprocessor lines, keeping offsets; #if/#else/#endif leave a marker."""

    def blank(s):
        return re.sub(r"[^\n]", " ", s)

    def repl(m):
        s = m.group()
        if s[0] == "/":
            return blank(s)
        if s[0] in "\"'":
            return s[0] + blank(s[1:-1]) + s[-1] if len(s) > 1 else s
        lead = len(s) - len(s.lstrip())
        word = re.match(r"\s*#\s*(\w*)", s).group(1)
        mark = PP_IF if word.startswith("if") else PP_ELSE if word in ("else", "elif") else PP_END if word == "endif" else " "
        return blank(s[:lead]) + mark + blank(s[lead + 1:])

    return re.sub(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'"
                  r"|(?m:^)[ \t]*#(?:\\\n|/\*.*?\*/|//[^\n]*|[^\n])*", repl, text, flags=re.S)


class Decl:
    """A declaration or definition. kind is function, data or other."""

    __slots__ = ("path", "start", "head_end", "end", "scope", "name", "params", "const", "kind", "body", "init", "head",
                 "comments", "virtual", "template", "fixed", "tparams", "c_linkage")

    def qualified(self):
        return "::".join((*self.scope, self.name))

    def __str__(self):
        plain = base_name(self.scope[-1]) if self.scope else ""
        name = {"__ct": plain, "__dt": "~" + plain}.get(self.name, self.name)
        name = next((f"operator {op}" if op[0].isalpha() else f"operator{op}" for op, mangled in OPERATORS.items() if mangled == self.name), name)
        params = "(" + ", ".join(self.params) + ")" if self.params is not None else ""
        return "::".join((*self.scope, name)) + params + (" const" if self.const else "")


def match_close(text, at, open_, close):
    depth, saved = 0, []
    for m in re.compile(f"[{re.escape(open_ + close)}{PP_IF}{PP_ELSE}{PP_END}]").finditer(text, at):
        c = m.group()
        if c == open_:
            depth += 1
        elif c == close:
            depth -= 1
            if depth == 0:
                return m.start()
        elif c == PP_IF:
            saved.append(depth)
        elif c == PP_ELSE and saved:
            depth = saved[-1]
        elif c == PP_END and saved:
            saved.pop()
    return len(text) - 1


FUNCTION = re.compile(
    r"(?P<name>(?:[A-Za-z_]\w*(?:<[^()]*?>)?\s*::\s*)*"
    r"(?:operator\s*(?:\(\s*\)|\[\s*\]|(?:new|delete)\b(?:\s*\[\s*\])?|[^\s\w(]{1,3}|[\w:<>*& ]+?)|~?\s*[A-Za-z_]\w*))\s*\(")
CLASS_HEAD = re.compile(r"\b(?:class|struct|union)\s+(?:__declspec\s*\([^)]*\)\s*|[A-Z][A-Z_0-9]+\s+)?([A-Za-z_][\w:]*(?:<[^{]*?>)?)\s*(?::[^:(][^()]*)?$")


def parse_decl(head, scope):
    """(kind, scope, name, params, const, virtual, template, fixed) of a statement head, or None."""
    text = re.sub(f"[{PP_IF}{PP_ELSE}{PP_END}]", " ", head)
    text = re.sub(r"^\s*(?:(?:public|private|protected)\s*:\s*)+", "", text)
    text = re.sub(r"__declspec\s*\([^)]*\)|\b(?:__stdcall|__cdecl|__fastcall|__forceinline|WINAPI|CALLBACK)\b", " ", text)
    template = False
    m = re.match(r"\s*template\s*<", text)
    if m:
        template = True
        text = text[match_close(text, m.end() - 1, "<", ">") + 1:]
    text = text.strip()
    if not text or re.match(r"(?:typedef|using|friend|return|static_assert|if|for|while|switch|else|do|case|delete)\b", text):
        return None
    if re.match(r"(?:class|struct|union|enum)\s+[\w:]+\s*$", text):
        return None
    virtual = bool(re.match(r"virtual\b", text))
    m = FUNCTION.search(text)
    equals = re.search(r"(?<![=!<>+\-*/&|^%])=(?!=)", text)
    if m and "operator" not in m.group("name") and equals and equals.start() < m.start():
        m = None
    if m:
        close = match_close(text, m.end() - 1, "(", ")")
        inside = text[m.end():close]
        if re.match(r"\s*(?:[\w:]+\s*::)?\s*\*", inside) and re.match(r"\s*\(", text[close + 1:]):
            name = re.search(r"([\w:]+)\s*(?:\[[^\]]*\]\s*)?$", inside)  # pointer to function
            return ("data", scope, name.group(1) if name else "?", None, False, False, template, ())
        name = re.sub(r"\s+", "", m.group("name")) if "operator" not in m.group("name") else m.group("name").strip()
        parts, at = [], 0
        depth = 0
        for i, c in enumerate(name):
            depth += (c == "<") - (c == ">") if "operator" not in name[:i + 1] else 0
            if name.startswith("::", i) and depth == 0:
                parts.append(name[at:i])
                at = i + 2
        last = name[at:].strip()
        full = (*scope, *(p for p in parts if p))
        if last.startswith("operator"):
            op = re.sub(r"\s+", "", last[len("operator"):])
            last = OPERATORS.get(op, "__op")
        elif last.startswith("~"):
            last = "__dt"
        elif full and last == base_name(full[-1]):
            last = "__ct"
        elif not text[:m.start()].strip():
            return None  # a macro invocation
        try:
            params = [strip_top_const(cpp_type(p)) for p in split_args(inside)]
        except Mangled:
            params = None
        fixed = tuple(bool(FIXED.search(p)) for p in split_args(inside))
        const = bool(re.match(r"\s*const\b", text[close + 1:]))
        return ("function", full, last, params, const, virtual, template, fixed)
    text = (text[:equals.start()] if equals else text).strip()
    m = re.search(r"(?P<name>[A-Za-z_][\w:]*)\s*(?:\[[^\]]*\]\s*)*(?::\s*\d+\s*)?$", text)
    if not m or not text[:m.start()].strip():
        return None
    parts = m.group("name").split("::")
    return ("data", (*scope, *parts[:-1]), parts[-1], None, False, False, template, ())


def template_params(head):
    """The parameter names of the `template <...>` headers in a statement head."""
    names = set()
    for m in re.finditer(r"\btemplate\s*<", head):
        for param in split_args(head[m.end():match_close(head, m.end() - 1, "<", ">")]):
            name = re.search(r"([A-Za-z_]\w*)\s*$", param.split("=")[0])
            if name:
                names.add(name.group(1))
    return names


class Level(tuple):
    """An open class or namespace: its name's parts, and its template parameters."""

    tparams = frozenset()
    c_linkage = False


class Source:
    """The address comments and declarations of one file."""

    def __init__(self, path, text):
        self.path, self.lines = path, text.split("\n")
        self.text = mask(text)
        self.starts = [0]
        for line in self.lines:
            self.starts.append(self.starts[-1] + len(line) + 1)
        self.comments = {}  # line -> regex match
        for number, line in enumerate(self.lines, 1):
            if "//" in line and ("BW1W" in line or "win1." in line):
                m = COMMENT.match(line)
                if m:
                    self.comments[number] = m
        self.decls = []
        self.scan()

    def line_of(self, offset):
        return bisect.bisect_right(self.starts, offset)

    def add(self, start, head_end, end, scope, body, orphan_from, tparams=frozenset(), c_linkage=False):
        first = start
        while first < head_end and (self.text[first].isspace() or self.text[first] in PP_IF + PP_ELSE + PP_END):
            first += 1
        comment_lines = self.comment_list[bisect.bisect_left(self.comment_list, self.line_of(orphan_from)):
                                          bisect.bisect_right(self.comment_list, self.line_of(max(first, head_end - 1)))]
        if comment_lines:
            # The declaration starts after the last address comment: whatever precedes it is a macro without `;`.
            after = self.starts[comment_lines[-1]]
            if after < head_end:
                first = after
                while first < head_end and (self.text[first].isspace() or self.text[first] in PP_IF + PP_ELSE + PP_END):
                    first += 1
            run = [comment_lines[-1]]
            for n in reversed(comment_lines[:-1]):
                if not self.text[self.starts[n]:self.starts[run[-1] - 1]].strip(" \t\n" + PP_IF + PP_ELSE + PP_END):
                    run.append(n)
                else:
                    break
            comment_lines = run
        head = self.text[first:head_end]
        parsed = parse_decl(head, scope)
        if parsed is None:
            return
        d = Decl()
        d.path, d.start, d.head_end, d.end = self.path, self.line_of(first), self.line_of(head_end), self.line_of(end)
        d.kind, d.scope, d.name, d.params, d.const, d.virtual, d.template, d.fixed = parsed
        d.head, d.body, d.comments = head, body, sorted(comment_lines)
        d.tparams = tparams | template_params(head)
        d.c_linkage = c_linkage or self.path.lower().endswith(".c") or bool(re.search(r"\bextern\s*\"", self.text[start:head_end]))
        self.decls.append(d)

    def scan(self):
        self.comment_list = sorted(self.comments)
        text, stack, saved = self.text, [], []
        begin = at = 0
        tokens = re.compile(f"[{{}};(:{PP_IF}{PP_ELSE}{PP_END}]")
        while True:
            m = tokens.search(text, at)
            if not m:
                return
            c, i = m.group(), m.start()
            at = i + 1
            scope = tuple(part for level in stack for part in level)
            tparams = frozenset().union(*(level.tparams for level in stack))
            c_linkage = any(level.c_linkage for level in stack)
            if c == PP_IF:
                saved.append(list(stack))
            elif c == PP_ELSE and saved:
                stack = list(saved[-1])
                begin = at if text[begin:i].strip(" \n\t" + PP_IF + PP_ELSE + PP_END) == "" else begin
            elif c == PP_END and saved:
                saved.pop()
            elif c == "(":
                at = match_close(text, i, "(", ")") + 1
            elif c == ":":
                if re.search(r"\b(?:public|private|protected)\s*$", text[begin:i]):
                    begin = at
            elif c == ";":
                self.add(begin, i, i, scope, None, begin, tparams, c_linkage)
                begin = at
            elif c == "}":
                if stack:
                    stack.pop()
                begin = at
            elif c == "{":
                head = text[begin:i]
                clean = re.sub(f"[{PP_IF}{PP_ELSE}{PP_END}]", " ", head)
                m = CLASS_HEAD.search(clean)
                if m and "(" not in clean[m.end(1):] and not re.search(r"\)\s*(?:const\s*)?$", clean):
                    stack.append(Level(split_scope(re.sub(r"\s+", "", m.group(1)))))
                    stack[-1].tparams = frozenset(template_params(clean))
                    begin = at
                elif re.search(r"\bnamespace\b[^()]*$", clean) or re.search(r"\bextern\s+\"[^\"]*\"\s*$", clean):
                    name = re.search(r"\bnamespace\s+(\w+)", clean)
                    stack.append(Level((name.group(1),) if name else ()))
                    stack[-1].c_linkage = not name
                    begin = at
                else:
                    close = match_close(text, i, "{", "}")
                    at = close + 1
                    if re.search(r"\benum\b[^()]*$", clean):
                        continue  # up to the `;`
                    if "(" in clean and not re.search(r"(?<![=!<>])=\s*$", clean):
                        self.add(begin, i, close, scope, text[i:close + 1], begin, tparams, c_linkage)
                        begin = at


# ---------------------------------------------------------------- Windows names

MSVC_SPECIAL = {
    "0": "__ct", "1": "__dt", "2": "new", "3": "delete", "4": "=", "5": ">>", "6": "<<", "7": "!", "8": "==", "9": "!=", "A": "[]",
    "C": "->", "D": "*", "E": "++", "F": "--", "G": "-", "H": "+", "I": "&", "J": "->*", "K": "/", "L": "%", "M": "<", "N": "<=",
    "O": ">", "P": ">=", "Q": ",", "R": "()", "S": "~", "T": "^", "U": "|", "V": "&&", "W": "||", "X": "*=", "Y": "+=", "Z": "-=",
    "_0": "/=", "_1": "%=", "_2": ">>=", "_3": "<<=", "_4": "&=", "_5": "|=", "_6": "^=", "_E": "__dt", "_G": "__dt", "_U": "new[]",
    "_V": "delete[]",
}
MSVC_BASE = {"C": "signed char", "D": "char", "E": "unsigned char", "F": "short", "G": "unsigned short", "H": "int", "I": "unsigned int",
             "J": "long", "K": "unsigned long", "M": "float", "N": "double", "X": "void", "_N": "bool", "_J": "long long",
             "_K": "unsigned long long", "_W": "wchar_t"}


class MsvcName:
    """Scope and name of an MSVC symbol, spelled as Decl spells them, template arguments included. No parameters."""

    def __init__(self, raw):
        self.s, self.i, self.names = raw, 1, []
        self.c_linkage = not raw.startswith("?")
        self.scope, self.name = (), re.sub(r"^_|@\d+$", "", raw)
        if self.c_linkage:
            return
        try:
            m = re.compile(r"\?(_?[0-9A-Z])").match(raw, 1) if not raw.startswith("??$") else None
            if m:
                self.i = m.end()
                name = MSVC_SPECIAL.get(m.group(1))
                if name is None:
                    raise Mangled(raw)
                name = OPERATORS.get(name, name)
            else:
                name = base_name(self.fragment())
            scope = []
            while self.s[self.i] != "@":
                scope.append(self.fragment())
        except (IndexError, ValueError):
            raise Mangled(raw) from None
        self.scope, self.name = tuple(reversed(scope)), name

    def fragment(self):
        c = self.s[self.i]
        if c.isdigit():
            self.i += 1
            return self.names[int(c)]
        if self.s.startswith("?$", self.i):
            self.i += 2
            outer, self.names = self.names, []
            name, args = self.fragment(), []
            while self.s[self.i] != "@":
                args.append(self.argument())
            self.i += 1
            self.names = outer
            name += f"<{','.join(args)}>"
        elif c == "?":
            raise Mangled(self.s)  # a function's local, an anonymous namespace
        else:
            end = self.s.index("@", self.i)
            name = self.s[self.i:end]
            self.i = end + 1
        if name not in self.names and len(self.names) < 10:
            self.names.append(name)
        return name

    def argument(self):
        m = re.compile(r"[PQA]([A-D])|\?([A-D])|\$0(\?)?(?:(\d)|([A-P]+)@)|W4|[TUV]|_?[A-Z]").match(self.s, self.i)
        if not m:
            raise Mangled(self.s)
        self.i = m.end()
        text = m.group()
        if m.group(1):
            return self.argument() + ("&" if text[0] == "A" else "*")
        if m.group(2):
            return self.argument()
        if text.startswith("$0"):
            value = int(m.group(4)) + 1 if m.group(4) else int("".join(f"{ord(c) - 65:x}" for c in m.group(5)), 16)
            return str(-value if m.group(3) else value)
        if text in ("W4", "T", "U", "V"):
            parts = []
            while self.s[self.i] != "@":
                parts.append(self.fragment())
            self.i += 1
            return "::".join(reversed(parts))
        if text not in MSVC_BASE:
            raise Mangled(self.s)
        return MSVC_BASE[text]


class Windows:
    """The symbols one Windows version names at each address, from the tree that is checked."""

    def __init__(self, repo, tree, version):
        base = repo / "config" / version
        files = [f"config/{version}/symbols.txt"] + [f"config/{version}/{p.parent.name}/symbols.txt" for p in sorted(base.glob("*/symbols.txt"))]
        tree.load(files)
        self.by_address, self.raw = defaultdict(list), set()
        for file in files:
            for raw, section, address, _, _ in SYMBOL.findall(tree.text(file)):
                self.by_address[int(address, 16)].append((raw, section.startswith("text")))
                self.raw.add(raw)

    def at(self, word):
        """[(MsvcName, whether it is code)] of the readable names at an address; DLLs may share one."""
        out = []
        for raw, code in self.by_address.get(int(word, 16), ()) if re.fullmatch(r"[0-9a-f]{8}", word) else ():
            raw = raw[1:] if raw.startswith("_?") else raw
            if not re.match(r"(?:fn|lbl|data|gap|jumptable)_|_\$|\$|__imp_|\?\?_[C7R89]", raw):
                try:
                    out.append((MsvcName(raw), code))
                except Mangled:
                    pass
        return out


# ---------------------------------------------------------------- Mac side

class Symbol:
    __slots__ = ("address", "size", "raw", "function", "module", "_name")

    def __init__(self, address, size, raw, function, module):
        self.address, self.size, self.raw, self.function, self.module, self._name = address, size, raw, function, module, None

    @property
    def name(self):
        if self._name is None:
            self._name = MacName(self.raw)
        return self._name

    @property
    def anonymous(self):
        return self.raw.startswith(("fn_", "lbl_", "data_", "gap_"))


SYMBOL = re.compile(r"^(.+?) = \.(\w+):0x([0-9A-Fa-f]+);(?: // type:(\w+)(?: size:0x([0-9A-Fa-f]+))?)?", re.M)


class Pef:
    """One PEF container of the Mac executable: its code, and the imports its glue stubs call."""

    def __init__(self, data, offset):
        self.data, self.offset = data, offset
        count = struct.unpack_from(">H", data, offset + 0x20)[0]
        self.sections = [struct.unpack_from(">iIIIIIB", data, offset + 40 + 28 * i) for i in range(count)]
        code = next(s for s in self.sections if s[6] == 0)
        self.code = data[offset + code[5]:offset + code[5] + code[4]]
        self._slots = None

    def slots(self):
        """{offset in the data section: imported symbol name}, by running the loader's relocation program."""
        if self._slots is not None:
            return self._slots
        self._slots = slots = {}
        loader = next((s for s in self.sections if s[6] == 4), None)
        if loader is None:
            return slots
        base, d = self.offset + loader[5], self.data
        _, _, _, _, _, _, libs, imports, relocs, instrs, strings = struct.unpack_from(">iIiIiIIIIII", d, base)[:11]
        names = []
        for k in range(imports):
            at = base + strings + (struct.unpack_from(">I", d, base + 56 + 24 * libs + 4 * k)[0] & 0xFFFFFF)
            names.append(d[at:d.index(b"\0", at)].decode("latin-1"))
        for k in range(relocs):
            section, _, total, first = struct.unpack_from(">HHII", d, base + 56 + 24 * libs + 4 * imports + 12 * k)
            words = struct.unpack_from(f">{total}H", d, base + instrs + first)
            if self.sections[section][6] != 0:
                self.relocate(words, names, slots)
        return slots

    @staticmethod
    def relocate(words, names, slots):
        where = index = 0

        def bind(i):
            nonlocal where
            if i < len(names):
                slots[where] = names[i]
            where += 4

        def run(lo, hi):
            nonlocal where, index
            pc = lo
            while pc < hi:
                w = words[pc]
                start = pc
                pc += 1
                if w >> 14 == 0:  # BySectDWithSkip
                    where += 4 * ((w >> 6) & 0xFF) + 4 * (w & 0x3F)
                elif w >> 13 == 2:  # run group
                    sub, length = (w >> 9) & 0xF, (w & 0x1FF) + 1
                    if sub in (0, 1):
                        where += 4 * length
                    elif sub == 2:
                        where += 12 * length
                    elif sub == 3:
                        where += 8 * length
                    elif sub == 4:
                        where += 8 * length
                    elif sub == 5:
                        for _ in range(length):
                            bind(index)
                            index += 1
                elif w >> 13 == 3:  # small index group
                    if (w >> 9) & 0xF == 0:
                        i = w & 0x1FF
                        bind(i)
                        index = i + 1
                    elif (w >> 9) & 0xF in (1, 2):
                        pass
                    else:
                        where += 4
                elif w >> 12 == 8:  # IncrPosition
                    where += (w & 0xFFF) + 1
                elif w >> 12 == 9:  # SmRepeat
                    blocks, times = ((w >> 8) & 0xF) + 1, (w & 0xFF) + 1
                    for _ in range(times):
                        run(start - blocks, start)
                elif w >> 10 == 0x28:  # SetPosition
                    where = ((w & 0x3FF) << 16) | words[pc]
                    pc += 1
                elif w >> 10 == 0x29:  # LgByImport
                    i = ((w & 0x3FF) << 16) | words[pc]
                    pc += 1
                    bind(i)
                    index = i + 1
                elif w >> 10 == 0x2C:  # LgRepeat
                    blocks, times = ((w >> 6) & 0xF) + 1, ((w & 0x3F) << 16) | words[pc]
                    pc += 1
                    for _ in range(times):
                        run(start - blocks, start)
                elif w >> 10 == 0x2D:  # LgSetOrBySection
                    if (w >> 6) & 0xF == 0:
                        where += 4
                    pc += 1
                else:
                    return

        run(0, len(words))


class Mac:
    """Symbols and code of one Mac version."""

    def __init__(self, repo, main, version, disasm):
        self.version, self.base, self.disasm = version, repo / "config" / version, disasm
        self.symbols = []
        self.by_address = defaultdict(list)  # (module, address) -> symbols
        self.by_method = defaultdict(list)
        self.by_data = defaultdict(list)  # named data; a descriptor without its function (ZLib Release) is in both
        self.by_raw = defaultdict(list)
        self.modules = [None] + sorted(p.parent.name for p in self.base.glob("*/symbols.txt"))
        self.binary = next((p for p in (repo / MAC_BINARY[version], main / MAC_BINARY[version]) if p.is_file()), None)
        self._pefs, self._toc = None, {}
        for module in self.modules:
            text = (self.base / module / "symbols.txt" if module else self.base / "symbols.txt").read_text(errors="replace")
            rows = SYMBOL.findall(text)
            code = {raw[1:] for raw, section, *_ in rows if raw.startswith(".") and section.startswith("code")}
            for raw, section, address, kind, size in rows:
                symbol = Symbol(int(address, 16), int(size or "0", 16), raw, section.startswith("code"), module)
                self.by_address[module, symbol.address].append(symbol)
                function = symbol.function and kind == "function"
                if function:
                    self.symbols.append(symbol)
                if symbol.anonymous or not function and raw in code:  # `Foo` beside `.Foo` is its transition vector
                    continue
                text_name = raw[1:] if raw.startswith(".") else raw
                keys = {re.match(r"_*[^_<]*(?:_(?!_)[^_<]*)*", text_name).group().lower()}
                if "__" in text_name[1:] and not re.search(r".__[\dQCF]", text_name):
                    keys.add(text_name.lower())  # a C name with `__` inside
                self.by_raw[text_name].append(symbol)
                for key in keys:
                    if function or symbol.size == 8 and not symbol.function and module is not None:
                        self.by_method[key].append(symbol)
                    if not function:
                        self.by_data[key].append(symbol)

    def named(self, name, function):
        """Symbols that may carry a C++ name; a conversion operator (`__op`) is `__op<type>` on Mac."""
        index = self.by_method if function else self.by_data
        if name == "__op":
            return [s for key in index if key.startswith("__op") and key != "__or" for s in index[key]]
        return index.get(name.lower(), [])

    def pef(self, module):
        if self._pefs is None:
            self._pefs = {}
            if self.binary:
                data = self.binary.read_bytes()
                offsets, at = [], data.find(b"Joy!peff")
                while at >= 0:
                    offsets.append(at)
                    at = data.find(b"Joy!peff", at + 8)
                pefs = [Pef(data, offset) for offset in offsets]
                self._pefs[None] = pefs[0]
                for name in self.modules[1:]:
                    # The resource names are not beside the containers: a module's last function ends where its code does.
                    ends = [s.address + s.size - self.disasm.CODE_BASE for s in self.symbols if s.module == name]
                    if ends:
                        fits = [p for p in pefs[1:] if 0 <= len(p.code) - max(ends)]
                        if fits:
                            self._pefs[name] = min(fits, key=lambda p: len(p.code) - max(ends))
        return self._pefs.get(module)

    def glue_target(self, module, address):
        """The import behind a cross-fragment glue stub (lwz r12, off(r2) ... bctr), or None."""
        pef = self.pef(module)
        at = address - self.disasm.CODE_BASE
        if at < 0 or at + 24 > len(pef.code):
            return None
        words = struct.unpack_from(">6I", pef.code, at)
        if words[0] >> 16 != 0x8182 or words[5] != 0x4E800420:
            return None
        offset = (words[0] & 0xFFFF) - 0x10000 if words[0] & 0x8000 else words[0] & 0xFFFF
        return pef.slots().get(offset + 0x8000)  # CodeWarrior points r2 0x8000 into the data section

    def callees(self, symbol):
        """(Counter of direct callee MacNames by raw name, virtual or pointer calls, unresolved calls)"""
        pef = self.pef(symbol.module)
        if pef is None:
            return None
        start = symbol.address - self.disasm.CODE_BASE
        code = pef.code[start:start + symbol.size]
        found, indirect, unknown = Counter(), 0, 0
        for i, word in enumerate(struct.unpack(f">{len(code) // 4}I", code[:len(code) & ~3])):
            if word in (0x4E800421, 0x4E800021):  # bctrl, blrl
                indirect += 1
            if word >> 26 != 18:
                continue
            here = symbol.address + 4 * i
            offset = (word & 0x03FFFFFC) - ((word & 0x02000000) << 1)
            target = offset if word & 2 else here + offset
            if not word & 1 and symbol.address <= target < symbol.address + symbol.size:
                continue  # a branch, not a tail call
            hit = next((s for s in self.by_address.get((symbol.module, target), ()) if s.function), None)
            if hit is not None and not hit.anonymous:
                found[hit.raw.lstrip(".")] += 1
                continue
            name = self.glue_target(symbol.module, target)
            if name:
                found[name.lstrip(".")] += 1
            elif self.virtual_glue(symbol.module, target):
                indirect += 1
            else:
                unknown += 1
        return found, indirect, unknown

    def virtual_glue(self, module, address):
        code = self.pef(module).code
        at = address - self.disasm.CODE_BASE
        if at < 0 or at + 24 > len(code):
            return False
        words = struct.unpack_from(">6I", code, at)
        return words[0] >> 16 == 0x800C and 0x4E800420 in words  # lwz r0, 0(r12) ... bctr


# ---------------------------------------------------------------- checks

CALL = re.compile(r"(?P<qual>(?:[A-Za-z_]\w*(?:<[^<>;(){}]*>)?\s*::\s*)*)(?P<name>~?[A-Za-z_]\w*)\s*(?:<[^<>;(){}=]*>)?\s*\(")
KEYWORDS = {"if", "for", "while", "switch", "return", "sizeof", "catch", "new", "delete", "static_cast", "dynamic_cast",
            "reinterpret_cast", "const_cast", "operator", "defined", "offsetof", "else", "case", "throw", "min", "max", "typeid"}
MAP_COORDS_COPY = {"WholeX", "WholeZ", "Altitude"}  # what CodeWarrior calls to copy a MapCoords
RUNTIME = re.compile(r"^(?:_(?:save|rest)(?:f|g)pr|__(?:nw|nwa|dl|dla|ptmf|dynamic_cast|register|destroy|construct|throw|cvt|div|mod|"
                     r"shl|shr|fix|end_catch|begin_catch|init|ptr_glue|dt|rethrow|unexpected|as|copy))")


class Checker:
    def __init__(self, repo, tree, touched, args, main):
        self.repo, self.tree, self.touched, self.args, self.main = repo, tree, touched, args, main
        self.errors, self.reviews, self.untouched, self.checklist = [], [], [], []
        self.notes, self.bodies = [], []
        self.sources, self.macs, self.windows_symbols = {}, {}, {}
        self.win_of = {"BW1M119": "BW1W120", "BW1MCI119": "BW1WCI"}
        self.typedefs, self.claimed_by = set(), defaultdict(dict)
        spec = importlib.util.spec_from_file_location("mac_disasm", repo / "tools" / "mac-disasm.py")
        self.disasm = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.disasm)

    def source(self, path):
        if path not in self.sources:
            self.sources[path] = Source(path, self.tree.text(path))
        return self.sources[path]

    def mac(self, version):
        if version not in self.macs:
            self.macs[version] = Mac(self.repo, self.main, version, self.disasm)
        return self.macs[version]

    def report(self, level, kind, path, line, text, edited):
        entry = (path, line, kind, text)
        if not edited:
            if level != "note":
                self.untouched.append(entry)
        elif entry not in (target := self.errors if level == "error" else self.reviews):
            target.append(entry)

    # -- address comments

    def slot(self, m):
        """(Mac version, address word or None, module) of an address comment."""
        want = MAC_OF.get(m.group("win"), "BW1M119")
        found = MAC_SLOT.search(m.group("rest"))
        if not found or found.group("ver") != want:
            return want, None, None
        return want, found.group("addr").lower(), found.group("mod")

    def check_file(self, path):
        added, deleted = self.touched[path]
        source = self.source(path)
        attached = set()
        for d in source.decls:
            head_edited = any(n in added for n in range(d.start, d.head_end + 1))
            for line in d.comments:
                attached.add(line)
                self.check_comment(source, line, d, line in added, line in added or head_edited)
            if path.endswith(CPP[:3]) and d.kind == "function" and d.body and d.comments:
                self.check_body(d, added, deleted, d.comments)
            elif not path.endswith(CPP[:3]) and d.kind == "function":
                self.check_definition(d, added, deleted, head_edited)
        for line in source.comments:
            if line not in attached:
                self.check_comment(source, line, None, line in added, line in added)
        self.collect_defines(path, added)

    def check_comment(self, source, line, d, comment_edited, edited):
        m = source.comments[line]
        version, word, module = self.slot(m)
        what = str(d) if d else source.lines[line - 1].strip()
        if word is None:
            if m.group("win").startswith("win") or m.group("waddr") != "purecall":
                level = "error" if comment_edited else "review"
                self.report(level, "missing-slot", source.path, line,
                            f"{what}: `{source.lines[line - 1].strip()}` has no {version} slot{self.suggest(d, version)}", edited)
            return
        if d is None:
            if word in ("null", "inlined"):
                self.check_absent(source, line, None, version, word, edited)
            elif word not in WORDS and not self.mac(version).by_address.get((module, int(word, 16))):
                self.report("error", "bad-address", source.path, line, f"{version} {word} is no symbol", edited)
            return
        if word == "purecall":
            return
        if word in WORDS:
            self.check_absent(source, line, d, version, word, edited)
            if word == "null" and edited and d.kind == "function":
                self.checklist.append(("null", source.path, line, what))
            return
        self.check_symbol(source.path, line, d, version, word, module, edited)

    def suggest(self, d, version):
        if d is None or d.kind != "function":
            return ""
        exact, _ = self.candidates(d, version)
        return "; Mac has " + ", ".join(self.show(s) for s in exact[:3]) if exact else "; no Mac symbol of that name"

    @staticmethod
    def show(symbol):
        return f"{symbol.address:08x} {symbol.name}" + (f" ({symbol.module})" if symbol.module else "")

    def check_symbol(self, path, line, d, version, word, module, edited):
        mac = self.mac(version)
        address = int(word, 16)
        symbols = mac.by_address.get((module, address), [])
        if not symbols:
            others = [s for m in mac.modules for s in mac.by_address.get((m, address), ()) if m != module]
            hint = f"; {self.show(others[0])} is" if others else ""
            self.report("error", "bad-address", path, line,
                        f"{d}: {version} {word}{f' ({module})' if module else ''} is no symbol{hint}{self.suggest(d, version)}", edited)
            return
        symbol = next((s for s in symbols if s.function), symbols[0])
        if d.kind == "data":
            if symbol.function and not symbol.anonymous and symbol.name.params is not None:
                self.report("error", "bad-address", path, line, f"data {d}: {version} {word} is the function {symbol.name}", edited)
            return
        if not symbol.function:
            self.report("error", "bad-address", path, line, f"function {d}: {version} {word} is data ({symbol.raw}){self.suggest(d, version)}",
                        edited)
            return
        if symbol.anonymous:
            self.report("review", "name", path, line, f"{d}: {version} {word} has no name on Mac ({symbol.raw})", edited)
            return
        name = symbol.name
        if name.params is None and not name.scope:
            if name.name != d.name:
                self.report("error", "name", path, line, f"{d}: {version} {word} is {name.raw}", edited)
            return
        if name.raw.lstrip(".") == d.name:
            return
        if name.name not in (d.name, d.name + "A", d.name + "W") and not (d.name == "__op" and name.name.startswith("__")):
            self.report("error", "name", path, line, f"{d}: {version} {word} is {name}", edited)
            return
        if not same_scope(d.scope, name.scope):
            self.report("error", "name", path, line, f"{d}: another class, {version} {word} is {name}", edited)
            return
        if d.template or name.template or d.params is None or name.params is None:
            if d.const != name.const:
                self.report("error", "signature", path, line, f"{d}: const, Mac has {name}", edited)
            return
        if d.const != name.const:
            self.report("error", "signature", path, line, f"{d}: const, Mac has {name}", edited)
        if len(d.params) != len(name.params):
            self.report("error", "signature", path, line,
                        f"{d}: {len(d.params)} parameter(s), Mac has {name}", edited)
            return
        problems = self.type_problems(d, name)
        if problems:
            level = "error" if any(p[0] == "error" for _, p in problems) else "review"
            why = ", ".join(f"#{i} {p[1]}" for i, p in problems)
            self.report(level, "signature", path, line, f"{d}: {why}; Mac has {name}", edited)

    @staticmethod
    def type_problems(d, name):
        fixed = d.fixed if len(d.fixed) == len(d.params) else (False,) * len(d.params)
        found = [(i, compare_type(a, b, f)) for i, (a, b, f) in enumerate(zip(d.params, name.params, fixed), 1)]
        return [(i, p) for i, p in found if p]

    def compatible(self, d, symbol):
        """Whether the symbol's parameters could be d's, small spelling differences aside."""
        name = symbol.name
        if d.name == "__op" and not self.converts(d, name):
            return False
        if d.params is None or name.params is None:
            return True
        if len(d.params) != len(name.params):
            return False
        fixed = d.fixed if len(d.fixed) == len(d.params) else (False,) * len(d.params)
        return all(self.type_fits(d, a, b, f) for a, b, f in zip(d.params, name.params, fixed))

    def type_fits(self, d, cpp, mac, fixed=False):
        """Whether two parameter types could be one: T takes any type, Head<T>& only a reference to another Head."""
        own = getattr(d, "tparams", ())
        used = own and set(re.findall(r"[A-Za-z_]\w*", cpp)) & set(own)
        mac = strip_top_const(mac.replace("[]", "*"))
        if used:
            shape = re.compile(r"^(.*?)((?: const|[*&])*)$")
            (cpp_base, cpp_tail), (mac_base, mac_tail) = (shape.match(t).groups() for t in (cpp, mac))
            cpp_tail, mac_tail = cpp_tail.replace(" const", ""), mac_tail.replace(" const", "")
            if cpp_base in own:
                return mac_tail.endswith(cpp_tail)
            return cpp_tail == mac_tail and same_scope(split_scope(base_name(cpp_base)), split_scope(base_name(mac_base)))
        problem = compare_type(cpp, mac, fixed)
        if problem and problem[1] == "unresolved typedef?":
            return bool(re.fullmatch(r"[A-Z][A-Z0-9_]+|\w+_t", cpp)) or cpp in self.typedefs
        if problem and problem[1] in ("const", "pointer vs reference"):  # compare_type stops there: MapCell* is no MapCoords&
            problem = compare_type(*(re.sub(r"(?: const| volatile|[*&])*$", "", t) for t in (cpp, mac)), fixed) or problem
        if problem and problem[1] in ("type", "indirection"):
            return False
        a, b = template_args(cpp), template_args(mac)
        return a == b or None in (a, b) and problem is None

    def converts(self, d, name):
        """Whether a Mac `__op<type>` is the conversion operator d."""
        m = re.search(r"\boperator\s+([^()]+)\(", d.head or "")
        try:
            return bool(m) and self.type_fits(d, strip_top_const(cpp_type(m.group(1))), Demangler(name.name[4:]).type())
        except (Mangled, TypeError):
            return False

    def identical(self, d, name):
        """Whether d and a Mac name are one function beyond doubt: same parameters, same const-ness, no template."""
        if name.template or getattr(d, "tparams", ()) or d.params is None or name.params is None:
            return False
        return d.const == name.const and len(d.params) == len(name.params) and not self.type_problems(d, name)

    # -- `null` and `inlined`

    def windows(self, version):
        if version not in self.windows_symbols:
            self.windows_symbols[version] = Windows(self.repo, self.tree, version)
        return self.windows_symbols[version]

    def owners(self, version, symbol):
        """Windows addresses whose comments give this symbol, or its copy in another Mac module; None if none does."""
        claims = self.claimed_by[version]
        copies = [s for s in self.mac(version).by_raw[symbol.raw.lstrip(".")] if s.module != symbol.module]
        found = [claims[s.module, s.address] for s in (symbol, *copies) if (s.module, s.address) in claims]
        return set().union(*found) if found else None

    def lookup(self, version, scope, name, function, c_linkage=None):
        """Mac symbols of this very class and name. c_linkage: whether ours is `extern "C"`, as far as is known."""
        out = []
        for s in self.mac(version).named(name, function):
            mac = s.name
            if function and mac.name != name and not (name == "__op" and mac.name.startswith("__op")):
                continue
            if not function and mac.name != name or bool(scope) != bool(mac.scope) or scope and not same_scope(scope, mac.scope):
                continue
            if not scope and not c_linkage:
                # A bare C name: MD5's Encode is not our Encode(char const*, char*, int), MoreFiles' DeleteDirectory not ours.
                if mac.params is None and (s.module in FOREIGN_MODULES or function and f"_{name}" in self.windows(self.win_of[version]).raw):
                    continue
            out.append(s)
        return out

    def candidates(self, d, version):
        """(unclaimed Mac symbols of this very class::name, unclaimed symbols of a similar name or class)"""
        mac = self.mac(version)
        scope = [base_name(p) for p in d.scope]
        special = d.name.startswith("__")
        exact = [s for s in self.lookup(version, d.scope, d.name, True)
                 if self.owners(version, s) is None and (self.compatible(d, s) or d.scope and not special)]
        if special or exact or d.name.startswith("fn_"):
            return exact, []
        named = [s for s in mac.by_method.get(d.name.lower(), ()) if s.function]
        if not d.scope:  # a file static here, a class's static there
            return exact, [s for s in named if len(named) <= 2 and len(d.name) >= 10 and s.name.name == d.name and s.name.scope
                           and s.module in GAME_MODULES and self.compatible(d, s) and self.owners(version, s) is None]
        near = [s for s in named if not same_scope(d.scope, s.name.scope) and s.name.name.lower() == d.name.lower()
                and s.module in GAME_MODULES and self.compatible(d, s) and self.owners(version, s) is None
                and s.name.scope and (similar(scope[-1], base_name(s.name.scope[-1])) or (len(named) <= 2 and len(d.name) >= 10))]
        if not near and len(d.name) >= 5:
            # ProcessAll here, Process there: one name extends the other in a similar class.
            low = d.name.lower()
            for suffix in ("all", "inline", "s"):
                other = low[:-len(suffix)] if low.endswith(suffix) else low + suffix
                for s in mac.by_method.get(other, ()):
                    if (s.name.scope and similar(scope[-1], base_name(s.name.scope[-1])) and self.owners(version, s) is None
                            and not s.name.template and self.compatible(d, s)):
                        near.append(s)
        return exact, near

    def check_absent(self, source, line, d, version, word, edited):
        """A `null` or `inlined` comment: Mac must have neither the declaration's name nor the Windows symbol's."""
        m = source.comments[line]
        address = m.group("waddr").lower()
        text = d.head if d else source.lines[line].strip() if line < len(source.lines) else ""
        what = str(d) if d else text
        names = self.windows(m.group("win")).at(address) if m.group("win").startswith("BW1W") else []
        self.win_of[version] = m.group("win") if m.group("win").startswith("BW1W") else "BW1W120"
        same = [w for w, _ in names if d and w.name == d.name and same_scope(d.scope, w.scope)]
        hits = []  # (level, symbols)
        if d and d.kind in ("function", "data") and d.name not in BUILTIN | {"?"}:
            hits.append(self.judge(d, version, address, same[0] if same else None))
        if not same:
            # The declaration is unreadable or named otherwise. DLLs overlap: then the name has to be in the source line.
            others = [(w, code) for w, code in names if len(names) == 1 or w.name in re.findall(r"\w+", text)]
            for w, code in others:
                named = self.lookup(version, w.scope, w.name, code, w.c_linkage)
                found = [s for s in named if self.unowned(version, s, address)]
                fits = [s for s in found if d and d.kind == "function" and self.compatible(d, s)]
                sure = bool(fits) or len({s.raw for s in named}) == 1
                if d and d.kind == "function" and d.name == w.name:
                    # Another class's method, inherited or folded with ours by the linker: ours may well be missing.
                    found, sure = fits, False
                hits.append(("error" if sure else "review", fits or found) if found else (None, []))
            if d is None and not others:
                self.report("review", "unparsed", source.path, line, f"`{source.lines[line - 1].strip()}`: cannot tell what `{what}` is", edited)
        level, found = min(hits, key=lambda hit: ("error", "review", None).index(hit[0]), default=(None, []))
        if level:
            self.report(level, "false-null", source.path, line,
                        f"{what} says `{version} {word}`, but Mac has " + ", ".join(self.show(s) for s in found[:3]), edited)
        elif d and d.kind in ("function", "data"):
            near = self.candidates(d, version)[1] if d.kind == "function" else [
                s for s in self.mac(version).named(d.name, False) if len(d.name) >= 5 and s.name.name == d.name
                and bool(s.name.scope) != bool(d.scope) and s.module in GAME_MODULES and self.owners(version, s) is None]
            if near:
                self.report("review", "moved", source.path, line,
                            f"{d} says `{version} {word}`; unclaimed on Mac: " + ", ".join(self.show(s) for s in near[:3]), edited)

    def unowned(self, version, symbol, address):
        """Whether no comment gives the symbol, or only another one of the same Windows address."""
        owners = self.owners(version, symbol)
        return owners is None or bool(re.fullmatch(r"[0-9a-f]{8}", address)) and address in owners

    def judge(self, d, version, address, windows):
        """("error"|"review"|None, Mac symbols that say a `null` or `inlined` on d is false)"""
        function = d.kind == "function"
        found = self.lookup(version, d.scope, d.name, function, windows.c_linkage if windows else getattr(d, "c_linkage", None))
        if not function:
            found = [s for s in found if d.scope or self.unowned(version, s, address)]
            return ("error" if found else None), found
        # A symbol another comment gives is that one's overload, unless class and signature are the very same.
        free = [s for s in found if self.unowned(version, s, address) or d.scope and self.identical(d, s.name)]
        overloads = [o for _, o in self.declarations.get((tuple(base_name(p) for p in d.scope), d.name), ()) if o is not d]
        others = [o for o in overloads if (o.params, o.const) != (d.params, d.const)]
        fits = [s for s in free if self.compatible(d, s)
                and (self.identical(d, s.name) or not any(self.identical(o, s.name) for o in others))]
        if fits:
            instances = [s for s in fits if s.name.template]
            if len(instances) < len(fits):
                return "error", [s for s in fits if not s.name.template]
            args = [template_args(p) for p in windows.scope if "<" in p] if windows else []
            if args:  # the comment's address is one instance: Mac has to have that one
                own = [s for s in instances if [template_args(p) for p in s.name.scope if "<" in p] == args]
                return ("error", own) if own else ("review", instances)
            return "error", instances
        special = d.name.startswith("__")
        if not free or special or getattr(d, "tparams", ()) or d.template or any(s.name.template for s in free):
            return None, []
        if len({s.raw for s in found}) == 1 and not others:
            # The only one of its name on either side: the same function with a wrong signature.
            ours, mac = d.params or [], free[0].name.params or []
            short = min(len(ours), len(mac))
            if d.scope or free[0].module not in FOREIGN_MODULES and short and ours[:short] == mac[:short]:
                return "error", free
        return ("review", free) if d.scope and len(free) <= 2 and not others else (None, [])

    # -- definitions and bodies

    def find_declaration(self, d):
        """The header (or forward) declaration of a .cpp definition: (source, Decl) or None."""
        options = self.declarations.get((tuple(base_name(p) for p in d.scope), d.name), [])
        options = [o for o in options if o[1] is not d]
        same = [o for o in options if o[1].params == d.params and o[1].const == d.const]
        return (same or (options if len(options) == 1 else [None]))[0]

    def check_definition(self, d, added, deleted, head_edited):
        if d.body is None:
            return
        found = self.find_declaration(d)
        if found and found[1].comments:
            source, decl = found
            if head_edited and decl.start not in self.touched.get(source.path, ((), ()))[0]:
                for line in decl.comments:
                    if line not in self.touched.get(source.path, ((), ()))[0]:
                        self.check_comment(source, line, decl, False, True)
            self.check_body(d, added, deleted, decl.comments, source)
        elif d.comments:
            self.check_body(d, added, deleted, d.comments)

    def check_body(self, d, added, deleted, comments, source=None):
        if self.args.no_callees or d.body is None:
            return
        own = self.source(d.path)
        code = own.text.split("\n") if not hasattr(own, "code") else own.code
        own.code = code
        lines = range(d.start, d.end + 1)
        if not any((n in added and code[n - 1].strip(" \t{}")) or (n in deleted and n < d.end) for n in lines):
            return
        source = source or own
        for line in comments:
            version, word, module = self.slot(source.comments[line])
            if word is None or word in WORDS:
                continue
            mac = self.mac(version)
            symbol = next((s for s in mac.by_address.get((module, int(word, 16)), ()) if s.function and s.size), None)
            if symbol:
                self.compare_calls(d, mac, symbol)
            return

    def compare_calls(self, d, mac, symbol):
        result = mac.callees(symbol)
        if result is None:
            self.skipped_callees = getattr(self, "skipped_callees", 0) + 1
            return
        callees, indirect, unknown = result
        body = d.head[d.head.find("("):] + d.body
        names = set(re.findall(r"[A-Za-z_]\w*", body))
        missing, minor = [], []
        mac_methods = set()
        for raw, count in callees.items():
            name = MacName(raw)
            mac_methods.add(name.name)
            label = str(name) + (f" x{count}" if count > 1 else "")
            if name.name == "__ct":
                cls = base_name(name.scope[-1]) if name.scope else ""
                if cls not in names and d.name != "__ct":
                    copy = name.params and len(name.params) == 1 and cls in name.params[0]
                    if name.template or not name.params or copy:
                        minor.append(label)
                    else:
                        missing.append((cls, label))
            elif RUNTIME.match(raw) or name.name.startswith("__"):
                continue
            elif name.name not in names and name.name != d.name:
                if name.template:
                    minor.append(label)
                else:
                    missing.append((name.name, label))
        extra = []
        seen = set()
        for m in CALL.finditer(d.body):
            name, qualified = m.group("name"), bool(m.group("qual"))
            before = d.body[:m.start()].rstrip()
            if (name in KEYWORDS or name in seen or name.startswith("~") or name in mac_methods or name.isupper()
                    or re.fullmatch(r"[A-Z][A-Z0-9_]+", name)):
                continue
            seen.add(name)
            if re.search(r"(?:[\w>*&]\s+|[*&])$", d.body[:m.start()]) and re.search(r"[\w>*&]$", before) and not re.search(
                    r"\b(?:return|else|case|new|and|or|not)$|&&$|\*\s*$|&$", before):
                continue  # a declaration: `Foo name(...)`
            if not qualified and name in self.virtuals:
                continue
            symbols = [s for s in mac.by_method.get(name.lower(), ()) if s.name.name == name]
            if symbols and (qualified or not any(s.name.template for s in symbols)):  # Get, Set...: receiver unknown
                extra.append(f"{m.group('qual')}{name}")
        self.bodies.append((d, symbol, names, missing, minor, extra, indirect, unknown))

    def report_calls(self):
        """Callee differences, once calls that sit inside an inline or macro our body does use are set aside."""
        inside = self.inline_users({name for body in self.bodies for name, _ in body[3]})
        for d, symbol, names, missing, minor, extra, indirect, unknown in self.bodies:
            # An inline that Mac has out of line and yet does not call is no explanation, but a likely wrong call.
            wrong = {name.split("::")[-1] for name in extra}
            reached = lambda name: any(user in names - wrong or user in reach for user in inside.get(name, ()))
            reach = set()
            while True:
                more = {name for name in inside if name not in reach and reached(name)}
                if not more:
                    break
                reach |= more
            copies = [(name, label) for name, label in missing if name in MAP_COORDS_COPY]
            if {name for name, _ in copies} == MAP_COORDS_COPY:
                missing = [entry for entry in missing if entry not in copies]
                minor = minor + ["MapCoords copy"]
            minor = minor + [label for name, label in missing if name in reach]
            missing = [label for name, label in missing if name not in reach]
            parts = []
            if missing:
                parts.append("Mac calls, ours does not: " + ", ".join(missing))
            if extra:
                parts.append("ours calls, Mac does not: " + ", ".join(extra))
            if minor and self.args.verbose:
                parts.append("inside an inline or macro of ours, or a container/copy helper: " + ", ".join(minor))
            tail = f" [{indirect} virtual, {unknown} unresolved Mac calls]" if unknown else f" [{indirect} virtual Mac calls]"
            text = f"{d} ({symbol.address:08x})" + "".join(f"\n        {p}" for p in parts) + ("" if not extra else tail)
            entry = (d.path, d.start, "callees", text)
            if entry not in self.reviews:
                (self.reviews if missing or extra else self.notes).append(entry)

    def inline_users(self, wanted):
        """{function: inline functions, macros and file statics of ours whose bodies call it}, three levels deep."""
        inside, done = defaultdict(set), set()
        for _ in range(3):
            wanted = {w for w in wanted if w not in done}
            if not wanted:
                break
            done |= wanted
            pattern = r"\b(" + "|".join(sorted(wanted)) + r")\s*\("
            hits = defaultdict(list)
            for hit in self.tree.grep("-n", "-E", pattern, paths=("src/*.h", "include/*.h", *self.touched)):
                path, line, text = hit.split(":", 2)
                # A declaration is no call: keep lines that call something or sit in a macro.
                if ours(path):
                    hits[path].append((int(line), set(re.findall(pattern, strip_line_comment(text)))))
            self.tree.load(hits)
            wanted = set()
            for path, lines in hits.items():
                raw = self.tree.text(path).split("\n")
                bodies = None
                for line, names in lines:
                    at = line
                    while at > 1 and raw[at - 2].rstrip().endswith("\\"):
                        at -= 1
                    macro = re.match(r"\s*#\s*define\s+(\w+)", raw[at - 1])
                    if macro:
                        users = {macro.group(1)}
                    else:
                        if bodies is None:
                            bodies = [d for d in self.source(path).decls if d.body]
                        users = {base_name(d.scope[-1]) if d.name == "__ct" and d.scope else d.name
                                 for d in bodies if d.start <= line <= d.end}
                    for name in names:
                        inside[name] |= users - {name}
                    wanted |= {u for u in users if not u.startswith("__")}
        return inside

    def collect_defines(self, path, added):
        source = self.source(path)
        for line, text in enumerate(source.lines, 1):
            m = re.match(r"\s*#\s*define\s+(\w+)(\(?)\s*(.*)", text) if line in added else None
            if m and not m.group(1).endswith("_INCLUDED_H") and (m.group(3) or m.group(2)):
                self.checklist.append(("define", path, line, f"{m.group(1)}{m.group(2) and '(...)'} {m.group(3)}".strip()))

    # -- whole-tree context

    def prepare(self):
        claims = defaultdict(set)
        with ThreadPoolExecutor() as pool:
            grep = pool.submit(self.tree.grep, "-h", "-o", "-E", r"(BW1W[0-9CI]+ [0-9a-z]+ )?BW1M(CI)?119 [0-9a-f]{8}( \([^)]*\))?")
            typedefs = pool.submit(self.tree.grep, "-h", "-E", r"^\s*typedef\b.*;")
            virtual = pool.submit(self.tree.grep, "-h", "-o", "-E", r"\bvirtual\b[^(]*\(")
            versions = ["BW1M119"]
            loads = [pool.submit(self.mac, v) for v in versions]
            self.tree.load(self.touched)
            for load in loads:
                load.result()
            for hit in grep.result():
                m = re.match(r"(?:BW1W\S+ (\S+) )?(BW1M\S+) (\S+)(?: \((.*)\))?", hit)
                key = m.group(4) if m.group(4) in self.mac("BW1M119").modules or m.group(2) != "BW1M119" else None, int(m.group(3), 16)
                claims[m.group(2)].add(key)
                self.claimed_by[m.group(2)].setdefault(key, set()).add(m.group(1))
            for hit in typedefs.result():
                m = re.search(r"\(\s*(?:\w+\s*)?\*\s*(\w+)\s*\)\s*\(|(\w+)\s*(?:\[[^\]]*\])?\s*;", strip_line_comment(hit))
                if m:
                    self.typedefs.add(m.group(1) or m.group(2))
            self.virtuals = {m.group(1) for m in (re.search(r"(\w+)\s*\($", hit) for hit in virtual.result()) if m}
        self.claims = claims

        # Headers that declare what the touched .cpp files define.
        self.declarations = defaultdict(list)
        wanted = set()
        for path in self.touched:
            for d in self.source(path).decls:
                if d.body and d.scope and not path.endswith(CPP[:3]):
                    wanted.add(base_name(d.scope[0]))
        paths = set(self.touched)
        if wanted and not self.args.all:
            names = "|".join(sorted(wanted))
            paths |= {p for p in self.tree.grep("-l", "-E", rf"^\s*(class|struct)\s+(\w+\s+)?({names})\s*(:|\{{|$)") if ours(p)}
        self.tree.load(paths)
        for path in sorted(paths):
            source = self.source(path)
            for d in source.decls:
                if d.kind == "function" and (d.comments or d.body is None):
                    self.declarations[tuple(base_name(p) for p in d.scope), d.name].append((source, d))

    def run(self):
        self.prepare()
        for path in sorted(self.touched):
            self.check_file(path)
        self.report_calls()
        seen = {(path, line, kind) for path, line, kind, _ in self.errors + self.reviews}
        self.untouched = [e for e in self.untouched if e[:3] not in seen]


def words(name):
    return [w.lower() for w in re.findall(r"[A-Z]+(?=[A-Z][a-z])|[A-Z]?[a-z]+|[A-Z]+|\d+", name)]


def similar(a, b):
    """Two class names that share their leading words (PSysSound, PSysSoundsInterface), or one contains the other."""
    if a.lower().lstrip("g") == b.lower().lstrip("g"):
        return True
    short, long_ = sorted((a.lower(), b.lower()), key=len)
    if len(short) >= 5 and short in long_:
        return True
    x, y = words(a), words(b)
    common = 0
    for p, q in zip(x, y):
        if p != q and p.rstrip("s") != q.rstrip("s"):
            break
        common += 1
    return common >= 2 and common >= min(len(x), len(y))


# ---------------------------------------------------------------- main

def print_entries(title, entries, limit=None):
    if not entries:
        return
    entries = sorted(entries)
    print(f"{title} ({len(entries)})")
    for path, line, kind, text in entries[:limit]:
        print(f"  {path}:{line}: {kind}: {text}")
    if limit is not None and len(entries) > limit:
        print(f"  ... {len(entries) - limit} more")


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--repo", type=Path, default=REPO, help="checkout to check (default: the one this lies in)")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--base", default="origin/main", help="working tree against its merge base with this ref (default origin/main)")
    group.add_argument("--commit", help="one commit against its first parent")
    group.add_argument("--range", help="A..B: revision B against A (A...B: against their merge base)")
    group.add_argument("--all", action="store_true", help="every line of the working tree")
    parser.add_argument("--strict", action="store_true", help="review items fail too")
    parser.add_argument("--no-callees", action="store_true", help="skip the comparison of function bodies")
    parser.add_argument("-v", "--verbose", action="store_true", help="list untouched faults and container helpers too")
    args = parser.parse_args()
    start = time.monotonic()

    repo = args.repo.resolve()
    if not (repo / "config" / "BW1M119" / "symbols.txt").is_file():
        parser.error(f"not a bw1-decomp checkout: {repo}")
    main_checkout = Path(git(repo, "rev-parse", "--path-format=absolute", "--git-common-dir").strip()).parent

    if args.commit:
        new = git(repo, "rev-parse", "--verify", args.commit + "^{commit}").strip()
        old, what = new + "^", f"commit {new[:8]}"
    elif args.range:
        m = re.fullmatch(r"(.+?)(\.{2,3})(.+)", args.range)
        if not m:
            sys.exit("--range wants A..B or A...B")
        old, new = (git(repo, "rev-parse", "--verify", m.group(k) + "^{commit}").strip() for k in (1, 3))
        if m.group(2) == "...":
            old = git(repo, "merge-base", old, new).strip()
        what = args.range
    else:
        old, new = git(repo, "merge-base", args.base, "HEAD").strip(), None
        what = f"working tree vs merge-base({args.base})"
    if args.all:
        touched, what = {}, "whole tree"
        for path in git(repo, "ls-files", "--", "src", "include").splitlines():
            if ours(path) and (repo / path).is_file():
                touched[path] = (range(1, 1 << 30), ())
    else:
        touched = changed_lines(repo, old, new)
    if not touched:
        print(f"mac-crosscheck: {what}: no changed sources. PASS ({time.monotonic() - start:.1f}s)")
        return 0

    checker = Checker(repo, Tree(repo, new), touched, args, main_checkout)
    checker.run()

    print_entries("ERROR", checker.errors)
    print_entries("REVIEW", checker.reviews)
    if args.verbose:
        print_entries("UNTOUCHED faults in the same files", checker.untouched)
        print_entries("CONTAINER HELPERS", checker.notes)
    elif checker.untouched:
        units = {Path(p).stem.lower() for p in touched if p.endswith((".cpp", ".c"))}
        own = [e for e in checker.untouched if Path(e[0]).stem.lower() in units and e[2] in ("false-null", "bad-address", "name")
               or "pointer vs reference" in e[3]]
        print(f"UNTOUCHED: {len(checker.untouched)} fault(s) on unedited lines of these files (-v lists all)"
              + ("; first of the unit's own:" if own else ""))
        for path, line, kind, text in sorted(own)[:6]:
            print(f"  {path}:{line}: {kind}: {text}")
    if getattr(checker, "skipped_callees", 0):
        print(f"SKIPPED: callee check of {checker.skipped_callees} function(s), no Mac binary ({', '.join(MAC_BINARY.values())})")
    if checker.checklist:
        print("CHECKLIST for the PR description: names Mac cannot confirm")
        for kind, path, line, text in checker.checklist:
            print(f"  {'Mac null' if kind == 'null' else '#define '}  {text}  ({path}:{line})")
    failed = bool(checker.errors) or (args.strict and bool(checker.reviews))
    print(f"mac-crosscheck: {what}: {len(touched)} file(s), {len(checker.errors)} error(s), {len(checker.reviews)} review item(s)."
          f" {'FAIL' if failed else 'PASS'} ({time.monotonic() - start:.1f}s)")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
