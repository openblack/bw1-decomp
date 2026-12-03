#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "SaveGameRoom.h"

#include <stdio.h>   /* For sprintf, swprintf */
#include <stdlib.h>  /* For atoi */
#include <string.h>  /* For memset, strcmp, strcpy, _stricmp, wcscpy, wcslen */
#include <time.h>    /* For localtime, time */
#include <windows.h> /* For GetDateFormat, GetTimeFormat */

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For struct LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DText.h>          /* For CHAR2WCHAR, struct GatheringText */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */
#include <Lionhead/LHFile/ver3.0/LHDir.h>                   /* For struct LHDir */
#include <Lionhead/LHFile/ver3.0/LHReleasedOSFile.h>        /* For struct LHReleasedOSFile */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For struct LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For operator new(size_t, const char*, uint32_t) */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>                /* For UNICODE_sprintf */

#include "ColourConstants.h"   /* For White */
#include "ControlHand.h"       /* For class CHand */
#include "Game.h"              /* For class GGame */
#include "GameLandConstants.h" /* For GAME_NUM_CAMPAIGN_LANDS */
#include "GameTimeConstants.h"
#include "HelpText.h"        /* For struct HelpTextData */
#include "Temple.h"          /* For struct Temple */
#include "WorldRoomCamera.h" /* For struct InnerCamera, enum WORLD_ROOM_DOOR */

uint32_t SaveGameRoom::SlotNames[SAVE_GAME_ROOM_SLOT_COUNT] = {
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	0,                     //
	HELP_TEXT_TOOLTIP_157, //
	HELP_TEXT_TOOLTIP_159, //
	HELP_TEXT_TOOLTIP_159, //
	HELP_TEXT_TOOLTIP_159, //
	HELP_TEXT_TOOLTIP_158, //
	HELP_TEXT_TOOLTIP_155, //
	HELP_TEXT_TOOLTIP_160, //
};

TempleSaveGame::TempleSaveGame(long slot)
{
	Slot = slot;
	UpdateDateAndTime();
	memset(Name, 0, sizeof(Name));
}

TempleSaveGame::~TempleSaveGame() {}

void TempleSaveGame::UpdateDateAndTime()
{
	memset(DateAndTime, 0, sizeof(DateAndTime));
	time_t now;
	time(&now);
	localtime(&now);
	wchar_t dateText[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH] = L"";
	wchar_t timeText[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH] = L"";
	char    buffer[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH] = "";
	int     dateLength = GetDateFormatW(LOCALE_USER_DEFAULT, DATE_LONGDATE, NULL, NULL, dateText, 0);
	if (!dateLength)
	{
		dateLength = GetDateFormatA(LOCALE_USER_DEFAULT, DATE_SHORTDATE, NULL, NULL, buffer, 0);
		if (dateLength < TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH)
		{
			dateLength = GetDateFormatA(LOCALE_USER_DEFAULT, DATE_SHORTDATE, NULL, NULL, buffer, dateLength + 1);
			wcscpy(dateText, CHAR2WCHAR(buffer));
		}
	}
	else if (dateLength < TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH)
	{
		dateLength = GetDateFormatW(LOCALE_USER_DEFAULT, DATE_LONGDATE, NULL, NULL, dateText, dateLength + 1);
	}
	int timeLength = GetTimeFormatW(LOCALE_USER_DEFAULT, 0, NULL, NULL, timeText, 0);
	if (!timeLength)
	{
		timeLength = GetTimeFormatA(LOCALE_USER_DEFAULT, 0, NULL, NULL, buffer, 0);
		if (timeLength < TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH)
		{
			timeLength = GetTimeFormatA(LOCALE_USER_DEFAULT, 0, NULL, NULL, buffer, timeLength + 1);
			wcscpy(timeText, CHAR2WCHAR(buffer));
		}
	}
	else if (timeLength < TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH)
	{
		timeLength = GetTimeFormatW(LOCALE_USER_DEFAULT, 0, NULL, NULL, timeText, timeLength + 1);
	}
	if (dateLength + timeLength < TEMPLE_SAVE_GAME_MAX_DATE_AND_TIME_LENGTH)
	{
		swprintf(DateAndTime, L"%s %s", timeText, dateText);
	}
	else
	{
		wcscpy(DateAndTime, L"");
	}
}

SaveGameRoom::SaveGameRoom() : PictureRoomBase("SaveGame Room")
{
	Clear();
	LoadOptionData(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? "Data\\Citadel\\engine\\savegamelo.l3d"
	                                                          : "Data\\Citadel\\engine\\savegame.l3d",
	               SAVE_GAME_ROOM_CONTROL_COUNT, ControlSetCallbacks, ControlGetCallbacks, Controls);
	RoomPosition = LHPoint(-87.0f, 0.0f, -87.0f);
	MeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\savegamelo.l3d"
	                                                      : "data\\citadel\\engine\\savegame.l3d";
	LightsName = "data\\citadel\\engine\\savegame.glw";
	CameraName = "data\\citadel\\engine\\savegame.cam";
	DomeMeshName = "data\\citadel\\engine\\savegamedome.l3d";
	FloorMeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\savegamefloorlo.l3d"
	                                                           : "data\\citadel\\engine\\savegamefloor.l3d";
	ExtraMeshName = NULL;
	RoomType = TEMPLE_ROOM_SAVE_GAME;
	strcpy(HelpScriptName, "CitadelSaveGameRoomHelp");
}

void SaveGameRoom::CloseEngine()
{
	if (!EngineInitialised)
	{
		return;
	}
	PictureRoomBase::CloseEngine();
	SaveGames.DeleteAll();
	DestroyPictureTextures();
	ScrollTexture->Release();
	ScrollTexture = NULL;
	ScrollMaterial->texture = NULL;
	ScrollMaterial = NULL;
	PictureTexture->Release();
	PictureTexture = NULL;
	PictureMaterial->texture = NULL;
	PictureMaterial = NULL;
}

void SaveGameRoom::InitEngine()
{
	LHReleasedOSFile file;
	if (EngineInitialised)
	{
		return;
	}
	PictureRoomBase::InitEngine();
	char  searchPath[MAX_PATH];
	char  savePath[MAX_PATH];
	LHDir dir;
	char  path[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePath(savePath);
	sprintf(searchPath, "%s\\*.*", savePath);
	LH_FILE_RESULT result = file.DirFindFirst(searchPath, &dir, FILE_ATTRIBUTE_DIRECTORY);
	CurrentSaveGameExists = false;
	CurrentSaveGame = NULL;
	while (result == LH_FILE_RESULT_OK)
	{
		if (strcmp(dir.name, ".") && strcmp(dir.name, ".."))
		{
			sprintf(path, "%s\\%s", savePath, dir.name);
			TempleSaveGame* saveGame = NEW(288) TempleSaveGame(0);
			if (!strcmp(dir.name, "15") || !strcmp(dir.name, "16") || !strcmp(dir.name, "17"))
			{
				sprintf(path, "%s\\%d", path, GGame::g_game->LandNumber);
			}
			if (GGame::g_game->LandNumber > 1 && !strcmp(dir.name, "14"))
			{
				sprintf(path, "%s\\%d", path, GGame::g_game->LandNumber - 1);
			}
			if (GGame::g_game->LandNumber < GAME_NUM_CAMPAIGN_LANDS - 1 && GGame::g_game->LandNumber > 0 &&
			    !strcmp(dir.name, "18"))
			{
				sprintf(path, "%s\\%d", path, GGame::g_game->LandNumber + 1);
			}
			if (!LoadGameInfo(path, saveGame, atoi(dir.name)))
			{
				delete saveGame;
			}
			else
			{
				SaveGames.AddToEnd(saveGame);
			}
		}
		result = file.DirFindNext(&dir);
	}
	file.DirFindEnd(&dir);
	ScrollTexture = LH3DTexture::Create("Data\\Textures\\ChallengeScroll.raw",
	                                    LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	ScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, ScrollTexture);
	PictureTexture = LH3DTexture::Create("Data\\Textures\\PictureTexture.raw",
	                                     LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	PictureMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, PictureTexture);
	PictureMaterial->AlphaReference = SAVE_GAME_ROOM_PICTURE_ALPHA_REFERENCE;
	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	for (uint32_t submeshIndex = 0; submeshIndex < submeshNames->Count; submeshIndex++)
	{
		if (!_stricmp("LH_Scroll_Savegame", submeshNames->Names[submeshIndex].Name))
		{
			ScrollSubMesh = &submeshNames->Names[submeshIndex];
			break;
		}
	}
	MakeScrollText(false);
}

void SaveGameRoom::PreToolTipProcess()
{
	ToolTipAction = BINDABLE_ACTION_MOVE;
	ToolTipText = HELP_TEXT_TOOLTIP_MOVE;
	ToolTipAlign =
		static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);
	ButtonHighlighted = false;
	PictureHighlighted = false;
#ifdef VERSION_BW1W130
	CHand::GloveHelpCue = CHAND_GLOVE_HELP_CUE_DEFAULT;
#endif
	if (camera->HighlightedDoor == WORLD_ROOM_DOOR_SAVE_GAME && People == NULL)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_41;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
#ifdef VERSION_BW1W130
		CHand::GloveHelpCue = CHAND_GLOVE_HELP_CUE_INTERACT;
#endif
	}
}

void SaveGameRoom::Draw()
{
	PictureRoomBase::Draw();
	if (camera->ZoomProgress != 0.0f && HiResPictureShown)
	{
		LH3DColor yellow;
		LH3DColor black;
		yellow.Set(camera->ZoomProgress * LH3D_COLOR_CHANNEL_MAX, 0xff, 0xff, 0x00);
		black.Set(camera->ZoomProgress * LH3D_COLOR_CHANNEL_MAX, 0x00, 0x00, 0x00);
		wchar_t text[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
		memset(text, 0, sizeof(text));
		TempleSaveGame* saveGame = NULL;
		uint32_t        textWidth;
		uint32_t        y;
		for (uint32_t i = 0; i < SaveGames.count; i++)
		{
			TempleSaveGame* current = SaveGames.GetAtPosition(i);
			if (current->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND == HiResPictureIndex)
			{
				saveGame = current;
			}
		}
		if (saveGame != NULL)
		{
			wchar_t dateAndTime[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
			wchar_t name[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
			memset(dateAndTime, 0, sizeof(dateAndTime));
			memset(name, 0, sizeof(name));
			memset(text, 0, sizeof(text));
			wcscpy(dateAndTime, saveGame->DateAndTime);
			wcscpy(name, saveGame->Name);
			swprintf(text, L"%s", dateAndTime);
			textWidth = ScrollFont->GetStringWidth(text, wcslen(text), GetScrollTextSize());
			uint32_t x = (LHSys::GetScreen().Width() - textWidth) / 2;
			ScrollFont->DrawTextRaw(text, wcslen(text), x, SAVE_GAME_ROOM_TEXT_TOP, SAVE_GAME_ROOM_TEXT_Z,
			                        GetScrollTextSize(), &black, false, NULL, 0.0f, SAVE_GAME_ROOM_TEXT_CLIP_BOTTOM);
			ScrollFont->DrawTextRaw(text, wcslen(text), x + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                        SAVE_GAME_ROOM_TEXT_TOP + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET, SAVE_GAME_ROOM_TEXT_Z,
			                        GetScrollTextSize(), &yellow, false, NULL, 0.0f, SAVE_GAME_ROOM_TEXT_CLIP_BOTTOM);
			swprintf(text, L"%s", name);
			textWidth = ScrollFont->GetStringWidth(text, wcslen(text), GetScrollTextSize());
			y = GetScrollTextSize() + SAVE_GAME_ROOM_TEXT_TOP;
			ScrollFont->DrawTextA(text, LHSys::GetScreen().Width() / 4, 0.0f, y + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                      LHSys::GetScreen().Width() / 4 * 3, LHSys::GetScreen().Height(),
			                      LHSys::GetScreen().Height(), y + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                      SAVE_GAME_ROOM_TEXT_Z, GetScrollTextSize(), &black, true, true, false);
			ScrollFont->DrawTextA(text, LHSys::GetScreen().Width() / 4, 0.0f, y, LHSys::GetScreen().Width() / 4 * 3,
			                      LHSys::GetScreen().Height(), LHSys::GetScreen().Height(), y, SAVE_GAME_ROOM_TEXT_Z,
			                      GetScrollTextSize(), &yellow, true, true, false);
		}
#ifdef VERSION_BW1WCI
		else if (HiResPictureIndex >= SAVE_GAME_ROOM_VORTEX_SLOT)
#else
		else if (HiResPictureIndex > SAVE_GAME_ROOM_LAST_NORMAL_SLOT)
#endif
		{
			wchar_t slotName[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
			float   landNumber = GGame::g_game->LandNumber;
			UNICODE_sprintf(slotName, HelpTextDataBase::HelpTextDatabase.GetHelpText(SlotNames[HiResPictureIndex]),
			                landNumber);
			textWidth = ScrollFont->GetStringWidth(slotName, wcslen(slotName), GetScrollTextSize());
			y = GetScrollTextSize() + SAVE_GAME_ROOM_TEXT_TOP;
			ScrollFont->DrawTextA(slotName, LHSys::GetScreen().Width() / 4, 0.0f, y + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                      LHSys::GetScreen().Width() / 4 * 3, LHSys::GetScreen().Height(),
			                      LHSys::GetScreen().Height(), y + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                      SAVE_GAME_ROOM_TEXT_Z, GetScrollTextSize(), &black, true, true, false);
			ScrollFont->DrawTextA(slotName, LHSys::GetScreen().Width() / 4, 0.0f, y, LHSys::GetScreen().Width() / 4 * 3,
			                      LHSys::GetScreen().Height(), LHSys::GetScreen().Height(), y, SAVE_GAME_ROOM_TEXT_Z,
			                      GetScrollTextSize(), &yellow, true, true, false);
		}
	}
	SaveGameRoom* room = static_cast<SaveGameRoom*>(GGame::g_game->temple->GetRoom(TEMPLE_ROOM_SAVE_GAME));
	if (!ShowScrollText)
	{
		if (room->camera->ZoomProgress > SAVE_GAME_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
		{
			ShowScrollText = true;
		}
		return;
	}
	MakeScrollText(true);
	if (room->camera->ZoomProgress <= SAVE_GAME_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD)
	{
		ShowScrollText = false;
		MakeScrollText(false);
	}
}
