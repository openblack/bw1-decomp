#include "GameTimeConstants.h"
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string>
#endif
#include "PlayerComputer.h"

#include "Citadel.h"
#include "Game.h"
#include "MapCoords.h"
#include "Object.h"
#include "Player.h"
#include "Utils.h"
#include "WorshipSite.h"
#include "WorshipSpellIcon.h"

#include <windows.h> /* For min */

float GComputerPlayer::GetSpellChargeDesireAndIcon(MAGIC_TYPE type, WorshipSpellIcon** icon)
{
	Citadel* citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		WorshipSpellIcon* found = static_cast<WorshipSpellIcon*>(citadel->FindSpellIcon(type));
		if (found != NULL)
		{
			WorshipSite* site = found->GetWorshipSite();
			float missing = found->GetChantNeededForSpellSeed() - (site->GetChantsAvailable() + site->GetChantStore());
			float desire = 1.0f;
			if (missing >= 0.0f)
			{
				if (site->GetNumberVillagersWorshipping() != 0)
				{
					float charged =
						1.0f - min((missing + WORSHIP_SPELL_ICON_MIN_CHANTS) /
					                   (found->GetChantRequiredForSpellSeed() + WORSHIP_SPELL_ICON_MIN_CHANTS),
					               1.0f);
					desire = min((1.0f - charged * 0.5f) * charged * 2.0f + 0.25, 1.0);
				}
				else
				{
					desire = 0.0f;
				}
			}
			*icon = found;
			SetCastRequested(type);
			return desire;
		}
	}
	*icon = NULL;
	return 0.0f;
}

float GComputerPlayer::GetSpellAvailableTimeDesireAndIcon(MAGIC_TYPE type, WorshipSpellIcon** icon)
{
	*icon = NULL;
	Citadel* citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		WorshipSpellIcon* found = static_cast<WorshipSpellIcon*>(citadel->FindSpellIcon(type));
		if (found != NULL)
		{
			WorshipSite* site = found->GetWorshipSite();
			float        desire = found->GetChargeUpSpeedDesire();
			SetCastRequested(type);
			if (desire >= 1.0f ||
			    (site != NULL && site->IsBuilt() && site->IsRepaired() && site->GetNumberVillagersWorshipping() != 0))
			{
				*icon = found;
				return desire;
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::GetAttitudeToPlayer(GPlayer* player)
{
	return AttitudeToPlayer[player->GetPlayerNumber()]->Attitude;
}

void GComputerPlayer::SetAttitudeToPlayer(GPlayer* player, float attitude)
{
	AttitudeToPlayer[player->GetPlayerNumber()]->Attitude = attitude;
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeat(CPDesireNode& node)
{
	return 1.0f;
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayer(CPDesireNode& node)
{
	GPlayer* bestPlayer = NULL;
	float    bestDesire = 0.0f;
	for (GPlayer* player = GGame::g_game->GetNextActivePlayerAndNeutral(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayerAndNeutral(player))
	{
		if (player != GetPlayer() && !player->IsAllied(GetPlayer()))
		{
			float desire = GetPlayer()->CalculateDesireToAttack(player) * GetAttitudeToPlayer(player);
			if (desire > bestDesire || bestPlayer == NULL)
			{
				bestDesire = desire;
				bestPlayer = player;
			}
		}
	}
	if (bestPlayer != NULL)
	{
		node.RelevantObject = bestPlayer;
	}
	return min(bestDesire, 1.0f);
}

GPlayer* GComputerPlayer::FindPlayerWithBestAttitude(CPDesireNode& node)
{
	float    bestAttitude = 0.0f;
	GPlayer* bestPlayer = NULL;
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		if (player != GetPlayer())
		{
			float attitude = GetAttitudeToPlayer(player);
			if (attitude > bestAttitude)
			{
				bestAttitude = attitude;
				bestPlayer = player;
			}
		}
	}
	return bestPlayer;
}

Object* GComputerPlayer::FindFoodNearHand(CPDesireNode& node)
{
	MapCoords pos = GetHandPos();
	int       cellsLeft = COMPUTER_PLAYER_FOOD_SEARCH_CELLS;
	long      x = 1;
	long      z = 1;
	while (cellsLeft != 0)
	{
		for (Object* object = pos.FindType(OBJECT_TYPE_ANY, NULL); object != NULL;
		     object = pos.FindType(OBJECT_TYPE_ANY, object))
		{
			if (object->GetFoodValue(FOOD_TYPE_RESOURCE) != 0.0f)
			{
				return object;
			}
		}
		cellsLeft--;
		pos += *GUtils::Spiral(x, z);
	}
	return NULL;
}

bool32_t GComputerPlayer::ThrowSomethingAtPlayer(CPDesireNode& node)
{
	node.GetRelevantObject();
	node.GetParentObject();
	return false;
}

float GComputerPlayer::FindPlayerToGiveToAndReturnHowSensibleToGivePlayer(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::FindPlayerToTalkToAndReturnHowSensibleToTalkToPlayer(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::FindPlayerToThrowToAndReturnHowSensibleToThrowToPlayer(CPDesireNode& node)
{
	return 0.0f;
}

bool32_t GComputerPlayer::fn_00664D80(CPDesireNode& node)
{
	return false;
}

bool32_t GComputerPlayer::fn_00664D90(CPDesireNode& node)
{
	return false;
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnSuperiorCreature(CPDesireNode& node)
{
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		if (player != GetPlayer() && !player->IsAllied(GetPlayer()))
		{
			node.RelevantObject = player;
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnNumberOfSpells(CPDesireNode& node)
{
	return FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnSuperiorCreature(node);
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnNumberOfWorshippers(
	CPDesireNode& node)
{
	unsigned long myWorshippers = GetPlayer()->GetTotalWorshipers();
	unsigned long myPopulation = GetPlayer()->GetTotalPopulation();
	float         myRatio = (myWorshippers + COMPUTER_PLAYER_WORSHIPPER_RATIO_MIN_COUNT) /
	                        (myPopulation + COMPUTER_PLAYER_WORSHIPPER_RATIO_MIN_COUNT);
	float         bestRatio = myRatio;
	GPlayer*      bestPlayer = NULL;
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		if (player != GetPlayer() && !player->IsAllied(GetPlayer()))
		{
			unsigned long worshippers = player->GetTotalWorshipers();
			unsigned long population = player->GetTotalPopulation();
			float         ratio = (myWorshippers + COMPUTER_PLAYER_WORSHIPPER_RATIO_MIN_COUNT) /
			                      (myPopulation + COMPUTER_PLAYER_WORSHIPPER_RATIO_MIN_COUNT);
			if (ratio > bestRatio)
			{
				bestRatio = ratio;
				bestPlayer = player;
			}
		}
	}
	if (bestPlayer != NULL)
	{
		node.RelevantObject = bestPlayer;
		return bestRatio - myRatio;
	}
	return 0.0f;
}
