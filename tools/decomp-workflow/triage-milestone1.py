#!/usr/bin/env python3
"""Rank the open units of openblack/bw1-decomp milestone 1 ("Fully Link"). Read-only.

Sources: the milestone's parent issues and sub-issues (GraphQL, paginated), open PRs, configure.py,
a BW1W120 report.json (without one: sizes from splits.txt/symbols.txt, matches estimated from the open tiers),
config/<V>/{splits,symbols}.txt, and the BW1M119 Mac symbols.

The report is the checkout's build/BW1W120/report.json (`ninja build/BW1W120/report.json`) or --report. The header line
names it, with its date, and a warning if it is older than the main the checkout is based on. GitHub is read through the
`gh` CLI, which has to be logged in.

Dropped: assigned (parent or any sub-issue), already Matching, LHDialogLib, LH3DBoundingBox, covered by an open PR,
and units within 3 configure.py lines of one whose line is about to change:
  - a unit an open PR works on, if that PR changes configure.py: not Matching yet, and named in the PR's title or
    changed by more than 5 lines (not a consumer a header PR adjusts). A PR that leaves configure.py alone, such as a
    "Work on Matching" one over many units, blocks its own units and none beside them;
  - the unit of an assigned issue that may be flipped: every 1.20 function matches, or 90% and more fuzzy (or no
    report), and no open PR already works on it without changing configure.py.

Score (0-100, higher = better pick):
  size 20    bytes of unmatched code: full up to 1.5 KB, zero from 25 KB
  count 10   unmatched functions: full up to 4, zero from 40
  yield 15   functions still under 50% (undecompiled work gains reliably; 95-99.9% leftovers are often tie-breaks);
             10 when every function already matches in 1.20, so only the flip is left
  90% 25     fuzzy >= 90: how few placeholder symbols (fn_/lbl_/data_) are left in the unit's splits, all versions;
             below 90: fuzzy share, at most half
  Mac 20     share of the unmatched functions whose Class::Method is in the Mac symbols
  tiers 10   open, unassigned sub-issues (50%, 90% + symbols, fully linked)
  minus      15 PCH_RISK: BlackPCH.h, GlobalGameLists.h or LH3DLibPCH.h includes an owning header (run canary-check.py
             early); 10 an open PR edits an owning header; 5 more than 100 .cpp files include one

  python tools/decomp-workflow/triage-milestone1.py --top 15
  python tools/decomp-workflow/triage-milestone1.py --batch 6          # mutually non-conflicting
  python tools/decomp-workflow/triage-milestone1.py --batch 6 --json
  python tools/decomp-workflow/triage-milestone1.py --unit Wallhug     # one unit, claimed or not
  python tools/decomp-workflow/triage-milestone1.py --excluded         # why the others were dropped
"""

import argparse
from bisect import bisect_left
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
import json
import math
from pathlib import Path
import re
import subprocess
import sys
import time

REPO = "openblack/bw1-decomp"
MILESTONE = 1
VERSIONS = ("BW1W100", "BW1W110", "BW1W120", "BW1W130", "BW1WCI")
WIDE_HEADER = 100  # .cpp files including an owning header
SPACING = 3  # configure.py lines: a distance of 3 or less puts both changes in one diff hunk (git's -U3 context)
FLIP_FUZZY = 90.0  # an assigned unit from here on may be set to Matching
FILES_LISTED = 100  # GitHub lists no more files of a PR than this
BLOCKED = {"lhdialoglib": "LHDialogLib: linker-blocked", "lh3dboundingbox": "LH3DBoundingBox: x87 tie-break"}
RISK_ROOTS = ("src/Black/BlackPCH.h", "src/Black/GlobalGameLists.h",
              "src/Lionhead/LH3DLib/development/LH3DLibPCH.h")
PLACEHOLDER = re.compile(r"(?:^|[?@_])(?:fn|lbl|data|sub|pef)_(?:0x)?[0-9A-Fa-f]{6,}")
GAP = re.compile(r"^gap_\d+_[0-9A-Fa-f]+_")  # bytes no symbol covers: under 16 is alignment padding, more is unnamed code
GENERATED = re.compile(r"^(?:_\$[ES]|\$|\?\?_|\?\$S|__real@|__xmm)")

ISSUES_QUERY = """
query($endCursor: String) {
  repository(owner: "openblack", name: "bw1-decomp") {
    milestone(number: %d) {
      issues(first: 100, after: $endCursor, states: OPEN) {
        pageInfo { hasNextPage endCursor }
        nodes {
          number title body
          parent { number milestone { number } }
          assignees(first: 10) { nodes { login } }
          subIssues(first: 50) { nodes { number title state assignees(first: 10) { nodes { login } } } }
        }
      }
    }
  }
}""" % MILESTONE


# --- GitHub ----------------------------------------------------------------------------------

def gh(*args):
    for attempt in range(3):
        try:
            result = subprocess.run(["gh", *args], capture_output=True, text=True, encoding="utf-8", timeout=60)
            error = result.stderr.strip()
            if result.returncode == 0:
                return result.stdout
        except subprocess.TimeoutExpired:
            error = "timed out after 60s"
        time.sleep(1 + attempt)
    sys.exit(f"gh {' '.join(args[:3])} failed: {error}")


def tier_of(title):
    text = title.lower()
    if "fully linked" in text:
        return "fully linked"
    if "90%" in text:
        return "90% + symbols"
    if "50%" in text:
        return "50%"
    return title.split(": ", 1)[-1]


def fetch_issues():
    pages = json.loads(gh("api", "graphql", "--paginate", "--slurp", "-f", f"query={ISSUES_QUERY}"))
    issues = []
    for page in pages:
        for node in page["data"]["repository"]["milestone"]["issues"]["nodes"]:
            if node["parent"] and (node["parent"]["milestone"] or {}).get("number") == MILESTONE:
                continue  # a sub-issue that carries the milestone itself: listed under its parent
            source = re.search(r"`src/([^`]+\.(?:cpp|c|asm))`", node["body"] or "")
            issues.append({
                "number": node["number"], "title": node["title"], "name": node["title"].split(":")[0].strip(),
                "source": source.group(1) if source else None,
                "assignees": [a["login"] for a in node["assignees"]["nodes"]],
                "subs": [{"number": s["number"], "tier": tier_of(s["title"]), "open": s["state"] == "OPEN",
                          "assignees": [a["login"] for a in s["assignees"]["nodes"]]}
                         for s in node["subIssues"]["nodes"]],
            })
    return issues


def fetch_prs():
    return json.loads(gh("pr", "list", "--repo", REPO, "--state", "open", "--limit", "100",
                         "--json", "number,title,isDraft,author,files"))


# --- repository ------------------------------------------------------------------------------

def read(path):
    return path.read_text(encoding="utf-8", errors="replace")


def configure_units(root):
    """{lowercase source path: (line, status, path)} from configure.py's object lists."""
    units = {}
    pattern = re.compile(r'\b\w*Object\(\s*(\w+)[^,"]*,\s*"([^"]+)"')
    for number, line in enumerate(read(root / "configure.py").splitlines(), 1):
        match = pattern.search(line)
        if match and not line.lstrip().startswith("#"):
            units[match.group(2).lower()] = (number, match.group(1), match.group(2))
    return units


def main_commit(root):
    """(HEAD, the main it is based on, when that was committed): their merge base, or HEAD itself without an origin/main."""
    def git(*args):
        return subprocess.run(["git", "-C", str(root), *args], capture_output=True, text=True).stdout.strip()

    head = git("rev-parse", "HEAD")
    base = git("merge-base", "HEAD", "origin/main") or head
    return head, base, int(git("show", "-s", "--format=%ct", base) or 0)


def load_report(path):
    """A usable report.json -> ({unit: entry}, {path, time}); (None, None) if it is none."""
    try:
        units = {u["name"].split("/", 1)[1].lower(): u for u in json.loads(read(path))["units"]}
        return (units, {"path": str(path), "time": path.stat().st_mtime}) if units else (None, None)
    except (OSError, ValueError, KeyError, IndexError, TypeError):
        return None, None


def report_label(source):
    """`build/BW1W120/report.json of 2026-12-22 06:32`"""
    if source is None:
        return "no report"
    return f"{source['path']} of {time.strftime('%Y-%m-%d %H:%M', time.localtime(source['time']))}"


def config_files(root, version, name, dlls):
    """[(address bias, path)] of a version's splits.txt or symbols.txt: the executable's, then each DLL's. All DLLs are
    linked at one base address, so each one's addresses get a bias of their own that keeps them apart."""
    folder = root / "config" / version
    modules = sorted(p.name for p in folder.iterdir() if (p / "splits.txt").is_file()) if dlls else []
    return [(0, folder / name), *(((i + 1) << 32, folder / module / name) for i, module in enumerate(modules))]


def load_ranges(root, version, dlls=True):
    """{lowercase source: [(section, start, end)]} from splits.txt, the DLLs' (LHAudio, LHLog, ...) too."""
    ranges = {}
    for bias, path in config_files(root, version, "splits.txt", dlls):
        current = None
        for line in read(path).splitlines():
            if line and not line[0].isspace():
                current = ranges.setdefault(line.rstrip(": ").lower(), [])
            elif current is not None:
                match = re.match(r"\s+(\S+)\s+start:0x([0-9A-Fa-f]+) end:0x([0-9A-Fa-f]+)", line)
                if match:
                    current.append((match.group(1), bias + int(match.group(2), 16), bias + int(match.group(3), 16)))
    return ranges


SYMBOL = re.compile(r"^(.+?) = ([^:;]+):0x([0-9A-Fa-f]+); // (.*)$")


def load_symbols(root, version, dlls=True):
    """Sorted [(address, name, section, is function, size)] of one version's executable and, with load_ranges()'s
    biased addresses, its DLLs."""
    symbols = []
    for bias, path in config_files(root, version, "symbols.txt", dlls):
        for line in read(path).splitlines():
            match = SYMBOL.match(line)
            if match:
                size = re.search(r"size:0x([0-9A-Fa-f]+)", match.group(4))
                symbols.append((bias + int(match.group(3), 16), match.group(1), match.group(2),
                                "type:function" in match.group(4), int(size.group(1), 16) if size else 0))
    symbols.sort()
    return symbols


def in_ranges(symbols, ranges):
    for section, start, end in ranges:
        for i in range(bisect_left(symbols, (start,)), len(symbols)):
            if symbols[i][0] >= end:
                break
            if symbols[i][2] == section:
                yield symbols[i]


class MacSymbols:
    def __init__(self, root, version="BW1M119"):
        names = set()
        for path in (root / "config" / version).rglob("symbols.txt"):
            names.update(line.split(" = ", 1)[0].lstrip(".") for line in read(path).splitlines() if " = " in line)
        self.names = sorted(names)

    def has(self, windows_name):
        """True/False, or None for a name with no Mac counterpart to look for."""
        if PLACEHOLDER.search(windows_name) or GAP.match(windows_name):
            return False
        prefix = self.prefix(windows_name)
        if prefix is None:
            return None
        i = bisect_left(self.names, prefix)
        return i < len(self.names) and self.names[i].startswith(prefix)

    @staticmethod
    def prefix(name):
        if GENERATED.match(name) or "?$" in name:
            return None
        special = re.match(r"^\?\?([01])((?:\w+@)+)@", name)
        normal = re.match(r"^\?(\w+)@((?:\w+@)*)@", name)
        if special:
            method, scopes = ("__ct", "__dt")[int(special.group(1))], special.group(2)
        elif normal:
            method, scopes = normal.group(1), normal.group(2)
        else:
            return None
        scopes = scopes.split("@")[:-1][::-1]
        if not scopes:
            return f"{method}__F"
        qualified = "".join(f"{len(s)}{s}" for s in scopes)
        return f"{method}__{f'Q{len(scopes)}' if len(scopes) > 1 else ''}{qualified}"


class Headers:
    """Include graph of src/ and include/, conditionals ignored (so a header one version includes counts)."""

    INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"]([^>"]+)[>"]', re.M)
    CLASS = re.compile(r"^[ \t]*(?:class|struct)[ \t]+(\w+)[ \t]*(?::[^;{]*)?\{?[ \t]*$", re.M)
    ROOTS = ("include", "src", "src/Lionhead/LH3DLib/development", "src/LHALL/Released/Headers")

    def __init__(self, root):
        skip = ("src/zlib/", "src/jpeg/", "src/mpg123/", "src/bink/", "src/IFC/")
        self.paths, texts = {}, {}
        for top in ("src", "include"):
            for path in (root / top).rglob("*"):
                rel = path.relative_to(root).as_posix()
                if path.suffix.lower() in (".h", ".inl", ".hpp", ".cpp") and not rel.startswith(skip):
                    self.paths[rel.lower()] = rel
        keys = sorted(self.paths)
        with ThreadPoolExecutor(16) as pool:
            texts = dict(zip(keys, pool.map(lambda k: read(root / self.paths[k]), keys)))
        self.includes, self.includers, self.classes = {}, defaultdict(set), defaultdict(set)
        for key, text in texts.items():
            targets = {t for t in (self.resolve(key, i) for i in self.INCLUDE.findall(text)) if t}
            self.includes[key] = targets
            for target in targets:
                self.includers[target].add(key)
            if not key.endswith(".cpp"):
                for name in self.CLASS.findall(text):
                    self.classes[name].add(key)
        self.risk = {}  # header -> the risk roots that reach it
        for name in RISK_ROOTS:
            for key in self.reach(name.lower(), self.includes):
                self.risk.setdefault(key, []).append(name.rsplit("/", 1)[1])

    def resolve(self, includer, spec):
        spec = spec.replace("\\", "/").lower()
        for base in (includer.rsplit("/", 1)[0], *(r.lower() for r in self.ROOTS)):
            parts = []
            for part in f"{base}/{spec}".split("/"):
                if part == "..":
                    parts = parts[:-1]
                elif part != ".":
                    parts.append(part)
            if "/".join(parts) in self.paths:
                return "/".join(parts)
        return None

    @staticmethod
    def reach(start, graph):
        seen, stack = {start}, [start]
        while stack:
            for key in graph.get(stack.pop(), ()):
                if key not in seen:
                    seen.add(key)
                    stack.append(key)
        return seen

    def owning(self, source, function_names, unmatched):
        """The same-named header, and those of a class that holds a quarter of the unit's functions or an unmatched one."""
        stem = f"src/{source}".rsplit(".", 1)[0].lower()
        owners = [f"{s}.h" for s in (stem, f"{stem}s", stem.removesuffix("s")) if f"{s}.h" in self.paths][:1]
        scopes = Counter(s for s in map(self.scope, function_names) if s)
        classes = [name for name, count in scopes.most_common(3) if count * 4 >= sum(scopes.values())]
        classes += sorted({s for s in map(self.scope, unmatched) if s} - set(classes))
        for name in classes:
            owners += sorted(k for k in self.classes.get(name, ()) if k not in owners)
        return owners

    @staticmethod
    def scope(name):
        match = re.match(r"^\?(?:\?[01]|\w+@)(\w+)@@", name)
        return match.group(1) if match else None


# --- triage ----------------------------------------------------------------------------------

def falloff(value, full, zero):
    """1 up to `full`, 0 from `zero`, logarithmic between."""
    if value <= full:
        return 1.0
    return max(0.0, 1 - math.log((value + 1) / (full + 1)) / math.log((zero + 1) / (full + 1)))


def changes_configure(pr):
    """Whether a PR changes configure.py. One whose list of files is cut counts as one that does."""
    return len(pr["files"]) >= FILES_LISTED or any(file["path"].lower() == "configure.py" for file in pr["files"])


def pr_work(prs, units):
    """Three dictionaries. {lowercase source: PR number} of every unit a PR touches or names in its title (a PR may
    have no files yet); {source: [PRs]} of the units it works on; {header: PRs}."""
    def stem(key):
        return key.rsplit("/", 1)[-1].rsplit(".", 1)[0]

    stems = {}
    for key in units:
        stems.setdefault(stem(key), key)
    covered, worked, headers = {}, defaultdict(list), defaultdict(set)
    for pr in prs:
        title = pr["title"].split(":", 1)[0] if ":" in pr["title"] else ""
        named = {name.lower().removesuffix(".cpp") for name in re.split(r"[,\s]+|\band\b", title)} & stems.keys()
        touched = {}
        for file in pr["files"]:
            path = file["path"].lower()
            if path.startswith("src/"):
                if path[4:] in units:
                    touched[path[4:]] = file.get("additions", 0) + file.get("deletions", 0)
                elif path.endswith((".h", ".inl")):
                    headers[path].add(pr["number"])
        for key in [*touched, *sorted(stems[name] for name in named)]:
            covered.setdefault(key, pr["number"])
            if units[key][1] != "Matching" and (stem(key) in named or touched.get(key, 0) > 5) and pr not in worked[key]:
                worked[key].append(pr)
    return covered, {key: found for key, found in worked.items() if found}, headers


def pr_units(prs, units):
    """pr_work(), but the second dictionary is {source: PR number} of the units whose configure.py line an open PR may
    change: it works on the unit and changes configure.py."""
    covered, worked, headers = pr_work(prs, units)
    anchor_units = {key: number for key, found in worked.items()
                    if (number := next((pr["number"] for pr in found if changes_configure(pr)), None))}
    return covered, anchor_units, headers


def may_flip(key, report):
    """Whether the assigned unit may be set to Matching soon, which changes its configure.py line."""
    entry = report.get(key.rsplit(".", 1)[0]) if report is not None else None
    if entry is None:
        return True
    left = any((f.get("fuzzy_match_percent") or 0.0) < 100.0 and not (GAP.match(f["name"]) and int(f["size"]) < 16)
               for f in entry.get("functions", []))
    return not left or (entry["measures"].get("fuzzy_match_percent") or 0.0) >= FLIP_FUZZY


def near(line, anchors):
    """The closest anchor within SPACING configure.py lines, or None."""
    hits = [(abs(line - at), why) for at, why in anchors if abs(line - at) <= SPACING]
    return min(hits)[1] if hits else None


def measure(unit, issue, report, ranges, symbols, mac, headers, pr_headers):
    """The numbers one candidate is scored on."""
    key = unit["source"].lower()
    entry = report.get(key.rsplit(".", 1)[0]) if report is not None else None
    estimated = entry is None
    if entry:
        functions = [(f["name"], int(f["size"]), f.get("fuzzy_match_percent") or 0.0) for f in entry["functions"]]
        measures = entry["measures"]
        fuzzy = measures.get("fuzzy_match_percent") or 0.0
        padding = [f for f in functions if GAP.match(f[0]) and f[1] < 16]
        functions = [f for f in functions if f not in padding]
        total = int(measures.get("total_code") or 0)
        left_code = total - int(measures.get("matched_code") or 0) - sum(f[1] for f in padding)
        left = [f for f in functions if f[2] < 100.0]
        sections = {s["name"]: round(s.get("fuzzy_match_percent") or 0.0, 1) for s in entry["sections"]
                    if s["name"] != ".text" and (s.get("fuzzy_match_percent") or 0.0) < 100.0}
    else:
        functions = [(name, size, None) for _, name, section, function, size in
                     in_ranges(symbols["BW1W120"], ranges["BW1W120"].get(key, [])) if function and section == ".text"]
        tiers = {s["tier"] for s in issue["subs"] if s["open"]}
        fuzzy = 25.0 if "50%" in tiers else 75.0 if "90% + symbols" in tiers else 95.0
        total = sum(size for _, size, _ in functions)
        left_code, left, sections = round(total * (1 - fuzzy / 100)), functions, {}

    placeholders = {}
    for version in VERSIONS:
        names = [s[1] for s in in_ranges(symbols[version], ranges[version].get(key, [])) if PLACEHOLDER.search(s[1])]
        if names:
            placeholders[version] = len(names)
    known = [h for h in (mac.has(name) for name, _, _ in left) if h is not None]
    if not known:
        known = [h for h in (mac.has(name) for name, _, _ in functions) if h is not None]
    owners = headers.owning(unit["source"], [f[0] for f in functions], [] if estimated else [f[0] for f in left])
    risks = sorted({r for h in owners for r in headers.risk.get(h, ())})
    consumers = {k for h in owners for k in headers.reach(h, headers.includers) if k.endswith(".cpp")}
    return {
        "fuzzy": round(fuzzy, 2), "code": total, "unmatched_code": left_code,
        "functions": len(functions),
        "unmatched_functions": round(len(functions) * (1 - fuzzy / 100)) if estimated else len(left),
        "fresh_functions": None if estimated else sum(1 for f in left if f[2] < 50 and not GENERATED.match(f[0])),
        "near_functions": None if estimated else sum(1 for f in left if f[2] >= 95),
        "estimated": estimated, "sections_below_100": sections, "placeholders": placeholders,
        "mac_coverage": round(100 * sum(known) / len(known)) if known else None,
        "headers": [headers.paths[h] for h in owners], "pch_risk": risks, "header_consumers": len(consumers),
        "header_prs": sorted({n for h in owners for n in pr_headers.get(h, ())}),
    }


def score(m, tiers):
    worst = max(m["placeholders"].values(), default=0)
    fresh = m["fresh_functions"] if m["fresh_functions"] is not None else m["unmatched_functions"] / 2
    parts = {
        "size": 20 * falloff(m["unmatched_code"], 1500, 25000),
        "count": 10 * falloff(m["unmatched_functions"], 4, 40),
        "yield": 15 * min(1.0, fresh / 6) if m["unmatched_functions"] else 10,
        "90%": 25 * falloff(worst, 0, 40) if m["fuzzy"] >= 90 else 12.5 * m["fuzzy"] / 90,
        "mac": 20 * (m["mac_coverage"] or 0) / 100,
        "tiers": 10 * min(3, len(tiers)) / 3,
        "pch": -15 if m["pch_risk"] else 0,
        "header_pr": -10 if m["header_prs"] else 0,
        "wide_header": -5 if m["header_consumers"] > WIDE_HEADER and not m["pch_risk"] else 0,
    }
    return round(sum(parts.values()), 1), {k: round(v, 1) for k, v in parts.items() if v}


def pick_batch(candidates, size):
    """Greedy by score: more than SPACING configure.py lines apart, and no owning header in common."""
    picks = []
    for c in candidates:
        if len(picks) == size:
            break
        if all(abs(c["line"] - p["line"]) > SPACING and not set(c["headers"]) & set(p["headers"]) for p in picks):
            picks.append(c)
    return picks


def show(rank, c):
    m = c
    flags = []
    if m["pch_risk"]:
        flags.append(f"PCH_RISK({', '.join(m['pch_risk'])})")
    if m["header_prs"]:
        flags.append("HEADER_IN_PR(" + ", ".join(f"#{n}" for n in m["header_prs"]) + ")")
    if m["header_consumers"] > WIDE_HEADER:
        flags.append(f"WIDE_HEADER({m['header_consumers']} .cpp)")
    if not m["unmatched_functions"]:
        flags.append("FLIP_ONLY(every 1.20 function matches)")
    if m["estimated"]:
        flags.append("ESTIMATED(no report)")
    print(f"{rank:2}. {c['score']:5.1f}  {c['name']}  #{c['issue']}  src/{c['source']}  configure.py:{c['line']}"
          f"  {' '.join(flags) or 'no header risk'}")
    detail = f"{'about ' if m['estimated'] else ''}{m['fuzzy']:.1f}% fuzzy, {m['unmatched_functions']}/{m['functions']} functions and " \
             f"{m['unmatched_code']}/{m['code']} bytes unmatched"
    if not m["estimated"]:
        detail += f" ({m['fresh_functions']} under 50%, {m['near_functions']} at 95%+)"
    print(f"      {detail}; Mac names {'n/a' if m['mac_coverage'] is None else str(m['mac_coverage']) + '%'}")
    names = ", ".join(f"{v[4:]} {n}" for v, n in m["placeholders"].items()) or "none"
    sections = ", ".join(f"{s} {p}%" for s, p in m["sections_below_100"].items()) or \
        ("unknown" if m["estimated"] else "all 100%")
    print(f"      placeholders: {names}; data: {sections}")
    print(f"      sub-issues: {', '.join('#%d %s' % (s['number'], s['tier']) for s in c['tiers']) or 'none open'}")
    print(f"      headers: {', '.join(m['headers']) or 'none found'} ({m['header_consumers']} .cpp consumers)"
          f"; score: {', '.join(f'{k} {v:g}' for k, v in c['score_parts'].items())}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--top", type=int, metavar="N", help="the N best candidates (default 15)")
    group.add_argument("--batch", type=int, metavar="K", help="K mutually non-conflicting candidates")
    group.add_argument("--unit", metavar="NAME", help="one unit's row, also when it is claimed or otherwise dropped")
    parser.add_argument("--json", action="store_true", help="machine-readable output")
    parser.add_argument("--excluded", action="store_true", help="also list dropped issues with the reason")
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[2],
                        help="checkout to read (default: the one this lies in)")
    parser.add_argument("--report", type=Path, metavar="FILE", help="a BW1W120 report.json (default: build/BW1W120/report.json of the checkout)")
    args = parser.parse_args()
    if (args.top is not None and args.top < 1) or (args.batch is not None and args.batch < 1):
        parser.error("--top and --batch need a positive number")
    start, root = time.monotonic(), args.repo.resolve()
    if not (root / "configure.py").is_file():
        parser.error(f"not a bw1-decomp checkout: {root}")
    head, base, committed = main_commit(root)
    report_path = args.report.resolve() if args.report else root / "build" / "BW1W120" / "report.json"

    with ThreadPoolExecutor(16) as pool:
        issues_job, prs_job = pool.submit(fetch_issues), pool.submit(fetch_prs)
        upstream_job = pool.submit(gh, "api", f"repos/{REPO}/commits/main", "--jq", ".sha")
        range_jobs = {v: pool.submit(load_ranges, root, v) for v in VERSIONS}
        symbol_jobs = {v: pool.submit(load_symbols, root, v) for v in VERSIONS}
        mac_job, headers_job = pool.submit(MacSymbols, root), pool.submit(Headers, root)
        report_job = pool.submit(load_report, report_path)
        issues, prs, upstream = issues_job.result(), prs_job.result(), upstream_job.result().strip()
        ranges = {v: j.result() for v, j in range_jobs.items()}
        symbols = {v: j.result() for v, j in symbol_jobs.items()}
        mac, headers, (report, report_source) = mac_job.result(), headers_job.result(), report_job.result()

    if args.report and report is None:
        parser.error(f"--report: not a usable report.json: {args.report}")
    units = configure_units(root)
    warnings = []
    if base != upstream:
        where = f"checkout is at {head[:8]}" if head == base else f"the branch at {head[:8]} is based on {base[:8]}"
        warnings.append(f"{where}, upstream main at {upstream[:8]}: update it before claiming")
    if report is None:
        warnings.append(f"no usable report at {report_path} (`ninja build/BW1W120/report.json` writes it): match numbers are "
                        "estimated from the open tiers")
    elif report_source["time"] < committed:
        warnings.append(f"the report is older than {base[:8]}: build again for current match numbers")
    if len(prs) == 100:
        warnings.append("100 open PRs returned: the list may be cut, raise --limit")

    covered, anchor_units, pr_headers = pr_units(prs, units)
    worked = pr_work(prs, units)[1]
    anchors = [(units[key][0], f"PR #{number} ({units[key][2].rsplit('/', 1)[-1]})")
               for key, number in anchor_units.items()]
    def owners_of(issue):
        return sorted({a for i in (issue, *(s for s in issue["subs"] if s["open"])) for a in i["assignees"]})
    taken = {}
    for issue in issues:
        key = (issue["source"] or "").lower()
        if owners_of(issue):
            taken.setdefault(key, issue)
            # An open PR on the unit shows whether its line changes: if it does, the PR is an anchor already.
            if key in units and units[key][1] != "Matching" and key not in worked and may_flip(key, report):
                anchors.append((units[key][0], f"assigned #{issue['number']} ({issue['name']})"))

    best = {}  # the maintainer's duplicates (Furniture #1464/#1465): keep the one with sub-issues
    for issue in issues:
        key = (issue["source"] or "").lower()
        if key and (key not in best or len(issue["subs"]) > len(best[key]["subs"])):
            best[key] = issue

    candidates, excluded = [], []
    for issue in issues:
        key = (issue["source"] or "").lower()
        line, status, path = units.get(key, (None, None, None))
        blocked = next((why for word, why in BLOCKED.items() if word in key), None)
        if key in taken:
            reason = f"assigned to {', '.join(owners_of(taken[key]))} (#{taken[key]['number']})"
        elif not key:
            reason = "no source path in the issue body"
        elif best[key] is not issue:
            reason = f"duplicate of #{best[key]['number']}"
        elif line is None:
            reason = f"{issue['source']} not in configure.py"
        elif status == "Matching":
            reason = "already Matching"
        elif blocked:
            reason = blocked
        elif key in covered:
            reason = f"open PR #{covered[key]}"
        else:
            hit = near(line, anchors)
            reason = f"within {SPACING} configure.py lines of {hit}" if hit else None
        wanted = args.unit and issue["name"].lower() == args.unit.lower()
        if reason:
            excluded.append({"issue": issue["number"], "name": issue["name"], "reason": reason})
            if not wanted or line is None or best[key] is not issue:
                continue
            warnings.append(f"{issue['name']} is not a free pick: {reason}")
        elif args.unit and not wanted:
            continue
        unit = {"name": issue["name"], "issue": issue["number"], "source": path, "line": line,
                "tiers": [{"number": s["number"], "tier": s["tier"]} for s in issue["subs"] if s["open"]]}
        unit.update(measure(unit, issue, report, ranges, symbols, mac, headers, pr_headers))
        unit["score"], unit["score_parts"] = score(unit, unit["tiers"])
        candidates.append(unit)

    if args.unit and not candidates:
        sys.exit(f"{args.unit}: no open milestone issue with a source in configure.py")
    candidates.sort(key=lambda c: (-c["score"], c["issue"]))
    chosen = pick_batch(candidates, args.batch) if args.batch else candidates[:args.top or 15]
    if args.batch and len(chosen) < args.batch:
        warnings.append(f"only {len(chosen)} mutually non-conflicting candidates exist")
    if args.json:
        result = {"head": head, "base": base, "upstream": upstream, "issues": len(issues), "open_prs": len(prs),
                  "candidates": len(candidates), "report": report_source, "warnings": warnings, "picks": chosen}
        if args.excluded:
            result["excluded"] = excluded
        print(json.dumps(result, indent=2))
        return 0

    print(f"{len(issues)} open milestone issues, {len(prs)} open PRs, {len(candidates)} {'shown' if args.unit else 'candidates'}, "
          f"{len(excluded)} dropped | main {base[:8]} | {report_label(report_source)} | {time.monotonic() - start:.1f}s")
    for warning in warnings:
        print(f"WARNING: {warning}")
    print(f"\n{'Unit' if args.unit else 'Batch' if args.batch else 'Top'} {len(chosen)}:")
    for rank, candidate in enumerate(chosen, 1):
        show(rank, candidate)
    if args.excluded:
        print("\nDropped:")
        for item in excluded:
            print(f"  #{item['issue']} {item['name']}: {item['reason']}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
