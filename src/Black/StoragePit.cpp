#include "GameTimeConstants.h"
#include "StoragePit.h"

#include "Game3DObject.h"
#include "PileFood.h"
#include "PileWood.h"
#include "Town.h"

StoragePit::~StoragePit() {}

void StoragePit::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	Abode::ReactToPhysicsImpact(physics_object, transferred_damage);
}

void StoragePit::Delete()
{
	DeleteDependancys();
	Abode::Delete();
}

void StoragePit::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	for (int i = 0; i < MAX_FOOD_PILES; i++)
	{
		if (FoodPiles[i] != NULL && FoodPiles[i]->IsAvailable())
		{
			FoodPiles[i]->SetMultiMapFixed(NULL);
			FoodPiles[i]->ToBeDeleted(delete_now);
			FoodPiles[i] = NULL;
		}
	}
	for (int j = 0; j < MAX_WOOD_PILES; j++)
	{
		if (WoodPiles[j] != NULL && WoodPiles[j]->IsAvailable())
		{
			WoodPiles[j]->SetMultiMapFixed(NULL);
			WoodPiles[j]->ToBeDeleted(delete_now);
			WoodPiles[j] = NULL;
		}
	}
	Abode::ToBeDeleted(delete_now);
}

void StoragePit::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Abode::CallVirtualFunctionsForCreation(Pos);
	Game3dObject->UpdateMelting();
}

void StoragePit::MakeFunctional()
{
	Abode::MakeFunctional();
	if (GetTown() != NULL)
	{
		GetTown()->SetStoragePit(this);
	}
}

MapCoords StoragePit::GetResourceNearestEdge(RESOURCE_TYPE type, Object* object, int index)
{
	return GetArrivePos();
}

void StoragePit::SetPoisoned(bool32_t poisoned)
{
	SetPoisonedResource(RESOURCE_TYPE_FOOD, poisoned);
}

bool StoragePit::IsPoisoned()
{
	return IsPoisonedResource(RESOURCE_TYPE_FOOD) || IsPoisonedResource(RESOURCE_TYPE_WOOD);
}

MapCoords StoragePit::GetTownDesireFlagPos(unsigned long index)
{
	MapCoords pos;
	GetSpecialPos(index + TOWN_DESIRE_FLAG_SPECIAL_POS_FIRST, &pos);
	return pos;
}
