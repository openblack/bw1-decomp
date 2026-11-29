# Using every core for long verifications

A full build of one version only saturates the cores while compiling; splitting, linking, hashing and the report are mostly serial. Build several versions together, and run builds of different revisions side by side.

## Several versions of one checkout

`configure.py` takes `-v` once per version, or `-v all` for all five (BW1W120 first):

```sh
python configure.py -v all
ninja
```

Each version's part goes to `build/<version>/build.ninja` (with its own `objdiff.json` for its report), and the root `build.ninja` downloads the tools once and includes every part, so one `ninja` runs all of them in one job pool: one version's split, link or report overlaps another's compiling. `ninja baseline`, `ninja changes_all`, `ninja progress` and `ninja all_source` run for every version; `baseline-BW1W100` and the like name one version's. A file's object is `build/<version>/...`, as before.

The root `objdiff.json` and `compile_commands.json` are the first version's, so objdiff and the tools that read `objdiff.json` see that one. To run such a tool on another version, configure that version alone (`configure.py -v BW1W100`); its build directory stays as it was, and `-v all` again picks up where it left off.

Measured on a 32-thread machine: a one-file change checked in all five takes about 125 s, against 266 s one version at a time, and is bounded by the slowest report (1.30's and Creature Isle's take 100 to 125 s). Building all five from scratch keeps every core busy while compiling (about 170 s), then waits on those two reports. `ninja -t compdb` lists every version's compile edges.

## Several checkouts

Run builds of different revisions (e.g. `main` against the branch) in separate checkouts:

- One checkout's root `build.ninja`, `objdiff.json` and `.ninja_log`/`.ninja_deps` belong to the versions `configure.py -v` last set up.
- Add checkouts with `git worktree add --detach <dir> <rev>`. In each, symlink `orig`, `build/tools` and `build/compilers` to the main checkout, copy the root `.ninja_log`/`.ninja_deps`. Each version's static libraries are copied to `build/<version>/lib` by the build itself.
- Fresh timestamps make the tool downloads look stale and ninja would rewrite the shared `build/tools`. Backdate the worktree's files and confirm nothing shared is dirty:

  ```sh
  find . -path ./build -prune -o -path ./orig -prune -o -type f -print0 | xargs -0 touch -d 2001-01-01
  python configure.py -v BW1W100 && ninja -n -d explain | grep -E 'build/(tools|compilers)/'
  ```

- Configure each checkout for the versions it should build and run them as background jobs, then `wait`. After header changes delete `build/<version>/src/**/*.o` first (the `cl` rule has no header dependencies), and afterwards restore `config/*/symbols.txt` if dtk rewrote labels.
- For sweeps over one unit (knob counts, alternative spellings) use `tools/tiebreak-probe.py --variants FILE -j <cores>`: each variant compiles from a private copy of `src/` in parallel with an exact byte comparison. Do not loop over single-object rebuilds.
- When no variant is expected to match exactly, use `tools/variant-sweep.py`: same variant list, or knobs (named alternatives, swept as every combination or one at a time). It ranks variants by objdiff score and lists the inline calls c2 rejected per function, so a budget shift shows next to the score.
