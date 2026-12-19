---
name: work-unit
description: Claim, match, verify, and submit a non-overlapping translation unit PR on openblack/bw1-decomp without colliding with other contributors or rebasing conflicts. Enforces Draft-PR claiming (lowest PR number wins + ±4 neighbour buffer), local PreToolUse/pre-commit edit locks, mandatory BW1M119 Mac symbol lookup, unit-scoped multi-version symbol porting, and strict pre-PR maintainer lint gates before marking a PR ready for review. Use whenever asked to pick a unit, claim a work unit, match the next unit, run pre-PR gates, or prepare a unit PR.
---

# Distributed Work-Unit Workflow (`work-unit`)

`W="python3 .claude/skills/work-unit/work_unit.py"`

Use this skill whenever starting or finishing work on a translation unit so multiple contributors and AI agents can work on `openblack/bw1-decomp` concurrently without duplicate claims, adjacent `configure.py` / `splits.txt` collisions, out-of-unit `symbols.txt` churn, or avoidable review rounds.

## 1. Claim Before Editing (Mandatory First Step)

Never edit `src/`, `include/`, `config/`, or `configure.py` on `main` or without an active worktree claim:

```sh
$W rank                          # list top unlocked NonMatching units (skips ±4 neighbours of open PRs & recent dead-ends)
$W claim                         # reserve top unit: opens '<Unit>: WIP' Draft PR, writes bw1-claim.json, installs local hooks
$W claim --unit TownSpellIcon    # reserve a specific unit (refuses if already claimed or within ±4 lines of an open PR)
$W install-hooks                 # install Claude PreToolUse + Git pre-commit guardrails & merge-symbols.py driver
$W status                        # check current claim, live GitHub CI checks, and merge/review state
```

- **Open Draft PRs are the live lock table:** `claim` branches off fresh `origin/main`, pushes one empty reservation commit, opens `<Unit>: WIP` as a **Draft PR**, and immediately re-checks open PRs (lowest PR number wins any simultaneous claim).
- **One unit per PR:** The local `PreToolUse` and `pre-commit` hooks block edits on `main`, edits without a claim, edits to vendored trees (`src/zlib`, `src/jpeg`, `src/mpg123`, `src/bink`, `src/IFC`, `src/GameSpy/src/GameSpy`), and edits to any other unit's `.cpp`.

## 2. Inspect & Classify Before Writing Code

1. **Read prior PR history on the unit:**
   `gh pr list --repo openblack/bw1-decomp --state all --search "<Unit> in:title"` — check any previous merged/closed PR description and review comments so known compiler tie-breaks or layout blockers are not repeated.
2. **Inspect functions and sections:**
   `python3 tools/decomp-diff.py --unit <Unit>`, `-s nonmatching -t function`, and `--sections`. Classify every mismatch (`AGENTS.md` *Experiment discipline*) before experimenting.
3. **Decide target early:**
   - **Best:** `Matching` in `configure.py`, byte-identical link hashes across all five versions (`BW1W100`, `BW1W110`, `BW1W120`, `BW1W130`, `BW1WCI`).
   - **Accepted partial progress:** Clean `Work on Matching` PR matching several new functions across all five versions with `0` regressions anywhere.
   - **Blocked / unpushable:** If only tie-breaks or unproven shared-header layouts remain (~3 classified attempts per stuck function), push nothing and run `$W release --reason "<1-line technical blocker>"` so the Draft PR closes cleanly and puts the unit on cooldown.

## 3. Inner Matching Loop & Maintainer Code Rules

Build only the claimed unit's object in the inner loop (~1–2s per cycle, never bare `ninja` per edit):

```sh
ninja build/BW1W120/src/<rel_path>.o
python3 tools/decomp-diff.py --source src/<rel_path> -d "<Symbol>"
```

Every line added or touched must satisfy maintainer review rules:

- **Mac symbols (`BW1M119` / `BW1MCI119`) are ground truth for names and signatures:**
  - Look up every function you decompile or touch in `config/BW1M119/**/symbols.txt` (`tools/cwdemangle.py`, `tools/mac-disasm.py`).
  - Every header declaration (and file-static forward declaration in a `.cpp`) carries `// BW1W120 <win> BW1M119 <mac> [(<module>)]` (or `BW1WCI`/`BW1MCI119` for Creature Isle-only declarations). `.cpp` definitions carry **no** address comment above them.
  - Do not mark `BW1M119 inlined` or `null` without checking `config/BW1M119`; `$W gates` cross-checks `Class::Method` against the Mac symbol index and fails if a real Mac symbol exists.
- **No placeholders in touched or `Matching` code:**
  - No `param_N`, `fVarN`, `field_0x...`, `*_UNKNOWN*`, address-suffixed (`Foo_0074cd50`), or offset-named (`Material0x58`) identifiers in anything your code reads or writes. Flipping a unit to `Matching` checks the **entire** `.cpp` and its owning header.
  - **No unnamed function (`fn_...`) with a real body:** Name it from Mac symbols, sibling classes, or role (listing invented names in the PR description). If no defensible name exists, leave the function out of the PR. The sole exception is a completely empty (`ret`) unreferenced stub with zero Mac/caller evidence, which keeps its existing `fn_<address>` name.
  - **Real unreferenced target storage:** When the target object genuinely holds an unreferenced `.bss`/`.data` slot in the unit's range that no version reads or writes, model it as `static uint32_t UnusedStatic = 0;` (matching size/type) with an address comment and `_UnusedStatic` `symbols.txt` row per version, noted in one line in the PR description. Never add fake filler statics or dummy locals to shift tie-breaks.
- **Idiomatic Lionhead source:**
  - Run `python3 tools/minmax-scan.py --verify --apply src/<rel_path>` (`minmax-macros` skill).
  - Use existing `LHPoint` / `LHMatrix` / `LH3DMath` inline helpers instead of hand-expanded vector/matrix maths (`inline-budget-matching` and `register-rotation-matching` skills when budget/register diffs appear).
  - No new reusable helpers or macros defined inside a `.cpp` when a header owns them. No `extern` (except proven single-TU true free globals).
  - No `#define` for one-off string/buffer lengths (`MAX_PATH` for 260, else literal array size + `sizeof`). Game asset paths are `#define`s in the owning header. Named enums use their enumerators; `bool32_t` uses `true`/`false`.
  - Line-taking macros (`NEW(line)`, `GAME_RAND(line, ...)`, `LH_ASSERT(line, ...)`) never use `__LINE__` or `#line`.
  - Initializer tables put one entry per line with a trailing empty `//`. `.cpp` data definitions carry a type, owner, and address comment. Zero decompilation prose/TODO comments in source.

## 4. Unit-Scoped Multi-Version Sync (`1.00`, `1.10`, `1.20`, `1.30`, `WCI`)

Run symbol and split passes **scoped strictly to your unit** (never whole-file passes):

- `python3 tools/relabel-initializers.py --unit <Unit> --apply`
- `python3 tools/funclets.py relabel --unit <Unit> --check` (`--apply` only if needed)
- `python3 tools/mark-shared-comdats.py --version <VER> --unit <Unit> --fix-sizes --apply`
- `python3 .claude/skills/version-backport/backport.py apply <VER> --only "<rel_path>"` (`version-backport` skill)
- Revert any unrelated `lbl_` / `fn_` / `data_` rows `dtk` emits outside your unit's split ranges in `config/*/symbols.txt`.
- Check `python3 tools/decomp-diff.py --unit <Unit> -s extra -t function` per version: no function defined in a touched `.cpp` may compile as `extra` (ours-only) in a version whose binary lacks it—guard it with `#ifndef VERSION_...` after verifying with a byte search.

## 5. Run Hard Pre-PR Gates Locally

Apply whole-file `clang-format` 22 to touched C++ files, then run all gates in parallel:

```sh
clang-format -i src/<rel_path>
$W gates
```

`$W gates` runs every `split-gaps.py` step from `.github/workflows/lint.yml`, `check-tables.py`, `check-symbols-order.py`, `check_addr_comments.py`, `clang-format` 22 `--dry-run --Werror`, mandatory `BW1M119` Mac-address & anti-laziness checks, unit-scope/`symbols.txt` bounds checks, `minmax-scan.py`, and strict placeholder/comment rules. Fix every `[FAIL]` and audit every `[NOTE]` before pushing.

## 6. Sync onto `origin/main`, Verify All 5 Versions in CI, and Mark Ready

1. **Rebase onto current `origin/main` before final push** (prevents stale-base false broken counts from `decomp.dev`):
   ```sh
   $W sync
   ```
   Confirm `gh pr view --json state` is still `OPEN`, then push to your claimed branch (`--force-with-lease`).
2. **Wait for all 5 CI builds + lint checks while still in Draft:**
   - Watch `gh pr checks <PR> --repo openblack/bw1-decomp --watch`.
   - If any version (`BW1W100`, `BW1W110`, `BW1W120`, `BW1W130`, `BW1WCI`) or lint job fails, inspect `gh run view <run_id> --repo openblack/bw1-decomp --log-failed`, fix version guards or symbols, re-run `$W gates`, and push again.
   - Verify the `decomp.dev` report / bot comment shows **0 broken matches** across all five versions (and balanced gains across versions).
3. **Format concise PR title & description ($\le 15$ lines), then mark Ready:**
   - Title: `<Unit>: Set to Matching` or `<Unit>: Work on Matching`.
   - Body ($\le 15$ lines total, no walls of text or attempt history):
     1. One sentence stating what the PR does.
     2. Compact `main` vs PR match table (one row per version).
     3. Invented names (if any): one short line each (`Name` — 4–5 words). Omit if none.
     4. Maintainer decision (if any): at most **one** yes/no line stating the default kept. Omit if none.
     5. Checks summary: one line.
   - Only once CI is 100% green and `0 broken` is confirmed, run `gh pr ready <PR> --repo openblack/bw1-decomp` (never `@`-mention the maintainer).
