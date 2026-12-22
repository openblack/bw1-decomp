#!/usr/bin/env python3
"""Check in seconds whether a header change moves the objects of units that match.

  python tools/decomp-workflow/canary-check.py                      # the version this checkout is configured for
  python tools/decomp-workflow/canary-check.py --prepare            # once, minutes: set the other versions up too
  python tools/decomp-workflow/canary-check.py --build ../bw1-110   # or use another configured checkout for its version
  python tools/decomp-workflow/canary-check.py --force              # also when no header changed

cl 6 breaks ties by the number a symbol gets, so a declaration added to a shared header can change a function that
does not use it (docs/msvc6_symbol_numbering.md), and an include added to one can change the order in which a unit's
COMDAT sections are written, which moves the linked image although every function still matches. In every version that
is set up, of 1.10, 1.20, 1.30 and Creature Isle, this compiles

  - the canaries, four functions that have shown the first kind before any other:
      LHInetWeather::LoadWeatherData      src/Black/LHInetWeather.cpp
      Base::operator new                  src/Black/Base.cpp (built without the PCH)
      WorshipSite::SaveObject             src/Black/Worship.cpp
      TattooEditor::CreateFakeCreature    src/Black/frontend.cpp
  - up to 12 (--consumers) `Matching` units that include a changed header: its own .cpp and Camera.cpp first, then those
    that name it themselves and are built without the precompiled header, then by distance. Two of them are LH3DLib units
    if LH3DLibPCH.h reads a changed header.

Each unit is compiled twice, from the merge base with --base and from the checkout's src/ and include/ (uncommitted work
included; changes of config/ and configure.py are not looked at). Both are compiled from private copies in a cache
folder, `bw1-canary` in the temp directory (--cache), which also keeps the merge base's objects for the next run. The
checkout is only read. A checkout holds one version at a time, so its own is taken from it and the others from --build
or from what --prepare set up in the cache. --prepare runs configure.py and the dtk split in a private copy.

A Matching unit fails if a section differs from the merge base's object in content or in place (tools/codegen-check.py's
comparison); a difference in names alone (a renamed function) is a NOTE. A canary unit whose object differs is scored
against the game's: it fails when a function scores lower than before, or a canary is gone.
A pass does not replace a full build of every version: this is a sample and links nothing.

Windows only: it rewrites the compile commands configure.py writes there. The original files, the compilers and the
tools are the checkout's orig/, build/compilers and build/tools, or, in a linked worktree without them, the main
checkout's. BW1_ORIG, BW1_COMPILERS, BW1_TOOLS and OBJDIFF_CLI (or --orig, --compilers, --tools) name others.

Exit status: 0 pass or no header changed, 1 an object moved, 2 could not check.
"""

import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import contextlib
import hashlib
import importlib.util
import io
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time
import zlib

try:
    import msvcrt
except ImportError:
    msvcrt = None

sys.dont_write_bytecode = True


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


REPO = Path(__file__).resolve().parents[2]
TRIAGE = Path(__file__).resolve().with_name("triage-milestone1.py")  # its include graph

VERSIONS = ["BW1W110", "BW1W120", "BW1W130", "BW1WCI"]
EPSILON = 1e-4
HEADERS = {".h", ".hh", ".hpp", ".inl", ".inc"}
SOURCES = HEADERS | {".c", ".cc", ".cpp", ".cxx"}
JOBS = min(12, os.cpu_count() or 4)  # compilers at once, over all versions
PREPARE_JOBS = 2  # dtk splits at once: each takes a core and much memory
COMPILE_TIMEOUT = 300
CONSUMERS = 12
LH3D_CONSUMERS = 2
NOTES = 8  # lines printed per unit
LH3D_PCH = "lh3dlibpch.pch"
CANARIES = {
    "LHInetWeather": {"?LoadWeatherData@LHInetWeather@@QAE?AW4LH_RETURN@@XZ": "LHInetWeather::LoadWeatherData"},
    "Base": {"??2Base@@SAPAXIPBDI@Z": "Base::operator new(size, file, line)",
             "??2Base@@SAPAXI@Z": "Base::operator new(size)"},
    "Worship": {"?SaveObject@WorshipSite@@UAEIAAVLHOSFile@@PBUMapCoords@@@Z": "WorshipSite::SaveObject"},
    "frontend": {"?CreateFakeCreature@TattooEditor@@QAEXXZ": "TattooEditor::CreateFakeCreature"},
}
CANARY_SOURCES = {f"src/black/{unit}.cpp".lower(): unit for unit in CANARIES}
FRAGILE = {"src/black/camera.cpp"}  # its section order has moved with an include in a header it reads: compiled if reached
# Labels cl numbers and label-objects.py renames after the target's: main's objects have them renamed, ours do not.
LABELS = r"|_\$[ES]_[0-9A-Fa-f]+$|^_?\?\$S\d+@"


class CheckError(RuntimeError):
    """Nothing can be said about the change."""


# --- processes and files -----------------------------------------------------------------------------------------

def child_env(**more):
    env = dict(os.environ, PYTHONDONTWRITEBYTECODE="1", **more)
    for name in ("CL", "_CL_", "GIT_DIR", "GIT_WORK_TREE", "GIT_INDEX_FILE"):
        if name not in more:
            env.pop(name, None)
    return env


def git(repo, *args, data=None, **env):
    result = subprocess.run(["git", "-C", str(repo), *args], capture_output=True, text=True, encoding="utf-8",
                            errors="replace", env=child_env(**env), input=data)
    if result.returncode:
        raise CheckError(f"git {' '.join(args[:4])} failed in {repo}: {(result.stderr or result.stdout).strip()}")
    return result.stdout


class Shared:
    """The original files, the compilers and the tools: as given, else the checkout's, else the main checkout's."""

    def __init__(self, repo, args):
        common = Path(git(repo, "rev-parse", "--path-format=absolute", "--git-common-dir").strip())
        self.roots = list(dict.fromkeys((repo, common.parent)))
        self.orig = self.find("orig", args.orig, "BW1_ORIG")
        self.compilers = self.find("build/compilers", args.compilers, "BW1_COMPILERS")
        self.tools = self.find("build/tools", args.tools, "BW1_TOOLS")
        self.objdiff = Path(os.environ.get("OBJDIFF_CLI") or self.tools / "objdiff-cli.exe")
        if not self.objdiff.is_file():
            raise CheckError(f"no objdiff-cli at {self.objdiff}: run `ninja` once in the checkout, or set OBJDIFF_CLI")

    def find(self, name, given, variable):
        if given or os.environ.get(variable):
            path = Path(given or os.environ[variable])
        else:
            path = next((root / name for root in self.roots if (root / name).is_dir()), self.roots[0] / name)
        if not path.is_dir():
            raise CheckError(f"no {name} at {path}: set the checkout up (docs/getting_started.md), or name it with "
                             f"--{name.rsplit('/', 1)[-1]} or {variable}")
        return path.resolve()


@contextlib.contextmanager
def only_one(cache, timeout):
    """One run per cache: two would write the same files. Windows drops the lock when a run ends, however it ends."""
    cache.mkdir(parents=True, exist_ok=True)
    start, told = time.monotonic(), False
    with open(cache / "lock", "a+", encoding="utf-8") as stream:
        while True:
            try:
                stream.seek(0)
                msvcrt.locking(stream.fileno(), msvcrt.LK_NBLCK, 1)
                break
            except OSError:
                if time.monotonic() - start > timeout:
                    raise CheckError(f"another canary-check.py is using {cache}") from None
                if not told:
                    print(f"waiting for another canary-check.py on {cache}", flush=True)
                told = True
                time.sleep(0.5)
        try:
            yield
        finally:
            stream.seek(0)
            msvcrt.locking(stream.fileno(), msvcrt.LK_UNLCK, 1)


def read_change(repo, base, committed_only):
    """What the checkout changes since it left base. The tree with uncommitted work is a loose object no ref names; the
    checkout and its index stay as they are."""
    base = git(repo, "merge-base", base, "HEAD").strip()
    notes, tree = [], git(repo, "rev-parse", "HEAD^{tree}").strip()
    untracked = [n for n in git(repo, "ls-files", "--others", "--exclude-standard", "-z").split("\0") if n]
    taken = [n for n in untracked if n.startswith(("src/", "include/")) and Path(n).suffix.lower() in SOURCES]
    edited = [n for n in git(repo, "diff", "--name-only", "-z", "HEAD").split("\0") if n]
    if committed_only:
        if edited or untracked:
            notes.append(f"uncommitted work left out: {len(edited)} edited, {len(untracked)} untracked files")
    elif edited or taken:
        with tempfile.TemporaryDirectory(prefix="canary-index-") as folder:
            index = os.path.join(folder, "index")
            shutil.copyfile(git(repo, "rev-parse", "--path-format=absolute", "--git-path", "index").strip(), index)
            git(repo, "add", "-u", "--", ".", GIT_INDEX_FILE=index)
            if taken:
                git(repo, "add", "--pathspec-from-file=-", "--pathspec-file-nul", data="\0".join(taken), GIT_INDEX_FILE=index)
            tree = git(repo, "write-tree", GIT_INDEX_FILE=index).strip()
        named = edited + taken
        notes.append(f"includes uncommitted work: {', '.join(named[:6])}" + (f" and {len(named) - 6} more" if len(named) > 6 else ""))
    names = [n for n in git(repo, "diff", "--name-only", "--no-renames", "-z", base, tree).split("\0") if n]
    return {"base": base, "tree": tree, "names": names, "notes": notes}


def write_sources(repo, folder, revision):
    """src/, include/ and tools/ of a revision in folder/tree. Git's index there knows what is written already."""
    tree, index = folder / "tree", folder / "index"
    (folder / "index.lock").unlink(missing_ok=True)  # left by a killed run: the cache's lock says no other one is here
    if not tree.is_dir():
        index.unlink(missing_ok=True)
        tree.mkdir(parents=True)
    rows = git(repo, "ls-tree", "-z", revision, "src", "include", "tools")
    wanted = git(repo, "mktree", "-z", data=rows).strip()
    git(repo, f"--work-tree={tree}", "read-tree", "--reset", "-u", wanted, GIT_INDEX_FILE=str(index))
    return tree


# --- configured versions -----------------------------------------------------------------------------------------

def configured_version(root):
    """The version a checkout is configured for and split, or None."""
    try:
        units = json.loads((root / "objdiff.json").read_text(encoding="utf-8"))["units"]
    except (OSError, ValueError, KeyError):
        return None
    versions = {hit[1] for unit in units if (hit := re.match(r"build[\\/](BW1\w+)[\\/]", unit.get("target_path") or ""))}
    version = versions.pop() if len(versions) == 1 else None
    return version if version and (root / "build.ninja").is_file() and (root / "build" / version / "config.json").is_file() else None


def prepare(repo, shared, cache, version, commit):
    """Configure and split one version in a private copy of commit, and keep what a check reads of it."""
    start, place = time.monotonic(), cache / "prepared" / version
    needed = {"dtk": shared.tools / "dtk.exe", "lld-link": shared.tools / "llvm/bin/lld-link.exe"}
    for name, path in needed.items():
        if not path.is_file():
            raise CheckError(f"no {name} at {path}: run `ninja` once in the checkout, or name the folder with --tools")
    if not (shared.orig / version).is_dir():
        return f"{version}: skipped, {shared.orig} has no {version}"
    work = cache / "prepared" / f"{version}.new"
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    files = subprocess.run(["git", "-C", str(repo), "archive", commit, "configure.py", "tools", "src", "include", f"config/{version}"],
                           capture_output=True, env=child_env())
    if files.returncode:
        raise CheckError(f"git archive failed: {files.stderr.decode(errors='replace').strip()}")
    with tarfile.open(fileobj=io.BytesIO(files.stdout)) as archive:
        archive.extractall(work, filter="data")
    # Hard paths to the game's files are in config.yml, so the split needs orig/ here. The junction goes right after it.
    junction = work / "orig"
    subprocess.run(["cmd", "/c", "mklink", "/J", str(junction), str(shared.orig)], check=True, capture_output=True)
    log = cache / "prepared" / f"{version}.log"
    log.unlink(missing_ok=True)
    try:
        configure = [sys.executable, "configure.py", "--version", version, "--dtk", str(needed["dtk"]), "--objdiff", str(shared.objdiff),
                     "--lld-link", str(needed["lld-link"]), "--compilers", str(shared.compilers), "--no-progress"]
        logged(configure, work, log)
        split_once(work, version, log)
        logged(["ninja", f"build/{version}/patched_compiler_headers"], work, log)
    finally:
        os.rmdir(junction)  # the link, not what it leads to
    if configured_version(work) != version:
        raise CheckError(f"{version}: configured, but without compile commands: see {log}")
    keep = {(work / "build" / version / "obj" / "Black" / f"{unit}.o") for unit in CANARIES}
    for path in (work / "build" / version).rglob("*"):
        if path.is_file() and path.suffix in (".o", ".obj", ".exe", ".dll", ".s") and path not in keep:
            path.unlink()  # 600 MB of target objects: only the canaries' are read
    for name in ("src", "include", "config"):
        shutil.rmtree(work / name)
    shutil.rmtree(place, ignore_errors=True)
    os.replace(work, place)  # the commands still name the old folder: original_map() replaces it
    return f"{version}: set up in {time.monotonic() - start:.0f}s"


def logged(argv, folder, log):
    with log.open("a", encoding="utf-8") as stream:
        stream.write(f"$ {' '.join(argv)}\n")
        stream.flush()
        code = subprocess.run(argv, cwd=folder, stdout=stream, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, env=child_env()).returncode
    if code:
        tail = "\n  ".join(log.read_text(encoding="utf-8", errors="replace").splitlines()[-12:])
        raise CheckError(f"exit {code}: {' '.join(argv[:4])}, log {log}\n  {tail}")


def split_once(root, version, log):
    """The dtk split and the compile commands that follow from it. dtk adds rows to symbols.txt, which makes the file newer
    than the split's output, and Ninja would split again: the files keep the times they had."""
    times = {path: path.stat().st_mtime_ns for path in (root / "config" / version).rglob("*") if path.is_file()}
    manifest = root / "build" / "split-only.ninja"  # Ninja brings its own manifest up to date first, which build.ninja's split is part of
    manifest.parent.mkdir(exist_ok=True)
    manifest.write_text("include build.ninja\n", encoding="utf-8")
    logged(["ninja", "-f", "build/split-only.ninja", f"build/{version}/config.json"], root, log)
    for path, when in times.items():
        os.utime(path, ns=(when, when))
    logged(["ninja", "build.ninja"], root, log)


# --- compiling ---------------------------------------------------------------------------------------------------

class Version:
    """One version's compile commands and units, from a configured checkout."""

    def __init__(self, name, root, shared):
        self.name, self.root, self.shared = name, root, shared
        listed = subprocess.run(["ninja", "-f", str(root / "build.ninja"), "-t", "compdb", "cl", "cl_label", "cl_pch"],
                                cwd=root, capture_output=True, text=True, encoding="utf-8", errors="replace")
        if listed.returncode:
            raise CheckError(f"ninja cannot read {root / 'build.ninja'}: {listed.stderr.strip()[-300:]}")
        self.commands = {row["output"].replace("\\", "/").lower(): row["command"] for row in json.loads(listed.stdout)}
        self.units = {}  # lower-case source: (object, whether the unit is Matching)
        for unit in json.loads((root / "objdiff.json").read_text(encoding="utf-8"))["units"]:
            meta = unit.get("metadata", {})
            if unit.get("base_path") and meta.get("source_path"):
                self.units[meta["source_path"].replace("\\", "/").lower()] = \
                    (unit["base_path"].replace("\\", "/"), bool(meta.get("complete")))

    def command(self, output):
        """(CL6_MAP, compiler and arguments) of an output, or None if it is not one of the plain cl 6 commands."""
        text = self.commands.get(output.lower(), "")
        match = re.match(r'cmd /c set "CL6_MAP=([^"]*)" && (\S+cl\.exe .*?)(?: && .*label-objects\.py .*)?$', text, re.S)
        return match and (match[1], match[2])

    def pch_of(self, output):
        """The precompiled header an object's command reads, or None."""
        found = self.command(output)
        return (hit[1].replace("\\", "/") if found and " /Yu" in found[1] and (hit := re.search(r" /Fp(\S+)", found[1])) else None)

    def pch_source(self, pch):
        """The source a precompiled header is compiled from, as a path in the checkout."""
        found = self.command(pch)
        original = found and re.search(r" /c (\S+)", found[1])
        if not original:
            return None
        for pair in found[0].split("|"):
            here, there = pair.split("=", 1)
            if original[1].lower().startswith(there.lower() + "\\"):
                root = found[0].split("|")[-1].split("=", 1)[0]
                return (here + original[1][len(there):])[len(root) + 1:].replace("\\", "/")
        return None

    def original_map(self, text, tree):
        """CL6_MAP with a private copy of the sources in the checkout's place. What is no source stays where it is: the
        game's SDK headers, the compilers, and the headers the build generates."""
        pairs = [pair.split("=", 1) for pair in text.split("|")]
        root, original = pairs[-1]
        moved = [(str(tree) + here[len(root):], there) for here, there in pairs[:-1]]
        moved += [(str(self.shared.orig), f"{original}\\orig"), (str(self.shared.compilers), f"{original}\\build\\compilers"),
                  (str(self.root / "build"), f"{original}\\build"), (str(tree), original)]
        return "|".join("=".join(pair) for pair in moved)

    def compiler(self, line):
        """The command with the compiler's path made absolute: build\\compilers is relative to the checkout."""
        program, arguments = line.split(" ", 1)
        if not Path(program).is_absolute():
            parts = Path(program).parts
            program = str(self.shared.compilers.joinpath(*parts[2:]) if parts[:2] == ("build", "compilers") else self.root / program)
        return f'"{program}" {arguments}'


class Side:
    """One version compiled from one copy of the sources: the merge base's or the change's."""

    def __init__(self, version, tree, out, temp, keep=False):
        self.version, self.tree, self.out, self.temp, self.keep = version, tree, out, temp, keep
        if not keep:
            shutil.rmtree(out, ignore_errors=True)

    def run(self, output, pch=None):
        """Compile an output -> (path, error lines). pch: the (header, PDB) to read."""
        cl6_map, line = self.version.command(output)
        target = self.out / output.split("/", 2)[2]
        done = Path(f"{target}.done")  # written last: a killed run leaves an object without it
        if self.keep and done.is_file() and target.is_file():
            return target, []
        target.parent.mkdir(parents=True, exist_ok=True)
        makes_pch = " /Yc" in line
        if makes_pch:
            database = self.database(output)
            line = re.sub(r" /Fp\S+", lambda _: f' /Fp"{target}"', line)
        elif pch:
            # /Zi with /Yu: the PDB keeps its name and starts as a copy of the one that built the header.
            database = target.with_suffix("") / pch[1].name
            database.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(pch[1], database)
            line = re.sub(r" /Fp\S+", lambda _: f' /Fp"{pch[0]}"', line)
        else:
            database = Path(f"{target}.pdb")
        line = re.sub(r" /Fo\S+", lambda _: f' /Fo"{target}{".o" if makes_pch else ""}"', line)
        line = re.sub(r" /Fd\S+", lambda _: f' /Fd"{database}"', line)
        env = child_env(TEMP=str(self.temp), TMP=str(self.temp), CL6_MAP=self.version.original_map(cl6_map, self.tree))
        try:
            result = subprocess.run(self.version.compiler(line), cwd=self.tree, env=env, capture_output=True, text=True, errors="replace",
                                    timeout=COMPILE_TIMEOUT)
        except subprocess.TimeoutExpired:
            return target, [f"no end after {COMPILE_TIMEOUT}s"]
        if not makes_pch:
            database.unlink(missing_ok=True)  # 10 MB each, and nothing reads them
        if result.returncode or not target.is_file():
            text = (result.stdout + result.stderr).splitlines()
            return target, [row[:300] for row in text if "error" in row.lower()][:4] or text[-4:] or ["no output"]
        done.touch()
        return target, []

    def database(self, pch):
        """The PDB that goes with a precompiled header."""
        name = re.search(r" /Fd(\S+)", self.version.command(pch)[1])[1]
        return (self.out / pch.split("/", 2)[2]).parent / name.replace("\\", "/").rsplit("/", 1)[-1]


# --- what is compiled --------------------------------------------------------------------------------------------

def distances(graph, headers):
    """{source or header: (includes between it and a changed header, changed headers it names itself)}"""
    changed = {name.lower() for name in headers}
    found, level = {key: 0 for key in changed}, 0
    edge = changed
    while edge:
        level += 1
        edge = {user for key in edge for user in graph.includers.get(key, ())} - found.keys()
        found.update((key, level) for key in edge)
    return {key: (at, len(graph.includes.get(key, set()) & changed)) for key, at in found.items() if at}


def sample(version, near, changed, count, lh3d):
    """Matching units to compile: [(source, object)]."""
    rows, stems = [], {name.rsplit(".", 1)[0] for name in changed if not name.endswith(".cpp")}
    for source, (output, matching) in version.units.items():
        # The C libraries are compiled by relative paths and read none of the game's headers.
        if not matching or not source.endswith(".cpp") or source in changed or source in CANARY_SOURCES or not version.command(output):
            continue
        if near is None:  # --force without a header change: any unit does
            distance, direct = 9, 0
        elif source in near:
            distance, direct = near[source]
        else:
            continue
        pch = version.pch_of(output)
        # The checksum only spreads the choice over the names, the same way every time.
        owner = source.rsplit(".", 1)[0] in stems or source in FRAGILE  # Camera.cpp for Camera.h
        rows.append(((not owner, distance > 1, pch is not None, distance, -direct, zlib.crc32(source.encode())), source, output, pch))
    rows.sort()
    chosen = []
    if lh3d:
        library = [row for row in rows if (row[3] or "").lower().endswith(LH3D_PCH)]
        if not library:  # the header reaches them through the precompiled header alone
            library = sorted(((0,), source, output, pch) for source, (output, matching) in version.units.items()
                             if matching and source not in changed and version.command(output)
                             and ((pch := version.pch_of(output)) or "").lower().endswith(LH3D_PCH))
        chosen = library[:LH3D_CONSUMERS]
    chosen += [row for row in rows if row not in chosen][:max(0, count - len(chosen))]
    return [(source, output) for _, source, output, _ in chosen]


# --- comparing ---------------------------------------------------------------------------------------------------

def scores(objdiff, target, compiled):
    """{function: percent} of an object against the game's. The functions are scored as the report scores them
    (relocation targets not compared), except that the report gives a function without a compiled counterpart 100% in
    a Matching unit. Those are left out."""
    result = subprocess.run([str(objdiff), "diff", "-c", "functionRelocDiffs=none", "-1", str(target), "-2",
                             str(compiled), "-o", "-", "--format", "json"], capture_output=True, env=child_env())
    if result.returncode:
        raise CheckError(f"objdiff failed for {compiled}: {result.stderr.decode(errors='replace').strip()[-300:]}")
    return {symbol["name"]: float(symbol["match_percent"]) for symbol in json.loads(result.stdout)["left"]["symbols"]
            if symbol.get("kind") == "SYMBOL_FUNCTION" and "match_percent" in symbol}


def judge_sections(codegen, before, after):
    """(whether the linked image can move, lines) for two objects compare_objects() calls different."""
    problems = codegen.compare_objects(before, after, ignore_order=False)
    if not problems:
        return False, []
    bare = [[(name, contents, tuple(relocation[:2] for relocation in relocations)) for name, contents, relocations in
             codegen.parse(path)[0]] for path in (before, after)]
    if bare[0] == bare[1]:
        return False, ["the same sections, only names differ: " + "; ".join(problems[:4])]
    if Counter(bare[0]) == Counter(bare[1]):
        return True, ["the same sections in another order (COMDAT order)", *problems[:3]]
    return True, problems[:6]


def judge_canary(version, unit, before, after, edited, codegen):
    """(failed, {title: (the merge base's percent, ours)}, lines) for a canary unit's two objects."""
    titles = CANARIES[unit]
    if not edited and not codegen.compare_objects(before, after, ignore_order=False):
        return False, {}, []
    target = version.root / "build" / version.name / f"obj/Black/{unit}.o"
    found = []
    for path in (before, after):
        # The names Ninja gives the labels, so that initializers pair with the game's. In a copy: before is kept.
        copy = after.with_name(f"{unit}-{'before' if path == before else 'after'}-labelled.o")
        shutil.copyfile(path, copy)
        labelled = subprocess.run([sys.executable, str(version.root / "tools/label-objects.py"), str(target), str(copy)],
                                  capture_output=True, text=True, errors="replace", env=child_env())
        if labelled.returncode:
            raise CheckError(f"label-objects.py failed for {unit}: {labelled.stderr.strip()[-300:]}")
        found.append(scores(version.shared.objdiff, target, copy))
    old, new = found
    rows = {title: (old.get(name), new.get(name)) for name, title in titles.items()}
    lost = [(name, was) for name, was in old.items() if (new.get(name) or 0.0) < was - EPSILON]
    lost += [(name, None) for name in titles if name not in old and (new.get(name) or 0.0) < 100.0 - EPSILON]
    return bool(lost), rows, [f"{titles.get(name, name)}: {percent(was)} before -> {percent(new.get(name))}" for name, was in lost]


def percent(value):
    return "absent" if value is None else f"{value:.2f}%"


# --- the run -----------------------------------------------------------------------------------------------------

def find_versions(repo, args, shared, cache):
    """[Version] of every version that is set up: --build's checkouts first, then this one, then the cache's copies."""
    found = {}
    for root in args.build:
        name = configured_version(root.resolve())
        if name is None:
            raise CheckError(f"--build {root}: not a configured checkout: run configure.py and `ninja build.ninja` there")
        if name not in VERSIONS:
            raise CheckError(f"--build {root}: configured for {name}, which has no canaries ({', '.join(VERSIONS)} have)")
        found[name] = root.resolve()
    for root in (repo, *(cache / "prepared" / name for name in VERSIONS)):
        name = configured_version(root)
        if name in VERSIONS:
            found.setdefault(name, root)
    return [Version(name, found[name], shared) for name in VERSIONS if name in found]


def prune(cache, keep):
    """Merge bases come and go: keep the objects of the last three used."""
    keep.mkdir(parents=True, exist_ok=True)
    os.utime(keep)
    folders = sorted((p for p in (cache / "base").iterdir() if p.is_dir()), key=lambda p: p.stat().st_mtime, reverse=True)
    for old in folders[3:]:
        shutil.rmtree(old, ignore_errors=True)


def check(repo, change, headers, args, versions, cache):
    """-> (failed, lines)"""
    start = time.monotonic()
    here = cache / ("work-" + hashlib.sha256(str(repo).lower().encode()).hexdigest()[:8])
    base = cache / "base" / change["base"][:12]
    prune(cache, base)
    before_tree, tree = write_sources(repo, base, change["base"]), write_sources(repo, here, change["tree"])
    sys.path.insert(0, str(tree / "tools"))
    codegen = load("codegen_check", tree / "tools/codegen-check.py")
    codegen.LOCAL = re.compile(codegen.LOCAL.pattern + LABELS)
    graph = load("triage_milestone1", TRIAGE).Headers(tree)
    gone = [name for name in headers if name.lower() not in graph.paths]
    if gone:
        print(f"NOTE: deleted, so its former users are not sampled: {', '.join(gone[:6])}")
    near = distances(graph, headers) if headers else None
    changed = {name.lower() for name in change["names"]}
    temp = here / "temp"
    temp.mkdir(exist_ok=True)
    prepared = time.monotonic() - start

    failed, report = False, []
    with ThreadPoolExecutor(max_workers=JOBS) as workers:
        plans = []
        for version in versions:
            # A copy of an older main can have other commands: its objects are not this one's.
            mark = hashlib.sha256("".join(sorted(version.commands.values())).encode()).hexdigest()[:8]
            sides = Side(version, before_tree, base / f"{version.name}-{mark}", temp, keep=True), Side(version, tree, here / version.name, temp)
            stale = {}  # precompiled header: whether a change reaches it
            for output in {pch for output, _ in version.units.values() if (pch := version.pch_of(output))}:
                source = version.pch_source(output)
                reads = graph.reach(source.lower(), graph.includes) if source else set()
                stale[output] = not reads.isdisjoint(changed)
            lh3d = any(old and pch.lower().endswith(LH3D_PCH) for pch, old in stale.items())
            chosen = sample(version, near, changed, args.consumers, lh3d)
            units = [(source, version.units[source][0], unit) for source, unit in CANARY_SOURCES.items() if source in version.units]
            units += [(source, output, None) for source, output in chosen]
            plans.append((version, units, stale, sides, {}))
        # Every precompiled header first: the units wait for theirs, and a waiting unit must not hold the last worker.
        for version, units, stale, sides, made in plans:
            for pch in {version.pch_of(output) for _, output, _ in units} - {None}:
                made[sides[0], pch] = workers.submit(sides[0].run, pch)
                if stale[pch]:
                    made[sides[1], pch] = workers.submit(sides[1].run, pch)

        def one(version, output, side, made):
            pch = version.pch_of(output)
            if pch is None:
                return side.run(output)
            key = (side, pch) if (side, pch) in made else (next(s for s, p in made if p == pch), pch)  # the base's, if no change reaches it
            path, errors = made[key].result()
            return (path, [f"{path.name}: {row}" for row in errors]) if errors else side.run(output, (path, key[0].database(pch)))

        jobs = [(plan, [[workers.submit(one, plan[0], output, side, plan[4]) for side in plan[3]] for _, output, _ in plan[1]])
                for plan in plans]
        for (version, units, stale, sides, _), futures in jobs:
            bad, lines, below, canaries, consumers = 0, [], [], 0, 0
            broken = {}  # first error: units it stops
            for (source, output, unit), (first, second) in zip(units, futures):
                (before, before_errors), (path, errors) = first.result(), second.result()
                name = graph.paths.get(source, source).removeprefix("src/")
                fault, notes = False, []
                if errors:
                    fault = True
                    broken.setdefault(errors[0], []).append(name)
                elif before_errors:
                    raise CheckError(f"{version.name}: {name} does not compile at the merge base: {before_errors[0]}")
                elif unit:
                    fault, rows, notes = judge_canary(version, unit, before, path, source in changed, codegen)
                    below += [f"{title} {percent(now)}" for title, (_, now) in rows.items() if now is not None and now < 100 and not fault]
                else:
                    fault, notes = judge_sections(codegen, before, path)
                canaries, consumers = canaries + bool(unit), consumers + (not unit)
                bad += fault
                lines += [f"     {'' if fault else 'NOTE '}{name}: {notes[0]}", *(f"       {row}" for row in notes[1:NOTES]),
                          *([f"       ... {len(notes) - NOTES} more"] if len(notes) > NOTES else [])] if notes else []
            lines += [f"     does not compile: {error} [{', '.join(names[:4])}{f' and {len(names) - 4} more' if len(names) > 4 else ''}]"
                      for error, names in broken.items()]
            failed = failed or bool(bad)
            built = sorted(pch.rsplit("/", 1)[-1] for pch, old in stale.items() if old)
            report.append(f"{'FAIL' if bad else 'ok  '} {version.name}: {canaries} canary units and {consumers} Matching consumers, "
                          + (f"{bad} moved" if bad else "all as before")
                          + (f" ({', '.join(below)})" if below else "")
                          + f"; the change {'reaches ' + ' '.join(built) if built else 'reaches no PCH'}")
            report += lines
            if args.verbose:
                report.append(f"     {version.name} ({version.root}) consumers: "
                              + ", ".join(graph.paths.get(source, source).rsplit("/", 1)[-1] for source, _, unit in units if not unit))
    for version in versions:
        shutil.rmtree(here / version.name, ignore_errors=True)
    return failed, report, prepared


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--repo", "--worktree", type=Path, default=REPO, help="checkout to check (default: the one this lies in)")
    parser.add_argument("--base", default="origin/main", help="compare with the merge base of HEAD and this (default origin/main)")
    parser.add_argument("--committed-only", action="store_true", help="HEAD only, without uncommitted work")
    parser.add_argument("--force", action="store_true", help="compile even if no header changed")
    parser.add_argument("--consumers", type=int, default=CONSUMERS, metavar="N", help=f"Matching consumers per version (default {CONSUMERS})")
    parser.add_argument("--build", type=Path, action="append", default=[], metavar="DIR",
                        help="a checkout configured for another version, only read (repeatable)")
    parser.add_argument("--prepare", nargs="*", choices=VERSIONS, metavar="VERSION",
                        help="set versions up in the cache and exit (default: all that are not); again after flags changed in configure.py")
    parser.add_argument("--cache", type=Path, help="working folder (default: bw1-canary in the temp directory)")
    parser.add_argument("--orig", type=Path, help="the original files (default: orig, or $BW1_ORIG)")
    parser.add_argument("--compilers", type=Path, help="the compilers (default: build/compilers, or $BW1_COMPILERS)")
    parser.add_argument("--tools", type=Path, help="dtk, objdiff-cli and llvm (default: build/tools, or $BW1_TOOLS)")
    parser.add_argument("--verbose", action="store_true", help="name the consumers that were compiled")
    parser.add_argument("--lock-timeout", type=int, default=600, metavar="SECONDS", help="how long to wait for another run on this cache")
    args = parser.parse_args()
    if msvcrt is None:
        raise CheckError("canary-check.py runs on Windows only: it rewrites the compile commands configure.py writes there")

    start, repo = time.monotonic(), args.repo.resolve()
    if not (repo / "configure.py").is_file():
        parser.error(f"not a bw1-decomp checkout: {repo}")
    cache = (args.cache or Path(tempfile.gettempdir()) / "bw1-canary").resolve()
    change = read_change(repo, args.base, args.committed_only)
    headers = [name for name in change["names"] if Path(name).suffix.lower() in HEADERS and name.startswith(("src/", "include/"))]
    if args.prepare is None:
        for note in change["notes"]:
            print(f"NOTE: {note}")
        if not headers and not args.force:
            print(f"PASS: no header among the {len(change['names'])} changed files, nothing to check")
            return 0
        print(f"{len(headers)} header(s) changed{': ' if headers else ''}{', '.join(headers[:8])}{' ...' if len(headers) > 8 else ''}", flush=True)
    shared = Shared(repo, args)
    with only_one(cache, args.lock_timeout):
        if args.prepare is not None:
            there = {version.name for version in find_versions(repo, args, shared, cache)}
            wanted = args.prepare or [version for version in VERSIONS if version not in there]
            print(f"setting up {', '.join(wanted) or 'nothing: every version is there'}", flush=True)
            with ThreadPoolExecutor(max_workers=PREPARE_JOBS) as workers:
                for line in workers.map(lambda version: prepare(repo, shared, cache, version, change["base"]), wanted):
                    print(line, flush=True)
            return 0
        versions = find_versions(repo, args, shared, cache)
        if not versions:
            raise CheckError(f"no version is set up: configure and split this checkout for one of {', '.join(VERSIONS)}, or run with --prepare")
        failed, report, prepared = check(repo, change, headers, args, versions, cache)
    print("\n".join(report))
    if left := [name for name in VERSIONS if name not in {version.name for version in versions}]:
        print(f"NOTE: not checked, not set up: {', '.join(left)} (--prepare, or --build a checkout configured for it)")
    print(f"{'FAIL' if failed else 'PASS'}: {len(versions)} version(s) in {time.monotonic() - start:.1f}s (preparing {prepared:.1f}), "
          f"merge base {change['base'][:8]}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    try:
        sys.exit(main())
    except CheckError as error:
        print(f"ERROR: {error}", file=sys.stderr)
        sys.exit(2)
    except KeyboardInterrupt:
        print("interrupted", file=sys.stderr)
        sys.exit(2)
