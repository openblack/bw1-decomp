#include "CreditsRoom.h"

#include <string.h>  /* For _stricmp, memset, strcpy */
#include <windows.h> /* For GetTickCount */

#include <chlasm/AudioSFX.h>
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT */
#include <chlasm/LHSample.h>
#include <Lionhead/LHAudio/ver7.0/LH_AudioSystem.h>         /* For class LH_AudioSystem */
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h>        /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */

#include <Lionhead/LHLog/ver4.0/LHSPrintf.h> /* For LHSPrintfW */

#include "Audio.h"               /* For class GAudio */
#include "ChallengeRoomCamera.h" /* For struct ChallengeRoomCamera */
#include "DialogBoxBase.h"
#include "FrontEnd.h"
#include "Global.h"
#include "HelpSystem.h"
#include "HelpText.h"
#include "HistoryBox.h"
#include "InnerCamera.h"
#include "WorldRoom.h"
#include "ColourConstants.h" /* For White */
#include "Game.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "GameTimeConstants.h"
#include "Temple.h"
#include "WorldRoomCamera.h" /* For enum WORLD_ROOM_DOOR */

int                 CreditsRoom::HistoryPage;
CREDITS_ROOM_SCROLL CreditsRoom::SelectedScroll;
uint32_t            CreditsRoom::NumDidYouKnowSeen[DYK_LAST];
uint32_t            CreditsRoom::NavigationSeen[CREDITS_ROOM_DYK_MAX];
uint32_t            CreditsRoom::CreatureSeen[CREDITS_ROOM_DYK_MAX];
uint32_t            CreditsRoom::VillageLifeSeen[CREDITS_ROOM_DYK_MAX];
uint32_t            CreditsRoom::MiraclesSeen[CREDITS_ROOM_DYK_MAX];
uint32_t            CreditsRoom::MiscSeen[CREDITS_ROOM_DYK_MAX];

bool32_t (*CreditsRoom::ControlSetCallbacks[CREDITS_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreditsScrollCreditsSet,  CreditsScrollNavigationSet,  CreditsScrollCreatureSet,   CreditsScrollVillageLifeSet,
	CreditsScrollMiraclesSet, CreditsScrollMiscalaneusSet, CreditsScrollTextHistorySet};

bool32_t (*CreditsRoom::ControlGetCallbacks[CREDITS_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreditsScrollCreditsGet,  CreditsScrollNavigationGet,  CreditsScrollCreatureGet,   CreditsScrollVillageLifeGet,
	CreditsScrollMiraclesGet, CreditsScrollMiscalaneusGet, CreditsScrollTextHistoryGet};

ControlDescriptionData CreditsRoom::Controls[CREDITS_ROOM_CONTROL_COUNT] = {
	{"LH_SCROLL_LIB01"}, {"LH_SCROLL_LIB02"}, {"LH_SCROLL_LIB03"}, {"LH_SCROLL_LIB04"},
	{"LH_SCROLL_LIB05"}, {"LH_SCROLL_LIB06"}, {"LH_SCROLL_LIB07"},
};

// BW1W120 00dfdde0 BW1M119 01af2f6c
static wchar_t creditsScrollText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00dfdddc BW1M119 01afb398
static LH3DTexture* creditsScrollTexture;
// BW1W120 00e01df8 BW1M119 01afb378
static LH3DMaterial* creditsScrollMaterial;
// BW1W120 00e01e80 BW1M119 01af2f68
static long creditsScrollOffset;
// BW1W120 00e01e84 BW1M119 01af2f64
static unsigned long creditsScrollNumLines;
// BW1W120 00df9ddc BW1M119 01aeef64
static wchar_t navigationScrollText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00df9d18 BW1M119 01afb394
static LH3DTexture* navigationScrollTexture;
// BW1W120 00e01df4 BW1M119 01afb37c
static LH3DMaterial* navigationScrollMaterial;
// BW1W120 00e01e88 BW1M119 01aeef60
static long navigationScrollOffset;
// BW1W120 00e01e8c BW1M119 01aeef5c
static unsigned long navigationScrollNumLines;
// BW1W120 00df5d18 BW1M119 01ae6f54
static wchar_t creatureScrollText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00df5c54 BW1M119 01afb390
static LH3DTexture* creatureScrollTexture;
// BW1W120 00e01df0 BW1M119 01afb374
static LH3DMaterial* creatureScrollMaterial;
// BW1W120 00e01e98 BW1M119 01ae6f50
static long creatureScrollOffset;
// BW1W120 00e01e9c BW1M119 01ae6f4c
static unsigned long creatureScrollNumLines;
// BW1W120 00df1c54 BW1M119 01ae2f4c
static wchar_t villageLifeScrollText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00df1b90 BW1M119 01afb388
static LH3DTexture* villageLifeScrollTexture;
// BW1W120 00e01dec BW1M119 01afb370
static LH3DMaterial* villageLifeScrollMaterial;
// BW1W120 00e01ea0 BW1M119 01ae2f48
static long villageLifeScrollOffset;
// BW1W120 00e01ea4 BW1M119 01ae2f44
static unsigned long villageLifeScrollNumLines;
// BW1W120 00dedb90 BW1M119 01aeaf5c
static wchar_t miraclesScrollText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00dedacc BW1M119 01afb384
static LH3DTexture* miraclesScrollTexture;
// BW1W120 00e01de8 BW1M119 01afb36c
static LH3DMaterial* miraclesScrollMaterial;
// BW1W120 00e01e90 BW1M119 01aeaf58
static long miraclesScrollOffset;
// BW1W120 00e01e94 BW1M119 01aeaf54
static unsigned long miraclesScrollNumLines;
// BW1W120 00de9acc BW1M119 01adef44
static wchar_t miscScrollText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00de9a08 BW1M119 01afb380
static LH3DTexture* miscScrollTexture;
// BW1W120 00e01de4 BW1M119 01afb368
static LH3DMaterial* miscScrollMaterial;
// BW1W120 00e01ea8 BW1M119 01adef40
static long miscScrollOffset;
// BW1W120 00e01eac BW1M119 01adef3c
static unsigned long miscScrollNumLines;
// BW1W120 00de5a08 BW1M119 01adaf3c
static wchar_t historyScrollText[CREDITS_ROOM_TEXT_SIZE];
// BW1W120 00de5a04 BW1M119 01afb38c
static LH3DTexture* historyScrollTexture;
// BW1W120 00e01de0 BW1M119 01afb364
static LH3DMaterial* historyScrollMaterial;
// BW1W120 00e01eb0 BW1M119 01adaf38
static long historyScrollOffset;
// BW1W120 00e01eb4 BW1M119 01adaf34
static unsigned long historyScrollNumLines;
// BW1W120 00e01e48 BW1M119 01afb360
static SubmeshName* creditsScrollSubMesh;
// BW1W120 00e01e4c BW1M119 01afb35c
static SubmeshName* navigationScrollSubMesh;
// BW1W120 00e01e50 BW1M119 01afb358
static SubmeshName* creatureScrollSubMesh;
// BW1W120 00e01e54 BW1M119 01afb354
static SubmeshName* villageLifeScrollSubMesh;
// BW1W120 00e01e58 BW1M119 01afb350
static SubmeshName* miraclesScrollSubMesh;
// BW1W120 00e01e5c BW1M119 01afb34c
static SubmeshName* miscScrollSubMesh;
// BW1W120 00e01e60 BW1M119 01afb348
static SubmeshName* historyScrollSubMesh;

// BW1W120 00c27d7c BW1M119 0196dd2c
static char* signNames[] = {
	"SIGN CONTROL",    //
	"SIGN CREATURE",   //
	"SIGN CREDITS",    //
	"SIGN DIDYOUKNOW", //
	"SIGN HISTORY",    //
	"SIGN MIRACLES",   //
	"SIGN VILLAGE",    //
};

CreditsRoom::CreditsRoom() : PictureRoomBase("Credits Room")
{
	Clear();
	LoadOptionData(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREDITS_ROOM_ENGINE_PATH "creditslo.l3d"
	                                                          : CREDITS_ROOM_ENGINE_PATH "credits.l3d",
	               CREDITS_ROOM_CONTROL_COUNT, ControlSetCallbacks, ControlGetCallbacks, Controls);
	RoomPosition = LHPoint(-123.0f, 0.0f, 0.0f);
	MeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREDITS_ROOM_INIT_PATH "creditslo.l3d"
	                                                      : CREDITS_ROOM_INIT_PATH "credits.l3d";
	LightsName = CREDITS_ROOM_INIT_PATH "credits.glw";
	CameraName = CREDITS_ROOM_INIT_PATH "credits.cam";
	DomeMeshName = CREDITS_ROOM_INIT_PATH "creditsdome.l3d";
	FloorMeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREDITS_ROOM_INIT_PATH "creditsfloorlo.l3d"
	                                                           : CREDITS_ROOM_INIT_PATH "creditsfloor.l3d";
	ExtraMeshName = NULL;
	RoomType = WORLD_ROOM_DOOR_CREDITS;
	CameraZoomMax = 30.0f;
	strcpy(HelpScriptName, "CitadelCreditsRoomHelp");
	CameraFlag = true;
	CameraPoints[0].Set(0.0f, -0.1f, 0.1f);
	CameraPoints[2].Set(0.0f, 0.5f, -1.0f);
	CameraPoints[1].Set(0.0f, 0.1f, 0.1f);
	CameraPoints[3].Set(0.0f, -0.5f, -1.0f);
}

void CreditsRoom::MakeScrollText(LH3DTexture* texture) {}

void CreditsRoom::TriggerIntroCamera(bool snap, Zoomer3d* position, Zoomer3d* focus)
{
	TempleRoom::TriggerIntroCamera(snap, position, focus);
	HistoryPage = 0;
}

void CreditsRoom::PreToolTipProcess()
{
	ToolTipAction = BINDABLE_ACTION_MOVE;
	ToolTipText = HELP_TEXT_TOOLTIP_MOVE;
	ToolTipAlign =
		static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);
	if (camera->HighlightedDoor == WORLD_ROOM_DOOR_CREDITS && MouseState == TEMPLE_ROOM_MOUSE_IDLE)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_41;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
}

void CreditsRoom::Draw()
{
	PictureRoomBase::Draw();

	// BW1W120 00e01e0c BW1M119 0196dd10
	static wchar_t* signTexts[] = {
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_02),
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_03),
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_01),
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_06),
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_07),
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_05),
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_04),
	};
	// BW1W120 00e01e08 BW1M119 016d48e0
	static bool32_t scrollTextsStale = false;
	RotateNameScrolls = true;
	DrawNameScrolls(ARRAY_SIZE(signTexts), CREDITS_ROOM_NAME_SCROLL_FADE, -1, signTexts, NULL, 0.8f, 1.0f);
	RotateNameScrolls = false;
	if (camera->ZoomProgress > CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
	{
		scrollTextsStale = true;
		switch (SelectedScroll)
		{
		case CREDITS_ROOM_SCROLL_CREDITS:
			MakeCreditsText(true);
			break;
		case CREDITS_ROOM_SCROLL_NAVIGATION:
			MakeNavigationText(true);
			break;
		case CREDITS_ROOM_SCROLL_CREATURE:
			MakeCreatureText(true);
			break;
		case CREDITS_ROOM_SCROLL_VILLAGE_LIFE:
			MakeVillageLifeText(true);
			break;
		case CREDITS_ROOM_SCROLL_MIRACLES:
			MakeMiraclesText(true);
			break;
		case CREDITS_ROOM_SCROLL_MISC:
			MakeMiscText(true);
			break;
		case CREDITS_ROOM_SCROLL_TEXT_HISTORY:
			FrontEnd::HistoryDialog->Show();
			int count = GGame::g_game->help_system != NULL ? GGame::g_game->help_system->NumHistoryEntries : 0;
			if (HistoryPage >= count)
			{
				HistoryPage = count - 1;
			}
			if (HistoryPage < 0)
			{
				HistoryPage = 0;
			}
			MakeHistoryText(true);
			break;
		}
	}
	else if (scrollTextsStale)
	{
		MakeCreditsText(false);
		MakeNavigationText(false);
		MakeCreatureText(false);
		MakeVillageLifeText(false);
		MakeMiraclesText(false);
		MakeMiscText(false);
		MakeHistoryText(false);
		DialogBoxBase::Hide();
		scrollTextsStale = false;
	}
}

bool32_t CreditsRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	return PictureRoomBase::UpdateMouse(coord, message);
}

bool32_t CreditsRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return PictureRoomBase::UpdateKeyboard(key, modifiers);
}

bool32_t CreditsRoom::CreditsScrollCreditsSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_CREDITS;
	return true;
}

bool32_t CreditsRoom::CreditsScrollCreditsGet(CallbackData& data)
{
	// BW1W120 00e01e28 BW1M119 016d48d8
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = creditsScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = creditsScrollOffset;
		creditsScrollOffset -= data.ScrollAmount;
		creditsScrollOffset = TempleRoom::FindProperTextOffset(creditsScrollNumLines, creditsScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeCreditsText(false);
		}
		if (creditsScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % 6,
				                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
				                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollNavigationSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_NAVIGATION;
	return true;
}

bool32_t CreditsRoom::CreditsScrollNavigationGet(CallbackData& data)
{
	// BW1W120 00e01e2c BW1M119 016d48d0
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = navigationScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = navigationScrollOffset;
		navigationScrollOffset -= data.ScrollAmount;
		navigationScrollOffset = TempleRoom::FindProperTextOffset(navigationScrollNumLines, navigationScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeNavigationText(false);
		}
		if (navigationScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % 6,
				                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
				                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollCreatureSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_CREATURE;
	return true;
}

bool32_t CreditsRoom::CreditsScrollCreatureGet(CallbackData& data)
{
	// BW1W120 00e01e30 BW1M119 016d48c8
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = creatureScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = creatureScrollOffset;
		creatureScrollOffset -= data.ScrollAmount;
		creatureScrollOffset = TempleRoom::FindProperTextOffset(creatureScrollNumLines, creatureScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeCreatureText(false);
		}
		if (creatureScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % 6,
				                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
				                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollVillageLifeSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_VILLAGE_LIFE;
	return true;
}

bool32_t CreditsRoom::CreditsScrollVillageLifeGet(CallbackData& data)
{
	// BW1W120 00e01e34 BW1M119 016d48c0
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = villageLifeScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = villageLifeScrollOffset;
		villageLifeScrollOffset -= data.ScrollAmount;
		villageLifeScrollOffset = TempleRoom::FindProperTextOffset(villageLifeScrollNumLines, villageLifeScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeVillageLifeText(false);
		}
		if (villageLifeScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % 6,
				                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
				                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollMiraclesSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_MIRACLES;
	return true;
}

bool32_t CreditsRoom::CreditsScrollMiraclesGet(CallbackData& data)
{
	// BW1W120 00e01e38 BW1M119 016d48b8
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = miraclesScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = miraclesScrollOffset;
		miraclesScrollOffset -= data.ScrollAmount;
		miraclesScrollOffset = TempleRoom::FindProperTextOffset(miraclesScrollNumLines, miraclesScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeMiraclesText(false);
		}
		if (miraclesScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % 6,
				                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
				                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollMiscalaneusSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_MISC;
	return true;
}

bool32_t CreditsRoom::CreditsScrollMiscalaneusGet(CallbackData& data)
{
	// BW1W120 00e01e3c BW1M119 016d48b0
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = miscScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = miscScrollOffset;
		miscScrollOffset -= data.ScrollAmount;
		miscScrollOffset = TempleRoom::FindProperTextOffset(miscScrollNumLines, miscScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeMiscText(false);
		}
		if (miscScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % 6,
				                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
				                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

bool32_t CreditsRoom::CreditsScrollTextHistorySet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_TEXT_HISTORY;
	return true;
}

bool32_t CreditsRoom::CreditsScrollTextHistoryGet(CallbackData& data)
{
	// BW1W120 00e01e40 BW1M119 016d48a8
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	data.Material = historyScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = historyScrollOffset;
		historyScrollOffset -= data.ScrollAmount;
		historyScrollOffset = TempleRoom::FindProperTextOffset(miraclesScrollNumLines, miraclesScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeHistoryText(false);
		}
		if (historyScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % 6,
				                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
				                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	return true;
}

void CreditsRoom::MakeCreditsText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(creditsScrollText);
	TempleRoom::AddRawText(creditsScrollText, L"Aaron Ludlow");
	TempleRoom::AddRawText(creditsScrollText, L"Alex Evans");
	TempleRoom::AddRawText(creditsScrollText, L"Andy Bass");
	TempleRoom::AddRawText(creditsScrollText, L"Andy Robson");
	TempleRoom::AddRawText(creditsScrollText, L"Catherine Tutton");
	TempleRoom::AddRawText(creditsScrollText, L"Cathy Campos");
	TempleRoom::AddRawText(creditsScrollText, L"Christian Bravery");
	TempleRoom::AddRawText(creditsScrollText, L"Claire Hedley");
	TempleRoom::AddRawText(creditsScrollText, L"Daniel Deptford");
	TempleRoom::AddRawText(creditsScrollText, L"Eric Bailey");
	TempleRoom::AddRawText(creditsScrollText, L"Georg Backer");
	TempleRoom::AddRawText(creditsScrollText, L"Giles Jermy");
	TempleRoom::AddRawText(creditsScrollText, L"James Leach");
	TempleRoom::AddRawText(creditsScrollText, L"Jamie Durrant");
	TempleRoom::AddRawText(creditsScrollText, L"Janice Nussey");
	TempleRoom::AddRawText(creditsScrollText, L"Jason Hutchens");
	TempleRoom::AddRawText(creditsScrollText, L"Jean-Claude Cottier");
	TempleRoom::AddRawText(creditsScrollText, L"Jeremy Chatelaine");
	TempleRoom::AddRawText(creditsScrollText, L"Joe Borthwick");
	TempleRoom::AddRawText(creditsScrollText, L"Jonty Barnes");
	TempleRoom::AddRawText(creditsScrollText, L"Ken Malcolm");
	TempleRoom::AddRawText(creditsScrollText, L"Mark Healey");
	TempleRoom::AddRawText(creditsScrollText, L"Mark Webley");
	TempleRoom::AddRawText(creditsScrollText, L"Nathan Smethurst");
	TempleRoom::AddRawText(creditsScrollText, L"Oliver Purkiss");
	TempleRoom::AddRawText(creditsScrollText, L"Paul McLaughlin");
	TempleRoom::AddRawText(creditsScrollText, L"Paul Nettleton");
	TempleRoom::AddRawText(creditsScrollText, L"Pete Hawley");
	TempleRoom::AddRawText(creditsScrollText, L"Peter Molyneux");
	TempleRoom::AddRawText(creditsScrollText, L"Richard Evans");
	TempleRoom::AddRawText(creditsScrollText, L"Russell Shaw");
	TempleRoom::AddRawText(creditsScrollText, L"Scawen Roberts");
	TempleRoom::AddRawText(creditsScrollText, L"Steve Jackson");
	TempleRoom::AddRawText(creditsScrollText, L"Steve Lawrie");
	TempleRoom::AddRawText(creditsScrollText, L"Thomas Barnet-Lamb");
	TempleRoom::AddRawText(creditsScrollText, L"Tim Rance");
	TempleRoom::EndText(creditsScrollText);
	if (use_sub_mesh)
	{
		creditsScrollNumLines = TempleRoom::FormatTextureForScroll(
			creditsScrollTexture, TempleRoom::ScrollFont, creditsScrollText, creditsScrollOffset, creditsScrollSubMesh);
	}
	else
	{
		creditsScrollNumLines = TempleRoom::FormatTextureForScroll(creditsScrollTexture, TempleRoom::ScrollFont,
		                                                           creditsScrollText, creditsScrollOffset, NULL);
	}
	LH3DTexture* texture = creditsScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeNavigationText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(navigationScrollText);
	TempleRoom::AddText(navigationScrollText, HELP_TEXT_LIBRARY_ROOM_02, 0);
	TempleRoom::AddNewLine(navigationScrollText);
	for (uint32_t i = 0; i < NumDidYouKnowSeen[DYK_NAVIGATION]; i++)
	{
		TempleRoom::AddText(navigationScrollText, NavigationSeen[i], 0);
		TempleRoom::AddNewLine(navigationScrollText);
	}
	TempleRoom::EndText(navigationScrollText);
	if (use_sub_mesh)
	{
		navigationScrollNumLines =
			TempleRoom::FormatTextureForScroll(navigationScrollTexture, TempleRoom::ScrollFont, navigationScrollText,
		                                       navigationScrollOffset, navigationScrollSubMesh);
	}
	else
	{
		navigationScrollNumLines = TempleRoom::FormatTextureForScroll(
			navigationScrollTexture, TempleRoom::ScrollFont, navigationScrollText, navigationScrollOffset, NULL);
	}
	LH3DTexture* texture = navigationScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeCreatureText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(creatureScrollText);
	TempleRoom::AddText(creatureScrollText, HELP_TEXT_LIBRARY_ROOM_03, 0);
	TempleRoom::AddNewLine(creatureScrollText);
	for (uint32_t i = 0; i < NumDidYouKnowSeen[DYK_CREATURE]; i++)
	{
		TempleRoom::AddText(creatureScrollText, CreatureSeen[i], 0);
		TempleRoom::AddNewLine(creatureScrollText);
	}
	TempleRoom::EndText(creatureScrollText);
	if (use_sub_mesh)
	{
		creatureScrollNumLines =
			TempleRoom::FormatTextureForScroll(creatureScrollTexture, TempleRoom::ScrollFont, creatureScrollText,
		                                       creatureScrollOffset, creatureScrollSubMesh);
	}
	else
	{
		creatureScrollNumLines = TempleRoom::FormatTextureForScroll(creatureScrollTexture, TempleRoom::ScrollFont,
		                                                            creatureScrollText, creatureScrollOffset, NULL);
	}
	LH3DTexture* texture = creatureScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeVillageLifeText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(villageLifeScrollText);
	TempleRoom::AddText(villageLifeScrollText, HELP_TEXT_LIBRARY_ROOM_04, 0);
	TempleRoom::AddNewLine(villageLifeScrollText);
	for (uint32_t i = 0; i < NumDidYouKnowSeen[DYK_VILLAGE_LIFE]; i++)
	{
		TempleRoom::AddText(villageLifeScrollText, VillageLifeSeen[i], 0);
		TempleRoom::AddNewLine(villageLifeScrollText);
	}
	TempleRoom::EndText(villageLifeScrollText);
	if (use_sub_mesh)
	{
		villageLifeScrollNumLines =
			TempleRoom::FormatTextureForScroll(villageLifeScrollTexture, TempleRoom::ScrollFont, villageLifeScrollText,
		                                       villageLifeScrollOffset, villageLifeScrollSubMesh);
	}
	else
	{
		villageLifeScrollNumLines = TempleRoom::FormatTextureForScroll(
			villageLifeScrollTexture, TempleRoom::ScrollFont, villageLifeScrollText, villageLifeScrollOffset, NULL);
	}
	LH3DTexture* texture = villageLifeScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeMiraclesText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(miraclesScrollText);
	TempleRoom::AddText(miraclesScrollText, HELP_TEXT_LIBRARY_ROOM_05, 0);
	TempleRoom::AddNewLine(miraclesScrollText);
	for (uint32_t i = 0; i < NumDidYouKnowSeen[DYK_MIRACLES]; i++)
	{
		TempleRoom::AddText(miraclesScrollText, MiraclesSeen[i], 0);
		TempleRoom::AddNewLine(miraclesScrollText);
	}
	TempleRoom::EndText(miraclesScrollText);
	if (use_sub_mesh)
	{
		miraclesScrollNumLines =
			TempleRoom::FormatTextureForScroll(miraclesScrollTexture, TempleRoom::ScrollFont, miraclesScrollText,
		                                       miraclesScrollOffset, miraclesScrollSubMesh);
	}
	else
	{
		miraclesScrollNumLines = TempleRoom::FormatTextureForScroll(miraclesScrollTexture, TempleRoom::ScrollFont,
		                                                            miraclesScrollText, miraclesScrollOffset, NULL);
	}
	LH3DTexture* texture = miraclesScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeMiscText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(miscScrollText);
	TempleRoom::AddText(miscScrollText, HELP_TEXT_LIBRARY_ROOM_06, 0);
	TempleRoom::AddNewLine(miscScrollText);
	for (uint32_t i = 0; i < NumDidYouKnowSeen[DYK_MISC]; i++)
	{
		TempleRoom::AddText(miscScrollText, MiscSeen[i], 0);
		TempleRoom::AddNewLine(miscScrollText);
	}
	TempleRoom::EndText(miscScrollText);
	if (use_sub_mesh)
	{
		miscScrollNumLines = TempleRoom::FormatTextureForScroll(miscScrollTexture, TempleRoom::ScrollFont,
		                                                        miscScrollText, miscScrollOffset, miscScrollSubMesh);
	}
	else
	{
		miscScrollNumLines = TempleRoom::FormatTextureForScroll(miscScrollTexture, TempleRoom::ScrollFont,
		                                                        miscScrollText, miscScrollOffset, NULL);
	}
	LH3DTexture* texture = miscScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeHistoryText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(historyScrollText);
	TempleRoom::AddText(historyScrollText, HELP_TEXT_LIBRARY_ROOM_07, 0);
	TempleRoom::AddNewLine(historyScrollText);
	for (int i = 0; i < CREDITS_ROOM_HISTORY_LINES; i++)
	{
		HelpHistoryLine* line = GGame::g_game->help_system->GetFromHistory(HistoryPage + i);
		if (line != NULL)
		{
			if (HistoryPage + i > 0)
			{
				TempleRoom::AddRawText(historyScrollText, LHSPrintfW(HelpTextDataBase::HelpTextDatabase.GetHelpText(
																		 HELP_TEXT_DIALOG_ADDITION_06),
				                                                     HistoryPage + i));
			}
			switch (line->Narrator)
			{
			case HELP_TEXT_NARRATOR_GOOD_SPIRIT:
				TempleRoom::AddRawText(historyScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_131));
				break;
			case HELP_TEXT_NARRATOR_EVIL_SPIRIT:
				TempleRoom::AddRawText(historyScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_128));
				break;
			case HELP_TEXT_NARRATOR_WOMAN:
				TempleRoom::AddRawText(historyScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_18));
				break;
			case HELP_TEXT_NARRATOR_MAN:
				TempleRoom::AddRawText(historyScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_17));
				break;
			case HELP_TEXT_NARRATOR_OGRE:
				TempleRoom::AddRawText(historyScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_133));
				break;
			case HELP_TEXT_NARRATOR_KHAZAR:
				TempleRoom::AddRawText(historyScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_79));
				break;
			case HELP_TEXT_NARRATOR_LETHYS:
				TempleRoom::AddRawText(historyScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_82));
				break;
			case HELP_TEXT_NARRATOR_NEMESIS:
				TempleRoom::AddRawText(historyScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_95));
				break;
			case HELP_TEXT_NARRATOR_BOY:
				TempleRoom::AddRawText(historyScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_16));
				break;
			case HELP_TEXT_NARRATOR_BIG_VOICE:
				TempleRoom::AddRawText(historyScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_15));
				break;
			case HELP_TEXT_NARRATOR_TRAINER:
				TempleRoom::AddRawText(historyScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_134));
				break;
			default:
				TempleRoom::AddRawText(historyScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_135));
				break;
			}
			TempleRoom::AddNewLine(historyScrollText);
			TempleRoom::AddText(historyScrollText, line->Text, 0);
			TempleRoom::AddNewLine(historyScrollText);
			TempleRoom::AddNewLine(historyScrollText);
		}
	}
	TempleRoom::EndText(historyScrollText);
	if (use_sub_mesh)
	{
		historyScrollNumLines = TempleRoom::FormatTextureForScroll(
			historyScrollTexture, TempleRoom::ScrollFont, historyScrollText, historyScrollOffset, historyScrollSubMesh);
	}
	else
	{
		historyScrollNumLines = TempleRoom::FormatTextureForScroll(historyScrollTexture, TempleRoom::ScrollFont,
		                                                           historyScrollText, historyScrollOffset, NULL);
	}
	LH3DTexture* texture = historyScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::InitEngine()
{
	if (EngineInitialised)
	{
		return;
	}
	PictureRoomBase::InitEngine();
	HistoryPage = 0;
	creditsScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                           LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	navigationScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                              LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	creatureScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                            LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	historyScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                           LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	villageLifeScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                               LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	miraclesScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                            LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	miscScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                        LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	creditsScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, creditsScrollTexture);
	navigationScrollMaterial = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA,
	                                                      navigationScrollTexture);
	creatureScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, creatureScrollTexture);
	historyScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, historyScrollTexture);
	villageLifeScrollMaterial = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA,
	                                                       villageLifeScrollTexture);
	miraclesScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, miraclesScrollTexture);
	miscScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, miscScrollTexture);

	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	for (uint32_t submeshIndex = 0; submeshIndex < submeshNames->Count; submeshIndex++)
	{
		if (!_stricmp("LH_SCROLL_LIB01", submeshNames->Names[submeshIndex].Name))
		{
			creditsScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIB02", submeshNames->Names[submeshIndex].Name))
		{
			navigationScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIB03", submeshNames->Names[submeshIndex].Name))
		{
			creatureScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIB04", submeshNames->Names[submeshIndex].Name))
		{
			villageLifeScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIB05", submeshNames->Names[submeshIndex].Name))
		{
			miraclesScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIB06", submeshNames->Names[submeshIndex].Name))
		{
			miscScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIB07", submeshNames->Names[submeshIndex].Name))
		{
			historyScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
	}
	MakeCreditsText(false);
	MakeNavigationText(false);
	MakeCreatureText(false);
	MakeVillageLifeText(false);
	MakeMiraclesText(false);
	MakeMiscText(false);
	MakeHistoryText(false);
	InitNameScrolls(signNames, ARRAY_SIZE(signNames));
}

void CreditsRoom::CloseEngine()
{
	if (EngineInitialised)
	{
		PictureRoomBase::CloseEngine();
		if (creditsScrollTexture != NULL)
		{
			creditsScrollTexture->Release();
		}
		if (navigationScrollTexture != NULL)
		{
			navigationScrollTexture->Release();
		}
		if (creatureScrollTexture != NULL)
		{
			creatureScrollTexture->Release();
		}
		if (historyScrollTexture != NULL)
		{
			historyScrollTexture->Release();
		}
		if (villageLifeScrollTexture != NULL)
		{
			villageLifeScrollTexture->Release();
		}
		if (miraclesScrollTexture != NULL)
		{
			miraclesScrollTexture->Release();
		}
		if (miscScrollTexture != NULL)
		{
			miscScrollTexture->Release();
		}
		creditsScrollTexture = NULL;
		navigationScrollTexture = NULL;
		creatureScrollTexture = NULL;
		historyScrollTexture = NULL;
		villageLifeScrollTexture = NULL;
		miraclesScrollTexture = NULL;
		miscScrollTexture = NULL;
		if (creditsScrollMaterial != NULL)
		{
			creditsScrollMaterial->texture = NULL;
		}
		if (navigationScrollMaterial != NULL)
		{
			navigationScrollMaterial->texture = NULL;
		}
		if (creatureScrollMaterial != NULL)
		{
			creatureScrollMaterial->texture = NULL;
		}
		if (historyScrollMaterial != NULL)
		{
			historyScrollMaterial->texture = NULL;
		}
		if (villageLifeScrollMaterial != NULL)
		{
			villageLifeScrollMaterial->texture = NULL;
		}
		if (miraclesScrollMaterial != NULL)
		{
			miraclesScrollMaterial->texture = NULL;
		}
		if (miscScrollMaterial != NULL)
		{
			miscScrollMaterial->texture = NULL;
		}
		creditsScrollMaterial = NULL;
		navigationScrollMaterial = NULL;
		creatureScrollMaterial = NULL;
		historyScrollMaterial = NULL;
		villageLifeScrollMaterial = NULL;
		miraclesScrollMaterial = NULL;
		miscScrollMaterial = NULL;
	}
}

bool32_t CreditsRoom::IsAvailable()
{
	if (GGame::g_game->IsMultiplayerGame() || GGame::g_game->SkirmishGame)
	{
		return true;
	}
	return WorldRoom::RoomsAvailable;
}

bool32_t CreditsRoom::HasDidYouKnowBeenSeen(unsigned long script_id, DYK_CATEGORY category)
{
	switch (category)
	{
	case DYK_NAVIGATION:
		if (NumDidYouKnowSeen[DYK_NAVIGATION] < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumDidYouKnowSeen[DYK_NAVIGATION]; i++)
			{
				if (NavigationSeen[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	case DYK_CREATURE:
		if (NumDidYouKnowSeen[DYK_CREATURE] < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumDidYouKnowSeen[DYK_CREATURE]; i++)
			{
				if (CreatureSeen[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	case DYK_VILLAGE_LIFE:
		if (NumDidYouKnowSeen[DYK_VILLAGE_LIFE] < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumDidYouKnowSeen[DYK_VILLAGE_LIFE]; i++)
			{
				if (VillageLifeSeen[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	case DYK_MIRACLES:
		if (NumDidYouKnowSeen[DYK_MIRACLES] < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumDidYouKnowSeen[DYK_MIRACLES]; i++)
			{
				if (MiraclesSeen[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	case DYK_MISC:
		if (NumDidYouKnowSeen[DYK_MISC] < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumDidYouKnowSeen[DYK_MISC]; i++)
			{
				if (MiscSeen[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	}
	return false;
}

void CreditsRoom::AddDidYouKnow(unsigned long script_id, DYK_CATEGORY category)
{
	switch (category)
	{
	case DYK_NAVIGATION:
		if (NumDidYouKnowSeen[DYK_NAVIGATION] < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumDidYouKnowSeen[DYK_NAVIGATION]; i++)
			{
				if (NavigationSeen[i] == script_id)
				{
					return;
				}
			}
			NavigationSeen[NumDidYouKnowSeen[DYK_NAVIGATION]] = script_id;
			NumDidYouKnowSeen[DYK_NAVIGATION]++;
		}
		break;
	case DYK_CREATURE:
		if (NumDidYouKnowSeen[DYK_CREATURE] < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumDidYouKnowSeen[DYK_CREATURE]; i++)
			{
				if (CreatureSeen[i] == script_id)
				{
					return;
				}
			}
			CreatureSeen[NumDidYouKnowSeen[DYK_CREATURE]] = script_id;
			NumDidYouKnowSeen[DYK_CREATURE]++;
		}
		break;
	case DYK_VILLAGE_LIFE:
		if (NumDidYouKnowSeen[DYK_VILLAGE_LIFE] < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumDidYouKnowSeen[DYK_VILLAGE_LIFE]; i++)
			{
				if (VillageLifeSeen[i] == script_id)
				{
					return;
				}
			}
			VillageLifeSeen[NumDidYouKnowSeen[DYK_VILLAGE_LIFE]] = script_id;
			NumDidYouKnowSeen[DYK_VILLAGE_LIFE]++;
		}
		break;
	case DYK_MIRACLES:
		if (NumDidYouKnowSeen[DYK_MIRACLES] < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumDidYouKnowSeen[DYK_MIRACLES]; i++)
			{
				if (MiraclesSeen[i] == script_id)
				{
					return;
				}
			}
			MiraclesSeen[NumDidYouKnowSeen[DYK_MIRACLES]] = script_id;
			NumDidYouKnowSeen[DYK_MIRACLES]++;
		}
		break;
	case DYK_MISC:
		if (NumDidYouKnowSeen[DYK_MISC] < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumDidYouKnowSeen[DYK_MISC]; i++)
			{
				if (MiscSeen[i] == script_id)
				{
					return;
				}
			}
			MiscSeen[NumDidYouKnowSeen[DYK_MISC]] = script_id;
			NumDidYouKnowSeen[DYK_MISC]++;
		}
		break;
	}
}

void CreditsRoom::DYKSave(GameOSFile& file)
{
	file.WriteArray(NavigationSeen, NumDidYouKnowSeen[DYK_NAVIGATION]);
	file.WriteIt(NumDidYouKnowSeen[DYK_NAVIGATION]);
	file.WriteArray(CreatureSeen, NumDidYouKnowSeen[DYK_CREATURE]);
	file.WriteIt(NumDidYouKnowSeen[DYK_CREATURE]);
	file.WriteArray(VillageLifeSeen, NumDidYouKnowSeen[DYK_VILLAGE_LIFE]);
	file.WriteIt(NumDidYouKnowSeen[DYK_VILLAGE_LIFE]);
	file.WriteArray(MiraclesSeen, NumDidYouKnowSeen[DYK_MIRACLES]);
	file.WriteIt(NumDidYouKnowSeen[DYK_MIRACLES]);
	file.WriteArray(MiscSeen, NumDidYouKnowSeen[DYK_MISC]);
	file.WriteIt(NumDidYouKnowSeen[DYK_MISC]);
}

void CreditsRoom::DYKLoad(GameOSFile& file)
{
	file.ReadArray(NavigationSeen);
	file.ReadIt(NumDidYouKnowSeen[DYK_NAVIGATION]);
	file.ReadArray(CreatureSeen);
	file.ReadIt(NumDidYouKnowSeen[DYK_CREATURE]);
	file.ReadArray(VillageLifeSeen);
	file.ReadIt(NumDidYouKnowSeen[DYK_VILLAGE_LIFE]);
	file.ReadArray(MiraclesSeen);
	file.ReadIt(NumDidYouKnowSeen[DYK_MIRACLES]);
	file.ReadArray(MiscSeen);
	file.ReadIt(NumDidYouKnowSeen[DYK_MISC]);
}
