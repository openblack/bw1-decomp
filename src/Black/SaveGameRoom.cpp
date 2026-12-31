#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "SaveGameRoom.h"

#include <stdio.h>   /* For sprintf, swprintf */
#include <stdlib.h>  /* For atoi */
#include <string.h>  /* For memset, strcmp, strcpy, _stricmp, wcscpy, wcslen */
#include <time.h>    /* For localtime, time */
#include <windows.h> /* For GetDateFormat, GetTimeFormat */

#include <chlasm/AudioSFX.h>
#include <chlasm/LHSample.h>

#include <Lionhead/LH3DLib/development/LH3DCT.h>            /* For struct LH3DCT */
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For struct LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DText.h>          /* For CHAR2WCHAR, struct GatheringText */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */
#include <Lionhead/LHFile/ver3.0/LHDir.h>                   /* For struct LHDir */
#include <LHALL/Released/Headers/LHReleasedOSFile.h>        /* For struct LHReleasedOSFile */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For operator new(size_t, const char*, uint32_t) */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>                /* For UNICODE_sprintf */

#include "ChallengeRoom.h"        /* For class ChallengeRoom */
#include "ColourConstants.h"      /* For White */
#include "ControlHand.h"          /* For class CHand */
#include "DialogBoxSaveMessage.h" /* For class DialogBoxSaveMessage */
#include "Audio.h"                /* For class GAudio */
#include "Game.h"                 /* For class GGame */
#include "GameOSFile.h"           /* For class GameOSFile */
#include "GameLandConstants.h"    /* For GAME_NUM_CAMPAIGN_LANDS */
#include "GameTimeConstants.h"
#include "Global.h"          /* For struct GGlobal */
#include "HelpText.h"        /* For struct HelpTextData */
#include "PlayerProfile.h"   /* For struct PlayerProfile */
#include "Temple.h"          /* For struct Temple */
#include "WorldRoom.h"       /* For class WorldRoom */
#include "WorldRoomCamera.h" /* For struct InnerCamera, enum WORLD_ROOM_DOOR */
#include <Lionhead/LH3DLib/development/ScriptedScreenShot.h>

#if defined(VERSION_BW1W130)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 2695 ? 0 : 2))
#elif defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line)                                                                                            \
	((line) + ((line) < 2695 ? 0 : (line) < 2794 ? 6 : (line) < 2796 ? 13 : (line) < 2798 ? 17 : 19))
#endif

uint32_t SaveGameRoom::SlotNames[SAVE_GAME_ROOM_SLOT_COUNT] = {
	0, //
	0, //
	0, //
	0, //
	0, //
	0, //
	0, //
	0, //
	0, //
	0, //
	0, //
	0, //
	0, //
	0, //
#ifdef VERSION_BW1WCI
	HELP_TEXT_DIALOG_AUTOSAVE, //
	HELP_TEXT_DIALOG_AUTOSAVE, //
	HELP_TEXT_DIALOG_AUTOSAVE, //
	HELP_TEXT_DIALOG_AUTOSAVE, //
	HELP_TEXT_DIALOG_AUTOSAVE, //
#else
	HELP_TEXT_TOOLTIP_157, //
	HELP_TEXT_TOOLTIP_159, //
	HELP_TEXT_TOOLTIP_159, //
	HELP_TEXT_TOOLTIP_159, //
	HELP_TEXT_TOOLTIP_158, //
#endif
	HELP_TEXT_TOOLTIP_155, //
	HELP_TEXT_TOOLTIP_160, //
};

wchar_t SaveGameRoom::SaveGameName[0x40] = L"";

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
	__asm { mov eax, 0 }
	int dateLength = GetDateFormatW(LOCALE_USER_DEFAULT, DATE_LONGDATE, NULL, NULL, dateText, 0);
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
		__asm { mov eax, 0 }
		dateLength = GetDateFormatW(LOCALE_USER_DEFAULT, DATE_LONGDATE, NULL, NULL, dateText, dateLength + 1);
	}
	__asm { mov eax, 0 }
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
		__asm { mov eax, 0 }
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

SaveGameRoom::~SaveGameRoom()
{
	SaveGames.DeleteAll();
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

int SaveGameRoom::CountSaveGames()
{
	LHReleasedOSFile file;
	char             searchPath[MAX_PATH];
	char             savePath[MAX_PATH];
	LHDir            dir;
	GGame::g_game->path_creator.GetSaveGamePath(savePath);
	sprintf(searchPath, "%s\\*.*", savePath);
	int            count = 0;
	LH_FILE_RESULT result = file.DirFindFirst(searchPath, &dir, FILE_ATTRIBUTE_DIRECTORY);
	while (result == LH_FILE_RESULT_OK)
	{
		if (strcmp(dir.name, ".") && strcmp(dir.name, ".."))
		{
			count++;
		}
		result = file.DirFindNext(&dir);
	}
	file.DirFindEnd(&dir);
	return count;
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
#ifdef VERSION_BW1WCI
			if (!strcmp(dir.name, "14") || !strcmp(dir.name, "15") || !strcmp(dir.name, "16") ||
			    !strcmp(dir.name, "17") || !strcmp(dir.name, "18"))
			{
				sprintf(path, "%s\\%d", path, GGame::g_game->LandNumber);
			}
#else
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
#endif
			if (!LoadGameInfo(path, saveGame, atoi(dir.name)))
			{
				delete saveGame;
			}
			else
			{
				SaveGames.AddToLast(saveGame);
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
	if (camera->HighlightedDoor == WORLD_ROOM_DOOR_SAVE_GAME && MouseState == TEMPLE_ROOM_MOUSE_IDLE)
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
			uint32_t x = (LHSystem::GetScreen().Width() - textWidth) / 2;
			ScrollFont->DrawTextRaw(text, wcslen(text), x, SAVE_GAME_ROOM_TEXT_TOP, SAVE_GAME_ROOM_TEXT_Z,
			                        GetScrollTextSize(), &black, false, NULL, 0.0f, SAVE_GAME_ROOM_TEXT_CLIP_BOTTOM);
			ScrollFont->DrawTextRaw(text, wcslen(text), x + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                        SAVE_GAME_ROOM_TEXT_TOP + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET, SAVE_GAME_ROOM_TEXT_Z,
			                        GetScrollTextSize(), &yellow, false, NULL, 0.0f, SAVE_GAME_ROOM_TEXT_CLIP_BOTTOM);
			swprintf(text, L"%s", name);
			textWidth = ScrollFont->GetStringWidth(text, wcslen(text), GetScrollTextSize());
			y = GetScrollTextSize() + SAVE_GAME_ROOM_TEXT_TOP;
			ScrollFont->DrawTextA(text, LHSystem::GetScreen().Width() / 4, 0.0f, y + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                      LHSystem::GetScreen().Width() / 4 * 3, LHSystem::GetScreen().Height(),
			                      LHSystem::GetScreen().Height(), y + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET,
			                      SAVE_GAME_ROOM_TEXT_Z, GetScrollTextSize(), &black, true, true, false);
			ScrollFont->DrawTextA(text, LHSystem::GetScreen().Width() / 4, 0.0f, y,
			                      LHSystem::GetScreen().Width() / 4 * 3, LHSystem::GetScreen().Height(),
			                      LHSystem::GetScreen().Height(), y, SAVE_GAME_ROOM_TEXT_Z, GetScrollTextSize(),
			                      &yellow, true, true, false);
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
			ScrollFont->DrawTextA(slotName, LHSystem::GetScreen().Width() / 4, 0.0f,
			                      y + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET, LHSystem::GetScreen().Width() / 4 * 3,
			                      LHSystem::GetScreen().Height(), LHSystem::GetScreen().Height(),
			                      y + SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET, SAVE_GAME_ROOM_TEXT_Z, GetScrollTextSize(),
			                      &black, true, true, false);
			ScrollFont->DrawTextA(slotName, LHSystem::GetScreen().Width() / 4, 0.0f, y,
			                      LHSystem::GetScreen().Width() / 4 * 3, LHSystem::GetScreen().Height(),
			                      LHSystem::GetScreen().Height(), y, SAVE_GAME_ROOM_TEXT_Z, GetScrollTextSize(),
			                      &yellow, true, true, false);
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

void SaveGameRoom::Update()
{
	PictureRoomBase::Update();
}

bool32_t SaveGameRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	return PictureRoomBase::UpdateMouse(coord, message);
}

bool32_t SaveGameRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return PictureRoomBase::UpdateKeyboard(key, modifiers);
}

// BW1W120 00bec284
extern TempleRoomsEnum CurrentRoom;

void SaveGameRoom::FindTextureFilenameHiRes(char* name, unsigned long slot)
{
	sprintf(name, SAVE_GAME_ROOM_HIRES_PICTURE_FILENAME, slot);
}

#ifndef VERSION_BW1W100
void SaveGameRoom::FindTextureFilenameHiResA(char* name, unsigned long slot)
{
	sprintf(name, SAVE_GAME_ROOM_HIRES_ALPHA_PICTURE_FILENAME, slot);
}
#endif

void SaveGameRoom::FindTextureFilenameLoRes(char* name, unsigned long slot)
{
	sprintf(name, SAVE_GAME_ROOM_LORES_PICTURE_FILENAME, slot);
}

void SaveGameRoom::FindTextureFilenameTemporary(char* name)
{
	sprintf(name, SAVE_GAME_ROOM_TEMPORARY_PICTURE_FILENAME);
}

void SaveGameRoom::FindTextureFilenameHiResWithPath(char* path, unsigned long slot)
{
	char name[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
	char picturesPath[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePicturesPath(picturesPath);
	FindTextureFilenameHiRes(name, slot);
	sprintf(path, "%s\\%s", picturesPath, name);
}

#ifndef VERSION_BW1W100
void SaveGameRoom::FindTextureFilenameHiResAWithPath(char* path, unsigned long slot)
{
	char name[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
	char picturesPath[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePicturesPath(picturesPath);
	FindTextureFilenameHiResA(name, slot);
	sprintf(path, "%s\\%s", picturesPath, name);
}
#endif

void SaveGameRoom::FindTextureFilenameLoResWithPath(char* path, unsigned long slot)
{
	char name[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
	char picturesPath[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePicturesPath(picturesPath);
	FindTextureFilenameLoRes(name, slot);
	sprintf(path, "%s\\%s", picturesPath, name);
}

void SaveGameRoom::FindTextureFilenameTemporaryWithPath(char* path)
{
	char name[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
	char picturesPath[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePicturesPath(picturesPath);
	FindTextureFilenameTemporary(name);
	sprintf(path, "%s\\%s", picturesPath, name);
}

bool32_t SaveGameRoom::SaveGamePictureSet(CallbackData& data, unsigned long slot)
{
	if (SetupBox::GetCurrentActiveBox() == NULL)
	{
		if (GGame::g_game->temple->ActiveRoom->camera->ZoomProgress == 1.0 && HiResPictureShown)
		{
			if (HasPictureIndexGotAChallenge(slot))
			{
				SaveGameLoadButtonSet(data, slot);
				return true;
			}
			if (slot < SAVE_GAME_ROOM_VORTEX_SLOT && !GGame::g_game->GameOverStarted)
			{
				SaveGameSaveButtonSet(data, slot);
				return true;
			}
		}
		else
		{
			GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, 0.0f, 0.0f,
			                                                SAVE_GAME_ROOM_PICTURE_CAMERA_ROLL);
			HiResPictureIndex = slot;
			HiResPictureShown = true;
			MakeHiResPicture(slot);
		}
	}
	return true;
}

bool32_t SaveGameRoom::SaveGamePictureGet(CallbackData& data, unsigned long slot)
{
	wchar_t         name[0x40];
	TempleSaveGame* saveGame = NULL;
	data.Visible = SAVE_GAME_ROOM_PICTURE_VISIBLE;
	data.Material = PictureMaterial;
	if (GGame::g_game->players[GGame::g_game->PlayerIndex].GetAlignmentValue() < 0.0)
	{
		data.V0 = 0.0f;
		data.U0 = 0.0f;
		data.U1 = 0.5f;
		data.V1 = 1.0f;
	}
	else
	{
		data.U0 = 0.5f;
		data.V0 = 0.0f;
		data.V1 = 1.0f;
		data.U1 = 1.0f;
	}
	if (GGame::g_game->temple->GetRoom(TEMPLE_ROOM_SAVE_GAME) == GGame::g_game->temple->ActiveRoom)
	{
		for (uint32_t i = 0; i < SaveGames.count; i++)
		{
			TempleSaveGame* current = SaveGames.GetAtPosition(i);
			if (current->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND == slot)
			{
				saveGame = SaveGames.GetAtPosition(i);
				data.Material = FindPictureAndUV(slot, data.U0, data.V0, data.U1, data.V1);
				data.Visible = SAVE_GAME_ROOM_PICTURE_VISIBLE;
				break;
			}
		}
	}
	if (data.Visible)
	{
		if (data.Highlighted && GGame::g_game->temple->ActiveRoom->camera->ZoomProgress == 0.0 ||
		    data.Highlighted && GGame::g_game->temple->ActiveRoom->camera->ZoomProgress == 1.0 && !HiResPictureShown)
		{
			if (saveGame != NULL)
			{
				wcscpy(name, saveGame->Name);
				if (wcslen(name) != 0)
				{
					ToolTipAction = BINDABLE_ACTION_MOVE;
					ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_IN_TO_SLOT;
					ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
					wcsncpy(ToolTipSlotName, name, SAVE_GAME_ROOM_TOOLTIP_NAME_LENGTH);
					if (wcslen(name) >= SAVE_GAME_ROOM_TOOLTIP_NAME_LENGTH)
					{
						ToolTipSlotName[SAVE_GAME_ROOM_TOOLTIP_NAME_LENGTH - 1] = L'.';
						ToolTipSlotName[SAVE_GAME_ROOM_TOOLTIP_NAME_LENGTH - 2] = L'.';
						ToolTipSlotName[SAVE_GAME_ROOM_TOOLTIP_NAME_LENGTH - 3] = L'.';
					}
				}
				else
				{
					ToolTipAction = BINDABLE_ACTION_MOVE;
					ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_IN;
					ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
				}
			}
			else
			{
				ToolTipAction = BINDABLE_ACTION_MOVE;
				ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_IN;
				ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
			}
			PictureHighlighted = true;
		}
		else if (data.Highlighted && GGame::g_game->temple->ActiveRoom->camera->ZoomProgress == 1.0 &&
		         HiResPictureIndex == slot && !ButtonHighlighted)
		{
			if (HasPictureIndexGotAChallenge(slot))
			{
				ToolTipAction = BINDABLE_ACTION_MOVE;
				ToolTipText = HELP_TEXT_TOOLTIP_43;
				ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
			}
			else if (slot < SAVE_GAME_ROOM_VORTEX_SLOT && !GGame::g_game->GameOverStarted)
			{
				ToolTipAction = BINDABLE_ACTION_MOVE;
				ToolTipText = HELP_TEXT_TOOLTIP_42;
				ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
			}
		}
		else if (GGame::g_game->temple->ActiveRoom->camera->ZoomProgress == 1.0 && HiResPictureIndex == slot &&
		         !data.Highlighted && !ButtonHighlighted && HiResPictureShown == true)
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
			ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
		}
	}
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButtonSet(CallbackData& data, unsigned long slot)
{
	if (SetupBox::GetCurrentActiveBox() == NULL)
	{
		if (!GGame::g_game->path_creator.CheckSaveGamePaths())
		{
			GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
		}
		CurrentSlot = slot;
		CurrentSaveGameExists = false;
		for (uint32_t i = 0; i < SaveGames.count; i++)
		{
			TempleSaveGame* saveGame = SaveGames.GetAtPosition(i);
			if (saveGame->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND == slot)
			{
				CurrentSaveGameExists = true;
				ComfirmForSaveGame();
				CurrentSaveGame = saveGame;
			}
		}
		if (!CurrentSaveGameExists)
		{
			ShowSaveMessage();
		}
	}
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButtonGet(CallbackData& data, unsigned long slot)
{
	if (GGame::g_game->GameOverStarted)
	{
		data.Visible = false;
		return true;
	}
#ifdef VERSION_BW1WCI
	if (slot >= SAVE_GAME_ROOM_VORTEX_SLOT)
#else
	if (slot > SAVE_GAME_ROOM_LAST_NORMAL_SLOT)
#endif
	{
		data.Visible = false;
	}
	else
	{
		TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_SAVE_GAME);
		if (CurrentRoom != TEMPLE_ROOM_COUNT)
		{
			data.Visible = false;
		}
		else if (room->camera->ZoomProgress == 1.0 && HiResPictureShown)
		{
			data.Visible = true;
		}
		else
		{
			data.Visible = false;
		}
		if (data.Highlighted)
		{
			ButtonHighlighted = true;
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_42;
			ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
		}
	}
	return true;
}

bool32_t SaveGameRoom::SaveGameLoadButtonSet(CallbackData& data, unsigned long slot)
{
	if (SetupBox::GetCurrentActiveBox() == NULL)
	{
		CurrentSlot = slot;
		for (uint32_t i = 0; i < SaveGames.count; i++)
		{
			if (SaveGames.GetAtPosition(i)->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND == slot)
			{
				ComfirmForLoadGame();
			}
		}
	}
	return true;
}

bool32_t SaveGameRoom::SaveGameLoadButtonGet(CallbackData& data, unsigned long slot)
{
	data.Material = NULL;
	data.Visible = false;
	for (uint32_t i = 0; i < SaveGames.count; i++)
	{
		if (SaveGames.GetAtPosition(i)->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND == slot &&
		    GGame::g_game->temple->GetRoom(TEMPLE_ROOM_SAVE_GAME)->camera->ZoomProgress == 1.0 && HiResPictureShown)
		{
			data.Visible = true;
		}
	}
	if (data.Highlighted)
	{
		ButtonHighlighted = true;
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_43;
	}
	return true;
}

bool32_t SaveGameRoom::SaveGameDeleteButtonSet(CallbackData& data, unsigned long slot)
{
	if (SetupBox::GetCurrentActiveBox() == NULL)
	{
		CurrentSlot = slot;
		return ComfirmForDeleteGame();
	}
	return false;
}

bool32_t SaveGameRoom::SaveGameDeleteButtonGet(CallbackData& data, unsigned long slot)
{
	data.Material = NULL;
	data.Visible = false;
	for (uint32_t i = 0; i < SaveGames.count; i++)
	{
		if (SaveGames.GetAtPosition(i)->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND == slot &&
		    GGame::g_game->temple->GetRoom(TEMPLE_ROOM_SAVE_GAME)->camera->ZoomProgress == 1.0 && HiResPictureShown)
		{
			data.Visible = true;
		}
	}
	if (data.Highlighted)
	{
		ButtonHighlighted = true;
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_44;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
	return true;
}

bool32_t SaveGameRoom::SaveGamePicture1Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 0);
}

bool32_t SaveGameRoom::SaveGamePicture2Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 1);
}

bool32_t SaveGameRoom::SaveGamePicture3Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 2);
}

bool32_t SaveGameRoom::SaveGamePicture4Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 3);
}

bool32_t SaveGameRoom::SaveGamePicture5Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 4);
}

bool32_t SaveGameRoom::SaveGamePicture6Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 5);
}

bool32_t SaveGameRoom::SaveGamePicture7Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 6);
}

bool32_t SaveGameRoom::SaveGamePicture8Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 7);
}

bool32_t SaveGameRoom::SaveGamePicture9Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 8);
}

bool32_t SaveGameRoom::SaveGamePicture10Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 9);
}

bool32_t SaveGameRoom::SaveGamePicture11Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 10);
}

bool32_t SaveGameRoom::SaveGamePicture12Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 11);
}

bool32_t SaveGameRoom::SaveGamePicture13Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 12);
}

bool32_t SaveGameRoom::SaveGamePicture14Set(CallbackData& data)
{
	return SaveGamePictureSet(data, 13);
}

bool32_t SaveGameRoom::SaveGamePicture15Set(CallbackData& data)
{
	return SaveGamePictureSet(data, SAVE_GAME_ROOM_VORTEX_SLOT);
}

bool32_t SaveGameRoom::SaveGamePicture16Set(CallbackData& data)
{
	return SaveGamePictureSet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGamePicture17Set(CallbackData& data)
{
	return SaveGamePictureSet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT + 1);
}

bool32_t SaveGameRoom::SaveGamePicture18Set(CallbackData& data)
{
	return SaveGamePictureSet(data, SAVE_GAME_ROOM_LAST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGamePicture19Set(CallbackData& data)
{
	return SaveGamePictureSet(data, SAVE_GAME_ROOM_NEXT_LAND_SLOT);
}

bool32_t SaveGameRoom::SaveGamePicture20Set(CallbackData& data)
{
	return SaveGamePictureSet(data, SAVE_GAME_ROOM_INSTANT_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGamePicture21Set(CallbackData& data)
{
	return SaveGamePictureSet(data, SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGamePicture1Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 0);
}

bool32_t SaveGameRoom::SaveGamePicture2Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 1);
}

bool32_t SaveGameRoom::SaveGamePicture3Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 2);
}

bool32_t SaveGameRoom::SaveGamePicture4Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 3);
}

bool32_t SaveGameRoom::SaveGamePicture5Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 4);
}

bool32_t SaveGameRoom::SaveGamePicture6Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 5);
}

bool32_t SaveGameRoom::SaveGamePicture7Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 6);
}

bool32_t SaveGameRoom::SaveGamePicture8Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 7);
}

bool32_t SaveGameRoom::SaveGamePicture9Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 8);
}

bool32_t SaveGameRoom::SaveGamePicture10Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 9);
}

bool32_t SaveGameRoom::SaveGamePicture11Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 10);
}

bool32_t SaveGameRoom::SaveGamePicture12Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 11);
}

bool32_t SaveGameRoom::SaveGamePicture13Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 12);
}

bool32_t SaveGameRoom::SaveGamePicture14Get(CallbackData& data)
{
	return SaveGamePictureGet(data, 13);
}

bool32_t SaveGameRoom::SaveGamePicture15Get(CallbackData& data)
{
	return SaveGamePictureGet(data, SAVE_GAME_ROOM_VORTEX_SLOT);
}

bool32_t SaveGameRoom::SaveGamePicture16Get(CallbackData& data)
{
	return SaveGamePictureGet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGamePicture17Get(CallbackData& data)
{
	return SaveGamePictureGet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT + 1);
}

bool32_t SaveGameRoom::SaveGamePicture18Get(CallbackData& data)
{
	return SaveGamePictureGet(data, SAVE_GAME_ROOM_LAST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGamePicture19Get(CallbackData& data)
{
	return SaveGamePictureGet(data, SAVE_GAME_ROOM_NEXT_LAND_SLOT);
}

bool32_t SaveGameRoom::SaveGamePicture20Get(CallbackData& data)
{
	return SaveGamePictureGet(data, SAVE_GAME_ROOM_INSTANT_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGamePicture21Get(CallbackData& data)
{
	return SaveGamePictureGet(data, SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGameSaveButton1Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 0);
}

bool32_t SaveGameRoom::SaveGameSaveButton2Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 1);
}

bool32_t SaveGameRoom::SaveGameSaveButton3Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 2);
}

bool32_t SaveGameRoom::SaveGameSaveButton4Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 3);
}

bool32_t SaveGameRoom::SaveGameSaveButton5Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 4);
}

bool32_t SaveGameRoom::SaveGameSaveButton6Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 5);
}

bool32_t SaveGameRoom::SaveGameSaveButton7Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 6);
}

bool32_t SaveGameRoom::SaveGameSaveButton8Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 7);
}

bool32_t SaveGameRoom::SaveGameSaveButton9Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 8);
}

bool32_t SaveGameRoom::SaveGameSaveButton10Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 9);
}

bool32_t SaveGameRoom::SaveGameSaveButton11Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 10);
}

bool32_t SaveGameRoom::SaveGameSaveButton12Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 11);
}

bool32_t SaveGameRoom::SaveGameSaveButton13Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 12);
}

bool32_t SaveGameRoom::SaveGameSaveButton14Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, 13);
}

bool32_t SaveGameRoom::SaveGameSaveButton15Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, SAVE_GAME_ROOM_VORTEX_SLOT);
}

bool32_t SaveGameRoom::SaveGameSaveButton16Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGameSaveButton17Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT + 1);
}

bool32_t SaveGameRoom::SaveGameSaveButton18Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, SAVE_GAME_ROOM_LAST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGameSaveButton19Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, SAVE_GAME_ROOM_NEXT_LAND_SLOT);
}

bool32_t SaveGameRoom::SaveGameSaveButton20Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, SAVE_GAME_ROOM_INSTANT_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGameSaveButton21Set(CallbackData& data)
{
	return SaveGameSaveButtonSet(data, SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGameSaveButton1Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 0);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton2Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 1);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton3Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 2);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton4Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 3);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton5Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 4);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton6Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 5);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton7Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 6);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton8Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 7);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton9Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 8);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton10Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 9);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton11Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 10);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton12Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 11);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton13Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 12);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton14Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, 13);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton15Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, SAVE_GAME_ROOM_VORTEX_SLOT);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton16Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton17Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT + 1);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton18Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, SAVE_GAME_ROOM_LAST_CIRCLE_SLOT);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton19Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, SAVE_GAME_ROOM_NEXT_LAND_SLOT);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton20Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, SAVE_GAME_ROOM_INSTANT_SAVE_SLOT);
	return true;
}

bool32_t SaveGameRoom::SaveGameSaveButton21Get(CallbackData& data)
{
	SaveGameSaveButtonGet(data, SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
	return true;
}

bool32_t SaveGameRoom::SaveGameLoadButton1Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 0);
}

bool32_t SaveGameRoom::SaveGameLoadButton2Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 1);
}

bool32_t SaveGameRoom::SaveGameLoadButton3Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 2);
}

bool32_t SaveGameRoom::SaveGameLoadButton4Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 3);
}

bool32_t SaveGameRoom::SaveGameLoadButton5Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 4);
}

bool32_t SaveGameRoom::SaveGameLoadButton6Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 5);
}

bool32_t SaveGameRoom::SaveGameLoadButton7Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 6);
}

bool32_t SaveGameRoom::SaveGameLoadButton8Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 7);
}

bool32_t SaveGameRoom::SaveGameLoadButton9Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 8);
}

bool32_t SaveGameRoom::SaveGameLoadButton10Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 9);
}

bool32_t SaveGameRoom::SaveGameLoadButton11Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 10);
}

bool32_t SaveGameRoom::SaveGameLoadButton12Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 11);
}

bool32_t SaveGameRoom::SaveGameLoadButton13Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 12);
}

bool32_t SaveGameRoom::SaveGameLoadButton14Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, 13);
}

bool32_t SaveGameRoom::SaveGameLoadButton15Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, SAVE_GAME_ROOM_VORTEX_SLOT);
}

bool32_t SaveGameRoom::SaveGameLoadButton16Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGameLoadButton17Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT + 1);
}

bool32_t SaveGameRoom::SaveGameLoadButton18Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, SAVE_GAME_ROOM_LAST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGameLoadButton19Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, SAVE_GAME_ROOM_NEXT_LAND_SLOT);
}

bool32_t SaveGameRoom::SaveGameLoadButton20Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, SAVE_GAME_ROOM_INSTANT_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGameLoadButton21Set(CallbackData& data)
{
	return SaveGameLoadButtonSet(data, SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGameLoadButton1Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 0);
}

bool32_t SaveGameRoom::SaveGameLoadButton2Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 1);
}

bool32_t SaveGameRoom::SaveGameLoadButton3Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 2);
}

bool32_t SaveGameRoom::SaveGameLoadButton4Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 3);
}

bool32_t SaveGameRoom::SaveGameLoadButton5Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 4);
}

bool32_t SaveGameRoom::SaveGameLoadButton6Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 5);
}

bool32_t SaveGameRoom::SaveGameLoadButton7Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 6);
}

bool32_t SaveGameRoom::SaveGameLoadButton8Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 7);
}

bool32_t SaveGameRoom::SaveGameLoadButton9Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 8);
}

bool32_t SaveGameRoom::SaveGameLoadButton10Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 9);
}

bool32_t SaveGameRoom::SaveGameLoadButton11Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 10);
}

bool32_t SaveGameRoom::SaveGameLoadButton12Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 11);
}

bool32_t SaveGameRoom::SaveGameLoadButton13Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 12);
}

bool32_t SaveGameRoom::SaveGameLoadButton14Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, 13);
}

bool32_t SaveGameRoom::SaveGameLoadButton15Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, SAVE_GAME_ROOM_VORTEX_SLOT);
}

bool32_t SaveGameRoom::SaveGameLoadButton16Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGameLoadButton17Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT + 1);
}

bool32_t SaveGameRoom::SaveGameLoadButton18Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, SAVE_GAME_ROOM_LAST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGameLoadButton19Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, SAVE_GAME_ROOM_NEXT_LAND_SLOT);
}

bool32_t SaveGameRoom::SaveGameLoadButton20Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, SAVE_GAME_ROOM_INSTANT_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGameLoadButton21Get(CallbackData& data)
{
	return SaveGameLoadButtonGet(data, SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGameDeleteButton1Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 0);
}

bool32_t SaveGameRoom::SaveGameDeleteButton2Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 1);
}

bool32_t SaveGameRoom::SaveGameDeleteButton3Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 2);
}

bool32_t SaveGameRoom::SaveGameDeleteButton4Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 3);
}

bool32_t SaveGameRoom::SaveGameDeleteButton5Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 4);
}

bool32_t SaveGameRoom::SaveGameDeleteButton6Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 5);
}

bool32_t SaveGameRoom::SaveGameDeleteButton7Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 6);
}

bool32_t SaveGameRoom::SaveGameDeleteButton8Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 7);
}

bool32_t SaveGameRoom::SaveGameDeleteButton9Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 8);
}

bool32_t SaveGameRoom::SaveGameDeleteButton10Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 9);
}

bool32_t SaveGameRoom::SaveGameDeleteButton11Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 10);
}

bool32_t SaveGameRoom::SaveGameDeleteButton12Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 11);
}

bool32_t SaveGameRoom::SaveGameDeleteButton13Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 12);
}

bool32_t SaveGameRoom::SaveGameDeleteButton14Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, 13);
}

bool32_t SaveGameRoom::SaveGameDeleteButton15Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, SAVE_GAME_ROOM_VORTEX_SLOT);
}

bool32_t SaveGameRoom::SaveGameDeleteButton16Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGameDeleteButton17Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT + 1);
}

bool32_t SaveGameRoom::SaveGameDeleteButton18Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, SAVE_GAME_ROOM_LAST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGameDeleteButton19Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, SAVE_GAME_ROOM_NEXT_LAND_SLOT);
}

bool32_t SaveGameRoom::SaveGameDeleteButton20Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, SAVE_GAME_ROOM_INSTANT_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGameDeleteButton21Set(CallbackData& data)
{
	return SaveGameDeleteButtonSet(data, SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGameDeleteButton1Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 0);
}

bool32_t SaveGameRoom::SaveGameDeleteButton2Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 1);
}

bool32_t SaveGameRoom::SaveGameDeleteButton3Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 2);
}

bool32_t SaveGameRoom::SaveGameDeleteButton4Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 3);
}

bool32_t SaveGameRoom::SaveGameDeleteButton5Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 4);
}

bool32_t SaveGameRoom::SaveGameDeleteButton6Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 5);
}

bool32_t SaveGameRoom::SaveGameDeleteButton7Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 6);
}

bool32_t SaveGameRoom::SaveGameDeleteButton8Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 7);
}

bool32_t SaveGameRoom::SaveGameDeleteButton9Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 8);
}

bool32_t SaveGameRoom::SaveGameDeleteButton10Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 9);
}

bool32_t SaveGameRoom::SaveGameDeleteButton11Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 10);
}

bool32_t SaveGameRoom::SaveGameDeleteButton12Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 11);
}

bool32_t SaveGameRoom::SaveGameDeleteButton13Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 12);
}

bool32_t SaveGameRoom::SaveGameDeleteButton14Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, 13);
}

bool32_t SaveGameRoom::SaveGameDeleteButton15Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, SAVE_GAME_ROOM_VORTEX_SLOT);
}

bool32_t SaveGameRoom::SaveGameDeleteButton16Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGameDeleteButton17Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT + 1);
}

bool32_t SaveGameRoom::SaveGameDeleteButton18Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, SAVE_GAME_ROOM_LAST_CIRCLE_SLOT);
}

bool32_t SaveGameRoom::SaveGameDeleteButton19Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, SAVE_GAME_ROOM_NEXT_LAND_SLOT);
}

bool32_t SaveGameRoom::SaveGameDeleteButton20Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, SAVE_GAME_ROOM_INSTANT_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGameDeleteButton21Get(CallbackData& data)
{
	return SaveGameDeleteButtonGet(data, SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
}

bool32_t SaveGameRoom::SaveGameScrollSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, SAVE_GAME_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	HiResPictureShown = false;
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript(SAVE_GAME_ROOM_SCROLL_HELP_SCRIPT);
	}
	return true;
}

bool32_t SaveGameRoom::SaveGameScrollGet(CallbackData& data)
{
	// BW1W120 00e05fa8 BW1M119 016d4e74
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = ScrollOffset;
		ScrollOffset -= data.ScrollAmount;
		ScrollOffset = FindProperTextOffset(ScrollNumLines, ScrollOffset);
		if (!ShowScrollText)
		{
			MakeScrollText(false);
		}
		if (ScrollOffset != previousOffset)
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
	data.Material = ScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_SAVE_GAME);
	if (data.Highlighted)
	{
		if (room->camera->ZoomProgress == 1.0 && !HiResPictureShown)
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_SCROLL;
			ToolTipAlign = static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN);
			return true;
		}
		if (room->camera->ZoomProgress == 0.0)
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
			ToolTipText = HELP_TEXT_TOOLTIP_114;
			return true;
		}
	}
	else if (room->camera->State == INNER_CAMERA_STATE_FOCUSED && room->camera->ZoomProgress == 1.0 &&
	         !HiResPictureShown && !PictureHighlighted)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
	return true;
}

void SaveGameRoom::MakeScrollText(bool32_t use_scroll_submesh)
{
	wchar_t timeText[0x40];
	wchar_t name[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
	wchar_t dateAndTime[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
	time_t  now;

	ClearText(ScrollText);
	AddText(ScrollText, HELP_TEXT_ROOM_SAVEGAME_TITLE, 0);
	AddNewLine(ScrollText);
	time(&now);
#ifdef VERSION_BW1WCI
	uint32_t playTime = PlayerProfile::Profile.timestarted_creatureisle - GGame::g_game->GameStartTime + now;
#else
	uint32_t playTime = PlayerProfile::Profile.timestarted - GGame::g_game->GameStartTime + now;
#endif
	uint32_t minutes = playTime / SAVE_GAME_ROOM_SECONDS_PER_MINUTE % SAVE_GAME_ROOM_MINUTES_PER_HOUR;
	uint32_t hours = playTime / SAVE_GAME_ROOM_SECONDS_PER_HOUR;
	uint32_t seconds = playTime % SAVE_GAME_ROOM_SECONDS_PER_MINUTE;
	swprintf(timeText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_136), hours, minutes,
	         seconds);
	AddRawText(ScrollText, timeText);
	swprintf(timeText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_119),
	         PlayerProfile::Profile.numberofsaves);
	AddRawText(ScrollText, timeText);
	swprintf(timeText, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_84),
	         PlayerProfile::Profile.numberofloads);
	AddRawText(ScrollText, timeText);
	AddNewLine(ScrollText);
	for (uint32_t i = 0; i < SaveGames.count; i++)
	{
		TempleSaveGame* saveGame = SaveGames.GetAtPosition(i);
		wcscpy(dateAndTime, saveGame->DateAndTime);
		wcscpy(name, saveGame->Name);
		AddRawText(ScrollText, dateAndTime);
		if (wcslen(name) == 0)
		{
			AddText(ScrollText, HELP_TEXT_NONAME_SAVED_GAME_01, 0);
		}
		else
		{
			AddRawText(ScrollText, name);
		}
		AddNewLine(ScrollText);
	}
	EndText(ScrollText);
	if (use_scroll_submesh)
	{
		ScrollNumLines = FormatTextureForScroll(ScrollTexture, ScrollFont, ScrollText, ScrollOffset, ScrollSubMesh);
	}
	else
	{
		ScrollNumLines = FormatTextureForScroll(ScrollTexture, ScrollFont, ScrollText, ScrollOffset, NULL);
	}
	LH3DTexture* texture = ScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

bool32_t SaveGameRoom::CreateSaveGameFiles(char* path)
{
	if (!GGame::g_game->path_creator.CheckSaveGamePaths())
	{
		GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	}
	return true;
}

void SaveGameRoom::CopyTemporarySavePictureToProperSavePicture(unsigned long slot)
{
	char     temporaryPath[MAX_PATH];
	char     hiResPath[MAX_PATH];
	char     loResPath[MAX_PATH];
	float    hiU0, hiV0, hiU1, hiV1;
	float    loU0, loV0, loU1, loV1;
	bool32_t useTemporary = false;
	LH3DCT*  temporary;
	LH3DCT*  hiRes;
	LH3DCT*  loRes;

	RECT hiResDestination;
	RECT loResDestination;
	RECT hiResSource;
	RECT loResSource;

	FindTextureFilenameTemporaryWithPath(temporaryPath);
	FindPictureAndUVHiRes(slot, hiU0, hiV0, hiU1, hiV1, hiResPath);
	FindPictureAndUVLoRes(slot, loU0, loV0, loU1, loV1, loResPath);
	if (LHOSFile::Exists(temporaryPath) == LH_FILE_RESULT_OK)
	{
		useTemporary = true;
	}
	if (IsRawFile(temporaryPath))
	{
		useTemporary = false;
	}
	if (!useTemporary)
	{
		int lowRes = LH3DTexture::g_b_use_low_res;
		LH3DTexture::g_b_use_low_res = false;
		temporary = LH3DCT::Create(NULL, false);
		LH3DTexture::g_b_use_low_res = lowRes;
	}
	else
	{
		temporary = LH3DCT::CreateFromDisk(temporaryPath);
	}
	if (temporary == NULL)
	{
		return;
	}
	loRes = LH3DCT::CreateFromDisk(loResPath);
	if (loRes == NULL)
	{
		int lowRes = LH3DTexture::g_b_use_low_res;
		LH3DTexture::g_b_use_low_res = false;
		loRes = LH3DCT::Create(NULL, false);
		LH3DTexture::g_b_use_low_res = lowRes;
	}
	hiRes = LH3DCT::CreateFromDisk(hiResPath);
	if (hiRes == NULL)
	{
		int lowRes = LH3DTexture::g_b_use_low_res;
		LH3DTexture::g_b_use_low_res = false;
		hiRes = LH3DCT::Create(NULL, false);
		LH3DTexture::g_b_use_low_res = lowRes;
	}
	if (loRes != NULL && hiRes != NULL)
	{
		hiResDestination.top = (long)(hiV0 * SAVE_GAME_ROOM_PICTURE_SIZE);
		hiResDestination.bottom = (long)(hiV1 * SAVE_GAME_ROOM_PICTURE_SIZE);
		hiResDestination.left = 0;
		hiResDestination.right = (long)SAVE_GAME_ROOM_PICTURE_SIZE;

		loResDestination.bottom = (long)(loV1 * SAVE_GAME_ROOM_PICTURE_SIZE);
		loResDestination.left = (long)(loU0 * SAVE_GAME_ROOM_PICTURE_SIZE);
		loResDestination.right = (long)(loU1 * SAVE_GAME_ROOM_PICTURE_SIZE);
		loResDestination.top = (long)(loV0 * SAVE_GAME_ROOM_PICTURE_SIZE);

		hiResSource.top = 0;
		hiResSource.bottom = SAVE_GAME_ROOM_HIRES_SOURCE_HEIGHT;
		hiResSource.left = 0;
		hiResSource.right = (long)SAVE_GAME_ROOM_PICTURE_SIZE;

		loResSource.bottom = SAVE_GAME_ROOM_LORES_SOURCE_BOTTOM;
		loResSource.left = 0;
		loResSource.right = SAVE_GAME_ROOM_LORES_SOURCE_WIDTH;
		loResSource.top = SAVE_GAME_ROOM_LORES_SOURCE_TOP;

		hiRes->Surface->Blt(&hiResDestination, temporary->Surface, &hiResSource, DDBLT_WAIT, NULL);
		hiRes->SaveOnDisk(hiResPath);
		loRes->Surface->Blt(&loResDestination, temporary->Surface, &loResSource, DDBLT_WAIT, NULL);
		loRes->SaveOnDisk(loResPath);
	}
	temporary->Release();
	if (hiRes != NULL)
	{
		hiRes->Release();
	}
	if (loRes != NULL)
	{
		loRes->Release();
	}
}

void SaveGameRoom::FindPictureAndUVHiRes(unsigned long slot, float& u0, float& v0, float& u1, float& v1, char* path)
{
	u0 = 0.0f;
	v0 = (slot & 1) * 0.5;
	u1 = u0 + 1.0;
	v1 = v0 + 0.5;
	FindTextureFilenameHiResWithPath(path, slot >> 1);
}

void SaveGameRoom::MakeHiResPicture(unsigned long slot)
{
	char path[MAX_PATH];
	DestroyHiResPicture();
	FindTextureFilenameHiResWithPath(path, slot >> 1);
	HiResPictureTexture = LH3DTexture::Create(path, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	HiResPictureMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, HiResPictureTexture);
}

void SaveGameRoom::FindPictureAndUVLoRes(unsigned long slot, float& u0, float& v0, float& u1, float& v1, char* path)
{
	unsigned long position = slot & 7;
	u0 = (position & 1) * 0.5;
	v0 = (position >> 1) * 0.25;
	u1 = u0 + 0.5;
	v1 = v0 + 0.25;
	FindTextureFilenameLoResWithPath(path, slot >> 3);
}

LH3DMaterial* SaveGameRoom::FindPictureAndUV(unsigned long slot, float& u0, float& v0, float& u1, float& v1)
{
	if (slot == HiResPictureIndex)
	{
		u0 = 0.0f;
		v0 = (slot & 1) * 0.5;
		u1 = u0 + 1.0;
		v1 = v0 + 0.5;
		return HiResPictureMaterial;
	}
	unsigned long position = slot & 7;
	u0 = (position & 1) * 0.5;
	v0 = (position >> 1) * 0.25;
	u1 = u0 + 0.5;
	v1 = v0 + 0.25;
	return LoResPictureMaterials[slot >> 3];
}

void SaveGameRoom::InitPictureTextures()
{
	char path[MAX_PATH];
	for (uint32_t i = 0; i < PICTURE_ROOM_LO_RES_PICTURE_COUNT; i++)
	{
		FindTextureFilenameLoResWithPath(path, i);
		LoResPictureTextures[i] = LH3DTexture::Create(path, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
		LoResPictureMaterials[i] = LH3DRender::CreateMaterial(
			LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, LoResPictureTextures[i]);
	}
}

void SaveGameRoom::ReloadPictureTextures()
{
	for (uint32_t i = 0; i < PICTURE_ROOM_LO_RES_PICTURE_COUNT; i++)
	{
		LH3DTexture* texture = LoResPictureMaterials[i]->texture;
		uint32_t     type = texture->GetType();
		if (type == LH3D_TEXTURE_TYPE_NAMED || type == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
		{
			texture->ReloadPending = true;
		}
	}
}

void SaveGameRoom::DestroyPictureTextures()
{
	for (uint32_t i = 0; i < PICTURE_ROOM_LO_RES_PICTURE_COUNT; i++)
	{
		if (LoResPictureTextures[i] != NULL)
		{
			LoResPictureTextures[i]->Release();
			LoResPictureTextures[i] = NULL;
		}
		if (LoResPictureMaterials[i] != NULL)
		{
			LoResPictureMaterials[i]->texture = NULL;
			LoResPictureMaterials[i] = NULL;
		}
	}
}

bool32_t SaveGameRoom::SaveGameInfo(char* path, TempleSaveGame* save_game)
{
	LHReleasedOSFile file;
	char             infoPath[MAX_PATH];
	wchar_t          dateAndTime[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
	wchar_t          name[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
	uint32_t         value;
	uint32_t         written;
	sprintf(infoPath, "%s\\SaveGame.inf", path);
	if (file.Open(infoPath, LH_FILE_NEW))
	{
		return false;
	}
	value = save_game->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND;
	file.Write(&value, sizeof(value), &written);
	wcscpy(dateAndTime, save_game->DateAndTime);
	file.Write(dateAndTime, sizeof(dateAndTime), &written);
	wcscpy(name, save_game->Name);
	file.Write(name, sizeof(name), &written);
	file.Close();
	return true;
}

bool32_t SaveGameRoom::LoadGameInfo(char* path, TempleSaveGame* save_game, long slot)
{
	LHReleasedOSFile file;
	char             filePath[MAX_PATH];
	wchar_t          dateAndTime[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
	wchar_t          name[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
	uint32_t         value;
	uint32_t         bytesRead;
	sprintf(filePath, "%s\\%d.sav", path, slot);
	if (file.Open(filePath, LH_FILE_READ_WRITE))
	{
		return false;
	}
	file.Close();
	sprintf(filePath, "%s\\SaveGame.inf", path);
	if (file.Open(filePath, LH_FILE_READ_WRITE))
	{
		return false;
	}
	file.Read(&value, sizeof(value), &bytesRead);
	save_game->Slot = value;
	file.Read(dateAndTime, sizeof(dateAndTime), &bytesRead);
	wcscpy(save_game->DateAndTime, dateAndTime);
	file.Read(name, sizeof(name), &bytesRead);
	wcscpy(save_game->Name, name);
	file.Close();
	return true;
}

bool32_t SaveGameRoom::ComfirmForLoadGame()
{
	GGame::RequestorBox->Callback = LoadGameCallback;
	SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
	GGame::RequestorBox->MessageBoxA(
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_LOADREQUEST),
		MSGBOXSTYLE_YES_NO, 0);
	return true;
}

bool32_t SaveGameRoom::ComfirmForSaveGame()
{
	GGame::RequestorBox->Callback = SaveGameCallback;
	SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
	GGame::RequestorBox->MessageBoxA(
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_SAVEREQUEST),
		MSGBOXSTYLE_YES_NO, 0);
	return true;
}

bool32_t SaveGameRoom::ComfirmForDeleteGame()
{
	GGame::RequestorBox->Callback = DeleteGameCallback;
	SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
	GGame::RequestorBox->MessageBoxA(
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_DELETEREQUEST),
		MSGBOXSTYLE_YES_NO, 0);
	return true;
}

void SaveGameRoom::ShowSaveMessage()
{
	GGame::g_game->dialog_box_save_message->Show();
}

void SaveGameRoom::SaveGame()
{
	char     path[MAX_PATH];
	char     currentGamePath[MAX_PATH];
	char     filePath[0x100];
	bool32_t created = false;

	if (CurrentSaveGameExists == true)
	{
		GGame::g_game->path_creator.GetSaveGamePath(path);
		sprintf(path, "%s\\%i", path, CurrentSlot);
		if ((unsigned long)CurrentSlot >= SAVE_GAME_ROOM_VORTEX_SLOT &&
		    (unsigned long)CurrentSlot <= SAVE_GAME_ROOM_NEXT_LAND_SLOT)
		{
			sprintf(path, "%s\\%i", path, GGame::g_game->LandNumber);
		}
		PathCreator::CheckPathExists(path);
	}
	else
	{
		GGame::g_game->path_creator.GetSaveGamePath(path);
		sprintf(path, "%s\\%i", path, CurrentSlot);
		PathCreator::CreateDir(path);
		if ((unsigned long)CurrentSlot >= SAVE_GAME_ROOM_VORTEX_SLOT &&
		    (unsigned long)CurrentSlot <= SAVE_GAME_ROOM_NEXT_LAND_SLOT)
		{
			sprintf(path, "%s\\%i", path, GGame::g_game->LandNumber);
			PathCreator::CreateDir(path);
		}
		CurrentSaveGame = NEW(2695) TempleSaveGame(CurrentSlot);
		SaveGames.AddToLast(CurrentSaveGame);
		created = true;
	}
	wcscpy(CurrentSaveGame->Name, SaveGameName);
	GGame::g_game->path_creator.GetCurrentGamePath(currentGamePath);
	ChallengeRoom::CopyChallengeFiles(currentGamePath, path);
	CopyTemporarySavePictureToProperSavePicture(CurrentSlot);
	DestroyPictureTextures();
	InitPictureTextures();
	if (HiResPictureIndex == CurrentSlot)
	{
		MakeHiResPicture(CurrentSlot);
	}
	CurrentSaveGame->UpdateDateAndTime();
	SaveGameInfo(path, CurrentSaveGame);
	sprintf(filePath, "%s\\%d.sav", path, CurrentSlot);
	GameOSFile::SaveAllGame(filePath);
	if (!GameOSFile::WriteEnabled)
	{
		SaveGames.Remove(CurrentSaveGame);
		delete CurrentSaveGame;
		CurrentSaveGame = NULL;
		return;
	}
	PlayerProfile::Profile.numberofsaves++;
	MakeScrollText(false);
	if (created && !GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript(SAVE_GAME_ROOM_LOAD_HELP_SCRIPT);
	}
}

void SaveGameRoom::InstantSaveGame(long slot)
{
	char                     path[MAX_PATH];
	char                     currentGamePath[MAX_PATH];
	char                     filePath[0x100];
	wchar_t                  slotName[TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH];
	ScriptedScreenShot::Shot shot;
	shot.FullScreen = NULL;
	shot.Thumbnail = CITADEL_ENTRY_SCREEN_SHOT_THUMBNAIL;
	shot.Half = 0;
	FindTextureFilenameTemporaryWithPath(shot.PictureTexture);
	FindTextureFilenameTemporaryWithPath(shot.ThumbnailTexture);
	ScriptedScreenShot::Request(&shot, false, NULL, NULL);
	CurrentSlot = slot;
	float landNumber = GGame::g_game->LandNumber;
#ifdef VERSION_BW1WCI
	if (slot >= SAVE_GAME_ROOM_VORTEX_SLOT && slot <= SAVE_GAME_ROOM_NEXT_LAND_SLOT)
	{
		UNICODE_sprintf(slotName, HelpTextDataBase::HelpTextDatabase.GetHelpText(SlotNames[slot]), landNumber);
	}
	else
	{
		UNICODE_sprintf(slotName, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TOOLTIP_42), landNumber);
	}
#else
	UNICODE_sprintf(slotName, HelpTextDataBase::HelpTextDatabase.GetHelpText(SlotNames[slot]), landNumber);
#endif
	wcscpy(SaveGameName, slotName);
	GGame::g_game->path_creator.GetSaveGamePath(path);
	sprintf(path, "%s\\%i", path, slot);
	PathCreator::CreateDir(path);
#ifdef VERSION_BW1WCI
	if (slot >= SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT && slot <= SAVE_GAME_ROOM_LAST_CIRCLE_SLOT)
#else
	if (slot >= SAVE_GAME_ROOM_VORTEX_SLOT && slot <= SAVE_GAME_ROOM_NEXT_LAND_SLOT)
#endif
	{
		sprintf(path, "%s\\%i", path, GGame::g_game->LandNumber);
		PathCreator::CreateDir(path);
		CurrentSaveGame = NEW(2794) TempleSaveGame(slot + GGame::g_game->LandNumber * SAVE_GAME_ROOM_SLOTS_PER_LAND);
	}
#ifdef VERSION_BW1WCI
	else if (slot == SAVE_GAME_ROOM_VORTEX_SLOT || slot == SAVE_GAME_ROOM_NEXT_LAND_SLOT)
	{
		sprintf(path, "%s\\%i", path, GGame::g_game->LandNumber);
		PathCreator::CreateDir(path);
		CurrentSaveGame = NEW(2796) TempleSaveGame(slot);
	}
#endif
	else
	{
		CurrentSaveGame = NEW(2798) TempleSaveGame(slot);
	}
	wcscpy(CurrentSaveGame->Name, SaveGameName);
	GGame::g_game->path_creator.GetCurrentGamePath(currentGamePath);
	ChallengeRoom::CopyChallengeFiles(currentGamePath, path);
	CopyTemporarySavePictureToProperSavePicture(slot);
	DestroyPictureTextures();
	InitPictureTextures();
	if (HiResPictureIndex == slot)
		MakeHiResPicture(slot);
	CurrentSaveGame->UpdateDateAndTime();
	SaveGameInfo(path, CurrentSaveGame);
	sprintf(filePath, "%s\\%d.sav", path, slot);
	GameOSFile::SaveAllGame(filePath);
	delete CurrentSaveGame;
	CurrentSaveGame = NULL;
}

void SaveGameRoom::LoadGame()
{
	char path[MAX_PATH];
	char currentGamePath[MAX_PATH];
	GGame::g_game->path_creator.GetSaveGamePath(path);
	sprintf(path, "%s\\%i", path, CurrentSlot);
#ifdef VERSION_BW1WCI
	if ((unsigned long)CurrentSlot >= SAVE_GAME_ROOM_VORTEX_SLOT &&
	    (unsigned long)CurrentSlot <= SAVE_GAME_ROOM_NEXT_LAND_SLOT)
		sprintf(path, "%s\\%i", path, GGame::g_game->LandNumber);
#else
	if ((unsigned long)CurrentSlot >= SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT &&
	    (unsigned long)CurrentSlot <= SAVE_GAME_ROOM_LAST_CIRCLE_SLOT)
		sprintf(path, "%s\\%i", path, GGame::g_game->LandNumber);
	if (CurrentSlot == SAVE_GAME_ROOM_VORTEX_SLOT)
		sprintf(path, "%s\\%i", path, GGame::g_game->LandNumber - 1);
	if (CurrentSlot == SAVE_GAME_ROOM_NEXT_LAND_SLOT)
		sprintf(path, "%s\\%i", path, GGame::g_game->LandNumber + 1);
#endif
	PathCreator::CheckPathExists(path);
	GGame::g_game->path_creator.GetCurrentGamePath(currentGamePath);
	ChallengeRoom::CopyChallengeFiles(path, currentGamePath);
	PlayerProfile::Profile.numberofloads++;
	MakeScrollText(false);
	sprintf(GGame::LoadGameFilename, "%s\\%d.sav", path, CurrentSlot);
	GGame::g_game->GameMode = GAME_MODE_LOAD_GAME;
}

void SaveGameRoom::InstantLoadGame(long slot)
{
	char path[MAX_PATH];
	char currentGamePath[MAX_PATH];
	CurrentSlot = slot;
	GGame::g_game->path_creator.GetSaveGamePath(path);
	sprintf(path, "%s\\%i", path, slot);
#ifdef VERSION_BW1WCI
	if (slot >= SAVE_GAME_ROOM_VORTEX_SLOT && slot <= SAVE_GAME_ROOM_NEXT_LAND_SLOT)
		sprintf(path, "%s\\%i", path, GGame::g_game->LandNumber);
#else
	if (slot >= SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT && slot <= SAVE_GAME_ROOM_LAST_CIRCLE_SLOT)
		sprintf(path, "%s\\%i", path, GGame::g_game->LandNumber);
	if (slot == SAVE_GAME_ROOM_VORTEX_SLOT)
		sprintf(path, "%s\\%i", path, GGame::g_game->LandNumber - 1);
	else if (slot == SAVE_GAME_ROOM_NEXT_LAND_SLOT)
		sprintf(path, "%s\\%i", path, GGame::g_game->LandNumber + 1);
#endif
	PathCreator::CheckPathExists(path);
	GGame::g_game->path_creator.GetCurrentGamePath(currentGamePath);
	ChallengeRoom::CopyChallengeFiles(path, currentGamePath);
	sprintf(GGame::LoadGameFilename, "%s\\%d.sav", path, CurrentSlot);
	if (LHOSFile::Exists(GGame::LoadGameFilename) == LH_FILE_RESULT_OK)
		GGame::g_game->GameMode = GAME_MODE_LOAD_GAME;
}

void SaveGameRoom::DeleteGame()
{
	char path[MAX_PATH];
	for (uint32_t i = 0; i < SaveGames.count; i++)
	{
		TempleSaveGame* saveGame = SaveGames.GetAtPosition(i);
		if (saveGame->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND == CurrentSlot)
		{
			GGame::g_game->path_creator.GetSaveGamePath(path);
			unsigned long slot = saveGame->Slot % SAVE_GAME_ROOM_SLOTS_PER_LAND;
			sprintf(path, "%s\\%i", path, slot);
#ifdef VERSION_BW1WCI
			if (slot >= SAVE_GAME_ROOM_VORTEX_SLOT && slot <= SAVE_GAME_ROOM_NEXT_LAND_SLOT)
			{
				sprintf(path, "%s\\%d", path, GGame::g_game->LandNumber);
			}
#else
			if (slot >= SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT && slot <= SAVE_GAME_ROOM_LAST_CIRCLE_SLOT)
			{
				sprintf(path, "%s\\%d", path, GGame::g_game->LandNumber);
			}
			if (slot == SAVE_GAME_ROOM_VORTEX_SLOT)
			{
				if (GGame::g_game->LandNumber > 1)
					sprintf(path, "%s\\%d", path, GGame::g_game->LandNumber - 1);
			}
			else if (slot == SAVE_GAME_ROOM_NEXT_LAND_SLOT)
			{
				if (GGame::g_game->LandNumber < GAME_NUM_CAMPAIGN_LANDS - 1 && GGame::g_game->LandNumber > 0)
					sprintf(path, "%s\\%d", path, GGame::g_game->LandNumber + 1);
			}
#endif
			PathCreator::DeleteDir(path);
			SaveGames.Remove(saveGame);
			delete saveGame;
		}
	}
	MakeScrollText(false);
}

void __stdcall SaveGameRoom::SaveGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		if (data1 == SETUP_MESSAGE_BOX_ID_YES)
		{
			DialogBoxBase::RestoreSetupBox();
			ShowSaveMessage();
		}
		else if (data1 == SETUP_MESSAGE_BOX_ID_NO)
		{
			DialogBoxBase::RestoreSetupBox();
		}
	}
}

void __stdcall SaveGameRoom::LoadGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		if (data1 == SETUP_MESSAGE_BOX_ID_YES)
		{
			DialogBoxBase::RestoreSetupBox();
#ifndef VERSION_BW1WCI
			if (CurrentSlot == SAVE_GAME_ROOM_VORTEX_SLOT)
			{
				CurrentSlot = SAVE_GAME_ROOM_NEXT_LAND_SLOT;
				wcscpy(SaveGameName,
				       HelpTextDataBase::HelpTextDatabase.GetHelpText(SlotNames[SAVE_GAME_ROOM_NEXT_LAND_SLOT]));
				CurrentSaveGameExists = false;
				SaveGame();
				CurrentSlot = SAVE_GAME_ROOM_VORTEX_SLOT;
			}
			else if (CurrentSlot == SAVE_GAME_ROOM_NEXT_LAND_SLOT)
			{
				CurrentSlot = SAVE_GAME_ROOM_VORTEX_SLOT;
				wcscpy(SaveGameName,
				       HelpTextDataBase::HelpTextDatabase.GetHelpText(SlotNames[SAVE_GAME_ROOM_VORTEX_SLOT]));
				CurrentSaveGameExists = false;
				SaveGame();
				CurrentSlot = SAVE_GAME_ROOM_NEXT_LAND_SLOT;
			}
#endif
			LoadGame();
		}
		else if (data1 == SETUP_MESSAGE_BOX_ID_NO)
		{
			DialogBoxBase::RestoreSetupBox();
		}
	}
}

void __stdcall SaveGameRoom::DeleteGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		if (data1 == SETUP_MESSAGE_BOX_ID_YES)
		{
			DialogBoxBase::RestoreSetupBox();
			DeleteGame();
		}
		else if (data1 == SETUP_MESSAGE_BOX_ID_NO)
		{
			DialogBoxBase::RestoreSetupBox();
		}
	}
}

bool32_t SaveGameRoom::IsAvailable()
{
	if (CurrentRoom == TEMPLE_ROOM_SAVE_GAME)
	{
		return true;
	}
	if (!GGame::g_game->IsMultiplayerGame() && WorldRoom::RoomsAvailable)
	{
		return true;
	}
	return false;
}

LHLinkedList<TempleSaveGame*> SaveGameRoom::SaveGames;
wchar_t                       SaveGameRoom::ToolTipSlotName[0x12];
wchar_t                       SaveGameRoom::ScrollText[0x2000];
LH3DTexture*                  SaveGameRoom::ScrollTexture = NULL;
LH3DMaterial*                 SaveGameRoom::ScrollMaterial = NULL;
long                          SaveGameRoom::ScrollOffset = 0;
unsigned long                 SaveGameRoom::ScrollNumLines = 0;
bool32_t                      SaveGameRoom::CurrentSaveGameExists = false;
long                          SaveGameRoom::CurrentSlot = 0;
TempleSaveGame*               SaveGameRoom::CurrentSaveGame = NULL;
bool32_t                      SaveGameRoom::ButtonHighlighted = false;
SubmeshName*                  SaveGameRoom::ScrollSubMesh = NULL;
bool32_t                      SaveGameRoom::ShowScrollText = false;
bool32_t                      SaveGameRoom::PictureHighlighted = false;
LH3DTexture*                  SaveGameRoom::PictureTexture = NULL;
LH3DMaterial*                 SaveGameRoom::PictureMaterial = NULL;

void SaveGameRoom::Clear()
{
	SaveGames = LHLinkedList<TempleSaveGame*>();
	memset(ScrollText, 0, sizeof(ScrollText));
	ScrollTexture = NULL;
	ScrollMaterial = NULL;
	ScrollOffset = 0;
	ScrollNumLines = 0;
	CurrentSaveGameExists = false;
	CurrentSaveGame = NULL;
	ButtonHighlighted = false;
	ScrollSubMesh = NULL;
	ShowScrollText = false;
	PictureHighlighted = false;
	PictureTexture = NULL;
	PictureMaterial = NULL;
	memset(SaveGameName, 0, sizeof(SaveGameName));
	memset(ToolTipSlotName, 0, sizeof(SaveGameName));
}

void SaveGameRoom::OnEnterRoom()
{
	TempleRoom::OnEnterRoom();
	DestroyPictureTextures();
	InitPictureTextures();
	DestroyHiResPicture();
	HiResPictureIndex = PICTURE_ROOM_NO_HI_RES_PICTURE;
	HiResPictureShown = false;
}

bool32_t SaveGameRoom::HasPictureIndexGotAChallenge(unsigned long slot)
{
	for (LHLinkedNode<TempleSaveGame*>* node = SaveGames.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->Slot == slot)
		{
			return true;
		}
	}
	return false;
}
