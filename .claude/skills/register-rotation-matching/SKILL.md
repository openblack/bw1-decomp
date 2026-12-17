---
name: register-rotation-matching
description: Close an MSVC6 function whose only diff is a consistent register rotation among scratch temporaries (target eax/ecx/edx where ours has ecx/edx/eax), typically across the argument loads of one call and the next few temporaries, with every opcode and offset identical. The cause is usually a direct member access where the original called a non-static inline accessor (or the reverse). Script-driven with tools/tiebreak-probe.py --variants; rules out declaration-count tie-breaks first.
---

# Register rotation among scratch temporaries (MSVC6)

## Recognise it

`decomp-diff.py -d <function>` shows only `~` rows, in one stretch, and the registers form a
rotation of the scratch set:

```
~ mov {eax}, [LHSys::TheSystem+0x38]   | mov {ecx}, [LHSys::TheSystem+0x38]
~ mov {ecx}, [LHSys::TheSystem]        | mov {edx}, [LHSys::TheSystem]
~ push {eax}                           | push {ecx}
~ push {ecx}                           | push {edx}
...
~ mov {edx}, [ecx]                     | mov {eax}, [ecx]     <- the next temporary, rotated too
```

c2 hands scratch registers to temporaries in turn. One temporary more or fewer in our IL before
the stretch shifts every later pick until the rotation resynchronises (here at the next call that
clobbers them all). Callee-saved registers and stack offsets do not move: if they do, this is a
different problem.

## Procedure

1. **Rule out the count tie-breaks** (two probe runs, ~1 minute each). Neither moves a rotation;
   if one does, follow `inline-budget-matching` / `docs/msvc6_symbol_numbering.md` instead.

   ```
   python tools/tiebreak-probe.py --source <unit.cpp> -f <Function> \
       --dummies 'extern int TieProbe{i};' --anchor '<first line of the function>' --max 64 -j 32
   python tools/tiebreak-probe.py --source <unit.cpp> -f <Function> \
       --dummies 'int probeLocal{i};' --anchor '<first local declaration>' --max 24 -j 25
   rm -rf build/probe-tiebreak
   ```

2. **List the values loaded in the rotated stretch** and how our source reaches each: direct
   member (`obj.Member`), static accessor, non-static inline accessor, local, cast.

3. **Screen accessor forms, one value at a time.** A non-static inline accessor
   (`HWND GetMSWindowHandle() { return MsWindowHandle; }`) leaves a `this`/result temporary that a
   direct member read or a static accessor does not, although the instructions are the same.
   Write a variants file whose edits add the accessor to the header and use it at the call site:

   ```json
   [{"name": "hwnd_member", "edits": [
      {"file": "src/Lionhead/LHLib/ver5.0/LHScreen.h",
       "old": "\tLHCoord GetMSWindowClientOffset() { return MsClientOffset; }",
       "new": "\tLHCoord GetMSWindowClientOffset() { return MsClientOffset; }\n\tHWND GetMSWindowHandle() { return MsWindowHandle; }"},
      {"file": "src/Black/InterfaceImmersion.cpp",
       "old": "LHSys::GetScreen().MsWindowHandle)",
       "new": "LHSys::GetScreen().GetMSWindowHandle())"}]}]
   ```

   ```
   python tools/tiebreak-probe.py --source <unit.cpp> -f <Function> --variants variants.json -j 16
   ```

   Include each value alone, every pair, and the opposite direction (accessor replaced by the
   member) where our source already calls one. `MATCH` on a single value names the cause; a value
   whose variant keeps the baseline hash is inert, leave it as it was.

   Forms that do **not** move it (tried on `GInterface::InitImmersionData`): casts on the
   arguments, `(&obj)->Member`, a static accessor against the direct member, spelling out default
   arguments, reordering locals, `new T` against `new T()`. Do not sweep these again.

4. **Name the accessor from evidence**: the Mac symbols (`grep 'Get.*__<len><Class>F'
   config/BW1M119/symbols.txt`), a released Lionhead header, or original source
   (`docs/reference_sources.md`). With none of these, stop and ask: an invented accessor that
   only serves to move registers is a fakematch.

5. **Apply and verify every version.** The accessor lands in a shared header, so it can move
   other units' tie-breaks: delete objects and PCHs, build all five versions
   (`ninja all_source build/<V>/ok`), and compare reports with `decomp-regress.py`.

## Worked case

`GInterface::InitImmersionData` (1.00–1.30: 99.8% → 100%). Lionhead's source reads
`IMouse->Initialize(LHSys.GethInstance(), LHSys.Screen.GetMSWindowHandle())`. Ours read
`LHSys::GetScreen().MsWindowHandle`. Adding `LHScreen::GetMSWindowHandle()` matched; a member
accessor for the instance handle changed nothing and was not added.
