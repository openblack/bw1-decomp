#include "CreditsRoom.h"

#include <string.h> /* For strcpy */

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */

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

bool32_t CreditsRoom::CreditsScrollCreditsSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_CREDITS;
	return true;
}

bool32_t CreditsRoom::CreditsScrollNavigationSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_NAVIGATION;
	return true;
}

bool32_t CreditsRoom::CreditsScrollCreatureSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_CREATURE;
	return true;
}

bool32_t CreditsRoom::CreditsScrollVillageLifeSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_VILLAGE_LIFE;
	return true;
}

bool32_t CreditsRoom::CreditsScrollMiraclesSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_MIRACLES;
	return true;
}

bool32_t CreditsRoom::CreditsScrollMiscalaneusSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_MISC;
	return true;
}

bool32_t CreditsRoom::CreditsScrollTextHistorySet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_TEXT_HISTORY;
	return true;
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
