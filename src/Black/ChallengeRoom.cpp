#include "ChallengeRoom.h"

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For class GGame */

float TempleChallenge::GetSuccess() const
{
	return Success;
}

bool32_t ChallengeRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	PictureRoomBase::UpdateMouse(coord, message);
	return true;
}

bool32_t ChallengeRoom::CreateChallengeFiles(char* path)
{
	if (!GGame::g_game->path_creator.CheckSaveGamePaths())
	{
		GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	}
	return true;
}
