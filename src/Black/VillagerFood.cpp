#include "GameTimeConstants.h"
#include "Villager.h"

#include <windows.h> /* For min */

#include "Abode.h"
#include "Player.h"
#include "StoragePit.h"
#include "Town.h"
#include "Utils.h"
#include "VillagerInfo.h"
#include "VillagerStateTableInfo.h"

bool32_t Villager::ShowPoisoned()
{
	if (Flags & VILLAGER_FLAG_AT_HOME)
	{
		MapCoords pos = FindPosOutsideAbode(NULL);
		SetupMoveToWithHug(pos, VILLAGER_STATE_SHOW_POISONED);
	}
	PlayAnimThenSetState(VILLAGER_STATE_DECIDE_WHAT_TO_DO, 1);
	return true;
}

bool32_t Villager::ChangeStateToFindFoodToEat()
{
	uint32_t        foodRequired = GetAmountOfFoodRequiredForMeal();
	VILLAGER_STATES eatState =
		(Flags & VILLAGER_FLAG_AT_HOME) ? VILLAGER_STATE_EAT_FOOD_AT_HOME : VILLAGER_STATE_EAT_FOOD;
	if (foodRequired == 0)
	{
		SetTopState(eatState);
		return true;
	}
	if (GetAbode() != NULL && GetAbode()->IsFunctional())
	{
		Abode*  abode = GetAbode();
		int16_t foodHeld = ResourceHeld[RESOURCE_TYPE_FOOD];
		if (abode->GetResource(RESOURCE_TYPE_FOOD) + foodHeld >= foodRequired)
		{
			SetTopState((Flags & VILLAGER_FLAG_AT_HOME) ? VILLAGER_STATE_EAT_FOOD_AT_HOME : VILLAGER_STATE_GO_HOME);
			return true;
		}
	}
	if (GetStoragePit() != NULL && GetStoragePit()->IsFunctional())
	{
		if (GetStoragePit()->GetResource(RESOURCE_TYPE_FOOD) >= foodRequired)
		{
			SetTopState(VILLAGER_STATE_GOTO_STORAGE_PIT_FOR_FOOD);
			return true;
		}
	}
	else
	{
		MapCoords dropoffPos = GetResourceDropoffPos(RESOURCE_TYPE_FOOD);
		if (!dropoffPos.IsCloseToEqual(Pos, 0.0f))
		{
			SetupMoveToWithHug(dropoffPos, VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_FOOD);
			return true;
		}
	}
	if (ResourceHeld[RESOURCE_TYPE_FOOD] != 0)
	{
		SetTopState(eatState);
		return true;
	}
	return false;
}

float Villager::CalculateLifeDesire()
{
	return 1.0 - GetLife();
}

bool32_t Villager::CheckHungryAtHome()
{
	return true;
}

float Villager::GetDesireToPickupFood()
{
	const GVillagerInfo* villagerInfo = (const GVillagerInfo*)info;
	if (ResourceHeld[RESOURCE_TYPE_FOOD] < (int16_t)villagerInfo->FoodReqiredForDinner)
		return 1.0f - (float)ResourceHeld[RESOURCE_TYPE_FOOD] / (float)villagerInfo->FoodReqiredForDinner;
	return 0.0f;
}

float Villager::GetDesireForFood()
{
	return GetFoodDesireFromFood(food);
}

float Villager::GetFoodDesireFromFood(float food_amount)
{
	return 1.0f - POWER(min(food_amount, 1.0f), 3);
}

float Villager::GetDesireForLife()
{
	return GetLifeDesireFromLife(GetLife());
}

float Villager::GetLifeDesireFromLife(float life)
{
	const GVillagerInfo* villagerInfo = (const GVillagerInfo*)info;
	float minLife = (villagerInfo->DamageThresholdToGoHome < life) ? villagerInfo->DamageThresholdToGoHome : life;
	float t = (life - minLife) / (1.0f - villagerInfo->DamageThresholdToGoHome);
	return 1.0f - t * t;
}

uint32_t Villager::GetAmountOfFoodRequiredForMeal()
{
#ifdef VERSION_BW1W100
	uint32_t wanted = GetAmountOfFoodToEat();
#else
	int wanted = GetAmountOfFoodToEat();
#endif
	return max(wanted - ResourceHeld[RESOURCE_TYPE_FOOD], 0);
}

uint32_t Villager::GetAmountOfFoodToEat()
{
	const GVillagerInfo* villagerInfo = (const GVillagerInfo*)info;
	float                foodWanted = GetDesireForFood() * villagerInfo->FoodReqiredForDinner;
	if (GetTown())
	{
		float scarcity = GetTown()->desire.Desire[TOWN_DESIRE_INFO_FOR_FOOD];
		CLAMP(scarcity, 0.0f, 1.0f);
		return (uint32_t)((1.0f - scarcity * 0.3f) * foodWanted);
	}
	return (uint32_t)foodWanted;
}

bool32_t Villager::CheckHungry()
{
	bool32_t stateChanged = false;
	uint32_t turns = GetGameTurnsSinceLastChecked();
	if (turns != 0)
	{
		float foodUsed = turns * GetInfo()->GameTurnReducesFoodInBellyBy;
#ifdef VERSION_BW1WCI
		float speedRatio = (float)GetSpeed() / GetDefaultSpeed();
#else
		float speedRatio = (float)speed / GetDefaultSpeed();
#endif
		if (GetPlayer() != NULL)
		{
			foodUsed /= GetPlayer()->GetTribePowerValue(TRIBE_TYPE_JAPANESE);
		}
		if (speedRatio > 1.0 && IsMoving())
		{
			foodUsed *= speedRatio;
		}
		food -= foodUsed;
		food = food < 0.0f ? 0.0f : food;
		bool32_t hungry = food < GetInfo()->HungryForFood;
		if (hungry || IsPoisoned())
		{
			float hungryForFood = GetInfo()->HungryForFood;
			float lifeLost = max(1.0f - food / hungryForFood, 1.0f) * GetInfo()->HungerToLifeMultiplier;
			ReduceLife(lifeLost, NULL);
		}
		if (hungry)
		{
			uint32_t state = GetFinalState();
			if (GVillagerStateTableInfo::GetInfo()[state].CanFindFoodWhenHungry &&
#ifndef VERSION_BW1W100
			    (!IsDisciple() || GVillagerInfo::GetDiscipleInfo()[DiscipleType].UsesNothingToDoState != true))
#else
			    GVillagerInfo::GetDiscipleInfo()[DiscipleType].UsesNothingToDoState != true)
#endif
			{
				stateChanged = ChangeStateToFindFoodToEat();
			}
			if (food < GetInfo()->StarvingForFood &&
			    GVillagerStateTableInfo::GetInfo()[state].CanFindFoodWhenStarving && !stateChanged)
			{
				stateChanged = ChangeStateToFindFoodToEat();
			}
			if (GetLife() <= 0.0f)
			{
				uint8_t      finalState = GetFinalState();
				DEATH_REASON reason = finalState == VILLAGER_STATE_GO_HOME_FROM_WORSHIP ||
				                              finalState == VILLAGER_STATE_ARRIVES_HOME_FROM_WORSHIP ||
				                              finalState == VILLAGER_STATE_SLEEP_IN_TENT_FROM_WORSHIP ||
				                              Flags & VILLAGER_FLAG_AT_WORSHIP_SITE
				                          ? DEATH_REASON_CHANT
				                          : DEATH_REASON_STARVING;
				VillagerDead(reason, GetPlayer(), GetLife(), true);
				stateChanged = true;
			}
		}
		SetGameTurnLastChecked();
	}
	return stateChanged;
}

bool32_t Villager::CheckSatisfyOwnFoodDesire()
{
	if (IsHungry())
		return ChangeStateToFindFoodToEat();
	return false;
}

float Villager::EatFoodHeld()
{
	uint32_t foodToEat = GetAmountOfFoodToEat();
	float    foodToEatF = (float)foodToEat;
	float    amountToEat;
	if (foodToEatF < (float)ResourceHeld[RESOURCE_TYPE_FOOD])
		amountToEat = foodToEatF;
	else
		amountToEat = (float)ResourceHeld[RESOURCE_TYPE_FOOD];
	DropFood((uint16_t)amountToEat);
	food += amountToEat / foodToEatF * ((const GVillagerInfo*)info)->FoodNurishmentMultiplier;
	CLAMP(food, 0.0f, 1.0f);
	if (GetTown())
		GetTown()->UseFood((uint32_t)amountToEat);
	return food;
}

bool32_t Villager::EatFood()
{
	EatFoodHeld();
	VILLAGER_STATES state = IsPoisoned() ? VILLAGER_STATE_SHOW_POISONED : VILLAGER_STATE_DECIDE_WHAT_TO_DO;
	PlayAnimThenSetState(state, 1);
	return true;
}

void Villager::GetFoodFromHome(unsigned long food_amount)
{
	Abode* abode = GetAbode();
	if (abode != NULL)
	{
		food_amount = min(food_amount, abode->GetResource(RESOURCE_TYPE_FOOD));
		PickupFood(GetResourceFrom(abode, RESOURCE_TYPE_FOOD, food_amount));
	}
}

bool32_t Villager::EatFoodAtHome()
{
	int16_t held = ResourceHeld[RESOURCE_TYPE_FOOD];
	int     required = GetAmountOfFoodToEat() - held;
	if (required > 0)
		GetFoodFromHome(required);
	EatFoodHeld();
	VILLAGER_STATES state = IsPoisoned() ? VILLAGER_STATE_SHOW_POISONED : VILLAGER_STATE_AT_HOME;
	SetTopState(state);
	return true;
}

bool32_t Villager::HomelessEatDinner()
{
	return true;
}
