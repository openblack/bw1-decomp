#include "HelpSystem.h"

#include "ColourConstants.h" /* For White */
#include "Game.h"
#include "GameTimeConstants.h"
#include "Script.h"

uint32_t HelpSystem::StopRunningScripts()
{
	return HelpSystem::StopHelpScriptsForNewHelp();
}

uint32_t HelpSystem::RunMessage(unsigned long start_text, unsigned long end_text, char* script)
{
	if (start_text > end_text || !StopRunningScripts())
	{
		return false;
	}
	LastMessageTime = GGame::g_game->data.GetGameTurn();
	GScript::GetLib()->FLOAT_PUSH((float)start_text);
	GScript::GetLib()->FLOAT_PUSH((float)end_text);
	GGame::g_game->script->StartScript(script);
	return true;
}
