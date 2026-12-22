#include "TimerConstants.h"
#include "MapCellConstants.h"
#include "MapCoords.h"
#include "GameTimeConstants.h"
#include "Villager.h"

#include "chlasm/GStates.h"

#include "Rand.h"
#include "VillagerInfo.h"
#include "VillagerStateTableInfo.h"
#include "Abode.h"
#include "StoragePit.h"
#include "Town.h"
#include "Game.h"
#include "GameInfo.h"
#include "SoundTag.h"
#include "AbodeInfo.h"
#include "Utils.h"
#include "GameStats.h"
#include "Player.h"
#include "TribeInfo.h"
#include "WinCondition.h"
#include "SafeDisc.h" /* For SafeDiscMarker, SafeDiscRecord */

#if defined(VERSION_BW1W100) || defined(VERSION_BW1W110) || defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 1)
#endif

// BW1W120 00762220 BW1M119 015914f0
Villager* ChildBorn(Villager& mother);

#if defined(VERSION_BW1W100)
static SafeDiscRecord Record = {
	/* Seed */ {{0x59, 0x53, 0x7b, 0x47, 0x69, 0x20, 0x0f, 0x47, 0xb2, 0x32, 0x87, 0x8e,
                 0xeb, 0xf6, 0x1e, 0xd6, 0x65, 0x4d, 0xed, 0x1d, 0xbd, 0xa0, 0x68, 0x65}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x6a, // runtime value
	/* Unk1 */ {0x47, 0x5f, 0xf4, 0xc9, 0x9a, 0xda, 0x3b, 0x20, 0xfe, 0x45, 0x83, 0x7b, 0x41, 0xd1, 0xca, 0xd2,
                0x94, 0x4c, 0x12, 0xcc, 0xe4, 0xe8, 0x59, 0xf3, 0x3a, 0x43, 0xa1, 0xba, 0xde, 0xf1, 0xe8},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x60, 0x97, 0x24, 0xf3, 0x04, 0xb4, 0xd4, 0x60, 0x89, 0xf4, 0x0b, 0xad, 0x53, 0xfd, 0x62, 0x65},
	/* ANext */ 0xddac424d,    // runtime value
	/* BWrapVA */ 0x24f62546,  // runtime value
	/* CDesc */ 0x6c9b2c9b,    // runtime value
	/* DRuntime */ 0xb2f4bf08, // runtime value
	/* EStatic */ 0xfb0b23b1,
	/* FStatic */ 0x4286770a,
	/* Cookie */ {0x0d, 0xa2, 0xf5, 0xc2, 0x6c}, // runtime value
	/* Pad3 */ 0x00,
};
#elif defined(VERSION_BW1W110)
static SafeDiscRecord Record = {
	/* Seed */ {{0x85, 0x11, 0xe0, 0x59, 0x85, 0x24, 0x61, 0x59, 0x5a, 0x94, 0xbd, 0xb3,
                 0x1f, 0x54, 0xd5, 0x0d, 0x15, 0x46, 0x80, 0x67, 0x99, 0x57, 0x60, 0xc1}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xa6, // runtime value
	/* Unk1 */ {0x7a, 0x20, 0x75, 0x29, 0x8c, 0x00, 0xcf, 0xac, 0x8d, 0xf0, 0x28, 0x33, 0xaf, 0xc0, 0x82, 0xb6,
                0xc0, 0xa0, 0xdc, 0xac, 0xb2, 0xb5, 0x36, 0xb7, 0xe2, 0x60, 0x90, 0x78, 0xa5, 0x1b, 0xea},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0xc3, 0xce, 0x81, 0x64, 0x57, 0xfd, 0x98, 0x0d, 0x17, 0xff, 0x70, 0x00, 0x92, 0x49, 0x46, 0xaf},
	/* ANext */ 0xdcd65a89,    // runtime value
	/* BWrapVA */ 0xb9fc363e,  // runtime value
	/* CDesc */ 0x1354f263,    // runtime value
	/* DRuntime */ 0x6d9af446, // runtime value
	/* EStatic */ 0x00000000,
	/* FStatic */ 0x22394e82,
	/* Cookie */ {0x07, 0xd9, 0xa1, 0x7a, 0x8c}, // runtime value
	/* Unk3 */ {0xea, 0x81, 0xd4, 0x5f, 0x07, 0x41, 0x53, 0xca},
};
#elif defined(VERSION_BW1W120)
static SafeDiscRecord Record = {
	/* Seed */ {{0x8b, 0xc2, 0x6b, 0xff, 0xac, 0x50, 0x10, 0xf4, 0x27, 0x14, 0x87, 0x0b,
                 0x4d, 0x28, 0x1b, 0xe8, 0x77, 0x3c, 0x80, 0xdd, 0x9f, 0x50, 0x09, 0xd1}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xc2,
	/* Unk1 */ {0x64, 0xb6, 0xc6, 0xeb, 0x78, 0x3f, 0xba, 0x13, 0x9d, 0xb4, 0xaf, 0x3a, 0xa1, 0x2d, 0xa3, 0x5c,
                0xb5, 0xaa, 0x98, 0x00, 0x00, 0x00, 0x00, 0xc5, 0x58, 0x97, 0x8f, 0xae, 0xdd, 0xd8, 0x81, 0xd7,
                0xf1, 0x41, 0x75, 0x10, 0xb2, 0xc6, 0x03, 0x70, 0xc7, 0x77, 0x6a, 0x21, 0x1a, 0x36, 0x5e, 0x4a,
                0x2e, 0xbf, 0x53, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xcb, 0xdd, 0xde, 0xc7, 0x99,
                0x85, 0x8a, 0x5c, 0x83, 0x72, 0xd2, 0x15, 0x56, 0xdc, 0x3b, 0xea, 0x30, 0xa7, 0x01, 0x0d, 0x30,
                0xa7, 0x01, 0x0d, 0x58, 0xbb, 0x8e, 0x02, 0x82, 0xcf, 0x37, 0xf6},
	/* Pad */ {0x00000000, 0x00000000, 0x00000000},
};
#elif defined(VERSION_BW1W130)
static SafeDiscRecord Record = {
	/* Seed */ {{0x23, 0xcb, 0x93, 0xff, 0x33, 0x04, 0xbd, 0x84, 0xb8, 0x56, 0x22, 0x7b,
                 0x73, 0xad, 0x51, 0x09, 0x2a, 0x04, 0x72, 0x8e, 0xe3, 0x5a, 0x9c, 0x13}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x98,
	/* Unk1 */ {0xb1, 0xbe, 0x98, 0x51, 0x08, 0xdb, 0x1d, 0x0a, 0x4f, 0xf5, 0xa2, 0xc2, 0xb5, 0x07, 0x26, 0x7b,
                0x0c, 0x20, 0xab, 0x00, 0x00, 0x00, 0x00, 0x03, 0x73, 0x74, 0x34, 0xeb, 0xb9, 0x6c, 0xb5, 0xa3,
                0x10, 0x89, 0x3a, 0x20, 0x58, 0x3a, 0x04, 0x7b, 0xac, 0x6d, 0xbf, 0x13, 0xbe, 0xb5, 0x44, 0xcb,
                0x14, 0x56, 0xc8, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2a, 0xed, 0x32, 0x08, 0xb7,
                0xb9, 0xa0, 0xe2, 0x05, 0x72, 0xee, 0x5b, 0xf5, 0x08, 0x9f, 0x04, 0x1b, 0x1d, 0xc4, 0xe6, 0x1b,
                0x1d, 0xc4, 0xe6, 0xd2, 0x73, 0xe6, 0x6b, 0x8b, 0xca, 0x00, 0xef},
	/* Pad */ {0x00000000, 0x00000000, 0x00000000},
};
#elif defined(VERSION_BW1WCI)
static SafeDiscRecord Record = {
	/* Seed */ {{0x55, 0x4e, 0xdb, 0x5c, 0xfd, 0x35, 0x52, 0x5c, 0x82, 0x51, 0x33, 0xb9,
                 0x5f, 0x02, 0xe6, 0x16, 0x55, 0x39, 0x6d, 0x73, 0xa9, 0x87, 0x48, 0xd0}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x56,
	/* Unk1 */ {0x24, 0xff, 0x89, 0xa9, 0x72, 0xda, 0xe6, 0xfc, 0xd0, 0xa5, 0x43, 0x53, 0x0f, 0x91, 0xa0, 0xa7,
                0x5d, 0x6c, 0xfd, 0xd4, 0x66, 0x82, 0x5a, 0xf1, 0x12, 0x55, 0xb7, 0xcc, 0x14, 0x5d, 0x13, 0x00,
                0x00, 0x00, 0x00, 0x90, 0xd8, 0x18, 0xce, 0xa5, 0x33, 0x90, 0x2a, 0xfa, 0x81, 0x6b, 0x87, 0x90,
                0x37, 0xac, 0x03, 0xa5, 0x1e, 0x22, 0x41, 0x59, 0x84, 0xca, 0x9d, 0x38, 0xba, 0xd8, 0xfa, 0xc9,
                0x55, 0xd7, 0x57, 0x10, 0x00, 0x00, 0x00, 0x74, 0x69, 0xf5, 0xe1, 0xbb, 0xec, 0x3c, 0x8e, 0x0b,
                0x81, 0x92, 0x63, 0xce, 0x25, 0xc2, 0xcf, 0x9b, 0x83, 0x7c, 0xbd, 0x90, 0x47, 0xba, 0x8b},
	/* Pad */ {0x00000000, 0x00000000},
};
#endif

#ifndef VERSION_BW1W100
// BW1W120 00761c00 BW1M119 01592550
bool32_t Villager::HousewifeLookForWork()
{
	return GetAbode() != NULL;
}
#endif

// BW1W120 00761c10 BW1M119 015924b0
bool32_t Villager::HousewifeAtHome()
{
	if (Flags & VILLAGER_FLAG_AT_HOME)
	{
		if (CheckNeededToMakeDinner() == 1)
		{
			return true;
		}
		if (CheckNeededForHouseWork() == 1)
		{
			return true;
		}
	}
	return false;
}

// BW1W120 00761c40 BW1M119 015923e0
bool32_t Villager::CheckNeededForHouseWork()
{
	if (GetAbode()->IsEnoughFoodForDinner() != 1)
	{
		SetTopState(VILLAGER_STATE_HOUSEWIFE_GOTO_STORAGE_PIT);
		return true;
	}
	if (Flags & VILLAGER_FLAG_AT_HOME)
	{
		TurnsUntilNextStateChange = 5;
		SetTopState(VILLAGER_STATE_HOUSEWIFE_DOES_HOUSEWORK);
		return true;
	}
	return false;
}

// BW1W120 00761c90 BW1M119 015922e0
bool32_t Villager::CheckNeededToMakeDinner()
{
	Villager* villager = GetAbode()->villagers.head;
	while (villager != NULL)
	{
		if (villager->IsHungry())
		{
			if (villager->Flags & VILLAGER_FLAG_AT_HOME)
			{
				return HousewifeMakeDinner();
			}
			return GoHome();
		}
		villager = villager->next;
	}
	return false;
}

// BW1W120 00761ce0 BW1M119 015921f0
bool32_t Villager::HousewifeGotoStoragePit()
{
	if (GetStoragePit() != NULL && GetStoragePit()->IsFunctional() && GetAbode()->IsEnoughFoodForDinner() != 1)
	{
		SetupMoveToOnFootpath(*GetStoragePit(), GetStoragePit()->GetArrivePos(),
		                      VILLAGER_STATE_HOUSEWIFE_ARRIVES_AT_STORAGE_PIT);
		return true;
	}
	GoHome();
	return true;
}

// BW1W120 00761d60 BW1M119 01592000
bool32_t Villager::HousewifeArrivesAtStoragePit()
{
	StoragePit* storagePit = GetStoragePit();
	if (storagePit == NULL || storagePit->IsFunctional() != 1)
	{
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		return true;
	}
	if (!IsEnoughFoodInStoragePitForDinner())
	{
		SetTopState(VILLAGER_STATE_HOUSEWIFE_GOSSIPS_AROUND_STORAGE_PIT);
		TurnsUntilNextStateChange = 1;
		return HousewifeGossipsAroundStoragePit();
	}
	uint32_t amount = GetAmountOfFoodRequiredForMeal();
	if (GetAbode() != NULL)
	{
		amount = GetAbode()->CalculateFoodNeededForDinner();
	}
	if (amount > storagePit->GetResource(RESOURCE_TYPE_FOOD))
	{
		SetTopState(VILLAGER_STATE_HOUSEWIFE_GOSSIPS_AROUND_STORAGE_PIT);
		TurnsUntilNextStateChange = 1;
		return HousewifeGossipsAroundStoragePit();
	}
	if (amount > 0)
	{
		return ArrivesAtStoragePitForResource(RESOURCE_TYPE_FOOD, amount,
		                                      VILLAGER_STATE_HOUSEWIFE_PICKUP_FROM_STORAGE_PIT,
		                                      VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	}
	if (ResourceHeld[RESOURCE_TYPE_FOOD] != 0)
	{
		SetupMoveToOnFootpath(*storagePit, storagePit->GetArrivePos(),
		                      VILLAGER_STATE_HOUSEWIFE_PICKUP_FROM_STORAGE_PIT);
		return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 00761ea0 BW1M119 01591f20
bool32_t Villager::HousewifePickupFromStoragePit()
{
	if (ResourceHeld[RESOURCE_TYPE_FOOD] != 0 && GetAbode() != NULL)
	{
		SetupMoveToOnFootpath(*GetAbode(), GetAbode()->GetArrivePos(), VILLAGER_STATE_HOUSEWIFE_RETURN_HOME_WITH_FOOD);
		return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 00761f10 BW1M119 01591e50
bool32_t Villager::HousewifeReturnHomeWithFood()
{
	if (ArrivesHome() == 1)
	{
		GetAbode()->AddResource(RESOURCE_TYPE_FOOD, (short)DropFood(0), NULL, false, NULL, 0);
	}
	return true;
}

// BW1W120 00761f60 BW1M119 01591da0
bool32_t Villager::HousewifeMakeDinner()
{
	if (GetAbode()->IsEnoughFoodForDinner() == 1)
	{
		SetTopState(VILLAGER_STATE_HOUSEWIFE_SERVES_DINNER);
		return true;
	}
	SetTopState(VILLAGER_STATE_HOUSEWIFE_GOTO_STORAGE_PIT);
	return true;
}

// BW1W120 00761fa0 BW1M119 01591d10
bool32_t Villager::HousewifeServesDinner()
{
	TurnsUntilNextStateChange = (int16_t)GetInfo()->HousewifeWaits;
	SetTopState(VILLAGER_STATE_HOUSEWIFE_CLEARS_AWAY_DINNER);
	return true;
}

// BW1W120 00761fc0 BW1M119 01591c70
bool32_t Villager::HousewifeClearsAwayDinner()
{
	TurnsUntilNextStateChange--;
	if (TurnsUntilNextStateChange == 0)
	{
		EatFoodHeld();
		SetTopState(VILLAGER_STATE_GO_HOME);
	}
	return true;
}

// BW1W120 00761ff0 BW1M119 01591bd0
bool32_t Villager::HousewifeDoesHousework()
{
	if (CheckNeededForSpecial() != 1)
	{
		TurnsUntilNextStateChange--;
		if (TurnsUntilNextStateChange == 0)
		{
			GoHome();
		}
	}
	return true;
}

// BW1W120 00762020 BW1M119 015918f0
bool32_t Villager::HousewifeGossipsAroundStoragePit()
{
	TurnsUntilNextStateChange--;
	if (TurnsUntilNextStateChange > 0)
	{
		return true;
	}
	if (GetStoragePit() == NULL || GetStoragePit()->IsFunctional() != 1)
	{
		GoHome();
	}
	if (GetAmountOfFoodRequiredForMeal() < GetStoragePit()->GetResource(RESOURCE_TYPE_FOOD))
	{
		SetTopState(VILLAGER_STATE_HOUSEWIFE_GOTO_STORAGE_PIT);
		return HousewifeGotoStoragePit();
	}
	if (CheckNeededForSpecial() == 1)
	{
		return true;
	}
	MapCoords pos = GetStoragePit()->Pos;
	float     angle = (GAME_FLOAT_RAND(271, TWO_PI));
	float     dist = (GAME_FLOAT_RAND(272, MetresPerMapCell * 0.5f)) + GetStoragePit()->Get2DRadius();
	pos += GUtils::GetPosFromAngle(angle, dist);
	if (!pos.Collide((COLLIDE_TYPE)(COLLIDE_TYPE_WATER | COLLIDE_TYPE_FIXED | COLLIDE_TYPE_OFF_MAP)))
	{
		SetupMoveToOnFootpath(*GetStoragePit(), pos, VILLAGER_STATE_HOUSEWIFE_GOSSIPS_AROUND_STORAGE_PIT);
	}
	TurnsUntilNextStateChange = (int16_t)((double)GetInfo()->HousewifeGossipTime + food * 10.0f);
	return true;
}

// BW1W120 007621a0 BW1M119 01591780
bool32_t Villager::HousewifeStartsGivingBirth()
{
	is_pregnant = 0;
	TurnsUntilNextStateChange =
		(int16_t)(GAME_RAND(288, (uint32_t)GGameInfo::Info.TurnsPerDay) + GGameInfo::Info.TurnsPerDay * 0.25f + 1.0f);
	SetTopState(VILLAGER_STATE_HOUSEWIFE_GIVING_BIRTH);
	return HousewifeGivingBirth();
}

Villager* ChildBorn(Villager& mother)
{
	uint32_t             roll = GAME_RAND(305, 100);
	SEX_TYPE             sex = (float)roll <= (float)mother.GetInfo()->BoyGirlChance ? SEX_MALE : SEX_FEMALE;
	const GVillagerInfo* info = mother.GetInfo();
	if (sex == SEX_MALE)
	{
		info = GVillagerInfo::Find(mother.GetTribe()->type,
		                           (VILLAGER_NUMBER)(GAME_RAND(311, VILLAGER_NUMBER_LAST - VILLAGER_NUMBER_FORESTER) +
		                                             VILLAGER_NUMBER_FORESTER));
		if (info == NULL)
		{
			info = mother.GetInfo();
		}
	}
	Villager* child = Villager::Create(mother.Pos, info, 1, mother.IsSkeleton());
	if (child != NULL)
	{
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
		if (GGame::g_game->IsMultiplayerGame() && mother.GetPlayer() != NULL)
		{
			std::map<int, WinCondition>::iterator it = mother.GetPlayer()->Conditions.find(WC_VILLAGERS_BORN_IN_TOWN);
			if (it != mother.GetPlayer()->Conditions.end())
			{
				it->second.Add(1);
			}
		}
#endif
		if (mother.GetAbode() != NULL)
		{
			mother.GetAbode()->AddVillagerToAbode(child);
		}
		else if (mother.GetTown() != NULL)
		{
			mother.GetTown()->AddVillagerToTown(child);
		}
		else if (GGame::g_game->GameLists.VillagersWithoutTown.Find(child) == NULL)
		{
			GGame::g_game->GameLists.VillagersWithoutTown.AddToFirst(child);
		}
		child->mother = &mother;
		if (mother.GetPlayer() != NULL)
		{
			mother.GetPlayer()->GetStats()->TotalBirths++;
		}
		if (mother.IsPoisoned())
		{
			child->SetPoisoned(true);
		}
		child->ChildDecideWhatToDo();
	}
	CHECK_PROTECTION_MARKER(Record);
	return child;
}

// BW1W120 00762430 BW1M119 01591410
bool32_t Villager::HousewifeGivingBirth()
{
	TurnsUntilNextStateChange--;
	if (TurnsUntilNextStateChange == 0)
	{
		Villager* child = ChildBorn(*this);
		if (child != NULL)
		{
			SoundTag::Create(child->Pos, SoundTag::GetRandomSample(LH_SAMPLE_G_BABYCRY_01, 10), false, 2, 0, false,
			                 true, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
		}
		SetTopState(VILLAGER_STATE_HOUSEWIFE_GIVEN_BIRTH);
	}
	return true;
}

// BW1W120 007624a0 BW1M119 015913b0
bool32_t Villager::HousewifeGivenBirth()
{
	is_pregnant = 0;
	return GoHome();
}

#ifndef VERSION_BW1W100
bool32_t Villager::HousewifeStartPicketing()
{
	return true;
}
#endif

// BW1W120 007624c0 BW1M119 01591200
bool32_t Villager::WillHousewifeGetPregnant(Villager* villager)
{
	Abode* abode = GetAbode();
	if (IsPregnant() || GetTown() == NULL || abode == NULL || !IsSexuallyActive())
	{
		return false;
	}
	float    significance = GetTown()->desire.GetDesireSignificanceToVillager(TOWN_DESIRE_INFO_FOR_CHILDREN);
	uint32_t children = abode->ChildCount;
	for (Villager* abodeVillager = abode->villagers.head; abodeVillager != NULL; abodeVillager = abodeVillager->next)
	{
		if (abodeVillager->IsPregnant() == true)
		{
			children++;
		}
	}
	if (significance > 0.0f && abode->GetInfo()->MaxChildrenInAbode > children)
	{
		return true;
	}
	return false;
}

// BW1W120 00762570 BW1M119 01591170
bool32_t Villager::HousewifeGetsPregnant(Villager* villager)
{
	is_pregnant = (int16_t)GetInfo()->TimePregnantFor;
	if (!(Flags & VILLAGER_FLAG_AT_HOME))
	{
		return GoHome();
	}
}

#ifndef VERSION_BW1W100
// BW1W120 007625a0 BW1M119 01591090
bool32_t Villager::HousewifeCalledToMakeDinner()
{
	uint32_t result = GVillagerStateTableInfo::GetInfo()[GetFinalState()].CalledToMakeDinner;
	if (result == 0)
	{
		if ((Flags & VILLAGER_FLAG_AT_HOME) == VILLAGER_FLAG_AT_HOME)
		{
			SetTopState(VILLAGER_STATE_HOUSEWIFE_MAKE_DINNER);
		}
		else
		{
			GoHome();
		}
	}
	return result;
}

// BW1W120 00762600 BW1M119 01590fa0
bool32_t Villager::HousewifeAskForMeal()
{
	Villager* villager = GetAbode()->villagers.head;
	while (villager != NULL)
	{
		if (villager == this)
		{
			SetTopState(VILLAGER_STATE_HOUSEWIFE_MAKE_DINNER);
		}
		else if (villager->HousewifeCalledToMakeDinner() != 2)
		{
			TurnsUntilNextStateChange = (int16_t)GetInfo()->waitForDinner;
			SetTopState(VILLAGER_STATE_WAIT_FOR_DINNER);
			return true;
		}
		villager = villager->next;
	}
	return false;
}

// BW1W120 00762670 BW1M119 01590f60
bool32_t Villager::CheckSatisfyForChildren()
{
	return 0;
}
#endif
