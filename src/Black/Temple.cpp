#include "Temple.h"

#include "Audio.h"             /* For class GAudio */
#include "ChallengeRoom.h"     /* For class ChallengeRoom, struct SnapShotData */
#include "ColourConstants.h"   /* For White */
#include "CreatureRoom.h"      /* For class CreatureRoom */
#include "CreditsRoom.h"       /* For class CreditsRoom */
#include "Game.h"              /* For class GGame */
#include "GameOptionsRoom.h"   /* For class GameOptionsRoom */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "Global.h"            /* For struct GGlobal */
#include "HelpSystem.h"        /* For class HelpSystem */
#include "Interface.h"         /* For class GInterface */
#include "LoadingScreen.h"     /* For RenderLoadingFrame */
#include "SaveGameRoom.h"      /* For class SaveGameRoom */
#include "Script.h"            /* For class GScript */
#include "UniverseRoom.h"      /* For class UniverseRoom */
#include "WorldRoom.h"         /* For class WorldRoom */

#include <Lionhead/LH3DLib/development/LH3DFade.h> /* For class LH3DFade */
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::g_camera, LH3DTech::g_delta_time */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */
#include <chlasm/LHSample.h>                       /* For enum LH_SAMPLE */

#ifdef VERSION_BW1W130
#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For LHSystem::GloveActive */
#include <P5/P5dll.h>                       /* For class CP5DLL */
#include <P5/P5Motion.h>                    /* For nXPos, nYPos */
#endif

bool      Temple::UseExitCamera = false;
LHPoint   Temple::ExitCameraPos(0.0f, 0.0f, 0.0f);
LHPoint   Temple::ExitCameraFocus(0.0f, 0.0f, 0.0f);
bool32_t  Temple::LeaveCitadel = false;
float     Temple::FadeLevel = 1.0f;
float     Temple::FadeTarget = 0.0f;
uint32_t  Temple::FadeColour = 0;
int       Temple::FadeCount = 0;
int       Temple::RoomDoors[TEMPLE_ROOM_COUNT] = {-1, 5, 7, 13, 3, 9, 11};
LH3DColor Temple::CitadelColour(LH3D_COLOR_WHITE);
LH3DColor Temple::CitadelSpecular(0);
bool      Temple::MultiplayerCitadel;
float     Temple::DoorPosition = 0.0f;
float     Temple::DoorSpeed = 0.0f;

void Temple::UpdateChallenge(SnapShotData& data, unsigned long count, void** values, VMType* types, int take_picture)
{
	((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->UpdateChallenge(data, count, values, types, take_picture);
}

unsigned long Temple::GetNumberOfChallenges()
{
	return ((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->GetNumberOfChallenges();
}

unsigned long Temple::GetNumberOfCompletedChallenges()
{
	return ((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->GetNumberOfCompletedChallenges();
}

LHPoint Temple::GetChallengePosition(unsigned long index)
{
	return static_cast<ChallengeRoom*>(rooms[TEMPLE_ROOM_CHALLENGE])->GetChallengePosition(index);
}

void Temple::SetCameraToLookAtSubMesh(unsigned long sub_mesh, float pitch, float yaw, float roll)
{
	ActiveRoom->SetCameraToLookAtSubMesh(sub_mesh, pitch, yaw, roll);
}

bool32_t Temple::StartScript(unsigned long challenge_id)
{
	return ((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->StartScript(challenge_id);
}

void Temple::ProcessGameTurn()
{
	if (GGame::g_game->GameFlags & GAME_FLAG_PAUSED)
	{
		GGlobal::Global.debug.ClearMessages(-1);
		GScript::g_scriptDLL->LookIn(VMScriptType_RunWhilePaused);
		GGlobal::Global.audio->ProcessAudioGameTurn();
		if (GGame::g_game->help_system)
		{
			GGame::g_game->help_system->Process();
		}
	}
}

void Temple::StartTempleScript(char* script_name)
{
	if (!GGame::g_game->IsMultiplayerGame() && !GGame::g_game->SkirmishGame)
	{
		GGame::g_game->script->StartScript(script_name);
	}
}

Temple::Temple()
{
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_WORLD] = NEW(52) WorldRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_CREATURE] = NEW(54) CreatureRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_CHALLENGE] = NEW(56) ChallengeRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_UNIVERSE] = NEW(58) UniverseRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_GAME_OPTIONS] = NEW(60) GameOptionsRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_SAVE_GAME] = NEW(62) SaveGameRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_CREDITS] = NEW(64) CreditsRoom;
	RenderLoadingFrame(true);
	ActiveRoom = rooms[TEMPLE_ROOM_WORLD];
	NextRoom = NULL;
	EngineInitialised = false;
	CreatureRoomTime = 0;
}

Temple::~Temple()
{
	CloseEngine();
	for (int i = 0; i < TEMPLE_ROOM_COUNT; i++)
	{
		if (rooms[i] != NULL)
		{
			delete rooms[i];
		}
	}
}

void Temple::InitEngine(TempleRoomsEnum room, bool32_t start_in_room, bool32_t wide_screen)
{
	HelpSuppressed = 0;
	LeaveCitadel = false;
	if (EngineInitialised)
	{
		return;
	}
	EngineInitialised = true;
	fov = LH3DTech::g_camera.fov;
	FadeLevel = TEMPLE_FADE_START_LEVEL;
	FadeTarget = 0.0f;
	TempleRoom::InitCommon();
	if (start_in_room)
	{
		ActiveRoom = rooms[room];
	}
	if (ActiveRoom == NULL)
	{
		ActiveRoom = rooms[TEMPLE_ROOM_WORLD];
	}
	if (NextRoom != NULL)
	{
		NextRoom->InitEngine();
	}
	if (ActiveRoom != NULL)
	{
		ActiveRoom->OnEnterRoom();
		ActiveRoom->InitEngine();
		ActiveRoom->TriggerIntroCamera(false, NULL, NULL);
	}
	rooms[TEMPLE_ROOM_WORLD]->InitEngine();
}

void Temple::CloseEngine()
{
	if (!EngineInitialised)
	{
		return;
	}
	EngineInitialised = false;
	LH3DTech::ChangeFov(fov);
	FadeTarget = 0.0f;
	for (int i = 0; i < TEMPLE_ROOM_COUNT; i++)
	{
		rooms[i]->CloseEngine();
	}
	TempleRoom::DestroyCommon();
	GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_G_FIRE_01, 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
	GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_G_WATERFLOW, 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
	FadeLevel = 1.0f;
	FadeTarget = 0.0f;
	FadeColour = LH3D_COLOR_WHITE;
	FadeCount = 0;
}

void Temple::UpdateFade()
{
	if (FadeLevel >= FadeTarget)
	{
		FadeLevel -= LH3DTech::g_delta_time * TEMPLE_SECONDS_PER_MILLISECOND;
		if (FadeLevel < FadeTarget)
		{
			FadeLevel = FadeTarget;
			FadeCount++;
			if (FadeTarget <= 0.0f)
			{
				FadeColour = 0;
			}
		}
	}
	else
	{
		FadeLevel += LH3DTech::g_delta_time * TEMPLE_SECONDS_PER_MILLISECOND;
		if (FadeLevel > FadeTarget)
		{
			FadeLevel = FadeTarget;
			FadeCount++;
			FadeTarget = 0.0f;
		}
	}
	LH3DFade::SetColor((FadeColour & LH3D_COLOR_RGB_MASK) +
	                   ((FadeLevel > 1.0f ? LH3D_COLOR_OPAQUE : (int)(FadeLevel * LH3D_COLOR_CHANNEL_MAX)) << 24));
}

void Temple::SetNextRoom(TempleRoomsEnum room)
{
	if (room >= TEMPLE_ROOM_COUNT)
	{
		NextRoom = NULL;
	}
	else
	{
		NextRoom = rooms[room];
	}
	if (NextRoom == ActiveRoom)
	{
		NextRoom = NULL;
	}
}

bool32_t Temple::ProcessMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	if (ActiveRoom != NULL)
	{
		if (GGame::g_game->help_system != NULL)
		{
#ifdef VERSION_BW1W130
			if (LHSystem::GloveActive)
			{
				LHCoord glove(nXPos, nYPos);
				GGame::g_game->help_system->ProcessInterface(&glove,
				                                             message == INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED,
				                                             message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED);
			}
			else
#endif
			{
				GInterface* gameInterface = GGame::g_game->MyInterface();
				GGame::g_game->help_system->ProcessInterface(&gameInterface->LocalScreenCursorXY,
				                                             message == INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED,
				                                             message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED);
			}
		}
		return ActiveRoom->UpdateMouse(coord, message);
	}
	return false;
}

bool32_t Temple::DoAction(BINDABLE_ACTIONS action)
{
	if (GGame::g_game->GameOverStarted)
	{
		return false;
	}
	switch (action)
	{
	case BINDABLE_ACTION_ZOOM_TO_INSIDE_TEMPLE:
		if (GoToRoom(TEMPLE_ROOM_WORLD))
		{
			return true;
		}
		break;
	case BINDABLE_ACTION_ZOOM_TO_CREATURE_ROOM:
		if (GoToRoom(TEMPLE_ROOM_CREATURE))
		{
			return true;
		}
		break;
	case BINDABLE_ACTION_ZOOM_TO_CHALLENGE_ROOM:
		if (GoToRoom(TEMPLE_ROOM_CHALLENGE))
		{
			return true;
		}
		break;
	case BINDABLE_ACTION_ZOOM_TO_SAVE_GAME_ROOM:
		if (GoToRoom(TEMPLE_ROOM_SAVE_GAME))
		{
			return true;
		}
		break;
	case BINDABLE_ACTION_ZOOM_TO_OPTIONS_ROOM:
		if (GoToRoom(TEMPLE_ROOM_GAME_OPTIONS))
		{
			return true;
		}
		break;
	case BINDABLE_ACTION_ZOOM_TO_LIBRARY:
		if (GoToRoom(TEMPLE_ROOM_CREDITS))
		{
			return true;
		}
		break;
	}
	return false;
}

void Temple::CalculateTooltipsInsideCitadel(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align)
{
	if (ActiveRoom != NULL)
	{
		ActiveRoom->CalculateTooltipsInsideCitadel(action, text, align);
	}
}
