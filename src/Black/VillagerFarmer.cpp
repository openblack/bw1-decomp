#include "GameTimeConstants.h"
#include "Villager.h"

#include <Lionhead/LHLib/ver5.0/LHOrderedLinkedList.h>

#include "FishFarm.h"
#include "Field.h"
#include "Flock.h"
#include "Game.h"
#include "MobileObjectInfo.h"
#include "Town.h"
#include "Utils.h"
#include "VillagerInfo.h"

#define FOOD_DESIRE_EPSILON              0.00001f
#define FOOD_DESIRE_DROPOFF_MAX_DISTANCE 500.0f

enum GLOCATION_TYPE
{
	GLOCATION_TYPE_FISH_FARM,
	GLOCATION_TYPE_FIELD,
	GLOCATION_TYPE_FLOCK,
	GLOCATION_TYPE_LAST
};

struct Glocation
{
	float             Score;
	GameThingWithPos* Thing;
	GLOCATION_TYPE    Type;

	// BW1W120 inlined BW1M119 0157fd90
	bool operator<(Glocation& other) { return Score > other.Score; }
};

// BW1W120 00759bf0 BW1M119 01580560
bool32_t Villager::FarmerLookForField()
{
	return false;
}

// BW1W120 00759c00 BW1M119 015804a0
bool32_t Villager::VillagerBecomesFarmer(Field* field)
{
	if (field == NULL)
	{
		Town* town = GetTown();
		if (town != NULL)
		{
			float score;
			field = town->FindBestField(this, &score);
		}
	}
	if (field != NULL)
		return SetFarmerGotoField(field, 0);
	return false;
}

// BW1W120 00759c40 BW1M119 015802c0
bool32_t Villager::SetFarmerGotoField(Field* field, int activity)
{
	const MapCoords* pos = &field->GetArrivePos();
	MapCoords        arrivePos;
	arrivePos.SetWholeX(pos->WholeX());
	arrivePos.SetWholeZ(pos->WholeZ());
	arrivePos.SetAltitude(pos->Altitude());
	switch (field->GetFieldActivity(activity))
	{
	case FIELD_ACTIVITY_PLANTING: {
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		TargetThing = field;
		SetupMoveToOnFootpath(*field, arrivePos, VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
		Field* toField = (Field*)TargetThing;
		FarmPos = toField->GetRandomFieldPos();
		return true;
	}
	case FIELD_ACTIVITY_HARVESTING: {
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		TargetThing = field;
		SetupMoveToOnFootpath(*field, arrivePos, VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
		Field* toField = (Field*)TargetThing;
		FarmPos = toField->GetRandomFieldPos();
		return true;
	}
	}
	return false;
}

// BW1W120 00759d20 BW1M119 010049e0
bool32_t Villager::FarmerArrivesAtFarm()
{
	MapCoords harvestPos;
	switch (((Field*)TargetThing)->GetFieldActivity(0))
	{
	case FIELD_ACTIVITY_PLANTING:
		CarriedObjectType = CARRIED_OBJECT_NONE;
		if (AreWeThere(FarmPos, 0.0f))
		{
			Field* field = (Field*)TargetThing;
			FarmPos = field->GetRandomFieldPos();
			PlayAnimThenSetState(VILLAGER_STATE_FARMER_PLANTS_CROP, 1);
			return true;
		}
		SetupMoveToPos(FarmPos, VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
		return true;
	case FIELD_ACTIVITY_HARVESTING:
		if (((Field*)TargetThing)->GetHarvestCropPos(this, harvestPos))
		{
			if (AreWeThere(FarmPos, 0.0f))
			{
				FarmPos = ((Field*)TargetThing)->GetRandomFieldPos();
				PlayAnimThenSetState(VILLAGER_STATE_FARMER_DIGS_UP_CROP, 1);
				return true;
			}
			SetupMoveToPos(FarmPos, VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
			return true;
		}
		break;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 00759e40 BW1M119 01580160
bool32_t Villager::FarmerDigsUpCrop()
{
	Field*   field = (Field*)TargetThing;
	uint32_t removed = field->RemoveFood(GetFoodCapacity());
	if (removed > 0)
	{
		PickupFood(removed);
		float cropFood = GMobileObjectInfo::InfoList[MOBILE_OBJECT_INFO_CROP].FoodValue;
		if (GetFoodCapacity() < cropFood)
			return GotoStoragePitForDropOff();
	}
	SetTopState(VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
	return true;
}

// BW1W120 00759ec0 BW1M119 01580080
bool32_t Villager::FarmerPlantsCrop()
{
	if (((Field*)TargetThing)->PlantCrop(Pos))
	{
#ifdef VERSION_BW1W100
		if (((Field*)TargetThing)->GetPlantCropPos(this, Pos))
		{
			SetupMoveToPos(Pos, VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
			return true;
		}
#else
		if (((Field*)TargetThing)->GetPlantCropPos())
		{
			SetTopState(VILLAGER_STATE_FARMER_ARRIVES_AT_FARM);
			return true;
		}
#endif
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 00759f30 BW1M119 0157f950
bool32_t Villager::CheckSatisfyFoodDesire()
{
	Town*                          town = GetTown();
	LHOrderedLinkedList<Glocation> locations;
	Glocation                      candidates[GLOCATION_TYPE_LAST];
	for (uint32_t type = 0; type < GLOCATION_TYPE_LAST; type++)
	{
		candidates[type].Type = (GLOCATION_TYPE)type;
		switch (type)
		{
		case GLOCATION_TYPE_FISH_FARM:
			candidates[type].Thing = town->FindBestFishFarm(this, &candidates[type].Score);
			break;
		case GLOCATION_TYPE_FIELD:
			candidates[type].Thing = town->FindBestField(this, &candidates[type].Score);
			break;
		case GLOCATION_TYPE_FLOCK:
			candidates[type].Thing = town->FindBestFlock(this, &candidates[type].Score);
			break;
		}
		locations.Insert(&candidates[type]);
	}
	float foodNeeded =
		1.0f - (GetFoodCapacity() + FOOD_DESIRE_EPSILON) / (GetInfo()->MaxFoodCarried + FOOD_DESIRE_EPSILON);
	MapCoords dropoffPos = GetResourceDropoffPos(RESOURCE_TYPE_FOOD);
	float     dropoffScore =
		GUtils::GetDistanceModifier(dropoffPos.GetDistance(Pos), FOOD_DESIRE_DROPOFF_MAX_DISTANCE) * foodNeeded;
	Glocation* best = locations.GetHead()->GetData();
	if (dropoffScore > best->Score)
		return GotoStoragePitForDropOff();
	if (best->Thing != NULL)
	{
		switch (best->Type)
		{
		case GLOCATION_TYPE_FIELD:
			if (VillagerBecomesFarmer((Field*)best->Thing) == true)
				return true;
			break;
		case GLOCATION_TYPE_FISH_FARM:
			if (VillagerBecomesFisherman((FishFarm*)best->Thing) == true)
				return true;
			break;
		case GLOCATION_TYPE_FLOCK:
			if (VillagerBecomesShepherd((Flock*)best->Thing) == true)
				return true;
			break;
		}
	}
	return false;
}

// BW1W120 0075a250 BW1M119 0109f2c0
bool32_t Villager::EnterFarming(unsigned char current_state, unsigned char previous_state)
{
	if (TargetThing == NULL)
		return false;
	if (!IsStateEntryFunctionSameAs(current_state, previous_state))
	{
		GetTown();
		((Field*)TargetThing)->AddFarmer(this);
	}
	return true;
}

// BW1W120 0075a2a0 BW1M119 0109d250
bool32_t Villager::ExitFarming(unsigned char state)
{
	if (!IsStateExitFunctionSameAs((VILLAGER_STATES)state) && TargetThing != NULL)
	{
		GetTown();
		Field* toField = (Field*)TargetThing;
		Field* field;
		for (field = GGame::g_game->GameLists.fields.Get(); field != NULL && field != toField;
		     field = field->next.Get())
		{
		}
		if (field != NULL)
			((Field*)TargetThing)->RemoveFarmer(this);
	}
	return true;
}
