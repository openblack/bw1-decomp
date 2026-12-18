#include "Temple.h"

#include "Audio.h"           /* For class GAudio */
#include "ChallengeRoom.h"   /* For class ChallengeRoom, struct SnapShotData */
#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For class GGame */
#include "Global.h"          /* For struct GGlobal */
#include "HelpSystem.h"      /* For class HelpSystem */
#include "Script.h"          /* For class GScript */

#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::g_camera */

float Temple::FadeLevel = 1.0f;
float Temple::FadeTarget;

void Temple::UpdateChallenge(SnapShotData& data, unsigned long count, void** values, VMType* types, int take_picture)
{
	((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->UpdateChallenge(data, count, values, types, take_picture);
}

void Temple::SetCameraToLookAtSubMesh(unsigned long sub_mesh, float pitch, float yaw, float roll)
{
	ActiveRoom->SetCameraToLookAtSubMesh(sub_mesh, pitch, yaw, roll);
}

bool Temple::StartScript(unsigned long challenge_id)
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
	LeaveCitadel = 0;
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

void Temple::CalculateTooltipsInsideCitadel(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align)
{
	if (ActiveRoom != NULL)
	{
		ActiveRoom->CalculateTooltipsInsideCitadel(action, text, align);
	}
}
