#include "GameTimeConstants.h"
#include "StoragePit.h"

#include "AbodeInfo.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "HelpProfile.h"
#include "InterfaceStatus.h"
#include "PhysicsObject.h"
#include "PileFood.h"
#include "PileWood.h"
#include "Player.h"
#include "PotInfo.h"
#include "Rand.h"
#include "Reaction.h"
#include "Town.h"
#include "TownDesireFlags.h"
#include "Utils.h"
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

StoragePit::StoragePit(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                       float food, int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	for (int i = 0; i < MAX_FOOD_PILES; i++)
	{
		FoodPiles[i] = NULL;
	}
	for (int j = 0; j < MAX_WOOD_PILES; j++)
	{
		WoodPiles[j] = NULL;
	}
}

StoragePit::~StoragePit() {}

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

void StoragePit::DeleteDependancys()
{
	if (GetTown() != NULL && GetTown()->GetStoragePit() == this)
	{
		Abode* replacement;
		for (replacement = GetTown()->AbodeList.Get(); replacement != NULL; replacement = replacement->next)
		{
			if ((replacement->GetInfo()->AbodeType & ABODE_TYPE_STORAGE_PIT) && replacement->IsFunctional() &&
			    this != replacement)
			{
				break;
			}
		}
		GetTown()->SetStoragePit(dynamic_cast<StoragePit*>(replacement));
	}
	Abode::DeleteDependancys();
}

StoragePit* StoragePit::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                               float food, int wood)
{
	StoragePit* storagePit = NEW(110) StoragePit(coords, info, town, y_angle, scale, food, wood);
	if (storagePit != NULL)
	{
		storagePit->CallVirtualFunctionsForCreation(coords);
		storagePit->FoodPiles[0] = (PileFood*)Pot::Create(
			storagePit->GetResourcePos(RESOURCE_TYPE_FOOD, 0), &GPotInfo::GetInfo()[POT_INFO_STORAGE_PIT_FOOD_PILE], 0,
			storagePit, NULL, false, storagePit->GetYAngle(), 1.0f, false);
		for (unsigned long i = 0; i < MAX_WOOD_PILES; i++)
		{
			storagePit->WoodPiles[i] = (PileWood*)Pot::Create(
				storagePit->GetResourcePos(RESOURCE_TYPE_WOOD, i), &GPotInfo::GetInfo()[POT_INFO_WOOD_PILE_1 + i], 0,
				storagePit, NULL, false, storagePit->GetYAngle(), 1.0f, false);
		}
		storagePit->InitDesireFlags();
	}
	return storagePit;
}

void StoragePit::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Abode::CallVirtualFunctionsForCreation(Pos);
	Game3dObject->UpdateMelting();
}

void StoragePit::InitDesireFlags()
{
	MapCoords pos;
	Town*     town = GetTown();
	if (town != NULL)
	{
		for (unsigned long i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
		{
			if (town->town_desire_flags[i] != NULL)
			{
				pos = GetTownDesireFlagPos(town->town_desire_flags[i]->GetSlot());
				town->town_desire_flags[i]->ActualMoveMapObject(pos);
			}
		}
	}
}

#ifndef VERSION_BW1W100
void StoragePit::Unused(int) {}
#endif

void StoragePit::MakeFunctional()
{
	Abode::MakeFunctional();
	if (GetTown() != NULL)
	{
		GetTown()->SetStoragePit(this);
	}
}

uint32_t StoragePit::AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
                                 const MapCoords* coords, int from_other_player)
{
	if (building_site != NULL && (type == RESOURCE_TYPE_WOOD || type == RESOURCE_TYPE_ANY))
	{
		return building_site->AddResource(type, amount, status, poisoned, NULL, 0);
	}
	uint32_t added = 0;
	if (type == RESOURCE_TYPE_FOOD)
	{
		for (unsigned long i = 0; i < MAX_FOOD_PILES; i++)
		{
			if (amount == 0)
			{
				break;
			}
			if (FoodPiles[i] == NULL)
			{
				FoodPiles[i] = (PileFood*)Pot::Create(GetResourcePos(RESOURCE_TYPE_FOOD, i),
				                                      &GPotInfo::GetInfo()[POT_INFO_STORAGE_PIT_FOOD_PILE + i], 0, this,
				                                      NULL, false, GetYAngle(), 1.0f, false);
				FoodPiles[i]->SetPoisoned(poisoned || FoodPiles[i]->IsPoisoned());
			}
			if (FoodPiles[i] != NULL && FoodPiles[i]->IsAvailable())
			{
				uint32_t pileAdded = FoodPiles[i]->JustAddResource(RESOURCE_TYPE_FOOD, amount, poisoned);
				added += pileAdded;
				amount -= pileAdded;
			}
		}
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (unsigned long i = 0; i < MAX_WOOD_PILES; i++)
		{
			if (amount == 0)
			{
				break;
			}
			if (WoodPiles[i] == NULL)
			{
				WoodPiles[i] = (PileWood*)Pot::Create(GetResourcePos(RESOURCE_TYPE_WOOD, i),
				                                      &GPotInfo::GetInfo()[POT_INFO_WOOD_PILE_1 + i], 0, this, NULL,
				                                      false, GetYAngle(), 1.0f, false);
				WoodPiles[i]->SetPoisoned(poisoned || WoodPiles[i]->IsPoisoned());
			}
			if (WoodPiles[i] != NULL && WoodPiles[i]->IsAvailable())
			{
				uint32_t pileAdded = WoodPiles[i]->JustAddResource(RESOURCE_TYPE_WOOD, amount, poisoned);
				added += pileAdded;
				amount -= pileAdded;
			}
		}
	}
	if (!GetResource(type) && added != 0 && GetTown() != NULL)
	{
		Town* town = GetTown();
		town->DesireDirty = true;
		town->DesireDirtyTimer = 0;
	}
	DoResourceAdding(type, added, status, poisoned, *coords, from_other_player);
	return added;
}

void StoragePit::RemovePotFromStructure(PotStructure* pot)
{
	for (int i = 0; i < MAX_FOOD_PILES; i++)
	{
		if (FoodPiles[i] == pot)
		{
			uint32_t amount = pot->ResourceAmount;
			DoResourceRemoving(pot->GetResourceType(), amount, NULL, NULL);
			FoodPiles[i] = NULL;
		}
	}
	for (int j = 0; j < MAX_WOOD_PILES; j++)
	{
		if (WoodPiles[j] == pot)
		{
			uint32_t amount = pot->ResourceAmount;
			DoResourceRemoving(pot->GetResourceType(), amount, NULL, NULL);
			WoodPiles[j] = NULL;
		}
	}
	MultiMapFixed::RemovePotFromStructure(pot);
}

int StoragePit::CalulateAmountOverMaximum(RESOURCE_TYPE type)
{
	int maximum;
	if (type == RESOURCE_TYPE_WOOD)
	{
		maximum = GPotInfo::GetInfo()[POT_INFO_WOOD_PILE_1].MaxResource * MAX_WOOD_PILES;
	}
	else
	{
		maximum = GPotInfo::GetInfo()[POT_INFO_STORAGE_PIT_FOOD_PILE].MaxResource * MAX_FOOD_PILES;
	}
	return GetResource(type) - maximum;
}

uint32_t StoragePit::RemoveResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool* poisoned)
{
	uint32_t removed = 0;
	if (type == RESOURCE_TYPE_FOOD)
	{
		for (int i = MAX_FOOD_PILES - 1; i >= 0; i--)
		{
			if (amount == 0)
			{
				break;
			}
			if (FoodPiles[i] != NULL)
			{
				uint32_t pileRemoved = FoodPiles[i]->JustRemoveResource(RESOURCE_TYPE_FOOD, amount, NULL);
				removed += pileRemoved;
				amount -= pileRemoved;
			}
		}
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (int i = MAX_WOOD_PILES - 1; i >= 0; i--)
		{
			if (amount == 0)
			{
				break;
			}
			if (WoodPiles[i] != NULL)
			{
				uint32_t pileRemoved = WoodPiles[i]->JustRemoveResource(RESOURCE_TYPE_WOOD, amount, NULL);
				removed += pileRemoved;
				amount -= pileRemoved;
			}
		}
	}
	if (removed != 0)
	{
		DoResourceRemoving(type, removed, status, poisoned);
	}
	return removed;
}

MapCoords StoragePit::GetResourcePos(RESOURCE_TYPE type, unsigned long index)
{
	MapCoords pos;
	if (type == RESOURCE_TYPE_FOOD)
	{
		GetSpecialPos(index + MAX_WOOD_PILES, &pos);
		return pos;
	}
	if (type == RESOURCE_TYPE_WOOD)
	{
		GetSpecialPos(index, &pos);
		return pos;
	}
	return Pos;
}

#ifndef VERSION_BW1W100
MapCoords StoragePit::GetResourceArrivePos()
{
	return GetDoorPos();
}
#endif

MapCoords StoragePit::GetResourceNearestEdge(RESOURCE_TYPE type, Object* object, int index)
{
	return GetArrivePos();
}

#ifndef VERSION_BW1W100
MapCoords StoragePit::GetNearestPilePos(RESOURCE_TYPE type, Object* object)
{
	MapCoords nearest = Pos;
	float     bestDistance = STORAGE_PIT_MAX_PILE_DISTANCE;
	if (type == RESOURCE_TYPE_FOOD)
	{
		for (unsigned long i = 0; i < MAX_FOOD_PILES; i++)
		{
			if (FoodPiles[i] != NULL && FoodPiles[i]->GetSpaceLeft() != 0)
			{
				MapCoords pos = FoodPiles[i]->Pos;
				float     distance = GUtils::GetDistanceInMetres(object->Pos, pos);
				if (distance < bestDistance)
				{
					bestDistance = distance;
					nearest = pos;
				}
			}
		}
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (unsigned long i = 0; i < MAX_WOOD_PILES; i++)
		{
			if (WoodPiles[i] != NULL && WoodPiles[i]->GetSpaceLeft() != 0)
			{
				MapCoords pos = WoodPiles[i]->Pos;
				float     distance = GUtils::GetDistanceInMetres(object->Pos, pos);
				if (distance < bestDistance)
				{
					bestDistance = distance;
					nearest = pos;
				}
			}
		}
	}
	return nearest;
}
#endif

bool StoragePit::IsPoisonedResource(RESOURCE_TYPE type)
{
	if (type == RESOURCE_TYPE_FOOD)
	{
		for (unsigned long i = 0; i < MAX_FOOD_PILES; i++)
		{
			if (FoodPiles[i] != NULL && FoodPiles[i]->IsAvailable() && FoodPiles[i]->IsPoisoned())
			{
				return true;
			}
		}
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (unsigned long i = 0; i < MAX_WOOD_PILES; i++)
		{
			if (WoodPiles[i] != NULL && WoodPiles[i]->IsAvailable() && WoodPiles[i]->IsPoisoned())
			{
				return true;
			}
		}
	}
	return false;
}

void StoragePit::SetPoisoned(bool32_t poisoned)
{
	SetPoisonedResource(RESOURCE_TYPE_FOOD, poisoned);
}

void StoragePit::SetPoisonedResource(RESOURCE_TYPE type, int poisoned)
{
	if (type == RESOURCE_TYPE_FOOD)
	{
		for (int i = 0; i < MAX_FOOD_PILES; i++)
		{
			if (FoodPiles[i] != NULL && FoodPiles[i]->IsAvailable())
			{
				FoodPiles[i]->SetPoisonedResource(RESOURCE_TYPE_FOOD, poisoned || FoodPiles[i]->IsPoisoned());
			}
		}
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (int i = 0; i < MAX_WOOD_PILES; i++)
		{
			if (WoodPiles[i] != NULL && WoodPiles[i]->IsAvailable())
			{
				WoodPiles[i]->SetPoisonedResource(RESOURCE_TYPE_WOOD, poisoned || WoodPiles[i]->IsPoisoned());
			}
		}
	}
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

void StoragePit::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	Abode::ReactToPhysicsImpact(physics_object, transferred_damage);
}

bool32_t StoragePit::DeleteObjectAndTakeResource(Object* object, GInterfaceStatus* status)
{
	GPlayer* player = NULL;
	if (status != NULL)
	{
		player = status->GetPlayer();
	}
	if (object->IsFlying())
	{
		PhysicsObject* physicsObject = PhysicsObject::SearchForPhysicsObject(object);
		if (physicsObject != NULL)
		{
			GInterfaceStatus* thrower = physicsObject->status;
			if (thrower == GGame::g_game->MyInterfaceStatus())
			{
				GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_6);
			}
		}
	}
	DoDeleteObjectAndTakeResource(object, status);
	Reaction::CreateReaction(this, REACTION_REACT_TO_HAND_PUTTING_STUFF_IN_STORAGE_PIT, player, true);
	return true;
}

PileResource* StoragePit::GetResourcePile(RESOURCE_TYPE type, unsigned long index)
{
	PileResource* pile;
	if (type == RESOURCE_TYPE_FOOD)
	{
		pile = FoodPiles[index];
	}
	else
	{
		pile = WoodPiles[index];
	}
	if (pile != NULL && !pile->IsAvailable())
	{
		return NULL;
	}
	return pile;
}

bool32_t StoragePit::DoCreatureMimicAfterAddingResource(RESOURCE_TYPE type, GInterfaceStatus& status)
{
	if (!MultiMapFixed::DoCreatureMimicAfterAddingResource(type, status))
	{
		if (type == RESOURCE_TYPE_FOOD)
		{
			GPlayer* pickupPlayer = status.MultiPickupPlayer;
			if (pickupPlayer != status.GetPlayer())
			{
				status.GetPlayer()->ConsiderMakingCreatureMimicPlayer(
					&status,
					GAME_RAND(688, 2) ? DETECTED_PLAYER_ACTION_STEAL_FOOD_FROM_STORAGE_PIT
									  : DETECTED_PLAYER_ACTION_STEAL_FOOD_FROM_FARM,
					this, MAGIC_TYPE_NONE);
			}
			else
			{
				status.GetPlayer()->ConsiderMakingCreatureMimicPlayer(
					&status, DETECTED_PLAYER_ACTION_PUT_FOOD_IN_STORAGE_PIT, this, MAGIC_TYPE_NONE);
			}
		}
		else
		{
			GPlayer* pickupPlayer = status.MultiPickupPlayer;
			if (pickupPlayer != status.GetPlayer())
			{
				status.GetPlayer()->ConsiderMakingCreatureMimicPlayer(
					&status, DETECTED_PLAYER_ACTION_STEAL_WOOD_FROM_STORAGE_PIT, this, MAGIC_TYPE_NONE);
			}
			else
			{
				status.GetPlayer()->ConsiderMakingCreatureMimicPlayer(
					&status, DETECTED_PLAYER_ACTION_PUT_WOOD_IN_STORAGE_PIT, this, MAGIC_TYPE_NONE);
			}
		}
	}
	return true;
}

bool32_t StoragePit::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WritePtrArray((GameThing**)FoodPiles, MAX_FOOD_PILES);
		file.WritePtrArray((GameThing**)WoodPiles, MAX_WOOD_PILES);
		return true;
	}
	return false;
}

bool32_t StoragePit::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadPtrArray((GameThing**)FoodPiles);
		file.ReadPtrArray((GameThing**)WoodPiles);
		return true;
	}
	return false;
}

void StoragePit::StopBeingFunctional(GPlayer* player)
{
	Abode::StopBeingFunctional(player);
	for (int i = 0; i < MAX_FOOD_PILES; i++)
	{
		if (FoodPiles[i] != NULL && FoodPiles[i]->JustGetResource(RESOURCE_TYPE_FOOD, 0, NULL))
		{
			FoodPiles[i]->SetupReaction();
		}
	}
	for (int j = 0; j < MAX_WOOD_PILES; j++)
	{
		if (WoodPiles[j] != NULL && WoodPiles[j]->JustGetResource(RESOURCE_TYPE_WOOD, 0, NULL))
		{
			WoodPiles[j]->SetupReaction();
		}
	}
}

void StoragePit::RestartBeingFunctional()
{
	for (int i = 0; i < MAX_FOOD_PILES; i++)
	{
		if (FoodPiles[i] != NULL && FoodPiles[i]->IsAvailable())
		{
			FoodPiles[i]->RemoveReaction();
		}
	}
	for (int j = 0; j < MAX_WOOD_PILES; j++)
	{
		if (WoodPiles[j] != NULL && WoodPiles[j]->IsAvailable())
		{
			WoodPiles[j]->RemoveReaction();
		}
	}
}

uint32_t StoragePit::GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager)
{
	uint32_t state = Abode::GetDiscipleStateIfInteractedWith(status, villager);
	if (state == VILLAGER_DISCIPLE_MISSIONARY)
	{
		return VILLAGER_DISCIPLE_TRADER;
	}
	return state;
}
