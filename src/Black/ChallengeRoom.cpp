#include "ChallengeRoom.h"

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For class GGame */
#include "GameOSFile.h"      /* For class GameOSFile */

LHLinkedList<TempleChallenge*> ChallengeRoom::Challenges;

float TempleChallenge::GetSuccess() const
{
	return Success;
}

bool32_t TempleChallenge::IsCompleted() const
{
	return Success == 1.0;
}

bool32_t ChallengeRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	PictureRoomBase::UpdateMouse(coord, message);
	return true;
}

unsigned long ChallengeRoom::GetNumberOfChallenges()
{
	return Challenges.count;
}

unsigned long ChallengeRoom::GetNumberOfCompletedChallenges()
{
	unsigned long completed = 0;
	for (LHLinkedNode<TempleChallenge*>* node = Challenges.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->IsCompleted())
		{
			completed++;
		}
	}
	return completed;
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

unsigned long ChallengeRoom::GetNumOfChallenges()
{
	return Challenges.count;
}

TempleChallenge* ChallengeRoom::GetChallengeAtPosition(unsigned long position)
{
	return Challenges.GetAtPosition(position);
}
