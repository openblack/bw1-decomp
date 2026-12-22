# decomp-workflow

Helper scripts for the path from "which unit next?" to "ready for review". They wrap or complement the tools one level up
in `tools/`, and replace neither a full build nor CI.

| Script | Answers | Writes | Typical time |
| - | - | - | - |
| [`triage-milestone1.py`](#triage-milestone1py) | Which open unit should I take? | nothing | 40 s |
| [`unit-dossier.py`](#unit-dossierpy) | What is known about it already? | `build/dossiers/` | 20 s |
| [`mac-crosscheck.py`](#mac-crosscheckpy) | Do my names, signatures and address comments agree with the Mac binary? | nothing | seconds |
| [`canary-check.py`](#canary-checkpy) | Did my header change move units that match? | temp directory | 20-60 s per version |
| [`auto-port-unit.py`](#auto-port-unitpy) | What do the other game versions need? | `config/`, `configure.py`, only with `--apply` | 30 s, `--apply` about 40 min |
| [`run-gates.py`](#run-gatespy) | Will the lint CI pass? | nothing | 10-20 s |
| [`test-mac-crosscheck.py`](#test-mac-crosscheckpy) | Does `mac-crosscheck.py` still catch what it should? | temp directory | under a minute |

Times are from one 8-thread Windows machine. Nothing here commits, pushes or posts.

## Prerequisites

- A checkout set up as in [Getting Started](../../docs/getting_started.md), built once with `ninja`. That run also
  downloads the compilers, `dtk` and `objdiff-cli`.
- Python 3.12 or newer.

| For | Also needed |
| - | - |
| `run-gates.py` | clang-format 22 (`pip install "clang-format>=22,<23"`) |
| `triage-milestone1.py`, `unit-dossier.py` | the [`gh`](https://cli.github.com) CLI, logged in (`unit-dossier.py --no-gh` does without) |
| `unit-dossier.py`, `auto-port-unit.py` | `pip install capstone numpy` |
| `auto-port-unit.py` | `orig/` files of every version the unit is in |
| `canary-check.py` | Windows |
| `mac-crosscheck.py`, callee check only | the Mac binaries, `orig/BW1M119/Black & White` and `orig/BW1MCI119/Creature Isle` |

All scripts have been run on Windows only. Apart from `canary-check.py` they contain nothing that is meant to be
Windows-only.

Every script works on the checkout it lies in; `--repo PATH` names another. A linked `git worktree` without its own
`orig/`, `build/tools` or `build/compilers` uses the main checkout's. `--help` prints the full documentation.

## Quickstart

```sh
# 1. pick a unit, and read up on it
python tools/decomp-workflow/triage-milestone1.py --top 15
python tools/decomp-workflow/unit-dossier.py HelpSpirit          # -> build/dossiers/HelpSpirit.md

# 2. while matching (ninja <one object>, tools/decomp-diff.py), after each header change
python tools/decomp-workflow/canary-check.py
python tools/decomp-workflow/mac-crosscheck.py

# 3. bring the other versions along: look first, then write
python tools/decomp-workflow/auto-port-unit.py --unit HelpSpirit
python tools/decomp-workflow/auto-port-unit.py --unit HelpSpirit --apply --flip-matching

# 4. before pushing
python tools/decomp-workflow/run-gates.py
```

## Scripts

### triage-milestone1.py

Ranks the open units of the "Fully Link" milestone from 0 to 100, by how much is unmatched, how many placeholder symbols
are left, how many names the Mac symbols give, and header risk. Drops units that are assigned, covered by an open PR, or
next to a `configure.py` line that is about to change.

| Flag | |
| - | - |
| `--top N` | the N best (default 15) |
| `--batch K` | K units that do not conflict with one another |
| `--unit NAME` | one unit, also if it is claimed |
| `--excluded` | also list what was dropped, and why |
| `--json` | machine-readable |
| `--report FILE` | a BW1W120 `report.json` (default `build/BW1W120/report.json`) |

Match numbers are as fresh as the report; a stale or missing one is reported.

### unit-dossier.py

Writes a briefing on one unit: its triage row, earlier PRs and their review comments, its state in all five versions,
placeholders and who uses them, and a card per unmatched function with Mac signature, address comment, line numbers,
callers, already-matched twins and assembly. Everything in it is a lead to check, not proof.

| Flag | |
| - | - |
| `--out FILE` | default `build/dossiers/<Unit>.md` |
| `--reports DIR` | read `DIR/<version>/report.json` instead of `build/<version>/report.json` |
| `--no-gh` | no GitHub queries |
| `--max-lines N`, `--max-tokens N` | size cap; assembly is cut first |

A checkout holds reports only for versions it has built; the others are described without scores.

### mac-crosscheck.py

Compares the address comments, declarations and bodies a change touches with the Mac symbols and code: wrong address,
other name, other signature, or `null`/`inlined` on something the Mac binary does have. Errors exit 1. What needs
judgement is listed for review and exits 0.

| Flag | |
| - | - |
| `--base REF` | working tree against its merge base with REF (default `origin/main`) |
| `--commit REV`, `--range A..B`, `--all` | another scope |
| `--strict` | review items fail too |
| `--no-callees` | skip the comparison of called functions |
| `-v` | also list faults on lines you did not touch |

### canary-check.py

MSVC 6 breaks ties by symbol number, so a declaration added to a shared header can change a function that never uses it
([docs/msvc6_symbol_numbering.md](../../docs/msvc6_symbol_numbering.md)). This compiles four known-sensitive units and up
to 12 `Matching` units that include the changed headers, from the merge base and from your tree, and compares the
objects. The checkout is only read; the work happens in `bw1-canary` in the temp directory.

It checks the version the checkout is configured for, out of 1.10, 1.20, 1.30 and Creature Isle. To check more, run
`--prepare` once (it splits each version, 5-10 minutes each) or point `--build` at another configured checkout.

| Flag | |
| - | - |
| `--prepare [VERSION ...]` | set versions up in the cache; repeat after `configure.py`'s flags change |
| `--build DIR` | use a checkout configured for another version (repeatable) |
| `--force` | compile even if no header changed |
| `--consumers N` | `Matching` units per version (default 12) |
| `--committed-only` | ignore uncommitted work |
| `--cache`, `--orig`, `--compilers`, `--tools` | other folders; also `BW1_ORIG`, `BW1_COMPILERS`, `BW1_TOOLS`, `OBJDIFF_CLI` |

Exit status: 0 pass, 1 an object moved, 2 could not check. A pass is a sample, not proof: nothing is linked.

### auto-port-unit.py

A unit is `Matching` only if it links byte-identical in every version. This carries a unit that matches in BW1W120 to the
others: placeholder names whose bytes agree, decorations, initializer and funclet labels, shared-COMDAT marks and
SafeDisc padding rows.

Without `--apply` it only prints the plan. With it, it configures, splits and compiles the one object per version, and
undoes any symbol change outside the unit's ranges except the shared COMDATs it has to mark or name. If a step fails,
all files are put back. Don't edit `config/` or `configure.py` while it runs.

It takes only names the bytes prove. Expect to finish some by hand: functions with identical code (destructors, one-line
getters) and `lbl_` data are listed as `ATTENTION`, not guessed. A run over all five versions takes about 40 minutes,
nearly all of it `dtk` splits.

| Flag | |
| - | - |
| `--unit NAME` | `HelpSpirit` or `Black/HelpSpirit.cpp` |
| `--apply` | write the changes |
| `--flip-matching` | set the unit to `Matching` first |
| `--verify` | then run `run-gates.py`, and build and hash-check every version as CI does (long) |
| `--skip-verify` | leave that to you or CI (default) |
| `--recover` | restore the files after a run that was killed |

Exit status: 0 done, 1 done but read the `ATTENTION` lines, 2 stopped with nothing changed. Logs and undone changes are
in `build/auto-port/`.

### run-gates.py

Runs the lint gates in parallel: every `split-gaps.py` step it finds in `.github/workflows/lint.yml`, `check-tables.py`,
`check-symbols-order.py`, `check_addr_comments.py`, clang-format 22 and `mac-crosscheck.py` (not part of CI).
`minmax-scan.py` and `review-lint.py` are advisory.

| Flag | |
| - | - |
| `--base REF` | what "changed" is measured against (default `origin/main`) |
| `--full` | the whole tree instead of changed files |
| `--strict` | advisory gates fail too |
| `--strict-mac` | `mac-crosscheck.py`'s review items fail too |
| `--clang-format PATH`, `-j N`, `-v` | binary, parallel jobs, output of passing gates |

### test-mac-crosscheck.py

End-to-end test of `mac-crosscheck.py`'s `null`/`inlined` check, in a temporary clone: false labels must be errors,
legitimate ones must not. Run it after changing that script. `--ref REV` picks the revision (default `origin/main`).

## How they fit with `tools/`

| Existing | Here |
| - | - |
| `decomp-diff.py`, `codegen-check.py`: is this function or object the same? | `canary-check.py` chooses the units to ask that about after a header change, and uses the same comparison |
| `decomp-verify.py`, `decomp-regress.py`: full build, hashes and regressions | still required; `canary-check.py` and `run-gates.py` only find failures sooner |
| `check_addr_comments.py`: is the address a symbol? | `mac-crosscheck.py`: is it the *right* symbol? |
| `mac-disasm.py` and `config/BW1M119/symbols.txt`, read by hand | `mac-crosscheck.py` and `unit-dossier.py` do it for a whole change or unit |
| `relabel-initializers.py`, `funclets.py`, `mark-shared-comdats.py`, the `version-backport` skill: one pass each | `auto-port-unit.py` runs them in order, in every version, limited to one unit |
| `asm-dupe-scan.py`: twins across the project | `unit-dossier.py` lists the twins of one unit |
