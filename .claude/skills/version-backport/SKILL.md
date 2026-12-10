---
name: version-backport
description: Backport BW1W120's more complete splits.txt file organization (and the symbol names that go with it) onto BW1W110 / BW1W100, which lag behind, and keep BW1W130 / BW1WCI in step with it. Also names placeholders (fn_/lbl_/data_) in any version from the versions that name the same bytes (`names`). Script-driven (.claude/skills/version-backport/backport.py) mangled-name correlation with several hard-won safety guards — read this before trusting a "clean" verdict, and read it before loosening any of the guards.
---

# Backport splits/symbols from BW1W120 to BW1W110 / BW1W100 / BW1W130 / BW1WCI

BW1W130 and BW1WCI (Creature Isle) started as full ports of BW1W120's config
(`tools/port_version.py`), so they have every split 1.20 had at the time. Use
`backport.py report BW1W130` / `report BW1WCI` to pick up splits carved in 1.20 since; do not
re-emit with `port_version.py`, which discards the hand fixes made to `config/BW1W130/` and
`config/BW1WCI/` after the port.

BW1W120 is the primary matching target and has ~462 game-code files carved
out of `config/BW1W120/splits.txt`. BW1W110 has ~169, BW1W100 has ~183. Most
mangled symbol names already agree across all three versions (~93%+ named in
each, from an earlier bulk naming pass keyed off the Mac PPC symbol map) —
what's missing on 110/100 is mostly the per-file **splits** (which address
range belongs to which `.cpp`).

The tool is `.claude/skills/version-backport/backport.py`. Read its module
docstring first — it explains the translation method (name-anchor based,
deliberately *not* address-adjacency based) and, importantly, **why**: an
adjacency/neighbor-based approach was tried first and produced a silently
wrong, overlapping range because link order is not guaranteed to be
preserved across game versions. That failure mode, and four more —
a min/max-of-matched-symbols fallback overshooting into a neighboring file;
a boundary landing mid-vtable/mid-symbol; two *placeholder* names (e.g.
`fn_00450020` in both versions) "matching" by pure numeric coincidence of
unrelated per-binary hex offsets; a non-exact fallback boundary landing at
an unaligned address dtk rejects — are exactly what the current guards
(`size_ok`, `bisects_symbol`, `misaligned`, the placeholder exclusion in
`name_anchor`, the cross-batch occupancy check in `apply`) exist to catch.
**Do not remove or loosen these without re-deriving why they're there** —
each one corresponds to a real corrupted splits.txt (or a real false
`conflict`/`reordered` misclassification) this tool produced once during
development, caught only by actually running `configure.py` + `ninja`
afterwards.

Deliberately out of scope: `.bss` and `.CRT$XCU`. Both are almost entirely
unlabeled by individual symbol in *every* version, so there's no name
evidence to anchor on, and 110/100 currently have near-zero bss granularity
anyway. Treat as a separate follow-up problem, not something to force here.

## TL;DR

```
python3 .claude/skills/version-backport/backport.py report BW1W110       # summary counts
python3 .claude/skills/version-backport/backport.py show BW1W110 --status mixed   # full detail
python3 .claude/skills/version-backport/backport.py diff-file BW1W110 "Black/Foo.cpp"  # one file
python3 .claude/skills/version-backport/backport.py apply BW1W110        # writes splits.txt (+ any safe symbol renames)
python3 .claude/skills/version-backport/backport.py rename BW1W110       # symbols.txt only: re-sweep every already-split file
python3 .claude/skills/version-backport/backport.py names --summary     # names from every version, byte-verified (--apply writes)
python3 .claude/skills/version-backport/backport.py signatures --summary   # BW1W120's corrected decorations onto older ones (--apply)
python3 .claude/skills/version-backport/backport.py audit --summary     # names sitting on the wrong function (--apply moves)
```

`report`/`show`/`diff-file` and `names` without `--apply` are read-only. `apply` only ever
touches the target version's `config/<VER>/splits.txt` and `symbols.txt`, `rename` its
`symbols.txt` — BW1W120 is never written by either. `names --apply` writes the `symbols.txt` of
every version it names.

**Always verify after `apply`** — the classifier is conservative but not
infallible (see the guard history above):
```
python3 configure.py --version BW1W110
ninja        # from repo root; rebuild-graph errors here are dtk split failures, not compile errors
```
A `dtk coff split` failure (overlap / "ends within symbol") means `apply`
still produced something wrong for this batch — `git checkout --
config/<VER>/splits.txt config/<VER>/symbols.txt` and investigate via
`diff-file` before re-running. Don't just narrow `--only` and retry blindly.

## Per-file status meanings

- **clean** — every section resolved with enough evidence; `apply` adds it.
- **mixed** — some sections clean, others not (commonly `.data` with only 1
  symbol total — not enough to anchor confidently). `apply` still adds the
  clean sections for this file (partial application is the default and is
  safe: a file can legitimately have only `.text` split with `.rdata`/`.data`
  left for later, that's already how many existing entries look).
- **reordered** — matched target addresses aren't monotonic in BW1W120
  order. Usually real: function order shifted between versions (different
  inlining decisions, added/removed members). Needs a human/agent to work
  out the true boundary by hand (Ghidra, `decomp-diff.py`, or the
  byte-pattern-search approach used historically — see `git log --oneline
  --follow -- config/BW1W110/splits.txt` for hand-matched examples with
  addresses cited per version). Never force a monotonic reading.
- **no_anchor** — fewer than 2 matched symbol names in range. Often a small
  file where nothing's named yet in the target; will often resolve itself
  once neighboring files are split (re-run `report` after a batch — new
  `precise_start`/`precise_end` anchors appear as neighbors' first/last
  symbols become resolvable via other means). Otherwise, manual.
  it may need a completely different approach (Ghidra decompile, byte-diff).
- **subdivide** — the candidate range overlaps an *existing*, differently
  named target split. This is real: 110/100 sometimes have old, coarse
  entries (one filename covering what's now several files in BW1W120's more
  refined organization). Needs an agent to shrink/split the existing coarse
  entry to make room — this is a manual carve, `apply` refuses it.
- **conflict** — evidence contradicts itself: either the size-sanity check
  failed (candidate range is a wildly different size than the BW1W120
  source range — a sign a stray/duplicate name match skewed the fallback
  bound) or the candidate boundary lands mid-symbol in the target
  (`bisects_symbol`). Investigate by hand with `diff-file`; do not silence
  by just relaxing the threshold.

## Symbol backport

Placeholder names come in two flavors, both handled the same way by
`is_placeholder()`: dtk's own auto-generated fallback names (`fn_`/`sub_`/
`lbl_`/`data_`/`func_` + a raw per-binary hex offset), and `_pef_` + hex
(cross-referenced to a Mac PEF address, so the correspondence is *known*,
just not yet given a real C++ name).

`apply` (within newly-added ranges) and the standalone `rename <version>`
subcommand (a full sweep — every file already present in *both* BW1W120's
and the target's splits.txt, not just newly-added ones) both use
`align_and_rename()`: an LIS (longest-increasing-subsequence) alignment over
the real (non-placeholder) name matches between a BW1W120 range and the
corresponding target range, the same idea as a text diff. Those matches are
anchors; between two consecutive anchors, if both sides have exactly the
same number of symbols, they're paired up positionally and target
placeholders get renamed.

The first version of this required a single *global* exact count match
across the whole range and almost never fired (a file's total symbol count
legitimately differs between versions from inlining/dead-stripping even
when the great majority of functions correspond 1:1). Anchor-bounded local
matching fixed that — run `rename BW1W110` / `rename BW1W100` any time
either side gains more splits or names; it's idempotent and safe to re-run.
`write_symbol_renames()` refuses any rename whose target name would
duplicate an existing symbol elsewhere in the file.

Note: a rename can be correct even when the *file* it lives in is
questionable — `align_and_rename` only asserts "this address is named X in
BW1W120", not "this file assignment is right". If you see a rename bringing
in a name from a different class than the file's own name (e.g. a
`CameraModeTwoObjects::` method landing in `CameraModeCitadel.cpp`), that's
usually pointing at a pre-existing BW1W120 file-labeling question, not a
bug in the rename — leave a note rather than blocking on it.

## Cross-version names: `names`

`rename` only copies 1.20's names and pairs the symbols between anchors by position, which once
named a 1.00-only getter after its neighbour. `names` uses every version as a source and checks
each pairing against the bytes:

```
python3 .claude/skills/version-backport/backport.py names --summary          # counts per version
python3 .claude/skills/version-backport/backport.py names BW1W100 --only Black/Creature.cpp
python3 .claude/skills/version-backport/backport.py names --apply            # write every version
```

Per unit and section (every range a unit lists), it aligns each pair of versions' symbol lists
(an LCS): the same real name anchors; otherwise two symbols pair when they have the same size and
the same bytes once the fields relocations or the image layout move are masked (dwords pointing
into the image, call/jmp/jcc rel32), and that masked signature occurs once in each range.
Identical bodies under different names (libcpmt's `_Tidyfac<...>::_Save`, `messages<char>` and
`messages<wchar_t>`, empty destructors) would otherwise pair by position. `.bss` has no bytes:
only unique sizes pair there, between anchors.

A placeholder (`fn_`, `lbl_`, `data_`, `_pef_` + hex, and a vtable slot's `<Class>_vfunc<n>`, which
numbers a slot instead of naming a function) takes the name the versions that pair with it give.
When they disagree, mostly over a signature older configs still carry (`LH3DObject__ObjectType`
for `ObjectType@LH3DObject`, a missing `virtual`), BW1W120's candidate wins, its names being the
ones checked against compiled code; without BW1W120 a strict majority does, otherwise it is
listed under `conflicts`. The older versions' own stale signatures stay: `names` only fills
placeholders. Never copied: names bound to one
binary (`_$E_<addr>`, `_$S_<addr>`, `_$E12`, `?$S3@`, `$L`/`$T`, `label<n>`, anything with an
8-digit address); dtk's dedup names (`data_0x...`) are not placeholders and stay. A name the
target already holds (`name_taken`) is skipped, except a file static (`scope:local` on the source)
whose every existing copy is also local and in another unit: dtk keeps a repeated name on the
lowest address and renames the rest when one copy is global (1.00's `?DrawCircle` lost its name
to a new local copy once). `scope:` comes along when the target line has none.

After `--apply`, build every version (`ninja all_source build/V/ok`): an extracted unit that now
defines an inline's real name can collide with a compiled unit's COMDAT (fix with
`tools/mark-shared-comdats.py --version V --fix-sizes --apply`), and `runblack-linked.exe` must
still link. On 2026-12-09 the first run named about 870 placeholders (1.00 365, 1.10 251,
1.20 48, 1.30 81, Creature Isle 128) and every version stayed byte-identical. Counting `_vfunc<n>` as placeholders
then named about 360 more.

## Older signatures: `signatures`

`names` only fills placeholders. When BW1W120's config gets a corrected decoration (a return type,
`virtual`, `static`, `struct` for `class`, a hidden return pointer), the other versions keep the
old one, and a unit compiled from today's headers then fails their link (Football #957).
`signatures` ports the correction:

```
python3 .claude/skills/version-backport/backport.py signatures --summary
python3 .claude/skills/version-backport/backport.py signatures BW1W110 --only Black/Tree.cpp
python3 .claude/skills/version-backport/backport.py signatures --apply      # every version but 1.20
```

Within a unit it pairs the function whose `Scope::Function` (llvm-undname, signature dropped)
occurs once on each side, decorated differently, and gives the target BW1W120's decoration.
Skipped, as `skipped` lists:
- `declared for <V> in the sources`: the version's own object of the unit defines the old name, a
  compiled object of that version calls it, or a `// BW1WCI <address>` declares it. Source keeps
  version-specific signatures under guards (1.00, 1.10 and Creature Isle's
  `CameraModeCtrInteract(GCamera*, LH3DCreature*)`; Creature Isle's `LoaderAnon` takes three more
  arguments). Build the version first so its objects exist.
- `pops other arguments than BW1W120's`: the `ret n` differ, so the arity does.
- `code unlike BW1W120's`: instruction mnemonics below `audit`'s 0.5, a name on another function.
- `name already held`.

Needs `llvm-undname` on PATH (LLVM's MSVC demangler; the project's LLVM bundle has none) and
capstone. On 2026-12-10 it updated 268 decorations in 1.00, 360 in 1.10, 63 in 1.30 and 65 in
Creature Isle, and every version linked byte-identical (`ninja all_source build/V/ok`).

## Names on the wrong function: `audit`

`names` trusts any real name two versions share as an anchor, so a name on the wrong function
misleads it. The Creature Isle port left whole regions shifted (MobileWallHug's `_Tree` members,
TownCentre's accessors), some as function names labelled inside other functions. `audit` finds
them (needs `pip install capstone`, about 5 minutes for all five versions):

```
python3 .claude/skills/version-backport/backport.py audit --summary          # counts by status
python3 .claude/skills/version-backport/backport.py audit BW1WCI             # rows
python3 .claude/skills/version-backport/backport.py audit BW1WCI --apply     # then `names --apply`
```

Bytes cannot decide this: struct offsets, enum values and addresses differ between versions, and a
symbol's size may or may not take in its padding. `audit` compares instruction mnemonics
(difflib ratio, trailing padding dropped). A name is suspect when the other versions' bodies under
it agree (>= 0.9 pairwise) and this version's shares < 0.5 with every one of them; a function
name labelled inside another function is suspect when two or more other versions agree on it.
Its home is the one function of the same unit that matches the other versions (>= 0.9),
16-aligned when the name is 16-aligned everywhere else (a function dtk cut after a jump table
shares the tail of the real body). Statuses: `move` (the home holds a placeholder or a suspect
name, `--apply` moves the name and leaves `fn_<address>`, or drops the label), `blocked` (the
home holds another real name: judge by hand), `ambiguous` (several look-alikes, typically
one-line getters), `no home` (often a real code change between versions, or a symbol whose size
swallows the next function). 1.00's suspects are mostly older code. On 2026-12-09 it moved 7
Creature Isle names (RoomMessageCallback, ValidPosGivenRadiusToEncloseSquare,
RelativeTotalDistance, ApplyChangesToHand, ConvertMapCoordToLandscapePoint, both Spell
constructors).

## Manual cases: judgement, not force

Per the project's general philosophy (see `AGENTS.md`), a `reordered` /
`subdivide` / `conflict` / `no_anchor` file that resists a confident manual
resolution should be left alone with a note, not headbutted into a guess.
New evidence (a neighboring file resolving, a Ghidra decompile revealing the
true class layout) often unblocks these later — re-run `report` after other
progress rather than forcing it now.
