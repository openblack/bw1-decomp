#include <math.h>   /* For cos, sin */
#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <LH3DDivers.h>                              /* For class FishRush */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DMem.h>    /* For LH3DMem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include "FishFarm.h"
#include "FishFarmInfo.h"
#include "Game.h"            /* For class GGame */
#include "GameOSFile.h"      /* For class GameOSFile */
#include "Interface.h"       /* For class GInterface */
#include "InterfaceStatus.h" /* For class GInterfaceStatus */
#include "Landscape.h"       /* For GLandscape */
#include "MapCoordsMeters.h" /* For MapCoords::MetersX */
#include "MaxFloat.h"        /* For MaxFloat */
#include "Pot.h"             /* For class Pot */
#include "PotInfo.h"         /* For class GPotInfo */
#include "PSysGlobal.h"      /* For class PSysGlobal */
#include "Rand.h"            /* For GAME_FLOAT_RAND */
#include "Script.h"          /* For SCRIPT_FEATURE_COMMANDS */
#include "Setup.h"           /* For class GSetup */
#include "ToolTips.h"        /* For class ToolTips */
#include "Town.h"
#include "Utils.h" /* For class GUtils */

// BW1W120 00c37bf4 BW1M119 011cf510 (LHCombined Release)
extern bool32_t caca_jc_bodge;

GFishFarmInfo GFishFarmInfo::Infos[FISH_FARM_INFO_LAST];

GBaseInfo* GFishFarmInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = FISH_FARM_INFO_LAST;
	return Infos;
}

FishFarm::FishFarm(const MapCoords& coords, const GFishFarmInfo* info, Town* town)
	: MultiMapFixed(coords, info, 0.0f, 1.0f, 1.0f, 0)
{
	GGame::g_game->GameLists.FishFarms.AddToFirst(this);
	Town* nearestTown = Town::GetNearestTownToPos(coords, TRIBE_TYPE_NONE, ABODE_TYPE_ANY, MaxFloat);
	if (town == NULL)
	{
		town = nearestTown;
	}
	this->town = town;
	if (town != nearestTown)
	{
		this->town = nearestTown;
	}
	if (this->town.Get() != NULL)
	{
		this->town->FishFarms.Add(this);
	}
	field_0x90 = 1.0f;
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
	FoodAmount = GetFoodValue(FOOD_TYPE_RESOURCE);
}

Town* FishFarm::GetTown()
{
	return town.Get();
}

bool32_t FishFarm::CreatureMustAvoid(Creature* creature)
{
	return false;
}

float FishFarm::Get2DRadius()
{
	return 5.0f;
}

float FishFarm::GetMeshRadius() const
{
	return 5.0f;
}

MapCoords FishFarm::GetArrivePos()
{
	return Pos;
}

bool FishFarm::InteractsWithPhysicsObjects()
{
	return false;
}

PlannedMultiMapFixed* FishFarm::ConvertToPlanned()
{
	return NULL;
}

uint32_t FishFarm::GetCreatureBeliefType()
{
	return CREATURE_BELIEF_TYPE_FIELD;
}

bool32_t FishFarm::CanBePoodOn(Creature* creature)
{
	return false;
}

bool32_t FishFarm::CanBePickedUpByCreature(Creature* creature)
{
	return false;
}

bool32_t FishFarm::CanBeStompedOnByCreature(Creature* creature)
{
	return false;
}

bool32_t FishFarm::CanBeGivenToVillager(Creature* creature)
{
	return false;
}

bool32_t FishFarm::CanBePutInAStoragePit(Creature* creature)
{
	return false;
}

bool32_t FishFarm::CanBeDestroyedByStoning(Creature* creature)
{
	return false;
}

bool32_t FishFarm::CanBeExaminedByCreature(Creature* creature)
{
	return false;
}

bool32_t FishFarm::CanBeEatenByCreature(Creature* creature)
{
	return true;
}

bool32_t FishFarm::CanBeSleptNextToByCreature(Creature* creature)
{
	return false;
}

bool32_t FishFarm::IsBeingBuilt(Creature* creature)
{
	return false;
}

bool32_t FishFarm::NeedsRepair(Creature* creature)
{
	return false;
}

bool32_t FishFarm::IsLockedInInteract()
{
	return true;
}

uint32_t FishFarm::GetSaveType()
{
	return GAME_THING_TYPE_PILE_FISH_FARM;
}

char* FishFarm::GetDebugText()
{
	return "FishFarm:";
}

FishFarm::~FishFarm()
{
	if (Rush != NULL)
	{
		delete Rush;
		Rush = NULL;
	}
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		DeleteDependancys();
	}
}

void FishFarm::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	MultiMapFixed::ToBeDeleted(delete_now);
}

void FishFarm::DeleteDependancys()
{
	while (villagers.GetStart() != NULL)
	{
		villagers.GetStart()->payload->SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	}
	if (town.Get() != NULL && town->FishFarms.IsThisInList(this))
	{
		town->FishFarms.Remove(this);
	}
	if (IsObjectInMap())
	{
		RemoveMapObject();
	}
	GGame::g_game->GameLists.FishFarms.Remove(this);
}

FishFarm* FishFarm::Create(const MapCoords& coords, const GFishFarmInfo* info, Town* town)
{
	MapCoords pos = coords;
	pos.CentreOnMap();
	FishFarm* fishFarm = NEW(126) FishFarm(pos, info, town);
	if (fishFarm != NULL)
	{
		fishFarm->CallVirtualFunctionsForCreation(pos);
	}
	return fishFarm;
}

void FishFarm::Draw() {}

float FishFarm::GetHeightForHandAboveInteractObject()
{
	return 5.0f;
}

GPlayer* FishFarm::GetPlayer()
{
	if (GetTown())
	{
		return GetTown()->GetPlayer();
	}
	return NULL;
}

MapCoords FishFarm::GetRandomFishFarmPos()
{
	MapCoords pos = Pos;
	float     radius = Get2DRadius();
	float     halfRadius = radius * 0.5f;
	float     dx = GAME_FLOAT_RAND(184, radius) - halfRadius;
	float     dz = GAME_FLOAT_RAND(185, radius) - halfRadius;
	pos.SetMetersX(dx + pos.MetersX());
	pos.SetMetersZ(dz + pos.MetersZ());
	return pos;
}

bool32_t FishFarm::GetNextPos(MapCoords& pos, unsigned long& index)
{
	if (index == 0)
	{
		index = 1;
		pos = Pos;
		return true;
	}
	return false;
}

bool32_t FishFarm::IsObjectInMap()
{
	unsigned long index = 0;
	MapCoords     pos;
	while (GetNextPos(pos, index))
	{
		Object* object = pos.GetFirstObjectFixed();
		while (object != NULL && object != this)
		{
			object = object->GetMapChild(pos);
		}
		if (object == NULL)
		{
			return false;
		}
	}
	return true;
}

void FishFarm::InsertMapObject()
{
	unsigned long index = 0;
	MapCoords     pos;
	while (GetNextPos(pos, index))
	{
		Fixed::InsertMapObjectToCellAssumeFixed(pos.ToMap());
	}
	Flags |= GAME_THING_WITH_POS_FLAG_IN_MAP;
}

void FishFarm::RemoveMapObject()
{
	unsigned long index = 0;
	MapCoords     pos;
	while (GetNextPos(pos, index))
	{
		Object::RemoveMapObjectFromCell(pos.ToMap());
	}
	Flags &= ~GAME_THING_WITH_POS_FLAG_IN_MAP;
}

Object* FishFarm::GetMapChild(const MapCell& cell)
{
	unsigned long index = 0;
	MapCoords     pos;
	while (GetNextPos(pos, index))
	{
		if (pos.MapX() == cell.GetX() && pos.MapZ() == cell.GetZ())
		{
			return MultiChildrenArray.array[index - 1].object.Get();
		}
	}
	return NULL;
}

void FishFarm::SetMapChild(Object* child, MapCell* cell)
{
	unsigned long index = 0;
	MapCoords     pos;
	while (GetNextPos(pos, index))
	{
		if (pos.MapX() == cell->GetX() && pos.MapZ() == cell->GetZ())
		{
			MultiChildrenArray.array[index - 1].object.Set(child);
			return;
		}
	}
}

void FishFarm::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	InitialiseIsFixedForMapList();
	MultiChildrenArray.size = 1;
	MultiChildrenArray.array = NEW(298) MultiChild[MultiChildrenArray.size];
	if (!IsInMagicHand() && !IsUnavailableOrFlying())
	{
		InsertMapObject();
	}

	LHPoint center;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, center);
	uint8_t* waterCount = (uint8_t*)LH3DMem::AllocClear(FISH_FARM_SHORE_DIRECTIONS);
	int      found = -1;
	float    radius = FISH_FARM_SHORE_RADIUS_STEP;
	LHPoint  pos;
	caca_jc_bodge = false;
	while (found == -1 && radius < FISH_FARM_SHORE_RADIUS_MAX)
	{
		for (int i = 0; i < FISH_FARM_SHORE_DIRECTIONS; i++)
		{
			float angle = (i * TWO_PI) / FISH_FARM_SHORE_DIRECTIONS;
			pos.x = cos(angle) * radius;
			pos.y = 0.0f;
			pos.z = sin(angle) * radius;
			pos += center;
			LH3DMapCoords mapCoords(pos.x, pos.z);
			if (LH3DIsland::GetAltitude(mapCoords) == 0.0f)
			{
				if (++waterCount[i] == FISH_FARM_SHORE_WATER_REPEATS)
				{
					found = i;
					break;
				}
			}
			else
			{
				waterCount[i] = 0;
			}
		}
		radius += FISH_FARM_SHORE_RADIUS_STEP;
	}
	caca_jc_bodge = true;
	if (found != -1)
	{
		Rush = NEW(340) FishRush(&pos, NULL);
	}
	else
	{
		Rush = NULL;
	}
	LH3DMem::Free(waterCount);
}

uint32_t FishFarm::RemoveFood(int amount)
{
	if (amount <= FoodAmount)
	{
		FoodAmount -= amount;
		return amount;
	}
	int removed = (int)FoodAmount;
	FoodAmount = 0;
	return removed;
}

uint32_t FishFarm::RemoveResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool* poisoned)
{
	if (type == RESOURCE_TYPE_FOOD)
	{
		return RemoveFood(amount);
	}
	return 0;
}

MapCoords FishFarm::GetDoorPos()
{
	return Pos;
}

bool32_t FishFarm::IsFishFarmAtPos(const MapCoords& pos)
{
	return GetFishFarmAtPos(pos) != NULL;
}

FishFarm* FishFarm::GetFishFarmAtPos(const MapCoords& pos)
{
	return (FishFarm*)pos.FindType(OBJECT_TYPE_FISH_FARM, NULL);
}

uint32_t FishFarm::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	char text[200];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords pos = origin != NULL ? Pos - *origin : Pos;
		int       townId = GetTown() != NULL ? GetTown()->ID : -1;
		if (townId == -1)
		{
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_FISH_FARM),
			        pos.ConvertToText(coordText), (const GFishFarmInfo*)info - GFishFarmInfo::GetInfo());
		}
		else
		{
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_TOWN_FISH_FARM), townId,
			        pos.ConvertToText(coordText), (const GFishFarmInfo*)info - GFishFarmInfo::GetInfo());
		}
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}

float FishFarm::GetFoodValueForVillager(Villager* villager)
{
	return 0.0f;
}

float FishFarm::GetWoodValueForVillager(Villager* villager)
{
	return 0.0f;
}

bool32_t GFishFarmInfo::IsOkToCreateAtPos(const MapCoords& coords, float y_angle, float scale) const
{
	return coords.IsCoastal() && coords.FindType(OBJECT_TYPE_FISH_FARM, NULL) == NULL;
}

uint32_t FishFarm::Process()
{
	const GFishFarmInfo* fishFarmInfo = (const GFishFarmInfo*)info;
	if (GGame::g_game->GetGameTurn() % fishFarmInfo->FoodGrowthInterval == 0)
	{
		FoodAmount += 1.0f;
	}
	if (FoodAmount < 0.0f)
	{
		FoodAmount = 0.0f;
	}
	else if (FoodAmount > GetFoodValue(FOOD_TYPE_RESOURCE))
	{
		FoodAmount = GetFoodValue(FOOD_TYPE_RESOURCE);
	}
	if (Rush != NULL)
	{
		Rush->Density = FoodAmount / GetFoodValue(FOOD_TYPE_RESOURCE);
	}
	return true;
}

float FishFarm::GetFoodValue(FOOD_TYPE type)
{
	if (type == info->GetFoodType() || type == FOOD_TYPE_RESOURCE)
	{
		return (GetFoodType() & FOOD_TYPE_RESOURCE) != 0 ? info->FoodValue : 0.0f;
	}
	return 0.0f;
}

int FishFarm::GetNumFishermenSpaces()
{
	return ((const GFishFarmInfo*)info)->MaxFishermen - villagers.count;
}

float FishFarm::GetPercentFull()
{
	return 1.0f;
}

void FishFarm::AddFisherman(Villager* villager)
{
	villagers.Add(villager);
	villager->TargetThing = this;
}

void FishFarm::RemoveFisherman(Villager* villager)
{
	villagers.Remove(villager, false);
}

uint32_t FishFarm::GetDesireToBeFished()
{
	float ratio = min((float)villagers.count / ((const GFishFarmInfo*)info)->MaxFishermen, 1.0f);
	return (uint32_t)(GetPercentFull() * (1.0f - ratio));
}

FishFarm* FishFarm::FindClosestFishFarm(const MapCoords& pos, float max_distance)
{
	FishFarm* closest = NULL;
	for (FishFarm* fishFarm = GGame::g_game->GameLists.FishFarms.Get(); fishFarm != NULL;
	     fishFarm = fishFarm->next.Get())
	{
		float distance = GUtils::GetDistanceInMetres(pos, fishFarm->Pos);
		if (distance < max_distance)
		{
			max_distance = distance;
			closest = fishFarm;
		}
	}
	return closest;
}

bool32_t FishFarm::Save(GameOSFile& file)
{
	if (MultiMapFixed::Save(file))
	{
		file.WriteSafe(villagers);
		file.WritePtr(town.Get());
		file.WriteIt(field_0x90);
		file.WriteIt(FoodAmount);
		return true;
	}
	return false;
}

bool32_t FishFarm::Load(GameOSFile& file)
{
	if (MultiMapFixed::Load(file))
	{
		file.ReadSafe(villagers);
		file.ReadPtr((GameThing**)&town);
		file.ReadIt(field_0x90);
		file.ReadIt(FoodAmount);
		return true;
	}
	return false;
}

bool32_t FishFarm::ValidForPlaceInHand(GInterfaceStatus* status)
{
	const GPotInfo* potInfo = &GPotInfo::GetInfo()[POT_INFO_HAND_FOOD];
	potInfo->GetResourceValue();
	return GetFoodValue(FOOD_TYPE_RESOURCE) > 0.0f;
}

bool32_t FishFarm::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	const GPotInfo* potInfo = &GPotInfo::GetInfo()[POT_INFO_HAND_FOOD];
	uint32_t        resource = (uint32_t)potInfo->GetResourceValue();
	if (GetFoodValue(FOOD_TYPE_RESOURCE) > 0.0f)
	{
		Pot* pot = Pot::Create(Pos, potInfo, resource, NULL, GetTown(), 0, 0.0f, 1.0f, false);
		if (pot != NULL)
		{
			status->PlaceObjectInMagicHand(pot);
		}
	}
	return false;
}

uint32_t FishFarm::GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager)
{
	if (status->GetPlayer() == villager->GetPlayer())
	{
		return VILLAGER_DISCIPLE_FISHERMAN;
	}
	return VILLAGER_DISCIPLE_NONE;
}

bool32_t FishFarm::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	return true;
}

RESOURCE_TYPE FishFarm::GetResourceType()
{
	return RESOURCE_TYPE_FOOD;
}

bool32_t FishFarm::NetworkFriendlyStartLockedSelect(GInterfaceStatus* status)
{
	RESOURCE_TYPE   type = GetResourceType();
	const GPotInfo* handInfo = &GPotInfo::GetInfo()[GetHandPotInfoType()];
	uint32_t        amount = (uint32_t)min((float)handInfo->StartMultiPickupAmount, GetFoodValue(FOOD_TYPE_RESOURCE));
	if (amount > 0)
	{
		bool poisoned = false;
		Pot* pot = Pot::Create(status->Pos, handInfo, amount, NULL, GetTown(), 0, 0.0f, 1.0f, false);
		if (pot != NULL)
		{
			pot->SetPoisoned(poisoned || pot->IsPoisoned());
			status->PlaceObjectInMagicHand(pot);
			status->MultiPickupPlayer = GetPlayer();
			PSysGlobal::StartMultiPickup(status, Pos, PSysGlobal::PICKUP_TYPE_FOOD_FISH);
			return true;
		}
	}
	return false;
}

bool32_t FishFarm::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info)
{
	return true;
}

bool32_t FishFarm::NetworkUnfriendlyEndLockedSelect()
{
	return false;
}

bool32_t FishFarm::NetworkFriendlyEndLockedSelect(GInterfaceStatus* status)
{
	PSysGlobal::StopMultiPickup(status);
	if (status->GetPlayer() == GGame::g_game->MyPlayer())
	{
		Object* object = GGame::g_game->MyInterface()->GetStatus()->GetFirstObjectInCurrentHand();
		Pot*    pot = dynamic_cast<Pot*>(object);
		if (pot != NULL)
		{
			ToolTips::ForceToolTips(HELP_TEXT_TOOLTIP_AMOUNT, (float)pot->ResourceAmount);
		}
	}
	return true;
}

uint32_t FishFarm::GetHandPotInfoType() const
{
	return POT_INFO_HAND_FOOD;
}

uint32_t FishFarm::ProcessInInteract(GInterfaceStatus* status)
{
	Object* object = status->GetFirstObjectInCurrentHand();
	Pot*    pot = dynamic_cast<Pot*>(object);
	if (pot != NULL)
	{
		RESOURCE_TYPE   type = GetResourceType();
		const GPotInfo* handInfo = &GPotInfo::GetInfo()[GetHandPotInfoType()];
		uint32_t        amount = handInfo->GetAmountToPickUpDuringMultiPickup(status->GetMultiPickupTicks());
		PSysGlobal::SetMultiPickUpFraction(status, PSysGlobal::PICKUP_TYPE_FOOD_FISH,
		                                   handInfo->GetSoundFractionThroughMultiPickUp(status->GetMultiPickupTicks()));
		amount = (uint32_t)min((float)amount, GetFoodValue(FOOD_TYPE_RESOURCE));
		int room = pot->GetInfo()->MaxHandResource;
		if (room != 0)
		{
			room -= pot->GetResource(pot->GetResourceType());
			room = max(0, room);
			if (room < (int)amount)
			{
				amount = room;
			}
		}
		if (RemoveFood(amount) > 0)
		{
			pot->AddResource(type, amount, status, false, NULL, 0);
			if (GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE)
			{
				PSysGlobal::StopMultiPickup(status);
			}
			if (status->GetPlayer() == GGame::g_game->MyPlayer())
			{
				ToolTips::ForceToolTips(HELP_TEXT_TOOLTIP_AMOUNT, (float)pot->ResourceAmount);
			}
			return true;
		}
		PSysGlobal::StopMultiPickup(status);
	}
	return false;
}
