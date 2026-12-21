#include "CellSize.h"
#include "ColourConstants.h"
#include "Script.h"

#include "Game.h"
#include "Landscape.h"
#include "Player.h"
#include "PlayerComputer.h"
#include "ScriptDLL.h"

// BW1W120 00d95c28 BW1M119 null
static uint32_t UnusedStatic;

// BW1W120 006eec20 BW1M119 inlined
static void ActivateComputerPlayer(GComputerPlayer* computer_player);

void GScript::GetComputerPlayer()
{
	float    playerNumber = g_scriptDLL->FLOAT_POP();
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(playerNumber));
	if (player != NULL)
	{
		GComputerPlayer* computerPlayer = player->ComputerPlayer;
		SCRIPT_ASSERT(computerPlayer != NULL, "Jonty - No computer player");
		if (computerPlayer != NULL)
		{
			uint32_t id = AddScriptGameThing(computerPlayer, false);
			g_scriptDLL->PUSH((void*)id, VMType_OBJECT);
			return;
		}
	}
	ScriptErrorMessage("Could not get computer player!");
	g_scriptDLL->PUSH(NULL, VMType_OBJECT);
}

void GScript::MoveComputerPlayer()
{
	bool32_t fixedHeight = g_scriptDLL->ULONG_POP();
	float    speed = g_scriptDLL->FLOAT_POP();
	LHPoint  point;
	g_scriptDLL->POINT_POP(point);
	float    playerNumber = g_scriptDLL->FLOAT_POP();
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(playerNumber));
	if (player != NULL)
	{
		GComputerPlayer* computerPlayer = player->ComputerPlayer;
		SCRIPT_ASSERT(computerPlayer != NULL, "Jonty - No computer player");
		if (computerPlayer != NULL)
		{
			ActivateComputerPlayer(computerPlayer);
			if (fixedHeight)
			{
				computerPlayer->ForceComputerPlayerToMoveToPointAndPause(point, speed);
			}
			else
			{
				computerPlayer->ForceComputerPlayerToMoveToPointAndPauseDirectYInterpolation(point, speed);
			}
		}
	}
}

void GScript::SetComputerPlayerPos()
{
	bool32_t fixedHeight = g_scriptDLL->ULONG_POP();
	LHPoint  point;
	g_scriptDLL->POINT_POP(point);
	float    playerNumber = g_scriptDLL->FLOAT_POP();
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(playerNumber));
	if (player != NULL)
	{
		GComputerPlayer* computerPlayer = player->ComputerPlayer;
		SCRIPT_ASSERT(computerPlayer != NULL, "Jonty - No computer player");
		if (computerPlayer != NULL)
		{
			if (fixedHeight)
			{
				computerPlayer->ForceComputerPlayerToPointAndPause(point);
			}
			else
			{
				computerPlayer->ForceComputerPlayerToPointAndPauseDirectY(point);
			}
		}
	}
}

void GScript::GetComputerPlayerPos()
{
	float   playerNumber = g_scriptDLL->FLOAT_POP();
	LHPoint point;
	point.x = point.y = point.z = 0.0f;
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(playerNumber));
	if (player != NULL)
	{
		GComputerPlayer* computerPlayer = player->ComputerPlayer;
		SCRIPT_ASSERT(computerPlayer != NULL, "Jonty - No computer player");
		if (computerPlayer != NULL)
		{
			GLandscape::ConvertMapCoordToLandscapePoint(computerPlayer->GetHandPos(), point);
		}
	}
	g_scriptDLL->POINT_PUSH(point);
}

void GScript::SetComputerPaused()
{
	float    playerNumber = g_scriptDLL->FLOAT_POP();
	bool32_t paused = g_scriptDLL->ULONG_POP();
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(playerNumber));
	if (player != NULL)
	{
		GComputerPlayer* computerPlayer = player->ComputerPlayer;
		SCRIPT_ASSERT(computerPlayer != NULL, "Jonty - No computer player");
		if (computerPlayer != NULL)
		{
			computerPlayer->Pause(paused);
		}
	}
}

static void ActivateComputerPlayer(GComputerPlayer* computer_player)
{
	computer_player->Active = true;
	if (computer_player->Paused)
	{
		computer_player->Pause(false);
	}
}

void GScript::ComputerPlayerReady()
{
	float    playerNumber = g_scriptDLL->FLOAT_POP();
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(playerNumber));
	if (player != NULL)
	{
		GComputerPlayer* computerPlayer = player->ComputerPlayer;
		SCRIPT_ASSERT(computerPlayer != NULL, "Jonty - No computer player");
		if (computerPlayer != NULL)
		{
			bool32_t ready = !computerPlayer->ActionState->IsBusy();
			g_scriptDLL->PUSH((void*)ready, VMType_BOOLEAN);
			return;
		}
	}
	g_scriptDLL->PUSH((void*)false, VMType_BOOLEAN);
}

void GScript::SetComputerPlayerOnOff()
{
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	bool32_t on = g_scriptDLL->ULONG_POP();
	if (player != NULL)
	{
		if (player->ComputerPlayer != NULL)
		{
			player->ComputerPlayer->Active = on;
		}
		else
		{
			ScriptErrorMessage("No computer player");
		}
	}
	else
	{
		ScriptErrorMessage("No player");
	}
}

void GScript::SetComputerPlayerPersonality()
{
	float      value = g_scriptDLL->FLOAT_POP();
	ScriptDLL* dll = g_scriptDLL;
	char*      name = dll->STRING(dll->ULONG_POP());
	GPlayer*   player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->SetPersonality(name, value);
	}
}

void GScript::SetComputerPlayerSuppression()
{
	float      value = g_scriptDLL->FLOAT_POP();
	ScriptDLL* dll = g_scriptDLL;
	char*      name = dll->STRING(dll->ULONG_POP());
	GPlayer*   player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->SetSuppression(name, value);
	}
}

void GScript::ForceComputerPlayerAction()
{
	GameThing* target = GetScriptGameThing(g_scriptDLL->ULONG_POP());
	GameThing* object = GetScriptGameThing(g_scriptDLL->ULONG_POP());
	ScriptDLL* dll = g_scriptDLL;
	char*      action = dll->STRING(dll->ULONG_POP());
	GPlayer*   player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->ForceAction(action, object, target, 1.0f);
	}
}

void GScript::QueueComputerPlayerAction()
{
	GameThing* target = GetScriptGameThing(g_scriptDLL->ULONG_POP());
	GameThing* object = GetScriptGameThing(g_scriptDLL->ULONG_POP());
	ScriptDLL* dll = g_scriptDLL;
	char*      action = dll->STRING(dll->ULONG_POP());
	GPlayer*   player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->QueueAction(action, object, target);
	}
}

void GScript::ReleaseComputerPlayer()
{
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->Pause(false);
	}
}

void GScript::SetComputerPlayerSpeed()
{
	float    speed = g_scriptDLL->FLOAT_POP();
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->SetSpeedInMetres(speed, true);
	}
}

void GScript::LoadComputerPlayerPersonalltyFile()
{
	ScriptDLL* dll = g_scriptDLL;
	char*      fileName = dll->STRING(dll->ULONG_POP());
	GPlayer*   player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && fileName != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->LoadPersonalltyTree(fileName);
	}
}

void GScript::SaveComputerPlayerPersonalltyFile()
{
	ScriptDLL* dll = g_scriptDLL;
	char*      fileName = dll->STRING(dll->ULONG_POP());
	GPlayer*   player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && fileName != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->SavePersonalltyTree(fileName);
	}
}

void GScript::SetComputerPlayerPersonalltyAttitude()
{
	float    attitude = g_scriptDLL->FLOAT_POP();
	GPlayer* toPlayer = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL && toPlayer != NULL)
	{
		player->ComputerPlayer->SetAttitudeToPlayer(toPlayer, attitude * 2.0f);
	}
}

void GScript::GetComputerPlayerPersonalltyAttitude()
{
	GPlayer* toPlayer = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	float    attitude = 0.0f;
	if (player != NULL && player->ComputerPlayer != NULL && toPlayer != NULL)
	{
		attitude = player->ComputerPlayer->GetAttitudeToPlayer(toPlayer) * 0.5f;
	}
	g_scriptDLL->FLOAT_PUSH(attitude);
}

void GScript::ClearComputerPlayerActions()
{
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->ClearActionAndQueue();
	}
}
