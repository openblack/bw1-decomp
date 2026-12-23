#include "TownStats.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include "Game.h"         /* For class GGame */
#include "Global.h"       /* For struct GGlobal */
#include "Player.h"       /* For class GPlayer */
#include "Villager.h"     /* For class Villager */
#include "VillagerInfo.h" /* For class GVillagerInfo */

#include "Abode.h"                /* For class Abode */
#include "AbodeInfo.h"            /* For class GAbodeInfo */
#include "BuildingSite.h"         /* For class BuildingSite */
#include "MultiMapFixed.h"        /* For class MultiMapFixed */
#include "PlannedMultiMapFixed.h" /* For class PlannedMultiMapFixed */
#include "Wonder.h"               /* For class Wonder */

void TownStats::SetToZero()
{
	int i;
	NumAdults = 0;
	NumChildren = 0;
	NumAbodes = 0;
	NumWonders = 0;
	NumPlannedWonders = 0;
	NumPlannedBuildings = 0;
	NumBuildingSites = 0;
	NumCivicBuildings = 0;
	NumCivicBuildingSites = 0;
	NumPlannedCivicBuildings = 0;
	NumWonderSites = 0;
	TotalSpaceLeftInAbodes = 0;
	MaxVillagersInAbodes = 0;
	RecentDeaths = 0;
	NumChildrenAdded = 0;
	MaxChildrenInAbodes = 0;
	NumAbodesAdded = 0;
	VillagerSpaceLeftInAbodes = 0;
	ChildSpaceLeftInAbodes = 0;
	LastDeathTurn = 0;
	NumUnburied = 0;
	LastAbodeAddedTurn = 0;
	FoodReqiredForDinner = 0;
	FoodUsed = 0;
	WoodUsed = 0;
	AverageFoodUsed = 0;
	AverageWoodUsed = 0;
	TotalFood = 0;
	TotalWood = 0;
	TotalBuildingSiteCost = 0;
	NumWounded = 0;
	for (i = 0; i < SEX_TYPE_LAST; i++)
	{
		NumVillagersOfSex[i] = 0;
	}
	for (i = 0; i < VILLAGER_DISCIPLE_LAST; i++)
	{
		NumDisciples[i] = 0;
	}
	for (i = 0; i < ABODE_NUMBER_LAST; i++)
	{
		NumAbodesOfNumber[i] = 0;
	}
	for (i = 0; i < VILLAGER_JOB_LAST; i++)
	{
		DeathsByJob[i] = 0;
	}
	for (i = 0; i < DEATH_REASON_LAST; i++)
	{
		Deaths[i] = 0;
	}
	for (i = 0; i < TOWN_STATS_PLAYER_COUNT + 1; i++)
	{
		DeathsByKiller[i] = 0;
	}
}

void TownStats::Add(Villager* villager)
{
	if (villager->IsChild())
	{
		NumChildrenAdded++;
		NumChildren++;
	}
	else
	{
		NumAdults++;
	}
	NumVillagersOfSex[((const GVillagerInfo*)villager->info)->sex]++;
	FoodReqiredForDinner += ((const GVillagerInfo*)villager->info)->FoodReqiredForDinner;
	TotalFood += villager->ResourceHeld[RESOURCE_TYPE_FOOD];
	TotalWood += villager->ResourceHeld[RESOURCE_TYPE_WOOD];
	if (villager->IsDisciple())
	{
		NumDisciples[villager->DiscipleType]++;
	}
}

void TownStats::Remove(Villager* villager)
{
	if (villager->IsChild())
	{
		NumChildren--;
	}
	else
	{
		NumAdults--;
	}
	NumVillagersOfSex[((const GVillagerInfo*)villager->info)->sex]--;
	FoodReqiredForDinner -= ((const GVillagerInfo*)villager->info)->FoodReqiredForDinner;
	TotalFood -= villager->ResourceHeld[RESOURCE_TYPE_FOOD];
	TotalWood -= villager->ResourceHeld[RESOURCE_TYPE_WOOD];
	if (villager->IsDisciple())
	{
		NumDisciples[villager->DiscipleType]--;
	}
}

void TownStats::ChildToAdult(Villager* villager)
{
	if (villager->GetAbode())
	{
		VillagerSpaceLeftInAbodes--;
		ChildSpaceLeftInAbodes++;
	}
	NumChildren--;
	NumAdults++;
}

void TownStats::VillagerMoveOutOfAbode(Villager* villager)
{
	if (villager->IsChild())
	{
		ChildSpaceLeftInAbodes++;
		TotalSpaceLeftInAbodes++;
	}
	else
	{
		VillagerSpaceLeftInAbodes++;
		TotalSpaceLeftInAbodes++;
	}
}

void TownStats::VillagerMoveIntoAbode(Villager* villager)
{
	if (villager->IsChild())
	{
		ChildSpaceLeftInAbodes--;
		TotalSpaceLeftInAbodes--;
	}
	else
	{
		VillagerSpaceLeftInAbodes--;
		TotalSpaceLeftInAbodes--;
	}
}

void TownStats::DebugText(bool32_t drawing)
{
	if (GGlobal::Global.debug.ShowVillagerDebugText && drawing == false)
	{
		char text[224];
		int  i;
		sprintf(text, " pop:%d room:%f Jobs[", GetPopulation(), TotalSpaceLeftInAbodes);
		sprintf(text + strlen(text) - 1, "] Sex[");
		for (i = 0; i < SEX_TYPE_LAST; i++)
		{
			sprintf(text + strlen(text), "%d ", NumVillagersOfSex[i]);
		}
		sprintf(text + strlen(text) - 1, "]");
		GGlobal::Global.debug.SetMessage(text);
		sprintf(text, "Last Death[%d], Unburied[%d] by job: ", LastDeathTurn, NumUnburied);
		for (i = 0; i < VILLAGER_JOB_LAST; i++)
		{
			sprintf(text + strlen(text), "%d ", DeathsByJob[i]);
		}
		sprintf(text + strlen(text) - 1, "by reason: ");
		for (i = 0; i < DEATH_REASON_LAST; i++)
		{
			sprintf(text + strlen(text), "%d ", Deaths[i]);
		}
		sprintf(text + strlen(text) - 1, "who killed: ");
		for (i = 0; i < TOWN_STATS_PLAYER_COUNT + 1; i++)
		{
			sprintf(text + strlen(text), "%d ", DeathsByKiller[i]);
		}
		sprintf(text + strlen(text) - 1, "Disciples: ");
		for (i = 0; i < VILLAGER_DISCIPLE_LAST; i++)
		{
			sprintf(text + strlen(text), "%d ", NumDisciples[i]);
		}
		GGlobal::Global.debug.SetMessage(text);
	}
}

void TownStats::VillagerDead(Villager* villager, DEATH_REASON reason, GPlayer* player, float)
{
	LastDeathTurn = GGame::g_game->data.GameTurn;
	NumUnburied++;
	if (player == NULL)
	{
		player = &GGame::g_game->players[GGame::g_game->NeutralPlayerIndex];
	}
	DeathsByKiller[player->GetPlayerNumber()]++;
	Deaths[reason]++;
	DeathsByJob[VILLAGER_JOB_NONE]++;
	RecentDeaths++;
}

uint32_t TownStats::GetRecentDeaths()
{
	return RecentDeaths;
}

void TownStats::ProcessBirthday()
{
	if (AverageFoodUsed != 0.0f)
	{
		AverageFoodUsed = (FoodUsed / (NumAdults + NumChildren) + AverageFoodUsed) * 0.5f;
	}
	else if (NumAdults + NumChildren != 0)
	{
		AverageFoodUsed = FoodUsed / (NumAdults + NumChildren);
	}
	if (AverageWoodUsed != 0.0f)
	{
		FoodUsed = 0.0f;
		AverageWoodUsed = (AverageWoodUsed + WoodUsed) * 0.5f;
		WoodUsed = 0.0f;
	}
	else
	{
		AverageWoodUsed = WoodUsed;
		FoodUsed = 0.0f;
		WoodUsed = 0.0f;
	}
}

void TownStats::Add(Abode* abode)
{
	VillagerSpaceLeftInAbodes += abode->GetInfo()->MaxVillagersInAbode;
	ChildSpaceLeftInAbodes += abode->GetInfo()->MaxChildrenInAbode;
	TotalSpaceLeftInAbodes += abode->GetInfo()->MaxChildrenInAbode + abode->GetInfo()->MaxVillagersInAbode;
	NumAbodesAdded++;
	if (dynamic_cast<Wonder*>(abode) != NULL)
	{
		NumWonders++;
	}
	if (abode->GetInfo()->MaxChildrenInAbode + abode->GetInfo()->MaxVillagersInAbode != 0)
	{
		NumAbodes++;
		MaxVillagersInAbodes += abode->GetInfo()->MaxVillagersInAbode;
		MaxChildrenInAbodes += abode->GetInfo()->MaxChildrenInAbode;
	}
	if (abode->IsCivic())
	{
		NumCivicBuildings++;
	}
	NumAbodesOfNumber[abode->GetInfo()->AbodeNumber]++;
}

void TownStats::Remove(Abode* abode)
{
	TotalSpaceLeftInAbodes -= abode->GetInfo()->MaxChildrenInAbode + abode->GetInfo()->MaxVillagersInAbode;
	VillagerSpaceLeftInAbodes -= abode->GetInfo()->MaxVillagersInAbode;
	ChildSpaceLeftInAbodes -= abode->GetInfo()->MaxChildrenInAbode;
	if (dynamic_cast<Wonder*>(abode) != NULL)
	{
		NumWonders--;
	}
	if (abode->GetInfo()->MaxChildrenInAbode + abode->GetInfo()->MaxVillagersInAbode != 0)
	{
		NumAbodes--;
		MaxVillagersInAbodes -= abode->GetInfo()->MaxVillagersInAbode;
		MaxChildrenInAbodes -= abode->GetInfo()->MaxChildrenInAbode;
	}
	if (abode->IsCivic())
	{
		NumCivicBuildings--;
	}
	NumAbodesOfNumber[abode->GetInfo()->AbodeNumber]--;
}

void TownStats::Add(PlannedMultiMapFixed* planned)
{
	NumPlannedBuildings++;
	if (planned->IsCivic())
	{
		NumPlannedCivicBuildings++;
	}
	if (planned->IsWonder())
	{
		NumPlannedWonders++;
	}
}

void TownStats::Add(BuildingSite* site)
{
	NumBuildingSites++;
	if (site->GetRootBuilding()->IsCivic())
	{
		NumCivicBuildingSites++;
	}
	if (site->GetRootBuilding()->IsWonder())
	{
		NumWonderSites++;
	}
	TotalBuildingSiteCost += site->GetWoodForStats();
}

void TownStats::Remove(PlannedMultiMapFixed* planned)
{
	NumPlannedBuildings--;
	if (planned->IsCivic())
	{
		NumPlannedCivicBuildings--;
	}
	if (planned->IsWonder())
	{
		NumPlannedWonders--;
	}
}

void TownStats::Remove(BuildingSite* site)
{
	NumBuildingSites--;
	if (site->GetRootBuilding()->IsCivic())
	{
		NumCivicBuildingSites--;
	}
	if (site->GetRootBuilding()->IsWonder())
	{
		NumWonderSites--;
	}
	TotalBuildingSiteCost -= site->GetWoodForStats();
}

float TownStats::GetChildPopulation()
{
	return NumChildren;
}

float TownStats::GetAverageAbodeSize()
{
	if (NumAbodes != 0)
	{
		return static_cast<float>(GetPopulation()) / NumAbodes;
	}
	return 0.0f;
}

float TownStats::GetAveragePeoplePerAbode()
{
	if (NumAbodes != 0)
	{
		return static_cast<float>(GetPopulation()) / NumAbodes;
	}
	return 0.0f;
}

void TownStats::IncrementNumOfDisciples(VILLAGER_DISCIPLE disciple)
{
	if (disciple)
	{
		NumDisciples[disciple]++;
	}
}

void TownStats::DecrementNumOfDisciples(VILLAGER_DISCIPLE disciple)
{
	if (disciple)
	{
		NumDisciples[disciple]--;
	}
}
