#!/usr/bin/env python3
"""Coordinate non-overlapping contributor work units on openblack/bw1-decomp.

Subcommands:
  rank           Rank unlocked, non-adjacent NonMatching units from report.json & GitHub PRs.
  claim          Reserve a unit by opening a '<Unit>: WIP' Draft PR and writing bw1-claim.json.
  status         Show the active worktree claim, GitHub PR status, and base-branch drift.
  gates          Run all CI lint gates + strict Mac-address and maintainer review checks.
  sync           Rebase the claimed branch onto origin/main with merge-symbols.py active.
  release        Close an unpushable WIP Draft PR cleanly and clear the local claim.
  install-hooks  Install local Claude PreToolUse and Git pre-commit claim guardrails.
  guard          Hook entrypoint blocking unclaimed or out-of-scope edits/commits.
  ci-check       GitHub Actions entrypoint verifying PR unit claims and strict maintainer rules.
"""

import argparse
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime, timedelta, timezone
import fnmatch
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request


UPSTREAM_REPO = "openblack/bw1-decomp"
CLAIM_FILENAME = "bw1-claim.json"
CACHE_DIRNAME = "bw1-work-unit"
DEFAULT_BUFFER = 4
DEFAULT_COOLDOWN_DAYS = 14
GATE_TIMEOUT = 600

CPP_SUFFIXES = {".c", ".cpp", ".cc", ".cxx", ".h", ".hpp", ".inl"}
VENDORED_PREFIXES = (
    "src/zlib/",
    "src/jpeg/",
    "src/mpg123/",
    "src/bink/",
    "src/IFC/",
    "src/GameSpy/src/GameSpy/",
)
INFRA_PREFIXES = (
    "tools/",
    ".github/",
    ".claude/",
)

OBJECT_RE = re.compile(
    r"^\s*(?P<helper>GameCodeObject|LH3DLibObject|MultiplayerObject|AudioObject|IntelObject|Object)"
    r"\(\s*(?P<status>Matching|NonMatching|Equivalent)\s*,\s*\"(?P<rel>[^\"]+)\""
)
ADDR_TAG_RE = re.compile(r"^\s*//\s*BW1(?:W\d{3}|WCI)\b")
BW1W120_FULL_RE = re.compile(
    r"^\s*// BW1W120 (?P<win>[0-9a-f]{8}|inlined|purecall|null)"
    r" BW1M119 (?P<mac>[0-9a-f]{8}|inlined|purecall|null)(?: \((?P<mod>[^)]+)\))?$"
)
BW1WCI_FULL_RE = re.compile(
    r"^\s*// BW1WCI (?P<win>[0-9a-f]{8}|inlined|purecall|null)"
    r" BW1MCI119 (?P<mac>[0-9a-f]{8}|inlined|purecall|null)(?: \((?P<mod>[^)]+)\))?$"
)
CPP_METHOD_DEF_RE = re.compile(r"^(?:[\w:*&<>]+\s+)+(?P<cls>[A-Za-z_]\w*)::(?P<fn>~?[A-Za-z_]\w*)\s*\([^;]*$")
DECL_METHOD_RE = re.compile(
    r"^\s*(?:virtual\s+|static\s+|inline\s+)*(?:[\w:*&<>]+\s+)+(?P<fn>[A-Za-z_]\w*)\s*\("
)
CLASS_DECL_RE = re.compile(r"^\s*(?:class|struct)\s+(?P<cls>[A-Za-z_]\w*)\b[^;]*$")
SYM_LINE_RE = re.compile(r"^(?P<name>\S+)\s*=\s*(?P<sec>\.\S+):0x(?P<addr>[0-9A-Fa-f]+);")

ALLOWED_LINE_COMMENT = re.compile(
    r"//(?:\s*$"
    r"|\s*BW1(?:W\d{3}|WCI)\b"
    r"|\s*Inliner IL size:"
    r"|\s*VERSION_"
    r"|\s*clang-format (?:on|off)"
    r"|\s*(?:Forward Declares|Constructors?|Destructors?|Static methods|Static data|Static members"
    r"|Override methods|Virtual methods|Non-virtual methods|Methods|Members)\s*$)"
)
ALLOWED_BLOCK_COMMENT = re.compile(r"/\*\s*(?:For\b|0x[0-9a-fA-F]+\s*\*/|BW1_DECOMP_\w+\s*\*/)")

HARD_ADDED_LINE_CHECKS = [
    (
        r"\bparam_\d+\b|\b[a-z]Var\d+\b|\b(?:local|in|stack)_[0-9a-fA-F]+\b",
        "placeholder parameter/local name (name from Mac symbol, base class, or role)",
    ),
    (
        r"\bfield_0x[0-9a-fA-F]+\b",
        "placeholder member field_0x... accessed in new code (rename member and type it)",
    ),
    (
        r"\b(?:FUN|DAT|PTR|LAB|sub|unk|loc|off|byte|word|dword|flt)_[0-9a-fA-F]{4,}\b",
        "disassembler placeholder symbol in source",
    ),
    (
        r"\b\w*_(?:UNKNOWN|UNK)(?:_\w+|\b)",
        "placeholder *_UNKNOWN* identifier/enumerator",
    ),
    (
        r"\b(?!fn_[0-9a-fA-F]{6,8}\b)[A-Za-z]\w*_(?:0x)?[0-9a-fA-F]{6,8}\b",
        "address-suffixed identifier (use real or role-based name)",
    ),
    (
        r"\b(?!field_)[A-Za-z_]\w*0x[0-9a-fA-F]{2,}\b",
        "offset embedded in identifier name",
    ),
    (
        r"\b_LH_3D_LIB_\b",
        "forbidden _LH_3D_LIB_ guard (AGENTS.md)",
    ),
    (
        r"\b__LINE__\b|^\s*#\s*line\b",
        "forbidden __LINE__ / #line (use NEW(line), GAME_RAND(line, ...), LH_ASSERT(line, ...))",
    ),
    (
        r"^\s*#\s*define\s+\w+_(?:STRING|NAME|TEXT|BUFFER|BUF)_(?:LENGTH|LEN|SIZE)\b",
        "avoid #define for one-off string/buffer length (use MAX_PATH for 260, else literal + sizeof)",
    ),
]


def run_cmd(argv, cwd=None, check=True, timeout=120):
    return subprocess.run(
        argv,
        cwd=cwd,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=check,
        timeout=timeout,
    )


def git_toplevel(start=None):
    res = run_cmd(["git", "rev-parse", "--show-toplevel"], cwd=start or Path.cwd())
    return Path(res.stdout.strip()).resolve()


def git_dir(repo):
    raw = Path(run_cmd(["git", "rev-parse", "--git-dir"], cwd=repo).stdout.strip())
    return raw if raw.is_absolute() else (repo / raw).resolve()


def git_common_dir(repo):
    raw = Path(run_cmd(["git", "rev-parse", "--git-common-dir"], cwd=repo).stdout.strip())
    return raw if raw.is_absolute() else (repo / raw).resolve()


def current_branch(repo):
    return run_cmd(["git", "branch", "--show-current"], cwd=repo).stdout.strip()


def claim_path(repo):
    return git_dir(repo) / CLAIM_FILENAME


def load_claim(repo):
    path = claim_path(repo)
    if not path.is_file():
        return None
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return None


def save_claim(repo, data):
    path = claim_path(repo)
    path.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
    return path


def parse_configure_units(repo):
    """Return ordered list of C++ units from configure.py."""
    cfg = repo / "configure.py"
    units = []
    for line_no, line in enumerate(cfg.read_text(encoding="utf-8").splitlines(), 1):
        m = OBJECT_RE.match(line)
        if not m:
            continue
        rel = m.group("rel").replace("\\", "/")
        if rel.startswith(("zlib/", "jpeg/", "mpg123/", "GameSpy/")):
            continue
        stem = Path(rel).stem
        units.append(
            {
                "index": len(units),
                "line_no": line_no,
                "helper": m.group("helper"),
                "status": m.group("status"),
                "rel": rel,
                "source_path": f"src/{rel}",
                "stem": stem,
                "stem_lower": stem.lower(),
            }
        )
    return units


def find_unit(units, query):
    q = query.strip().replace("\\", "/")
    if q.startswith("src/"):
        q_rel = q[4:]
    else:
        q_rel = q
    q_low = q.lower()
    exact = [
        u
        for u in units
        if u["rel"].lower() == q_rel.lower()
        or u["source_path"].lower() == q_low
        or u["stem_lower"] == Path(q).stem.lower()
    ]
    if len(exact) == 1:
        return exact[0]
    if len(exact) > 1:
        exact_path = [u for u in exact if u["rel"].lower() == q_rel.lower()]
        if len(exact_path) == 1:
            return exact_path[0]
        names = ", ".join(u["rel"] for u in exact)
        sys.exit(f"Ambiguous unit '{query}': matches {names}")
    sys.exit(f"Unknown unit '{query}' in configure.py")


def fetch_github_prs(repo_slug=UPSTREAM_REPO, cooldown_days=DEFAULT_COOLDOWN_DAYS):
    """Fetch open PRs and recently closed unmerged PRs via gh CLI."""
    open_res = run_cmd(
        [
            "gh",
            "pr",
            "list",
            "--repo",
            repo_slug,
            "--state",
            "open",
            "--limit",
            "200",
            "--json",
            "number,title,author,headRefName,isDraft,url,files",
        ],
        check=False,
    )
    if open_res.returncode != 0:
        sys.exit(f"gh pr list failed (ensure 'gh auth login' is configured):\n{open_res.stderr.strip()}")
    open_prs = json.loads(open_res.stdout or "[]")

    closed_res = run_cmd(
        [
            "gh",
            "pr",
            "list",
            "--repo",
            repo_slug,
            "--state",
            "closed",
            "--limit",
            "150",
            "--json",
            "number,title,mergedAt,closedAt,url",
        ],
        check=False,
    )
    closed_prs = json.loads(closed_res.stdout or "[]") if closed_res.returncode == 0 else []
    cutoff = datetime.now(timezone.utc) - timedelta(days=cooldown_days)
    recent_unmerged = []
    for pr in closed_prs:
        if pr.get("mergedAt"):
            continue
        closed_at = pr.get("closedAt")
        if not closed_at:
            continue
        try:
            dt = datetime.fromisoformat(closed_at.replace("Z", "+00:00"))
        except ValueError:
            continue
        if dt >= cutoff:
            recent_unmerged.append(pr)
    return open_prs, recent_unmerged


def match_pr_to_units(pr, units, by_source, by_stem):
    """Return (primary_cpp_indices, header_touched_indices) for an open/closed PR."""
    primary = set()
    header_only = set()
    for f in pr.get("files") or []:
        path = (f.get("path") or "").replace("\\", "/")
        if path in by_source:
            primary.add(by_source[path]["index"])
        elif path.startswith("src/") and path.endswith((".h", ".hpp")):
            h_stem = Path(path).stem.lower()
            for u in by_stem.get(h_stem, ()):
                header_only.add(u["index"])

    title = (pr.get("title") or "").strip()
    head_ref = (pr.get("headRefName") or "").strip()
    # Match explicit "<Unit>: ..." prefix, "Matching <Unit>", or branch slug ("wu/<unit>", "<unit>-matching").
    if ":" in title:
        prefix = title.split(":", 1)[0].strip().lower()
        for u in by_stem.get(prefix, ()):
            primary.add(u["index"])
    else:
        m_title = re.match(r"^(?:match(?:ing)?|decompile|link)\s+([A-Za-z0-9_]+)\b", title, re.I)
        if m_title:
            for u in by_stem.get(m_title.group(1).lower(), ()):
                primary.add(u["index"])

    slug = head_ref.rsplit("/", 1)[-1].lower()
    slug = re.sub(r"-(?:matching|functions|wip)(?:-\d+)?$", "", slug)
    slug = re.sub(r"^(?:claim|pr)-", "", slug).replace("-", "")
    if slug:
        for stem_low, matched_units in by_stem.items():
            if stem_low.replace("_", "") == slug:
                for u in matched_units:
                    primary.add(u["index"])

    return primary, (header_only - primary)


def compute_unit_locks(units, open_prs, recent_unmerged, buffer_size=DEFAULT_BUFFER, ignore_pr=None):
    by_source = {u["source_path"]: u for u in units}
    by_stem = {}
    for u in units:
        by_stem.setdefault(u["stem_lower"], []).append(u)

    direct_locks = {}
    buffer_locks = {}
    for pr in open_prs:
        num = pr["number"]
        if ignore_pr and num == ignore_pr:
            continue
        primary, header_touched = match_pr_to_units(pr, units, by_source, by_stem)
        for idx in primary:
            direct_locks.setdefault(idx, pr)
            base_line = units[idx]["line_no"]
            for other in units:
                if other["index"] == idx:
                    continue
                if (
                    abs(other["line_no"] - base_line) <= buffer_size
                    or abs(other["index"] - idx) <= buffer_size
                ):
                    buffer_locks.setdefault(other["index"], pr)
        # Units whose header was touched are directly locked, without expanding ±buffer around them.
        for idx in header_touched:
            direct_locks.setdefault(idx, pr)

    cooldowns = {}
    for pr in recent_unmerged:
        primary, _ = match_pr_to_units(pr, units, by_source, by_stem)
        for idx in primary:
            cooldowns.setdefault(idx, pr)

    return direct_locks, buffer_locks, cooldowns


def load_or_fetch_report(repo, repo_slug=UPSTREAM_REPO, refresh=False):
    local_report = repo / "build" / "BW1W120" / "report.json"
    if local_report.is_file() and not refresh:
        return json.loads(local_report.read_text(encoding="utf-8")), local_report

    cache_dir = git_common_dir(repo) / CACHE_DIRNAME
    cache_dir.mkdir(parents=True, exist_ok=True)
    cached_report = cache_dir / "BW1W120_report.json"
    if cached_report.is_file() and not refresh:
        age_hours = (time.time() - cached_report.stat().st_mtime) / 3600.0
        if age_hours < 12.0:
            return json.loads(cached_report.read_text(encoding="utf-8")), cached_report

    run_res = run_cmd(
        [
            "gh",
            "run",
            "list",
            "--repo",
            repo_slug,
            "--branch",
            "main",
            "--workflow",
            "Build",
            "--status",
            "success",
            "--limit",
            "1",
            "--json",
            "databaseId",
        ],
        check=False,
    )
    runs = json.loads(run_res.stdout or "[]") if run_res.returncode == 0 else []
    if not runs:
        if cached_report.is_file():
            return json.loads(cached_report.read_text(encoding="utf-8")), cached_report
        sys.exit(
            "No local build/BW1W120/report.json found and could not fetch BW1W120_report from GitHub Actions.\n"
            "Run 'ninja build/BW1W120/report.json' or check 'gh auth status'."
        )

    run_id = str(runs[0]["databaseId"])
    with tempfile.TemporaryDirectory() as tmp:
        dl = run_cmd(
            [
                "gh",
                "run",
                "download",
                run_id,
                "--repo",
                repo_slug,
                "--name",
                "BW1W120_report",
                "--dir",
                tmp,
            ],
            check=False,
        )
        candidate = Path(tmp) / "report.json"
        if dl.returncode != 0 or not candidate.is_file():
            if cached_report.is_file():
                return json.loads(cached_report.read_text(encoding="utf-8")), cached_report
            sys.exit(f"Failed to download BW1W120_report artifact from run {run_id}:\n{dl.stderr.strip()}")
        shutil.copy2(candidate, cached_report)
    return json.loads(cached_report.read_text(encoding="utf-8")), cached_report


def summarize_report_units(report_data):
    by_source = {}
    for u in report_data.get("units", []):
        meta = u.get("metadata") or {}
        src = (meta.get("source_path") or "").replace("\\", "/")
        if not src:
            continue
        real_fns = []
        unmatched = []
        unwritten = []
        unnamed_unmatched = 0
        for fn in u.get("functions") or []:
            name = fn.get("name") or ""
            if name.startswith(("gap_", "_$E", "_$S")):
                continue
            pct = float(fn.get("fuzzy_match_percent", 0.0))
            size = int(fn.get("size", 0))
            real_fns.append((name, size, pct))
            if pct < 100.0:
                unmatched.append((name, size, pct))
                if re.match(r"^(?:fn|sub|FUN)_[0-9A-Fa-f]+$", name):
                    unnamed_unmatched += 1
            if pct < 70.0:
                unwritten.append((name, size, pct))
        measures = u.get("measures") or {}
        by_source[src] = {
            "match_pct": float(measures.get("fuzzy_match_percent", 0.0)),
            "total_fns": len(real_fns),
            "unmatched_fns": len(unmatched),
            "unwritten_fns": len(unwritten),
            "unwritten_bytes": sum(sz for _, sz, _ in unwritten),
            "unmatched_bytes": sum(sz for _, sz, _ in unmatched),
            "unnamed_unmatched": unnamed_unmatched,
        }
    return by_source


def rank_candidates(
    units,
    report_map,
    direct_locks,
    buffer_locks,
    cooldowns,
    all_libs=False,
    include_leftovers=False,
    include_cooldown=False,
):
    ranked = []
    for u in units:
        if u["status"] != "NonMatching":
            continue
        if not all_libs and u["helper"] != "GameCodeObject":
            continue
        idx = u["index"]
        if idx in direct_locks or idx in buffer_locks:
            continue
        if idx in cooldowns and not include_cooldown:
            continue
        stats = report_map.get(u["source_path"])
        if not stats or stats["unmatched_fns"] == 0:
            continue
        is_tiebreak_leftover = (stats["unwritten_fns"] == 0 or stats["unwritten_bytes"] < 16) and stats["unmatched_fns"] <= 1
        if is_tiebreak_leftover and not include_leftovers:
            continue

        # Tier 0: sweet-spot units with real unwritten code (>=24B) and manageable count (1..15 unmatched).
        # Tier 1: larger units with real unwritten code (>15 unmatched).
        # Tier 2: partial/near-matched or tiny-stub units (<24B unwritten).
        has_real_unwritten = stats["unwritten_fns"] >= 1 and stats["unwritten_bytes"] >= 24
        if has_real_unwritten and stats["unmatched_fns"] <= 15:
            tier = 0
        elif has_real_unwritten:
            tier = 1
        else:
            tier = 2

        cooldown_penalty = 1 if idx in cooldowns else 0
        sort_key = (
            cooldown_penalty,
            tier,
            stats["unmatched_fns"],
            -stats["match_pct"],
            stats["unwritten_bytes"],
        )
        ranked.append((sort_key, u, stats))

    ranked.sort(key=lambda item: item[0])
    return [(u, stats) for _, u, stats in ranked]


def detect_push_remote(repo, preferred=None):
    remotes = run_cmd(["git", "remote"], cwd=repo).stdout.split()
    if preferred:
        if preferred not in remotes:
            sys.exit(f"Remote '{preferred}' not found in git remotes ({', '.join(remotes)})")
        return preferred
    if "fork" in remotes:
        return "fork"
    if "origin" in remotes:
        return "origin"
    sys.exit("No git remote ('fork' or 'origin') configured in this checkout.")


def remote_github_owner(repo, remote):
    url = run_cmd(["git", "remote", "get-url", remote], cwd=repo).stdout.strip()
    m = re.search(r"github\.com[:/](?P<owner>[^/]+)/(?P<name>[^/.]+)", url)
    if not m:
        sys.exit(f"Could not parse GitHub owner from remote '{remote}' URL: {url}")
    return m.group("owner"), m.group("name")


def owned_headers_for_unit(repo, unit):
    src = Path(unit["source_path"])
    candidates = [
        src.with_suffix(".h"),
        src.with_suffix(".hpp"),
        Path("include") / src.relative_to("src").with_suffix(".h"),
    ]
    return [c.as_posix() for c in candidates if (repo / c).is_file()]


def cmd_rank(args):
    repo = git_toplevel()
    units = parse_configure_units(repo)
    report_data, report_src = load_or_fetch_report(repo, args.repo_slug, refresh=args.refresh_report)
    report_map = summarize_report_units(report_data)
    open_prs, recent_unmerged = fetch_github_prs(args.repo_slug, args.cooldown_days)
    direct_locks, buffer_locks, cooldowns = compute_unit_locks(
        units, open_prs, recent_unmerged, buffer_size=args.buffer
    )
    candidates = rank_candidates(
        units,
        report_map,
        direct_locks,
        buffer_locks,
        cooldowns,
        all_libs=args.all_libs,
        include_leftovers=args.include_leftovers,
        include_cooldown=args.include_cooldown,
    )

    print(
        f"Report: {report_src} | Open PRs: {len(open_prs)} "
        f"| Locked units: {len(direct_locks)} (+{len(buffer_locks)} ±{args.buffer} buffer) "
        f"| Cooldown ({args.cooldown_days}d): {len(cooldowns)}"
    )
    print(f"{'#':>3}  {'UNIT':<28} {'MATCH':>6}  {'UNMATCH':>7}  {'<70%':>4}  {'UNWRITTEN':>9}  SOURCE")
    for rank_no, (u, st) in enumerate(candidates[: args.top], 1):
        cd = f" [cooldown #{cooldowns[u['index']]['number']}]" if u["index"] in cooldowns else ""
        print(
            f"{rank_no:>3}  {u['stem']:<28} {st['match_pct']:>5.1f}%  "
            f"{st['unmatched_fns']:>7}  {st['unwritten_fns']:>4}  "
            f"{st['unwritten_bytes']:>8}B  {u['source_path']}{cd}"
        )
    if not candidates:
        print("No eligible unlocked units matched the current filter.")
    return 0


def install_hooks_internal(repo, quiet=False):
    # 1. Ensure merge-symbols.py merge driver is active.
    setup_driver = repo / "tools" / "setup-merge-drivers.py"
    if setup_driver.is_file():
        run_cmd([sys.executable, str(setup_driver)], cwd=repo, check=False)

    # 2. Install Git pre-commit guardrail in git-common-dir/hooks/pre-commit.
    hooks_dir = git_common_dir(repo) / "hooks"
    hooks_dir.mkdir(parents=True, exist_ok=True)
    pre_commit = hooks_dir / "pre-commit"
    marker = "bw1-decomp work-unit guard"
    hook_script = (
        "#!/bin/sh\n"
        f"# {marker}\n"
        'TOP="$(git rev-parse --show-toplevel)"\n'
        'if [ -f "$TOP/.claude/skills/work-unit/work_unit.py" ]; then\n'
        '  if command -v python3 >/dev/null 2>&1; then PY=python3; else PY=python; fi\n'
        '  "$PY" "$TOP/.claude/skills/work-unit/work_unit.py" guard --hook pre-commit || exit $?\n'
        "fi\n"
    )
    if pre_commit.is_file():
        existing = pre_commit.read_text(encoding="utf-8", errors="replace")
        if marker not in existing:
            pre_commit.write_text(existing.rstrip() + "\n\n" + hook_script.split("\n", 1)[1], encoding="utf-8")
    else:
        pre_commit.write_text(hook_script, encoding="utf-8")
    try:
        pre_commit.chmod(0o755)
    except OSError:
        pass

    # 3. Install Claude Code local PreToolUse guardrail in .claude/settings.local.json (gitignored).
    settings_local = repo / ".claude" / "settings.local.json"
    settings_local.parent.mkdir(parents=True, exist_ok=True)
    cfg = {}
    if settings_local.is_file():
        try:
            cfg = json.loads(settings_local.read_text(encoding="utf-8"))
        except json.JSONDecodeError:
            cfg = {}
    hooks_cfg = cfg.setdefault("hooks", {})
    pre_tool = hooks_cfg.setdefault("PreToolUse", [])
    cmd_str = (
        "python -c \"import pathlib,subprocess,sys; "
        "p=pathlib.Path('.claude/skills/work-unit/work_unit.py'); "
        "sys.exit(subprocess.call([sys.executable,str(p),'guard','--hook','claude']) if p.is_file() else 0)\""
    )
    already = any(
        cmd_str in json.dumps(entry)
        for entry in pre_tool
    )
    if not already:
        pre_tool.append(
            {
                "matcher": "Edit|MultiEdit|Write",
                "hooks": [{"type": "command", "command": cmd_str}],
            }
        )
        settings_local.write_text(json.dumps(cfg, indent=2) + "\n", encoding="utf-8")

    if not quiet:
        print(f"Installed pre-commit hook ({pre_commit}) and Claude PreToolUse guard ({settings_local}).")


def cmd_install_hooks(args):
    repo = git_toplevel()
    install_hooks_internal(repo, quiet=False)
    return 0


def cmd_claim(args):
    repo = git_toplevel()
    existing = load_claim(repo)
    if existing and not args.force:
        sys.exit(
            f"This worktree already holds an active claim on {existing['unit']} "
            f"(PR #{existing['pr_number']}: {existing['pr_url']}).\n"
            "Run 'status' to inspect or 'release' before claiming another unit."
        )

    status_out = run_cmd(["git", "status", "--porcelain"], cwd=repo).stdout.strip()
    if status_out and not args.dry_run:
        sys.exit("Working tree has uncommitted changes; commit/stash or use a clean git worktree before claiming.")

    units = parse_configure_units(repo)
    open_prs, recent_unmerged = fetch_github_prs(args.repo_slug, args.cooldown_days)
    direct_locks, buffer_locks, cooldowns = compute_unit_locks(
        units, open_prs, recent_unmerged, buffer_size=args.buffer
    )

    if args.unit:
        target = find_unit(units, args.unit)
        idx = target["index"]
        if idx in direct_locks and not args.force:
            pr = direct_locks[idx]
            sys.exit(f"Unit {target['stem']} is already claimed by open PR #{pr['number']} ({pr['title']}).")
        if idx in buffer_locks and not args.force:
            pr = buffer_locks[idx]
            sys.exit(
                f"Unit {target['stem']} sits within ±{args.buffer} lines of open PR #{pr['number']} ({pr['title']}). "
                "Pick another unit to avoid configure.py / splits.txt conflicts."
            )
    else:
        report_data, _ = load_or_fetch_report(repo, args.repo_slug)
        report_map = summarize_report_units(report_data)
        candidates = rank_candidates(
            units,
            report_map,
            direct_locks,
            buffer_locks,
            cooldowns,
            all_libs=args.all_libs,
        )
        if not candidates:
            sys.exit("No unlocked NonMatching units available to claim.")
        target = candidates[0][0]

    slug = re.sub(r"[^a-z0-9]+", "-", target["stem_lower"]).strip("-")
    branch = args.branch or f"wu/{slug}"
    remote = detect_push_remote(repo, args.remote)
    remote_owner, _ = remote_github_owner(repo, remote)

    if args.dry_run:
        print(
            f"[DRY-RUN] Would claim {target['stem']} ({target['source_path']}) "
            f"on branch {branch} via remote '{remote}' ({remote_owner})."
        )
        return 0

    run_cmd(["git", "fetch", "origin", "main"], cwd=repo)
    base_sha = run_cmd(["git", "rev-parse", "origin/main"], cwd=repo).stdout.strip()
    run_cmd(["git", "checkout", "-B", branch, base_sha], cwd=repo)
    run_cmd(
        ["git", "commit", "--allow-empty", "--no-gpg-sign", "-m", f"{target['stem']}: reserve work unit"],
        cwd=repo,
    )
    run_cmd(["git", "push", "-u", remote, f"HEAD:{branch}", "--force-with-lease"], cwd=repo)

    head_spec = branch if remote_owner.lower() == UPSTREAM_REPO.split("/")[0].lower() else f"{remote_owner}:{branch}"
    pr_body = (
        f"Work-in-progress claim for `{target['source_path']}`.\n\n"
        f"<!-- bw1-work-unit: unit={target['stem']} source={target['source_path']} base={base_sha[:10]} -->"
    )
    pr_res = run_cmd(
        [
            "gh",
            "pr",
            "create",
            "--repo",
            args.repo_slug,
            "--draft",
            "--base",
            "main",
            "--head",
            head_spec,
            "--title",
            f"{target['stem']}: WIP",
            "--body",
            pr_body,
        ],
        cwd=repo,
    )
    pr_url = pr_res.stdout.strip().splitlines()[-1].strip()
    m_num = re.search(r"/pull/(\d+)$", pr_url)
    pr_number = int(m_num.group(1)) if m_num else 0

    # Re-check open PRs immediately: lowest PR number wins any race.
    fresh_open, _ = fetch_github_prs(args.repo_slug, args.cooldown_days)
    race_direct, race_buffer, _ = compute_unit_locks(
        units, fresh_open, [], buffer_size=args.buffer, ignore_pr=pr_number
    )
    winner = race_direct.get(target["index"]) or race_buffer.get(target["index"])
    if winner and winner["number"] < pr_number:
        run_cmd(
            [
                "gh",
                "pr",
                "close",
                str(pr_number),
                "--repo",
                args.repo_slug,
                "--comment",
                f"Closing simultaneous claim in favor of earlier PR #{winner['number']}.",
            ],
            cwd=repo,
            check=False,
        )
        sys.exit(
            f"Simultaneous claim lost to earlier PR #{winner['number']} ({winner['title']}). "
            "Re-run 'claim' to reserve the next unlocked unit."
        )

    claim_data = {
        "unit": target["stem"],
        "rel": target["rel"],
        "source_path": target["source_path"],
        "owned_headers": owned_headers_for_unit(repo, target),
        "pr_number": pr_number,
        "pr_url": pr_url,
        "branch": branch,
        "remote": remote,
        "repo_slug": args.repo_slug,
        "base_sha": base_sha,
        "claimed_at": datetime.now(timezone.utc).isoformat(),
    }
    saved = save_claim(repo, claim_data)
    install_hooks_internal(repo, quiet=True)
    print(f"Claimed {target['stem']} ({target['source_path']}) -> Draft PR #{pr_number}: {pr_url}")
    print(f"Receipt written to {saved}")
    return 0


def cmd_status(args):
    repo = git_toplevel()
    claim = load_claim(repo)
    if not claim:
        print("No active work-unit claim in this worktree.")
        return 1
    print(f"Unit:      {claim['unit']} ({claim['source_path']})")
    print(f"Branch:    {current_branch(repo)} (claimed branch: {claim['branch']}, remote: {claim['remote']})")
    print(f"Draft PR:  #{claim['pr_number']} ({claim['pr_url']})")
    pr_res = run_cmd(
        [
            "gh",
            "pr",
            "view",
            str(claim["pr_number"]),
            "--repo",
            claim.get("repo_slug", UPSTREAM_REPO),
            "--json",
            "state,isDraft,mergeStateStatus,reviewDecision,statusCheckRollup",
        ],
        check=False,
    )
    if pr_res.returncode == 0:
        info = json.loads(pr_res.stdout)
        checks = info.get("statusCheckRollup") or []
        failing = [
            c.get("name") or c.get("context")
            for c in checks
            if (c.get("conclusion") or "").upper() in {"FAILURE", "TIMED_OUT", "CANCELLED"}
        ]
        pending = [
            c.get("name") or c.get("context")
            for c in checks
            if not c.get("conclusion") and (c.get("status") or "").upper() != "COMPLETED"
        ]
        print(
            f"PR State:  {info.get('state')} | draft={info.get('isDraft')} "
            f"| mergeState={info.get('mergeStateStatus')} | review={info.get('reviewDecision') or 'NONE'}"
        )
        print(f"CI Checks: {len(checks)} total, {len(pending)} pending, {len(failing)} failing")
        if failing:
            print("  Failing: " + ", ".join(str(x) for x in failing))
    return 0


def cmd_sync(args):
    repo = git_toplevel()
    claim = load_claim(repo)
    install_hooks_internal(repo, quiet=True)
    run_cmd(["git", "fetch", "origin", "main"], cwd=repo)
    reb = run_cmd(["git", "rebase", "origin/main"], cwd=repo, check=False)
    if reb.returncode != 0:
        sys.exit(f"Rebase onto origin/main stopped with conflicts:\n{reb.stdout}\n{reb.stderr}")
    new_base = run_cmd(["git", "rev-parse", "origin/main"], cwd=repo).stdout.strip()
    if claim:
        claim["base_sha"] = new_base
        save_claim(repo, claim)
    print(f"Rebased cleanly onto origin/main ({new_base[:10]}). Rebuild and run 'funclets.py relabel --check' if needed.")
    return 0


def cmd_release(args):
    repo = git_toplevel()
    claim = load_claim(repo)
    if not claim:
        print("No active claim in this worktree.")
        return 0
    if not args.keep_pr and claim.get("pr_number"):
        pr_view = run_cmd(
            [
                "gh",
                "pr",
                "view",
                str(claim["pr_number"]),
                "--repo",
                claim.get("repo_slug", UPSTREAM_REPO),
                "--json",
                "state,isDraft",
            ],
            check=False,
        )
        if pr_view.returncode == 0:
            st = json.loads(pr_view.stdout)
            if st.get("state") == "OPEN" and st.get("isDraft"):
                comment = f"Releasing WIP work-unit claim: {args.reason}"
                run_cmd(
                    [
                        "gh",
                        "pr",
                        "close",
                        str(claim["pr_number"]),
                        "--repo",
                        claim.get("repo_slug", UPSTREAM_REPO),
                        "--comment",
                        comment,
                    ],
                    check=False,
                )
                print(f"Closed Draft PR #{claim['pr_number']}.")
    path = claim_path(repo)
    if path.is_file():
        path.unlink()
    print(f"Cleared local claim for {claim['unit']}.")
    return 0


def normalize_rel_path(repo, raw_path):
    p = Path(raw_path)
    if not p.is_absolute():
        p = (repo / p).resolve()
    else:
        p = p.resolve()
    try:
        return p.relative_to(repo).as_posix()
    except ValueError:
        return None


def validate_path_against_claim(repo, rel_path, claim):
    if not rel_path:
        return None
    if rel_path.startswith(VENDORED_PREFIXES):
        return f"BLOCKED: '{rel_path}' is unmodified upstream third-party code (never edit)."
    if not rel_path.startswith(("src/", "include/", "config/")) and rel_path != "configure.py":
        return None
    if current_branch(repo) == "main":
        return (
            "BLOCKED: Direct edits on 'main' are disabled. Claim a work unit first:\n"
            "  python .claude/skills/work-unit/work_unit.py claim"
        )
    if not claim:
        return (
            f"BLOCKED: Cannot modify '{rel_path}' without an active work-unit claim in this worktree.\n"
            "Claim an unlocked unit first:\n"
            "  python .claude/skills/work-unit/work_unit.py claim"
        )
    if rel_path.startswith("src/") and Path(rel_path).suffix.lower() in {".c", ".cpp", ".cc", ".cxx"}:
        if rel_path.lower() != claim["source_path"].lower():
            return (
                f"BLOCKED: This worktree claimed '{claim['source_path']}', so editing another unit's source "
                f"('{rel_path}') violates one-unit-per-PR."
            )
    return None


def cmd_guard(args):
    if os.environ.get("BW1_BYPASS_CLAIM") == "1":
        return 0
    repo = git_toplevel()
    claim = load_claim(repo)

    if args.hook == "claude":
        raw = sys.stdin.read()
        if not raw.strip():
            return 0
        try:
            payload = json.loads(raw)
        except json.JSONDecodeError:
            return 0
        tool_input = payload.get("tool_input") or {}
        paths = []
        for key in ("file_path", "path", "notebook_path"):
            if tool_input.get(key):
                paths.append(tool_input[key])
        for item in tool_input.get("edits") or []:
            if isinstance(item, dict) and item.get("file_path"):
                paths.append(item["file_path"])
        for raw_p in paths:
            rel = normalize_rel_path(repo, raw_p)
            err = validate_path_against_claim(repo, rel, claim)
            if err:
                sys.stderr.write(err + "\n")
                return 2
        return 0

    if args.hook == "pre-commit":
        staged = run_cmd(["git", "diff", "--cached", "--name-only", "--no-renames"], cwd=repo).stdout.splitlines()
        for line in staged:
            rel = line.strip().replace("\\", "/")
            err = validate_path_against_claim(repo, rel, claim)
            if err:
                sys.stderr.write(err + "\n(Set BW1_BYPASS_CLAIM=1 only for intentional non-unit maintenance.)\n")
                return 1
        return 0

    if args.file:
        rel = normalize_rel_path(repo, args.file)
        err = validate_path_against_claim(repo, rel, claim)
        if err:
            sys.stderr.write(err + "\n")
            return 1
    return 0


def changed_files_vs_base(repo, base):
    mb = run_cmd(["git", "merge-base", base, "HEAD"], cwd=repo).stdout.strip()
    names = set()
    for git_args in (
        ["diff", "--name-only", "--no-renames", mb, "HEAD"],
        ["diff", "--name-only", "--no-renames"],
        ["diff", "--name-only", "--no-renames", "--cached"],
        ["ls-files", "--others", "--exclude-standard"],
    ):
        out = run_cmd(["git", *git_args], cwd=repo).stdout
        for line in out.splitlines():
            if line.strip():
                names.add(line.strip().replace("\\", "/"))
    return mb, sorted(names)


def added_lines_with_numbers(repo, merge_base, paths):
    if not paths:
        return []
    diff = run_cmd(["git", "diff", "-U0", "--no-color", merge_base, "--", *paths], cwd=repo).stdout
    entries = []
    cur_path = None
    line_no = 0
    for raw in diff.splitlines():
        if raw.startswith("+++ "):
            cur_path = raw[6:] if raw.startswith("+++ b/") else None
        elif raw.startswith("@@"):
            m = re.search(r"\+(\d+)", raw)
            line_no = int(m.group(1)) if m else 0
        elif raw.startswith("+") and cur_path:
            entries.append((cur_path.replace("\\", "/"), line_no, raw[1:]))
            line_no += 1
    return entries


def load_mac_method_index(repo):
    """Index PowerPC Mac .code0 symbols as (class_name, method_name) -> [(addr_hex, module_or_None)]."""
    index = {}
    mac_base = repo / "config" / "BW1M119"
    if not mac_base.is_dir():
        return index
    sym_files = [(None, mac_base / "symbols.txt")]
    for child in sorted(mac_base.iterdir()):
        if child.is_dir() and (child / "symbols.txt").is_file():
            sym_files.append((child.name, child / "symbols.txt"))

    cw_method_re = re.compile(r"^\.(?P<fn>[A-Za-z_]\w*)__(?P<clen>\d+)(?P<rest>[A-Za-z_]\w*)")
    for mod, sf in sym_files:
        for line in sf.read_text(encoding="utf-8", errors="ignore").splitlines():
            m = SYM_LINE_RE.match(line)
            if not m:
                continue
            sym_name, addr = m.group("name"), m.group("addr").lower()
            cm = cw_method_re.match(sym_name)
            if not cm:
                continue
            clen = int(cm.group("clen"))
            rest = cm.group("rest")
            if len(rest) >= clen:
                cls = rest[:clen]
                index.setdefault((cls, cm.group("fn")), []).append((addr, mod))
    return index


def parse_unit_split_ranges(repo, version, rel_unit):
    """Return [(section, start_int, end_int)] owned by rel_unit in config/<version>/splits.txt."""
    splits_file = repo / "config" / version / "splits.txt"
    if not splits_file.is_file():
        return []
    ranges = []
    active = False
    target_headers = {rel_unit.lower(), f"src/{rel_unit}".lower()}
    sec_re = re.compile(r"^\s+(?P<sec>\.\S+)\s+start:0x(?P<start>[0-9A-Fa-f]+)\s+end:0x(?P<end>[0-9A-Fa-f]+)")
    for line in splits_file.read_text(encoding="utf-8", errors="ignore").splitlines():
        if line and not line[0].isspace() and line.rstrip().endswith(":"):
            hdr = line.rstrip()[:-1].replace("\\", "/").lower()
            active = hdr in target_headers
            continue
        if active:
            m = sec_re.match(line)
            if m:
                ranges.append((m.group("sec"), int(m.group("start"), 16), int(m.group("end"), 16)))
    return ranges


def check_strict_maintainer_rules(repo, merge_base, changed, claim):
    """Run strict bw1-decomp maintainer gates on changed/added lines."""
    errors = []
    notes = []

    # 1. Vendor & one-unit scope checks.
    touched_cpp = []
    for f in changed:
        if f.startswith(VENDORED_PREFIXES):
            errors.append(f"{f}: touches unmodified third-party vendor tree")
        if claim and f.startswith(INFRA_PREFIXES):
            errors.append(f"{f}: unit PRs must not modify tooling/workflow files")
        if f.startswith("src/") and Path(f).suffix.lower() in {".c", ".cpp", ".cc", ".cxx"}:
            touched_cpp.append(f)
    if len(touched_cpp) > 1:
        errors.append(f"multiple unit .cpp files modified ({', '.join(touched_cpp)}); keep one unit per PR")
    if claim and touched_cpp and touched_cpp[0].lower() != claim["source_path"].lower():
        errors.append(f"modified {touched_cpp[0]} does not match claimed unit {claim['source_path']}")

    # 2. Check out-of-unit placeholder churn in config/BW1W120/symbols.txt.
    rel_unit = claim["rel"] if claim else (touched_cpp[0][4:] if touched_cpp else None)
    if rel_unit and "config/BW1W120/symbols.txt" in changed:
        owned_ranges = parse_unit_split_ranges(repo, "BW1W120", rel_unit)
        if owned_ranges:
            for path, lno, text in added_lines_with_numbers(repo, merge_base, ["config/BW1W120/symbols.txt"]):
                m = SYM_LINE_RE.match(text)
                if not m:
                    continue
                sym_name, sec, addr = m.group("name"), m.group("sec"), int(m.group("addr"), 16)
                in_unit = any(s == sec and lo <= addr < hi for s, lo, hi in owned_ranges)
                if not in_unit and re.match(r"^(?:fn|lbl|data)_[0-9A-Fa-f]{6,}$", sym_name):
                    errors.append(
                        f"{path}:{lno}: added dtk placeholder '{sym_name}' (0x{addr:08x}) outside {rel_unit}'s splits; revert unrelated rows"
                    )

    # 3. Added-line code, comment, and mandatory Mac-address checks.
    src_changed = [
        f
        for f in changed
        if f.startswith(("src/", "include/"))
        and Path(f).suffix.lower() in CPP_SUFFIXES
        and not f.startswith(VENDORED_PREFIXES)
        and (repo / f).is_file()
    ]
    added = added_lines_with_numbers(repo, merge_base, src_changed)
    mac_index = load_mac_method_index(repo)

    file_lines_cache = {}
    for f in src_changed:
        file_lines_cache[f] = (repo / f).read_text(encoding="utf-8", errors="replace").splitlines()

    for path, lno, code in added:
        body, sep, tail = code.partition("//")
        comment_str = ("//" + tail) if sep else ""

        # Mandatory Mac field on every added/edited BW1W120 / BW1WCI address comment.
        if ADDR_TAG_RE.match(code):
            m120 = BW1W120_FULL_RE.match(code)
            mwci = BW1WCI_FULL_RE.match(code)
            if not (m120 or mwci):
                errors.append(
                    f"{path}:{lno}: address comment on touched declaration must include Mac field "
                    f"('// BW1W120 <win> BW1M119 <mac> [(<module>)]'): {code.strip()}"
                )
            else:
                lines = file_lines_cache.get(path, [])
                next_line = lines[lno] if lno < len(lines) else ""
                if path.endswith(".cpp") and CPP_METHOD_DEF_RE.match(next_line):
                    errors.append(
                        f"{path}:{lno}: .cpp definitions carry no address comment above them "
                        "(keep address comment on header declaration only)"
                    )
                if m120 and m120.group("mac") in {"inlined", "null"} and path.endswith((".h", ".hpp")):
                    dm = DECL_METHOD_RE.match(next_line)
                    if dm:
                        fn_name = dm.group("fn")
                        enclosing_cls = None
                        for prev in reversed(lines[: max(0, lno - 1)]):
                            cm = CLASS_DECL_RE.match(prev)
                            if cm:
                                enclosing_cls = cm.group("cls")
                                break
                        if enclosing_cls and (enclosing_cls, fn_name) in mac_index:
                            cands = ", ".join(
                                f"{a}" + (f" ({m})" if m else "")
                                for a, m in mac_index[(enclosing_cls, fn_name)][:3]
                            )
                            errors.append(
                                f"{path}:{lno}: marked BW1M119 {m120.group('mac')}, but config/BW1M119 has "
                                f"{enclosing_cls}::{fn_name} at: {cands}"
                            )

        # Comment grammar gate.
        if comment_str and not ALLOWED_LINE_COMMENT.match(comment_str):
            errors.append(f"{path}:{lno}: disallowed source comment (move notes to PR description): {comment_str.strip()}")
        block = re.search(r"/\*.*", body)
        if block and not ALLOWED_BLOCK_COMMENT.match(block.group(0)):
            errors.append(f"{path}:{lno}: disallowed block comment: {block.group(0).strip()}")

        # Hard added-code pattern gates.
        for pat, msg in HARD_ADDED_LINE_CHECKS:
            if re.search(pat, body):
                errors.append(f"{path}:{lno}: {msg}: {code.strip()}")

        if re.search(r"^\s*extern\b", body) and not re.search(r'extern\s+"C"', body):
            notes.append(f"{path}:{lno}: 'extern' used (allowed only for proven single-TU free globals): {code.strip()}")

        # Non-empty fn_<addr> function definition check.
        m_fn = re.search(r"\b(fn_[0-9A-Fa-f]{6,})\s*\(", body)
        if m_fn and path.endswith(".cpp"):
            lines = file_lines_cache.get(path, [])
            window = "\n".join(lines[max(0, lno - 1): min(len(lines), lno + 6)])
            if "{" in window and not re.search(r"\{\s*(?:return\s*;\s*)?\}", window):
                errors.append(
                    f"{path}:{lno}: unnamed '{m_fn.group(1)}' has a non-empty body "
                    "(name it from Mac/siblings/role, or omit if unnamable)"
                )

    # 4. If configure.py flips this unit to Matching, check the whole unit file & header for remaining placeholders.
    if "configure.py" in changed and rel_unit:
        for _, lno, text in added_lines_with_numbers(repo, merge_base, ["configure.py"]):
            if rel_unit in text and "Matching," in text and "NonMatching" not in text:
                whole_targets = [f"src/{rel_unit}"]
                if claim:
                    whole_targets.extend(claim.get("owned_headers") or [])
                for wf in whole_targets:
                    wpath = repo / wf
                    if not wpath.is_file():
                        continue
                    for idx_line, wline in enumerate(wpath.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
                        wbody = wline.partition("//")[0]
                        if re.search(r"\bparam_\d+\b|\b\w*_(?:UNKNOWN|UNK)\b", wbody):
                            errors.append(
                                f"{wf}:{idx_line}: Matching unit cannot retain placeholder param_N / *_UNKNOWN*: {wline.strip()}"
                            )
                        if wf.endswith(".cpp") and re.search(r"\bfield_0x[0-9a-fA-F]+\b", wbody):
                            errors.append(
                                f"{wf}:{idx_line}: Matching unit reads/writes unrenamed field_0x...: {wline.strip()}"
                            )

    return errors, notes


def split_gaps_commands(repo):
    lint_yml = repo / ".github" / "workflows" / "lint.yml"
    text = lint_yml.read_text(encoding="utf-8")
    found = re.findall(r"^\s*(?:-\s+)?run:\s*(python3?\s+tools/split-gaps\.py\b.*?)\s*$", text, re.M)
    return [[sys.executable, *shlex.split(cmd)[1:]] for cmd in found]


def ignore_patterns(repo):
    p = repo / ".clang-format-ignore"
    if not p.is_file():
        return []
    return [ln.strip() for ln in p.read_text(encoding="utf-8").splitlines() if ln.strip() and not ln.startswith("#")]


def is_format_ignored(rel, patterns):
    if rel.startswith("src/GameSpy/src/GameSpy/"):
        return True
    return any(fnmatch.fnmatch(rel, p) or fnmatch.fnmatch(rel, p.rstrip("*") + "*") for p in patterns)


def run_gate_job(name, argv, repo, hard=True):
    t0 = time.monotonic()
    try:
        res = run_cmd(argv, cwd=repo, check=False, timeout=GATE_TIMEOUT)
        code, out = res.returncode, (res.stdout + res.stderr).rstrip()
    except subprocess.TimeoutExpired:
        code, out = 124, f"TIMEOUT after {GATE_TIMEOUT}s"
    except OSError as exc:
        code, out = 127, str(exc)
    return {"name": name, "hard": hard, "code": code, "out": out, "secs": time.monotonic() - t0}


def cmd_gates(args):
    repo = git_toplevel()
    claim = load_claim(repo)
    merge_base, changed = changed_files_vs_base(repo, args.base)

    strict_errors, strict_notes = check_strict_maintainer_rules(repo, merge_base, changed, claim)

    py = sys.executable
    jobs = []
    for i, argv in enumerate(split_gaps_commands(repo)):
        label = " ".join(w for w in argv[2:] if not w.startswith("0x"))[:80]
        jobs.append((f"split-gaps#{i:02d} {label}", argv, True))
    jobs.append(("check-tables", [py, "tools/check-tables.py"], True))
    jobs.append(("check-symbols-order", [py, "tools/check-symbols-order.py"], True))

    own_sources = [
        f
        for f in changed
        if Path(f).suffix.lower() in CPP_SUFFIXES
        and f.startswith(("src/", "include/"))
        and not is_format_ignored(f, ignore_patterns(repo))
        and (repo / f).is_file()
    ]
    symbols_changed = any(re.match(r"config/[^/]+/(?:[^/]+/)?symbols\.txt$", f) for f in changed)
    if symbols_changed:
        jobs.append(("check_addr_comments (all)", [py, "tools/check_addr_comments.py"], True))
    elif own_sources:
        jobs.append((f"check_addr_comments ({len(own_sources)} files)", [py, "tools/check_addr_comments.py", *own_sources], True))

    fmt_files = [f for f in own_sources if f.startswith("src/")]
    if fmt_files:
        cf_bin = shutil.which(args.clang_format)
        ver = run_cmd([cf_bin, "--version"], check=False).stdout if cf_bin else ""
        if not re.search(r"version 22\.", ver):
            strict_errors.append(f"clang-format 22 required, found: {ver.strip() or 'none'}")
        else:
            for idx in range(0, len(fmt_files), 50):
                batch = fmt_files[idx: idx + 50]
                jobs.append((f"clang-format[{idx // 50}]", [cf_bin, "--dry-run", "--Werror", *batch], True))
        jobs.append((f"minmax-scan ({len(fmt_files)} files)", [py, "tools/minmax-scan.py", *fmt_files], args.strict))

    jobs.append((f"review-lint vs {args.base}", [py, "tools/review-lint.py", args.base], False))

    t0 = time.monotonic()
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        results = list(pool.map(lambda j: run_gate_job(j[0], j[1], repo, j[2]), jobs))

    hard_failures = len(strict_errors)
    if strict_errors:
        print(f"[FAIL] strict-maintainer-rules ({len(strict_errors)} error(s))")
        for err in strict_errors[:30]:
            print("    " + err)
    for note in strict_notes:
        print("[NOTE] " + note)

    for r in results:
        has_notes = not r["hard"] and r["out"] and not r["out"].strip().startswith("0 hit(s)")
        if r["code"] and r["hard"]:
            hard_failures += 1
            tag = "FAIL"
        elif r["code"] or has_notes:
            tag = "NOTE"
        else:
            tag = "OK"
        if tag != "OK" or args.verbose:
            print(f"[{tag}] {r['name']} ({r['secs']:.1f}s)")
            for ln in r["out"].splitlines()[:25]:
                print("    " + ln)

    verdict = "FAIL" if hard_failures else "PASS"
    print(f"{verdict}: {len(changed)} changed file(s), {hard_failures} hard failure(s), {time.monotonic() - t0:.1f}s")
    return 1 if hard_failures else 0


def fetch_open_prs_rest(repo_slug, token=None):
    """Fetch open PRs via GitHub REST API (used inside GitHub Actions without requiring gh auth)."""
    headers = {
        "Accept": "application/vnd.github+json",
        "User-Agent": "bw1-decomp-work-unit-ci",
    }
    if token:
        headers["Authorization"] = f"Bearer {token}"
    prs = []
    for page in (1, 2):
        url = f"https://api.github.com/repos/{repo_slug}/pulls?state=open&per_page=100&page={page}"
        req = urllib.request.Request(url, headers=headers)
        try:
            with urllib.request.urlopen(req, timeout=20) as resp:
                batch = json.loads(resp.read().decode("utf-8"))
        except (urllib.error.URLError, TimeoutError, json.JSONDecodeError) as exc:
            print(f"[NOTE] Could not query open PRs via REST API ({exc}); skipping live PR collision query.")
            return None
        if not batch:
            break
        for item in batch:
            prs.append(
                {
                    "number": item["number"],
                    "title": item.get("title") or "",
                    "headRefName": (item.get("head") or {}).get("ref") or "",
                    "body": item.get("body") or "",
                    "files": [],
                }
            )
        if len(batch) < 100:
            break
    return prs


def is_work_unit_pr(title, head_ref, body):
    if head_ref.startswith(("wu/", "wip/")):
        return True
    if "<!-- bw1-work-unit:" in (body or ""):
        return True
    return False


def cmd_ci_check(args):
    """Run claim collision and strict maintainer checks inside GitHub Actions."""
    repo = git_toplevel()
    event_name = args.event_name or os.environ.get("GITHUB_EVENT_NAME", "")
    event_path = args.event_path or os.environ.get("GITHUB_EVENT_PATH", "")
    repo_slug = args.repo_slug or os.environ.get("GITHUB_REPOSITORY", UPSTREAM_REPO)
    token = os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")

    if event_name == "push":
        print("push event on main: skipping per-PR work-unit check.")
        return 0

    pr_number = None
    pr_title = ""
    head_ref = ""
    pr_body = ""
    pr_labels = set()
    base_ref = args.base

    if event_path and Path(event_path).is_file():
        ev = json.loads(Path(event_path).read_text(encoding="utf-8"))
        pr_obj = ev.get("pull_request")
        if pr_obj:
            pr_number = pr_obj.get("number")
            pr_title = pr_obj.get("title") or ""
            head_ref = (pr_obj.get("head") or {}).get("ref") or ""
            pr_body = pr_obj.get("body") or ""
            pr_labels = {(lb.get("name") or "").lower() for lb in (pr_obj.get("labels") or [])}
            base_sha = (pr_obj.get("base") or {}).get("sha")
            if base_sha:
                base_ref = base_sha

    merge_base, changed = changed_files_vs_base(repo, base_ref)
    if not changed:
        print(f"PR #{pr_number or '?'}: empty reservation/WIP diff (0 changed files) -> OK.")
        return 0

    # Determine whether this PR touches unit C++ sources or carries a work-unit claim.
    wu_managed = is_work_unit_pr(pr_title, head_ref, pr_body)
    touches_unit_cpp = any(
        f.startswith("src/")
        and Path(f).suffix.lower() in {".c", ".cpp", ".cc", ".cxx"}
        and not f.startswith(VENDORED_PREFIXES)
        for f in changed
    )
    touches_src_or_inc = any(
        f.startswith(("src/", "include/"))
        and Path(f).suffix.lower() in CPP_SUFFIXES
        and not f.startswith(VENDORED_PREFIXES)
        for f in changed
    )

    if not touches_src_or_inc and not wu_managed:
        for f in changed:
            if f.startswith(VENDORED_PREFIXES):
                print(f"[FAIL] {f}: touches unmodified third-party vendor tree")
                return 1
        print(f"Non-unit PR ({len(changed)} tooling/docs/config file(s)): skipping single-unit claim gate -> OK.")
        return 0

    units = parse_configure_units(repo)
    by_source = {u["source_path"]: u for u in units}
    by_stem = {}
    for u in units:
        by_stem.setdefault(u["stem_lower"], []).append(u)

    this_pr_stub = {
        "number": pr_number or 0,
        "title": pr_title,
        "headRefName": head_ref,
        "files": [{"path": f} for f in changed],
    }
    this_primary, _ = match_pr_to_units(this_pr_stub, units, by_source, by_stem)

    errors = []
    notes = []

    # 1. Live open-PR collision check (lowest PR number wins).
    if event_name == "pull_request" and pr_number and this_primary:
        open_prs = fetch_open_prs_rest(repo_slug, token=token)
        if open_prs is not None:
            older_prs = [p for p in open_prs if p["number"] < pr_number]
            for other in older_prs:
                other_primary, _ = match_pr_to_units(other, units, by_source, by_stem)
                overlap = this_primary & other_primary
                if overlap:
                    names = ", ".join(units[i]["stem"] for i in sorted(overlap))
                    errors.append(
                        f"unit collision: earlier open PR #{other['number']} ({other['title']}) already targets {names}"
                    )
                elif wu_managed:
                    for idx in this_primary:
                        for oidx in other_primary:
                            if (
                                abs(units[idx]["line_no"] - units[oidx]["line_no"]) <= args.buffer
                                or abs(idx - oidx) <= args.buffer
                            ):
                                errors.append(
                                    f"neighbour buffer collision: {units[idx]['stem']} is within ±{args.buffer} "
                                    f"configure.py lines of earlier open PR #{other['number']} ({units[oidx]['stem']})"
                                )

    # 2. Strict maintainer rules on added/modified lines (multi-unit allowed on merge_group or 'multi-unit' label).
    synthetic_claim = None
    if wu_managed and len(this_primary) == 1:
        u = units[next(iter(this_primary))]
        synthetic_claim = {
            "unit": u["stem"],
            "rel": u["rel"],
            "source_path": u["source_path"],
            "owned_headers": owned_headers_for_unit(repo, u),
        }

    rule_errors, rule_notes = check_strict_maintainer_rules(repo, merge_base, changed, synthetic_claim)
    if event_name == "merge_group" or "multi-unit" in pr_labels or not touches_unit_cpp:
        rule_errors = [e for e in rule_errors if "multiple unit .cpp files modified" not in e]

    errors.extend(rule_errors)
    notes.extend(rule_notes)

    for note in notes:
        print("[NOTE] " + note)
    if errors:
        print(f"FAIL: {len(errors)} work-unit / strict-rule violation(s):")
        for err in errors:
            print("  - " + err)
        return 1

    print(f"PASS: work-unit CI gate succeeded ({len(changed)} changed file(s)).")
    return 0


def build_parser():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True)

    p_rank = sub.add_parser("rank", help="Rank unlocked NonMatching units ready to claim")
    p_rank.add_argument("--top", type=int, default=15)
    p_rank.add_argument("--buffer", type=int, default=DEFAULT_BUFFER)
    p_rank.add_argument("--cooldown-days", type=int, default=DEFAULT_COOLDOWN_DAYS)
    p_rank.add_argument("--all-libs", action="store_true", help="Include LH* library units as well as Black/")
    p_rank.add_argument("--include-leftovers", action="store_true", help="Include 1-function >=70%% tie-break leftovers")
    p_rank.add_argument("--include-cooldown", action="store_true", help="Include units with recently closed PRs")
    p_rank.add_argument("--refresh-report", action="store_true", help="Download latest BW1W120_report from GitHub CI")
    p_rank.add_argument("--repo-slug", default=UPSTREAM_REPO)
    p_rank.set_defaults(func=cmd_rank)

    p_claim = sub.add_parser("claim", help="Claim a unit via a '<Unit>: WIP' Draft PR and write bw1-claim.json")
    p_claim.add_argument("--unit", help="Specific unit name or path (default: top-ranked unlocked unit)")
    p_claim.add_argument("--branch", help="Custom branch name (default: wu/<unit>)")
    p_claim.add_argument("--remote", help="Git remote to push branch to (default: 'fork', else 'origin')")
    p_claim.add_argument("--buffer", type=int, default=DEFAULT_BUFFER)
    p_claim.add_argument("--cooldown-days", type=int, default=DEFAULT_COOLDOWN_DAYS)
    p_claim.add_argument("--all-libs", action="store_true")
    p_claim.add_argument("--force", action="store_true", help="Override existing claim or neighbour buffer warning")
    p_claim.add_argument("--dry-run", action="store_true", help="Validate and show claim without pushing or opening PR")
    p_claim.add_argument("--repo-slug", default=UPSTREAM_REPO)
    p_claim.set_defaults(func=cmd_claim)

    p_status = sub.add_parser("status", help="Show current worktree claim and PR status")
    p_status.set_defaults(func=cmd_status)

    p_gates = sub.add_parser("gates", help="Run all CI lints + strict Mac-address & maintainer review gates")
    p_gates.add_argument("--base", default="origin/main")
    p_gates.add_argument("--strict", action="store_true", help="Fail on minmax-scan hits as well")
    p_gates.add_argument("--clang-format", default="clang-format")
    p_gates.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 8)
    p_gates.add_argument("-v", "--verbose", action="store_true")
    p_gates.set_defaults(func=cmd_gates)

    p_sync = sub.add_parser("sync", help="Rebase claimed branch onto origin/main with merge-symbols.py active")
    p_sync.set_defaults(func=cmd_sync)

    p_rel = sub.add_parser("release", help="Close unpushable WIP Draft PR and clear local claim")
    p_rel.add_argument("--reason", default="Blocked on unresolved layout or compiler tie-break.")
    p_rel.add_argument("--keep-pr", action="store_true", help="Only clear local claim; leave GitHub PR open")
    p_rel.set_defaults(func=cmd_release)

    p_hooks = sub.add_parser("install-hooks", help="Install Claude PreToolUse and Git pre-commit claim guards")
    p_hooks.set_defaults(func=cmd_install_hooks)

    p_guard = sub.add_parser("guard", help="Internal hook entrypoint enforcing active work-unit claims")
    p_guard.add_argument("--hook", choices=["claude", "pre-commit"])
    p_guard.add_argument("--file", help="Check a single file path")
    p_guard.set_defaults(func=cmd_guard)

    p_ci = sub.add_parser("ci-check", help="GitHub Actions PR/merge_group claim and strict-rule gate")
    p_ci.add_argument("--base", default="origin/main")
    p_ci.add_argument("--buffer", type=int, default=DEFAULT_BUFFER)
    p_ci.add_argument("--event-name", default="")
    p_ci.add_argument("--event-path", default="")
    p_ci.add_argument("--repo-slug", default="")
    p_ci.set_defaults(func=cmd_ci_check)

    return p


def main():
    parser = build_parser()
    args = parser.parse_args()
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
