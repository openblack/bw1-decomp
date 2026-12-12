#include <math.h> /* For cos, sin */

#include <LH3DDivers.h>                              /* For class FishRush */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DMem.h>    /* For LH3DMem */

#include "GameTimeConstants.h"
#include "FishFarm.h"
#include "FishFarmInfo.h"
#include "Landscape.h" /* For GLandscape */
#include "Town.h"

// BW1W120 00c37bf4 BW1M119 011cf510 (LHCombined Release)
extern bool32_t caca_jc_bodge;

uint32_t FishFarm::GetSaveType()
{
	return GAME_THING_TYPE_PILE_FISH_FARM;
}

bool FishFarm::InteractsWithPhysicsObjects()
{
	return false;
}

RESOURCE_TYPE FishFarm::GetResourceType()
{
	return RESOURCE_TYPE_FOOD;
}

bool32_t FishFarm::CreatureMustAvoid(Creature* param_1)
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

bool32_t FishFarm::CanBePoodOn(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBePickedUpByCreature(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBeStompedOnByCreature(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBeGivenToVillager(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBePutInAStoragePit(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBeDestroyedByStoning(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBeExaminedByCreature(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBeEatenByCreature(Creature* param_1)
{
	return true;
}

bool32_t FishFarm::CanBeSleptNextToByCreature(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::IsBeingBuilt(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::NeedsRepair(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::IsLockedInInteract()
{
	return true;
}

void FishFarm::Draw() {}

bool32_t FishFarm::ValidForLockedSelectProcess(GInterfaceStatus* param_1)
{
	return true;
}

bool32_t FishFarm::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* param_1)
{
	return true;
}

bool32_t FishFarm::NetworkUnfriendlyEndLockedSelect()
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

char* FishFarm::GetDebugText()
{
	return "FishFarm:";
}

void FishFarm::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	MultiMapFixed::ToBeDeleted(delete_now);
}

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

MapCoords FishFarm::GetDoorPos()
{
	return Pos;
}

Town* FishFarm::GetTown()
{
	return town.Get();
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
		field_0x88 = (FishFarm_field_0x88_t*)NEW(340) FishRush(&pos, NULL);
	}
	else
	{
		field_0x88 = NULL;
	}
	LH3DMem::Free(waterCount);
}

GBaseInfo* GFishFarmInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = FISH_FARM_INFO_LAST;
	return Infos;
}
