#include "GameTimeConstants.h"
#include "Villager.h"

#include <windows.h>

#include "ArrivePos.h"
#include "FishFarm.h"
#include "GameInfo.h"
#include "Rand.h"
#include "Town.h"
#include "VillagerInfo.h"

bool32_t Villager::FishermanLookForWater()
{
	if (GetTown() != NULL)
	{
		float     score = 0.0f;
		FishFarm* fishFarm = GetTown()->FindBestFishFarm(this, &score);
		if (fishFarm != NULL)
		{
			VillagerBecomesFisherman(fishFarm);
			return true;
		}
	}
	return false;
}

#ifndef VERSION_BW1W100
bool32_t Villager::VillagerBecomesFisherman()
{
	if (FishermanLookForWater() == true)
	{
		MapCoords pos = ((FishFarm*)TargetThing)->GetRandomFishFarmPos();
		FishFarm* fishFarm = (FishFarm*)TargetThing;
		return SetupMoveToOnFootpath(*fishFarm, pos, VILLAGER_STATE_FISHERMAN_ARRIVES_AT_FISHING) != false;
	}
	return false;
}
#endif

bool32_t Villager::VillagerBecomesFisherman(FishFarm* fish_farm)
{
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	TargetThing = fish_farm;
	ArrivePos pos(((FishFarm*)TargetThing)->GetArrivePos());
	SetupMoveToOnFootpath(*(FishFarm*)TargetThing, pos, VILLAGER_STATE_FISHERMAN_ARRIVES_AT_FISHING);
	return true;
}

bool32_t Villager::FishermanArrivesAtFishing()
{
	FishFarm* fishFarm = (FishFarm*)TargetThing;
	if (!IsAtValidFishingPos())
	{
		MapCoords arrivePos = fishFarm->GetArrivePos();
		SetupMoveToOnFootpath(*fishFarm, arrivePos, VILLAGER_STATE_FISHERMAN_ARRIVES_AT_FISHING);
		return true;
	}
	if (Pos == fishFarm->GetArrivePos())
	{
		MapCoords fishingPos = fishFarm->GetRandomFishFarmPos();
		SetupMoveToPos(fishingPos, VILLAGER_STATE_FISHERMAN_ARRIVES_AT_FISHING);
		return true;
	}
	PlayAnimThenSetState(VILLAGER_STATE_FISHING, 1);
	return true;
}

bool32_t Villager::IsAtValidFishingPos()
{
	FishFarm* fishFarm = (FishFarm*)TargetThing;
	if (Pos.MapX() == fishFarm->Pos.MapX() && Pos.MapZ() == fishFarm->Pos.MapZ())
	{
		return true;
	}
	return false;
}

bool32_t Villager::Fishing()
{
	if (IsReadyForNewAnimation(1))
	{
		LivingAction& animation = action;
		animation.TurnsSinceStateChange = 0;
		FishFarm* fishFarm = (FishFarm*)TargetThing;
		if (GAME_RAND(98, fishFarm->villagers.count) == 0.0f)
		{
			float seasonMultiplier[SEASON_LAST] = {1.0f, 0.9f, 0.7f, 0.6f};
			float catchAmount = GetInfo()->MaxFoodCarried * 0.25f;
			float food = min(GetFoodCapacity(), catchAmount * seasonMultiplier[GGameInfo::Info.GetSeason()]);
			food = (uint32_t)(food * GetTribalPower(TRIBE_TYPE_NORSE));
			if (food != 0.0f)
			{
				PickupFood(food);
			}
			if (GetFoodCapacity() < food || GetFoodCapacity() == 0)
			{
				return GotoStoragePitForDropOff();
			}
		}
	}
	return true;
}

bool32_t Villager::EnterFishing(unsigned char new_state, unsigned char old_state)
{
	if (!IsStateEntryFunctionSameAs(new_state, old_state) && GetTown() != NULL)
	{
		FishFarm* fishFarm = (FishFarm*)TargetThing;
		if (!fishFarm->villagers.IsThisInList(this))
		{
			fishFarm->AddFisherman(this);
		}
	}
	return true;
}

bool32_t Villager::ExitFishing(unsigned char state)
{
	if (!IsStateExitFunctionSameAs((VILLAGER_STATES)state))
	{
		if (TargetThing != NULL && ((FishFarm*)TargetThing)->IsAvailable())
		{
			GetTown();
			((FishFarm*)TargetThing)->RemoveFisherman(this);
		}
		TargetThing = NULL;
	}
	return true;
}
