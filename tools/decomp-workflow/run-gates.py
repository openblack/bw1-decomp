#!/usr/bin/env python3
"""Run bw1-decomp's lint gates locally, in parallel, with one short verdict.

Hard gates (exit 1 on failure), as .github/workflows/lint.yml runs them:
  - every `python tools/split-gaps.py ...` step in lint.yml (parsed from the file, not hardcoded)
  - tools/check-tables.py, tools/check-symbols-order.py
  - tools/check_addr_comments.py   (changed sources; whole tree with --full or when a symbols.txt changed)
  - clang-format 22 --dry-run --Werror on src/ files (changed; whole src/ with --full), honouring
    .clang-format-ignore and CI's GameSpy exclusion
  - mac-crosscheck.py (beside this script, not CI): address comments, names and signatures against the Mac symbols. A
    `null` or `inlined` on something BW1M119 or BW1MCI119 has fails. It runs on every change, headers alone included.
    Its review items (calls the Mac body makes and ours does not, invented names) are printed; --strict-mac fails on them
Advisory (listed, never fail unless --strict):
  - tools/minmax-scan.py (scan only, no compiles)   - tools/review-lint.py (added lines vs base)

"Changed" = files differing from merge-base(BASE, HEAD) plus staged, unstaged and untracked files.

  python tools/decomp-workflow/run-gates.py                 # what this checkout changes
  python tools/decomp-workflow/run-gates.py --full
  python tools/decomp-workflow/run-gates.py --repo path/to/worktree --base origin/main --strict
"""

import argparse
from concurrent.futures import ThreadPoolExecutor
import fnmatch
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import time

REPO = Path(__file__).resolve().parents[2]
CPP = {".c", ".cpp", ".h", ".hpp", ".inl"}
VENDORED = ("src/GameSpy/", "src/zlib/", "src/jpeg/", "src/mpg123/", "src/bink/", "src/IFC/")  # as mac-crosscheck.py has them
GAMESPY = "src/GameSpy/src/GameSpy/"  # CI's clang-format exclude-regex
TIMEOUT = 600  # seconds per gate command
MAC = "mac-crosscheck"
MINMAX = "minmax-scan"
# What an advisory tool prints per hit: "file:line: ..." or minmax-scan's "    -> replacement". Not "file: no candidates".
HIT = re.compile(r"^\S.*:\d+: |^\s+-> ", re.M)


def git(repo, *args):
    return subprocess.run(["git", "-c", "core.quotepath=off", *args], cwd=repo, capture_output=True, text=True, encoding="utf-8",
                          errors="replace", check=True).stdout


def changed_files(repo, base):
    merge_base = git(repo, "merge-base", base, "HEAD").strip()
    names = set()
    for args in (["diff", "--name-only", "--no-renames", merge_base, "HEAD"],
                 ["diff", "--name-only", "--no-renames"],
                 ["diff", "--name-only", "--no-renames", "--cached"],
                 ["ls-files", "--others", "--exclude-standard"]):
        names.update(line.strip().replace("\\", "/") for line in git(repo, *args).splitlines() if line.strip())
    return sorted(names)


def ignore_patterns(repo):
    path = repo / ".clang-format-ignore"
    if not path.is_file():
        return []
    return [line.strip() for line in path.read_text().splitlines() if line.strip() and not line.startswith("#")]


def ignored(rel, patterns):
    return rel.startswith(GAMESPY) or any(fnmatch.fnmatch(rel, p) or fnmatch.fnmatch(rel, p.rstrip("*") + "*")
                                          for p in patterns)


def split_gaps_commands(repo):
    """Every split-gaps step in lint.yml, as argv lists."""
    text = (repo / ".github" / "workflows" / "lint.yml").read_text(encoding="utf-8")
    found = re.findall(r"^\s*(?:-\s+)?run:\s*(python3?\s+tools/split-gaps\.py\b.*?)\s*$", text, re.M)
    return [[sys.executable, *shlex.split(line)[1:]] for line in found]


def run(name, argv, repo, hard=True, advisory=False):
    start = time.monotonic()
    try:
        result = subprocess.run(argv, cwd=repo, capture_output=True, text=True, encoding="utf-8", errors="replace",
                                timeout=TIMEOUT)
        code, out = result.returncode, (result.stdout + result.stderr).rstrip()
    except subprocess.TimeoutExpired:
        code, out = 124, f"TIMEOUT after {TIMEOUT}s"
    except OSError as error:
        code, out = 127, str(error)
    hits = advisory and bool(HIT.search(out))
    if hard and hits and name.startswith(MINMAX):
        code = code or 1  # a scan exits 0 whatever it finds
    return {"name": name, "hard": hard, "hits": hits, "code": code, "out": out, "secs": time.monotonic() - start}


def clang_format_jobs(repo, files, binary):
    """clang-format in batches of 50 files (Windows command-line limit)."""
    return [(f"clang-format[{i // 50}]", [binary, "--dry-run", "--Werror", *files[i:i + 50]])
            for i in range(0, len(files), 50)]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--repo", type=Path, default=REPO, help="checkout to check (default: the one this lies in)")
    parser.add_argument("--base", default="origin/main", help="ref changed files are taken against (default origin/main)")
    parser.add_argument("--full", action="store_true", help="whole tree instead of changed files")
    parser.add_argument("--strict", action="store_true", help="advisory gates (minmax-scan, review-lint) fail too")
    parser.add_argument("--strict-mac", action="store_true", help="mac-crosscheck's review items fail too")
    parser.add_argument("--clang-format", default="clang-format", help="clang-format binary (must be major 22)")
    parser.add_argument("-j", "--jobs", type=int, default=min(8, os.cpu_count() or 8),
                        help="gates at once (default: one per core, 8 at most)")
    parser.add_argument("-v", "--verbose", action="store_true", help="print output of passing gates too")
    args = parser.parse_args()

    repo = args.repo.resolve()
    if not (repo / "tools" / "split-gaps.py").is_file():
        parser.error(f"not a bw1-decomp checkout: {repo}")
    py = sys.executable
    jobs = []  # (name, argv, hard[, advisory])

    splits = split_gaps_commands(repo)
    if not splits:
        sys.exit("Found no split-gaps steps in .github/workflows/lint.yml: the parser needs updating.")
    for i, argv in enumerate(splits):
        label = " ".join(w for w in argv[2:] if not w.startswith("0x"))[:90]
        jobs.append((f"split-gaps#{i:02d} {label}", argv, True))
    jobs.append(("check-tables", [py, "tools/check-tables.py"], True))
    jobs.append(("check-symbols-order", [py, "tools/check-symbols-order.py"], True))

    changed = None if args.full else changed_files(repo, args.base)
    sources = [f for f in (changed or []) if Path(f).suffix.lower() in CPP and f.startswith(("src/", "include/"))
               and (repo / f).is_file()]
    patterns = ignore_patterns(repo)
    own = [f for f in sources if not ignored(f, patterns)]

    # check_addr_comments: a symbols.txt change can break comments in files the branch did not touch.
    symbols_changed = any(re.match(r"config/[^/]+/(?:[^/]+/)?symbols\.txt$", f) for f in (changed or []))
    if args.full or symbols_changed:
        jobs.append(("check_addr_comments (all)", [py, "tools/check_addr_comments.py"], True))
    elif own:
        jobs.append((f"check_addr_comments ({len(own)} files)", [py, "tools/check_addr_comments.py", *own], True))

    # clang-format 22, src/ only (as CI's check-path).
    binary = shutil.which(args.clang_format)
    version = subprocess.run([binary, "--version"], capture_output=True, text=True).stdout if binary else ""
    if not re.search(r"version 22\.", version):
        jobs.append(("clang-format version", [py, "-c", f"import sys; sys.exit('need clang-format 22, found: {version.strip() or 'none'}')"], True))
    else:
        if args.full:
            fmt = sorted(p.relative_to(repo).as_posix() for p in (repo / "src").rglob("*")
                         if p.suffix.lower() in CPP and p.is_file())
            fmt = [f for f in fmt if not ignored(f, patterns)]
        else:
            fmt = [f for f in own if f.startswith("src/")]
        for name, argv in clang_format_jobs(repo, fmt, binary):
            jobs.append((name, argv, True))

    # Mac symbols and code: errors fail, review items are notes.
    jobs.append((f"{MAC} vs {args.base}", [py, str(Path(__file__).resolve().with_name("mac-crosscheck.py")), "--repo", str(repo),
                                           "--base", args.base, *(["--strict"] if args.strict_mac else [])], True))

    # Advisory: hits are always printed, and fail only with --strict.
    scan = [f for f in own if f.startswith("src/")]
    if args.full:
        jobs.append((f"{MINMAX} (all, advisory)", [py, "tools/minmax-scan.py", "--all"], args.strict, True))
    elif scan:
        jobs.append((f"{MINMAX} ({len(scan)} files, advisory)", [py, "tools/minmax-scan.py", *scan], args.strict, True))
    jobs.append((f"review-lint vs {args.base} (advisory)", [py, "tools/review-lint.py", args.base,
                                                            *(["--fail"] if args.strict else [])], args.strict, True))

    start = time.monotonic()
    print(f"repo {repo} | {'full tree' if args.full else f'{len(changed)} changed files vs merge-base({args.base})'}"
          f" | {len(splits)} split-gaps steps | {len(jobs)} jobs on {args.jobs} threads", flush=True)
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        results = list(pool.map(lambda job: run(job[0], job[1], repo, *job[2:]), jobs))

    # The Mac gate may not pass by having looked at nothing: it has to report a verdict, on files if any changed.
    for r in results:
        if r["name"].startswith(MAC) and not r["code"]:
            verdict = re.search(r"^mac-crosscheck: .*PASS", r["out"], re.M)
            if not verdict or "no changed sources" in verdict[0] and any(not f.startswith(VENDORED) for f in sources):
                r["code"], r["out"] = 1, f"mac-crosscheck.py checked none of the {len(sources)} changed source file(s)\n{r['out']}"

    failed = [r for r in results if r["code"] and r["hard"]]
    for r in results:
        mac = r["name"].startswith(MAC)
        notes = r["hits"] or mac and re.search(r"^(?:REVIEW|CHECKLIST|UNTOUCHED|SKIPPED)", r["out"], re.M)
        if r["code"] and r["hard"]:
            status = "FAIL"
        elif r["code"] or notes:
            status = "NOTE"
        else:
            status = "ok"
        if status != "ok" or args.verbose:
            lines = r["out"].splitlines()
            print(f"[{status}] {r['name']} ({r['secs']:.1f}s, exit {r['code']})")
            limit = 120 if mac else 25
            for line in lines[:limit]:
                print("    " + line)
            if len(lines) > limit:
                print(f"    ... {len(lines) - limit} more lines")
    passed = sum(1 for r in results if not r["code"])
    print(f"{'FAIL' if failed else 'PASS'}: {passed}/{len(results)} jobs exited 0, {len(failed)} hard failures,"
          f" {time.monotonic() - start:.1f}s wall")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
