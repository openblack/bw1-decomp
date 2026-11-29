# Porting a version's config

`config/BW1W130` and `config/BW1WCI` (Creature Isle) were not carved by hand. They are
BW1W120's splits and symbols, translated to the other build's addresses by
[`tools/port_version.py`](../tools/port_version.py). The tool's module docstring explains how it
places code, data, RTTI, vtables, import thunks, library objects, initializer tables and `.bss`.
This page covers the workflow and where the result stands.

Both have been fixed by hand since they were ported. Keep them in step with the
[version-backport](../.claude/skills/version-backport/SKILL.md) skill's `backport.py`, and never
re-emit them: a re-emit discards the hand fixes.

## How BW1WCI was generated

The initial port, kept for reference:

```sh
python3 tools/port_version.py emit --dst BW1WCI --report /tmp/dropped.txt   # the executable, ~5 minutes
python3 tools/port_version.py emit --dst BW1WCI --module LHAudio            # the two DLLs built for Creature Isle
python3 tools/port_version.py emit --dst BW1WCI --module LHMultiplayer

python3 configure.py --version BW1WCI
ninja build/BW1WCI/config.json      # dtk splits and adds what it finds to symbols.txt/splits.txt
touch build/BW1WCI/runblack-preprocessed.exe && ninja build/BW1WCI/config.json   # repeat until no "Writing updated"
ninja build/BW1WCI/ok               # relink, post-link patch, SHA-1 check against config/BW1WCI/build.sha1
```

Since then `config/BW1WCI/` has been edited by hand, so it is no longer what a re-emit
reproduces.

- `--reuse` skips the alignment and only rewrites the files from the cached one
  (`build/port/*.pickle`). The cache holds the reference splits and symbols it was computed
  from, so the tool aligns again by itself when BW1W120's config has changed since.
- `--report` lists what could not be placed with evidence: dropped ranges, conflicts, dropped
  `add_relocations` entries and dropped symbols. A dropped range or symbol is simply absent,
  and dtk fills the hole with an `auto_` unit.
- Library objects are found by their own bytes in the static libraries under `build/<version>/lib`,
  which a build of that version unpacks, so build the target once before porting (the reference's
  are used until then).
- Two DLLs are not ported, because they are byte-identical to another build's: `LHLogR.dll` is
  BW1W110's and `LHDialogLib.dll` is every version's. The executable's emit copies those
  module configs instead, together with their `config.yml` stanzas.
- `build.sha1` is not emitted: it lists the shipped files' hashes.

## How BW1WCI builds

- As in the other versions, a unit links from its source or from the library where its
  `configure.py` entry says so, and from its extracted object everywhere else. Every unit that
  links for BW1W120 or BW1W130 was tried for Creature Isle. It was linked in, kept where the
  rebuilt files stayed byte-identical, and otherwise excluded and later retried on its own.
  Plain `Matching` units that do not link there are `MatchingFor(<the other four versions>)`.
- CI compiles every source for BW1WCI (`/DBUILD_VERSION=4 /DVERSION_BW1WCI`), so layout checks
  must not fall through to it (see AGENTS.md, *Game versions*).
- The executable is not link.exe output wrapped by SafeDisc but a rebuilt container:
  - it has nine sections, three of them SafeDisc or unpacker leftovers (`stxt774`, `stxt371`,
    `.MGD32`);
  - the import tables were rebuilt in `.MGD32`, while the originals are still in `.rdata`;
  - the file alignment is 0x200, there is no Rich header, and the decryptor's NFO sits in the
    header padding.

  `generate_imports` is therefore off, and the import tables are plain data. lld-link sorts
  non-standard sections by name, so `post_link_patch.py` (`build_BW1WCI_exe`) reassembles the
  image from the linked sections.
- `LHaudiodllR.dll` and `LHMultiplayerR.dll` are Creature Isle builds of their own. Their Rich
  headers are in `post_link_patch.py`.
- `LHaudiodllR.dll` has no debug directory: it was linked without `/DEBUG`, so with `/OPT:REF`
  and `/OPT:ICF`. Unreferenced code is gone (1.20's dead MPEG layer 1 and 3 decoders), and
  identical functions share one body, which `symbols.txt` names with `alias` labels (the port
  reads them off the export table, vtables and callers) for the fold to resolve (this ICF link is still folded, see `config.icf_links`). Its link uses
  `/OPT:REF` too, with the DLL's exports as roots and the split's function sections plain
  (`function_comdat: false`, which a re-emit keeps). The fold merges a unit's static function
  onto another unit's copy only when `symbols.txt` gives that copy a global `alias` label of
  the same name. Every unit's own `LHLogDebugBreak` went to the body at 0x10012FD0, which has
  one, so LHFile links; Atmos, Bank, Music, Sample and System, which have their own copy too,
  are not linked from source for Creature Isle yet.

## Where the port stands

| BW1W120 → BW1WCI | executable | `LHAudio` | `LHMultiplayer` |
|---|---|---|---|
| split ranges carried over | 2121 of 2549 | 280 of 320 | 511 of 519 |
| named symbols carried over | 25 087 of 28 590 | 1762 of 2442 | 3432 of 3544 |
| units linking from source or the library | 232 of 321 | 106 of 169 | 199 of 226 |
| rebuilt file | byte-identical | byte-identical | byte-identical |

Of the 702 units that link for 1.20 or 1.30 (`LHDialog`'s 3 link for Creature Isle too), 173
do not link for Creature Isle:

- **92 cannot be linked.** The port did not carry over all of their sections, so their contents
  would land wherever the link order puts them.
- **81 were each shown to break the rebuilt files.** Either their code differs in Creature Isle
  (most of the game units, `GameSpy`), or their range was placed imperfectly (a share of the
  CRT).

Most of the executable's dropped ranges have one of three causes:

- **`.text` (113 ranges).** Creature Isle's code is further from 1.20 than 1.30's is (struct
  layouts and virtual tables moved), and a function whose bytes changed throughout cannot be
  placed.
- **`.CRT$XCU` (127 ranges).** A unit's slice of the initializer table is placed by what its
  entries point at, so it carries over only when the unit's `.text` does. Some units have no
  dynamic initializers in Creature Isle at all. In 7 units, BW1W120's own slice points outside
  the unit's `.text`: `LHFile.cpp`, `LHMemoryLeak.cpp`, `LH3DTech.cpp`,
  `LH3DCameraChecker.cpp`, `LHCollide.cpp`, `LH3DText.cpp` and `Route.cpp`.
- **Data (184 ranges of `.data`, `.bss`, `.rdata` and `.rdata$r`).** Some belong to units
  whose `.text` was dropped too. For the rest, one end of the range falls in data that changed
  size, or that no placed code or data points at, so nothing pins it.
