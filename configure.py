#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 2
VERSIONS = [
    "BW1W100",  # 0   PE/COFF, Windows v1.0
    "BW1W110",  # 1   PE/COFF, Windows v1.1
    "BW1W120",  # 2   PE/COFF, Windows v1.2
    "BW1W130",  # 3   PE/COFF, Windows v1.3
    "BW1WCI",  # 4   PE/COFF, Creature Isle
]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers directory (optional)",
)
parser.add_argument(
    "--lld-link",
    metavar="BINARY",
    type=Path,
    dest="lld_link",
    help="path to lld-link binary (optional, defaults to lld-link in PATH)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

config.platform = "pe"

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.compilers_path = args.compilers
config.lld_link_path = args.lld_link
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.dtk_tag = "v0.0.39"
config.objdiff_tag = "v3.7.2"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.2.0"
# MSVC toolchain per version. BW1W100/BW1W110 = VC6 SP4, BW1W120 = SP5 (Rich
# header build-number comparison against dishather/richprint comp_id.txt). SP4
# never shipped its own libcpmt.lib, so those fall back to the RTM (6.0) copy.
config.compilers_tag = {
    "BW1W100": "6.4",
    "BW1W110": "6.4",
    "BW1W120": "6.5",
    "BW1W130": "6.5",
    "BW1WCI": "6.5",
}[config.version]
config.linker_version = f"MSVC/{config.compilers_tag}"
config.lld_link_tag = "bw1-decomp-029"
# Static libraries to pull verbatim CRT objects from (see LibObject). They are
# not committed and not downloaded — you must supply them yourself: place each
# .lib at orig/libs/<package>/<lib>.lib. See the README for how to obtain them.
# icc-5.0.115 is not the 5.0.1 beta build 010214Z BW1 used, but it is a close match.
# A "<package>:<lib>" value reads orig/libs/<package>/<lib>.lib under another id:
# LHAudio was linked against the SP4 libcmt (Rich header build 8797) in every
# version, including 1.20 whose runblack and LHMultiplayer use SP5's.
# libcmt_lhlog is the libcmt LHLogR.dll linked: SP4's in 1.00 and 1.10, and in
# 1.20, rebuilt with Visual Studio .NET 2002, that one's (Utc13_C 9466). The two
# libraries name their objects alike, so one LibObject per object serves every
# version that has it; VS.NET 2002 keeps the C++ exception handling ones one
# directory up (lhlog_eh).
# libc is the single-threaded CRT LHMultiplayerR.dll took atof, strtok and cfin
# from in 1.00, 1.10 and Creature Isle; 1.20 and 1.30 took them from libcmt.
# mfcs42d is the static part of MFC, which LHDialogLib.dll (one file in every
# version, linked in December 1999) links. It is SP3's: the DLL's Rich header lists
# C++ build 8447, as that library's objects do.
lhlog_eh = "..\\build\\intel\\mt_obj\\" if config.version in ("BW1W120", "BW1W130") else "build\\intel\\mt_obj\\"
config.static_libs = {
    "BW1W100": {"msvcrtd": "msvc6.5", "mfcs42d": "msvc6.3", "OLDNAMES": "msvc6.5", "libc": "msvc6.5", "libcmt_lhlog": "msvc6.4:libcmt", "libcmt": "msvc6.4", "libcmt64": "msvc6.4:libcmt", "libcpmt": "msvc6.0", "amaths": "amaths-2.0", "dinput": "directx7.0/lib", "dxguid": "directx7.0/lib"},
    "BW1W110": {"msvcrtd": "msvc6.5", "mfcs42d": "msvc6.3", "OLDNAMES": "msvc6.5", "libc": "msvc6.5", "libcmt_lhlog": "msvc6.4:libcmt", "libcmt": "msvc6.4", "libcmt64": "msvc6.4:libcmt", "libcpmt": "msvc6.0", "libcimt": "msvc6.0", "amaths": "amaths-2.0", "dxguid": "directx7.0/lib", "dinput": "directx7.0/lib", "libircmt": "icc-5.0.115"},
    "BW1W120": {"msvcrtd": "msvc6.5", "mfcs42d": "msvc6.3", "OLDNAMES": "msvc6.5", "libcmt_lhlog": "msvc7.0:libcmt", "libcmt": "msvc6.5", "libcmt64": "msvc6.4:libcmt", "libcpmt": "msvc6.5", "libcimt": "msvc6.0", "amaths": "amaths-2.0", "dxguid": "directx7.0/lib", "dinput": "directx7.0/lib", "libircmt": "icc-5.0.115"},
    "BW1W130": {"msvcrtd": "msvc6.5", "mfcs42d": "msvc6.3", "OLDNAMES": "msvc6.5", "libcmt_lhlog": "msvc7.0:libcmt", "libcmt": "msvc6.5", "libcmt64": "msvc6.4:libcmt", "libcpmt": "msvc6.5", "libcimt": "msvc6.0", "amaths": "amaths-2.0", "dxguid": "directx7.0/lib", "dinput": "directx7.0/lib", "libircmt": "icc-5.0.115"},
    "BW1WCI": {"msvcrtd": "msvc6.5", "mfcs42d": "msvc6.3", "OLDNAMES": "msvc6.5", "libc": "msvc6.5", "libcmt_lhlog": "msvc6.4:libcmt", "libcmt": "msvc6.5", "libcmt64": "msvc6.4:libcmt", "libcpmt": "msvc6.5", "libcimt": "msvc6.0", "amaths": "amaths-2.0", "dxguid": "directx7.0/lib", "dinput": "directx7.0/lib", "libircmt": "icc-5.0.115"},
}[config.version]
# OLDNAMES maps the CRT's old names (fileno, chdir, ...) onto the underscored ones. The original
# link searched it after LIBCMT: libcmt's functions the game called only by those names come in
# libcmt's second pass, after AMaths, in the order the game first called them.
config.link_libs = {"runblack": ["OLDNAMES"]}

config.context_keep_dirs = [
    "build/compilers/MSVC/6.0/include",
    "build/compilers/MSVC/6.1/include",
    "build/compilers/MSVC/6.2/include",
    "build/compilers/MSVC/6.3/include",
    "build/compilers/MSVC/6.4/include",
    "build/compilers/MSVC/6.5/include",
    "build/compilers/MSVC/6.6/include",
    "build/compilers/ICC/5.0.1/include",
]

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = None
config.ldflags = []
config.base_ldflags = []
config.debug = args.debug
# 1.10 and 1.20 shipped an IMAGE_DEBUG_DIRECTORY (link.exe wrote it into .rdata
# past the IAT, naming an NB10 record at EOF), so link them with /debug and let
# lld-link emit it: splits.txt leaves the 0x1C hole by holding back the unit
# below, and post_link_patch.py restores the shipped field values. runblack-linked
# is then debuggable while runblack.exe still matches. Base image only -- no hole
# is carved in the module DLLs yet. 1.00 shipped no directory, so --debug there
# has to make room and shifts .rdata past the IAT by 0x1C.
_debug_directory_unit = {
    "BW1W110": "auto_01_008999C0_rdata",
    "BW1W120": "auto_01_008A99C0_rdata",
    "BW1W130": "auto_01_008AE9C0_rdata",
}.get(config.version)
if _debug_directory_unit is not None:
    config.base_ldflags.append("/debug")
    config.linker_provided_units = [_debug_directory_unit]
elif args.debug:
    config.base_ldflags.append("/debug")
# LHDialogLib.dll, the same binary in every version, is the one image link.exe
# linked with /INCREMENTAL. Past the last .text$x funclet it filled .text with
# int3 up to 0x10008750 and then reserved 64 KiB it never wrote, so those bytes
# are whatever the disk held there: the tail of the link's own PDB globals, then
# part of an LH3DLib debug build's LH3DTech.obj. No compiler produced any of it,
# so the split's copy is linked as it is and the report leaves it out.
config.linker_padding_units = {"LHDialog": ["LHDialog/link/incremental_padding"]}
# 1.00 was linked with /OPT:REF. Some of the CRT objects it links carry
# unreferenced COMDATs that still name kernel32 imports the shipped exe never
# uses (mlock's _lockerr_exit -> FatalAppExitA, winsig's signal ->
# SetConsoleCtrlHandler, tidtable -> GetCurrentThread/TlsFree). link.exe
# satisfied those from kernel32.lib and then discarded both the COMDAT and the
# import. Our link has no import libraries (imports come from the split
# .idata), so alias each dead reference onto an import the exe does have;
# nothing live references the alias, so the image is unchanged.
if config.version == "BW1W100":
    for _dead_import in [
        "__imp__FatalAppExitA@8",
        "__imp__SetConsoleCtrlHandler@8",
        "__imp__GetCurrentThread@0",
        "__imp__TlsFree@4",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_import}=__imp__ExitProcess@4")
    # Same for functions /OPT:REF dropped the only users of: GJProperty's
    # Persistent::SetUniqueName and PersistenceStreamer writers: 1.00 has no
    # PSysFileData::SaveToFile, so they were dropped too, and with them the only
    # users of PersistentOwner::IsNameUsed and typeid's ___RTtypeid. Nothing
    # calls VillagerHome's Villager::ShallIWaitForDinner either, and it is the
    # only caller of Villager::HousewifeAskForMeal. Villager's
    # SetGotoWorshipSpeed and CheckRequestGoHome have no callers in 1.00, so
    # they were dropped too, with the only users of WorshipSite's
    # GetWorshipSpeed and AddVillagerRequestingToGoHome. Nothing calls
    # LH3DAnim::CreateCachedFile, the only user of LHFile::WriteSegment. Nothing
    # calls RandomBuildingPlacement's functions in 1.00, the only users of
    # RandomBuildingPlacementDefence's Create and ProcessAll. VillagerShepherd's
    # Villager::FindClosestFlockAnimal has no callers either, and it is the only
    # caller of Flock::FindClosestFlock. Villager::UnemployedJobs and
    # Villager::GetPFootball were also dropped, along with their calls to
    # Town::CalculateDesiredNumberOfBuildings and Town::GetPlaytime.
    for _dead_function in [
        "?IsNameUsed@PersistentOwner@@QAEHPBD@Z",
        "___RTtypeid",
        "?HousewifeAskForMeal@Villager@@QAEHXZ",
        "?GetWorshipSpeed@WorshipSite@@QAEMXZ",
        "?AddVillagerRequestingToGoHome@WorshipSite@@QAEXPAVVillager@@@Z",
        "?WriteSegment@LHFile@@QAEIPAULHSegment@@@Z",
        "?Create@RandomBuildingPlacementDefence@@SAXPAVTown@@M@Z",
        "?ProcessAll@RandomBuildingPlacementDefence@@SAXXZ",
        "?FindClosestFlock@Flock@@SAPAV1@ABUMapCoords@@M@Z",
        "?CalculateDesiredNumberOfBuildings@Town@@QAEIXZ",
        "?GetPlaytime@Town@@QAEPAVPlaytimeElement@@W4PLAYTIME_INFO@@@Z",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # MapCoords's GetCollideStep, GetGlobalCollideStep, AddAngleBigDistance and
    # climate searches have no callers in 1.00, so /OPT:REF dropped them with the
    # only users of these GUtils and GMap helpers.
    for _dead_function in [
        "?GetCollideStep@GMap@@SAJXZ",
        "?GetXByAngleBigDistance@GUtils@@SAJGJ@Z",
        "?GetZByAngleBigDistance@GUtils@@SAJGJ@Z",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # Temple's GetChallengePosition has no callers either, and it is the only caller of
    # ChallengeRoom's.
    config.base_ldflags.append("/alternatename:?GetChallengePosition@ChallengeRoom@@QAE?AULHPoint@@K@Z=_abort")
    # GameSpy's chatChangeNick, chatEnumChannels, chatGetChannelTopic, chatGetChannelMode,
    # chatGetUserMode and chatSetQuietMode have no callers in 1.00, so /OPT:REF dropped them
    # with the chatHandlers.c filters only they add, nonport.c's SetSockBlocking with the only
    # call to ioctlsocket, and peerGetPlayersCrossPing with peerPing.c's piGetXping.
    for _dead_function in [
        "_ciAddNICKFilter",
        "_ciAddLISTFilter",
        "_ciAddTOPICFilter",
        "_ciAddCMODEFilter",
        "_ciAddUMODEFilter",
        "_ciAddUNQUIETFilter",
        "_ioctlsocket@12",
        "_piGetXping",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # libcpmt's locale.obj: _Locimp::_Makeloc and codecvt<char>'s constructor have no callers in
    # 1.00, so /OPT:REF dropped them with what only they call: xlocale.obj's _Makexloc and
    # _Getcvt, and of wlocale.obj all but two basic_string<wchar_t> members and its facet ids,
    # so what that object calls in xstrcoll.obj and xwctomb.obj went with them.
    for _dead_function in [
        "__Getcoll",
        "__Wcrtomb",
        "_wctob",
        "__Getcvt",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # LHStringOps<wchar_t>'s strchr, strrchr, strpbrk and strspn have no callers in 1.00;
    # /OPT:REF dropped them with the CRT functions only they call.
    for _dead_function in ["_wcschr", "_wcspbrk", "_wcsrchr", "_wcsspn"]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # /OPT:REF dropped LHInetWeather::CheckInternetConnection and its calls to printf.
    config.base_ldflags.append("/alternatename:_printf=_abort")
    # GAudio's MusicSwitch, Shutdown and bank SampleSet3DPosition wrappers have
    # no callers in 1.00; /OPT:REF dropped them and their LHAudio imports.
    for _dead_import in [
        "__imp_?LHMusicSwitch@LH_AudioSystem@@QAEXK@Z",
        "__imp_?Shutdown@LH_AudioSystem@@QAEXXZ",
        "__imp_?LHSampleSet3DPosition@LH_AudioSystem@@QAEPAULH_SampleInfo@@PAVLH_AudioBank@@KKMMMH@Z",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_import}=__imp__ExitProcess@4")
    # GInterface's ChangeImmersionBaseParams and ChangeImmersionStrength have no callers in
    # 1.00; /OPT:REF dropped them and the IFC import only they call.
    config.base_ldflags.append(
        "/alternatename:__imp_?ChangeBaseParamsPolar@CImmEffect@@QAEHJKPAUFEELIT_ENVELOPE@@KKKKK@Z=__imp__ExitProcess@4"
    )
    # LHVideoPlayer::InitAudio has no callers in 1.00; /OPT:REF dropped it and the Bink
    # and LHAudio imports only it calls.
    for _dead_import in [
        "__imp__BinkSetSoundSystem@8",
        "__imp__BinkOpenDirectSound@4",
        "__imp_?LHWaveGetQMixerDirectSoundObject@LH_AudioSystem@@QAEPAXXZ",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_import}=__imp__ExitProcess@4")
    # UniverseRoom's destructor has no callers in 1.00; /OPT:REF dropped it and
    # PictureRoomBase's, which only it calls.
    config.base_ldflags.append("/alternatename:??1PictureRoomBase@@QAE@XZ=_abort")
    # Debug's GDebug::GetObjectTypeDebugString has no callers in 1.00; /OPT:REF dropped it
    # and Villager::DebugText, which only it calls.
    config.base_ldflags.append("/alternatename:?DebugText@Villager@@QAEXH@Z=_abort")
    # Serialise's ChooseSavedGame has no callers in 1.00; /OPT:REF dropped it and the
    # comdlg32 import thunks only it calls.
    for _dead_function in ["_GetSaveFileNameA@4", "_GetOpenFileNameA@4"]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # Utils's GUtils::DrawTextBox has no callers in 1.00; /OPT:REF dropped it and the
    # LHDraw member that only it calls.
    config.base_ldflags.append(
        "/alternatename:?EmbossedBox16@LHDraw@@QAE?AW4LH_RETURN@@JJJJVLHPixel16@@0EEK@Z=_abort"
    )
    # LHText's LHText::Draw has no callers in 1.00; /OPT:REF dropped it with
    # LHText::DrawActualTextSprites and the LHDraw members only that calls.
    for _dead_function in [
        "?OneColorSprite16@LHDraw@@QAE?AW4LH_RETURN@@JJPAULHSprite@@VLHPixel16@@K@Z",
        "?OneColorSprite24@LHDraw@@QAE?AW4LH_RETURN@@JJPAULHSprite@@ULHColor@@K@Z",
        "?Sprite16@LHDraw@@QAEHJJPAULHSprite@@@Z",
        "?Sprite24@LHDraw@@QAEHJJPAULHSprite@@@Z",
        "?HVLine16@LHDraw@@QAE?AW4LH_RETURN@@JJJJVLHPixel16@@K@Z",
        "?HVLine24@LHDraw@@QAE?AW4LH_RETURN@@JJJJULHColor@@K@Z",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # camerahelp's CameraHelp::DrawStats has no callers in 1.00; /OPT:REF dropped it and
    # CameraHelpAccumulator::Draw, with the LHDraw boxes only that draws.
    for _dead_function in [
        "?Box16@LHDraw@@QAE?AW4LH_RETURN@@JJJJVLHPixel16@@K@Z",
        "?Box24@LHDraw@@QAE?AW4LH_RETURN@@JJJJULHColor@@K@Z",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # HelpProfile's HelpProfile::Draw has no callers in any version; in 1.00 /OPT:REF
    # dropped it with the camerahelp members only it calls.
    for _dead_function in [
        "?DrawStats@CameraHelp@@SAXHH@Z",
        "?GetRowHeight@CameraHelpAccumulator@@QAEHXZ",
        "?Draw@CameraHelpAccumulator@@QAEXPADHH@Z",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # HelpEditor's constructor, Process and GetPDM have no callers in 1.00; /OPT:REF
    # dropped them with the PDMStrip members and LHEditBox overload only they call.
    for _dead_function in [
        "??0PDMStrip@@QAE@E@Z",
        "?AddPDM@PDMStrip@@QAEPAVEditorIconPDM@@PADHK@Z",
        "?FindPDM@PDMStrip@@QAEPAVEditorIconPDM@@PAD@Z",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    config.base_ldflags.append(
        "/alternatename:__imp_?LHEditBox@@YAHPBD00HPAD@Z=__imp__ExitProcess@4"
    )
    # Network's UpdateLANPlayerList has no callers in any version; /OPT:REF dropped
    # it and its LHLobby::GetLANPlayers import.
    config.base_ldflags.append(
        "/alternatename:__imp_?GetLANPlayers@LHLobby@@SAPAV?$LHLinkedList@PAVLHPlayer@@@@PAVLHLocalLobbyInfo@@@Z"
        "=__imp__ExitProcess@4"
    )
    # Camera's GCamera::SetFocus and SetHeadingAndPitch have no callers in 1.00;
    # /OPT:REF dropped them and the CameraModeNew3 members only they call.
    for _dead_function in [
        "?SetFocus@CameraModeNew3@@QAEXABULHPoint@@@Z",
        "?SetHeadingAndPitch@CameraModeNew3@@QAEXMM@Z",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # Nothing creates a CameraModeFlyAndClick in 1.00; /OPT:REF dropped its functions and the
    # CameraModeNew3 constructor only its Update calls.
    config.base_ldflags.append("/alternatename:??0CameraModeNew3@@QAE@PAVGCamera@@ABULHPoint@@M@Z=_abort")
    # Nothing creates CameraEditor's GCameraEditor in 1.00; /OPT:REF dropped the editor
    # and, with its InfoTrack::Rebuild, the LH3DWay members only that calls.
    for _dead_function in [
        "?Create@LH3DWay@@SAPAV1@J@Z",
        "?SetPointIndexed@LH3DWay@@QAEXJPAULHPoint@@@Z",
        "?FinishSetup@LH3DWay@@QAEXXZ",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # LHSystem's LHSnapshotMemoryUsage and LHEndMemorySnap have no callers in
    # any version; 1.00's /OPT:REF dropped them and LHGetCurrentMemoryUsage, the
    # only user of _getpid and OpenProcess.
    config.base_ldflags.append("/alternatename:__getpid=_abort")
    config.base_ldflags.append("/alternatename:__imp__OpenProcess@12=__imp__ExitProcess@4")
    # LHSprite's sprite-bank draw functions have no callers in 1.00; /OPT:REF dropped
    # them and the LHDraw blitters only they call.
    for _dead_function in [
        "?ScaledSprite16@LHDraw@@QAE?AW4LH_RETURN@@JJKKPAULHSprite@@K@Z",
        "?ScaledSprite24@LHDraw@@QAE?AW4LH_RETURN@@JJKKPAULHSprite@@K@Z",
        "?ScaledSprite24To16@LHDraw@@QAE?AW4LH_RETURN@@JJKKPAULHSprite@@K@Z",
        "?Sprite24To16@LHDraw@@QAE?AW4LH_RETURN@@JJPAULHSprite@@KPAVLHPixel16@@K@Z",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # Footpath's GFootpath::GenerateRoutesFrom has no callers left in 1.00; /OPT:REF dropped it
    # and the Town members that only it calls.
    for _dead_function in [
        "?CreateAllPlannedNoFixedCheck@Town@@QAEXXZ",
        "?ConvertUnstartedAbodesToPlanned@Town@@QAEXXZ",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    # GSLobbybox's GSLobbyBox::StartSession has no callers in 1.00; /OPT:REF dropped it and
    # its LHNetEvent::CreateFromPacket import.
    config.base_ldflags.append(
        "/alternatename:__imp_?CreateFromPacket@LHNetEvent@@SAPAV1@PAVLHPacket@@@Z=__imp__ExitProcess@4"
    )
    # Nothing creates a PlayerMessage in 1.00; /OPT:REF dropped its functions and the LHDLL and
    # LHNetEvent members only they call.
    for _dead_function in [
        "?Read@LHDLL@@QAEPAVLHNetEvent@@K@Z",
        "?LookIn@LHDLL@@QAE?AW4LH_RETURN@@XZ",
        "?Write@LHDLL@@QAE?AW4LH_RETURN@@PAVLHNetEvent@@@Z",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_function}=_abort")
    for _dead_import in [
        "__imp_?VCreate@LHNetEvent@@SAPAV1@JPAULHNetMessageFormatDescriptor@@ZZ",
        "__imp_?VDecode@LHNetEvent@@QAA?AW4LH_RETURN@@JPAULHNetMessageFormatDescriptor@@ZZ",
    ]:
        config.base_ldflags.append(f"/alternatename:{_dead_import}=__imp__ExitProcess@4")
    # Only ieeemisc.obj's _isnan and _fpclass are called in 1.00; /OPT:REF dropped
    # its _scalb, the only user of ldexp, which the link does not take.
    config.base_ldflags.append("/alternatename:_ldexp=_abort")
# LHLogR.dll's project links without /DEBUG: unlike LHAudio (but for Creature
# Isle's, below), LHMultiplayer, LHDialog (and runblack from 1.10 on) it has no
# debug directory in any version. Without /DEBUG, link.exe (6.0 and VS.NET 2002's
# 7.0 alike) defaults to /OPT:REF and /OPT:ICF: only the functions of its libcmt
# objects something references are in the image, and identical ones with the
# same COMDAT checksum share one copy (trnsctrl.obj's _CallMemberFunction1 is
# _CallMemberFunction0). lld-link would also move string literals to the end of
# .rdata to merge their tails. As in runblack 1.00, what only the dropped
# functions reference is aliased onto something the DLL has; lld-link resolves
# symbols before it discards dead code.
_lhlog_dead_imports = {
    # mlock.obj's _lockerr_exit, tidtable.obj's ___threadhandle, winsig.obj's signal
    "BW1W100": ["__imp__FatalAppExitA@8", "__imp__GetCurrentThread@0", "__imp__SetConsoleCtrlHandler@8"],
    # mlock.obj's _lockerr_exit, winsig.obj's signal, and strftime.obj's
    # _Strftime (it is linked for its data)
    "BW1W120": ["__imp__FatalAppExitA@8", "__imp__SetConsoleCtrlHandler@8",
                "__imp__GetDateFormatA@24", "__imp__GetTimeFormatA@24"],
}
_lhlog_dead_functions = {
    # tzset, which strftime.obj's _Strftime calls: tzset.obj is not linked
    "BW1W100": ["___tzset"],
    # the same tzset; the dropped setlocale and ___lc_category of setlocal.obj
    # and __init_time of inittime.obj call into getqloc, inithelp, initctyp,
    # initcoll and nlsdata3, which are not linked
    "BW1W120": ["___tzset", "___ctype1", "___get_qualified_locale", "___getlocaleinfo", "___init_collate", "___init_ctype", "___lc_id"],
}
_lhlog_version = {"BW1W110": "BW1W100", "BW1WCI": "BW1W100", "BW1W130": "BW1W120"}.get(config.version, config.version)
config.module_ldflags = {
    "LHLog": [
        "/OPT:REF",
        "/OPT:ICF",
        "/OPT:NOLLDTAILMERGE",
        # dtk's padding between the DLL's own data (VS.NET 2002 aligned strings
        # to 8) and before its import thunk: COMDATs nothing references
        "/includeglob:gap_*",
        "/includeglob:pad_*",
        *(f"/alternatename:{_name}=__imp__ExitProcess@4" for _name in _lhlog_dead_imports[_lhlog_version]),
        *(f"/alternatename:{_name}=_abort" for _name in _lhlog_dead_functions[_lhlog_version]),
    ],
}
# Creature Isle's LHaudiodllR.dll has no debug directory either (1.00 to 1.30's
# has one): it was linked without /DEBUG, so with /OPT:REF and /OPT:ICF too. The
# functions ICF merged are aliases in its symbols.txt, which the fold resolves for
# the recompiled units; lld-link's /OPT:ICF, which like link.exe's compares COMDAT
# checksums, merges the libcmt objects' (trnsctrl.obj's _CallMemberFunction1).
# /OPT:REF collects what a recompiled unit holds beyond the image (Midi's unused
# vector constructor iterator, Debug's LHDebugGetQMixerErrorText), the split's
# own function sections being plain (function_comdat in config.yml). The fold
# drops the units' /EXPORT directives, which were link.exe's roots, so the DLL's
# exports stand in for them.
def pe_export_names(path):
    import pefile

    pe = pefile.PE(path, fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
    return [e.name.decode() for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name]


# The same holds for LHLogR.dll's recompiled units, whose exports are all C++.
_lhlog_dll = Path("orig") / config.version / ("lhlogr.dll" if config.version == "BW1W100" else "LHLogR.dll")
config.module_ldflags["LHLog"] += [
    f"/include:{_name}" for _name in (pe_export_names(_lhlog_dll) if _lhlog_dll.exists() else []) if _name.startswith("?")
]

if config.version == "BW1WCI":
    _lhaudio_dll = Path("orig") / config.version / "LHaudiodllR.dll"
    config.module_ldflags["LHAudio"] = [
        "/OPT:REF",
        # link.exe's folds are reproduced on the recompiled units (see icf_links); lld-link's own
        # ICF would fold identical functions link.exe kept apart, such as LHAudioDebug.cpp's empty
        # initializer and LHAudioMusic.cpp's empty PlayOptions destructors
        "/OPT:NOICF",
        "/OPT:NOLLDTAILMERGE",
        "/includeglob:gap_*",
        "/includeglob:pad_*",
        # the C++ exports; the C ones are data, which /OPT:REF keeps anyway
        *(f"/include:{_name}" for _name in (pe_export_names(_lhaudio_dll) if _lhaudio_dll.exists() else []) if _name.startswith("?")),
        # what only the libcmt functions the link dropped reference (see
        # _lhlog_dead_imports): thread.obj's _beginthreadex, tidtable.obj's
        # ___threadhandle, mlock.obj's _lockerr_exit, winsig.obj's signal,
        # winxfltr.obj's _XcptFilter, a_loc.obj's and w_loc.obj's
        # ___crtGetLocaleInfo, ieeemisc.obj's _scalb, whose ldexp is not
        # linked, and getqloc.obj's ___get_qualified_locale and the locale
        # enumeration it calls, whose _itoa is not linked; LHFile's AllocSegDataMem, the only user of LHLog's
        # LH_LOG_NO_MEMORY_TEXT, which the DLL does not import; and LHOSFile's
        # directory, rename, delete and LHLoadData functions (it was built with
        # /Gy), which zlib's uncompress, not linked, and the file functions below
        # only serve; zlib's adler32 and inflate_codes* (adler32.c and infcodes.c keep
        # nothing in the image), which only the dropped code of inflate.c and infblock.c calls;
        # and initcoll.obj's ___init_collate, which only setlocal.obj's dropped ___lc_category names
        *(f"/alternatename:{_name}=__imp__ExitProcess@4" for _name in (
            "__imp__CreateThread@24", "__imp__ResumeThread@4", "__imp__GetCurrentThread@0",
            "__imp__FatalAppExitA@8", "__imp__SetConsoleCtrlHandler@8", "__imp__UnhandledExceptionFilter@4",
            "__imp__GetLocaleInfoA@16", "__imp__GetLocaleInfoW@16", "__imp_?LH_LOG_NO_MEMORY_TEXT@@3PADA",
            "__imp__FindFirstFileA@8", "__imp__FindNextFileA@8", "__imp__FindClose@4", "__imp__MoveFileA@8",
            "__imp__DeleteFileA@4", "__imp__CoFileTimeToDosDateTime@12", "__imp__IsValidLocale@8",
            "__imp__IsValidCodePage@4", "__imp__EnumSystemLocalesA@8", "__imp__GetUserDefaultLCID@0")),
        *(f"/alternatename:{_name}=_abort" for _name in (
            "_ldexp", "_uncompress", "__itoa", "_adler32", "_inflate_codes", "_inflate_codes_free", "_inflate_codes_new",
            "___init_collate")),
    ]
# The links whose image link.exe built with /OPT:ICF: LHLog's in every version,
# runblack 1.00's (built with /Gy, below) and Creature Isle's LHAudio. Every other
# link resolves its shared COMDATs first-wins, as lld-link does, so its recompiled
# units link as compiled.
config.icf_links = ["LHLog"]
# Built with /Gy, LHVersion.cpp's static LHLogDebugBreak is a COMDAT too: the fold kept
# LogUtils.cpp's, the later of the two.
config.icf_static_folds["LHLog"] = ["?LHLogDebugBreak@@YAXXZ"]
if config.version == "BW1W100":
    config.icf_links.append("runblack")
    # CRT statics identical in two objects, folded onto the copy the image kept: a_map.obj's
    # _strncnt (a_cmp.obj has one), woutput.obj's _get_int_arg and _get_int64_arg (output.obj),
    # initmon.obj's _fix_grouping (initnum.obj), and ehvecdtr.obj's ArrayUnwindFilter, which
    # frame.obj's FrameUnwindFilter matches. GameSpy's nonport.c keeps static copies of
    # peerRand.c's Util_RandInt, longrand and nextlongrand, which the image kept for both,
    # peerPing.c's buffer free was folded onto chatSocket.c's static ciBufferFree, and
    # peerOperations.c's piGetBasicUserInfoCallback onto peerGlobalCallbacks.c's.
    # DialogBoxOptions's IDBack was folded onto GameStatsFrontEnd's OnClickBackToGame.
    config.icf_static_folds["runblack"] = [
        "_strncnt",
        "_get_int_arg",
        "_get_int64_arg",
        "_fix_grouping",
        "?FrameUnwindFilter@@YAHPAU_EXCEPTION_POINTERS@@@Z",
        "_Util_RandInt",
        "_ciBufferFree",
        "_piGetBasicUserInfoCallback",
        "?OnClickBackToGame@@YAXPAUSetupBox@@PAUSetupControl@@@Z",
    ]
    # The other way round in LHLogR.dll: ehvecdtr.obj's ArrayUnwindFilter folded onto frame.obj's.
    config.icf_static_folds["LHLog"].append("?ArrayUnwindFilter@@YAHPAU_EXCEPTION_POINTERS@@@Z")
if config.version == "BW1WCI":
    config.icf_links.append("LHAudio")
    # Built with /Gy, the LHFile and LHAudio units' static LHLogDebugBreak copies are COMDATs:
    # the fold kept LHOSFile's, which every other unit calls.
    # The same fold kept a_cmp.obj's _strncnt, the later of its and a_map.obj's.
    config.icf_static_folds["LHAudio"] = ["?LHLogDebugBreak@@YAXXZ", "_strncnt"]
config.reconfig_deps = []

# Post-link patch: applies version-specific binary fixups after linking,
# producing the final exe that is checked against build.sha1.
_out = config.out_path().as_posix()
_linked = f"{_out}/runblack-linked.exe"
_patched = f"{_out}/runblack.exe"
_modules = ["LHAudio", "LHLog", "LHMultiplayer", "LHDialog"]
_module_linked = [f"{_out}/{m}-linked.dll" for m in _modules]
_module_patched = [f"{_out}/{m}.dll" for m in _modules]
# Pre-split normalization: strip SafeDisc/decryptor vandalism from the source
# exe so dtk/lld see pristine linker output (see docs/transformations.md).
_decrypted = f"orig/{config.version}/" + {"BW1WCI": "CreatureIsle-decrypted.exe"}.get(config.version, "runblack-decrypted.exe")
_preprocessed = f"{_out}/runblack-preprocessed.exe"
config.custom_build_rules = [
    {
        "name": "predtk",
        "command": f"$python tools/pre_dtk_patch.py $in $out",
        "description": "PREDTK $out",
    },
    {
        "name": "postpatch",
        "command": f"$python tools/post_link_patch.py --version {config.version} $in $out",
        "description": "PATCH $out",
    },
    {
        "name": "copy",
        "command": "$python -c \"import shutil, sys; shutil.copyfile(sys.argv[1], sys.argv[2])\" $in $out",
        "description": "COPY $out",
    },
    {
        "name": "patch_headers",
        "command": f"$python tools/patch_compiler_headers.py $in/include -o $out",
        "description": "PATCH $in",
    },
]
# post_link_patch.py reads every version's padding table (config/<version>/padding.txt).
_padding_tables = sorted(p.as_posix() for p in Path("config").glob("*/padding.txt"))
_msvc_dir = f"{(config.compilers_path or Path('build/compilers')).as_posix()}/{config.linker_version}"
_patch_stamp = f"{_out}/patched_compiler_headers"
config.custom_build_steps = {
    "pre-split": [
        {
            "outputs": _preprocessed,
            "rule": "predtk",
            "inputs": _decrypted,
            "implicit": ["tools/pre_dtk_patch.py"],
        },
    ],
    "pre-compile": [
        {
            "outputs": _patch_stamp,
            "rule": "patch_headers",
            "inputs": _msvc_dir,
            "implicit": ["tools/patch_compiler_headers.py"],
        },
        # IJG's install.doc: "copy jconfig.vc jconfig.h" for Visual C++. The copy goes
        # into the build include directory so src/jpeg stays the unmodified release.
        {
            "outputs": f"{_out}/include/jconfig.h",
            "rule": "copy",
            "inputs": "src/jpeg/jconfig.vc",
        },
    ],
    "post-link": [
        {
            "outputs": _patched,
            "rule": "postpatch",
            "inputs": _linked,
            "implicit": ["tools/post_link_patch.py", *_padding_tables, *_module_linked],
            "implicit_outputs": _module_patched,
        },
    ],
}
icc_version = "ICC/5.0.1"
# LH3DP3.cpp is built with Intel C++ 5.0.1, repackaged at
# github.com/bwrsandman/icc5.0.1.010525Z and fetched like the MSVC compilers.
config.extra_compilers = {icc_version: ("icc", "main")}
# LHLogR.dll was rebuilt for 1.20 with Visual Studio .NET 2002: its Rich header
# lists 18 C++ objects from cl 13.00.9466 (Utc13_CPP), where 1.00 and 1.10 used
# VC6 SP4 (Utc12_CPP 8799) like the rest of the game. 1.30 ships the same DLL,
# Creature Isle the 1.10 one.
msvc70_version = "MSVC/7.0"
lhlog_compiler_version = msvc70_version if config.version in ("BW1W120", "BW1W130") else config.linker_version
if lhlog_compiler_version == msvc70_version:
    config.extra_compilers[msvc70_version] = ("compilers_msvc70", "release")
# The released Lionhead headers (Libs\LHALL\RELEASED\Headers): the game and the other libraries
# included a library's headers from there, as that library had last released them. LH3DLib's own
# units were built in its development directory and saw its development headers instead
# (lh3dlib_includes). Headers not in the released directory, LHPoint.h and LHMatrix.h among them, come
# from the development directory, which comes after the released one.
released_headers_directory = "src/LHALL/Released/Headers"
lh3dlib_development_directory = "src/Lionhead/LH3DLib/development"
includes_project = [
    "/I", "include",
    "/I", "orig/directx7.0/include",
    "/I", "src",
    f"/I", f"{_out}/include",
    "/I", released_headers_directory,
    "/I", lh3dlib_development_directory,
]


# `flags` with LH3DLib's development headers in place of the released ones.
def lh3dlib_includes(flags):
    flags = [flag for i, flag in enumerate(flags) if lh3dlib_development_directory not in flags[i : i + 2]]
    return [lh3dlib_development_directory if flag == released_headers_directory else flag for flag in flags]


cflags_base = [
    "/nologo",
    "/W0",
    "/O2",
    "/Og",
    "/Ob1",
    "/MT",
    "/GR",
    *includes_project,
    f"/I", f"build/compilers/{config.linker_version}/include",
    f"/DBUILD_VERSION={version_num}",
    f"/DVERSION_{config.version}",
]
# NDEBUG unconditionally, including under --debug: it keeps assert() disabled,
# and its counterpart DEBUG=1 compiles different code (zlib's Assert/Trace,
# plus two extra deflate_state fields), shifting every address after src/zlib.
# --debug adds debug *info* to the same bytes, so it only toggles /Zi vs /Zd.
cflags_base.append("/DNDEBUG=1")
# The original BW1W120 build has a debug directory in the PE header but it's stripped.
# We can therefore unconditionally add /Zi to the build.
cflags_base.append("/Zi")

# ICC 5.0 for LH3DP3.cpp, from its .drectve banner. Dropped from the original line:
# -nologo (the rule adds it), -Fa/-Fo/-Fd (the rule supplies /Fo), and
# -Qlocation,link,<VC98 path> which cannot resolve here. Also dropped -FAcs and
# -FD: both are output-only and run after codegen, but -FAcs litters the repo
# root with .cod listings and -FD makes icl shell out to MSVC cl, which cannot
# parse ICC intrinsics or cpu_dispatch and emits pages of bogus errors.
cflags_icc = [
    "/Qvc6",
    "/G6", "/G7", "/QxiW",
    "/MT", "/W3", "/GX",
    "/O2", "/Ob1",
    *includes_project,
    # AMaths.h, the header of Intel's Approximate Math Library linked from amaths.lib.
    "/I", "orig/libs/amaths-2.0",
    "/I", f"build/compilers/{config.linker_version}/include",
    "/I", f"build/compilers/{icc_version}/include",
    "/DNDEBUG", "/D_LH_LIB_RELEASE", "/DWIN32", "/D_WINDOWS",
    "/D_LH_3D_LIB_", "/D_GOLD", "/D_GOLD_", "/D_USE_INTEL_COMPILER",
    f"/DBUILD_VERSION={version_num}",
    f"/DVERSION_{config.version}",
    # The original compiler (5.0 Build 001120) has no post-pass scheduler: with
    # 5.0.1's enabled, every function's instructions are reordered and its
    # register assignment follows.
    "/Qoption,c,-mP3OPT_pcg_post_sched=0",
]
cflags_icc = lh3dlib_includes(cflags_icc)

# The game code (Black/) was compiled for Pentium Pro (/G6); the static
# libraries other than LH3DLib (LHLib, zlib, ...) were not. Black/ objects are
# declared with GameCodeObject (below), which compiles them with these flags.
# Lionhead's Gold configuration, as LH3DP3's command line shows for LH3DLib: the log and assert
# macros of LHLogMacros.h (included by the released LHFile.h) compile to their Gold forms.
cflags_gold = ["/D_GOLD", "/D_GOLD_"]
cflags_runblack = [*cflags_base, *cflags_gold]
cflags_gamecode = [*cflags_runblack, "/G6"]
# LHLib and slim came from VC6 SP4's compiler (Utc12_CPP 8799) in every version but 1.30: 1.20's Rich
# header lists 30 C++ objects of it, 1.30's, whose LHLib and slim are rebuilt with SP5, the other 7
# (LHDLL, LHFile, LHJpeg). LHHeap2 needs it: SP5's <xtree> takes a _Lockit in _Tree::erase, and
# HeapWithPools::PoolMap's copy of that function has none except in 1.30.
lhlib_compiler_version = config.linker_version if config.version == "BW1W130" else "MSVC/6.4"
if lhlib_compiler_version != config.linker_version:
    config.extra_compilers[lhlib_compiler_version] = ("compilers_msvc", "6.4")
cflags_lhlib = [f.replace(config.linker_version, lhlib_compiler_version) for f in cflags_runblack]
# LH3DLib was also compiled for Pentium Pro, like LH3DP3.cpp's ICC banner says:
# without /G6, LH3DMath::GetYAngle and the LH3DObjectCollide functions schedule
# their integer instructions differently around the x87 code.
cflags_lh3dlib = lh3dlib_includes([*cflags_runblack, "/G6"])
# 1.00 was built with function-level linking: every function is its own COMDAT,
# so the link folds identical bodies (/OPT:ICF) and drops unreferenced ones
# (/OPT:REF, lld's default without /debug).
if config.version == "BW1W100":
    cflags_gamecode.append("/Gy")
# The route planner units are built like LH3DLib's, with /G6 and its precompiled header, but 1.00
# links them with function-level linking as well: their unreferenced functions are dropped.
cflags_route_planner = ["/Gy"] if config.version == "BW1W100" else []
# So is LH3DAnimation: 1.00 drops its unreferenced functions and folds its Release and
# SetListPtrFrame onto identical functions of other units.
cflags_lh3d_animation = ["/GX", "/Gy"] if config.version == "BW1W100" else ["/GX"]
# LHDLL was built without RTTI: its vftable has no locator in front. 1.00 drops its unreferenced
# Read, Write and LookIn, and folds ResetAPI, GetAPI and Valid. It is not Gold (runblack keeps its
# asserts), and its asserts call LHLog's older LHAssertStatement, without a priority.
cflags_lhdll = [*cflags_base, "/GX", "/GR-", "/DTARGET_LHDLL"]
if config.version == "BW1W100":
    cflags_lhdll.append("/Gy")

cflags_lhdialog = [
    "/nologo",
    "/MDd",
    "/W0",
    "/GX",
    "/ZI",
    "/Od",
    "/GZ",
    "/I", f"build/compilers/{config.linker_version}/include",
    "/I", f"build/compilers/{config.linker_version}/mfc/include",
    "/DWIN32",
    "/D_DEBUG",
    "/D_WINDOWS",
    "/D_WINDLL",
    "/D_AFXDLL",
    "/D_MBCS",
    "/D_USRDLL",
    "/DLH_DIALOG_EXPORTS",
]

# Optional numeric ID for decomp.me preset. A preset dictates the compiler.
config.scratch_preset_id = 208 if config.compilers_tag == "6.5" else None


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Splits are now fully contiguous and partial matches are disabled, choose either NonMatching or Matching for all versions
def MatchingFor(*versions):
    sys.exit(
        f"MatchingFor{versions}: splits are now fully contiguous and partial matches are disabled, "
        "choose either NonMatching or Matching for all versions"
    )


# An object linked verbatim from a downloaded static library (e.g. LIBCMT.LIB).
# `archive` is the library id (see config.libcmt_tag); `member` is the path of
# the object inside the archive. The unit name is derived as lib/<archive>/<obj>,
# prefixed with the module name for objects linked into a module DLL (unit names
# are unique project-wide, and the DLLs link many of the same CRT objects).
def LibObject(completed, archive, member, module=None, **options):
    name = "lib/" + archive + "/" + member.replace("\\", "/").rsplit("/", 1)[-1]
    if module is not None:
        name = module + "/" + name
    return Object(completed, name, lib_archive=archive, lib_member=member, **options)


# LHMultiplayerR.dll's own C++ was built with C++ exception handling (it carries
# EH funclets and FuncInfo tables) but without RTTI (no type descriptors at all)
# and without /G6 (LHSerial only matches without it). Lionhead libraries were
# built with a _LH_<NAME>_LIB_ define (LH3DLib passes -D _LH_3D_LIB_, see
# LH3DP3.cpp below); the multiplayer headers use it to hide DLL-only members
# from the game, whose _$E numbering and RTTI order show it never saw them.
cflags_multiplayer = [*(f for f in cflags_base if f != "/GR"), "/GX", "/D_LH_MULTIPLAYER_LIB_"]


def MultiplayerObject(completed, name, pch=True, **options):
    return Object(completed, name, cflags=cflags_multiplayer, pch=lhmultiplayer_pch if pch else None, **options)


# LHaudiodllR.dll is the same file in 1.00, 1.10, 1.20 and 1.30: its Rich header lists 19
# C++ objects from VC6 SP4's compiler (Utc12_CPP 8799), so every version builds it with 6.4.
# Its own C++ uses exception handling (EH funclets in LHAudioAtmos, LHAudioBank,
# LHAudioSample and LHAudioSystem) and has no RTTI.
lhaudio_compiler_version = "MSVC/6.4"
if lhaudio_compiler_version != config.linker_version:
    config.extra_compilers[lhaudio_compiler_version] = ("compilers_msvc", "6.4")
cflags_lhaudio = [
    *(f.replace(config.linker_version, lhaudio_compiler_version) for f in cflags_base if f != "/GR"),
    "/GX",
    # Qmixer.h, the header of QSound's QMixer 5.00 SDK whose QMixer.dll it imports.
    "/I", "orig/libs/qmixer-5.00",
    "/DLH_AUDIO_EXPORTS",
]


def AudioObject(completed, name, pch=True, **options):
    return Object(completed, name, cflags=cflags_lhaudio, pch=lhaudio_pch if pch else None, **options)


# The LHFile library objects runblack links: Lionhead's Gold configuration, with the exception
# handling and defines LH3DP3's command line shows. Like LHDLL it was built without RTTI: the
# LHOSFile vftable has no locator in front. 1.00's was built with /Gy too, like LHDLL's: its
# link dropped the unreferenced LHOSFile::Position.
cflags_lhfile_gold = ["/GX", "/GR-", "/D_GOLD", "/D_GOLD_", "/DTARGET_LHFILE"]
if config.version == "BW1W100":
    cflags_lhfile_gold.append("/Gy")

# The LHFile library objects LHaudiodllR.dll links.
cflags_lhfile_audio = [*(f for f in cflags_lhaudio if f != "/DLH_AUDIO_EXPORTS"), "/DTARGET_LHFILE"]
# Creature Isle's was built with /Gy: the DLL's /OPT:REF link dropped every LHOSFile function
# nothing calls (Position, Seek, Write, the directory functions, LHLoadData and LHSaveData).
if config.version == "BW1WCI":
    cflags_lhfile_audio.append("/Gy")

# The zlib 1.1.3 objects it links for LHFile's compressed segments: the inflate side only.
# The DLL is the same file in every version, so src/zlib's 1.00 executable cuts stay out.
cflags_zlib_audio = [
    *(f.replace(config.linker_version, lhaudio_compiler_version) for f in cflags_base if f != "/GR"),
    "/UVERSION_BW1W100",
]


# LHLogR.dll: C++ exception handling (EH funclets in LHGenLog and LHVersion), no RTTI.
cflags_lhlog = [
    *(f.replace(config.linker_version, lhlog_compiler_version) for f in cflags_base if f != "/GR"),
    "/GX",
    "/DLH_LOG_EXPORTS",
    # Artificial, like VERSION_*: the project LHLogR.dll was built by.
    "/DTARGET_LHLOG",
]
# cl 7.0's PDB writer (mspdb70.dll) delay-loads RPCRT4!UuidCreate, which wibo does not
# provide, so /Zi aborts the compile on Linux. /Z7 keeps the debug info in the object
# instead; every other section is byte-identical to a /Zi build.
if lhlog_compiler_version == msvc70_version:
    cflags_lhlog = ["/Z7" if f == "/Zi" else f for f in cflags_lhlog]


# delayimp.lib's delay-load helper, rebuilt from the source MSVC 6 ships in its include
# directory. Microsoft built it with /O1.
cflags_delayimp = [*(f for f in cflags_base if f not in ("/O2", "/Og", "/Ob1")), "/O1"]


# The GameSpy SDK is C with its own relative includes. It is built without the
# project's include directories, whose assert.h is C++-only.
cflags_gamespy = list(cflags_base)
for _include_dir in includes_project[1::2]:
    _index = cflags_gamespy.index(_include_dir)
    del cflags_gamespy[_index - 1 : _index + 1]


# A GameSpy SDK object, built from the SDK sources under src/GameSpy. runblack.exe and
# LHMultiplayerR.dll each link a copy of the SDK; the DLL's units are named under the module
# like its zlib's, since unit names are unique project-wide.
# runblack.exe 1.00 and LHMultiplayerR.dll up to 1.10 took an earlier revision of the SDK: its
# ArrayDeleteAt does not check the index, and its chat WHOIS reply handler leaves the nick of its
# ban filter match unset. runblack.exe's copy (GAMESPY_RUNBLACK) in 1.10 and Creature Isle calls
# GetTickCount directly, through kernel32's import thunk, at some of the places current_time is
# called in every other build.
def GameSpyObject(completed, name, module=None, **options):
    source = name.replace("GameSpy/", "GameSpy/src/GameSpy/", 1)
    cflags = cflags_gamespy
    if (module, config.version) in ((None, "BW1W100"), ("LHMultiplayer", "BW1W100"), ("LHMultiplayer", "BW1W110")):
        cflags = [*cflags, "/DGAMESPY_EARLY_SDK"]
    if module is None:
        cflags = [*cflags, "/DGAMESPY_RUNBLACK"]
    if module is not None:
        name = module + "/" + name
    return Object(completed, name, source=source, cflags=cflags, **options)


def MultiplayerGameSpyObject(completed, name, **options):
    return GameSpyObject(completed, name, module="LHMultiplayer", **options)


# A precompiled header (docs/msvc6_pch.md), for an object's `pch`: `header`, built once per
# version from `source`, which compiles nothing else (like a StdAfx.cpp), with the cflags of
# the units using it. It is forced in with /FI, so their sources do not change, unless `forced`
# is False: then the units include it themselves, as an AppWizard project does. With /Yu, cl
# emits the inline bodies of the classes it declares after the scalar deleting destructor of
# a class derived from them, and lays out a unit's uninitialised statics in reverse order of
# their first mention instead of in the order of their name hashes.
def PrecompiledHeader(header, source, forced=True):
    return {"header": header, "source": source, "forced": forced}


gamecode_pch = PrecompiledHeader("BlackPCH.h", "src/Black/BlackPCH.cpp")


# For a game-code object's `pch`: the precompiled header, except in the versions named, in
# which the unit's target has no <string> while ours brings it in through BlackPCH.h
# (1.20 and 1.30; the original PCH did not carry it, docs/msvc6_pch.md §3). The target shows
# this by lacking the std::ctype<unsigned short> guard. These units used the PCH and get it
# back once <string> moves to the header that gave the other units the guard.
def PCHExceptNoStringIn(*versions):
    return config.version not in versions


PCH_EXCEPT_NO_STRING = PCHExceptNoStringIn("BW1W120", "BW1W130")


# Units whose sources were fitted to the .bss layout of a compile without the precompiled
# header (filler statics, names picked by their hash, definition order) before it was
# modeled, although their target objects do not rule it out.
PCH_PENDING = False


# A game-code object (Black/), compiled with cflags_gamecode (Pentium Pro, /G6)
# instead of the plain cflags_base used for the static libraries. Per-object
# extra_cflags still apply on top, as with Object. The game was built with its
# precompiled header in nearly every unit, so it is built with /Yu against
# gamecode_pch unless `pch` says otherwise: False where the target objects show
# the unit was built without it (and the /vmg units, docs/msvc6_pch.md §4),
# PCH_EXCEPT_NO_STRING or PCHExceptNoStringIn where the <string> in ours keeps a
# unit off it, PCH_PENDING as above.
# The report diffs a unit's combined data sections byte by byte, which takes minutes
# for a unit whose .rdata is far larger on one side than the other. Scores for these
# units are unaffected, apart from a few bytes of total_data.
slow_report_options = {"combineDataSections": False}


def GameCodeObject(completed, name, pch=True, **options):
    return Object(completed, name, cflags=cflags_gamecode, pch=gamecode_pch if pch else None, **options)


# LH3DLib's precompiled header. Its contents are those the units built with it need: the
# reverse first-mention .bss order of /Yu is the only thing that reproduces their .bss.
lh3dlib_pch = PrecompiledHeader("LH3DLibPCH.h", "src/Lionhead/LH3DLib/development/LH3DLibPCH.cpp")

# LHLib's precompiled header: the uninitialised statics of LHWin, LHKeyBoard and LHMemoryLeak sit
# in .bss in reverse order of first mention, as only /Yu lays them out.
lhlib_pch = PrecompiledHeader("LHLibPCH.h", "src/Lionhead/LHLib/ver5.0/LHLibPCH.cpp")

# LHDialogLib's AppWizard precompiled header. Built without it, a /ZI unit's __FILE__ is the
# compiler's lower-case full name of the file, while its strings keep their case in the image.
lhdialog_pch = PrecompiledHeader("stdafx.h", "src/Lionhead/LHDialogLib/version_1.0/StdAfx.cpp", forced=False)

# LHaudiodllR.dll's precompiled header: its units' function-local statics sit in .bss in
# reverse order of first mention, as only /Yu lays them out.
lhaudio_pch = PrecompiledHeader("LHAudioPCH.h", "src/Lionhead/LHAudio/ver7.0/LHAudioPCH.cpp")

# LHLogR.dll's precompiled header: its units' uninitialised statics sit in .bss in reverse order
# of first mention, as only /Yu lays them out, in the same order in 1.10 (MSVC 6) and 1.20
# (MSVC 7.0), whose name hashes differ. MSVC 7.0's /Yc does not run under wibo, so the units
# 1.20 and 1.30 build from within their directory (cl_dir) go without it.
lhlog_pch = PrecompiledHeader("LHLogPCH.h", "src/Lionhead/LHLog/ver4.0/LHLogPCH.cpp") if lhlog_compiler_version != msvc70_version else None

# LHMultiplayerR.dll's precompiled header, the StdAfx.h of a Win32 DLL project: its units'
# uninitialised statics sit in .bss in reverse order of first mention, as only /Yu lays them out.
lhmultiplayer_pch = PrecompiledHeader("StdAfx.h", "src/Lionhead/LHMultiplayer/ver4.0/StdAfx.cpp")


# An LH3DLib object, compiled with cflags_lh3dlib (Pentium Pro, /G6) and counted
# in the "sdk" progress category. Built against lh3dlib_pch when `pch` is True.
def LH3DLibObject(completed, name, pch=False, **options):
    options.setdefault("progress_category", "sdk")
    options.setdefault("cflags", cflags_lh3dlib)
    return Object(completed, name, pch=lh3dlib_pch if pch else None, **options)


# An object built with Intel C++ 5.0 instead of MSVC. MSVC's bin stays on PATH
# because icl shells out to cl for some driver-level options.
def IntelObject(completed, name, **options):
    return Object(completed, name, compiler_version=icc_version, cflags=cflags_icc,
                  compiler_exe="icl.exe", **options)


config.warn_missing_config = True
# cl numbers a unit's dynamic initializers (_$E) and their .CRT$XCU slots (_$S) in an order any
# header change shifts. The build renames them after the target split's names right after cl
# (tools/label-objects.py), which symbols.txt gives after their address.
config.label_objects = True
config.warn_missing_source = False
# The libraries runblack links with, in the order the original link searched them: the static
# libraries, and the import libraries whose thunks the image places between them.
runblack_libraries = [
    "LH3DP3",
    "LHDLL",
    *("WSOCK32.dll", "KERNEL32.dll", "USER32.dll", "GDI32.dll", "comdlg32.dll", "ADVAPI32.dll"),
    *("SHELL32.dll", "ole32.dll", "IFC22", "LHLogR.dll"),
    "libcpmt",
    "LHFileLib",
    "COMCTL32.dll",
    # 1.00 searches dinput after DSETUP's import library.
    *(["dinput"] if config.version != "BW1W100" else []),
    *("LHaudiodllR.dll", "LHMultiplayerR.dll"),
    "libcmt",
    "OLDNAMES",
    "LHLib",
    "slim",
    "LH3DLib",
    "LHDialogLib.dll",
    # Creature Isle searches LIBCIMT ahead of GameSpy's library, has LHRedirectFileAccess and
    # does not import from binkw32.dll.
    *(["libcimt"] if config.version == "BW1WCI" else []),
    "GameSpy",
    "dxguid",
    *("DDRAW.dll", "WINMM.dll", "wearasr.dll"),
    "LHJpeg",
    *(["LHRedirectFileAccess"] if config.version == "BW1WCI" else []),
    "DSETUP.dll",
    *(["dinput"] if config.version == "BW1W100" else []),
    *(["libcimt"] if config.version != "BW1WCI" else []),
    "libircmt",
    # 1.30 also imports from P5DLL.dll, whose thunks sit just ahead of IMM32's.
    *(["P5DLL.dll"] if config.version == "BW1W130" else []),
    "IMM32.dll",
    "amaths",
    *(["binkw32.dll"] if config.version != "BW1WCI" else []),
]

config.libs = [
    {
        "lib": "runblack",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "libraries": runblack_libraries,
        "objects": [
            GameCodeObject(Matching, "Black/Abode.cpp"),
            GameCodeObject(Matching, "Black/alexmfc.cpp"),
            GameCodeObject(Matching, "Black/Alignment.cpp"),
            GameCodeObject(Matching, "Black/Animal.cpp"),
            GameCodeObject(Matching, "Black/AnimalAnimation.cpp"),
            GameCodeObject(Matching, "Black/AnimalCow.cpp"),
            GameCodeObject(Matching, "Black/AnimalDove.cpp"),
            GameCodeObject(Matching, "Black/AnimalLeopard.cpp"),
            GameCodeObject(Matching, "Black/AnimalLion.cpp"),
            GameCodeObject(Matching, "Black/AnimalPig.cpp"),
            GameCodeObject(Matching, "Black/AnimalReaction.cpp"),
            GameCodeObject(Matching, "Black/AnimalSpellWolf.cpp"),
            GameCodeObject(Matching, "Black/AnimalTiger.cpp"),
            GameCodeObject(Matching, "Black/AnimalWolf.cpp"),
            GameCodeObject(Matching, "Black/AnimatedStatic.cpp"),
            GameCodeObject(Matching, "Black/Animations.cpp"),
            GameCodeObject(Matching, "Black/Arena.cpp"),
            GameCodeObject(Matching, "Black/Arrow.cpp"),
            GameCodeObject(Matching, "Black/Artifact.cpp"),
            GameCodeObject(Matching, "Black/Audio.cpp"),
            GameCodeObject(Matching, "Black/AudioAnalyse.cpp", pch=PCH_EXCEPT_NO_STRING),
            GameCodeObject(Matching, "Black/AudioAtmos.cpp"),
            GameCodeObject(Matching, "Black/AudioMusicThing.cpp"),
            GameCodeObject(Matching, "Black/AudioSFX.cpp"),
            GameCodeObject(Matching, "Black/audiotag.cpp", pch=PCH_EXCEPT_NO_STRING),
            GameCodeObject(Matching, "Black/Balance.cpp"),
            GameCodeObject(Matching, "Black/BalanceData.cpp"),
            GameCodeObject(Matching, "Black/Ball.cpp"),
            GameCodeObject(Matching, "Black/Base.cpp", pch=False),
            GameCodeObject(Matching, "Black/Beat.cpp"),
            GameCodeObject(Matching, "Black/Belief.cpp", pch=False),
            GameCodeObject(Matching, "Black/BigForest.cpp"),
            GameCodeObject(Matching, "Black/Bonfire.cpp"),
            GameCodeObject(Matching, "Black/Bookmark.cpp"),
            GameCodeObject(Matching, "Black/BuildingSite.cpp", pch=False),
            GameCodeObject(Matching, "Black/BWGameSpy.cpp"),
            GameCodeObject(Matching, "Black/BWLan.cpp"),
            GameCodeObject(Matching, "Black/Camera.cpp"),
            GameCodeObject(Matching, "Black/CameraEditor.cpp", pch=False),
            GameCodeObject(Matching, "Black/camerahelp.cpp"),
            GameCodeObject(NonMatching, "Black/CameraModeCannon.cpp"),
            GameCodeObject(Matching, "Black/CameraModeCitadel.cpp"),
            GameCodeObject(Matching, "Black/CameraModeCtrInteract.cpp"),
            GameCodeObject(Matching, "Black/CameraModeDance.cpp"),
            GameCodeObject(Matching, "Black/CameraModeFlyAndClick.cpp"),
            GameCodeObject(NonMatching, "Black/CameraModeFollow.cpp"),
            GameCodeObject(Matching, "Black/CameraModeFollowHeading.cpp"),
            GameCodeObject(NonMatching, "Black/CameraModeFree.cpp"),
            GameCodeObject(NonMatching, "Black/CameraModeNew1.cpp"),
            GameCodeObject(NonMatching, "Black/CameraModeNew2.cpp"),
            GameCodeObject(NonMatching, "Black/CameraModeNew3.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/CameraModePath.cpp"),
            GameCodeObject(Matching, "Black/CameraModeScript.cpp"),
            GameCodeObject(Matching, "Black/CameraModeTwoObjects.cpp"),
            GameCodeObject(NonMatching, "Black/Cannon.cpp"),
            GameCodeObject(Matching, "Black/CarriedObject.cpp", pch=PCH_EXCEPT_NO_STRING),
            GameCodeObject(NonMatching, "Black/ChallengeRoom.cpp"),
            GameCodeObject(NonMatching, "Black/ChallengeRoomCamera.cpp"),
            GameCodeObject(Matching, "Black/Citadel.cpp"),
            GameCodeObject(NonMatching, "Black/CitadelHeart.cpp"),
            GameCodeObject(Matching, "Black/CitadelPart.cpp"),
            GameCodeObject(Matching, "Black/citadelpeople.cpp"),
            GameCodeObject(Matching, "Black/Collide.cpp"),
            GameCodeObject(Matching, "Black/Config.cpp"),
            GameCodeObject(Matching, "Black/Container.cpp", pch=PCH_PENDING),
            GameCodeObject(NonMatching, "Black/ControlHand.cpp"),
            GameCodeObject(Matching, "Black/ControlMap.cpp"),
            GameCodeObject(Matching, "Black/CPUCheck.cpp", pch=False),
            GameCodeObject(NonMatching, "Black/Creature.cpp"),
            GameCodeObject(NonMatching, "Black/Creature3D.cpp"),
            GameCodeObject(NonMatching, "Black/CreatureAction.cpp"),
            GameCodeObject(Matching, "Black/CreatureActionOpinions.cpp"),
            GameCodeObject(Matching, "Black/CreatureDecideAction.cpp"),
            GameCodeObject(Matching, "Black/CreatureAnimInfo.cpp"),
            GameCodeObject(Matching, "Black/CreatureAttitudeToCreature.cpp"),
            GameCodeObject(Matching, "Black/CreatureCitadel.cpp"),
            GameCodeObject(Matching, "Black/CreatureDecision.cpp"),
            GameCodeObject(Matching, "Black/CreatureDevelopment.cpp"),
            GameCodeObject(NonMatching, "Black/CreatureDirectControl.cpp"),
            GameCodeObject(Matching, "Black/CreatureDump.cpp"),
            GameCodeObject(Matching, "Black/CreatureEmpathy.cpp"),
            GameCodeObject(Matching, "Black/CreatureFace.cpp"),
            GameCodeObject(Matching, "Black/CreatureHelp.cpp"),
            GameCodeObject(Matching, "Black/CreatureInitialLesson.cpp"),
            GameCodeObject(Matching, "Black/CreatureIslesBuildings.cpp"),
            GameCodeObject(Matching, "Black/CreatureLeash.cpp"),
            GameCodeObject(Matching, "Black/CreatureLessonChooser.cpp"),
            GameCodeObject(Matching, "Black/CreatureLook.cpp"),
            GameCodeObject(Matching, "Black/CreatureMental.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalActionTests.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalAgenda.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalAttribute.cpp"),
            GameCodeObject(NonMatching, "Black/CreatureMentalAttributeTest.cpp"),
            GameCodeObject(NonMatching, "Black/CreatureMentalBelief.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalBeliefs.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalDesire.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalDesireSource.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalDesireSourceValues.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalDesireTests.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalEditor.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalExploration.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalLearn.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalLearnAction.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalMisc.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalObjectMultipliers.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalObjectTests.cpp"),
            GameCodeObject(NonMatching, "Black/CreatureMentalSaveAndLoad.cpp"),
            GameCodeObject(Matching, "Black/CreatureMentalUsefulness.cpp"),
            GameCodeObject(Matching, "Black/CreatureMimic.cpp"),
            GameCodeObject(Matching, "Black/CreatureMorph.cpp"),
            GameCodeObject(Matching, "Black/CreaturePen.cpp"),
            GameCodeObject(Matching, "Black/CreaturePhysical.cpp"),
            GameCodeObject(Matching, "Black/CreaturePlan.cpp"),
            GameCodeObject(Matching, "Black/CreaturePreviousActionContext.cpp"),
            GameCodeObject(Matching, "Black/CreaturePreviousContext.cpp"),
            GameCodeObject(Matching, "Black/CreatureReaction.cpp"),
            GameCodeObject(Matching, "Black/CreatureReceiveSpell.cpp"),
            GameCodeObject(NonMatching, "Black/CreatureRoom.cpp"),
            GameCodeObject(Matching, "Black/CreatureRoomCamera.cpp"),
            GameCodeObject(Matching, "Black/CreatureRoomInfo.cpp"),
            GameCodeObject(Matching, "Black/Credits.cpp"),
            GameCodeObject(Matching, "Black/CreatureRespond.cpp"),
            GameCodeObject(Matching, "Black/CreatureScript.cpp"),
            GameCodeObject(Matching, "Black/CreatureSelect.cpp"),
            GameCodeObject(Matching, "Black/CreatureShowLesson.cpp"),
            GameCodeObject(Matching, "Black/CreatureSigmoid.cpp"),
            GameCodeObject(Matching, "Black/CreatureSpell.cpp"),
            GameCodeObject(Matching, "Black/CreatureSubAction.cpp"),
            GameCodeObject(NonMatching, "Black/CreatureSubActions.cpp"),
            GameCodeObject(Matching, "Black/CreatureTests.cpp"),
            GameCodeObject(Matching, "Black/CreatureWhatToDoNext.cpp"),
            GameCodeObject(Matching, "Black/Creche.cpp"),
            GameCodeObject(Matching, "Black/CreditsRoom.cpp"),
            GameCodeObject(Matching, "Black/CreditsRoomCamera.cpp"),
            GameCodeObject(Matching, "Black/CreditText.cpp"),
            GameCodeObject(Matching, "Black/Creed.cpp"),
            GameCodeObject(NonMatching, "Black/Dance.cpp"),
            GameCodeObject(Matching, "Black/DanceEditState.cpp"),
            GameCodeObject(Matching, "Black/DanceEditStateData.cpp"),
            GameCodeObject(Matching, "Black/DanceEditStateInfo.cpp"),
            GameCodeObject(Matching, "Black/DanceGroup.cpp"),
            GameCodeObject(Matching, "Black/DanceKey.cpp"),
            GameCodeObject(Matching, "Black/DanceLight.cpp"),
            GameCodeObject(Matching, "Black/DanceShape.cpp"),
            GameCodeObject(Matching, "Black/Data.cpp"),
            GameCodeObject(Matching, "Black/DeadTree.cpp"),
            GameCodeObject(Matching, "Black/Debug.cpp"),
            GameCodeObject(Matching, "Black/DialogBoxKeyBinding.cpp"),
            GameCodeObject(Matching, "Black/DialogBoxMain.cpp"),
            GameCodeObject(Matching, "Black/DialogBoxOptions.cpp"),
            GameCodeObject(Matching, "Black/DialogBoxSaveMessage.cpp"),
            GameCodeObject(Matching, "Black/Die.cpp"),
            GameCodeObject(Matching, "Black/Dolphin.cpp"),
            GameCodeObject(NonMatching, "Black/DrawingObject.cpp"),
            GameCodeObject(NonMatching, "Black/EditorAnim.cpp"),
            GameCodeObject(Matching, "Black/EditorHug.cpp"),
            GameCodeObject(Matching, "Black/EditorIcon.cpp"),
            GameCodeObject(Matching, "Black/EditorIconBase.cpp", pch=False),
            GameCodeObject(NonMatching, "Black/EditorIconGraph.cpp"),
            GameCodeObject(Matching, "Black/EditorIconPDM.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/EditorIconPlace.cpp", pch=PCH_PENDING),
            GameCodeObject(NonMatching, "Black/EditorIconStrip.cpp"),
            GameCodeObject(Matching, "Black/EditorPhysics.cpp"),
            GameCodeObject(NonMatching, "Black/Effect.cpp"),
            GameCodeObject(Matching, "Black/ExclusionEditor.cpp"),
            GameCodeObject(Matching, "Black/ExtraFeatures.cpp"),
            GameCodeObject(Matching, "Black/ExtraFeaturesData.cpp"),
            GameCodeObject(Matching, "Black/fallingspell.cpp"),
            GameCodeObject(Matching, "Black/Feature.cpp"),
            GameCodeObject(NonMatching, "Black/Field.cpp"),
            GameCodeObject(Matching, "Black/FireFly.cpp"),
            GameCodeObject(Matching, "Black/FishFarm.cpp"),
            # EndPhysics passes a 16-byte member-function pointer to MapCoords::FindObject.
            GameCodeObject(Matching, "Black/Fixed.cpp", extra_cflags=["/vmg"]),
            GameCodeObject(Matching, "Black/Flock.cpp"),
            GameCodeObject(NonMatching, "Black/FootBall.cpp"),
            GameCodeObject(Matching, "Black/FootballProcess.cpp"),
            GameCodeObject(Matching, "Black/Footpath.cpp", pch=False),
            GameCodeObject(Matching, "Black/Forest.cpp"),
            GameCodeObject(NonMatching, "Black/frontend.cpp"),
            GameCodeObject(Matching, "Black/FrontEndSetupGame.cpp"),
            GameCodeObject(Matching, "Black/FrontEndSetupMultiplayer.cpp"),
            GameCodeObject(Matching, "Black/Furniture.cpp", pch=False),
            GameCodeObject(NonMatching, "Black/Game.cpp"),
            GameCodeObject(Matching, "Black/GameArea.cpp", objdiff_options=slow_report_options),
            GameCodeObject(Matching, "Black/GameInfo.cpp"),
            GameCodeObject(Matching, "Black/GameOptionsRoom.cpp"),
            GameCodeObject(Matching, "Black/GameOptionsRoomCamera.cpp"),
            GameCodeObject(NonMatching, "Black/GameOSFile.cpp", objdiff_options=slow_report_options),
            GameCodeObject(Matching, "Black/GameStats.cpp"),
            GameCodeObject(NonMatching, "Black/GameStatsFrontEnd.cpp"),
            GameCodeObject(Matching, "Black/GameThing.cpp"),
            GameCodeObject(NonMatching, "Black/GatheringInterface.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/GatheringText.cpp"),
            GameCodeObject(Matching, "Black/GenerateCreatureHTML.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/GestureSystem.cpp", pch=False),
            GameCodeObject(Matching, "Black/GestureSystemData.cpp", pch=False),
            GameCodeObject(Matching, "Black/GestureSystemDataList.cpp", pch=False),
            GameCodeObject(NonMatching, "Black/GestureSystemMatch.cpp", pch=False),
            GameCodeObject(NonMatching, "Black/GestureSystemResult.cpp"),
            GameCodeObject(Matching, "Black/GestureSystemSamples.cpp", pch=False),
            GameCodeObject(Matching, "Black/GestureSystemPacketData.cpp", pch=False),
            GameCodeObject(NonMatching, "Black/GJBaseUtils.cpp"),
            GameCodeObject(Matching, "Black/GJPersistent.cpp", pch=False),
            GameCodeObject(Matching, "Black/GJProperty.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/GJSpline.cpp"),
            GameCodeObject(Matching, "Black/GJVnoise.cpp"),
            GameCodeObject(Matching, "Black/Global.cpp"),
            GameCodeObject(Matching, "Black/GlobalGameList.cpp"),
            GameCodeObject(Matching, "Black/GraveYard.cpp"),
            GameCodeObject(Matching, "Black/Group.cpp"),
            GameCodeObject(NonMatching, "Black/GroupBehaviour.cpp"),
            GameCodeObject(Matching, "Black/GSFunctions.cpp"),
            GameCodeObject(Matching, "Black/GSLobbybox.cpp"),
            GameCodeObject(Matching, "Black/GStates.cpp"),
            GameCodeObject(Matching, "Black/HandStateCamera.cpp"),
            GameCodeObject(Matching, "Black/HandStateCitadel.cpp"),
            GameCodeObject(Matching, "Black/HandStateCreature.cpp"),
            GameCodeObject(Matching, "Black/HandStateGesture.cpp"),
            GameCodeObject(Matching, "Black/HandStateGrain.cpp"),
            GameCodeObject(Matching, "Black/HandStateHolding.cpp"),
            GameCodeObject(Matching, "Black/HandStateMultiPickUp.cpp"),
            GameCodeObject(NonMatching, "Black/HandStateNormal.cpp"),
            GameCodeObject(Matching, "Black/HandStatePlayAnim.cpp"),
            GameCodeObject(Matching, "Black/HandStateTotem.cpp"),
            GameCodeObject(Matching, "Black/HandStateTug.cpp"),
            GameCodeObject(NonMatching, "Black/helpdude.cpp", objdiff_options=slow_report_options),
            GameCodeObject(NonMatching, "Black/HelpDudeControl.cpp", pch=PCH_EXCEPT_NO_STRING),
            GameCodeObject(Matching, "Black/HelpDudeLipSync.cpp", pch=PCH_EXCEPT_NO_STRING),
            GameCodeObject(Matching, "Black/HelpEditor.cpp", pch=PCH_EXCEPT_NO_STRING),
            GameCodeObject(Matching, "Black/HelpProfile.cpp"),
            GameCodeObject(Matching, "Black/HelpSpirit.cpp"),
            GameCodeObject(Matching, "Black/HelpSystem.cpp"),
            GameCodeObject(Matching, "Black/HelpSystemBanter.cpp"),
            GameCodeObject(Matching, "Black/HelpSystemBubble.cpp"),
            GameCodeObject(Matching, "Black/HelpSystemConditions.cpp"),
            GameCodeObject(Matching, "Black/HelpSystemInfo.cpp"),
            GameCodeObject(Matching, "Black/HelpSystemLevel.cpp"),
            GameCodeObject(Matching, "Black/HelpSystemMessage.cpp"),
            GameCodeObject(Matching, "Black/HelpSystemProcess.cpp"),
            GameCodeObject(NonMatching, "Black/HelpSystemQuery.cpp"),
            GameCodeObject(Matching, "Black/HelpSystemToolTips.cpp"),
            GameCodeObject(Matching, "Black/HelpText.cpp"),
            GameCodeObject(NonMatching, "Black/Influence.cpp"),
            GameCodeObject(NonMatching, "Black/Interface.cpp"),
            GameCodeObject(NonMatching, "Black/InterfaceAction.cpp"),
            GameCodeObject(Matching, "Black/InterfaceActionStates.cpp"),
            GameCodeObject(Matching, "Black/InterfaceCollide.cpp"),
            GameCodeObject(Matching, "Black/InterfaceConstants.cpp"),
            GameCodeObject(Matching, "Black/InterfaceFlags.cpp"),
            GameCodeObject(Matching, "Black/InterfaceHand.cpp"),
            GameCodeObject(Matching, "Black/InterfaceHandState.cpp"),
            GameCodeObject(Matching, "Black/InterfaceHelp.cpp"),
            GameCodeObject(Matching, "Black/InterfaceImmersion.cpp"),
            GameCodeObject(Matching, "Black/InterfaceLeash.cpp"),
            GameCodeObject(NonMatching, "Black/InterfaceMessage.cpp"),
            GameCodeObject(NonMatching, "Black/InterfaceStatus.cpp"),
            GameCodeObject(Matching, "Black/IpSpecialDialog.cpp"),
            GameCodeObject(Matching, "Black/JCGameBlock.cpp"),
            GameCodeObject(NonMatching, "Black/JCMisc.cpp"),
            GameCodeObject(Matching, "Black/JobInfo.cpp"),
            GameCodeObject(NonMatching, "Black/Joypad.cpp"),
            GameCodeObject(Matching, "Black/JustMapXZ.cpp"),
            GameCodeObject(Matching, "Black/KeyBuffer.cpp"),
            GameCodeObject(Matching, "Black/LandAlignement.cpp", pch=False),
            GameCodeObject(Matching, "Black/LandBalance.cpp"),
            GameCodeObject(Matching, "Black/LandFeature.cpp"),
            GameCodeObject(NonMatching, "Black/Landscape.cpp"),
            GameCodeObject(Matching, "Black/Language.cpp", pch=False, objdiff_options=slow_report_options),
            GameCodeObject(Matching, "Black/LeashStatus.cpp"),
            GameCodeObject(Matching, "Black/LevelOfDetail.cpp"),
            GameCodeObject(Matching, "Black/LHInetWeather.cpp"),
            GameCodeObject(NonMatching, "Black/LHNetBase.cpp"),
            GameCodeObject(Matching, "Black/LHPTR.cpp"),
            GameCodeObject(Matching, "Black/Living.cpp"),
            GameCodeObject(NonMatching, "Black/LivingDance.cpp"),
            GameCodeObject(Matching, "Black/LivingProjectile.cpp"),
            GameCodeObject(Matching, "Black/LivingReaction.cpp"),
            GameCodeObject(Matching, "Black/LivingStates.cpp", pch=False),
            GameCodeObject(Matching, "Black/LoaderAnon.cpp"),
            GameCodeObject(Matching, "Black/LoadingScreen.cpp", pch=False),
            GameCodeObject(Matching, "Black/Lobbybox.cpp"),
            GameCodeObject(Matching, "Black/LocalBase.cpp"),
            GameCodeObject(Matching, "Black/logo.cpp"),
            GameCodeObject(Matching, "Black/MagicCreatureSpellInfo.cpp"),
            GameCodeObject(Matching, "Black/MagicFood.cpp"),
            GameCodeObject(Matching, "Black/MagicFoodInfo.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/MagicForestInfo.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/MagicHand.cpp"),
            GameCodeObject(Matching, "Black/MagicInfo.cpp"),
            GameCodeObject(Matching, "Black/MagicLivingInfo.cpp"),
            GameCodeObject(Matching, "Black/MagicObjectInfo.cpp", pch=PCH_EXCEPT_NO_STRING),
            GameCodeObject(Matching, "Black/MagicShieldInfo.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/MagicTeleport.cpp"),
            GameCodeObject(Matching, "Black/MagicTree.cpp", pch=False),
            GameCodeObject(NonMatching, "Black/MagicVortex.cpp"),
            GameCodeObject(Matching, "Black/MagicWood.cpp"),
            GameCodeObject(NonMatching, "Black/Map.cpp"),
            GameCodeObject(Matching, "Black/MapCoords.cpp"),
            GameCodeObject(Matching, "Black/Meeting.cpp"),
            GameCodeObject(Matching, "Black/Mist.cpp"),
            GameCodeObject(Matching, "Black/Mobile.cpp"),
            GameCodeObject(Matching, "Black/MobileObject.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/MobileStatic.cpp"),
            GameCodeObject(NonMatching, "Black/MobileWallHug.cpp"),
            GameCodeObject(Matching, "Black/MorphableObject.cpp"),
            GameCodeObject(Matching, "Black/Mouse.cpp"),
            GameCodeObject(Matching, "Black/MPFEAlexDialog.cpp"),
            GameCodeObject(Matching, "Black/MPFEChannelData.cpp"),
            GameCodeObject(Matching, "Black/MPFEChannelDetails.cpp"),
            GameCodeObject(Matching, "Black/MPFEChannelMessages.cpp"),
            GameCodeObject(Matching, "Black/MPFEChannelSelector.cpp"),
            GameCodeObject(Matching, "Black/MPFEChooseConnection.cpp"),
            GameCodeObject(Matching, "Black/MPFEClanDetails.cpp", pch=False),
            GameCodeObject(Matching, "Black/MPFEConditionMessages.cpp", pch=False),
            GameCodeObject(NonMatching, "Black/MPFEConnectionStatus.cpp", pch=PCHExceptNoStringIn("BW1W130")),
            GameCodeObject(Matching, "Black/MPFECreatureDownload.cpp", pch=False),
            GameCodeObject(Matching, "Black/MPFEDatabase.cpp", pch=False),
            GameCodeObject(Matching, "Black/MPFEDownloads.cpp"),
            GameCodeObject(Matching, "Black/MPFEFileTransfer.cpp", pch=False),
            GameCodeObject(Matching, "Black/MPFEFindGame.cpp"),
            GameCodeObject(Matching, "Black/MPFEGameStartMessages.cpp", pch=False),
            GameCodeObject(Matching, "Black/MPFELogin.cpp"),
            GameCodeObject(Matching, "Black/MPFEMapMessages.cpp", pch=False),
            GameCodeObject(Matching, "Black/MPFENumberCodec.cpp", pch=False),
            GameCodeObject(Matching, "Black/MPFEPlayerDetails.cpp"),
            GameCodeObject(Matching, "Black/MPFEStartGameData.cpp", pch=False),
            GameCodeObject(Matching, "Black/MPFETeamMessages.cpp", pch=False),
            GameCodeObject(Matching, "Black/MPFETykeMessages.cpp", pch=False, objdiff_options={"combineDataSections": False}),
            GameCodeObject(Matching, "Black/MultiplayerDatabase.cpp", pch=False),
            GameCodeObject(Matching, "Black/MusicMood.cpp"),
            GameCodeObject(Matching, "Black/Network.cpp"),
            GameCodeObject(Matching, "Black/Object.cpp"),
            GameCodeObject(Matching, "Black/Object3D.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/OnMapTrajectory.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/OOSDebug.cpp", pch=PCH_PENDING),
            GameCodeObject(NonMatching, "P5/P5Bend.cpp"),
            GameCodeObject(NonMatching, "P5/P5Motion.cpp"),
            GameCodeObject(Matching, "Black/Packet.cpp"),
            GameCodeObject(NonMatching, "Black/ParticleContainer.cpp"),
            GameCodeObject(Matching, "Black/PathCreator.cpp"),
            GameCodeObject(Matching, "Black/PBall.cpp"),
            GameCodeObject(NonMatching, "Black/PCInput.cpp"),
            GameCodeObject(NonMatching, "Black/PCMain.cpp"),
            GameCodeObject(Matching, "Black/PFootball.cpp"),
            GameCodeObject(Matching, "Black/PhysicsObject.cpp"),
            GameCodeObject(Matching, "Black/PhysicsSaveInfo.cpp"),
            GameCodeObject(Matching, "Black/PictureRoom.cpp"),
            GameCodeObject(Matching, "Black/PlaceSupport.cpp"),
            GameCodeObject(Matching, "Black/PlannedMultiMapFixed.cpp"),
            GameCodeObject(Matching, "Black/Player.cpp"),
            GameCodeObject(NonMatching, "Black/PlayerAction.cpp"),
            GameCodeObject(NonMatching, "Black/PlayerActions.cpp"),
            GameCodeObject(NonMatching, "Black/PlayerComputer.cpp"),
            GameCodeObject(Matching, "Black/PlayerComputerCreature.cpp"),
            GameCodeObject(Matching, "Black/PlayerComputerDummy.cpp"),
            GameCodeObject(Matching, "Black/PlayerComputerFind.cpp"),
            GameCodeObject(Matching, "Black/PlayerComputerInfo.cpp"),
            GameCodeObject(Matching, "Black/PlayerComputerInterface.cpp", pch=False),
            GameCodeObject(Matching, "Black/PlayerComputerPlayer.cpp", pch=False),
            GameCodeObject(Matching, "Black/PlayerComputerReact.cpp"),
            GameCodeObject(Matching, "Black/PlayerComputerSpell.cpp"),
            GameCodeObject(Matching, "Black/PlayerComputerTown.cpp"),
            GameCodeObject(Matching, "Black/PlayerMessage.cpp", pch=False),
            GameCodeObject(Matching, "Black/PlayerProfile.cpp"),
            GameCodeObject(Matching, "Black/Playtime.cpp"),
            GameCodeObject(NonMatching, "Black/PlaytimeDance.cpp", pch=False),
            GameCodeObject(Matching, "Black/Pot.cpp"),
            GameCodeObject(Matching, "Black/PowerSpin.cpp"),
            GameCodeObject(Matching, "Black/PrayerSite.cpp"),
            GameCodeObject(NonMatching, "Black/PSys3d.cpp"),
            GameCodeObject(NonMatching, "Black/PSysAtomCore.cpp"),
            GameCodeObject(Matching, "Black/PSysBase.cpp", pch=PCH_EXCEPT_NO_STRING),
            GameCodeObject(NonMatching, "Black/PSysBaseModifiers.cpp"),
            GameCodeObject(NonMatching, "Black/PSysBeam.cpp", pch=PCH_EXCEPT_NO_STRING),
            GameCodeObject(NonMatching, "Black/PSysCreature.cpp"),
            GameCodeObject(NonMatching, "Black/PSysDraw.cpp"),
            GameCodeObject(Matching, "Black/PSysEditor.cpp"),
            GameCodeObject(Matching, "Black/PSysEvents.cpp"),
            GameCodeObject(NonMatching, "Black/PSysExplosion.cpp"),
            GameCodeObject(Matching, "Black/PSysFireball.cpp"),
            GameCodeObject(NonMatching, "Black/PSysFlock.cpp"),
            GameCodeObject(Matching, "Black/PSysFlying.cpp", pch=False),
            GameCodeObject(NonMatching, "Black/PSysGeom.cpp"),
            GameCodeObject(NonMatching, "Black/PSysGesture.cpp"),
            GameCodeObject(NonMatching, "Black/PSysHandFX.cpp"),
            GameCodeObject(NonMatching, "Black/PSysInterface.cpp"),
            GameCodeObject(NonMatching, "Black/PSysLightning.cpp"),
            GameCodeObject(Matching, "Black/PSysLoad.cpp"),
            GameCodeObject(Matching, "Black/PSysLocal.cpp"),
            GameCodeObject(NonMatching, "Black/PSysMagicSystem.cpp"),
            GameCodeObject(NonMatching, "Black/PSysModifiers.cpp"),
            GameCodeObject(NonMatching, "Black/PSysPCreator.cpp"),
            GameCodeObject(Matching, "Black/PSysProperties.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/PSysRenderParticle.cpp"),
            GameCodeObject(Matching, "Black/PSysSave.cpp"),
            GameCodeObject(Matching, "Black/PSysShield.cpp"),
            GameCodeObject(Matching, "Black/PSysShieldSphere.cpp"),
            GameCodeObject(Matching, "Black/PSysSound.cpp"),
            GameCodeObject(NonMatching, "Black/PSysTornado.cpp"),
            GameCodeObject(NonMatching, "Black/puzzlegame.cpp"),
            GameCodeObject(Matching, "Black/Rand.cpp"),
            GameCodeObject(Matching, "Black/RandomBuildingPlacement.cpp"),
            GameCodeObject(NonMatching, "Black/RandomBuildingPlacementDefence.cpp"),
            GameCodeObject(Matching, "Black/Rank.cpp"),
            GameCodeObject(NonMatching, "Black/Reaction.cpp"),
            GameCodeObject(NonMatching, "Black/Reward.cpp"),
            GameCodeObject(Matching, "Black/Rock.cpp"),
            GameCodeObject(Matching, "Black/RoutePlan.cpp"),
            GameCodeObject(Matching, "Black/SaveGameRoom.cpp"),
            GameCodeObject(Matching, "Black/SaveGameRoomCamera.cpp"),
            GameCodeObject(NonMatching, "Black/Scaffold.cpp"),
            GameCodeObject(Matching, "Black/Script.cpp"),
            GameCodeObject(Matching, "Black/ScriptCamera.cpp"),
            GameCodeObject(Matching, "Black/ScriptComputerPlayer.cpp"),
            GameCodeObject(Matching, "Black/ScriptContainer.cpp"),
            GameCodeObject(Matching, "Black/ScriptControl.cpp"),
            GameCodeObject(Matching, "Black/ScriptCreateOrCall.cpp"),
            GameCodeObject(Matching, "Black/ScriptCreature.cpp"),
            GameCodeObject(Matching, "Black/ScriptCreatureCurse.cpp"),
            GameCodeObject(Matching, "Black/ScriptDebug.cpp"),
            GameCodeObject(Matching, "Black/ScriptDLL.cpp", pch=PCH_EXCEPT_NO_STRING),
            GameCodeObject(Matching, "Black/ScriptFind.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/ScriptFunctions.cpp"),
            GameCodeObject(Matching, "Black/ScriptFunctionTable.cpp"),
            GameCodeObject(Matching, "Black/ScriptGFX.cpp"),
            GameCodeObject(Matching, "Black/ScriptHighlight.cpp"),
            GameCodeObject(Matching, "Black/ScriptInterface.cpp"),
            GameCodeObject(Matching, "Black/ScriptMagic.cpp"),
            GameCodeObject(Matching, "Black/ScriptManage.cpp"),
            GameCodeObject(Matching, "Black/ScriptMarker.cpp"),
            GameCodeObject(Matching, "Black/ScriptMisc.cpp"),
            GameCodeObject(Matching, "Black/ScriptProperty.cpp"),
            GameCodeObject(Matching, "Black/ScriptRelease.cpp"),
            GameCodeObject(Matching, "Black/ScriptSound.cpp"),
            GameCodeObject(Matching, "Black/ScriptSpirit.cpp"),
            GameCodeObject(Matching, "Black/ScriptTime.cpp"),
            GameCodeObject(Matching, "Black/ScriptTimer.cpp"),
            GameCodeObject(Matching, "Black/SecretCreature.cpp", pch=False),
            GameCodeObject(Matching, "Black/Serialise.cpp"),
            GameCodeObject(Matching, "Black/ServerLandscapeMap.cpp", pch=False),
            GameCodeObject(Matching, "Black/Settings.cpp"),
            GameCodeObject(Matching, "Black/Setup.cpp"),
            GameCodeObject(Matching, "Black/SetupGameData.cpp"),
            GameCodeObject(Matching, "Black/ShowNeeds.cpp"),
            GameCodeObject(Matching, "Black/SLLTemplate.cpp", pch=False),
            GameCodeObject(Matching, "Black/SoundConfirmation.cpp"),
            GameCodeObject(Matching, "Black/SoundGuidance.cpp", objdiff_options=slow_report_options),
            GameCodeObject(Matching, "Black/SoundMap.cpp"),
            GameCodeObject(NonMatching, "Black/SoundTag.cpp"),
            GameCodeObject(NonMatching, "Black/SpecialField.cpp"),
            GameCodeObject(NonMatching, "Black/SpecialVillager.cpp", pch=False),
            GameCodeObject(Matching, "Black/Spell.cpp"),
            GameCodeObject(Matching, "Black/SpellCreature.cpp"),
            GameCodeObject(Matching, "Black/SpellDispenser.cpp"),
            GameCodeObject(NonMatching, "Black/SpellFlock.cpp"),
            GameCodeObject(Matching, "Black/SpellFood.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/SpellForest.cpp"),
            GameCodeObject(Matching, "Black/SpellIcon.cpp"),
            GameCodeObject(Matching, "Black/SpellSeed.cpp"),
            GameCodeObject(Matching, "Black/SpellSeedInfo.cpp", pch=False),
            GameCodeObject(NonMatching, "Black/SpellShield.cpp", pch=False),
            GameCodeObject(Matching, "Black/SpellWater.cpp", pch=False),
            GameCodeObject(Matching, "Black/SpinningSprite.cpp", pch=False),
            GameCodeObject(Matching, "Black/SpookyVoices.cpp"),
            GameCodeObject(Matching, "Black/SpotVisualAlex.cpp"),
            GameCodeObject(NonMatching, "Black/SpreadEffect.cpp"),
            GameCodeObject(Matching, "Black/StoragePit.cpp"),
            GameCodeObject(Matching, "Black/Stream.cpp"),
            GameCodeObject(Matching, "Black/StreetLantern.cpp"),
            GameCodeObject(Matching, "Black/StreetLight.cpp"),
            GameCodeObject(Matching, "Black/SubArgument.cpp"),
            GameCodeObject(Matching, "Black/SubCollide.cpp"),
            GameCodeObject(Matching, "Black/SubOptionEntry.cpp"),
            GameCodeObject(Matching, "Black/Temple.cpp"),
            GameCodeObject(NonMatching, "Black/TempleEngine.cpp"),
            GameCodeObject(NonMatching, "Black/TempleRoom.cpp"),
            GameCodeObject(Matching, "Black/TempleRoomAddText.cpp", pch=PCH_EXCEPT_NO_STRING),
            GameCodeObject(Matching, "Black/TerrainMapInfo.cpp"),
            GameCodeObject(Matching, "Black/TerrainMaterialInfo.cpp"),
            GameCodeObject(NonMatching, "Black/TOMnavigator.cpp"),
            GameCodeObject(Matching, "Black/Totem.cpp"),
            GameCodeObject(NonMatching, "Black/TotemStatue.cpp", pch=False),
            GameCodeObject(NonMatching, "Black/Town.cpp", extra_cflags=["/vmg"], pch=False),
            GameCodeObject(Matching, "Black/TownAttitudeToCreature.cpp"),
            GameCodeObject(Matching, "Black/TownCentre.cpp"),
            GameCodeObject(NonMatching, "Black/TownDesire.cpp", pch=False),
            GameCodeObject(Matching, "Black/TownProcess.cpp"),
            GameCodeObject(Matching, "Black/TownSpellIcon.cpp"),
            GameCodeObject(Matching, "Black/TownStats.cpp"),
            GameCodeObject(NonMatching, "Black/Tree.cpp"),
            GameCodeObject(Matching, "Black/TribeInfo.cpp", pch=PCH_PENDING),
            GameCodeObject(Matching, "Black/UniverseRoom.cpp"),
            GameCodeObject(Matching, "Black/UniverseRoomCamera.cpp"),
            GameCodeObject(Matching, "Black/Utils.cpp"),
            GameCodeObject(Matching, "Black/UtilsMath.cpp", pch=False),
            GameCodeObject(Matching, "Black/Version.cpp", pch=False),
            GameCodeObject(Matching, "Black/Villager.cpp"),
            GameCodeObject(NonMatching, "Black/VillagerCheck.cpp"),
            GameCodeObject(Matching, "Black/VillagerChild.cpp"),
            GameCodeObject(Matching, "Black/VillagerCivic.cpp"),
            GameCodeObject(Matching, "Black/VillagerDance.cpp"),
            GameCodeObject(Matching, "Black/VillagerFarmer.cpp"),
            GameCodeObject(Matching, "Black/VillagerFireman.cpp"),
            GameCodeObject(Matching, "Black/VillagerFisherman.cpp"),
            GameCodeObject(Matching, "Black/VillagerFood.cpp"),
            GameCodeObject(Matching, "Black/VillagerFootball.cpp"),
            GameCodeObject(NonMatching, "Black/VillagerForester.cpp"),
            GameCodeObject(Matching, "Black/VillagerHome.cpp", extra_cflags=["/vmg"], pch=False),
            GameCodeObject(Matching, "Black/VillagerHousewife.cpp"),
            GameCodeObject(Matching, "Black/VillagerLeader.cpp"),
            GameCodeObject(Matching, "Black/villagernames.cpp"),
            GameCodeObject(Matching, "Black/VillagerPlaytime.cpp"),
            GameCodeObject(Matching, "Black/VillagerReaction.cpp"),
            GameCodeObject(NonMatching, "Black/VillagerReactionToCreature.cpp"),
            GameCodeObject(Matching, "Black/VillagerScript.cpp"),
            GameCodeObject(Matching, "Black/VillagerShepherd.cpp"),
            GameCodeObject(NonMatching, "Black/VillagerStates.cpp", pch=False),
            GameCodeObject(Matching, "Black/VillagerTrader.cpp"),
            GameCodeObject(Matching, "Black/VillagerWorshipper.cpp"),
            GameCodeObject(Matching, "Black/VirtualInfluence.cpp"),
            GameCodeObject(NonMatching, "Black/ViscousLiquid.cpp"),
            GameCodeObject(Matching, "Black/VortexSave.cpp"),
            GameCodeObject(Matching, "Black/Wallhug.cpp"),
            GameCodeObject(Matching, "Black/Waterfall.cpp"),
            GameCodeObject(Matching, "Black/WayPoint.cpp"),
            GameCodeObject(Matching, "Black/Weather.cpp"),
            GameCodeObject(Matching, "Black/WeatherRain.cpp"),
            GameCodeObject(Matching, "Black/WeatherTemp.cpp"),
            GameCodeObject(Matching, "Black/WeatherThing.cpp"),
            GameCodeObject(Matching, "Black/WeatherWind.cpp"),
            GameCodeObject(Matching, "Black/Whale.cpp"),
            GameCodeObject(Matching, "Black/WinCondition.cpp"),
            GameCodeObject(Matching, "Black/WinConditionTemplate.cpp", pch=False),
            GameCodeObject(Matching, "Black/Wonder.cpp"),
            GameCodeObject(NonMatching, "Black/Workshop.cpp"),
            GameCodeObject(Matching, "Black/Worship.cpp"),
            GameCodeObject(Matching, "Black/WorshipSiteUpgrade.cpp"),
            GameCodeObject(Matching, "Black/WorshipSpellIcon.cpp"),
            GameCodeObject(NonMatching, "Black/WorshipTotem.cpp", pch=False),
            GameCodeObject(Matching, "Black/WorldRoom.cpp"),
            GameCodeObject(NonMatching, "Black/WorldRoomCamera.cpp"),
            GameCodeObject(Matching, "Black/WorldRoomInfo.cpp"),
            GameCodeObject(Matching, "Black/ZipData.cpp", pch=False),
        ],
    },
    {
        "lib": "LH3DP3",
        "static_library": True,
        "title": "LH3DP3",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            # Contains SSE instructions, could be result of compiling with intel compiler
            # P3 suggests pentium III. Instructions are for P3 and P4.
            # Contains the segment .data1 exclusively. That name is also likely to be generated by the intel compiler.
            # The biggest clue is the .drectve comment in the PE header which says:
            # "Intel(R) C++ Compiler for 32-bit applications, Version 5.0 Build 001120  : C:\\Dev\\libs\\LIONHEAD\\LH3DLIB\\DEVELOPMENT\\LH3DP3.cpp : -Qvc6 -Qlocation,link,C:\\Program Files\\Microsoft Visual Studio\\VC98\\bin -nologo -G6 -MT -W3 -GX -Zi -O2 -Ob1 -D NDEBUG -D _LH_LIB_RELEASE -D WIN32 -D _WINDOWS -D _LH_3D_LIB_ -D _GOLD -D _GOLD_ -D _USE_INTEL_COMPILER -FAcs -FaGold/ -FoGold/ -FdGold/ -FD -QxiW -G7 -c"
            IntelObject(NonMatching, "Lionhead/LH3DLib/development/LH3DP3.cpp", progress_category="sdk"),
        ],
    },
    {
        "lib": "LHDLL",
        "static_library": True,
        "title": "LHDLL",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            Object(NonMatching, "Lionhead/LHDLL/ver1.0/LHDLL.cpp", progress_category="sdk", cflags=cflags_lhdll),
        ],
    },
    {
        "lib": "IFC22",
        "static_library": True,
        "title": "IFC22",
        "imports": ["IFC22.dll"],
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "sdk",
        "objects": [
            LibObject(NonMatching, "IFC22", "\\Dev\\FEELIt\\FEELitAPI\\FEELitPrivate\\ObjectFiles\\FeelitGuid\\Release\\FeelitGuid.obj"),
        ],
    },
    {
        "lib": "libcpmt",
        "static_library": True,
        "title": "LIBCPMT",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\delop.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\xlock.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\string.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\ios.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\locale.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\locale0.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\uncaught.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\_tolower.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\_toupper.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\xstod.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\fiopen.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\nomemory.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\xwctomb.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\xmbtowc.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\xstrcoll.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\iostream.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\wiostrea.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\wlocale.obj", progress_category="sdk"),
            LibObject(Matching, "libcpmt", "build\\intel\\mt_obj\\xlocale.obj", progress_category="sdk"),
        ],
    },
    {
        "lib": "LHFileLib",
        "static_library": True,
        "title": "LHFileLib",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            Object(Matching, "Lionhead/LHFile/ver3.0/LHFile.cpp", progress_category="sdk", extra_cflags=cflags_lhfile_gold),
            Object(Matching, "Lionhead/LHFile/ver3.0/LHOSFile.cpp", progress_category="sdk", extra_cflags=cflags_lhfile_gold),
            Object(Matching, "zlib/compress.c", progress_category="sdk"),
            Object(Matching, "zlib/uncompr.c", progress_category="sdk"),
            Object(Matching, "Lionhead/LHFile/ver3.0/LHParseFile.cpp", progress_category="sdk", extra_cflags=cflags_lhfile_gold),
            Object(Matching, "Lionhead/LHFile/ver3.0/Version.cpp", progress_category="sdk", extra_cflags=cflags_lhfile_gold),
            Object(Matching, "zlib/deflate.c", progress_category="sdk"),
            Object(Matching, "zlib/inflate.c", progress_category="sdk"),
            Object(Matching, "zlib/zutil.c", progress_category="sdk"),
            Object(Matching, "zlib/adler32.c", progress_category="sdk"),
            Object(Matching, "zlib/trees.c", progress_category="sdk"),
            Object(Matching, "zlib/infblock.c", progress_category="sdk"),
            Object(Matching, "zlib/infcodes.c", progress_category="sdk"),
            Object(Matching, "zlib/inftrees.c", progress_category="sdk"),
            Object(Matching, "zlib/infutil.c", progress_category="sdk"),
            Object(Matching, "zlib/inffast.c", progress_category="sdk"),
            Object(Matching, "Lionhead/LHFile/ver3.0/BitmapInfo.cpp", progress_category="sdk", extra_cflags=cflags_lhfile_gold),
        ],
    },
    {
        "lib": "dinput",
        "static_library": True,
        "title": "dinput",
        "imports": ["DINPUT.dll"],
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            # 1.00 took an earlier SDK's dinput.lib, whose object differs.
            LibObject(NonMatching, "dinput", "obj\\i386\\dilib1.obj", progress_category="sdk"),
            LibObject(Matching, "dinput", "obj\\i386\\dilib3.obj", progress_category="sdk"),
        ],
    },
    {
        "lib": "libcmt",
        "static_library": True,
        "title": "LIBCMT",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\fpinit.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\typinfo.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\onexit.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\sprintf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\ftol.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\rtti.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\toupper.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcscat.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\xtow.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\purevirt.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\memmove.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsncpy.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcslen.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\swprintf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\new.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\atox.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\malloc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\free.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_ctype.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\sscanf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_wctype.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\rename.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\unlink.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\getenv.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\stricmp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fprintf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fopen.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fclose.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\chkstk.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcscmp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\ieeemisc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\asin.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fread.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fwrite.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\acos.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\asctime.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\localtim.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\time.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\pow.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\lldiv.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fscanf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fgetc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\vsprintf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\qsort.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\87fmod.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\ceil.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\bsearch.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsstr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\trnsctrl.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\exsup.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fgets.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\splitpat.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wtox.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\rand.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fseek.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ftell.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fputs.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\floor.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\stdexcpt.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\throw.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strcspn.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\memchr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\lconv.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strtol.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\dosmap.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strncpy.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strncmp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strchr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\calloc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\printf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strtok.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\atof.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\swscanf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strstr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\tolower.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsncmp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\towlower.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\abort.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\chmod.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\realloc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\slbeep.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strrchr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\ieee87.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ulldiv.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\llmul.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\crt0dat.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\crt0init.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\llshr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\llshl.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\llrem.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mkdir.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fputc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ungetc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fgetpos.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fsetpos.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\setvbuf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fflush.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsncat.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wincrt0.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strlen.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ehprolog.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\memcpy.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\memcmp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\setlocal.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\memset.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_file.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fputwc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ungetwc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fgetwc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mlock.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\nlsdata2.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\a_map.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\isctype.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strtod.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ctype.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\nlsdata1.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strftime.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\cmiscdat.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\a_cmp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fp8.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\testfdiv.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\cvt.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strcmp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\msize.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_flsbuf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\output.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\exsup3.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\xtoa.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\woutput.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_newmode.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\handler.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\heapinit.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\sbheap.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\input.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\iswctype.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mbsnbico.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wtombenv.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_sftbuf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_open.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\stream.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\close.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_freebuf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\ldexp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\util.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\fpexcept.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\fpctrl.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\87disp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\genexcep.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\common.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_filbuf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\read.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\write.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\timeset.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\tidtable.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\tzset.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\gmtime.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\dtoxtime.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\87tran.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\powhlp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\87cdisp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\adj_fdiv.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\frnd.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\frame.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\lowhelpr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\hooks.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mbctype.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mbsnbcpy.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\lseek.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ioinit.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strcat.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\unhandld.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\cfin.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\winput.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\w_map.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\winsig.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\crt0msg.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_getbuf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ftelli64.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fseeki64.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\commit.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\winxfltr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wincmdln.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\stdenvp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\stdargv.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\a_env.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\inittime.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\initnum.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\initmon.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\initctyp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\initcoll.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strpbrk.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\nlsdata3.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\getqloc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\closeall.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_flswbuf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wctomb.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_filwbuf.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mbtowc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\a_str.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\huge.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\intrncvt.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_fptostr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\cfout.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\crt0fp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\isatty.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ullrem.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\w_str.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\setenv.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\open.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\osfinfo.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\matherr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\87except.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\validate.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\strgtold.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcstombs.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ncommode.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\crtmbox.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\lseeki64.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ismbbyte.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\inithelp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\days.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strnicmp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\mantold.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\x10fout.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mbschr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strdup.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\chsize.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\tenpow.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\constpow.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\txtmode.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\w_loc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\a_loc.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\setmode.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsdup.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsicmp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\flength.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fileno.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsnicmp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\chdir.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strlwr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\getpid.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ehvecdtr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strspn.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcschr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsrchr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcspbrk.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsspn.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ehvecctr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\clock.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\longjmp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\setjmp3.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mbtoupr.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\sehsupp.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\typname.obj", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\undname.obj", progress_category="sdk"),
        ],
    },
    {
        "lib": "LHLib",
        "static_library": True,
        "title": "LHLib",
        "compiler_version": lhlib_compiler_version,
        "cflags": cflags_lhlib,
        "progress_category": "game",
        "objects": [
            # TODO(#298): It's likely that LH3DLib was compiled with `/Gr` that sets __thiscall as __fastcall (e.g. first argument is in edx)
            Object(Matching, "Lionhead/LHLib/ver5.0/LHUtils.cpp", progress_category="sdk"),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHSystem.cpp", progress_category="sdk", extra_cflags=["/GX"], pch=lhlib_pch),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHWin.cpp", progress_category="sdk", extra_cflags=["/GX"], pch=lhlib_pch),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHKeyBoard.cpp", progress_category="sdk", pch=lhlib_pch),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHMem.cpp", progress_category="sdk"),
            Object(NonMatching, "Lionhead/LHLib/ver5.0/LHScreen.cpp", progress_category="sdk", extra_cflags=["/GX"]),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHMemoryLeak.cpp", progress_category="sdk", extra_cflags=["/GX"], pch=lhlib_pch),
            Object(NonMatching, "Lionhead/LHLib/ver5.0/LHDrawLine.cpp", progress_category="sdk"),
            Object(NonMatching, "Lionhead/LHLib/ver5.0/LHDraw.cpp", progress_category="sdk"),
            Object(NonMatching, "Lionhead/LHLib/ver5.0/LHDrawSprite.cpp", progress_category="sdk"),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHDrawScaledSprite.cpp", progress_category="sdk"),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHSurface.cpp", progress_category="sdk"),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHText.cpp", progress_category="sdk"),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHHeap2.cpp", progress_category="sdk", extra_cflags=["/GX", "/GR-"]),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHMouse.cpp", progress_category="sdk", extra_cflags=["/GX"]),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHScript.cpp", progress_category="sdk", extra_cflags=["/GX", "/Ob0"]),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHSpriteList.cpp", progress_category="sdk"),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHFlic.cpp", progress_category="sdk"),
            Object(NonMatching, "Lionhead/LHLib/ver5.0/LHSelfMod.cpp", progress_category="sdk"),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHConvert.cpp", progress_category="sdk"),
            Object(Matching, "Lionhead/LHLib/ver5.0/LHSprite.cpp", progress_category="sdk"),
        ],
    },
    {
        "lib": "slim",
        "static_library": True,
        "title": "slim",
        "compiler_version": lhlib_compiler_version,
        "cflags": cflags_lhlib,
        "progress_category": "game",
        "objects": [
            Object(Matching, "Lionhead/LHLib/ver5.0/TbIME.cpp", progress_category="sdk", extra_cflags=["/GX"]),
            Object(Matching, "Lionhead/LHLib/ver5.0/TbIMEImpl.cpp", progress_category="sdk", extra_cflags=["/GX", "/GR-"]),
        ],
    },
    {
        "lib": "LH3DLib",
        "static_library": True,
        "title": "LH3DLib",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DFragMesh.cpp", pch=True, extra_cflags=["/GX"]),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DSmoke.cpp", extra_cflags=["/GX"]),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LHMatrix.cpp"),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/PhysOb.cpp"),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DIsland.cpp", extra_cflags=["/GX"], pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DMesh.cpp", extra_cflags=["/GX"], pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DObject.cpp", extra_cflags=["/GX", "/GR-"], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DTech.cpp", pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DDivers.cpp", extra_cflags=["/GX"], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DRender.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DText.cpp", extra_cflags=["/GX"], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DWeather.cpp", extra_cflags=["/GX"], pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DTexture.cpp", extra_cflags=["/GX"], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DLine.cpp", extra_cflags=["/Gy"] if config.version == "BW1W100" else [], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DAnimation.cpp", extra_cflags=cflags_lh3d_animation, pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LandCell.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/Route.cpp", extra_cflags=cflags_route_planner, pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LightSheet.cpp", extra_cflags=["/GX"], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DZSorter.cpp", extra_cflags=["/Gy"] if config.version == "BW1W100" else [], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DStorm.cpp", extra_cflags=["/GX", "/GR-"], pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DSprite.cpp", pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DMath.cpp"),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DMenu.cpp", extra_cflags=["/GR-"], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DVideo.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DMem.cpp"),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DWay.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/Font.cpp", extra_cflags=["/GX"]),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LHVideoPlayer.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DHair.cpp", extra_cflags=["/GX", "/Gy"] if config.version == "BW1W100" else ["/GX"], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/Leash.cpp"),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DObjectCollide.cpp", extra_cflags=["/Gy"] if config.version == "BW1W100" else []),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DPrimitive.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DVRAMTex.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/CAnim.cpp"),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DHand.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/RPFollow.cpp", extra_cflags=["/GX", *cflags_route_planner], pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/MeshIntersect.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/CollideBox.cpp", pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DBoundingBox.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/RPAvoid.cpp", extra_cflags=cflags_route_planner, pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DSky.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/SnowCover.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/DynamicLightAndShadow.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DCamera.cpp", pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/RPlan.cpp", extra_cflags=["/GX", *cflags_route_planner], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LHPoint.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DFade.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DSRAMTex.cpp", extra_cflags=["/GX"]),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DLandscape.cpp", extra_cflags=["/GX"], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DDynamicShadow.cpp", extra_cflags=["/GX"], pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LandBlock.cpp", extra_cflags=["/GX"], pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DWater.cpp", pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DPolygonIsland.cpp", extra_cflags=["/GX", "/GR-"], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DCT.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DSubMesh.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LHIlib.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DShadow.cpp", extra_cflags=["/GX"], pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/SRTextured.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DCitadel.cpp", extra_cflags=["/GR-"], pch=True),
            LH3DLibObject(NonMatching, "Lionhead/LH3DLib/development/LH3DEye.cpp", pch=True),
            LH3DLibObject(Matching, "Lionhead/LH3DLib/development/LH3DVB.cpp", pch=True),
        ],
    },
    {
        "lib": "GameSpy",
        "static_library": True,
        "title": "GameSpy SDK",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            GameSpyObject(Matching, "GameSpy/Peer/peerMain.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/CEngine/gserver.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/Chat/chatMain.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/darray.c", progress_category="sdk", extra_cflags=["/D_NO_NOPORT_H_"]),
            GameSpyObject(Matching, "GameSpy/Peer/peerCallbacks.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/Peer/peerOperations.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/nonport.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/Peer/peerRand.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/Peer/peerCEngine.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/Peer/peerRooms.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/Peer/peerPing.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/Peer/peerPlayers.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/queryreporting/gqueryreporting.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/Peer/peerGlobalCallbacks.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/Peer/peerMangle.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/md5c.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/hashtable.c", progress_category="sdk", extra_cflags=["/D_NO_NOPORT_H_"]),
            GameSpyObject(Matching, "GameSpy/Chat/chatSocket.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/Chat/chatCallbacks.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/Chat/chatChannel.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/Chat/chatHandlers.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/CEngine/gserverlist.c", progress_category="sdk"),
            GameSpyObject(Matching, "GameSpy/pinger/pingerMain.c", progress_category="sdk"),
        ],
    },
    {
        "lib": "dxguid",
        "static_library": True,
        "title": "dxguid",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            # 1.30 took a later SDK's dxguid.lib, and 1.00's link kept only the GUIDs it used.
            LibObject(NonMatching, "dxguid", "obj\\i386\\dxguid.obj", progress_category="sdk"),
        ],
    },
    {
        "lib": "LHJpeg",
        "static_library": True,
        "title": "LHJpeg (libjpeg)",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            Object(Matching, "Lionhead/LHLib/ver5.0/LHJpeg.cpp", progress_category="sdk", extra_cflags=["/GR-"]),
            Object(Matching, "jpeg/jcapimin.c", progress_category="sdk"),
            Object(Matching, "jpeg/jerror.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdatadst.c", progress_category="sdk"),
            Object(Matching, "jpeg/jcparam.c", progress_category="sdk"),
            Object(Matching, "jpeg/jcapistd.c", progress_category="sdk"),
            Object(Matching, "jpeg/jmemmgr.c", progress_category="sdk"),
            Object(Matching, "jpeg/jcomapi.c", progress_category="sdk"),
            Object(Matching, "jpeg/jcmarker.c", progress_category="sdk"),
            Object(Matching, "jpeg/jcinit.c", progress_category="sdk"),
            Object(Matching, "jpeg/jmemnobs.c", progress_category="sdk"),
            Object(Matching, "jpeg/jutils.c", progress_category="sdk"),
            Object(Matching, "jpeg/jcmainct.c", progress_category="sdk"),
            Object(Matching, "jpeg/jccoefct.c", progress_category="sdk"),
            Object(Matching, "jpeg/jchuff.c", progress_category="sdk"),
            Object(Matching, "jpeg/jcphuff.c", progress_category="sdk"),
            Object(Matching, "jpeg/jcdctmgr.c", progress_category="sdk"),
            Object(Matching, "jpeg/jcprepct.c", progress_category="sdk"),
            Object(Matching, "jpeg/jcsample.c", progress_category="sdk"),
            Object(Matching, "jpeg/jccolor.c", progress_category="sdk"),
            Object(Matching, "jpeg/jcmaster.c", progress_category="sdk"),
            Object(Matching, "jpeg/jfdctint.c", progress_category="sdk"),
            Object(Matching, "jpeg/jfdctfst.c", progress_category="sdk"),
            Object(Matching, "jpeg/jfdctflt.c", progress_category="sdk"),
            # Creature Isle also links the decompression side.
            Object(Matching, "jpeg/jdapimin.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdapistd.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdatasrc.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdinput.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdmarker.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdmaster.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdmainct.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdcoefct.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdhuff.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdphuff.c", progress_category="sdk"),
            Object(Matching, "jpeg/jddctmgr.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdpostct.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdsample.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdcolor.c", progress_category="sdk"),
            Object(Matching, "jpeg/jdmerge.c", progress_category="sdk"),
            Object(Matching, "jpeg/jquant2.c", progress_category="sdk"),
            Object(Matching, "jpeg/jquant1.c", progress_category="sdk"),
            Object(Matching, "jpeg/jidctint.c", progress_category="sdk"),
            Object(Matching, "jpeg/jidctfst.c", progress_category="sdk"),
            Object(Matching, "jpeg/jidctflt.c", progress_category="sdk"),
            Object(Matching, "jpeg/jidctred.c", progress_category="sdk"),
        ],
    },
    {
        "lib": "LHRedirectFileAccess",
        "static_library": True,
        "title": "LHRedirectFileAccess",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            Object(Matching, "Lionhead/LHRedirectFileAccess/LHRedirectFileAccess.cpp", progress_category="sdk"),
        ],
    },
    {
        "lib": "libcimt",
        "static_library": True,
        "title": "LIBCIMT",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\_ios.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\fstream.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\istrget.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\filebuf.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\ostrput.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\mtlock.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\_iostrea.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\filebuf1.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\streamb1.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\istream.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\streamb.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\ostream.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\ostrptr.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\ostruint.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\ofstream.obj", progress_category="sdk"),
            LibObject(Matching, "libcimt", "build\\intel\\mt_obj\\ostrint.obj", progress_category="sdk"),
        ],
    },
    {
        "lib": "libircmt",
        "static_library": True,
        "title": "LIBIRCMT",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            LibObject(Matching, "libircmt", "cpu_disp_mt.obj", progress_category="sdk"),
        ],
    },
    {
        "lib": "amaths",
        "static_library": True,
        "title": "AMaths",
        "compiler_version": config.linker_version,
        "cflags": cflags_runblack,
        "progress_category": "game",
        "objects": [
            LibObject(Matching, "amaths", ".\\Release\\AMaths.obj", progress_category="sdk"),
        ],
    },
    {
        "lib": "LHAudio",
        "compiler_version": lhaudio_compiler_version,
        "cflags": cflags_lhaudio,
        "progress_category": "sdk",
        "objects": [
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioAtmos.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioBank.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioDebug.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioErrors.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioHeap.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioListener.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioMidi.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/MPGAudioDecoder.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioMusic.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioRedbook.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioRegistry.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioSample.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioSystem.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/LHAudioWave.cpp"),
            AudioObject(Matching, "Lionhead/LHAudio/ver7.0/Version.cpp"),
            # LHFile ver3.0, built with asserts, linked from its static library.
            Object(Matching, "LHAudio/LHFile/ver3.0/LHFile.cpp", source="Lionhead/LHFile/ver3.0/LHFile.cpp", cflags=cflags_lhfile_audio),
            Object(Matching, "LHAudio/LHFile/ver3.0/LHOSFile.cpp", source="Lionhead/LHFile/ver3.0/LHOSFile.cpp", cflags=cflags_lhfile_audio),
            Object(Matching, "LHAudio/LHFile/ver3.0/Version.cpp", source="Lionhead/LHFile/ver3.0/Version.cpp", cflags=cflags_lhfile_audio),
            Object(Matching, "LHAudio/zlib/uncompr.c", source="zlib/uncompr.c", cflags=cflags_zlib_audio, progress_category="sdk"),
            Object(Matching, "LHAudio/zlib/inflate.c", source="zlib/inflate.c", cflags=cflags_zlib_audio, progress_category="sdk"),
            Object(Matching, "LHAudio/zlib/infblock.c", source="zlib/infblock.c", cflags=cflags_zlib_audio, progress_category="sdk"),
            Object(Matching, "LHAudio/zlib/adler32.c", source="zlib/adler32.c", cflags=cflags_zlib_audio, progress_category="sdk"),
            Object(Matching, "LHAudio/zlib/zutil.c", source="zlib/zutil.c", cflags=cflags_zlib_audio, progress_category="sdk"),
            Object(Matching, "LHAudio/zlib/infcodes.c", source="zlib/infcodes.c", cflags=cflags_zlib_audio, progress_category="sdk"),
            Object(Matching, "LHAudio/zlib/inftrees.c", source="zlib/inftrees.c", cflags=cflags_zlib_audio, progress_category="sdk"),
            Object(Matching, "LHAudio/zlib/infutil.c", source="zlib/infutil.c", cflags=cflags_zlib_audio, progress_category="sdk"),
            Object(Matching, "LHAudio/zlib/inffast.c", source="zlib/inffast.c", cflags=cflags_zlib_audio, progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\delete.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\new.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\trnsctrl.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\exsup.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\rand.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\time.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\crt0dat.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\fpinit.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\free.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\sprintf.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\malloc.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\onexit.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\toupper.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\fread.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\fclose.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\fopen.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\wcscat.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strncat.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\pow.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\atox.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\_ctype.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\llmul.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\ftol.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\thread.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strrchr.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\dllcrt0.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strncpy.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\calloc.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\frame.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\lowhelpr.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\tidtable.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\hooks.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\dtoxtime.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\mlock.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\fp8.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\testfdiv.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\cvt.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\heapinit.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\sbheap.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\exsup3.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\_flsbuf.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\output.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\handler.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\realloc.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\msize.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\setlocal.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\a_map.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\isctype.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\_file.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\_filbuf.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\read.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\close.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\_freebuf.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\fflush.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\_open.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\stream.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\87tran.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\87disp.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\genexcep.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\common.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\powhlp.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\dosmap.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\winxfltr.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\ioinit.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\stdenvp.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\stdargv.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\a_env.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\dllmain.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\crt0msg.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\memset.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\unhandld.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\validate.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strcmp.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\abort.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\tzset.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\ieee87.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\tolower.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\intrncvt.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\_fptostr.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\cfout.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strcat.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strlen.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\crt0fp.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strtol.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strchr.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strstr.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strncmp.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\chkstk.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\lseek.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\write.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\_getbuf.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\isatty.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\wctomb.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\ulldiv.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\ullrem.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\inittime.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\initnum.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\initmon.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\initctyp.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strcspn.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strpbrk.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\getqloc.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\a_str.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\closeall.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\osfinfo.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\commit.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\open.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\adj_fdiv.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\87except.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\util.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\frnd.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\ieeemisc.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\mbctype.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\crtmbox.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\winsig.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\getenv.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\mantold.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\strgtold.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\x10fout.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strftime.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\inithelp.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\lconv.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\w_str.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\xtoa.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\stricmp.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strnicmp.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\chsize.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\fpexcept.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\fpctrl.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\ldexp.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\mbsnbico.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\wtombenv.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\tenpow.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\w_loc.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\a_loc.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\setmode.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\a_cmp.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\setenv.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\mbschr.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strdup.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\strupr.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libc", "build\\intel\\st_obj\\strupr.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\timeset.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\crt0init.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\cmiscdat.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\ctype.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\nlsdata1.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\days.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\constpow.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\_newmode.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\nlsdata2.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\nlsdata3.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\ncommode.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\txtmode.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\memcpy.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "build\\intel\\mt_obj\\memmove.obj", module="LHAudio", progress_category="sdk"),
            LibObject(Matching, "libcmt64", "..\\build\\intel\\mt_obj\\matherr.obj", module="LHAudio", progress_category="sdk"),
        ],
    },
    {
        "lib": "LHLog",
        "compiler_version": lhlog_compiler_version,
        "cflags": cflags_lhlog,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "Lionhead/LHLog/ver4.0/ErrorCodes.cpp", pch=lhlog_pch),
            Object(NonMatching, "Lionhead/LHLog/ver4.0/LHAssert.cpp", pch=lhlog_pch),
            Object(Matching, "Lionhead/LHLog/ver4.0/LHDebugStack.cpp", pch=lhlog_pch),
            Object(Matching, "Lionhead/LHLog/ver4.0/LHGenLog.cpp", pch=lhlog_pch),
            Object(Matching, "Lionhead/LHLog/ver4.0/LHLogProps.cpp", pch=lhlog_pch),
            Object(Matching, "Lionhead/LHLog/ver4.0/LHVersion.cpp", pch=lhlog_pch),
            Object(Matching, "Lionhead/LHLog/ver4.0/LogUtils.cpp", pch=lhlog_pch),
            # libcmt_lhlog: SP4's libcmt in 1.00 and 1.10, Visual Studio .NET 2002's in 1.20.
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\new.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\fclose.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\fflush.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\fprintf.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\fopen.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\chkstk.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\delete.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\sprintf.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\splitpat.obj", module="LHLog", progress_category="sdk"),
            # exsup.obj defines __except_list for the EH and SEH frames.
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\exsup.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\exsup3.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strstr.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\onexit.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\wcslen.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\wcscat.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\_ctype.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\fpinit.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\vsprintf.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strncpy.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\wcsncpy.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", lhlog_eh + "trnsctrl.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\ftol.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\unlink.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\fputs.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\getpid.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\free.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\thread.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\malloc.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\atox.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\crt0dat.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\sscanf.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", lhlog_eh + "ehvecctr.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", lhlog_eh + "ehvecdtr.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\rand.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\dllcrt0.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\_file.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\close.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\_freebuf.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\commit.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\write.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\mlock.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\_sftbuf.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\output.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\_open.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\stream.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\_flsbuf.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\mbctype.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\mbsnbcpy.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strlen.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strchr.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\realloc.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\msize.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\isctype.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\fp8.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\testfdiv.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\cvt.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", lhlog_eh + "frame.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", lhlog_eh + "lowhelpr.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\tidtable.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", lhlog_eh + "hooks.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\dosmap.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\fwrite.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\heapinit.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\sbheap.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\calloc.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\winxfltr.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\handler.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\llmul.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\input.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\ioinit.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\stdenvp.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\stdargv.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\a_env.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\crt0msg.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\closeall.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\osfinfo.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\lseek.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\isatty.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\wctomb.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\ulldiv.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\ullrem.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\open.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\_getbuf.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\a_map.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\a_str.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\memcpy.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\ieee87.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\tolower.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\intrncvt.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\_fptostr.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\cfout.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strcat.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\memset.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\memmove.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\crt0fp.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", lhlog_eh + "unhandld.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", lhlog_eh + "validate.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strcmp.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\abort.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strtol.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strncmp.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\mbtowc.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\llshl.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\_filbuf.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\ungetc.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\crtmbox.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\chsize.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\read.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\winsig.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\mantold.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\strgtold.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\x10fout.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\toupper.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strcspn.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strpbrk.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\setmode.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\tenpow.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\stricmp.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strnicmp.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strdup.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\crt0init.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\ctype.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\nlsdata1.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\cmiscdat.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\constpow.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\_newmode.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\ncommode.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\nlsdata2.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\txtmode.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\strftime.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\timeset.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\days.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "..\\build\\intel\\mt_obj\\ftol2.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\sehprolg.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\setlocal.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\lseeki64.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\initcrit.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\ulldvrm.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\inittime.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\initnum.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\initmon.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\memcmp.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\resetstk.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\seccinit.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\secfail.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\convrtcp.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\_stricmp.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\_strnicm.obj", module="LHLog", progress_category="sdk"),
            LibObject(Matching, "libcmt_lhlog", "build\\intel\\mt_obj\\seccook.obj", module="LHLog", progress_category="sdk"),
        ],
    },
    {
        "lib": "LHMultiplayer",
        "compiler_version": config.linker_version,
        "cflags": cflags_base,
        "progress_category": "sdk",
        "objects": [
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHChannel.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHConnection.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHConnectionServer.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHDatabase.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHFileDownload.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHHttp.cpp"),
            MultiplayerObject(NonMatching, "Lionhead/LHMultiplayer/ver4.0/LHLobby.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHLobbyServer.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHMail.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHMessageServer.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHMPPacketSave.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHNetErrors.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHNetEvent.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHNetTypes.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHNetUser.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHNetUtils.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHPacketisableObject.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHPlayer.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHPOP3.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHSerial.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHServerListener.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHSession.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHSNMP.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHSocket.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHTCPServerListener.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHTransport.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/LHTransportInfo.cpp"),
            MultiplayerObject(Matching, "Lionhead/LHMultiplayer/ver4.0/Version.cpp"),

            Object(Matching, "LHMultiplayer/delayimp/delayhlp.cpp", source="delayimp/delayhlp.cpp", cflags=cflags_delayimp),

            Object(Matching, "LHMultiplayer/zlib/uncompr.c", source="zlib/uncompr.c", extra_cflags=["/Za", "/UVERSION_BW1W100"]),
            Object(Matching, "LHMultiplayer/zlib/compress.c", source="zlib/compress.c", extra_cflags=["/Za", "/UVERSION_BW1W100"]),
            Object(Matching, "LHMultiplayer/zlib/inflate.c", source="zlib/inflate.c", extra_cflags=["/Za", "/UVERSION_BW1W100"]),
            Object(Matching, "LHMultiplayer/zlib/deflate.c", source="zlib/deflate.c", extra_cflags=["/Za", "/UVERSION_BW1W100"]),
            Object(Matching, "LHMultiplayer/zlib/infblock.c", source="zlib/infblock.c", extra_cflags=["/Za", "/UVERSION_BW1W100"]),
            Object(Matching, "LHMultiplayer/zlib/adler32.c", source="zlib/adler32.c", extra_cflags=["/Za", "/UVERSION_BW1W100"]),
            Object(Matching, "LHMultiplayer/zlib/zutil.c", source="zlib/zutil.c", extra_cflags=["/Za", "/UVERSION_BW1W100"]),
            Object(Matching, "LHMultiplayer/zlib/trees.c", source="zlib/trees.c", extra_cflags=["/Za", "/UVERSION_BW1W100"]),
            Object(Matching, "LHMultiplayer/zlib/infcodes.c", source="zlib/infcodes.c", extra_cflags=["/Za", "/UVERSION_BW1W100"]),
            Object(Matching, "LHMultiplayer/zlib/inftrees.c", source="zlib/inftrees.c", extra_cflags=["/Za", "/UVERSION_BW1W100"]),
            Object(Matching, "LHMultiplayer/zlib/infutil.c", source="zlib/infutil.c", extra_cflags=["/Za", "/UVERSION_BW1W100"]),
            Object(Matching, "LHMultiplayer/zlib/inffast.c", source="zlib/inffast.c", extra_cflags=["/Za", "/UVERSION_BW1W100"]),

            MultiplayerGameSpyObject(Matching, "GameSpy/Peer/peerMain.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/gcdkey/gcdkeyc.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Peer/peerCallbacks.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Peer/peerOperations.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/nonport.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Peer/peerRand.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Chat/chatMain.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Peer/peerCEngine.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Peer/peerRooms.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Peer/peerPing.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Peer/peerPlayers.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/queryreporting/gqueryreporting.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Peer/peerGlobalCallbacks.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Peer/peerMangle.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/CEngine/gserver.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/md5c.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/CEngine/gserverlist.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/darray.c", extra_cflags=["/D_NO_NOPORT_H_"]),
            MultiplayerGameSpyObject(Matching, "GameSpy/Chat/chatSocket.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Chat/chatCallbacks.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Chat/chatChannel.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/Chat/chatHandlers.c"),
            MultiplayerGameSpyObject(Matching, "GameSpy/hashtable.c", extra_cflags=["/D_NO_NOPORT_H_"]),
            MultiplayerGameSpyObject(Matching, "GameSpy/pinger/pingerMain.c"),

            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\purevirt.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\trnsctrl.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\exsup.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\delete.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ehvecdtr.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strncpy.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ehvecctr.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\free.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\malloc.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\new.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsncpy.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\rand.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\onexit.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\fpinit.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\ftol.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\sprintf.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\time.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fclose.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fread.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fopen.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\sscanf.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strstr.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ftell.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fseek.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fwrite.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\chkstk.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strncmp.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strlwr.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\atox.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_wctype.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcscat.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fprintf.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strftime.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\gmtime.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcslen.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\calloc.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_ctype.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\toupper.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcscmp.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\tolower.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mktime.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\tzset.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\putenv.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\dllcrt0.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\frame.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\lowhelpr.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\tidtable.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\hooks.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\exsup3.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\heapinit.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\sbheap.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mlock.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\handler.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\crt0dat.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\realloc.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\msize.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fp8.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\testfdiv.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\cvt.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_flsbuf.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\output.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\dtoxtime.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_file.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\close.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_freebuf.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fflush.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_filbuf.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\read.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\memcpy.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_open.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\stream.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\input.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strlen.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strchr.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\dosmap.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ioinit.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\lseek.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\write.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strcat.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\a_map.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\setlocal.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\isctype.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\llmul.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\iswctype.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_sftbuf.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\stricmp.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\memset.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\localtim.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strcmp.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\getenv.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wsetenv.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\setenv.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\stdenvp.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\stdargv.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\a_env.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\dllmain.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\crt0msg.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\unhandld.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\validate.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\memmove.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\winxfltr.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\abort.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strtol.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\ieee87.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\intrncvt.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_fptostr.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\cfout.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\crt0fp.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_getbuf.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\isatty.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wctomb.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ulldiv.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ullrem.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\closeall.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\osfinfo.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\commit.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\open.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mbtowc.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\llshl.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ungetc.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\inittime.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\initnum.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\initmon.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\initctyp.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\initcoll.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strcspn.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strpbrk.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\getqloc.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\a_str.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\w_str.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mbsnbico.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wtombenv.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mbtowenv.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcschr.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsnicol.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsdup.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mbschr.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strdup.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\mbctype.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\crtmbox.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\winsig.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\mantold.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\strgtold.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\x10fout.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\chsize.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\inithelp.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\lconv.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\xtoa.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strnicmp.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\a_cmp.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\w_cmp.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\wcsnicmp.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\tenpow.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\setmode.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\w_loc.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\a_loc.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\towlower.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\w_map.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\flength.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\fileno.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\unlink.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\clock.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\atof.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libc", "build\\intel\\st_obj\\atof.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\qsort.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\vsprintf.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\strtok.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libc", "build\\intel\\st_obj\\strtok.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\cfin.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libc", "..\\build\\intel\\st_obj\\cfin.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\timeset.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\crt0init.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\cmiscdat.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ctype.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\nlsdata1.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\days.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "..\\build\\intel\\mt_obj\\constpow.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\_newmode.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\nlsdata2.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\ncommode.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\nlsdata3.obj", module="LHMultiplayer", progress_category="sdk"),
            LibObject(Matching, "libcmt", "build\\intel\\mt_obj\\txtmode.obj", module="LHMultiplayer", progress_category="sdk"),
        ],
    },
    {
        "lib": "LHDialog",
        "compiler_version": config.linker_version,
        "cflags": cflags_lhdialog,
        "progress_category": "sdk",
        "objects": [
            Object(NonMatching, "Lionhead/LHDialogLib/version_1.0/LHCameraParamsDialog.cpp", pch=lhdialog_pch),
            Object(NonMatching, "Lionhead/LHDialogLib/version_1.0/LHDialogLib.cpp", pch=lhdialog_pch),
            Object(NonMatching, "Lionhead/LHDialogLib/version_1.0/LHEditDialog.cpp", pch=lhdialog_pch),
            Object(NonMatching, "Lionhead/LHDialogLib/version_1.0/LHEditDialogSizable.cpp", pch=lhdialog_pch),
            Object(NonMatching, "Lionhead/LHDialogLib/version_1.0/LHProgressDialog.cpp", pch=lhdialog_pch),
            Object(NonMatching, "Lionhead/LHDialogLib/version_1.0/LHSystemSpecDialog.cpp", pch=lhdialog_pch),
            Object(NonMatching, "Lionhead/LHDialogLib/version_1.0/LHSystemSpecSummaryDialog.cpp", pch=lhdialog_pch),
            # The rest is Microsoft's code, not Lionhead's: objects the DLL took from the MFC and CRT static
            # libraries, mfcs42d.lib and msvcrtd.lib. They are copied out and linked as they are, never
            # decompiled. The third argument is the object's path inside the .lib, as `llvm-ar t` lists it
            # (MFC's all start with $DLLD.W\).
            # nolib.obj is MFC's nolib.cpp: linker options that forbid the other MFC libraries, and one int,
            # __afxForceEXCLUDE, which afx.h asks the linker for so that those options always apply. The int
            # is all it adds to the DLL: 4 bytes of .bss at 0x1001BCF0. Nothing reads it and the file holds zeros
            # there either way, so the hash passes without it too; it is here because the original has it.
            LibObject(Matching, "mfcs42d", "$DLLD.W\\nolib.obj", module="LHDialog", progress_category="sdk"),
            LibObject(Matching, "mfcs42d", "$DLLD.W\\dllmodul.obj", module="LHDialog", progress_category="sdk"),
            LibObject(Matching, "msvcrtd", "build\\intel\\xdll_obj\\atonexit.obj", module="LHDialog", progress_category="sdk"),
            LibObject(Matching, "mfcs42d", "$DLLD.W\\stdafx.obj", module="LHDialog", progress_category="sdk"),
            # dllsupp.obj defines __except_list for the EH frames; its sections are empty.
            LibObject(Matching, "msvcrtd", "build\\intel\\xdll_obj\\dllsupp.obj", module="LHDialog", progress_category="sdk"),
            LibObject(Matching, "msvcrtd", "build\\intel\\xdll_obj\\crtdll.obj", module="LHDialog", progress_category="sdk"),
            LibObject(Matching, "msvcrtd", "build\\intel\\xdll_obj\\ti_inst.obj", module="LHDialog", progress_category="sdk"),
            LibObject(Matching, "msvcrtd", "build\\intel\\xdll_obj\\cinitexe.obj", module="LHDialog", progress_category="sdk"),
        ],
    },
]


# Where each version's build machine compiled a src/ directory from, as the __FILE__ strings of
# the executable and DLLs spell it (debug new, asserts, logging, MFC's THIS_FILE). Each unit
# compiled from one of these gets:
#   SOURCE_DIRECTORY  that directory with a trailing backslash, which a header next to the unit
#                     puts before its include name for the calls inlined from it
# and, where its project found the released Lionhead headers (LHALL, `headers`) elsewhere than the
# game, its own map of the released headers directory onto that path (cl6_map).
# __FILE__ itself cannot be redefined (C4117) and would name our paths.
class OriginalDirectory:
    def __init__(self, sources, headers=None, relative=(), released=()):
        self.sources = sources
        self.headers = headers or {}
        # Versions whose build passed cl the file names alone, from within the directory.
        self.relative = relative
        # Library directories whose headers the project included from its released headers
        # (`headers`), through that include directory: __FILE__ in them names it.
        self.released = released


# Lionhead's source trees. Each holds the game in Black, every library in
# Libs\LIONHEAD\<library>\<version> and the released headers in Libs\LHALL\RELEASED\Headers.
# The tree each version built each part in: the game, the static libraries built for it, the
# multiplayer DLL, and the rest (LHDLL and the other DLLs), built once and shipped with every version.
SOURCE_TREES = {
    "BW1W100": {"game": r"C:\dev",           "libraries": r"C:\dev",                "multiplayer": r"C:\dev",    "shared": r"C:\dev"},
    "BW1W110": {"game": r"C:\dev",           "libraries": r"C:\dev",                "multiplayer": r"C:\dev",    "shared": r"C:\dev"},
    "BW1WCI":  {"game": r"C:\dev",           "libraries": r"C:\dev",                "multiplayer": r"C:\dev",    "shared": r"C:\dev"},
    "BW1W120": {"game": r"C:\dev\MP",        "libraries": r"C:\dev",                "multiplayer": r"C:\dev\MP", "shared": r"C:\dev"},
    "BW1W130": {"game": r"D:\Work\Games\dd", "libraries": r"C:\dev\branches\P5New", "multiplayer": r"C:\dev\MP", "shared": r"C:\dev"},
}


def game(tree):
    return tree + r"\Black"


def library(name):
    return lambda tree: rf"{tree}\Libs\LIONHEAD\{name}"


def released_headers(tree):
    return tree + r"\Libs\LHALL\RELEASED\Headers"


# Each version's path in `layout` under the tree of its `part`, as its project spelled it: Windows
# ignores case, so each project kept the case it was given, and __FILE__ keeps it too. A spelling
# is the string the binary holds, or str.lower/str.upper; `spelling` applies to every version not
# named.
def paths(layout, part, spelling=None, **spellings):
    result = {}
    for version in VERSIONS:
        path = layout(SOURCE_TREES[version][part])
        spelled = spellings.get(version, spelling) or path
        spelled = spelled(path) if callable(spelled) else spelled
        assert spelled.lower() == path.lower(), f"{version}: {spelled} is not {path}"
        result[version] = spelled
    return result


ORIGINAL_SOURCE_DIRECTORIES = {
    "Black": OriginalDirectory(
        paths(game, "game", BW1W100=r"C:\dev\black", BW1WCI=r"C:\dev\black"),
        headers=paths(released_headers, "game", str.lower, BW1W120=str.upper, BW1W130=None),
    ),
    "Lionhead/LH3DLib/development": OriginalDirectory(
        paths(
            library(r"LH3DLIB\DEVELOPMENT"),
            "libraries",
            BW1W110=r"C:\DEV\Libs\LIONHEAD\LH3DLIB\DEVELOPMENT",
            BW1W120=r"C:\DEV\Libs\LIONHEAD\LH3DLIB\DEVELOPMENT",
            BW1WCI=r"C:\Dev\Libs\LIONHEAD\LH3DLIB\development",
        )
    ),
    "Lionhead/LHDLL/ver1.0": OriginalDirectory(
        paths(library(r"LHDLL\VER1.0"), "shared", r"C:\Dev\LIBS\Lionhead\LHDLL\VER1.0"),
        headers=paths(released_headers, "shared", str.upper),
    ),
    "Lionhead/LHLib/ver5.0": OriginalDirectory(
        paths(
            library(r"lhlib\VER5.0"),
            "libraries",
            BW1W100=r"C:\DEV\Libs\LIONHEAD\lhlib\VER5.0",
            BW1W110=r"C:\Dev\Libs\lionhead\lhlib\VER5.0",
            BW1W120=r"C:\Dev\Libs\lionhead\lhlib\VER5.0",
            BW1WCI=r"C:\Dev\Libs\LIONHEAD\lhlib\VER5.0",
        )
    ),
    "Lionhead/LHAudio/ver7.0": OriginalDirectory(
        paths(library(r"LHAUDIO\VER7.0"), "shared", r"C:\dev\LIBS\LIONHEAD\LHAUDIO\VER7.0", BW1WCI=None),
        headers=paths(released_headers, "shared", str.upper),
        released=("Lionhead/LHFile/ver3.0",),
    ),
    "LHAudio/LHFile/ver3.0": OriginalDirectory(
        paths(library(r"LHFile\VER3.0"), "shared", r"C:\Dev\Libs\LIONHEAD\LHFILE\VER3.0", BW1WCI=None),
        headers=paths(released_headers, "shared", str.upper),
    ),
    "Lionhead/LHDialogLib/version_1.0": OriginalDirectory(
        paths(library(r"LHDialogLib\VERSION 1.0"), "shared", r"C:\Dev\Libs\LIONHEAD\LHDialogLib\VERSION 1.0")
    ),
    # 1.20 rebuilt LHLogR.dll with Visual Studio .NET, which passed the file names alone.
    "Lionhead/LHLog/ver4.0": OriginalDirectory(
        paths(
            library(r"LHLog\VER4.0"),
            "shared",
            r"C:\Dev\Libs\LIONHEAD\LHLog\VER4.0",
            BW1W100=r"C:\dev\libs\LIONHEAD\LHLog\VER4.0",
            BW1W120=None,
            BW1W130=None,
        ),
        headers=paths(
            released_headers,
            "shared",
            r"c:\DEV\LIBS\LHALL\RELEASED\HEADERS",
            BW1W100=str.lower,
            BW1W120=None,
            BW1W130=None,
        ),
        relative=("BW1W120", "BW1W130"),
    ),
    "Lionhead/LHMultiplayer/ver4.0": OriginalDirectory(
        paths(library(r"LHMultiplayer\VER4.0"), "multiplayer")
    ),
}


# A C string literal holding `text`, as a /D value.
def c_string_literal(text):
    return '"' + text.replace("\\", "\\\\") + '"'


# The rest of the checkout (include/, orig/, build/) has no original directory. The compiler gets it
# under this fixed name instead, so every checkout hands it the same path strings. Only the length
# of the strings matters (the memory they take decides some emission orders, such as the order of a
# unit's RTTI COMDATs); this one gives Abode's RTTI its shipped order in 1.10, 1.20 and 1.30.
CL6_CHECKOUT_ROOT = r"C:\Black"


def uses_patched_msvc6(obj):
    compiler = obj.options["compiler_version"] or config.linker_version
    return compiler in config.cl6_compilers and obj.options["compiler_exe"] is None


def add_original_source_paths(libs):
    """Give every unit its original path, so __FILE__ expands to it: the path the patched MSVC 6
    compiles it from (config.cl6_map), or, for a version that built a directory from within it,
    the file name alone, cl running in the unit's directory (cl_dir)."""
    checkout_dirs = {}
    for lib in libs:
        for obj in lib["objects"]:
            if not obj.name.endswith((".c", ".cpp")) or obj.options["compiler_exe"] is not None:
                continue
            directory, _, file_name = obj.name.rpartition("/")
            original = ORIGINAL_SOURCE_DIRECTORIES.get(directory)
            if original is None:
                continue
            relative = config.version in original.relative
            prefix = "" if relative else original.sources[config.version] + "\\"
            defines = {"SOURCE_DIRECTORY": prefix}
            if config.version in original.headers:
                # The project's released headers directory is its own, and holds the released
                # libraries' headers, which it finds there first.
                headers = original.headers[config.version]
                src_root = Path(obj.options["src_dir"] or config.src_dir)
                overrides = {src_root / d: headers for d in original.released}
                if headers != ORIGINAL_SOURCE_DIRECTORIES["Black"].headers[config.version]:
                    overrides[Path(released_headers_directory)] = headers
                if overrides:
                    obj.options["cl6_map"] = overrides
            if relative:
                obj.options["cl_dir"] = Path(obj.options["src_dir"] or config.src_dir) / directory
            elif not (obj.name.endswith(".cpp") and uses_patched_msvc6(obj)):
                # c1.dll and other compilers are not patched: __FILE__ would name the checkout.
                sys.exit(f"{obj.name}: no original path for __FILE__ (cl6_paths patches MSVC 6's C++ only)")
            else:
                source = Path(obj.options["src_dir"] or config.src_dir) / (obj.options["source"] or obj.name)
                checkout_dirs.setdefault(source.parent, set()).add(prefix[:-1])
            obj.options["extra_cflags"] = [
                *obj.options["extra_cflags"],
                *(f"/D{name}={c_string_literal(value)}" for name, value in defines.items()),
            ]
    # The released headers the game included: code inlined from them names the game's copy.
    checkout_dirs.setdefault(Path(released_headers_directory), set()).add(
        ORIGINAL_SOURCE_DIRECTORIES["Black"].headers[config.version]
    )
    for checkout, originals in checkout_dirs.items():
        if len(originals) != 1:
            sys.exit(f"{checkout}: several original directories {sorted(originals)}")
    pairs = sorted(((d, o.pop()) for d, o in checkout_dirs.items()), key=lambda p: -len(p[0].parts))
    config.cl6_map = [*pairs, (Path("."), CL6_CHECKOUT_ROOT)]


add_original_source_paths(config.libs)


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback



# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "Engine Code"),
    *(ProgressCategory(lib["lib"], lib["title"]) for lib in config.libs if lib.get("static_library")),
]
config.progress_base_name = "runblack"
config.progress_modules_name = "DLLs"
config.progress_each_module = True
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
