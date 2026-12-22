#include "MapCoordsMeters.h"
#include "GameTimeConstants.h"

#include <stdio.h>   /* For sprintf */
#include <stdlib.h>  /* For qsort */
#include <string.h>  /* For _stricmp, strlen */
#include <windows.h> /* For max, min */

#include <Lionhead/LH3DLib/development/LH3DSky.h>

#include "Abode.h"
#include "AbodeInfo.h"
#include "Alignment.h"
#include "Artifact.h"
#include "Creche.h"
#include "Football.h"
#include "Game.h"
#include "GameInfo.h"
#include "Influence.h"
#include "InterfaceStatus.h"
#include "PlannedMultiMapFixed.h"
#include "Player.h"
#include "Pot.h"
#include "SafeDisc.h"
#include "SoundGuidance.h"
#include "StoragePit.h"
#include "Town.h"
#include "TownCentre.h"
#include "TownDesire.h"
#include "TownDesireInfo.h"
#include "TownInfo.h"
#include "TownSpellIcon.h"
#include "Utils.h"
#include "Villager.h"
#include "VillagerStates.h"
#include "WorshipSite.h"

static uint32_t UnusedStatic[2];

// BW1W120 00747890 BW1M119 01569620
void CallAllVillagersToTownEmergency(Town& town);

#if defined(VERSION_BW1W100)
static SafeDiscRecord Record = {
	/* Seed */ {{0x17, 0x33, 0x5f, 0x7a, 0x5f, 0x6d, 0x2b, 0x7a, 0x1e, 0x15, 0xca, 0xf4,
                 0xf5, 0x0a, 0x70, 0x6f, 0x5d, 0xcc, 0x7c, 0xe9, 0x73, 0xff, 0xdb, 0x63}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xa4, // runtime value
	/* Unk1 */ {0x65, 0x9a, 0x58, 0xb9, 0x98, 0xf9, 0xd2, 0xce, 0xdb, 0x48, 0x4d, 0xe7, 0xfe, 0xb7, 0xc7, 0xfd,
                0x31, 0x17, 0x42, 0xa4, 0xf6, 0x5b, 0xbc, 0xfa, 0x98, 0xd5, 0x36, 0x62, 0x9b, 0x7b, 0xb1},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x75, 0xda, 0xeb, 0x9c, 0xec, 0xb7, 0x85, 0x62, 0x76, 0xc7, 0x7d, 0x6a, 0x5e, 0x94, 0x03, 0xb5},
	/* ANext */ 0x097b43d3,    // runtime value
	/* BWrapVA */ 0x8443f04a,  // runtime value
	/* CDesc */ 0xfe02c731,    // runtime value
	/* DRuntime */ 0x7997a578, // runtime value
	/* EStatic */ 0xf34bfd3f,
	/* FStatic */ 0x6dab3056,
	/* Cookie */ {0x65, 0x18, 0xbc, 0x2f, 0x7c}, // runtime value
	/* Pad3 */ 0x00,
};
#elif defined(VERSION_BW1W110)
static SafeDiscRecord Record = {
	/* Seed */ {{0x24, 0x69, 0x72, 0x3c, 0x34, 0x76, 0xf3, 0x3c, 0x48, 0xe7, 0x65, 0x78,
                 0x8c, 0x81, 0x24, 0xb5, 0x91, 0xa4, 0xc9, 0xf1, 0xb4, 0x0d, 0x3c, 0x2e}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xf9, // runtime value
	/* Unk1 */ {0xdf, 0x20, 0xa7, 0x21, 0x49, 0x93, 0xe3, 0x45, 0xa2, 0x15, 0x20, 0x69, 0x1b, 0x78, 0x5c, 0x8c,
                0x84, 0xea, 0x98, 0x50, 0x57, 0x6f, 0xd5, 0x05, 0x56, 0xcf, 0x11, 0x02, 0xf0, 0x1a, 0x4e},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x72, 0x12, 0x21, 0x3e, 0xc3, 0x6b, 0x67, 0xe0, 0x58, 0xc8, 0x72, 0xf8, 0x70, 0x1e, 0x45, 0xe1},
	/* ANext */ 0xe0022488,    // runtime value
	/* BWrapVA */ 0x31143c18,  // runtime value
	/* CDesc */ 0x6e34c8dc,    // runtime value
	/* DRuntime */ 0xaa22949a, // runtime value
	/* EStatic */ 0x00000000,
	/* FStatic */ 0x216624a8,
	/* Cookie */ {0xcc, 0x16, 0x11, 0x60, 0xf0}, // runtime value
	/* Unk3 */ {0x7f, 0x83, 0x9c, 0x1a, 0xad, 0x7a, 0x0c, 0xf1},
};
#elif defined(VERSION_BW1W120)
static SafeDiscRecord Record = {
	/* Seed */ {{0x8b, 0x44, 0x97, 0xff, 0x3a, 0x5a, 0xb3, 0xa8, 0xb9, 0x74, 0x24, 0x57,
                 0x71, 0xe9, 0x5d, 0x51, 0x29, 0x5e, 0x78, 0xfa, 0xe7, 0xd2, 0x84, 0xa3}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x9c,
	/* Unk1 */ {0x47, 0xa3, 0x4c, 0x57, 0xbc, 0xcf, 0xf5, 0x0d, 0x21, 0xfa, 0x9e, 0xca, 0xa5, 0x36, 0x46, 0x82,
                0x1a, 0x5d, 0xef, 0x00, 0x00, 0x00, 0x00, 0x79, 0x1e, 0xbd, 0x9b, 0xf0, 0x03, 0x84, 0x41, 0xaf,
                0x78, 0xa0, 0xea, 0x00, 0xb2, 0xc6, 0x03, 0xee, 0xa9, 0x0e, 0x93, 0x1d, 0x62, 0xab, 0x3c, 0xd4,
                0xd6, 0x77, 0xe4, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf7, 0x7b, 0xdf, 0x80, 0x59,
                0x31, 0xb6, 0x50, 0x1f, 0x9f, 0xff, 0x41, 0x5e, 0x54, 0xa4, 0xc6, 0x2e, 0x93, 0xe8, 0xda, 0x2e,
                0x93, 0xe8, 0xda, 0xe5, 0x07, 0x37, 0x82, 0x9c, 0x7c, 0x53, 0x2b},
};
#elif defined(VERSION_BW1W130)
static SafeDiscRecord Record = {
	/* Seed */ {{0x8b, 0x52, 0x9f, 0xff, 0x28, 0x60, 0x4a, 0x97, 0x6b, 0x5c, 0xd5, 0x68,
                 0xd5, 0xb8, 0xbf, 0x2e, 0x43, 0x15, 0x95, 0xc5, 0xaf, 0x71, 0x40, 0x5c}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x17,
	/* Unk1 */ {0xce, 0x3f, 0xf3, 0x83, 0x2a, 0x15, 0x8a, 0xef, 0x96, 0xd0, 0x22, 0x5a, 0xe3, 0xbf, 0xb9, 0xc0,
                0x3f, 0x95, 0x50, 0x00, 0x00, 0x00, 0x00, 0x1d, 0x8c, 0x76, 0xe3, 0x9a, 0xf8, 0x3f, 0x7e, 0x07,
                0x55, 0x15, 0x15, 0x40, 0x58, 0x3a, 0x04, 0xe4, 0xe3, 0x0a, 0xad, 0xd9, 0x0d, 0xfe, 0x44, 0x46,
                0x6a, 0xd5, 0xdb, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xad, 0xfa, 0xea, 0x75, 0x1d,
                0x43, 0x82, 0x86, 0xc3, 0x97, 0x35, 0xd5, 0x44, 0xe4, 0xaf, 0xfc, 0xc4, 0x94, 0x95, 0x66, 0xc4,
                0x94, 0x95, 0x66, 0x31, 0xf1, 0x40, 0xfd, 0x9e, 0x4d, 0x3e, 0x94},
};
#elif defined(VERSION_BW1WCI)
static SafeDiscRecord Record = {
	/* Seed */ {{0xaf, 0x2d, 0x55, 0x5c, 0x17, 0x48, 0xdc, 0x5c, 0xf6, 0x20, 0x23, 0xb8,
                 0x8d, 0xcb, 0x89, 0x14, 0xbd, 0xb6, 0x54, 0x71, 0x6b, 0xe4, 0xa9, 0xcd}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xcc,
	/* Unk1 */ {0x3f, 0x54, 0x86, 0x79, 0x6d, 0xa9, 0xe2, 0x26, 0x8b, 0xee, 0x3e, 0xd7, 0xc8, 0x53, 0x9b, 0x85,
                0xf6, 0xa8, 0xf7, 0x9c, 0x5f, 0x37, 0x53, 0x63, 0x13, 0x25, 0xb0, 0xb4, 0x23, 0x0b, 0x0c, 0x00,
                0x00, 0x00, 0x00, 0x30, 0xe7, 0xfe, 0xc6, 0x9f, 0x08, 0xa8, 0x21, 0x4e, 0x36, 0xfd, 0x7d, 0x80,
                0x37, 0xac, 0x03, 0xac, 0x91, 0xa7, 0x36, 0xdb, 0xfd, 0xca, 0x92, 0xdb, 0xed, 0x51, 0xef, 0x9f,
                0x46, 0xc4, 0x4b, 0x10, 0x00, 0x00, 0x00, 0x74, 0x69, 0xf5, 0xe1, 0x32, 0x65, 0x80, 0xd5, 0xa5,
                0x7c, 0xfd, 0xd8, 0xe4, 0xd2, 0x1f, 0x12, 0x4e, 0x72, 0x36, 0x24, 0xbe, 0xa3, 0x59, 0xad},
};
#endif

void Town::Process()
{
	BuildingRequested = false;
	BuildingSite::CheckBuildingSites(BuildingSiteList);
	influence = GetBaseInfluence();
	ProcessAbodes();
	if (GetPlayer() != NULL)
	{
		influence *= GGame::g_game->TownInfluenceMultiplier;
	}
	desire.Process();
	ProcessTownArtifacts();
	if (GGame::g_game->data.GetGameTurn() % 10 == 0)
	{
		SendNeededWorshipers();
	}
	ProcessDying();
#ifdef VERSION_BW1W100
	if (FootballPitch != NULL)
#else
	if (FootballPitch != NULL && GGame::FootballEnabled)
#endif
	{
		static_cast<Football*>(FootballPitch)->Process();
	}
	ProcessSpellIcons();
	ProcessTownNeeds();
	ProcessPlayerInteract();
	ProcessTownRepairs();
	ProcessTownEmergency();
	UpdateAttitudeToCreature();
	for (int i = 0; i < RESOURCE_TYPE_LAST; i++)
	{
		if (TemporaryResourceStorePots[i] != NULL)
		{
			if (TemporaryResourceStorePots[i]->IsAvailable() != true)
			{
				TemporaryResourceStorePots[i] = NULL;
			}
			else if (TemporaryResourceStorePots[i]->ResourceAmount == 0 && GetStoragePit() != NULL &&
			         GetStoragePit()->IsFunctional())
			{
				TemporaryResourceStorePots[i]->ToBeDeleted(false);
				TemporaryResourceStorePots[i] = NULL;
			}
		}
	}
	MissionaryControl* missionary = MissionaryList.Get();
	while (missionary != NULL)
	{
		MissionaryControl* next = missionary->next.Get();
		missionary->Process();
		if (missionary->IsAvailable() != true)
		{
			MissionaryList.Remove(missionary);
		}
		missionary = next;
	}
	belief.Update(this);
	if (GetPlayer() != NULL)
	{
		GetPlayer()->GetAlignment()->Update(*this);
	}
	if (DesireDirtyTimer != 0)
	{
		DesireDirty = false;
	}
	DesireDirtyTimer = DesireDirty;
	if (EmptyTownTimer != 0)
	{
		EmptyTownTimer--;
		if (EmptyTownTimer == 0)
		{
			SetTownEmpty();
		}
		else if (GetPopulation() != 0)
		{
			EmptyTownTimer = 0;
		}
	}
	if (GetPlayer()->IsNeutral() != true)
	{
		GGame::g_game->CheckNeedUpdateInfluence(GetInfluence(), LastAddedInfluence);
	}
	if ((uint32_t)(ID * 20.0f + GGame::g_game->data.GetGameTurn()) % GetInfo()->ShuffleVillagersIntervalInTurns == 0)
	{
		ShuffleVillagersAroundAbodes();
	}
}

void Town::ProcessAbodes()
{
	if (GGame::g_game->data.GetGameTurn() % GetInfo()->AbodeProcessIntervalInTurns == 0)
	{
		FOREACH_LH_LIST_HEAD(Abode, abode, AbodeList)
		{
			abode->Process();
#ifndef VERSION_BW1W100
			if (ZeroBaseInfluence)
			{
				continue;
			}
#endif
			influence += abode->GetInfluence();
		}
	}
}

void Town::ProcessDying()
{
	Villager* villager = ExtraVillagerList.Get();
	while (villager != NULL)
	{
		Villager* next = villager->next.Get();
		if (villager->IsAvailable())
		{
			if (villager->CallState() == GAME_RETURNS_TO_BE_DELETED)
			{
				ExtraVillagerList.Remove(villager);
				villager->ToBeDeleted(false);
			}
		}
		else
		{
			ExtraVillagerList.Remove(villager);
		}
		villager = next;
	}
}

void Town::ProcessSpellIcons()
{
	FOREACH_LH_LIST_HEAD(TownSpellIcon, icon, SpellIconList)
	{
		icon->Process();
	}
}

void Town::ProcessTownArtifacts()
{
	FOREACH_LH_LIST_HEAD_SAFE(TownArtifact, artifact, ArtifactList)
	{
		artifact->Process();
	}
}

void Town::ProcessTownEmergency()
{
	if (IsInStateOfEmergency())
	{
		if (LastAttackedTurn == GGame::g_game->data.GetGameTurn())
		{
			SetInStateOfEmergency();
		}
		if (worship_percentage != 0.0f)
		{
			WorshipPercentageBeforeEmergency = worship_percentage;
			SetWorshipPercentage(0.0f);
		}
		return;
	}

	StoragePit* storagePit = GetStoragePit();
	TownCentre* centre = GetTownCentre();
	if ((storagePit != NULL && storagePit->IsOnFire()) || (centre != NULL && centre->IsOnFire()))
	{
		SetInStateOfEmergency();
		return;
	}

	float previousWorship = WorshipPercentageBeforeEmergency;
	if (previousWorship != 0.0f && worship_percentage == 0.0f)
	{
		SetWorshipPercentage(previousWorship);
	}
	WorshipPercentageBeforeEmergency = 0.0f;
	EmergencyStartTurn = 0;
}

void CallAllVillagersToTownEmergency(Town& town)
{
	FOREACH_LH_LIST_HEAD(Abode, abode, town.AbodeList)
	{
		FOREACH_LH_LIST_HEAD(Villager, villager, abode->villagers)
		{
			if (VillagerStateTableEntry::StateTable[villager->GetFinalState()].ReactToTownEmergency != NULL &&
			    (villager->*VillagerStateTableEntry::StateTable[villager->GetFinalState()].ReactToTownEmergency)())
			{
				villager->SetTopState(VILLAGER_STATE_GOTO_CONGREGATE_IN_TOWN_AFTER_EMERGENCY);
			}
		}
	}
	CHECK_PROTECTION_MARKER(Record);
}

bool32_t Town::IsInStateOfEmergency()
{
	return EmergencyStartTurn != 0 &&
	       GGame::g_game->data.GetGameTurn() - EmergencyStartTurn < GetInfo()->EmergencyDurationInTurns;
}

void Town::SetInStateOfEmergency()
{
	if (EmergencyStartTurn == 0)
	{
		CallAllVillagersToTownEmergency(*this);
		EmergencyStartTurn = GGame::g_game->data.GetGameTurn();
	}
	else
	{
		EmergencyStartTurn = GGame::g_game->data.GetGameTurn();
	}
}

float Town::CalculateInfluence(const MapCoords& pos, int)
{
	float distance = Pos.GetDistance(pos);
	if (distance < GetInfluence())
	{
		return GetInfluence();
	}
	return 0.0f;
}

#ifndef VERSION_BW1W100
float Town::CalculateInfluence(float distance, int unused)
{
	return Influence::CalculateInfluenceOnRange(distance, influence, unused);
}
#endif

int Town::CalculateFoodSpareForWorship()
{
	int spareFood = 0;
	if (GetStoragePit() != NULL)
	{
		const float storedFood = static_cast<float>(GetStoragePit()->GetResource(RESOURCE_TYPE_FOOD));
		spareFood = static_cast<int>(storedFood - stats.FoodReqiredForDinner);
		if (spareFood < 0)
		{
			spareFood = 0;
		}
	}
	return spareFood;
}

uint32_t Town::CalculateActualAmountOfFood()
{
	const int townFood = static_cast<int>(stats.TotalFood);
	uint32_t  availableFood = static_cast<uint32_t>(townFood);
	if (GetStoragePit() != NULL)
	{
		availableFood += GetStoragePit()->GetResource(RESOURCE_TYPE_FOOD);
	}
	else if (TemporaryResourceStorePots[RESOURCE_TYPE_FOOD] != NULL)
	{
		availableFood += TemporaryResourceStorePots[RESOURCE_TYPE_FOOD]->GetResource(RESOURCE_TYPE_FOOD);
	}
	return availableFood;
}

float Town::CalculateFoodNeededForWholeTown()
{
	return GetInfo()->DinnerFoodReserveMultiplier * stats.FoodReqiredForDinner;
}

uint32_t Town::CalculateActualAmountOfWood()
{
	uint32_t availableWood = static_cast<int>(stats.TotalBuildingSiteCost + stats.TotalWood);
	if (GetStoragePit() != NULL)
	{
		availableWood += GetStoragePit()->GetResource(RESOURCE_TYPE_WOOD);
	}
	else if (TemporaryResourceStorePots[RESOURCE_TYPE_WOOD] != NULL)
	{
		availableWood += TemporaryResourceStorePots[RESOURCE_TYPE_WOOD]->GetResource(RESOURCE_TYPE_WOOD);
	}
	return availableWood;
}

float Town::CalculateMaximumWoodNeededForWholeTown()
{
	return max(CalculateActualNumberOfBuildings() / GetInfo()->BuildingsPerWoodReserve, 1.0f) *
	       GetInfo()->MaximumWoodReserve;
}

float Town::CalculateMinimumWoodNeededForWholeTown()
{
	return max(CalculateActualNumberOfBuildings() / GetInfo()->BuildingsPerWoodReserve, 1.0f) *
	       GetInfo()->MinimumWoodReserve;
}

uint32_t Town::CalculateActualNumberOfBuildings()
{
	return AbodeList.count;
}

#if !defined(VERSION_BW1W100)
uint32_t Town::CalculateDesiredNumberOfBuildings()
{
	if (NearestTown != NULL)
	{
		uint32_t actualBuildings = CalculateActualNumberOfBuildings();
		uint32_t neighborBuildings = static_cast<Town*>(NearestTown)->CalculateActualNumberOfBuildings();
		if (neighborBuildings > actualBuildings)
		{
			return neighborBuildings;
		}
		return actualBuildings;
	}
	return CalculateActualNumberOfBuildings();
}
#endif

#ifndef VERSION_BW1W100
uint32_t Town::CalculateActualPopulation()
{
	return GetPopulation();
}

uint32_t Town::CalculateDesiredPopulation()
{
	uint32_t population = CalculateActualPopulation();
	if (NearestTown != NULL)
	{
		uint32_t neighborPopulation = static_cast<Town*>(NearestTown)->CalculateActualPopulation();
		if (neighborPopulation > population)
		{
			return neighborPopulation;
		}
	}
	return population + stats.TotalSpaceLeftInAbodes;
}
#endif

uint32_t Town::CalculateActualNumberOfAbodes()
{
	return stats.NumAbodes;
}

uint32_t Town::CalculateDesiredNumberOfAbodes()
{
	const float capacityBias = 0.001f;
	return static_cast<uint32_t>((stats.GetAverageAbodeSize() + static_cast<float>(stats.NumAbodes) + capacityBias) /
	                             (static_cast<float>(stats.TotalSpaceLeftInAbodes) + capacityBias));
}

uint32_t Town::CalculateActualNumberOfCivicBuildings()
{
	return stats.NumCivicBuildings;
}

uint32_t Town::CalculateDesiredNumberOfCivicBuildings()
{
	return stats.NumPlannedCivicBuildings;
}

uint32_t Town::CalculateActualAmountForSupplyWorship()
{
	StoragePit* storagePit = GetStoragePit();
	if (storagePit != NULL)
	{
		WorshipSite* site = GetWorshipSite();
		if (site != NULL)
		{
			static_cast<void>(site->GetWorshipSpeed());
			const float storedFood = static_cast<float>(storagePit->GetResource(RESOURCE_TYPE_FOOD));
			return static_cast<uint32_t>(storedFood);
		}
	}
	return 0;
}

uint32_t Town::CalculateDesiredAmountForSupplyWorship()
{
	return static_cast<uint32_t>(GetFoodNeededByWorshipSite());
}

void Town::ProcessTownRepairs()
{
	float                 highestRepairDesire = 0.0f;
	Abode*                bestAbode = NULL;
	PlannedMultiMapFixed* bestPlanned = NULL;
	for (PlannedMultiMapFixed* planned = PlannedList.Get(); planned != NULL; planned = planned->next.Get())
	{
		if (!planned->WasConstructed)
		{
			continue;
		}
		float repairDesire = planned->GetDesireToBeRepaired();
		if (repairDesire > highestRepairDesire)
		{
			highestRepairDesire = repairDesire;
			bestPlanned = planned;
		}
	}
	for (Abode* abode = AbodeList.Get(); abode != NULL; abode = abode->next.Get())
	{
		if (abode->GetBuildingSite() != NULL || abode->Damaged)
		{
			continue;
		}
		float repairDesire = abode->GetDesireToBeRepaired();
		if (repairDesire > highestRepairDesire)
		{
			highestRepairDesire = repairDesire;
			bestAbode = abode;
		}
	}
	if (bestAbode != NULL)
	{
		bestAbode->Damaged = true;
		AddBuildingSite(bestAbode);
		return;
	}
	if (bestPlanned != NULL)
	{
		AddBuildingSite(bestPlanned);
	}
}

BuildingSite* Town::GetBestRepairBuildingSite()
{
	float         bestDesire = 0.0f;
	BuildingSite* bestSite = NULL;
	for (LHLinkedNode<BuildingSite*>* node = BuildingSiteList.GetStart(); node != NULL; node = node->next.Get())
	{
		BuildingSite* site = node->payload;
		if (!site->WasConstructed)
		{
			continue;
		}
		const float repairDesire = site->GetDesireToBeRepaired();
		if (repairDesire > bestDesire)
		{
			bestDesire = repairDesire;
			bestSite = site;
		}
	}
	return bestSite;
}

float Town::CalculateDesireForFood()
{
	float actual = static_cast<float>(CalculateActualAmountOfFood()) + RESOURCE_RATIO_EPSILON;
	float need = 1.0f - actual / (CalculateFoodNeededForWholeTown() + RESOURCE_RATIO_EPSILON);
	if (need >= LOW_RESOURCE_WARNING_DESIRE)
	{
		GPlayer* player = GetPlayer();
		if (player != NULL)
		{
			GInterfaceStatus* status = GGame::g_game->MyInterfaceStatus();
			if (player->IsMemberOfThisPlayer(status))
			{
				status->guidance->HelpSpritesLowOnFood(*this, min(need, LOW_RESOURCE_MAXIMUM_STRENGTH) -
				                                                  LOW_FOOD_STRENGTH_OFFSET);
			}
		}
	}
	CLAMP(need, 0.0f, 1.0f);
	return need;
}

float Town::CalculateDesireForWood()
{
	float need = min(GetTotalRawDesire(desire, TOWN_DESIRE_INFO_FOR_ABODES) +
	                     GetTotalRawDesire(desire, TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING) +
	                     GetTotalRawDesire(desire, TOWN_DESIRE_INFO_TO_BUILD) +
	                     GetTotalRawDesire(desire, TOWN_DESIRE_INFO_TO_REPAIR),
	                 3.0f);
	need += (stats.NumDisciples[VILLAGER_DISCIPLE_CRAFTSMAN] + 0.001f) / (stats.NumAdults + 0.001f);
	float actual = static_cast<float>(CalculateActualAmountOfWood());
	float minimum = CalculateMinimumWoodNeededForWholeTown();
	float maximum = CalculateMaximumWoodNeededForWholeTown();
	need += 1.0f - min(actual / minimum, 1.0f);
	need *= 1.0f - min(actual / maximum, 1.0f);
	if (need >= LOW_RESOURCE_WARNING_DESIRE)
	{
		GPlayer* player = GetPlayer();
		if (player != NULL)
		{
			GInterfaceStatus* status = GGame::g_game->MyInterfaceStatus();
			if (player->IsMemberOfThisPlayer(status))
			{
				status->guidance->HelpSpritesLowOnWood(*this, min(need, LOW_RESOURCE_MAXIMUM_STRENGTH) - 1.0f);
			}
		}
	}
	CLAMP(need, 0.0f, 1.0f);
	return need;
}

float Town::CalculateDesireForAbodes()
{
	float adultCapacity = stats.MaxVillagersInAbodes + 0.00001f;
	float crowding = min(stats.NumAdults / adultCapacity, 1.5f);
	float childCapacity = stats.MaxChildrenInAbodes + 0.00001f;
	crowding = max(min(stats.NumChildren / childCapacity, 1.5f), crowding);
	float need = crowding * crowding * crowding * crowding;
	need *= 1.0f - GetRawDesire(TOWN_DESIRE_INFO_TO_BUILD);
	need *= 1.0f - GetDesire(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING);
	CLAMP(need, 0.0f, 1.0f);
	return need;
}

float Town::CalculateDesireForSupplyWorship()
{
	return 0.0f;
}

float Town::CalculateDesireForCivicBuildings()
{
	float need = 0.0f;
	int   population = stats.GetPopulation();
	for (uint32_t i = 0; i < ABODE_NUMBER_LAST; i++)
	{
		if (stats.NumAbodesOfNumber[i] != 0)
		{
			continue;
		}
		TRIBE_TYPE  tribe = tribe_type;
		GAbodeInfo* info = GAbodeInfo::Find(tribe, (ABODE_NUMBER)i);
		if (info->PopulationWhenNeeded > -1 &&
		    (info->PopulationWhenNeeded == 0 || HomelessList.count / (float)GetPopulation() < 0.2f) &&
		    info->PopulationWhenNeeded <= population)
		{
			float shortage =
				0.5f * ((population - info->PopulationWhenNeeded + 0.001f) / (info->PopulationWhenNeeded + 0.001f));
			need += shortage + 0.5f;
		}
	}
	return min(need, 1.0f);
}

float Town::CalculateDesireForChildren()
{
	float childDesire = 1.0f;
	float foodNeed = min(GetRawDesire(TOWN_DESIRE_INFO_FOR_FOOD), 1.0f);
	if (foodNeed > 0.0f)
	{
		childDesire *= 1.0f - foodNeed;
	}
	const float childCapacityWeight = stats.NumChildren < stats.MaxChildrenInAbodes ? 1.0f : 0.0f;
	const float adultCapacityWeight = stats.NumAdults < stats.MaxVillagersInAbodes ? 1.0f : 0.5f;
	const float protectionDesire = max(GetDesire(TOWN_DESIRE_INFO_FOR_PROTECTION), 0.0f);
	const float mercyDesire = max(GetDesire(TOWN_DESIRE_INFO_FOR_MERCY), 0.0f);
	const float safetyWeight = (1.0f - mercyDesire) * (1.0f - protectionDesire);
	const float alignmentWeight = 0.5f;
	const float alignmentAdjustment =
		GetPlayer() != NULL ? POWER(GetPlayer()->GetAlignmentValue(), 3) * alignmentWeight : 0.0f;
	childDesire = (1.0f + alignmentAdjustment) * GetTribalPower(TRIBE_TYPE_INDIAN) * safetyWeight *
	              adultCapacityWeight * childCapacityWeight * childDesire;
	if (creche == NULL || creche->IsFunctional() != true)
	{
		const float nonfunctionalCrecheWeight = 0.5f;
		childDesire *= nonfunctionalCrecheWeight;
	}
	CLAMP(childDesire, 0.0f, 1.0f);
	return childDesire;
}

#ifndef VERSION_BW1W100
float Town::CalculateChildCrowding()
{
	return (stats.NumChildren + 0.001f) / (stats.MaxChildrenInAbodes + 0.001f);
}
#endif

float Town::CalculateDesireToBuild()
{
	float need = 0.0f;
	for (LHLinkedNode<BuildingSite*>* node = BuildingSiteList.GetStart(); node != NULL; node = node->next.Get())
	{
		need += node->payload->GetDesireForVillagers();
	}
	return min(1.0f, need);
}

float Town::CalculateDesireForRain()
{
	return 0.0f;
}

float Town::CalculateDesireForSun()
{
	return 0.0f;
}

float Town::CalculateDesireToRepair()
{
	float need = 0.0f;
	for (Abode* abode = AbodeList.Get(); abode != NULL; abode = abode->next.Get())
	{
		need += abode->GetDesireToBeRepaired();
	}
	for (PlannedMultiMapFixed* planned = PlannedList.Get(); planned != NULL; planned = planned->next.Get())
	{
		need += planned->GetDesireToBeRepaired();
	}
	return min(1.0f, need);
}

float Town::CalculateDesireToSupplyWorkshop()
{
	return 0.0f;
}

float Town::CalculateDesireForWonder()
{
	float belief = GetBeliefInPlayer(GetPlayer());
	float otherNeeds = GetDesire(TOWN_DESIRE_INFO_FOR_ABODES);
	otherNeeds += GetDesire(TOWN_DESIRE_INFO_FOR_WOOD);
	otherNeeds += GetDesire(TOWN_DESIRE_INFO_FOR_FOOD);
	const float needPenalty = min(otherNeeds * 0.5f, 0.5f);
	return (1.0f - needPenalty) * belief;
}

float Town::CalculateDesireForPlaytime()
{
	const uint32_t playtimeStartTurn = 4000;
	const bool32_t needsBelowActionThresholds =
		GetDesire(TOWN_DESIRE_INFO_FOR_FOOD) <
			desire.GetInfo(TOWN_DESIRE_INFO_FOR_FOOD)->DesireTriggersVillagerAction &&
		GetDesire(TOWN_DESIRE_INFO_FOR_WOOD) <
			desire.GetInfo(TOWN_DESIRE_INFO_FOR_WOOD)->DesireTriggersVillagerAction &&
		GetDesire(TOWN_DESIRE_INFO_FOR_ABODES) <
			desire.GetInfo(TOWN_DESIRE_INFO_FOR_ABODES)->DesireTriggersVillagerAction &&
		GetDesire(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING) <
			desire.GetInfo(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING)->DesireTriggersVillagerAction &&
		GetDesire(TOWN_DESIRE_INFO_TO_BUILD) < desire.GetInfo(TOWN_DESIRE_INFO_TO_BUILD)->DesireTriggersVillagerAction;
	if (!needsBelowActionThresholds)
	{
		return 0.0f;
	}
	if (GGame::g_game->data.GetGameTurn() > playtimeStartTurn)
	{
		return 0.1f;
	}
	return 0.0f;
}

float Town::CalculateDesireForProtection()
{
	return OtherInteractionTotal;
}

float Town::CalculateDesireForMercy()
{
	return OwnerInteractionTotal;
}

float Town::CalculateDesireForRelaxation()
{
	float       visualTime = GGameInfo::Info.GetVisualTime();
	float       skyType = LH3DSky::Time2SkyType(visualTime);
	float       beforeDusk = GGameInfo::Info.GetIndexBeforeDusk(GetInfo()->RelaxationTimeBeforeDusk * 0.5f,
	                                                            GetInfo()->RelaxationTimeBeforeDusk * 0.5f);
	const float daylightWeight = max(static_cast<float>(SKY_TYPE_DUSK) - skyType, 0.0f);
	float       relaxationDesire = beforeDusk * daylightWeight;
	CLAMP(relaxationDesire, 0.1f, 1.0f);
	return relaxationDesire;
}

float Town::CalculateDesireForSleep()
{
	float visualTime = GGameInfo::Info.GetVisualTime();
	float skyType = LH3DSky::Time2SkyType(visualTime);
	float beforeDusk = GGameInfo::Info.GetIndexBeforeDusk(1.0f, 0.0f);
	float sleepSignal = skyType + beforeDusk - GetInfo()->SleepDesireThreshold;
	float sleepDesire = max(sleepSignal, 0.0f);
	return POWER(sleepDesire, 2);
}

void Town::Draw()
{
	DrawTownArtifacts();
}

void Town::DrawTownArtifacts()
{
	FOREACH_LH_LIST_HEAD(TownArtifact, artifact, ArtifactList)
	{
		artifact->Draw();
	}
}

void Town::SendNeededWorshipers()
{
	int needed = GetWorshipersNeeded(true, false, NULL);
	if (needed > 0)
	{
		AdjustWorshipersWorshipping(needed, true, 0);
	}
}
