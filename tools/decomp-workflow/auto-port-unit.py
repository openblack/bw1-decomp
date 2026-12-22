#!/usr/bin/env python3
"""Port one unit's symbols, padding rows and marks to all five game versions.

  python tools/decomp-workflow/auto-port-unit.py --unit HelpSpirit
  python tools/decomp-workflow/auto-port-unit.py --unit HelpSpirit --apply [--flip-matching] [--verify]
  python tools/decomp-workflow/auto-port-unit.py --repo path/to/worktree --unit HelpSpirit

Without --apply nothing is written: it prints what it would do per version, with the exact padding.txt rows and
renames. What needs a compiled object (labels, comdat marks, changed decorations, extra functions) is then only
listed as a pass that --apply will run.

--apply works on config/ and configure.py of the checkout, in this order:
  1. snapshot those files; check the unit's splits in every version (a missing one comes from version-backport)
  2. copy BW1W120's names to fn_/lbl_/data_ placeholders whose bytes agree (version-backport `names`). For a DLL unit
     the same rules read the module's own symbols.txt, splits.txt and image, and what paired code refers to counts too
  3. with --flip-matching: NonMatching -> Matching in configure.py
  4. per version: configure and split, compile the one object (ninja -j 2), take over BW1W120's
     decoration where our object defines it, name the placeholders that are one of our functions byte for byte, relabel
     initializers and funclets, mark shared COMDATs, list the extra functions. mark-shared-comdats.py does not see a
     unit that is linked from a static library (LH3DLib, LHDLL, LHFile, LHLib, ...): this script marks those itself.
     A shared COMDAT of ours (inline function, vftable, RTTI, string, __real@) without a row of its name is looked up in
     the image, through the code that refers to it or by its bytes, and the placeholder there gets the name, in another
     unit's range too if this unit is Matching. What is left without a row is an ATTENTION line
  5. padding.txt rows for the stale bytes SafeDisc left behind this unit's functions (BW1W120, BW1W130)
  6. undo every symbols.txt change outside the unit's split ranges, but for step 4's `comdat` marks and COMDAT names,
     and the rows the dtk split adds; sort the tables
  7. with --verify: run-gates.py, then in every version what CI builds, `ninja all_source build/<V>/ok` (all sources
     compiled, all linked images checked against build.sha1). That takes long: by default it is left to you or to CI
If a step fails, or a file ends up changed that should not be, everything is put back as it was. The changes that were
undone are kept as a patch in build/auto-port, beside the log. Files are replaced whole, never half written. Don't edit
config/ or configure.py while it runs. If it is killed, `--recover` puts the files back.

The checkout has to be set up as docs/getting_started.md says: orig/ with every version's files, and one `ninja` run,
which downloads the compilers and tools. A linked worktree uses the main checkout's build/tools and build/compilers if
it has none. The other versions are configured in the checkout one after the other; the one it was configured for comes
last.

A dry run lists the comdat marks and /GR hints of a static-library or DLL unit from the checkout's compiled object of
the version, if there is one.

Names come from BW1W120, or, for a unit it does not have (Joypad, LHRedirectFileAccess), from Creature Isle; the versions
without the unit are then left alone.

Exit status: 0 done, nothing left to look at; 1 done, but read the ATTENTION lines; 2 stopped, nothing changed.
"""

import argparse
import atexit
import bisect
from collections import Counter, defaultdict
import contextlib
import functools
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import re
import shutil
import signal
import struct
import subprocess
import sys
import tempfile
import time
import traceback

try:
    import msvcrt
except ImportError:
    msvcrt = None
    import fcntl

sys.dont_write_bytecode = True

REPO = Path(__file__).resolve().parents[2]
GATES = Path(__file__).resolve().with_name("run-gates.py")
EXE = ".exe" if os.name == "nt" else ""
SOURCE_VERSION = "BW1W120"  # main() sets another one for a unit BW1W120 does not have
SOURCE_ORDER = ["BW1W120", "BW1WCI", "BW1W130", "BW1W110", "BW1W100"]
VERSIONS = ["BW1W100", "BW1W110", "BW1W120", "BW1W130", "BW1WCI"]
PADDING_VERSIONS = ["BW1W120", "BW1W130"]
JOBS = 2
STEP_TIMEOUT = 1800
VERIFY_TIMEOUT = 7200
RUN = 16  # functions are aligned to this, so stale bytes end at a multiple of it
NOP, INT3 = 0x90, 0xCC

SPLIT_LINE = re.compile(r"^\s+(\S+)\s+start:0x([0-9A-Fa-f]+)\s+end:0x([0-9A-Fa-f]+)")
PLACEHOLDER = re.compile(r"^(?:fn|lbl|data|pad|gap|jumptable|sub|func)_(?:0x|\d\d_)?[0-9A-Fa-f]{6,8}(?:_\w+)?$")
# Names cl or the relabel passes give per unit; a compiled one without a partner is not a function of the source.
LABEL = re.compile(r"^_?\$[A-Z]+_?\w+$|^_?\?\$S\d+@|^__ehhandler|^__unwindfunclet")


class PortError(RuntimeError):
    """A step that failed: --apply rolls back."""


# --- output ------------------------------------------------------------------------------------------------------

_attention = []


def say(text=""):
    print(text, flush=True)


def attention(text):
    """Something a person or agent has to look at; the run goes on."""
    _attention.append(text)
    say(f"  ATTENTION: {text}")


def listing(lines, limit=60, indent="    "):
    for line in lines[:limit]:
        say(indent + line)
    if len(lines) > limit:
        say(f"{indent}... {len(lines) - limit} more")


# --- processes ---------------------------------------------------------------------------------------------------

def temp_dir(worktree):
    """The checkout's own TEMP for the compilers: cl 6 names its temporary files by process ID, so builds that share a
    folder can take each other's files, and it fails on a long path."""
    path = Path(tempfile.gettempdir()) / ("bw1-" + hashlib.sha256(str(worktree).lower().encode("utf-8")).hexdigest()[:8])
    path.mkdir(parents=True, exist_ok=True)
    return path


def state_dir(worktree):
    """Where the snapshot, the log and undone changes are kept: git ignores build/."""
    return worktree / "build" / "auto-port"


def shared(worktree, name):
    """build/tools or build/compilers: the checkout's, else the main checkout's if this is a linked worktree; or None."""
    result = subprocess.run(["git", "-C", str(worktree), "rev-parse", "--path-format=absolute", "--git-common-dir"], capture_output=True, text=True)
    roots = [worktree] + ([Path(result.stdout.strip()).parent] if result.returncode == 0 else [])
    return next(((root / "build" / name).resolve() for root in roots if (root / "build" / name).is_dir()), None)


class Shell:
    """Runs the repository's tools in the checkout with its own TEMP."""

    def __init__(self, worktree, log=None):
        self.root = worktree
        self.log = log
        temp, tools = str(temp_dir(worktree)), shared(worktree, "tools")
        atexit.register(shutil.rmtree, temp, ignore_errors=True)
        self.env = dict(os.environ, TEMP=temp, TMP=temp, TMPDIR=temp, PYTHONDONTWRITEBYTECODE="1", PYTHONIOENCODING="utf-8")
        if tools:
            self.env.setdefault("OBJDIFF_CLI", str(tools / f"objdiff-cli{EXE}"))
        for name in ("CL", "_CL_", "GIT_DIR", "GIT_WORK_TREE", "GIT_INDEX_FILE"):
            self.env.pop(name, None)

    def run(self, argv, good=(0,), timeout=STEP_TIMEOUT, echo=False):
        """-> (exit code, output). An exit code not in `good` raises (None: any will do)."""
        argv = [str(word) for word in argv]
        process = subprocess.Popen(argv, cwd=self.root, env=self.env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT, start_new_session=os.name != "nt")
        try:
            raw = process.communicate(timeout=timeout)[0]
        except BaseException as error:
            # The tree, by the PID started here: Ninja's compilers would go on writing during the rollback.
            if os.name == "nt":
                subprocess.run(["taskkill", "/T", "/F", "/PID", str(process.pid)], capture_output=True)
            else:
                os.killpg(process.pid, signal.SIGKILL)
            process.wait()
            if isinstance(error, subprocess.TimeoutExpired):
                raise PortError(f"no end after {timeout}s: {' '.join(argv)[:200]}") from None
            raise
        output = raw.decode("utf-8", errors="replace").replace("\r\n", "\n")
        if self.log:
            with self.log.open("a", encoding="utf-8") as stream:
                stream.write(f"\n$ {' '.join(argv)}\n{output}[exit {process.returncode}]\n")
        if echo:
            say(output.rstrip())
        if good is not None and process.returncode not in good:
            tail = "\n".join("      " + line for line in output.splitlines()[-15:])
            raise PortError(f"exit {process.returncode}: {' '.join(argv)[:200]}\n{tail}")
        return process.returncode, output

    def python(self, script, *args, **options):
        return self.run([sys.executable, script, *args], **options)

    def git(self, *args, good=(0,)):
        return self.run(["git", *args], good=good)[1]


# --- the worktree ------------------------------------------------------------------------------------------------

def check_worktree(path):
    """The root of the checkout a path is in."""
    if not path.is_dir():
        raise PortError(f"no such directory: {path}")
    result = subprocess.run(["git", "-C", str(path), "rev-parse", "--path-format=absolute", "--show-toplevel"], capture_output=True, text=True)
    root = Path(result.stdout.strip() or path).resolve()
    if result.returncode or not (root / "configure.py").is_file() or not (root / "config" / SOURCE_VERSION).is_dir():
        raise PortError(f"not a bw1-decomp checkout: {path}")
    return root


def lock(stream, take):
    """Take the lock of an open file (OSError if another process has it) or give it back."""
    stream.seek(0)
    if msvcrt:
        msvcrt.locking(stream.fileno(), msvcrt.LK_NBLCK if take else msvcrt.LK_UNLCK, 1)
    else:
        fcntl.flock(stream, fcntl.LOCK_EX | fcntl.LOCK_NB if take else fcntl.LOCK_UN)


@contextlib.contextmanager
def only_one(worktree):
    """One --apply per checkout. The system drops the lock when the process ends, however it ends."""
    directory = state_dir(worktree)
    directory.mkdir(parents=True, exist_ok=True)
    with (directory / "lock").open("a+") as stream:
        try:
            lock(stream, True)
        except OSError:
            raise PortError(f"another auto-port-unit.py --apply is running on {worktree}") from None
        try:
            yield
        finally:
            lock(stream, False)


class Snapshot:
    """The files --apply may touch, kept in memory and on disk (for --recover)."""

    def __init__(self, worktree, files):
        self.root = worktree
        self.files = files

    @staticmethod
    def names(worktree):
        found = [worktree / "configure.py", *(p for p in (worktree / "config").rglob("*") if p.is_file())]
        return sorted(p.relative_to(worktree).as_posix() for p in found)

    @staticmethod
    def place(worktree):
        return state_dir(worktree) / "snapshot"

    @classmethod
    def take(cls, worktree):
        files = {name: (worktree / name).read_bytes() for name in cls.names(worktree)}
        place = cls.place(worktree)
        if place.exists():
            raise PortError(f"an earlier run was cut short: run --recover first ({place})")
        partial = place.with_name(place.name + ".partial")
        shutil.rmtree(partial, ignore_errors=True)
        for name, data in files.items():
            target = partial / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
        os.replace(partial, place)  # a snapshot under its final name is whole
        return cls(worktree, files)

    @classmethod
    def load(cls, worktree):
        place = cls.place(worktree)
        if not place.is_dir():
            return None
        return cls(worktree, {p.relative_to(place).as_posix(): p.read_bytes() for p in place.rglob("*") if p.is_file()})

    def changed(self):
        """Names of the files that are not as they were, new and deleted ones included."""
        now = set(self.names(self.root))
        return sorted(name for name in now | self.files.keys()
                      if name not in now or name not in self.files or (self.root / name).read_bytes() != self.files[name])

    def restore(self, names=None):
        """Put files back. They get a new mtime, so that Ninja splits again instead of trusting its output."""
        done = []
        for name in self.changed() if names is None else names:
            path = self.root / name
            if name in self.files:
                path.parent.mkdir(parents=True, exist_ok=True)
                write_bytes(path, self.files[name])
            else:
                path.unlink(missing_ok=True)
            done.append(name)
        return done

    def drop(self):
        shutil.rmtree(self.place(self.root), ignore_errors=True)


def fingerprint(shell):
    """State of everything outside config/ and configure.py: a step must not change it."""
    where = ["--", ".", ":(exclude)config", ":(exclude)configure.py"]
    text = shell.git("status", "--porcelain=v1", "--untracked-files=all", *where) + shell.git("diff", "HEAD", *where)
    return hashlib.sha256(text.encode("utf-8", errors="replace")).hexdigest()


def read_text(path):
    return path.read_bytes().decode("utf-8", errors="surrogateescape").replace("\r\n", "\n")


def write_bytes(path, data):
    """Replace a file whole: a reader or a killed run never leaves half of it. The mtime is now, as with a plain write."""
    partial = path.with_name(f".{path.name}.auto-port.tmp")
    try:
        partial.write_bytes(data)
        for attempt in range(20):
            try:
                os.replace(partial, path)
                return
            except PermissionError:  # an indexer or a virus scanner has it open for a moment
                if attempt == 19:
                    raise
                time.sleep(0.1)
    finally:
        partial.unlink(missing_ok=True)


def write_text(path, text, like):
    """Write text with the line ends `like` (the file's earlier bytes) has. The repository's scripts write CRLF here."""
    if b"\r\n" in like:
        text = text.replace("\n", "\r\n")
    write_bytes(path, text.encode("utf-8", errors="surrogateescape"))


# --- configuration -----------------------------------------------------------------------------------------------

def load_module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


def split_ranges(path):
    """{unit: [(section, start, end)]} of a splits.txt."""
    units, current = defaultdict(list), None
    for line in read_text(path).splitlines():
        if line and not line[0].isspace():
            current = None if line.startswith("Sections:") else line.rstrip().removesuffix(":")
        elif current and (match := SPLIT_LINE.match(line)):
            units[current].append((match[1], int(match[2], 16), int(match[3], 16)))
    return dict(units)


class Unit:
    """A unit's name in splits.txt and the module it is in ("" for the executable, else LHAudio, ...)."""

    def __init__(self, worktree, wanted):
        wanted = wanted.replace("\\", "/").removeprefix("src/")
        wanted = re.sub(r"\.(cpp|c|o)$", "", wanted)
        found = set()
        for version in VERSIONS:
            for path in sorted((worktree / "config" / version).rglob("splits.txt")):
                module = path.parent.name if path.parent.name != version else ""
                for name in split_ranges(path):
                    stem = re.sub(r"\.(cpp|c)$", "", name)
                    if stem != name and (stem == wanted or stem.rsplit("/", 1)[-1] == wanted):
                        found.add((name, module))
        if not found:
            raise PortError(f"no splits.txt has a unit {wanted!r} (names are case-sensitive)")
        if len(found) > 1:
            raise PortError(f"{wanted!r} is ambiguous: {', '.join(sorted(name for name, _ in found))}")
        (self.split, self.module), = found
        self.stem = re.sub(r"\.(cpp|c)$", "", self.split)
        self.name = self.stem.rsplit("/", 1)[-1]
        self.source = f"src/{self.split}"

    def config(self, version):
        return Path("config") / version / self.module


class Symbols:
    """symbols.txt entries, parsed by the repository's own tools/symbols_txt.py."""

    def __init__(self, tools, text):
        self.rows = tools.symbols_txt.parse(text)

    def inside(self, ranges):
        return [s for s in self.rows if within(s, ranges)]


def within(symbol, ranges):
    return not symbol.is_extern and any(lo <= symbol.addr < hi for _, lo, hi in ranges)


class Tools:
    """The worktree's own modules: every rule and format comes from them."""

    def __init__(self, worktree):
        sys.path.insert(0, str(worktree / "tools"))
        self.root = worktree
        self.symbols_txt = importlib.import_module("symbols_txt")
        self.binary = importlib.import_module("decomp_binary")
        path = worktree / ".claude/skills/version-backport/backport.py"
        self.backport = load_module("backport", path) if path.is_file() else None
        self.modules = {}

    def backport_for(self, unit):
        """version-backport's rules over the files of the unit's module; for the executable, the module as it is."""
        if self.backport is None or not unit.module:
            return self.backport
        if unit.module not in self.modules:
            self.modules[unit.module] = module_backport(self, unit.module)
        return self.modules[unit.module]

    @functools.cached_property
    def comdats(self):
        return load_module("mark_shared_comdats", self.root / "tools/mark-shared-comdats.py")

    @functools.cached_property
    def link(self):
        return importlib.import_module("post_link_patch")


# --- DLL modules --------------------------------------------------------------------------------------------------

def module_image(root, version, module):
    """The path of a module's original DLL, from config.yml (its case differs between versions)."""
    text = read_text(root / "config" / version / "config.yml")
    base = re.search(r"^object_base:\s*(\S+)", text, re.M)
    for block in re.split(r"^- (?=object:)", text.partition("\nmodules:")[2], flags=re.M)[1:]:
        if re.search(rf"^\s+name:\s*{re.escape(module)}\s*$", block, re.M):
            return root / (base[1] if base else f"orig/{version}") / re.match(r"object:\s*(\S+)", block)[1]
    raise PortError(f"config/{version}/config.yml has no module {module}")


def module_backport(tools, module):
    """A second copy of backport.py that reads one DLL's symbols.txt, splits.txt and image. It cannot reach another
    module's or the executable's rows: every path it opens for a version is the module's."""
    backport = load_module(f"backport_{module}", tools.root / ".claude/skills/version-backport/backport.py")
    backport.symbols_path = lambda version: tools.root / "config" / version / module / "symbols.txt"
    backport.splits_path = lambda version: tools.root / "config" / version / module / "splits.txt"

    class ModuleImage(backport.Image):
        def __init__(self, version):  # as backport.Image, which only knows *-decrypted.exe
            self.struct, self.cache = struct, {}
            data = module_image(tools.root, version, module).read_bytes()
            header = struct.unpack_from("<I", data, 0x3C)[0]
            count = struct.unpack_from("<H", data, header + 6)[0]
            table = header + 24 + struct.unpack_from("<H", data, header + 20)[0]
            self.base = struct.unpack_from("<I", data, header + 24 + 28)[0]
            sections = [struct.unpack_from("<IIII", data, table + i * 40 + 8) for i in range(count)]
            image = bytearray(max(rva + max(virtual, size) for virtual, rva, size, _ in sections))
            for _, rva, size, raw in sections:
                if raw:  # .bss has no bytes in the file: offset 0 would copy the MZ header into it
                    image[rva:rva + size] = data[raw:raw + size].ljust(size, b"\0")
            self.image = bytes(image)

    backport.Image = ModuleImage
    return backport


def references(image, address, other, start, size):
    """(address here, address there) of every relocated field two bodies of the same code have at the same offset."""
    here, there = (i.image[a - i.base:a - i.base + size] for i, a in ((image, address), (other, start)))
    inside = lambda i, value: i.base <= value < i.base + len(i.image)  # noqa: E731
    for at in range(size - 3):
        words = [struct.unpack_from("<I", code, at)[0] for code in (here, there)]
        if at and here[at - 1] == there[at - 1] and here[at - 1] in (0xE8, 0xE9) \
                or at > 1 and here[at - 2:at] == there[at - 2:at] and here[at - 2] == 0x0F and 0x80 <= here[at - 1] <= 0x8F:
            words = [(word + begin + at + 4) & 0xFFFFFFFF for word, begin in zip(words, (address, start))]
        if inside(image, words[0]) and inside(other, words[1]):
            yield tuple(words)


def names_by_reference(backport, version, unit):
    """Placeholders of a DLL unit that code or data refers to where the same bytes in BW1W120 refer to a named symbol
    -> (renames, rows whose size differs). It tells apart what the bytes alone cannot: .bss, and twin functions.

    Taken only if both symbols lie in this unit, start where the reference points, and every reference agrees both ways."""
    data = {v: backport.VersionData(v) for v in (SOURCE_VERSION, version)}
    ranges = {v: backport.unit_ranges(v) for v in data}
    image, source = backport.Image(version), backport.Image(SOURCE_VERSION)
    here, there, pairs = {}, {}, set()
    for section in backport.NAMED_SECTIONS:
        sides = [backport.range_symbols(data[v], section, ranges[v].get((unit.split, section), [])) for v in (version, SOURCE_VERSION)]
        for known, symbols in zip((here, there), sides):
            known.update((s["addr"], (s, section)) for s in symbols)
        bss = section == ".bss"
        if not bss:
            pairs |= {(sides[0][i]["addr"], sides[1][j]["addr"])
                      for i, j in backport.align_verified(image, sides[0], source, sides[1], bss)}
    done, votes = set(), defaultdict(Counter)
    while pairs - done:
        for a, b in list(pairs - done):
            done.add((a, b))
            if image.same(here[a][0], source, there[b][0], False):
                for x, y in references(image, a, source, b, here[a][0]["size"]):
                    votes[x][y] += 1
        back = defaultdict(set)
        for x, found in votes.items():
            for y in found:
                back[y].add(x)
        agreed = {(x, next(iter(found))) for x, found in votes.items() if len(found) == 1 and len(back[next(iter(found))]) == 1}
        pairs |= {(x, y) for x, y in agreed if x in here and y in there and here[x][1] == there[y][1] != ".bss"
                  and image.same(here[x][0], source, there[y][0], False)}
    renames, unsized = [], []
    for x, y in sorted(agreed) if done else ():
        if x not in here or y not in there or here[x][1] != there[y][1]:
            continue
        mine, theirs, section = here[x][0], there[y][0], here[x][1]
        if not backport.is_placeholder(mine["name"]) or backport.is_placeholder(theirs["name"]) \
                or backport.VERSION_BOUND_RE.search(theirs["name"]):
            continue
        scope = re.search(r"\bscope:(\w+)", theirs["attrs"])
        row = {"from": mine["name"], "to": theirs["name"], "addr": f"{x:08X}", "file": unit.split, "sources": [SOURCE_VERSION],
               "scope": scope and scope[1], "sizes": (mine["size"], theirs["size"])}
        if image.same(mine, source, theirs, section == ".bss"):
            renames.append(row)
        else:
            unsized.append(row)
    return renames, unsized


def add_references(backport, version, unit, found):
    """Join names_by_reference() to what run_names() found for a DLL unit. They must not contradict each other."""
    renames, unsized = names_by_reference(backport, version, unit)
    held = {e["name"] for e in backport.VersionData(version).entries}
    byte_names = {r["addr"]: r for r in found["renames"]}
    listed = {r["addr"] for r in found["name_taken"]}
    for row in renames:
        old = byte_names.get(row["addr"])
        if old and old["to"] != row["to"]:
            attention(f"{version} 0x{row['addr'].lower()}: its bytes say {old['to']}, the code that uses it {row['to']}: not named")
            found["renames"].remove(old)
        elif old or row["addr"] in listed:
            continue
        elif row["to"] in held or row["to"] in {r["to"] for r in found["renames"]}:
            found["name_taken"].append(row)
        else:
            found["renames"].append(row)
    for row in unsized:
        if row["addr"] not in byte_names and row["to"] not in held:
            attention(f"{version} 0x{row['addr'].lower()}: {row['from']} is used where {SOURCE_VERSION} uses {row['to']}, but it is "
                      f"not the same (size {row['sizes'][0]:#x}, there {row['sizes'][1]:#x}): name it by hand")
    found["renames"].sort(key=lambda r: int(r["addr"], 16))


def module_renames(shell, tools, unit):
    """{old name: new name} of a DLL unit's symbols this branch renamed in BW1W120 from one real name to another. The old
    one is what the commit the branch left main at has at the same address."""
    if not unit.module:
        return {}
    name = (unit.config(SOURCE_VERSION) / "symbols.txt").as_posix()
    base = shell.git("merge-base", "HEAD", "origin/main").strip()
    split = split_ranges(tools.root / unit.config(SOURCE_VERSION) / "splits.txt")[unit.split]
    before, after = ({s.addr: s.name for s in Symbols(tools, text).inside(split) if not s.is_alias}
                     for text in (shell.git("show", f"{base}:{name}"), read_text(tools.root / name)))
    return {old: after[address] for address, old in before.items() if after.get(address, old) != old
            and not any(PLACEHOLDER.match(n) or LABEL.match(n) for n in (old, after[address]))}


def plan_module_renames(shell, tools, unit, version, ranges):
    """Rows of the unit that still have a name module_renames() lists -> [rename]. Only rows that are as main has them: one
    this branch or this run has named already has the name as BW1W120 uses it now, also if two names were exchanged."""
    renamed_to = module_renames(shell, tools, unit) if version != SOURCE_VERSION else {}
    if not renamed_to:
        return []
    name = (unit.config(version) / "symbols.txt").as_posix()
    base = shell.git("merge-base", "HEAD", "origin/main").strip()
    untouched = {(s.addr, s.name) for s in Symbols(tools, shell.git("show", f"{base}:{name}")).rows}
    rows = Symbols(tools, read_text(tools.root / name)).rows
    held = Counter(s.name for s in rows)
    plan = []
    for s in rows:
        if not within(s, ranges) or s.name not in renamed_to or (s.addr, s.name) not in untouched:
            continue
        new = renamed_to[s.name]
        if held[s.name] == 1 and not held[new]:
            plan.append({"address": s.addr, "addr": f"{s.addr:08X}", "from": s.name, "to": new})
        else:
            attention(f"{version} {s.addr:#010x}: still {s.name}, which this branch renamed to {new} in {SOURCE_VERSION}, but "
                      "another row here has that name (exchanged?): by hand")
    return plan


def source_version(worktree, unit):
    """The version the others are ported from: BW1W120, or the first in SOURCE_ORDER that has the unit."""
    def has(version):
        path = worktree / unit.config(version) / "splits.txt"
        return path.is_file() and unit.split in split_ranges(path)

    return next(version for version in SOURCE_ORDER if has(version))


# --- step 1: splits ----------------------------------------------------------------------------------------------

def audit_splits(tools, unit, flip):
    """-> ({version: ranges}, versions to split with version-backport). Raises if a split cannot be trusted."""
    present, to_split = {}, []
    for version in VERSIONS:
        path = tools.root / unit.config(version) / "splits.txt"
        units = split_ranges(path) if path.is_file() else {}
        ranges = units.get(unit.split)
        if ranges:
            for section, lo, hi in ranges:
                if lo >= hi:
                    raise PortError(f"{version}: {unit.split} has an empty {section} range {lo:#010x}-{hi:#010x}")
                clash = [f"{name} {s} {a:#010x}-{b:#010x}" for name, other in units.items() if name != unit.split
                         for s, a, b in other if a < hi and lo < b]
                if clash:
                    raise PortError(f"{version}: {unit.split} {section} {lo:#010x}-{hi:#010x} overlaps {', '.join(clash)}")
            present[version] = ranges
            say(f"  {version}: " + ", ".join(f"{s} {b - a:#x}" for s, a, b in ranges))
        elif SOURCE_VERSION != SOURCE_ORDER[0]:  # version-backport ports BW1W120's splits: it has nothing for this unit
            say(f"  {version}: not split, as in {SOURCE_ORDER[0]}: left alone (names come from {SOURCE_VERSION}). If the game has "
                "the unit there, split it by hand")
        elif unit.module or tools.backport is None:
            raise PortError(f"{version}: {unit.split} is not split and version-backport does not cover it: split it by hand")
        else:
            row = next((r for r in tools.backport.run_report(version) if r["file"] == unit.split), None)
            if row is None:
                raise PortError(f"{version}: version-backport does not know {unit.split}")
            sections = {name: s["status"] for name, s in row["sections"].items()}
            shown = f"version-backport says {row['status']} ({', '.join(f'{n} {s}' for n, s in sections.items())})"
            if not any(s["n_matched"] for s in row["sections"].values()):
                attention(f"{version}: {unit.split} is not split and none of its names is there. If the game has the "
                          "unit, split it by hand; a byte search shows whether it does")
            elif row["status"] == "clean" or row["status"] == "mixed" and not flip and "clean" in sections.values():
                say(f"  {version}: not split; {shown}: will apply")
                to_split.append(version)
                for name, s in row["sections"].items():
                    if s["status"] == "clean":
                        say(f"    + {name} {s['cand_start']:#010x}-{s['cand_end']:#010x}")
            else:
                raise PortError(f"{version}: {unit.split} is not split; {shown}"
                                + (", and --flip-matching needs clean" if row["status"] == "mixed" else "")
                                + f". See: backport.py diff-file {version} {unit.split}")
    return present, to_split


# --- step 2: names -----------------------------------------------------------------------------------------------

def cached_backport(backport):
    """backport.py reads every version's files on each call; this keeps them for the length of one step."""
    if not hasattr(backport, "original_loaders"):
        backport.original_loaders = (backport.VersionData, backport.Image)
        backport.Image.same = same_bytes
        backport.Image = functools.lru_cache(maxsize=None)(backport.original_loaders[1])
    backport.VersionData = functools.lru_cache(maxsize=None)(backport.original_loaders[0])
    return backport


def same_bytes(image, x, other, y, bss):
    """version-backport's Image.same(), but a field is only passed over if it is an address in both images. There, one
    is enough, so that `mov eax, "a string"; ret` can take the name of `mov eax, 1; ret`."""
    if x["size"] != y["size"] or not x["size"]:
        return False
    if bss:
        return True
    (ours, moved), (theirs, moved_too) = image.masked(x["addr"], x["size"]), other.masked(y["addr"], y["size"])
    return len(ours) == len(theirs) == x["size"] and all(
        a == b or (m and n) for a, b, m, n in zip(ours, theirs, moved, moved_too))


def names_from(backport, source, target, unit):
    everyone = backport.ALL_VERSIONS
    try:
        backport.ALL_VERSIONS = [source, target]
        return backport.run_names([target], apply=False, only=[unit.split])[target]
    finally:
        backport.ALL_VERSIONS = everyone


def plan_names(tools, unit, present, older=None):
    """{version: [rename]}: placeholders whose bytes are those of a symbol BW1W120 names, unless a third version
    gives them another name. older: {name before this branch: name now}, which is no other name."""
    older = older or {}
    plan = {}
    if tools.backport is None:
        say("  version-backport is missing: nothing copied")
        return plan
    backport = cached_backport(tools.backport_for(unit))
    for version in present:
        if version == SOURCE_VERSION:
            continue
        found = names_from(backport, SOURCE_VERSION, version, unit)
        if unit.module:
            add_references(backport, version, unit, found)
        others = defaultdict(dict)
        for source in present:
            if source not in (SOURCE_VERSION, version):
                other = names_from(backport, source, version, unit)
                for row in other["renames"] + other["name_taken"]:
                    others[int(row["addr"], 16)][source] = older.get(row["to"], row["to"])
        good = []
        for row in found["renames"]:
            address = int(row["addr"], 16)
            against = {v: n for v, n in others.pop(address, {}).items() if n != row["to"]}
            if not any(lo <= address < hi for _, lo, hi in present[version]):
                continue
            if against:
                attention(f"{version} {address:#010x}: {SOURCE_VERSION} says {row['to']}, "
                          + ", ".join(f"{v} says {n}" for v, n in against.items()) + ": not named")
            else:
                good.append({**row, "address": address})
        for row in found["name_taken"]:
            others.pop(int(row["addr"], 16), None)
            attention(f"{version} {row['addr']}: {row['from']} looks like {row['to']}, but another address has that name")
        for address, names in others.items():
            say(f"    not taken over, {SOURCE_VERSION} does not name it: {version} {address:#010x} {names}")
        plan[version] = good
        say(f"  {version}: {len(good)} placeholder(s) to name")
        listing([f"{r['address']:#010x} {r['from']} -> {r['to']}" for r in good])
    return plan


def rename_symbols(tools, path, ranges, renames):
    if renames:
        write_text(path, renamed(tools, read_text(path), ranges, renames, path), path.read_bytes())


def renamed(tools, text, ranges, renames, path):
    """symbols.txt's text with names changed by address and old name, inside the unit's ranges only (None: anywhere).
    renames: [{address, from, to, scope?, dup_ok?}]"""
    rows = Symbols(tools, text).rows
    held = Counter(s.name for s in rows)
    wanted = {(r["address"], r["from"]): r for r in renames}
    lines = []
    for symbol in rows:
        row = wanted.pop((symbol.addr, symbol.name), None) if ranges is None or within(symbol, ranges) else None
        text = symbol.text
        if row:
            if held[row["to"]] and not row.get("dup_ok"):
                raise PortError(f"{path}: {row['to']} exists already, {symbol.name} cannot take it")
            held[row["to"]] += 1
            text = row["to"] + text[len(symbol.name):]
            if row.get("scope") and "scope:" not in text:
                text = re.sub(r"(size:0x[0-9A-Fa-f]+)", rf"\1 scope:{row['scope']}", text, count=1)
        lines.append(text)
    if wanted:
        where = "" if ranges is None else " in the unit's ranges"
        raise PortError(f"{path}: not found{where}: {', '.join(name for _, name in wanted)}")
    return "\n".join(lines) + "\n"


def renamed_twice(tools, clean, split, ranges, renames, path):
    """renamed() on symbols.txt from before and after a split. dtk names some placeholders itself (Object_vfunc167 for a
    slot of a vftable it knows), so a row of the second one is also found by its address."""
    names = defaultdict(list)
    for symbol in Symbols(tools, split).rows:
        if not symbol.is_extern and not symbol.is_alias:
            names[symbol.addr].append(symbol.name)
    there = []
    for row in renames:
        now = names[row["address"]]
        name = row["from"] if row["from"] in now or len(now) != 1 else now[0]
        if name != row["to"]:
            there.append({**row, "from": name})
    return renamed(tools, clean, ranges, renames, path), renamed(tools, split, ranges, there, path)


def plain_scope(mangled):
    """Scope::Function of a decorated function name without templates, for when llvm-undname is not installed."""
    match = re.match(r"^\?(\?(?:_[0-9A-Z]|[0-9A-Z])|[A-Za-z_]\w*@)((?:[A-Za-z_]\w*@)*)@([A-Z])", mangled)
    return match and "::".join([*reversed(match[2].split("@")[:-1]), match[1].rstrip("@")])


def plan_decorations(tools, unit, version):
    """Functions this version still names with another decoration than BW1W120's -> (rows, rows left alone)."""
    if tools.backport is None or version == SOURCE_VERSION:
        return [], []
    backport = cached_backport(tools.backport_for(unit))
    if not shutil.which("llvm-undname"):
        backport.qualified_names = lambda names: {n: q for n in names if (q := plain_scope(n))}
    tag = re.compile(rf"// {version} ([0-9a-fA-F]{{8}})\b")
    sources = [p for top in ("src", "include") for p in (tools.root / top).rglob("*")
               if p.suffix.lower() in (".h", ".cpp", ".hpp", ".inl")] if version == "BW1WCI" else []
    backport.version_declared = lambda _: {int(a, 16) for p in sources
                                           for a in tag.findall(p.read_text(encoding="utf-8", errors="replace"))}
    result = backport.run_signatures([version], apply=False, only=[unit.split])[version]
    rows = [{**r, "address": int(r["addr"], 16)} for r in result["renames"]]
    return rows, result["skipped"]


# --- step 3: padding ---------------------------------------------------------------------------------------------

class FlatImage:
    """The original image by address, in the shape post_link_patch.py's encoders read (a pefile.PE)."""

    def __init__(self, image, base):
        self.__data__ = image
        self.OPTIONAL_HEADER = type("Header", (), {"ImageBase": base})

    @staticmethod
    def get_offset_from_rva(rva):
        return rva


def is_fill(data):
    return not data or set(data) in ({NOP}, {INT3})


def up(address):
    return (address + RUN - 1) // RUN * RUN


class CodeMap:
    """What a function can reach, by following its branches and jump tables."""

    def __init__(self, image, base):
        import capstone

        self.image, self.base = image, base
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True
        self.x86 = capstone.x86

    def follow(self, start, limit):
        """-> (end of what is reached, whether a table of unknown length was seen, branch targets outside)."""
        x86 = self.x86
        seen, tables, outside, open_table = {}, {}, set(), False
        work = [start]
        while work:
            address = work.pop()
            while start <= address < limit and address not in seen:
                offset = address - self.base
                found = next(self.md.disasm(self.image[offset:offset + 16], address, 1), None)
                if found is None:
                    seen[address] = address + 1  # not code: count it as reached, so nothing here is called padding
                    break
                seen[address] = address + found.size
                for operand in found.operands:
                    if operand.type != x86.X86_OP_MEM or not start <= operand.mem.disp & 0xFFFFFFFF < limit:
                        continue
                    table = operand.mem.disp & 0xFFFFFFFF
                    if found.id == x86.X86_INS_JMP and operand.mem.scale == 4:
                        entry = table
                        while entry + 4 <= limit:
                            target = struct.unpack_from("<I", self.image, entry - self.base)[0]
                            if not start <= target < limit:
                                break
                            work.append(target)
                            entry += 4
                        tables[table] = entry
                    else:
                        open_table = True  # the byte table of a two-level switch: nothing gives its length
                        tables[table] = table + 1
                if found.group(x86.X86_GRP_JUMP) and found.operands[0].type == x86.X86_OP_IMM:
                    target = found.operands[0].imm & 0xFFFFFFFF
                    (work.append if start <= target < limit else outside.add)(target)
                if found.id == x86.X86_INS_JMP or found.group(x86.X86_GRP_RET) or found.id == x86.X86_INS_INT3:
                    break
                address += found.size
        return max([*seen.values(), *tables.values()], default=start), open_table, outside


def compiled_functions(tools, path):
    """{name: (code, offsets of relocated bytes)} of a compiled object's functions, without the nops cl ends them with
    up to the next multiple of 16."""
    coff = tools.binary.Coff.read(path)
    starts = defaultdict(list)
    for symbol in coff.symbols.values():
        if symbol.section > 0 and symbol.type & 0x20 and symbol.storage in (2, 3):
            starts[symbol.section].append((symbol.value, symbol.name))
    result = {}
    for index, found in starts.items():
        section = coff.section(index)
        found.sort()
        ends = [value for value, _ in found[1:]] + [section.size]
        for (value, name), end in zip(found, ends):
            relocated = {r.offset - value + i for r in section.relocations if value <= r.offset < end for i in range(r.width)}
            code = bytes(coff.bytes(index, value, end - value))
            size = len(code)
            while size > max(1, len(code) - RUN + 1) and code[size - 1] == NOP and size - 1 not in relocated:
                size -= 1
            result[name] = (code[:size], relocated)
    return result


def same_code(ours, relocated, theirs):
    return len(ours) <= len(theirs) and all(a == b or i in relocated for i, (a, b) in enumerate(zip(ours, theirs)))


class Padding:
    """padding.txt rows for the stale bytes behind one unit's functions.

    A run starts where the function ends and stops at the next multiple of 16, where the next one starts. The bytes
    are taken for padding only if no branch of the unit reaches them and the symbol's size, or our matching compiled
    function, ends in front of them."""

    def __init__(self, tools, unit, version, ranges):
        self.tools, self.unit, self.version = tools, unit, version
        source = tools.backport.Image(version)
        self.image, self.base = source.image, source.base
        self.path = tools.root / "config" / version / "padding.txt"
        self.rows = {r[0]: r for r in tools.link.parse_padding_rows(read_text(self.path), str(self.path))}
        rows = Symbols(tools, read_text(tools.root / "config" / version / "symbols.txt")).rows
        self.ranges = [(lo, hi) for section, lo, hi in ranges if section == ".text"]
        code = [s for s in rows if s.section == ".text" and "type:label" not in s.tokens]
        self.imports = {s.addr: s.name for s in rows if s.name.startswith("__imp_")}
        # dtk names stale bytes it took for code fn_<address>, which is never at a multiple of 16.
        self.stray = [s for s in code if s.addr % RUN and PLACEHOLDER.match(s.name)]
        self.functions = [s for s in code if s.size and not (s.addr % RUN and PLACEHOLDER.match(s.name))]
        self.starts = sorted({s.addr for s in self.functions})

    def bytes(self, lo, hi):
        return self.image[lo - self.base:hi - self.base]

    def next_start(self, address):
        index = bisect.bisect_right(self.starts, address)
        return self.starts[index] if index < len(self.starts) else 1 << 32

    @functools.cached_property
    def runs(self):
        """Stale runs of the whole image as symbols.txt's sizes give them: {start: end}. Sources for a copy."""
        found = {address: address + len(self.encode(row)) for address, row in self.rows.items()}
        for symbol in self.functions:
            end = symbol.addr + symbol.size
            limit = up(end)
            if end < limit <= self.next_start(symbol.addr) and not is_fill(self.bytes(end, limit)):
                found.setdefault(end, limit)
        return found

    def encode(self, row, image=None):
        address, kind, args = row[:3]
        return self.tools.link.PADDING_ENCODERS[kind](list(args))(FlatImage(image or self.image, self.base), address)

    def find(self, compiled):
        """-> [(start, end, function, proof)] in this unit. compiled: compiled_functions() or None."""
        code = CodeMap(self.image, self.base)
        branches, found = set(), []
        for symbol in self.functions:
            if not any(lo <= symbol.addr < hi for lo, hi in self.ranges):
                continue
            stated = symbol.addr + symbol.size
            following = self.next_start(symbol.addr)
            reached, open_table, outside = code.follow(symbol.addr, min(up(stated), following))
            branches |= outside
            end, proof = stated, "symbol size"
            ours = (compiled or {}).get(symbol.name)
            matches = bool(ours and same_code(ours[0], ours[1], self.bytes(symbol.addr, following)))
            if matches:
                ours_end = symbol.addr + len(ours[0])
                if ours_end > stated and not is_fill(self.bytes(stated, ours_end)):
                    attention(f"{self.version} {symbol.name}: our matching function is longer than its size in "
                              f"symbols.txt ({len(ours[0]):#x}, there {symbol.size:#x}): no row, fix the size first")
                    continue
                if not is_fill(self.bytes(ours_end, stated)):
                    end = ours_end
                proof = "compiled object"
            elif not open_table and reached < stated and stated - reached < RUN and not is_fill(self.bytes(reached, stated)):
                end, proof = reached, "control flow only"
            limit = up(end)
            if end == limit or is_fill(self.bytes(end, min(limit, following))):
                continue
            where = f"{self.version} {end:#010x} behind {symbol.name}"
            if limit > following:
                attention(f"{where}: stale bytes that do not end at a multiple of 16: no row")
                continue
            if reached > end and not matches:
                attention(f"{where}: the code may run into these bytes ({self.bytes(end, limit).hex()}): no row until "
                          "the function matches")
                continue
            if end < stated:
                attention(f"{where}: its size in symbols.txt covers stale bytes: size:{symbol.size:#x} should be "
                          f"size:0x{end - symbol.addr:X} ({proof})")
            stray = [s.name for s in self.stray if end <= s.addr < limit]
            if stray:
                attention(f"{where}: {', '.join(stray)} names stale bytes, not a function: remove it from symbols.txt")
            found.append((end, limit, symbol.name, proof))
        live = [(lo, hi, name) for lo, hi, name, _ in found if any(lo <= target < hi for target in branches)]
        for lo, _, name in live:
            attention(f"{self.version} {lo:#010x} behind {name}: a branch of the unit goes there: no row")
        return [run for run in found if run[:3] not in live]

    def candidates(self, lo, hi):
        """Rows that could give the bytes [lo, hi), the most telling first."""
        data, size = self.bytes(lo, hi), hi - lo
        slot = lambda value: f"0x{value:08X}"  # noqa: E731
        if data[0] == 0xE8 and size in (5, 6):
            target = slot((lo + 5 + struct.unpack_from("<i", data, 1)[0]) & 0xFFFFFFFF)
            yield ("call_rel32", (target,)) if size == 5 else ("call_filler", (target, f"0x{data[5]:02X}"))
        if data[:2] == b"\xff\x15" and size == 6:
            yield "call_indirect", (slot(struct.unpack_from("<I", data, 2)[0]),)
        if data[:3] == b"\x51\x50\xe8" and size == 7:
            yield "push_call", (slot((hi + struct.unpack_from("<i", data, 3)[0]) & 0xFFFFFFFF),)
        if self.version == "BW1W130":
            if size > 5 and data[-5] == 0xE9:
                yield "jmp_run", (slot((hi + struct.unpack_from("<i", data, size - 4)[0]) & 0xFFFFFFFF),)
            starts = sorted(self.runs)
            for source in reversed(starts[:bisect.bisect_left(starts, lo)]):
                if source - size > self.base and self.tools.link.marked(self.bytes(source - size, source)) == data:
                    yield "copy_run", (slot(source),)
                    break
            if size > 5 and self.tools.link.marked(self.bytes(lo - size, lo)) == data:
                yield "copy_run", (slot(lo),)

    def linked(self, runs, suspected=True):
        """The image as the linker leaves it before post_link_patch.py runs: nops in every row's bytes and in `runs`,
        and in the runs that have no row yet if `suspected`: they turn into nops when their unit is linked."""
        image = bytearray(self.image)
        known = self.runs.items() if suspected else ((a, a + len(self.encode(r))) for a, r in self.rows.items())
        for lo, hi in [*known, *((lo, hi) for lo, hi, *_ in runs)]:
            image[lo - self.base:hi - self.base] = bytes([NOP]) * (hi - lo)
        return bytes(image)

    def plan(self, compiled):
        """-> (rows to add as [(address, line)], rows there already, runs)."""
        runs = self.find(compiled)
        linked = self.linked(runs)
        added, kept = [], 0
        for lo, hi, _, _ in runs:
            here = [self.rows[a] for a in range(lo, hi) if a in self.rows]
            if here:
                built = bytearray(self.bytes(lo, hi))
                built[:] = bytes([NOP]) * (hi - lo)
                for row in here:
                    data = self.encode(row, linked)
                    built[row[0] - lo:row[0] - lo + len(data)] = data
                if bytes(built) != self.bytes(lo, hi):
                    attention(f"{self.version}: the row(s) there now will not give the image's bytes once the units "
                              f"are linked: {'; '.join(row[3] for row in here)}. This would: "
                              f"{self.line(self.row(lo, hi, linked))}")
                kept += 1
                continue
            row = self.row(lo, hi, linked)
            added.append((row[0], self.line(row)))
        self.check(added, linked, runs)
        return added, kept, runs

    def row(self, lo, hi, linked):
        # A run may start with the nops cl writes too: with them as main's rows have it if that gives a known kind.
        first = lo
        while self.bytes(first, first + 1) == bytes([NOP]):
            first += 1
        for start in dict.fromkeys((lo, first)):
            for kind, args in self.candidates(start, hi):
                try:
                    data = self.encode((start, kind, args), linked)
                except (ValueError, OverflowError, struct.error):
                    continue
                if data == self.bytes(start, hi):
                    return start, kind, args
        return first, "padding_bytes", (self.bytes(first, hi).hex(),)

    def line(self, row):
        address, kind, args = row
        note = self.imports.get(int(args[0], 16), "") if kind == "call_indirect" else ""
        return f"0x{address:08X} {kind} {' '.join(args)}  # {self.unit.name}{': ' + note if note else ''}"

    def check(self, added, linked, runs):
        """Read the new rows back through post_link_patch.py's parser. They must give the image's bytes with nops in
        every stale run, and main's rows that do so now must still do so once this unit's runs are nops."""
        now, then = (self.linked(more, suspected=False) for more in ([], runs))
        text = "\n".join([*(row[3] for row in self.rows.values()), *(line for _, line in added)])
        for row in self.tools.link.parse_padding_rows(text, "the new rows"):
            old = row[0] in self.rows
            data = self.encode(row, then if old else linked)
            right = self.bytes(row[0], row[0] + len(data))
            if data != right and not (old and self.encode(row, now) != right):
                raise PortError(f"{self.version}: padding row does not give the image's bytes: {row[3]}")

    def write(self, added):
        if not added:
            return
        before = self.path.read_bytes()
        lines = read_text(self.path).splitlines()
        for address, line in added:
            at = next((i for i, old in enumerate(lines)
                       if (fields := old.split("#", 1)[0].split()) and int(fields[0], 16) > address), len(lines))
            lines.insert(at, line)
        write_text(self.path, "\n".join(lines) + "\n", before)


def port_padding(tools, unit, version, ranges, objects, write):
    if unit.module or version not in PADDING_VERSIONS:
        return
    if tools.backport is None:
        raise PortError("version-backport is missing: its image reader is needed for the padding rows")
    padding = Padding(tools, unit, version, ranges)
    path = objects.get(version)
    added, kept, runs = padding.plan(compiled_functions(tools, path) if path else None)
    proofs = Counter(proof for *_, proof in runs)
    say(f"  {version}: {len(runs)} stale run(s) behind functions ({', '.join(f'{n} by {p}' for p, n in proofs.items()) or 'none'}), "
        f"{kept} with a row, {len(added)} row(s) to add to config/{version}/padding.txt")
    listing([line for _, line in added], limit=1000)
    if write:
        padding.write(added)


# --- step 4: configure.py, build and passes ----------------------------------------------------------------------

def flip(worktree, unit, write):
    path = worktree / "configure.py"
    before, text = path.read_bytes(), read_text(path)
    parts = unit.split.split("/")
    for start in range(len(parts)):
        name = re.escape("/".join(parts[start:]))
        found = list(re.finditer(rf'^(\s*\w*Object\()(\w+)(, "{name}")', text, re.M))
        if found:
            break
    if len(found) != 1:
        raise PortError(f"configure.py: {len(found)} entries for {unit.split}, expected one")
    if found[0][2] == "Matching":
        say("  configure.py: Matching already")
        return True
    if found[0][2] != "NonMatching":
        raise PortError(f"configure.py: {unit.split} is {found[0][2]}, not NonMatching")
    if write is None:
        return False
    line = text.count("\n", 0, found[0].start(2)) + 1
    say(f"  configure.py:{line}: NonMatching -> Matching")
    if write:
        write_text(path, text[:found[0].start(2)] + "Matching" + text[found[0].end(2):], before)
    return True


def configured_version(worktree):
    """The version the worktree is configured for, from objdiff.json."""
    try:
        project = json.loads((worktree / "objdiff.json").read_text(encoding="utf-8"))
        return next(m[1] for u in project["units"] if (m := re.match(r"build[\\/](BW1W\w+)", u.get("target_path") or "")))
    except (OSError, ValueError, StopIteration):
        return None


def object_path(worktree, unit, version):
    """Our object of the unit in the build directory, module directories included."""
    build = worktree / "build" / version
    return next((p for p in (build / "src" / f"{unit.stem}.o", build / unit.module / "src" / f"{unit.stem}.o") if p.is_file()), None)


def configure_arguments(worktree, version):
    """configure.py's command line. Tools and compilers of another checkout, linked or the main one's, are named: Ninja would
    otherwise download them again, through the link into that checkout. The checkout's own need no word."""
    words = [sys.executable, "configure.py", "--version", version]
    tools, compilers = shared(worktree, "tools"), shared(worktree, "compilers")
    if tools and worktree not in tools.parents:
        for option, name in (("--dtk", f"dtk{EXE}"), ("--objdiff", f"objdiff-cli{EXE}"), ("--lld-link", f"llvm/bin/lld-link{EXE}")):
            if (tools / name).is_file():
                words += [option, tools / name]
    if compilers and worktree not in compilers.parents:
        words += ["--compilers", compilers]
    return words


def setup(shell, version):
    """Configure and split one version. dtk adds rows to symbols.txt: they are taken out again if config/<version> had no
    changes, else left for scrub(). Either way the files keep the times they had, or Ninja would split a second time."""
    folder = f"config/{version}"
    clean = not shell.git("status", "--porcelain", "--", folder).strip()
    before = {path: (path.stat().st_mtime_ns, path.read_bytes()) for path in (shell.root / folder).rglob("*") if path.is_file()}
    shell.run([*configure_arguments(shell.root, version)])
    # Ninja brings build.ninja up to date before anything else, and the split is part of that: a manifest that only
    # includes it runs the split once.
    manifest = shell.root / "build" / "split-only.ninja"
    manifest.write_text("include build.ninja\n", encoding="utf-8")
    try:
        shell.run(["ninja", "-f", "build/split-only.ninja", f"build/{version}/config.json"])
    finally:
        manifest.unlink()
    for path, (when, data) in before.items():
        if clean and path.read_bytes() != data:
            write_bytes(path, data)
        os.utime(path, ns=(when, when))
    shell.run(["ninja", "build.ninja"])


def project_unit(worktree, unit):
    project = json.loads((worktree / "objdiff.json").read_text(encoding="utf-8"))
    found = [u for u in project["units"]
             if (u.get("metadata", {}).get("source_path") or "").replace("\\", "/") == unit.source and u.get("base_path")]
    if len(found) != 1:
        raise PortError(f"objdiff.json: {len(found)} units for {unit.source}, expected one")
    return found[0]


def with_comdat(symbol):
    """A row's text with the `comdat` flag: behind its attributes, or as its first one."""
    return symbol.text + (" // comdat" if symbol.attrs is None else " comdat")


def comdat_marks(before, after):
    """Lines a pass only added `comdat` to, by address and name."""
    old = {(s.addr, s.name): s for s in before.rows}
    return {key for s in after.rows if (key := (s.addr, s.name)) in old and s.text != old[key].text
            and s.text == with_comdat(old[key])}


def compile_unit(shell, version, target):
    """The unit's object from the sources as they are now. Ninja knows no headers: an object or a precompiled header
    from before a header edit has to go first."""
    (shell.root / target).unlink(missing_ok=True)
    newest = max(p.stat().st_mtime_ns for top in ("src", "include") for p in (shell.root / top).rglob("*")
                 if p.suffix.lower() in (".h", ".hh", ".hpp", ".inl", ".inc"))
    for path in (shell.root / "build" / version).rglob("*.pch"):
        if path.stat().st_mtime_ns < newest:
            path.unlink()
    shell.run(["ninja", "-j", JOBS, target])


def port_version(shell, tools, unit, version, ranges, matching):
    """Split, compile and run the passes for one version. Leaves symbols.txt scrubbed.
    -> (our object's path, {(address, placeholder): COMDAT name} given, in other units' ranges too)"""
    started = time.monotonic()
    directory = shell.root / unit.config(version)
    symbols = directory / "symbols.txt"
    ours = {p: p.read_bytes() for p in (shell.root / "config" / version).rglob("*") if p.is_file()}
    setup(shell, version)
    entry = project_unit(shell.root, unit)
    target = entry["base_path"].replace("\\", "/")
    compile_unit(shell, version, target)

    # symbols.txt now has the rows dtk added (`noise`); the passes work on top of them.
    clean, split = ours[symbols].decode("utf-8", errors="surrogateescape").replace("\r\n", "\n"), read_text(symbols)
    rows, skipped = plan_decorations(tools, unit, version)
    defined = set(compiled_functions(tools, shell.root / target))
    if more := [r for r in plan_module_renames(shell, tools, unit, version, ranges) if r["address"] not in {x["address"] for x in rows}]:
        rows += more
        defined |= {s.name for s in tools.binary.Coff.read(shell.root / target).symbols.values() if s.section > 0}
    good = [r for r in rows if r["to"] in defined and r["from"] not in defined]
    for row in rows:
        if row not in good:
            attention(f"{version} {row['addr']}: {row['from']} is {row['to']} in {SOURCE_VERSION}, but our object does "
                      "not define the new name alone: left")
    listing([f"{version} decoration: {r['from']} -> {r['to']}" for r in good])
    listing([f"{version} decoration left: {r['from']} ({r['why']})" for r in skipped])
    if good:
        clean, split = renamed_twice(tools, clean, split, ranges, good, symbols)
    named = plan_compiled_names(tools, unit, version, ranges, shell.root / target, Symbols(tools, clean).rows)
    listing([f"{version} named after our object: {r['from']} -> {r['to']}" for r in named])
    if named:
        clean, split = renamed_twice(tools, clean, split, ranges, named, symbols)
    folded = link_name(unit) in folded_links(shell.root, version)
    copies = comdat_names(tools, unit, version, shell.root / target, Symbols(tools, clean).rows, ranges, matching, folded)
    if copies:
        clean, split = renamed_twice(tools, clean, split, None, copies, symbols)
    fresh = {r["to"]: r["from"] for r in [*good, *named, *copies]}
    if fresh:
        if uses_labels(tools, shell.root / target, fresh):
            write_text(symbols, clean, ours[symbols])
            setup(shell, version)
            compile_unit(shell, version, target)
            split = read_text(symbols)
        else:
            write_text(symbols, split, ours[symbols])
    base, noise = Symbols(tools, clean), Symbols(tools, split)

    for script, *args in (["tools/relabel-initializers.py", "--unit", entry["name"], "--apply"],
                          ["tools/funclets.py", "relabel", "--unit", entry["name"], "--apply"]):
        output = shell.python(script, *args)[1]
        lines = [line for line in output.splitlines() if line.strip()]
        if any("older than symbols.txt" in line or "nothing written" in line for line in lines):
            raise PortError(f"{version}: {script}: " + " | ".join(lines))
        listing([f"{version} {Path(script).stem}: {line}" for line in lines])

    marks = set()
    if matching:
        before = Symbols(tools, read_text(symbols))
        code, output = shell.python("tools/mark-shared-comdats.py", "--version", version, "--unit", unit.stem, "--apply",
                                    good=(0, 1))
        if code and "overlaps another entry" not in output:
            raise PortError(f"{version}: mark-shared-comdats.py failed:\n{output[-1500:]}")
        # It appends ` comdat` without the `//` a row without attributes needs, and dtk then refuses the file.
        text = read_text(symbols)
        if (whole := re.sub(r"(?m)^([^\s/]\S* = \S+:0x[0-9A-Fa-f]+;) comdat$", r"\1 // comdat", text)) != text:
            write_text(symbols, whole, ours[symbols])
        if in_static_library(unit) and not folded:
            # It reads the objects on a link's own command line. This one is in a .lib there.
            text = read_text(symbols)
            shared = SharedComdats(tools, unit, version, shell.root / target, text)
            shared.report(unit.split, "marked comdat")
            shared.problems(attention)
            if shared.rows:
                write_text(symbols, shared.apply(tools, text), ours[symbols])
        marks = comdat_marks(before, Symbols(tools, read_text(symbols)))
        listing([f"{version} comdat: {line}" for line in output.splitlines()
                 if "recompiled units" in line or folded and line.startswith(f"{link_name(unit)}: an ICF link")])
        for line in output.splitlines():
            if "not marked" in line:
                attention(f"{version} {line.strip()} (mark-shared-comdats.py --fix-sizes, by hand)")

    passed = Symbols(tools, read_text(symbols))
    for path, data in ours.items():  # everything else the split or a pass wrote: put back
        if path != symbols and (not path.is_file() or path.read_bytes() != data):
            write_bytes(path, data)
    final, undone = scrub(tools, base, noise, passed, ranges, marks)
    write_text(symbols, final, ours[symbols])
    if in_static_library(unit) or unit.module:
        rtti_hints(tools, unit, version, shell.root / target, passed.rows)
    audit_extras(shell, tools, unit, version, entry, fresh)
    say(f"  {version}: done, {undone} stray row(s) of the split or the passes undone, {time.monotonic() - started:.0f}s")
    kept = state_dir(shell.root) / f"{version}.o"
    shutil.copyfile(shell.root / target, kept)
    return kept, {(r["address"], r["from"]): r["to"] for r in copies}


def referred(coff, section, relocation, place, word):
    """(name, address) a relocated field of ours has in the image: `word` is what the image holds at `place`."""
    value = (word - coff.addend(section, relocation)) & 0xFFFFFFFF
    if relocation.name.endswith("REL32"):
        value = (value + place + 4) & 0xFFFFFFFF
    return coff.symbols[relocation.symbol_index].name, value


def plan_compiled_names(tools, unit, version, ranges, path, rows):
    """Placeholder functions that are byte for byte one function of our object -> [rename].

    Struct offsets differ between versions, so BW1W120's bytes often cannot name them. Ours are compiled for the
    version. Taken only if BW1W120 has the name in this unit, every relocated field leads to the symbol of that name
    where symbols.txt names it, and one placeholder and one compiled function fit each other and no other."""
    if tools.backport is None:
        return []
    source = cached_backport(tools.backport_for(unit)).Image(version)
    split = split_ranges(tools.root / unit.config(SOURCE_VERSION) / "splits.txt")[unit.split]
    text = read_text(tools.root / unit.config(SOURCE_VERSION) / "symbols.txt")
    known = {s.name for s in Symbols(tools, text).inside(split) if s.section == ".text"}
    held, names = {s.name for s in rows}, defaultdict(set)
    for symbol in rows:
        names[symbol.addr].add(symbol.name)
    coff = tools.binary.Coff.read(path)
    ours = {name: code for name, code in compiled_functions(tools, path).items()
            if name in known and name not in held and not LABEL.match(name)}
    where = {s.name: s for s in coff.symbols.values() if s.section > 0 and s.name in ours}
    fits = []
    for symbol in rows:
        if not within(symbol, ranges) or symbol.section != ".text" or not PLACEHOLDER.match(symbol.name) or symbol.addr % RUN:
            continue
        offset = symbol.addr - source.base
        for name, (code, relocated) in ours.items():
            if up(len(code)) != up(symbol.size) or not same_code(code, relocated, source.image[offset:offset + len(code)]):
                continue
            section, start = where[name].section, where[name].value
            for relocation in coff.section(section).relocations:
                at = relocation.offset - start
                if not 0 <= at < len(code) or relocation.width != 4:
                    continue
                word = struct.unpack_from("<I", source.image, offset + at)[0]
                other, address = referred(coff, section, relocation, symbol.addr + at, word)
                there = {n for n in names.get(address, ()) if not PLACEHOLDER.match(n)}
                if there and other not in there and not re.match(r"[$._]|\?\?_C@", other) and other != name:
                    break
            else:
                fits.append((symbol, name))
    count = Counter(s.addr for s, _ in fits) + Counter(n for _, n in fits)
    unclear = {s.name for s, n in fits if count[s.addr] > 1 or count[n] > 1}
    if unclear:
        attention(f"{version}: {', '.join(sorted(unclear))}: each has the code of several functions of ours "
                  f"({', '.join(sorted({n for s, n in fits if s.name in unclear}))}): name them by hand")
    return [{"address": s.addr, "from": s.name, "to": n} for s, n in fits if count[s.addr] == count[n] == 1]


# --- shared COMDATs of a unit in a static library ------------------------------------------------------------------

def link_name(unit):
    """What mark-shared-comdats.py calls the link the unit goes into."""
    return unit.module or "runblack"


def in_static_library(unit):
    """Whether the executable takes the unit from a .lib. Only Black/ objects are on its link's own command line."""
    return not unit.module and not unit.split.startswith("Black/")


def folded_links(worktree, version):
    """The links configure.py makes with /OPT:ICF in a version: LHLog, runblack 1.00, Creature Isle's LHAudio.
    `dtk coff fold` resolves the copies there by name, not marks."""
    links, only = set(), None
    for line in read_text(worktree / "configure.py").splitlines():
        if line and not line[0].isspace():
            test = re.match(r'if config\.version == "(\w+)":', line)
            only = test and test[1]
            if every := re.match(r"config\.icf_links = (\[.*\])", line):
                links |= set(re.findall(r'"(\w+)"', every[1]))
        elif only == version and (one := re.match(r'\s+config\.icf_links\.append\("(\w+)"\)', line)):
            links.add(one[1])
    return links


class ImageCopies:
    """Where the image has the shared COMDATs of one object that symbols.txt has no row for.

    symbols.txt gives the address of what else the object defines. Where the image's bytes there are ours, each relocated
    field leads to the image's copy of what ours refers to, and from that copy on to the next. That tells twins apart.
    A COMDAT nothing leads to is searched for by its bytes among the placeholders."""

    def __init__(self, tools, image, path, rows, ranges, absent):
        self.image, self.absent = image, absent
        self.coff = tools.binary.Coff.read(path)
        self.shared = tools.comdats.shared_comdats(path)
        self.rows = [s for s in rows if not s.is_extern and not s.is_alias]
        self.at = defaultdict(list)
        for symbol in self.rows:
            self.at[symbol.addr].append(symbol)
        self.pieces = self.cut()
        self.found = defaultdict(set)  # {absent name: addresses the image uses for it}
        self.follow(ranges)

    def cut(self):
        """{name: (section, start, bytes, offsets of relocated bytes, is code)}, from each symbol to the next one."""
        starts, pieces = defaultdict(list), {}
        for s in self.coff.symbols.values():
            if s.section > 0 and s.storage in (2, 3) and not s.name.startswith(".") \
                    and (s.type & 0x20 or not self.coff.section(s.section).flags & 0x20):
                starts[s.section].append((s.value, s.name))
        for index, found in starts.items():
            section, code = self.coff.section(index), bool(self.coff.section(index).flags & 0x20)
            if section.bss:
                continue
            found.sort()
            for (value, name), (end, _) in zip(found, [*found[1:], (section.size, "")]):
                start = 0 if name in self.shared else value  # a vftable's section starts with its locator
                relocated = {r.offset - start + i for r in section.relocations if start <= r.offset < end for i in range(r.width)}
                data = bytes(self.coff.bytes(index, start, end - start))
                size = len(data)
                while code and size > max(1, len(data) - RUN + 1) and data[size - 1] == NOP and size - 1 not in relocated:
                    size -= 1
                if size:
                    pieces[name] = (index, start, data[:size], relocated, code)
        return pieces

    def lead(self, name):
        """How far the symbol is behind the start of its piece: 4 for a vftable with a locator."""
        return self.shared[name][1] if name in self.shared else 0

    def fits(self, name, address):
        data, relocated = self.pieces[name][2:4]
        offset = address - self.lead(name) - self.image.base
        return offset >= 0 and same_code(data, relocated, self.image.image[offset:offset + len(data)])

    def references(self, name, address):
        """(name, address in the image) of what the piece refers to."""
        index, start, data, _, _ = self.pieces[name]
        begin = address - self.lead(name)
        for relocation in self.coff.section(index).relocations:
            at = relocation.offset - start
            if 0 <= at <= len(data) - 4 and relocation.name.endswith(("DIR32", "REL32")):
                word = struct.unpack_from("<I", self.image.image, begin - self.image.base + at)[0]
                yield referred(self.coff, index, relocation, begin + at, word)

    def follow(self, ranges):
        places = defaultdict(list)
        for symbol in self.rows:
            if symbol.name in self.pieces:
                places[symbol.name].append(symbol)
        work, done = [], set()
        for name, symbols in places.items():
            own = [s for s in symbols if within(s, ranges)] or symbols
            if len(own) == 1:
                work.append((name, own[0].addr))
        while work:
            name, address = work.pop()
            if (name, address) in done or not self.fits(name, address):
                continue
            done.add((name, address))
            for other, there in self.references(name, address):
                if other in self.absent:
                    self.found[other].add(there)
                    if other in self.pieces:
                        work.append((other, there))

    def row_fits(self, name, symbol):
        """Whether a row is as long as our COMDAT, but for the fill behind it."""
        data, code = self.pieces[name][2], self.pieces[name][4]
        size = len(data) - self.lead(name)
        if code:
            return symbol.section == ".text" and up(symbol.size) == up(size)
        behind = symbol.addr - self.image.base + size
        return symbol.section != ".text" and 0 <= symbol.size - size < 4 \
            and not any(self.image.image[behind:behind + symbol.size - size])

    def search(self, name):
        """The placeholder that has the COMDAT's bytes, if it is the only row that has -> (row or None, why not)."""
        data, code = self.pieces[name][2], self.pieces[name][4]
        same = [s for s in self.rows if self.row_fits(name, s) and self.fits(name, s.addr)]
        if not same:
            return None, "nothing leads to it and no row has its bytes: not in the game, or without a row there"
        where = ", ".join(f"0x{s.addr:08X} {s.name}" for s in same[:3]) + (f" and {len(same) - 3} more" if len(same) > 3 else "")
        if len(same) > 1 or not PLACEHOLDER.match(same[0].name):
            return None, f"nothing leads to it, and these have its bytes: {where}"
        if len(data) < (RUN if code else 5) or name.startswith("__real@"):
            return None, f"nothing leads to it, and it is too short to tell it by its bytes from others: maybe {where}"
        return same[0], ""

    def resolve(self, name, folded):
        """-> (row to rename or None, why not). folded: the link kept one copy of functions with equal code."""
        if name not in self.pieces:
            return None, "it has no bytes"
        if not self.found[name]:
            return self.search(name)
        if len(self.found[name]) > 1:
            return None, f"our code uses it where the game's uses {', '.join(f'0x{a:08X}' for a in sorted(self.found[name]))}"
        address, = self.found[name]
        rows, (_, _, data, _, code) = self.at[address], self.pieces[name]
        if not self.fits(name, address):
            return None, f"the game's code uses 0x{address:08X} for it, which has other bytes ({rows[0].name if rows else 'no row'})"
        if not rows:
            return None, f"its copy at 0x{address:08X} has no row"
        if named := [s.name for s in rows if not PLACEHOLDER.match(s.name)]:
            return None, f"its copy at 0x{address:08X} is named {named[0]}" + (", folded onto it by the link" if folded and code else "")
        if len(rows) > 1 or not self.row_fits(name, rows[0]):
            return None, (f"its copy at 0x{address:08X} is {rows[0].name}, of size {rows[0].size:#x}: ours is "
                          f"{len(data) - self.lead(name):#x} long")
        if folded and code and len(data) < RUN:
            return None, f"its copy at 0x{address:08X} is {rows[0].name}, which may stand for other functions too (an ICF link)"
        return rows[0], ""


def comdat_names(tools, unit, version, path, rows, ranges, matching, folded, preview=False):
    """Placeholders that are the image's copy of a shared COMDAT our object emits -> [rename]. Outside the unit's ranges only
    for a Matching unit: until then the link does not take its object. What stays without a row is an ATTENTION line."""
    held = {s.name for s in rows}
    absent = {n for n in tools.comdats.shared_comdats(path) if n not in held and not LABEL.match(n)}
    if tools.backport is None or not absent:
        return []
    copies = ImageCopies(tools, cached_backport(tools.backport_for(unit)).Image(version), path, rows, ranges, absent)
    found, open_ = {}, {}
    for name in sorted(absent):
        row, why = copies.resolve(name, folded)
        if row:
            found[name] = row
        else:
            open_[name] = why
    count = Counter(row.addr for row in found.values())
    for name, row in list(found.items()):
        if count[row.addr] > 1:
            del found[name]
            open_[name] = f"0x{row.addr:08X} {row.name} fits several COMDATs of ours"
    later = {n for n, row in found.items() if not matching and not within(row, ranges)}
    verb = "to name" if preview else "named"
    listing([f"{version} shared COMDAT {'for when the unit is Matching' if n in later else verb}: 0x{s.addr:08X} {s.name} -> {n}"
             for n, s in found.items()], limit=200)
    # The link does not need a row for a function it folded, and an unlinked unit needs none at all.
    quiet = {n for n, why in open_.items() if not matching or why.endswith("folded onto it by the link")}
    if loud := sorted(open_.keys() - quiet):
        attention(f"{version}: {len(loud)} shared COMDAT(s) of ours without a row of that name: the link keeps two copies if the "
                  "game has one"
                  + ("; 1.00 was linked with /OPT:REF, so the game may have dropped an unused one" if version == "BW1W100" else ""))
        listing([f"{n}: {open_[n]}" for n in loud], limit=200, indent="      ")
    if quiet:
        say(f"    {version}: {len(quiet)} shared COMDAT(s) without a row of that name, "
            + ("folded onto another function" if matching else "to look at once the unit is Matching"))
    return [{"address": s.addr, "from": s.name, "to": n} for n, s in found.items() if n not in later]


class SharedComdats:
    """The symbols.txt rows that one object also emits as shared COMDATs (ANY or LARGEST: inline functions, vftables,
    ??_H, strings, __real@). Unmarked, the split keeps the image's copy as a plain symbol: a duplicate at the link.
    What counts as one, and which rows overlap, is decided by the functions of tools/mark-shared-comdats.py."""

    def __init__(self, tools, unit, version, path, text):
        self.version = version
        self.emitted = tools.comdats.shared_comdats(path)  # {name: (size, offset of the symbol in its section)}
        entries = tools.comdats.entries(text.splitlines())
        clash = {n for pair in tools.comdats.overlaps(entries) for _, _, n, _ in pair}
        splits = split_ranges(tools.root / unit.config(version) / "splits.txt")
        spans = sorted((lo, hi, name) for name, ranges in splits.items() for _, lo, hi in ranges)
        self.rows, self.marked, self.overlapping, self.refused = [], 0, set(), set()
        found = set()
        for symbol in tools.symbols_txt.parse(text):
            if symbol.is_extern or symbol.name not in self.emitted:
                continue
            found.add(symbol.name)
            if "type:label" in symbol.tokens or symbol.is_alias:
                continue
            if "comdat" in symbol.tokens:
                self.marked += 1
            elif {"nocomdat", "stripped"} & set(symbol.tokens):
                self.refused.add(symbol.name)
            elif symbol.name in clash:
                self.overlapping.add(symbol.name)
            else:
                at = bisect.bisect_right(spans, (symbol.addr, 1 << 32)) - 1
                inside = at >= 0 and spans[at][0] <= symbol.addr < spans[at][1]
                self.rows.append((symbol, spans[at][2] if inside else "no unit"))
        self.absent = sorted(self.emitted.keys() - found)

    def report(self, own, verb):
        elsewhere = sum(owner != own for _, owner in self.rows)
        say(f"  {self.version}: {len(self.emitted)} shared COMDAT(s) emitted: {self.marked} marked already, {len(self.rows)} {verb} "
            f"({elsewhere} in other units), {len(self.absent)} without a row of that name")
        listing([f"0x{s.addr:08X} {s.name} (size {s.size or 0:#x}, in {owner})" for s, owner in self.rows], limit=200)

    def problems(self, tell):
        for name in sorted(self.overlapping):
            tell(f"{self.version} {name}: overlaps another entry, comdat not marked (mark-shared-comdats.py --fix-sizes, by hand)")
        for name in sorted(self.refused):
            tell(f"{self.version} {name}: has nocomdat or stripped in symbols.txt, but our object emits it as a shared COMDAT: not marked")

    def apply(self, tools, text):
        """`text` with ` comdat` behind each row, in place: the order of the file does not change."""
        wanted = {(s.addr, s.name) for s, _ in self.rows}
        return "".join((with_comdat(s) if (s.addr, s.name) in wanted else s.text) + "\n" for s in tools.symbols_txt.parse(text))


def rtti_hints(tools, unit, version, path, rows):
    """Say where our vftables have an RTTI locator in front and the image's have none, or the reverse: the unit's /GR.
    Only a hint: a vftable outside the unit is another object's copy, built with its own flags. Nothing is changed."""
    if tools.backport is None:
        return
    source = cached_backport(tools.backport_for(unit)).Image(version)

    def word(address):
        offset = address - source.base
        return struct.unpack_from("<I", source.image, offset)[0] if 0 <= offset <= len(source.image) - 4 else 0

    def located(address):
        """Whether the word in front of a vftable leads to a locator whose type descriptor has a class name."""
        locator = word(address - 4)
        if not source.base <= locator < source.base + len(source.image) or word(locator):
            return False
        name = word(locator + 12) + 8 - source.base
        return 0 <= name and source.image[name:name + 3] == b".?A"

    addresses = {}
    for symbol in rows:
        if symbol.name.startswith("??_7") and not symbol.is_extern:
            addresses.setdefault(symbol.name, symbol)
    differ = defaultdict(list)
    for name, (_, offset) in sorted(tools.comdats.shared_comdats(path).items()):
        if name in addresses and located(addresses[name].addr) != (offset == 4):
            differ[offset == 4].append(name)
    for ours, names in differ.items():
        say(f"  hint, {version}: {', '.join(names[:4])}{' ...' if len(names) > 4 else ''}: RTTI locator in "
            + ("our object, none in the image: was the unit built with /GR-?" if ours else
               "the image, none in our object: was the unit built with /GR?") + " (configure.py extra_cflags; not changed)")


def preview_comdats(tools, unit, present, matching):
    """Dry run: the names and marks --apply would give the shared COMDATs, and the /GR hints, as far as there are objects."""
    for version, ranges in present.items():
        folded = link_name(unit) in folded_links(tools.root, version)
        path = object_path(tools.root, unit, version)
        if path is None:
            say(f"  {version}: no compiled object to read, --apply will compile one")
            continue
        text = read_text(tools.root / unit.config(version) / "symbols.txt")
        if folded:
            say(f"  {version}: {link_name(unit)} is an ICF link, dtk coff fold resolves the copies by name: no marks")
        elif in_static_library(unit):
            say(f"  {version}: {unit.name} comes from a static library, which mark-shared-comdats.py does not read")
            shared = SharedComdats(tools, unit, version, path, text)
            shared.report(unit.split, "to mark" if matching else "to mark once the unit is Matching")
            shared.problems(attention if matching else lambda text: say(f"    {text}"))
        else:
            say(f"  {version}: comdat marks by mark-shared-comdats.py with --apply")
        rows = Symbols(tools, text).rows
        comdat_names(tools, unit, version, path, rows, ranges, matching, folded, preview=True)
        if in_static_library(unit) or unit.module:
            rtti_hints(tools, unit, version, path, rows)


def uses_labels(tools, path, names):
    """Whether the relabel passes need the target object to have the new names: one of them refers to a compiler label, or
    an initializer or funclet refers to one of them. They pair labels by the names on both sides."""
    coff = tools.binary.Coff.read(path)
    symbols = [s for s in coff.symbols.values() if s.section > 0 and not (s.storage == 3 and s.aux and s.name.startswith("."))]
    sections = {s.section for s in symbols if s.name in names}
    if any(LABEL.match(coff.symbols[r.symbol_index].name) for i in sections for r in coff.section(i).relocations):
        return True
    starts = defaultdict(list)
    for s in symbols:
        starts[s.section].append((s.value, s.index, s.type & 0x20, s.name))
    for index, found in starts.items():
        found.sort()
        # A section of its own (.text$x, or _$E with /Gy), or a function among others. Labels inside a function are neither.
        pieces = [found[0], *(row for row in found[1:] if row[2])]
        for (value, _, _, name), end in zip(pieces, [*(row[0] for row in pieces[1:]), coff.section(index).size]):
            if LABEL.match(name) and any(value <= r.offset < end and coff.symbols[r.symbol_index].name in names
                                         for r in coff.section(index).relocations):
                return True
    return False


# --- step 5: scope -----------------------------------------------------------------------------------------------

def scrub(tools, base, noise, passed, ranges, marks):
    """symbols.txt with the passes' work on the unit and nothing else -> (text, number of rows undone).

    base: before the split; noise: after it, with the rows dtk adds; passed: after the passes. Outside the unit's ranges
    base's line stands, with `comdat` where `marks` has it. Inside, passed's, less what dtk added or changed."""
    original = {(s.addr, s.name): s.text for s in base.rows}
    dtk = {(s.addr, s.name): s.text for s in noise.rows}
    rows, undone = [], 0
    for symbol in base.rows:
        if not within(symbol, ranges):
            marked = (symbol.addr, symbol.name) in marks and "comdat" not in symbol.tokens
            rows.append(with_comdat(symbol) if marked else symbol.text)
    kept = set()
    for symbol in passed.rows:
        key = (symbol.addr, symbol.name)
        if not within(symbol, ranges):
            continue
        text = symbol.text
        if text == dtk.get(key):  # no pass touched it
            if key not in original:
                undone += 1
                continue
            undone += text != original[key]
            text = original[key]
        rows.append(text)
        kept.add(symbol.addr)
    # Lines dtk dropped in favour of its own.
    lost = [s for s in base.rows if within(s, ranges) and (s.addr, s.name) not in dtk and s.addr not in kept]
    rows += [s.text for s in lost]
    undone += len(lost) + len({k for k in dtk.keys() - original.keys() if not any(lo <= k[0] < hi for _, lo, hi in ranges)})
    text = "\n".join(rows) + "\n"
    symbols = tools.symbols_txt.parse(text)
    ranks = tools.symbols_txt.section_ranks(symbols)
    ordered = sorted(symbols, key=lambda s: tools.symbols_txt.sort_key(s, ranks))
    return "".join(s.text + "\n" for s in ordered), undone


def check_scope(shell, tools, unit, snapshot, present, new_splits, flipped, outside, copies):
    """Raise unless every change is one this tool may make. copies: {version: {(address, placeholder): COMDAT name}}, the
    names comdat_names() proved by the image's bytes, which are the only ones allowed in another unit's range."""
    allowed = {(unit.config(v) / "symbols.txt").as_posix() for v in present}
    allowed |= {f"config/{v}/splits.txt" for v in new_splits} | {f"config/{v}/padding.txt" for v in PADDING_VERSIONS}
    if flipped:
        allowed.add("configure.py")
    changed = snapshot.changed()
    if stray := [name for name in changed if name not in allowed]:
        raise PortError(f"out of scope, changed all the same: {', '.join(stray)}")
    if fingerprint(shell) != outside:
        raise PortError("files outside config/ and configure.py changed during the run")
    for version in present:
        name = (unit.config(version) / "symbols.txt").as_posix()
        if name not in changed:
            continue
        old = Symbols(tools, snapshot.files[name].decode("utf-8", errors="surrogateescape").replace("\r\n", "\n"))
        new = Symbols(tools, read_text(shell.root / name))
        rows = [[s for s in side.rows if not within(s, present[version])] for side in (old, new)]
        if len(rows[0]) != len(rows[1]):
            raise PortError(f"{name}: rows outside {unit.split} were added or removed")
        for a, b in zip(*rows):
            if name_given := copies.get(version, {}).get((a.addr, a.name)):
                a = tools.symbols_txt.parse_line(name_given + a.text[len(a.name):])
            if a.text != b.text and b.text != with_comdat(a):
                raise PortError(f"{name}: changed outside {unit.split}: {a.text!r} -> {b.text!r}")
        twice = [n for n, c in Counter(s.name for s in new.rows if not s.is_alias).items()
                 if c > 1 and c > sum(s.name == n for s in old.rows)]
        if twice:
            say(f"    {name}: more copies than before of {', '.join(twice[:5])}")
    return changed


def sort_tables(shell, snapshot, touched):
    """Canonical order, for the files this run changed. The scripts sort every version's; the others are put back."""
    shell.python("tools/check-tables.py", "--fix")
    shell.python("tools/check-symbols-order.py", "--fix")
    for name in snapshot.changed():
        if name not in touched:
            say(f"    {name} was out of order before this run: left as it was")
            snapshot.restore([name])
        elif (path := shell.root / name).is_file() and name in snapshot.files:
            write_text(path, read_text(path), snapshot.files[name])


# --- step 6: extra functions -------------------------------------------------------------------------------------

def own_functions(tools, path):
    """{function: whether the unit defines it itself}. An inline or template copy is in a COMDAT any other copy may
    stand for (selection 2 and up); /Gy gives the unit's own functions selection 1."""
    coff = tools.binary.Coff.read(path)
    selection = {}
    for s in coff.symbols.values():
        if s.storage == 3 and s.value == 0 and s.aux and s.section > 0 and s.section not in selection:
            selection[s.section] = s.aux[0][14]
    return {s.name: selection.get(s.section, 0) in (0, 1) for s in coff.symbols.values()
            if s.section > 0 and s.type & 0x20}


def audit_extras(shell, tools, unit, version, entry, fresh):
    """Functions our object has and the game's does not. One the .cpp defines itself needs a version guard.
    fresh: names given since the split, which the target object does not have yet."""
    output = shell.python("tools/decomp-diff.py", "--unit", entry["name"], "-s", "extra", "-t", "function")[1]
    listed = sum(line.startswith("extra ") for line in output.splitlines())
    if not listed:
        say(f"    {version} extra functions: none")
        return
    ours = own_functions(tools, shell.root / entry["base_path"].replace("\\", "/"))
    theirs = own_functions(tools, shell.root / entry["target_path"].replace("\\", "/"))
    extra = sorted(ours.keys() - theirs.keys() - fresh.keys())
    labels = [n for n in extra if LABEL.match(n)]
    own = [n for n in extra if ours[n] and n not in labels]
    copies = len(extra) - len(own) - len(labels)
    say(f"    {version} extra functions: {len(own)} defined in {unit.split}, {len(labels)} compiler label(s), "
        f"{copies} inline cop(ies) from headers")
    for name in own:
        note = ""
        if version == "BW1W100":
            note = "; 1.00 was linked with /OPT:REF, so the game may have dropped it as unused"
        attention(f"{version}: extra function {name}{note}: guard it for this version, or explain it")


# --- placeholders ------------------------------------------------------------------------------------------------

def list_placeholders(tools, unit, present):
    for version, ranges in present.items():
        rows = Symbols(tools, read_text(tools.root / unit.config(version) / "symbols.txt")).inside(ranges)
        left = [s.name for s in rows if PLACEHOLDER.match(s.name)]
        if left:
            attention(f"{version}: {len(left)} placeholder(s) left in the unit: {', '.join(left[:8])}"
                      + (" ..." if len(left) > 8 else ""))


# --- the run -----------------------------------------------------------------------------------------------------

def dry_run(shell, tools, unit, args):
    say("\n[1] splits")
    present, to_split = audit_splits(tools, unit, args.flip_matching)
    say(f"\n[2] names from {SOURCE_VERSION}")
    plan_names(tools, unit, present, module_renames(shell, tools, unit))
    objects = {v: p for v in present if (p := object_path(tools.root, unit, v))}
    for version in present:
        rows, skipped = plan_decorations(tools, unit, version)
        rows += [r for r in plan_module_renames(shell, tools, unit, version, present[version])
                 if r["address"] not in {x["address"] for x in rows}]
        if rows:
            say(f"  {version}: {len(rows)} other decoration(s) or older name(s), taken over if our object defines them")
            listing([f"{r['address']:#010x} {r['from']} -> {r['to']}" for r in rows])
        listing([f"{version} decoration left: {r['from']} ({r['why']})" for r in skipped])
    say("\n[3] padding rows" + (f" (compiled objects found: {', '.join(objects)})" if objects else ""))
    if unit.module:
        say("  padding.txt covers the executable only")
    for version in present:
        port_padding(tools, unit, version, present[version], objects, write=False)
    say("\n[4] per version, with --apply")
    matching = flip(tools.root, unit, False if args.flip_matching else None)
    for version in [*present, *to_split]:
        say(f"  {version}: configure and split, compile {unit.stem}.o with ninja -j {JOBS}, relabel-initializers.py and "
            "funclets.py relabel" + (", mark-shared-comdats.py" if matching else "") + f" --unit {unit.name}")
    if not matching:
        say("  comdat marks: only for a Matching unit (--flip-matching)")
    preview_comdats(tools, unit, present, matching)
    say("\n[5-6] with --apply: undo changes outside the unit's ranges, sort the tables, list the extra functions")
    list_placeholders(tools, unit, present)
    say("[7] " + ("with --apply: run-gates.py, and every version built and checked" if args.verify else "verification: only with --verify"))
    say("\nDRY RUN: nothing was written.")


def apply(shell, tools, unit, args, snapshot, state):
    outside = fingerprint(shell)
    say("\n[1] splits")
    present, to_split = audit_splits(tools, unit, args.flip_matching)
    for version in to_split:
        path = shell.root / "config" / version / "splits.txt"
        shell.python(".claude/skills/version-backport/backport.py", "apply", version, "--only", unit.split)
        # Its own positional renames are not taken: step 2's are checked against the bytes.
        snapshot.restore([f"config/{version}/symbols.txt"])
        write_text(path, read_text(path), snapshot.files[f"config/{version}/splits.txt"])
        present[version] = split_ranges(path).get(unit.split)
        if not present[version]:
            raise PortError(f"{version}: version-backport added no split for {unit.split}")
        attention(f"{version}: new split for {unit.split}. version-backport leaves .bss and .CRT$XCU to you")
    present = {v: present[v] for v in VERSIONS if v in present}

    say(f"\n[2] names from {SOURCE_VERSION}")
    for version, rows in plan_names(tools, unit, present, module_renames(shell, tools, unit)).items():
        rename_symbols(tools, shell.root / unit.config(version) / "symbols.txt", present[version], rows)

    say("\n[3] status")
    matching = flip(shell.root, unit, True if args.flip_matching else None)
    if not matching:
        say("  not Matching: no comdat marks")
    if args.fail_after == "names":
        raise PortError("--fail-after names")

    say("\n[4] split, compile and passes")
    # The version the worktree is configured for comes last, so that it stays so.
    last = state["configured"] if state["configured"] in present else SOURCE_VERSION
    objects, copies = {}, {}
    for version in sorted(present, key=lambda v: v == last):
        state["moved"] = True
        objects[version], copies[version] = port_version(shell, tools, unit, version, present[version], matching)
        if args.fail_after == "first-version":
            raise PortError("--fail-after first-version")

    say("\n[5] padding rows")
    for version in present:
        port_padding(tools, unit, version, present[version], objects, write=True)
    if args.fail_after == "padding":
        raise PortError("--fail-after padding")

    say("\n[6] tables and scope")
    sort_tables(shell, snapshot, set(snapshot.changed()))
    changed = check_scope(shell, tools, unit, snapshot, present, to_split, args.flip_matching, outside, copies)
    say("  changed: " + (", ".join(changed) or "nothing"))
    list_placeholders(tools, unit, present)
    if args.fail_after == "scope":
        raise PortError("--fail-after scope")

    say("\n[7] verification")
    if args.verify:
        verify(shell, last)
    else:
        say("  skipped (--verify runs it). Before a push: python tools/decomp-workflow/run-gates.py, and for each version V")
        say("  python configure.py --version V && ninja all_source build/V/ok")


def verify(shell, last):
    """run-gates.py, then what CI builds in every version: all sources, and the linked images' hashes."""
    shell.python(GATES, "--repo", shell.root, echo=True)
    if missing := [v for v in VERSIONS if not any((shell.root / "orig" / v).glob("*"))]:
        raise PortError(f"--verify needs the original files of every version, orig/ has none of {', '.join(missing)}")
    for version in sorted(VERSIONS, key=lambda v: v == last):  # the version the checkout was configured for comes last
        started = time.monotonic()
        folder = [path for path in (shell.root / "config" / version).rglob("*") if path.is_file()]
        ported = {path: path.read_bytes() for path in folder}
        try:
            setup(shell, version)
            shell.run(["ninja", "all_source", f"build/{version}/ok"], timeout=VERIFY_TIMEOUT)
        finally:
            for path, data in ported.items():  # without the rows the split added
                if path.read_bytes() != data:
                    write_bytes(path, data)
        say(f"  {version}: all sources compile and every image has its hash, {time.monotonic() - started:.0f}s")


def roll_back(shell, snapshot, state):
    """Put the files back, and the build directory on the version it was configured for."""
    if snapshot.changed():
        patch = state_dir(shell.root) / f"undone-{time.strftime('%Y%m%d-%H%M%S')}.patch"
        patch.write_bytes(subprocess.run(["git", "diff", "--binary", "HEAD", "--", "config", "configure.py"], cwd=shell.root,
                                         capture_output=True).stdout)
        say(f"  what was undone, with any changes from before the run: {patch}")
    restored = snapshot.restore()
    say(f"  rolled back {len(restored)} file(s)" + (f": {', '.join(restored)}" if restored else ""))
    if state["moved"]:
        version = state["configured"] or SOURCE_VERSION
        try:
            setup(shell, version)
        except PortError as error:
            say(f"  could not configure {version} again, run configure.py: {error}")
        snapshot.restore()
    if left := snapshot.changed():
        raise PortError(f"NOT rolled back: {', '.join(left)}; the originals are in {snapshot.place(shell.root)}")
    snapshot.drop()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--repo", "--worktree", dest="repo", type=Path, default=REPO, metavar="REPO",
                        help="checkout to work on (default: the one this lies in)")
    parser.add_argument("--unit", help="unit basename (HelpSpirit) or path (Black/HelpSpirit.cpp)")
    parser.add_argument("--apply", action="store_true", help="write the changes (default: only print them)")
    parser.add_argument("--flip-matching", action="store_true", help="set the unit to Matching in configure.py first")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--verify", action="store_true", help="after --apply, run run-gates.py and build and check every version (long)")
    group.add_argument("--skip-verify", action="store_true", help="don't (the default)")
    parser.add_argument("--recover", action="store_true", help="put the files back after a run that was killed")
    parser.add_argument("--fail-after", choices=["names", "first-version", "padding", "scope"],
                        help="stop with an error after this step, to test the rollback")
    args = parser.parse_args()
    if not args.unit and not args.recover:
        parser.error("--unit is required")
    if args.fail_after and not args.apply:
        parser.error("--fail-after needs --apply")

    worktree = check_worktree(args.repo)
    if args.recover:
        with only_one(worktree):
            snapshot = Snapshot.load(worktree)
            if snapshot is None:
                say("nothing to recover")
                return 0
            say(f"put back: {', '.join(snapshot.restore()) or 'nothing had changed'}")
            snapshot.drop()
            say("run configure.py for the version you want before building")
        return 0

    if not args.apply and Snapshot.place(worktree).exists():
        raise PortError("an --apply run is going on here, or was cut short: wait for it, or run --recover")
    if not (worktree / "orig").is_dir():
        raise PortError(f"{worktree} has no orig/: put the original files there, or link the main checkout's (docs/getting_started.md)")
    tools = Tools(worktree)
    unit = Unit(worktree, args.unit)
    global SOURCE_VERSION
    SOURCE_VERSION = source_version(worktree, unit)
    if missing := [v for v in VERSIONS if unit.split in split_ranges(worktree / unit.config(v) / "splits.txt")
                   and not any((worktree / "orig" / v).glob("*"))]:
        raise PortError(f"{unit.name} is in {', '.join(missing)} too, but orig/ has no files of {'it' if len(missing) == 1 else 'them'}")
    say(f"{unit.split}{f' ({unit.module})' if unit.module else ''} in {worktree}"
        f"{'' if args.apply else ' (dry run)'}")
    if not args.apply:
        dry_run(Shell(worktree), tools, unit, args)
    else:
        with only_one(worktree):
            log = state_dir(worktree) / "log.txt"
            log.write_text("", encoding="utf-8")
            shell = Shell(worktree, log)
            state = {"configured": configured_version(worktree), "moved": False}
            snapshot = Snapshot.take(worktree)
            try:
                apply(shell, tools, unit, args, snapshot, state)
            except BaseException as error:
                kind = "interrupted" if isinstance(error, KeyboardInterrupt) else str(error) or repr(error)
                say(f"\nSTOPPED: {kind}\n  log: {log}")
                roll_back(shell, snapshot, state)
                if not isinstance(error, (PortError, KeyboardInterrupt)):
                    traceback.print_exception(error)
                return 2
            finally:
                for path in state_dir(worktree).glob("BW1W*.o"):
                    path.unlink()
            snapshot.drop()
            say(f"\nAPPLIED (not committed). Log: {log}")
    if _attention:
        say(f"\n{len(_attention)} thing(s) to look at:")
        listing([f"- {text}" for text in _attention], limit=1000, indent="  ")
    return 1 if _attention else 0


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    try:
        sys.exit(main())
    except PortError as error:
        print(f"ERROR: {error}", file=sys.stderr)
        sys.exit(2)
