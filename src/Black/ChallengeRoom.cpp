#include "ChallengeRoom.h"

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For class GGame */
#include "GameOSFile.h"      /* For class GameOSFile */

LHLinkedList<TempleChallenge*> ChallengeRoom::Challenges;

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

void ChallengeRoom::ChallengeSave(GameOSFile& file)
{
	file.WriteIt(Challenges.count);
	for (uint32_t i = 0; i < Challenges.count; i++)
	{
		Challenges.GetAtPosition(i)->SaveChallenge(file);
	}
}
