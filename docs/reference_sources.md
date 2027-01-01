Reference sources
=================

Where every piece of outside code, header and reference material in or behind this repository comes from. Each is evidence like a Mac symbol or a debug string: the binaries still decide.

In the tree
-----------

Copied unmodified unless noted; never edit, format or lint them.

| Path | What | Source |
|------|------|--------|
| `src/zlib` | zlib 1.1.3 (1998-07-09) | upstream release, <https://zlib.net/fossils/zlib-1.1.3.tar.gz> |
| `src/jpeg` | IJG libjpeg 6b (1998-03-27) | <https://www.ijg.org/files/jpegsrc.v6b.tar.gz> |
| `src/mpg123` | mpg123 0.59k (Michael Hipp) | <https://www.mpg123.de/mpg123/mpg123-0.59k.tar.gz> |
| `src/bink` | RAD Game Tools' Bink SDK 1.0q headers (`bink.h`, `rad.h`, 2000-07-10) | Oni's source release. The game ships `binkw32.dll` 1.0w, whose exports are the same. |
| `src/GameSpy` | GameSpy SDK | <https://github.com/nitrocaster/GameSpy> |
| `src/P5` | Essential Reality's P5 glove SDK headers (`P5dll.h`, `P5Bend.h`, `P5Motion.h`, © 2001) | P5 SDK; 1.30's glove code is its `P5Bend.cpp` and `P5Motion.cpp` samples |
| `src/IFC` | Immersion Foundation Classes 2.2 SDK headers (26 files) | Immersion's own installer, `IFC22setup.exe`, from the Wayback Machine; see below |
| `include/chlasm` | Lionhead's script enum headers, with `VERSION_BW1WCI` guards added where Creature Isle's values differ | see below |
| `include/ddraw.h`, `include/d3dtypes.h` | Microsoft DirectX 7 SDK headers | DirectX 7 SDK |

### `include/chlasm`

Lionhead wrote these for its challenge scripts; they reached the public with the games and with Daniels118's CHL compilers.

- From the game install (*Black & White* plus *Creature Isle*): `AllMeshes.h`, `LHAction.h`, `SoundAction.h`, `SoundObject.h` (`Data/`; Creature Isle's `AllMeshes.h` and `SoundObject.h` from `CreatureIsle/Data/`), `ScriptSfxEnum.h` (`Audio/SFX/Script/`), `LHEditorSample.h` (`CreatureIsle/Audio/SFX/Game/`, Creature Isle only).
- From [Daniels118/blackandwhite](https://github.com/Daniels118/blackandwhite/tree/main/chlasm/headers) (`chlasm/headers`): `AudioMusic.h`, `AudioSFX.h`, `CameraPosEnum.h`, `CreatureEnum.h`, `CreatureSpec.h`, `GStates.h`, `HelpDudeAnim.h`, `HitRegions.h`, `LHKeyBoard.h`, `LHSample.h`, `ScriptChallengeEnums.h`, `ScriptEnums.h`, `ScriptEnumstwo.h`.
- From [Daniels118/blackandwhite_ci](https://github.com/Daniels118/blackandwhite_ci/tree/main/chlasm_ci/headers) (`chlasm_ci/headers`): `Enum.h`, `HelpTextEnums.h` (Creature Isle's; values only Creature Isle has are guarded).

### `src/IFC`

The game links the Immersion Foundation Classes through `IFC22.dll`; the copy it ships is version 2.2.5 (built 2000-11-15, SHA-1 `3fd15d01a280351ca74a92ce30b0725ecbafd771`).

- Source: Immersion's SDK installer, <https://web.archive.org/web/20011121013407id_/http://www.immersion.com:80/developer/downloads/IFC/IFC22setup.exe> (5110434 bytes, SHA-1 `e737168fe0581e77954332f890c0cbf166dd0b03`). It is an InstallShield 3 installer holding three `.Z` archives (signature `13 5D 65 8C`, at 0xCC41, 0x7C5F5 and 0xAD9C4), their members packed with PKWARE's DCL implode. The headers are the third archive's `Group5`; they are stored here with LF line endings and are otherwise as shipped.
- That SDK is IFC 2.2.11: its `IFC22.dll` (2001-09-13, SHA-1 `4a87cc376d213ad9215caf1673fb80287bc91b86`) exports the same 573 names as 2.2.5, and all 31 imports the game takes from `IFC22.dll` are among them. No 2.2.5 SDK is known.
- Compiled with MSVC 6 the headers give the layouts the game's code uses: `sizeof(CImmMouse)` 0x30 and `sizeof(CImmProject)` 0x124 (the sizes it passes to `operator new`), `FEELIT_DEVCAPS` 0x2c bytes with `dwDevType` at 8, `CImmEffect`'s GUID at 0x8c, `CImmCompoundEffect`'s effect count at 4. `InterfaceImmersion.cpp` compiled against them links byte-identical in every version.
- The same headers and DLL ship in Raven Software's GPL release of *Jedi Knight: Jedi Academy* (`code/ff/IFC/`, mirrored at [grayj/Jedi-Academy@d71d53e](https://github.com/grayj/Jedi-Academy/tree/d71d53e8ecc1edd300c7a9dd22b8fbc39c095423/code/ff/IFC)), where `ImmDevice.h` gains one line defining `DIRECTINPUT_VERSION` as 0x0800.
- Lionhead's unit includes the SDK as `<IFC.h>`; ours includes it as `<IFC/IFC.h>`.
- The headers carry Immersion's 1997–2000 copyright notice, which says permission to copy "may be granted" on request.
- The link does not need `IFC22.lib`: imports resolve to the split `.idata`, as for `binkw32.dll` and `QMixer.dll`.

Supplied under `orig/`
----------------------

Not committed and not downloaded; [Getting Started](getting_started.md) gives each one's steps and hashes.

| Path | What | Source |
|------|------|--------|
| `orig/libs/msvc6.5/` | MSVC 6.0 SP5 `libcmt.lib`, `libcpmt.lib`, `OLDNAMES.LIB` | Internet Archive [`MSDN_VisualStudio_6.0_SP5_MASM_6.11_Visual_C_1.2`](https://archive.org/details/MSDN_VisualStudio_6.0_SP5_MASM_6.11_Visual_C_1.2), or a VC6 SP5 install's `VC98\Lib` |
| `orig/libs/msvc6.3/` | MSVC 6.0 SP3 `mfcs42d.lib` (MFC; objects dated 1999-03-23) | the Visual Studio 6.0 Service Pack 3 disc's `enu/vc98/mfc/lib` (SHA-1 `d24255032cb372cde00c8aa6311f3b26de60173a`) |
| `orig/libs/msvc6.4/` | MSVC 6.0 SP4 `libcmt.lib` | Internet Archive [`msdn-disc0034-january-2001-x06-11596`](https://archive.org/details/msdn-disc0034-january-2001-x06-11596) |
| `orig/libs/msvc6.0/` | MSVC 6.0 RTM `libcpmt.lib`, `libcimt.lib` | Internet Archive [`visualstudiov60enterpriseedition_199807`](https://archive.org/details/visualstudiov60enterpriseedition_199807) |
| `orig/libs/msvc7.0/` | Visual Studio .NET 2002 `libcmt.lib` | see Getting Started (SHA-1 `c4c2b278697318c7289f50a73faf7cd47d01814e`) |
| `orig/directx7.0/` | DirectX 7.0 DDK headers and libs | Internet Archive [`dx7ddk`](https://archive.org/details/dx7ddk) |
| `orig/libs/amaths-2.0/` | Intel Approximate Math Library 2.0 | <https://web.archive.org/web/20060218064543id_/http://www.intel.com/design/pentiumiii/devtools/AMaths.zip> |
| `orig/libs/icc-5.0.115/` | Intel C++ 5.0 `libircmt.lib` | the Intel C++ 5.0.1 package `configure.py` downloads ([bwrsandman/icc5.0.1.010525Z](https://github.com/bwrsandman/icc5.0.1.010525Z)) |
| `orig/libs/qmixer-5.00/` | QSound QMixer 5.00 SDK `Qmixer.h` | <https://web.archive.org/web/20010429011901id_/http://www.qsound.com:80/gamedev/qmdx-files/qm500sdk.exe> (SHA-1 `2dcd6c29ba0a11ee9a9558b2c96a49b7c89f5dae`) |

Outside references
------------------

Not in the repository and not needed to build; fetch them from the captures below.

### Lionhead's `InterfaceImmersion.cpp` (`BWSourceCode.zip`)

Immersion Corporation published Lionhead's force-feedback code for *Black & White* as a developer sample.

- Original URL: `http://www.immersion.com/developer/downloads/BWSourceCode.zip`
- Wayback Machine capture, 2001-06-13: <https://web.archive.org/web/20010613043113/http://www.immersion.com:80/developer/downloads/BWSourceCode.zip> (original bytes: <https://web.archive.org/web/20010613043113id_/http://www.immersion.com:80/developer/downloads/BWSourceCode.zip>)
- 5573 bytes, SHA-1 `fe85e614adfae120e212bb9ed576a908df193bce`

| Member | Size | Date | SHA-1 |
|--------|------|------|-------|
| `InterfaceImmersion.cpp` | 24579 | 2001-03-27 16:32 | `b4614b0c3c3b3b2edcddce20dc80068f94e385f7` |
| `InterfaceImmersion.h` | 662 | 2001-03-27 16:32 | `6d1457e83aaef37f4e7c84e916719e271d1f1a32` |

It is the code that shipped:

- The two `new` calls stand at lines 327 (`CImmMouse`) and 358 (`CImmProject`). Every Windows build from 1.00 to 1.30 passes 324 and 355 to `operator new`: a constant offset of 3 and the same 31 lines between them. Creature Isle passes 335 and 366.
- Its function order is the reverse of BW1M119's address order for the `GInterface` immersion methods both have.
- The effect table's names, order and levels are the bytes of the binaries' `GInterface::ImmersionTable` (Creature Isle appends `MovingHandSpecialCrops` and `CannonFire`).
- Written as in the file, the unit links byte-identical in 1.00 to 1.30 (Creature Isle adds a camera-mode effect and a second `.ifr` directory).

It names the unit's statics and methods (`GInterface::IMouse`, `IMouseProject`, `ICompoundEffect`, `ImmersionTypePrev`, `ImmersionWasPlaying`, `ImmersionTable`, `IsImmersionInstalled`, `GetFrontEndImmersion`, `ChangeImmersionBaseParams`, `ChangeImmersionStrength`), the `ImmersionData` class and `IMMERSION_LEVEL_LOW`/`MEDIUM`/`HIGH`, and members of the classes the unit touches (`SetupBox`, `Temple`, `WorldRoomCamera`, `HelpSystem`, the debug message bank). It holds no leash code: in every binary `GetLeashStartPoint` … `GetLocalLeashAppliedForce` follow the unit's end as a separate object, `InterfaceLeash.cpp` here (a name no binary records). It predates 1.20 by months: where it and a binary disagree, the binary wins.

### Immersion's effect files (`BWalternateIFRs.zip`)

Immersion's retuned `FullFeedback.ifr` and `Tactile.ifr` for the game, with a `Readme.txt` for players: data, not code. Capture <https://web.archive.org/web/20010612012454/http://www.immersion.com:80/developer/downloads/BWalternateIFRs.zip>, 14562 bytes, SHA-1 `dd1f1c18ca14f9275e04855f657fb617d12e189a`.
