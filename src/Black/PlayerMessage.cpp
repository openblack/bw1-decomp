#include "PlayerMessage.h"

#include <stdlib.h> /* For free */
#include <string.h> /* For strdup, strtok */

#include <Lionhead/LH3DLib/development/LH3DMenu.h>    /* For input_message */
#include <Lionhead/LHDLL/ver1.0/LHDLL.h>              /* For LHDLL */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetEvent.h> /* For LHNetEvent */

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For GGame */

PlayerMessage* PlayerMessage::Create(Prss* parent, int data)
{
	PlayerMessage* message = NEW(23) PlayerMessage(data);
	message->Parent = parent;
	message->Sub = NULL;
	message->Active = true;
	input_message(message, PLAYER_MESSAGE_INPUT_ID, "talk", PLAYER_MESSAGE_INPUT_LENGTH, NULL, 0);
	return message;
}

Prss* PlayerMessage::ProcessTurn()
{
	if (Sub == NULL)
	{
		delete this;
		return NULL;
	}
	ProcessSubProcess();
	return this;
}

void PlayerMessage::Display()
{
	DisplaySubProcess();
}

void PlayerMessage::ClickFunction(int id, int button, int data) {}

void PlayerMessage::StringFunction(long id, char* text, int data)
{
	if (*text && GGame::g_game->language.LanguageDLL)
	{
		GGame::g_game->language.LanguageDLL->Write(
			LHNetEvent::VCreate(LH_DLL_MESSAGE_TYPE_STRING, LHDLL::_message, text));
		GGame::g_game->language.LanguageDLL->LookIn();
		LHNetEvent* event = GGame::g_game->language.LanguageDLL->Read(INFINITE);
		event->VDecode(LH_DLL_MESSAGE_TYPE_STRING, LHDLL::_message, &text);
		char* copy = strdup(text);
		for (char* line = strtok(text, "\n"); line; line = strtok(NULL, "\n"))
		{
		}
		free(copy);
	}
}
