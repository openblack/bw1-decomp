#include "WhiteColour.h"
#include "Script.h"

#include "Game.h"
#include "Landscape.h"
#include "Player.h"
#include "PlayerComputer.h"
#include "ScriptDLL.h"

// BW1W120 006eec20 BW1M119 inlined
static void EnableComputerPlayer(GComputerPlayer* computer_player);

void GScript::GetComputerPlayer()
{
	float            player_index = g_scriptDLL->FLOAT_POP();
	GPlayer*         player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(player_index));
	GComputerPlayer* computer_player = NULL;
	if (player != NULL)
	{
		computer_player = player->ComputerPlayer;
		if (computer_player == NULL)
		{
			ScriptErrorMessage("Jonty - No computer player");
		}
	}
	if (computer_player == NULL)
	{
		ScriptErrorMessage("Could not get computer player!");
		g_scriptDLL->PUSH(NULL, VMType_OBJECT);
	}
	else
	{
		uint32_t id = AddScriptGameThing(computer_player, false);
		g_scriptDLL->PUSH((void*)id, VMType_OBJECT);
	}
}

void GScript::MoveComputerPlayer()
{
	LHPoint  point;
	bool32_t move_directly = g_scriptDLL->ULONG_POP();
	float    hand_speed = g_scriptDLL->FLOAT_POP();
	g_scriptDLL->POINT_POP(point);
	float    player_index = g_scriptDLL->FLOAT_POP();
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(player_index));
	if (player != NULL)
	{
		GComputerPlayer* computer_player = player->ComputerPlayer;
		if (computer_player == NULL)
		{
			ScriptErrorMessage("Jonty - No computer player");
			return;
		}
		EnableComputerPlayer(computer_player);
		if (move_directly)
		{
			computer_player->ForceComputerPlayerToMoveToPointAndPause(point, hand_speed);
		}
		else
		{
			computer_player->ForceComputerPlayerToMoveToPointAndPauseDirectYInterpolation(point, hand_speed);
		}
	}
}

void GScript::SetComputerPlayerPos()
{
	LHPoint  point;
	bool32_t set_directly = g_scriptDLL->ULONG_POP();
	g_scriptDLL->POINT_POP(point);
	float    player_index = g_scriptDLL->FLOAT_POP();
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(player_index));
	if (player != NULL)
	{
		GComputerPlayer* computer_player = player->ComputerPlayer;
		if (computer_player == NULL)
		{
			ScriptErrorMessage("Jonty - No computer player");
			return;
		}
		if (set_directly)
		{
			computer_player->ForceComputerPlayerToPointAndPause(point);
		}
		else
		{
			computer_player->ForceComputerPlayerToPointAndPauseDirectY(point);
		}
	}
}

void GScript::GetComputerPlayerPos()
{
	float   player_index = g_scriptDLL->FLOAT_POP();
	LHPoint point;
	point.SetNull();
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(player_index));
	if (player != NULL)
	{
		GComputerPlayer* computer_player = player->ComputerPlayer;
		if (computer_player == NULL)
		{
			ScriptErrorMessage("Jonty - No computer player");
		}
		else
		{
			GLandscape::ConvertMapCoordToLandscapePoint(computer_player->GetHandPos(), point);
		}
	}
	g_scriptDLL->POINT_PUSH(point);
}

void GScript::SetComputerPaused()
{
	float    player_index = g_scriptDLL->FLOAT_POP();
	uint32_t paused = g_scriptDLL->ULONG_POP();
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(player_index));
	if (player != NULL)
	{
		GComputerPlayer* computer_player = player->ComputerPlayer;
		if (computer_player == NULL)
		{
			ScriptErrorMessage("Jonty - No computer player");
			return;
		}
		computer_player->Pause(paused);
	}
}

static void EnableComputerPlayer(GComputerPlayer* computer_player)
{
	computer_player->Active = true;
	if (computer_player->Paused)
	{
		computer_player->Pause(0);
	}
}

void GScript::ComputerPlayerReady()
{
	float    player_index = g_scriptDLL->FLOAT_POP();
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(player_index));
	if (player != NULL)
	{
		if (player->ComputerPlayer == NULL)
		{
			ScriptErrorMessage("Jonty - No computer player");
		}
		else
		{
			bool32_t ready = player->ComputerPlayer->ActionState->IsBusy() == false;
			g_scriptDLL->PUSH((void*)ready, VMType_BOOLEAN);
			return;
		}
	}
	g_scriptDLL->PUSH(NULL, VMType_BOOLEAN);
}

void GScript::SetComputerPlayerOnOff()
{
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	uint32_t active = g_scriptDLL->ULONG_POP();
	if (player != NULL)
	{
		GComputerPlayer* computer_player = player->ComputerPlayer;
		if (computer_player != NULL)
		{
			computer_player->Active = active;
			return;
		}
		ScriptErrorMessage("No computer player");
		return;
	}
	ScriptErrorMessage("No player");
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
	GameThingWithPos* target = GetScriptGameThing(g_scriptDLL->ULONG_POP());
	GameThingWithPos* object = GetScriptGameThing(g_scriptDLL->ULONG_POP());
	ScriptDLL*        dll = g_scriptDLL;
	char*             name = dll->STRING(dll->ULONG_POP());
	GPlayer*          player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->ForceAction(name, object, target, 1.0f);
	}
}

void GScript::QueueComputerPlayerAction()
{
	GameThingWithPos* target = GetScriptGameThing(g_scriptDLL->ULONG_POP());
	GameThingWithPos* object = GetScriptGameThing(g_scriptDLL->ULONG_POP());
	ScriptDLL*        dll = g_scriptDLL;
	char*             name = dll->STRING(dll->ULONG_POP());
	GPlayer*          player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->QueueAction(name, object, target);
	}
}

void GScript::ReleaseComputerPlayer()
{
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->Pause(0);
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
	char*      file_name = dll->STRING(dll->ULONG_POP());
	GPlayer*   player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && file_name != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->LoadPersonalltyTree(file_name);
	}
}

void GScript::SaveComputerPlayerPersonalltyFile()
{
	ScriptDLL* dll = g_scriptDLL;
	char*      file_name = dll->STRING(dll->ULONG_POP());
	GPlayer*   player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && file_name != NULL && player->ComputerPlayer != NULL)
	{
		player->ComputerPlayer->SavePersonalltyTree(file_name);
	}
}

void GScript::SetComputerPlayerPersonalltyAttitude()
{
	float    attitude = g_scriptDLL->FLOAT_POP();
	GPlayer* other_player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	if (player != NULL && player->ComputerPlayer != NULL && other_player != NULL)
	{
		player->ComputerPlayer->SetAttitudeToPlayer(other_player, attitude * 2.0f);
	}
}

void GScript::GetComputerPlayerPersonalltyAttitude()
{
	GPlayer* other_player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	GPlayer* player = GGame::g_game->GetPlayer(ConvertScriptPlayerToGamePlayer(g_scriptDLL->FLOAT_POP()));
	float    attitude = 0.0f;
	if (player != NULL && player->ComputerPlayer != NULL && other_player != NULL)
	{
		attitude = player->ComputerPlayer->GetAttitudeToPlayer(other_player) * 0.5f;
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
