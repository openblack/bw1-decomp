#include "MaxFloat.h"
#include "GameTimeConstants.h"
#include "PlayerComputer.h"

#include "Citadel.h"
#include "ColourConstants.h" /* For White */
#include "Creature.h"
#include "CreatureAttitudeConstants.h"
#include "Game.h"
#include "InterfaceStatus.h"
#include "MagicEffectInfo.h"
#include "Player.h"
#include "SpellIcon.h"
#include "Town.h"
#include "Utils.h"
#include "WorshipSite.h"
#include "CellSize.h" /* For CellSize */

// BW1W120 00d48084 BW1M119 null
static uint32_t UnusedStatic = 0;

float GComputerPlayer::CheatFindAnyOldTown(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDistance = MaxFloat;
	for (GPlayer* player = GGame::g_game->GetNextPlayerAndNeutral(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayerAndNeutral(player))
	{
		Town* town = player->towns.head;
		if (town != NULL)
		{
			GInterfaceStatus* status = GGame::g_game->MyInterfaceStatus();
			float             distance = GUtils::GetDistanceInMetres(town->Pos, MapCoords(status->ReportedHandPos));
			if (distance < bestDistance)
			{
				bestDistance = distance;
				bestTown = town;
			}
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldTownToTakeOver(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDistance = MaxFloat;
	for (GPlayer* player = GGame::g_game->GetNextPlayerAndNeutral(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayerAndNeutral(player))
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			if (town->GetPlayer() != GetPlayer())
			{
				float distance = GUtils::GetDistanceInMetres(
					town->Pos, MapCoords(GGame::g_game->MyInterfaceStatus()->ReportedHandPos));
				if (distance < bestDistance)
				{
					bestDistance = distance;
					bestTown = town;
				}
			}
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldPlayer(CPDesireNode& node)
{
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		if (player != GetPlayer())
		{
			node.RelevantObject = player;
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindMyCreature(CPDesireNode& node)
{
	Creature* creature = GetCreature();
	if (creature != NULL)
	{
		node.RelevantObject = creature;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldWorshipSite(CPDesireNode& node)
{
	WorshipSite* bestSite = NULL;
	float        bestDistance = MaxFloat;
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		Citadel* citadel = player->citadel.Get();
		if (citadel != NULL)
		{
			for (int i = 0; i < MAX_WORSHIP_SITES; i++)
			{
				WorshipSite* site = citadel->WorshipSites[i];
				if (site != NULL)
				{
					float distance = GUtils::GetDistanceInMetres(
						site->Pos, MapCoords(GGame::g_game->MyInterfaceStatus()->ReportedHandPos));
					if (distance < bestDistance)
					{
						bestDistance = distance;
						bestSite = site;
					}
				}
			}
		}
	}
	if (bestSite != NULL)
	{
		node.RelevantObject = bestSite;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldOtherCreature(CPDesireNode& node)
{
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		if (player->creature.Get() != NULL && player->creature.Get() != GetCreature())
		{
			node.RelevantObject = player->creature.Get();
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldSpellIcon(CPDesireNode& node)
{
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		Citadel* citadel = player->citadel.Get();
		if (citadel != NULL)
		{
			for (uint32_t i = 0; i < MAGIC_TYPE_LAST; i++)
			{
				SpellIcon* spellIcon = citadel->FindSpellIcon((MAGIC_TYPE)i);
				if (spellIcon != NULL)
				{
					node.RelevantObject = spellIcon;
					return 1.0f;
				}
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldField(CPDesireNode& node)
{
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			LHLinkedNode<Field*>* field = town->FieldList.GetStart();
			if (field != NULL)
			{
				node.RelevantObject = field->payload;
				return 1.0f;
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldFishFarm(CPDesireNode& node)
{
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			LHLinkedNode<FishFarm*>* fishFarm = town->FishFarms.GetStart();
			if (fishFarm != NULL)
			{
				node.RelevantObject = fishFarm->payload;
				return 1.0f;
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldFoodPotFromOtherTown(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldTree(CPDesireNode& node)
{
	MapCoords myPos(GGame::g_game->MyInterfaceStatus()->ReportedHandPos);
	Object*   object = myPos.FindNearType(OBJECT_TYPE_FOREST_TREE, 250.0f);
	if (object != NULL)
	{
		node.RelevantObject = object;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldWoodPotFromOtherTown(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldVillager(CPDesireNode& node)
{
	MapCoords myPos(GGame::g_game->MyInterfaceStatus()->ReportedHandPos);
	Object*   object = myPos.FindNearType(OBJECT_TYPE_VILLAGER, 250.0f);
	if (object != NULL)
	{
		node.RelevantObject = object;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldThingToThrow(CPDesireNode& node)
{
	MapCoords myPos(GGame::g_game->MyInterfaceStatus()->ReportedHandPos);
	Object*   object = myPos.FindNearType(OBJECT_TYPE_FOREST_TREE, 250.0f);
	if (object != NULL)
	{
		node.RelevantObject = object;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldAggressiveSpellIcon(CPDesireNode& node)
{
	GPlayer* player = GetPlayer();
	Citadel* citadel = player->citadel.Get();
	if (citadel != NULL)
	{
		SpellIcon* spellIcon = citadel->FindSpellIcon(MAGIC_TYPE_FIREBALL);
		if (spellIcon != NULL)
		{
			spellIcon->GetWorshipSite();
			node.RelevantObject = spellIcon;
			return 1.0f;
		}
		spellIcon = citadel->FindSpellIcon(MAGIC_TYPE_LIGHTNING_BOLT);
		if (spellIcon != NULL)
		{
			spellIcon->GetWorshipSite();
			node.RelevantObject = spellIcon;
			return 1.0f;
		}
		for (uint32_t i = 0; i < MAGIC_TYPE_LAST; i++)
		{
			if (GMagicEffectInfo::Infos[i].PerceivedPlayerDesire == CREATURE_DESIRE_ANGER)
			{
				spellIcon = citadel->FindSpellIcon((MAGIC_TYPE)i);
				if (spellIcon != NULL)
				{
					spellIcon->GetWorshipSite();
					node.RelevantObject = spellIcon;
					return 1.0f;
				}
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyOldImpressiveSpellIcon(CPDesireNode& node)
{
	GPlayer* player = GetPlayer();
	Citadel* citadel = player->citadel.Get();
	if (citadel != NULL)
	{
		for (uint32_t i = 0; i < MAGIC_TYPE_LAST; i++)
		{
			if (GMagicEffectInfo::Infos[i].PerceivedPlayerDesire == CREATURE_DESIRE_ANGER ||
			    GMagicEffectInfo::Infos[i].PerceivedPlayerDesire == CREATURE_DESIRE_COMPASSION)
			{
				SpellIcon* spellIcon = citadel->FindSpellIcon((MAGIC_TYPE)i);
				if (spellIcon != NULL)
				{
					spellIcon->GetWorshipSite();
					node.RelevantObject = spellIcon;
					return 1.0f;
				}
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::CheatFindAnyObjectToAttachLeashTo(CPDesireNode& node)
{
	return CheatFindAnyOldThingToThrow(node);
}

float GComputerPlayer::CheatFindAnyOldAbode(CPDesireNode& node)
{
	Abode* bestAbode = NULL;
	float  bestDistance = MaxFloat;
	for (GPlayer* player = GGame::g_game->GetNextPlayerAndNeutral(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayerAndNeutral(player))
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
			{
				float distance = abode->Pos.GetDistance(MapCoords(GGame::g_game->MyInterfaceStatus()->ReportedHandPos));
				if (distance < bestDistance)
				{
					bestDistance = distance;
					bestAbode = abode;
				}
			}
		}
	}
	if (bestAbode != NULL)
	{
		node.RelevantObject = bestAbode;
		return 1.0f;
	}
	return 0.0f;
}
