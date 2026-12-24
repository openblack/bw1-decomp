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
#include "ControlHand.h"         /* For CHand::GloveHelpCue */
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

CreditsRoom::~CreditsRoom() {}

void CreditsRoom::PreToolTipProcess()
{
	ToolTipAction = BINDABLE_ACTION_MOVE;
	ToolTipText = HELP_TEXT_TOOLTIP_MOVE;
	ToolTipAlign =
		static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);
#ifdef VERSION_BW1W130
	CHand::GloveHelpCue = CHAND_GLOVE_HELP_CUE_DEFAULT;
#endif
	if (camera->HighlightedDoor == WORLD_ROOM_DOOR_CREDITS && MouseState == TEMPLE_ROOM_MOUSE_IDLE)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_41;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
#ifdef VERSION_BW1W130
		CHand::GloveHelpCue = CHAND_GLOVE_HELP_CUE_INTERACT;
#endif
	}
}

void CreditsRoom::Draw()
{
	PictureRoomBase::Draw();

	// BW1W120 00e01e08 BW1M119 016d48e0
	static bool32_t scrollTextsStale = false;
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
	data.Material = CreditsScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = CreditsScrollOffset;
		CreditsScrollOffset -= data.ScrollAmount;
		CreditsScrollOffset = TempleRoom::FindProperTextOffset(CreditsScrollNumLines, CreditsScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeCreditsText(false);
		}
		if (CreditsScrollOffset != previousOffset)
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
	data.Material = NavigationScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = NavigationScrollOffset;
		NavigationScrollOffset -= data.ScrollAmount;
		NavigationScrollOffset = TempleRoom::FindProperTextOffset(NavigationScrollNumLines, NavigationScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeNavigationText(false);
		}
		if (NavigationScrollOffset != previousOffset)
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
	data.Material = CreatureScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = CreatureScrollOffset;
		CreatureScrollOffset -= data.ScrollAmount;
		CreatureScrollOffset = TempleRoom::FindProperTextOffset(CreatureScrollNumLines, CreatureScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeCreatureText(false);
		}
		if (CreatureScrollOffset != previousOffset)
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
	data.Material = VillageLifeScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = VillageLifeScrollOffset;
		VillageLifeScrollOffset -= data.ScrollAmount;
		VillageLifeScrollOffset = TempleRoom::FindProperTextOffset(VillageLifeScrollNumLines, VillageLifeScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeVillageLifeText(false);
		}
		if (VillageLifeScrollOffset != previousOffset)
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
	data.Material = MiraclesScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = MiraclesScrollOffset;
		MiraclesScrollOffset -= data.ScrollAmount;
		MiraclesScrollOffset = TempleRoom::FindProperTextOffset(MiraclesScrollNumLines, MiraclesScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeMiraclesText(false);
		}
		if (MiraclesScrollOffset != previousOffset)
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
	data.Material = MiscScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = MiscScrollOffset;
		MiscScrollOffset -= data.ScrollAmount;
		MiscScrollOffset = TempleRoom::FindProperTextOffset(MiscScrollNumLines, MiscScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeMiscText(false);
		}
		if (MiscScrollOffset != previousOffset)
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
	data.Material = HistoryScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS);
	if (data.ScrollAmount != 0)
	{
		long previousOffset = HistoryScrollOffset;
		HistoryScrollOffset -= data.ScrollAmount;
		HistoryScrollOffset = TempleRoom::FindProperTextOffset(MiraclesScrollNumLines, MiraclesScrollOffset);
		if (room->camera->ZoomProgress <= CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			MakeHistoryText(false);
		}
		if (HistoryScrollOffset != previousOffset)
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
	TempleRoom::ClearText(CreditsScrollText);
#ifdef VERSION_BW1WCI
	TempleRoom::AddRawText(CreditsScrollText, L"Jonty Barnes");
	TempleRoom::AddRawText(CreditsScrollText, L"Ken Malcolm");
	TempleRoom::AddRawText(CreditsScrollText, L"Paul Nettleton");
	TempleRoom::AddRawText(CreditsScrollText, L"Steve Lawrie");
	TempleRoom::AddRawText(CreditsScrollText, L"Dan Deptford");
	TempleRoom::AddRawText(CreditsScrollText, L"Mathew Wiggins");
	TempleRoom::AddRawText(CreditsScrollText, L"Adam Clixby");
	TempleRoom::AddRawText(CreditsScrollText, L"Paul McLaughlin");
	TempleRoom::AddRawText(CreditsScrollText, L"Mark Healey");
	TempleRoom::AddRawText(CreditsScrollText, L"Andy Bass");
	TempleRoom::AddRawText(CreditsScrollText, L"Christian Bravery");
	TempleRoom::AddRawText(CreditsScrollText, L"Jamie Durrant");
	TempleRoom::AddRawText(CreditsScrollText, L"Martin Johnson");
	TempleRoom::AddRawText(CreditsScrollText, L"Francis Pang");
	TempleRoom::AddRawText(CreditsScrollText, L"Russell Shaw");
	TempleRoom::AddRawText(CreditsScrollText, L"James Leach");
	TempleRoom::AddRawText(CreditsScrollText, L"Andy Robson");
	TempleRoom::AddRawText(CreditsScrollText, L"Nathan Smethurst");
	TempleRoom::AddRawText(CreditsScrollText, L"Aaron Ludlow");
	TempleRoom::AddRawText(CreditsScrollText, L"Joe Borthwick");
	TempleRoom::AddRawText(CreditsScrollText, L"Richard Evans");
	TempleRoom::AddRawText(CreditsScrollText, L"Thomas Barnet-Lamb");
	TempleRoom::AddRawText(CreditsScrollText, L"Jean-Claude Cottier");
	TempleRoom::AddRawText(CreditsScrollText, L"Alex Evans");
	TempleRoom::AddRawText(CreditsScrollText, L"Ollie Purkiss");
	TempleRoom::AddRawText(CreditsScrollText, L"Peter Molyneux");
	TempleRoom::AddRawText(CreditsScrollText, L"Mark Webley");
	TempleRoom::AddRawText(CreditsScrollText, L"Georg Backer");
	TempleRoom::AddRawText(CreditsScrollText, L"Tim Rance");
	TempleRoom::AddRawText(CreditsScrollText, L"Cathy Campos");
	TempleRoom::AddRawText(CreditsScrollText, L"Claire Hedley");
	TempleRoom::AddRawText(CreditsScrollText, L"Catherine Tutton");
	TempleRoom::AddRawText(CreditsScrollText, L"Steve Hutchings");
	TempleRoom::AddRawText(CreditsScrollText, L"Becky Harms");
	TempleRoom::AddRawText(CreditsScrollText, L"Andrew Lindsay");
	TempleRoom::AddRawText(CreditsScrollText, L"Rune Vendler");
	TempleRoom::AddRawText(CreditsScrollText, L"Rob Burke");
#else
	TempleRoom::AddRawText(CreditsScrollText, L"Aaron Ludlow");
	TempleRoom::AddRawText(CreditsScrollText, L"Alex Evans");
	TempleRoom::AddRawText(CreditsScrollText, L"Andy Bass");
	TempleRoom::AddRawText(CreditsScrollText, L"Andy Robson");
	TempleRoom::AddRawText(CreditsScrollText, L"Catherine Tutton");
	TempleRoom::AddRawText(CreditsScrollText, L"Cathy Campos");
	TempleRoom::AddRawText(CreditsScrollText, L"Christian Bravery");
	TempleRoom::AddRawText(CreditsScrollText, L"Claire Hedley");
	TempleRoom::AddRawText(CreditsScrollText, L"Daniel Deptford");
	TempleRoom::AddRawText(CreditsScrollText, L"Eric Bailey");
	TempleRoom::AddRawText(CreditsScrollText, L"Georg Backer");
	TempleRoom::AddRawText(CreditsScrollText, L"Giles Jermy");
	TempleRoom::AddRawText(CreditsScrollText, L"James Leach");
	TempleRoom::AddRawText(CreditsScrollText, L"Jamie Durrant");
	TempleRoom::AddRawText(CreditsScrollText, L"Janice Nussey");
	TempleRoom::AddRawText(CreditsScrollText, L"Jason Hutchens");
	TempleRoom::AddRawText(CreditsScrollText, L"Jean-Claude Cottier");
	TempleRoom::AddRawText(CreditsScrollText, L"Jeremy Chatelaine");
	TempleRoom::AddRawText(CreditsScrollText, L"Joe Borthwick");
	TempleRoom::AddRawText(CreditsScrollText, L"Jonty Barnes");
	TempleRoom::AddRawText(CreditsScrollText, L"Ken Malcolm");
	TempleRoom::AddRawText(CreditsScrollText, L"Mark Healey");
	TempleRoom::AddRawText(CreditsScrollText, L"Mark Webley");
	TempleRoom::AddRawText(CreditsScrollText, L"Nathan Smethurst");
	TempleRoom::AddRawText(CreditsScrollText, L"Oliver Purkiss");
	TempleRoom::AddRawText(CreditsScrollText, L"Paul McLaughlin");
	TempleRoom::AddRawText(CreditsScrollText, L"Paul Nettleton");
	TempleRoom::AddRawText(CreditsScrollText, L"Pete Hawley");
	TempleRoom::AddRawText(CreditsScrollText, L"Peter Molyneux");
	TempleRoom::AddRawText(CreditsScrollText, L"Richard Evans");
	TempleRoom::AddRawText(CreditsScrollText, L"Russell Shaw");
	TempleRoom::AddRawText(CreditsScrollText, L"Scawen Roberts");
	TempleRoom::AddRawText(CreditsScrollText, L"Steve Jackson");
	TempleRoom::AddRawText(CreditsScrollText, L"Steve Lawrie");
	TempleRoom::AddRawText(CreditsScrollText, L"Thomas Barnet-Lamb");
	TempleRoom::AddRawText(CreditsScrollText, L"Tim Rance");
#endif
	TempleRoom::EndText(CreditsScrollText);
	if (use_sub_mesh)
	{
		CreditsScrollNumLines = TempleRoom::FormatTextureForScroll(
			CreditsScrollTexture, TempleRoom::ScrollFont, CreditsScrollText, CreditsScrollOffset, CreditsScrollSubMesh);
	}
	else
	{
		CreditsScrollNumLines = TempleRoom::FormatTextureForScroll(CreditsScrollTexture, TempleRoom::ScrollFont,
		                                                           CreditsScrollText, CreditsScrollOffset, NULL);
	}
	LH3DTexture* texture = CreditsScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeNavigationText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(NavigationScrollText);
	TempleRoom::AddText(NavigationScrollText, HELP_TEXT_LIBRARY_ROOM_02, 0);
	TempleRoom::AddNewLine(NavigationScrollText);
	for (uint32_t i = 0; i < NumNavigationSeen; i++)
	{
		TempleRoom::AddText(NavigationScrollText, NavigationSeen[i], 0);
		TempleRoom::AddNewLine(NavigationScrollText);
	}
	TempleRoom::EndText(NavigationScrollText);
	if (use_sub_mesh)
	{
		NavigationScrollNumLines =
			TempleRoom::FormatTextureForScroll(NavigationScrollTexture, TempleRoom::ScrollFont, NavigationScrollText,
		                                       NavigationScrollOffset, NavigationScrollSubMesh);
	}
	else
	{
		NavigationScrollNumLines = TempleRoom::FormatTextureForScroll(
			NavigationScrollTexture, TempleRoom::ScrollFont, NavigationScrollText, NavigationScrollOffset, NULL);
	}
	LH3DTexture* texture = NavigationScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeCreatureText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(CreatureScrollText);
	TempleRoom::AddText(CreatureScrollText, HELP_TEXT_LIBRARY_ROOM_03, 0);
	TempleRoom::AddNewLine(CreatureScrollText);
	for (uint32_t i = 0; i < NumCreatureSeen; i++)
	{
		TempleRoom::AddText(CreatureScrollText, CreatureSeen[i], 0);
		TempleRoom::AddNewLine(CreatureScrollText);
	}
	TempleRoom::EndText(CreatureScrollText);
	if (use_sub_mesh)
	{
		CreatureScrollNumLines =
			TempleRoom::FormatTextureForScroll(CreatureScrollTexture, TempleRoom::ScrollFont, CreatureScrollText,
		                                       CreatureScrollOffset, CreatureScrollSubMesh);
	}
	else
	{
		CreatureScrollNumLines = TempleRoom::FormatTextureForScroll(CreatureScrollTexture, TempleRoom::ScrollFont,
		                                                            CreatureScrollText, CreatureScrollOffset, NULL);
	}
	LH3DTexture* texture = CreatureScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeVillageLifeText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(VillageLifeScrollText);
	TempleRoom::AddText(VillageLifeScrollText, HELP_TEXT_LIBRARY_ROOM_04, 0);
	TempleRoom::AddNewLine(VillageLifeScrollText);
	for (uint32_t i = 0; i < NumVillageLifeSeen; i++)
	{
		TempleRoom::AddText(VillageLifeScrollText, VillageLifeSeen[i], 0);
		TempleRoom::AddNewLine(VillageLifeScrollText);
	}
	TempleRoom::EndText(VillageLifeScrollText);
	if (use_sub_mesh)
	{
		VillageLifeScrollNumLines =
			TempleRoom::FormatTextureForScroll(VillageLifeScrollTexture, TempleRoom::ScrollFont, VillageLifeScrollText,
		                                       VillageLifeScrollOffset, VillageLifeScrollSubMesh);
	}
	else
	{
		VillageLifeScrollNumLines = TempleRoom::FormatTextureForScroll(
			VillageLifeScrollTexture, TempleRoom::ScrollFont, VillageLifeScrollText, VillageLifeScrollOffset, NULL);
	}
	LH3DTexture* texture = VillageLifeScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeMiraclesText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(MiraclesScrollText);
	TempleRoom::AddText(MiraclesScrollText, HELP_TEXT_LIBRARY_ROOM_05, 0);
	TempleRoom::AddNewLine(MiraclesScrollText);
	for (uint32_t i = 0; i < NumMiraclesSeen; i++)
	{
		TempleRoom::AddText(MiraclesScrollText, MiraclesSeen[i], 0);
		TempleRoom::AddNewLine(MiraclesScrollText);
	}
	TempleRoom::EndText(MiraclesScrollText);
	if (use_sub_mesh)
	{
		MiraclesScrollNumLines =
			TempleRoom::FormatTextureForScroll(MiraclesScrollTexture, TempleRoom::ScrollFont, MiraclesScrollText,
		                                       MiraclesScrollOffset, MiraclesScrollSubMesh);
	}
	else
	{
		MiraclesScrollNumLines = TempleRoom::FormatTextureForScroll(MiraclesScrollTexture, TempleRoom::ScrollFont,
		                                                            MiraclesScrollText, MiraclesScrollOffset, NULL);
	}
	LH3DTexture* texture = MiraclesScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeMiscText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(MiscScrollText);
	TempleRoom::AddText(MiscScrollText, HELP_TEXT_LIBRARY_ROOM_06, 0);
	TempleRoom::AddNewLine(MiscScrollText);
	for (uint32_t i = 0; i < NumMiscSeen; i++)
	{
		TempleRoom::AddText(MiscScrollText, MiscSeen[i], 0);
		TempleRoom::AddNewLine(MiscScrollText);
	}
	TempleRoom::EndText(MiscScrollText);
	if (use_sub_mesh)
	{
		MiscScrollNumLines = TempleRoom::FormatTextureForScroll(MiscScrollTexture, TempleRoom::ScrollFont,
		                                                        MiscScrollText, MiscScrollOffset, MiscScrollSubMesh);
	}
	else
	{
		MiscScrollNumLines = TempleRoom::FormatTextureForScroll(MiscScrollTexture, TempleRoom::ScrollFont,
		                                                        MiscScrollText, MiscScrollOffset, NULL);
	}
	LH3DTexture* texture = MiscScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreditsRoom::MakeHistoryText(bool32_t use_sub_mesh)
{
	TempleRoom::ClearText(HistoryScrollText);
	TempleRoom::AddText(HistoryScrollText, HELP_TEXT_LIBRARY_ROOM_07, 0);
	TempleRoom::AddNewLine(HistoryScrollText);
	for (int i = 0; i < CREDITS_ROOM_HISTORY_LINES; i++)
	{
		HelpHistoryLine* line = GGame::g_game->help_system->GetFromHistory(HistoryPage + i);
		if (line != NULL)
		{
			if (HistoryPage + i > 0)
			{
				TempleRoom::AddRawText(HistoryScrollText, LHSPrintfW(HelpTextDataBase::HelpTextDatabase.GetHelpText(
																		 HELP_TEXT_DIALOG_ADDITION_06),
				                                                     HistoryPage + i));
			}
			switch (line->Narrator)
			{
			case HELP_TEXT_NARRATOR_GOOD_SPIRIT:
				TempleRoom::AddRawText(HistoryScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_131));
				break;
			case HELP_TEXT_NARRATOR_EVIL_SPIRIT:
				TempleRoom::AddRawText(HistoryScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_128));
				break;
			case HELP_TEXT_NARRATOR_WOMAN:
				TempleRoom::AddRawText(HistoryScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_18));
				break;
			case HELP_TEXT_NARRATOR_MAN:
				TempleRoom::AddRawText(HistoryScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_17));
				break;
			case HELP_TEXT_NARRATOR_OGRE:
				TempleRoom::AddRawText(HistoryScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_133));
				break;
			case HELP_TEXT_NARRATOR_KHAZAR:
				TempleRoom::AddRawText(HistoryScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_79));
				break;
			case HELP_TEXT_NARRATOR_LETHYS:
				TempleRoom::AddRawText(HistoryScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_82));
				break;
			case HELP_TEXT_NARRATOR_NEMESIS:
				TempleRoom::AddRawText(HistoryScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_95));
				break;
			case HELP_TEXT_NARRATOR_BOY:
				TempleRoom::AddRawText(HistoryScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_16));
				break;
			case HELP_TEXT_NARRATOR_BIG_VOICE:
				TempleRoom::AddRawText(HistoryScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_15));
				break;
			case HELP_TEXT_NARRATOR_TRAINER:
				TempleRoom::AddRawText(HistoryScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_134));
				break;
			default:
				TempleRoom::AddRawText(HistoryScrollText,
				                       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_135));
				break;
			}
			TempleRoom::AddNewLine(HistoryScrollText);
			TempleRoom::AddText(HistoryScrollText, line->Text, 0);
			TempleRoom::AddNewLine(HistoryScrollText);
			TempleRoom::AddNewLine(HistoryScrollText);
		}
	}
	TempleRoom::EndText(HistoryScrollText);
	if (use_sub_mesh)
	{
		HistoryScrollNumLines = TempleRoom::FormatTextureForScroll(
			HistoryScrollTexture, TempleRoom::ScrollFont, HistoryScrollText, HistoryScrollOffset, HistoryScrollSubMesh);
	}
	else
	{
		HistoryScrollNumLines = TempleRoom::FormatTextureForScroll(HistoryScrollTexture, TempleRoom::ScrollFont,
		                                                           HistoryScrollText, HistoryScrollOffset, NULL);
	}
	LH3DTexture* texture = HistoryScrollMaterial->texture;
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
	CreditsScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                           LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	NavigationScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                              LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	CreatureScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                            LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	HistoryScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                           LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	VillageLifeScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                               LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	MiraclesScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                            LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	MiscScrollTexture = LH3DTexture::Create(CREDITS_ROOM_SCROLL_TEXTURE_PATH,
	                                        LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	CreditsScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, CreditsScrollTexture);
	NavigationScrollMaterial = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA,
	                                                      NavigationScrollTexture);
	CreatureScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, CreatureScrollTexture);
	HistoryScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, HistoryScrollTexture);
	VillageLifeScrollMaterial = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA,
	                                                       VillageLifeScrollTexture);
	MiraclesScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, MiraclesScrollTexture);
	MiscScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, MiscScrollTexture);

	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	for (uint32_t submeshIndex = 0; submeshIndex < submeshNames->Count; submeshIndex++)
	{
		if (!_stricmp("LH_SCROLL_LIB01", submeshNames->Names[submeshIndex].Name))
		{
			CreditsScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIB02", submeshNames->Names[submeshIndex].Name))
		{
			NavigationScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIB03", submeshNames->Names[submeshIndex].Name))
		{
			CreatureScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIB04", submeshNames->Names[submeshIndex].Name))
		{
			VillageLifeScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIB05", submeshNames->Names[submeshIndex].Name))
		{
			MiraclesScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIB06", submeshNames->Names[submeshIndex].Name))
		{
			MiscScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIB07", submeshNames->Names[submeshIndex].Name))
		{
			HistoryScrollSubMesh = &submeshNames->Names[submeshIndex];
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
		if (CreditsScrollTexture != NULL)
		{
			CreditsScrollTexture->Release();
		}
		if (NavigationScrollTexture != NULL)
		{
			NavigationScrollTexture->Release();
		}
		if (CreatureScrollTexture != NULL)
		{
			CreatureScrollTexture->Release();
		}
		if (HistoryScrollTexture != NULL)
		{
			HistoryScrollTexture->Release();
		}
		if (VillageLifeScrollTexture != NULL)
		{
			VillageLifeScrollTexture->Release();
		}
		if (MiraclesScrollTexture != NULL)
		{
			MiraclesScrollTexture->Release();
		}
		if (MiscScrollTexture != NULL)
		{
			MiscScrollTexture->Release();
		}
		CreditsScrollTexture = NULL;
		NavigationScrollTexture = NULL;
		CreatureScrollTexture = NULL;
		HistoryScrollTexture = NULL;
		VillageLifeScrollTexture = NULL;
		MiraclesScrollTexture = NULL;
		MiscScrollTexture = NULL;
		if (CreditsScrollMaterial != NULL)
		{
			CreditsScrollMaterial->texture = NULL;
		}
		if (NavigationScrollMaterial != NULL)
		{
			NavigationScrollMaterial->texture = NULL;
		}
		if (CreatureScrollMaterial != NULL)
		{
			CreatureScrollMaterial->texture = NULL;
		}
		if (HistoryScrollMaterial != NULL)
		{
			HistoryScrollMaterial->texture = NULL;
		}
		if (VillageLifeScrollMaterial != NULL)
		{
			VillageLifeScrollMaterial->texture = NULL;
		}
		if (MiraclesScrollMaterial != NULL)
		{
			MiraclesScrollMaterial->texture = NULL;
		}
		if (MiscScrollMaterial != NULL)
		{
			MiscScrollMaterial->texture = NULL;
		}
		CreditsScrollMaterial = NULL;
		NavigationScrollMaterial = NULL;
		CreatureScrollMaterial = NULL;
		HistoryScrollMaterial = NULL;
		VillageLifeScrollMaterial = NULL;
		MiraclesScrollMaterial = NULL;
		MiscScrollMaterial = NULL;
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
		if (NumNavigationSeen < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumNavigationSeen; i++)
			{
				if (NavigationSeen[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	case DYK_CREATURE:
		if (NumCreatureSeen < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumCreatureSeen; i++)
			{
				if (CreatureSeen[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	case DYK_VILLAGE_LIFE:
		if (NumVillageLifeSeen < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumVillageLifeSeen; i++)
			{
				if (VillageLifeSeen[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	case DYK_MIRACLES:
		if (NumMiraclesSeen < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumMiraclesSeen; i++)
			{
				if (MiraclesSeen[i] == script_id)
				{
					return true;
				}
			}
		}
		break;
	case DYK_MISC:
		if (NumMiscSeen < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumMiscSeen; i++)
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
		if (NumNavigationSeen < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumNavigationSeen; i++)
			{
				if (NavigationSeen[i] == script_id)
				{
					return;
				}
			}
			NavigationSeen[NumNavigationSeen] = script_id;
			NumNavigationSeen++;
		}
		break;
	case DYK_CREATURE:
		if (NumCreatureSeen < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumCreatureSeen; i++)
			{
				if (CreatureSeen[i] == script_id)
				{
					return;
				}
			}
			CreatureSeen[NumCreatureSeen] = script_id;
			NumCreatureSeen++;
		}
		break;
	case DYK_VILLAGE_LIFE:
		if (NumVillageLifeSeen < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumVillageLifeSeen; i++)
			{
				if (VillageLifeSeen[i] == script_id)
				{
					return;
				}
			}
			VillageLifeSeen[NumVillageLifeSeen] = script_id;
			NumVillageLifeSeen++;
		}
		break;
	case DYK_MIRACLES:
		if (NumMiraclesSeen < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumMiraclesSeen; i++)
			{
				if (MiraclesSeen[i] == script_id)
				{
					return;
				}
			}
			MiraclesSeen[NumMiraclesSeen] = script_id;
			NumMiraclesSeen++;
		}
		break;
	case DYK_MISC:
		if (NumMiscSeen < CREDITS_ROOM_DYK_MAX)
		{
			for (unsigned int i = 0; i < NumMiscSeen; i++)
			{
				if (MiscSeen[i] == script_id)
				{
					return;
				}
			}
			MiscSeen[NumMiscSeen] = script_id;
			NumMiscSeen++;
		}
		break;
	}
}

void CreditsRoom::DYKSave(GameOSFile& file)
{
	file.WriteArray(NavigationSeen, NumNavigationSeen);
	file.WriteIt(NumNavigationSeen);
	file.WriteArray(CreatureSeen, NumCreatureSeen);
	file.WriteIt(NumCreatureSeen);
	file.WriteArray(VillageLifeSeen, NumVillageLifeSeen);
	file.WriteIt(NumVillageLifeSeen);
	file.WriteArray(MiraclesSeen, NumMiraclesSeen);
	file.WriteIt(NumMiraclesSeen);
	file.WriteArray(MiscSeen, NumMiscSeen);
	file.WriteIt(NumMiscSeen);
}

void CreditsRoom::DYKLoad(GameOSFile& file)
{
	file.ReadArray(NavigationSeen);
	file.ReadIt(NumNavigationSeen);
	file.ReadArray(CreatureSeen);
	file.ReadIt(NumCreatureSeen);
	file.ReadArray(VillageLifeSeen);
	file.ReadIt(NumVillageLifeSeen);
	file.ReadArray(MiraclesSeen);
	file.ReadIt(NumMiraclesSeen);
	file.ReadArray(MiscSeen);
	file.ReadIt(NumMiscSeen);
}

void CreditsRoom::Clear()
{
	CreditsScrollTexture = NULL;
	NavigationScrollTexture = NULL;
	CreatureScrollTexture = NULL;
	HistoryScrollTexture = NULL;
	VillageLifeScrollTexture = NULL;
	MiraclesScrollTexture = NULL;
	MiscScrollTexture = NULL;
	NavigationScrollMaterial = NULL;
	CreditsScrollMaterial = NULL;
	CreatureScrollMaterial = NULL;
	VillageLifeScrollMaterial = NULL;
	MiraclesScrollMaterial = NULL;
	MiscScrollMaterial = NULL;
	HistoryScrollMaterial = NULL;
	CreditsScrollSubMesh = NULL;
	NavigationScrollSubMesh = NULL;
	CreatureScrollSubMesh = NULL;
	VillageLifeScrollSubMesh = NULL;
	MiraclesScrollSubMesh = NULL;
	MiscScrollSubMesh = NULL;
	HistoryScrollSubMesh = NULL;
	memset(DidYouKnowScrollText, 0, sizeof(DidYouKnowScrollText));
	DidYouKnowScrollOffset = 0;
	DidYouKnowScrollNumLines = 0;
	NumNavigationSeen = 0;
	memset(NavigationSeen, 0, sizeof(NavigationSeen));
	NumCreatureSeen = 0;
	memset(CreatureSeen, 0, sizeof(CreatureSeen));
	NumVillageLifeSeen = 0;
	memset(VillageLifeSeen, 0, sizeof(VillageLifeSeen));
	NumMiraclesSeen = 0;
	memset(MiraclesSeen, 0, sizeof(MiraclesSeen));
	NumMiscSeen = 0;
	memset(MiscSeen, 0, sizeof(MiscSeen));
	memset(CreditsScrollText, 0, sizeof(CreditsScrollText));
	CreditsScrollOffset = 0;
	CreditsScrollNumLines = 0;
	memset(NavigationScrollText, 0, sizeof(NavigationScrollText));
	NavigationScrollOffset = 0;
	NavigationScrollNumLines = 0;
	memset(MiraclesScrollText, 0, sizeof(MiraclesScrollText));
	MiraclesScrollOffset = 0;
	MiraclesScrollNumLines = 0;
	memset(CreatureScrollText, 0, sizeof(CreatureScrollText));
	CreatureScrollOffset = 0;
	CreatureScrollNumLines = 0;
	memset(VillageLifeScrollText, 0, sizeof(VillageLifeScrollText));
	VillageLifeScrollOffset = 0;
	VillageLifeScrollNumLines = 0;
	memset(MiscScrollText, 0, sizeof(MiscScrollText));
	MiscScrollOffset = 0;
	MiscScrollNumLines = 0;
	memset(HistoryScrollText, 0, sizeof(HistoryScrollText));
	HistoryScrollOffset = 0;
	HistoryScrollNumLines = 0;
	HistoryPage = 0;
	SelectedScroll = CREDITS_ROOM_SCROLL_NONE;
}

int                 CreditsRoom::HistoryPage = 0;
LH3DTexture*        CreditsRoom::CreditsScrollTexture;
LH3DTexture*        CreditsRoom::NavigationScrollTexture;
LH3DTexture*        CreditsRoom::CreatureScrollTexture;
LH3DTexture*        CreditsRoom::HistoryScrollTexture;
LH3DTexture*        CreditsRoom::VillageLifeScrollTexture;
LH3DTexture*        CreditsRoom::MiraclesScrollTexture;
LH3DTexture*        CreditsRoom::MiscScrollTexture;
LH3DMaterial*       CreditsRoom::NavigationScrollMaterial;
LH3DMaterial*       CreditsRoom::CreditsScrollMaterial;
LH3DMaterial*       CreditsRoom::CreatureScrollMaterial;
LH3DMaterial*       CreditsRoom::VillageLifeScrollMaterial;
LH3DMaterial*       CreditsRoom::MiraclesScrollMaterial;
LH3DMaterial*       CreditsRoom::MiscScrollMaterial;
LH3DMaterial*       CreditsRoom::HistoryScrollMaterial;
SubmeshName*        CreditsRoom::CreditsScrollSubMesh = NULL;
SubmeshName*        CreditsRoom::NavigationScrollSubMesh = NULL;
SubmeshName*        CreditsRoom::CreatureScrollSubMesh = NULL;
SubmeshName*        CreditsRoom::VillageLifeScrollSubMesh = NULL;
SubmeshName*        CreditsRoom::MiraclesScrollSubMesh = NULL;
SubmeshName*        CreditsRoom::MiscScrollSubMesh = NULL;
SubmeshName*        CreditsRoom::HistoryScrollSubMesh = NULL;
wchar_t             CreditsRoom::DidYouKnowScrollText[CREDITS_ROOM_TEXT_SIZE];
long                CreditsRoom::DidYouKnowScrollOffset = 0;
unsigned long       CreditsRoom::DidYouKnowScrollNumLines = 0;
uint32_t            CreditsRoom::NumNavigationSeen = 0;
uint32_t            CreditsRoom::NavigationSeen[CREDITS_ROOM_DYK_MAX];
uint32_t            CreditsRoom::NumCreatureSeen = 0;
uint32_t            CreditsRoom::CreatureSeen[CREDITS_ROOM_DYK_MAX];
uint32_t            CreditsRoom::NumVillageLifeSeen = 0;
uint32_t            CreditsRoom::VillageLifeSeen[CREDITS_ROOM_DYK_MAX];
uint32_t            CreditsRoom::NumMiraclesSeen = 0;
uint32_t            CreditsRoom::MiraclesSeen[CREDITS_ROOM_DYK_MAX];
uint32_t            CreditsRoom::NumMiscSeen = 0;
uint32_t            CreditsRoom::MiscSeen[CREDITS_ROOM_DYK_MAX];
wchar_t             CreditsRoom::CreditsScrollText[CREDITS_ROOM_TEXT_SIZE];
long                CreditsRoom::CreditsScrollOffset = 0;
unsigned long       CreditsRoom::CreditsScrollNumLines = 0;
wchar_t             CreditsRoom::NavigationScrollText[CREDITS_ROOM_TEXT_SIZE];
long                CreditsRoom::NavigationScrollOffset = 0;
unsigned long       CreditsRoom::NavigationScrollNumLines = 0;
wchar_t             CreditsRoom::MiraclesScrollText[CREDITS_ROOM_TEXT_SIZE];
long                CreditsRoom::MiraclesScrollOffset = 0;
unsigned long       CreditsRoom::MiraclesScrollNumLines = 0;
wchar_t             CreditsRoom::CreatureScrollText[CREDITS_ROOM_TEXT_SIZE];
long                CreditsRoom::CreatureScrollOffset = 0;
unsigned long       CreditsRoom::CreatureScrollNumLines = 0;
wchar_t             CreditsRoom::VillageLifeScrollText[CREDITS_ROOM_TEXT_SIZE];
long                CreditsRoom::VillageLifeScrollOffset = 0;
unsigned long       CreditsRoom::VillageLifeScrollNumLines = 0;
wchar_t             CreditsRoom::MiscScrollText[CREDITS_ROOM_TEXT_SIZE];
long                CreditsRoom::MiscScrollOffset = 0;
unsigned long       CreditsRoom::MiscScrollNumLines = 0;
wchar_t             CreditsRoom::HistoryScrollText[CREDITS_ROOM_TEXT_SIZE];
long                CreditsRoom::HistoryScrollOffset = 0;
unsigned long       CreditsRoom::HistoryScrollNumLines = 0;
CREDITS_ROOM_SCROLL CreditsRoom::SelectedScroll = CREDITS_ROOM_SCROLL_NONE;
