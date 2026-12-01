#include "GameTimeConstants.h"
#include "VillagerStates.h"
#include "Villager.h"

#include "BigForest.h"
#include "BuildingSite.h"
#include "Game.h"
#include "GameThingWithPos.h"
#include "Landscape.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include "MultiMapFixed.h"
#include "Rand.h"
#include "Reaction.h"
#include "ReactionInfo.h"
#include "StoragePit.h"
#include "Town.h"
#include "Utils.h"
#include "VillagerInfo.h"
#include "Workshop.h"

const float  ClearAreaSearchStep = 10.0f;
static float BuildingSiteFootpathDistance = 40.0f;

// BW1W120 00758180 BW1M119 01098ee0
bool32_t Villager::CheckNeededForCivic()
{
	if (GetTown() != NULL && CheckNeededForTownDesire() == true)
		return true;
	return false;
}

// BW1W120 007581a0 BW1M119 01080060
uint32_t Villager::CheckNeededForTownDesire()
{
	if (GetTown() != NULL)
	{
		float          trigger = GetOwnDesiresTrigger();
		const bool32_t needed = GetTown()->desire.CheckVillagerNeededForTownDesire(this, trigger);
		Flags &= ~VILLAGER_FLAG_AFTER_TAP_ON_ABODE;
		return needed;
	}
	return false;
}

float Villager::GetOwnDesiresTrigger()
{
	if (Flags & VILLAGER_FLAG_AFTER_TAP_ON_ABODE)
		return 0.0f;
	float foodDesire = IsHungry() ? GetDesireForFood() : 0.0f;
#if defined(VERSION_BW1W100)
	float lifeDesire = 1.0f - POWER(GetLife(), 2);
#else
	float lifeDesire = max(GetDesireForLife() - GetInfo()->OwnDesireThreshold, 0.0f);
#endif
	float trigger = max(foodDesire, lifeDesire) + min(foodDesire, lifeDesire) * 0.5f;
	if (IsChild() && trigger <= 0.11f)
		trigger = 0.11f;
	return min(trigger, 1.0f);
}

// BW1W120 007582f0 BW1M119 0157eeb0
bool32_t Villager::CheckNeededForHarvest()
{
	if (GetTown()->IsHarvestTime())
	{
		Field* field = GetTown()->FindClosesFieldToWithFood(Pos);
		if (field != NULL && SetFarmerGotoField(field, 0))
			return true;
	}
	return false;
}

bool32_t Villager::CheckNeededForBuilding()
{
	if (GetTown()->IsBuildingHappening())
	{
		bool32_t      isBuilder = DiscipleType == VILLAGER_DISCIPLE_BUILDER;
		BuildingSite* site = GetTown()->GetBestBuildingSite(Pos, isBuilder);
		if (site != NULL && SetupBuildingObject(site) == true)
			return true;
	}
	return false;
}

// BW1W120 00758390 BW1M119 0157ec70
bool32_t Villager::RunAwayFromObjectReaction()
{
	GameThingWithPos* runFrom = ReactionObject.Get();
	if (runFrom != NULL && runFrom->IsAvailable())
	{
		float distance = GUtils::GetDistanceInMetres(&Pos, &runFrom->Pos);
		if (distance < GetReaction()->GetInfo()->MaxDistanceToRunAwayFromObject)
		{
			uint16_t angle;
			if (Pos.x == runFrom->Pos.x && Pos.z == runFrom->Pos.z)
				angle = GameAngle;
			else
				angle = GUtils::GetAngleFromXZ(runFrom->Pos, Pos);
			MapCoords destination = runFrom->Pos;
			destination.x +=
				GUtils::GetXByAngleMetersDistance(angle, GetReaction()->GetInfo()->MaxDistanceToRunAwayFromObject);
			destination.z +=
				GUtils::GetZByAngleMetersDistance(angle, GetReaction()->GetInfo()->MaxDistanceToRunAwayFromObject);
			if (destination.InBounds())
			{
				SetupMoveToWithHug(destination, VILLAGER_STATE_RUN_AWAY_FROM_OBJECT_REACTION);
				return true;
			}
		}
	}
	StopReactingAndSetState();
	return true;
}

// BW1W120 007584b0 BW1M119 0157eb40
bool32_t Villager::SetupBuildingObject(BuildingSite* site)
{
	if (GetTown() != NULL)
	{
		MultiMapFixed* building = site->GetBuilding();
		if (building != NULL)
		{
			if (building->IsBuilt() == true && building->IsRepaired())
				return false;
			if (CheckForClearArea(building->Pos, site->GetClearAreaRadius()) == true)
				return true;
			if (SetupGetBuildingSupplies(site) == true)
				return true;
		}
	}
	return false;
}

bool32_t Villager::SetupBuildingObject(MultiMapFixed* building)
{
	if (GetTown() == NULL)
		return false;

	BuildingSite* site;
	while ((site = GetTown()->GetBuildingSiteInList(building)) == NULL)
	{
		if (GetTown()->AddBuildingSite(building) == NULL)
			return false;
	}
	return SetupBuildingObject(site) == true;
}

bool32_t Villager::SetupWaitForWood(BuildingSite* site)
{
	LHPoint     offset = Pos.Get3DPoint() - site->GetBuilding()->Pos.Get3DPoint();
	const float travelDistance = GAME_FLOAT_RAND(202, 2.0f) + 2.0f;
	const float distance = offset.GetNorme();
	offset *= travelDistance / distance;
	LHPoint   destination = Pos.Get3DPoint() + offset;
	MapCoords position(destination);
	return SetupMoveToWithHug(position, VILLAGER_STATE_WAIT_FOR_WOOD);
}

// BW1W120 007586b0 BW1M119 0157e780
bool32_t Villager::WaitForWood()
{
	if (IsReadyForNewAnimation(1) && ResourceHeld[RESOURCE_TYPE_WOOD] != 0)
		SetTopState(VILLAGER_STATE_REENTER_BUILDING_STATE);
	return true;
}

// BW1W120 007586e0 BW1M119 0157e5b0
bool32_t Villager::SetupGetBuildingSupplies(BuildingSite* site)
{
	enum WoodSource
	{
		WOOD_SOURCE_STORAGE_PIT = 1,
		WOOD_SOURCE_BIG_FOREST = 2,
		WOOD_SOURCE_FOREST = 3
	};

	BigForest* bigForest;
	Forest*    forest;

	if (GetTown() == NULL)
		return false;
	if (!GetTown()->IsBuildingSiteValid(site))
		return false;
	if (!site->ShouldIGetWood(this))
		return GotoBuildingSite(site);
	if (GGame::g_game->GameFlags & GAME_FLAG_WAIT_FOR_BUILDING_WOOD)
		SetupWaitForWood(site);
	switch (DecideHowToGetWood(true, &bigForest, &forest))
	{
	case WOOD_SOURCE_STORAGE_PIT:
		return GotoStoragePitForBuildingMaterials(site);
	case WOOD_SOURCE_BIG_FOREST:
		building_site = site;
		SetupMoveToOnFootpath(*bigForest, bigForest->GetArrivePos(this), VILLAGER_STATE_ARRIVES_AT_BIG_FOREST);
		return true;
	case WOOD_SOURCE_FOREST:
		building_site = site;
		return VillagerGotoForest(forest, VILLAGER_STATE_FORESTER_ARRIVES_AT_FOREST);
	}
	return false;
}

bool32_t Villager::GotoStoragePitForBuildingMaterials(BuildingSite* site)
{
	if (GetTown() == NULL)
		return false;
	if (!GetTown()->IsBuildingSiteValid(site))
		return false;

	MapCoords position;
	if (GetWoodCapacity() <= 0)
		return GotoBuildingSite(site);

	StoragePit* storagePit = GetStoragePit();
	if (storagePit != NULL && storagePit->IsFunctional())
		position = storagePit->GetResourceNearestEdge(RESOURCE_TYPE_WOOD, this, 0);
	else
		position = GetResourceDropoffPos(RESOURCE_TYPE_WOOD);

	if (!site->BuildingWorkerList.IsThisInList(this))
	{
		if (!site->IsBuilderNeeded() && DiscipleType != VILLAGER_DISCIPLE_BUILDER)
			return false;
		if (VillagerStateTableEntry::StateTable[action.GetState(LIVING_ACTION_INDEX_TOP)].ExitState !=
		    &Villager::ExitBuilding)
			building_site = site;
	}

	if (storagePit != NULL)
		SetupMoveToOnFootpath(*storagePit, position, VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_BUILDING_MATERIALS);
	else
		SetupMoveToWithHug(position, VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_BUILDING_MATERIALS);
	return true;
}

// BW1W120 00758960 BW1M119 0157e270
bool32_t Villager::GotoWorkshopForBuildingMaterials(BuildingSite* site)
{
	if (GetTown() != NULL)
		GetTown()->IsBuildingSiteValid(site);
	return false;
}

// BW1W120 00758990 BW1M119 0157e160
bool32_t Villager::ArrivesAtStoragePitForBuildingMaterials()
{
	BuildingSite* site = building_site;
	if (site != NULL && GetTown()->IsBuildingSiteValid(site))
	{
		int woodCapacity = GetWoodCapacity();
		if (woodCapacity == 0)
		{
			if (GotoBuildingSite(site) == true)
				return true;
		}
		else
			return ArrivesAtStoragePitForResource(RESOURCE_TYPE_WOOD, woodCapacity,
			                                      VILLAGER_STATE_REENTER_BUILDING_STATE,
			                                      VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::GotoBuildingSite(BuildingSite* site)
{
	if (GetTown() == NULL || !GetTown()->IsBuildingSiteValid(site))
		return false;
	if (!site->BuildingWorkerList.IsThisInList(this) && !site->IsBuilderNeeded() &&
	    DiscipleType != VILLAGER_DISCIPLE_BUILDER)
		return false;

	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	building_site = site;
	MapCoords position = site->GetRandomBuildPos(this, &BuildPosIndex);
	if (GUtils::GetDistanceInMetres(Pos, position) > BuildingSiteFootpathDistance)
	{
		SetupMoveToOnFootpath(*site->GetBuilding(), position, VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
		return true;
	}
	SetupMoveToWithHug(position, VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
	return true;
}

// BW1W120 00758af0 BW1M119 0157dca0
bool32_t Villager::ArrivesAtBuildingSite()
{
	BuildingSite* site = building_site;
	if (!GetTown()->IsBuildingSiteValid(site))
	{
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		return true;
	}
	const long builderPositionIndex = BuildPosIndex;
	if (builderPositionIndex < 0 || builderPositionIndex >= POS_BUILDER_POSITION_COUNT)
	{
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		return true;
	}
	LHPoint*  builderPoint = &building_site->BuilderPositions.Positions[builderPositionIndex];
	MapCoords builderPosition;
	builderPosition.SetX(builderPoint->x);
	builderPosition.SetZ(builderPoint->z);
	builderPosition.altitude = 0.0f;
	if (Pos.GetDistance(builderPosition) > 0.2f)
	{
		SetupMoveToWithHug(builderPosition, VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
		return true;
	}
	if (LookAtObject(building_site->GetBuilding(), LIVING_LOOK_AT_SPEED_NORMAL) == true)
	{
		int16_t wood = ResourceHeld[RESOURCE_TYPE_WOOD];
		if (wood != 0)
		{
			building_site->AddResource(RESOURCE_TYPE_WOOD, wood, NULL, false, &Pos, 0);
			DropWood(0);
			SetStateCarriedObject();
		}
		uint16_t turnsSinceStateChange = action.TurnsSinceStateChange;
		PlayAnimThenSetState(VILLAGER_STATE_BUILDING, 1);
		action.TurnsSinceStateChange = turnsSinceStateChange;
	}
	return true;
}

bool32_t Villager::Building()
{
	BuildingSite* site = building_site;
	if (GetTown() == NULL)
		return false;
	if (!IsReadyForNewAnimation(1))
		return true;

	LivingAction& animation = action;
	animation.TurnsSinceStateChange = 0;
	if (GetTown()->IsBuildingSiteValid(site))
	{
		float workRate = 1.0f - Pos.GetAlignment() * 0.2f;
		if (workRate < 1.0f)
			workRate = 1.0f;
		else if (workRate > 1.2f)
			workRate = 1.2f;
		uint32_t wood =
			min(site->GetResource(RESOURCE_TYPE_WOOD), static_cast<uint32_t>(GetWoodUsedPerBuild() * workRate));
		MultiMapFixed* building = site->GetBuilding();
		if (wood != 0)
		{
			float progress = static_cast<float>(wood) / site->GetWoodValue();
			site->RemoveResource(RESOURCE_TYPE_WOOD, wood, NULL, NULL);
			site->BuildBy(progress);
			GetTown()->UseWood(wood);
		}
		if (site->IsAvailable() && (!building->IsBuilt() || !building->IsRepaired()))
		{
			if (site->GetResource(RESOURCE_TYPE_WOOD) != 0)
			{
				MapCoords position = site->GetNextPosFromIndex(&BuildPosIndex);
				SetupMoveToWithHug(position, VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
				return true;
			}
			return SetupGetBuildingSupplies(site);
		}
	}
	building_site = NULL;
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 00758e20 BW1M119 0157d8f0
float Villager::GetWoodUsedPerBuild()
{
	return GetInfo()->WoodUsedPerBuildCycle;
}

// BW1W120 00758e30 BW1M119 0109a440
bool32_t Villager::CheckSatisfyAbodesDesire()
{
	if (CheckNeededForBuilding() == true)
		return true;
	if (GetTown()->BuildingRequested == false)
	{
		GetTown()->BuildingRequested = true;
		if (GetTown()->RequestANewAbode(ABODE_TYPE_LIVING_QUARTERS) == true && CheckNeededForBuilding() == true)
			return true;
	}
	return false;
}

// BW1W120 00758e90 BW1M119 0157d760
bool32_t Villager::CheckSatisfyCivicBuildings()
{
	if (CheckNeededForBuilding() == true)
		return true;
	if (GetTown()->BuildingRequested == false)
	{
		GetTown()->BuildingRequested = true;
		if (GetTown()->RequestBestPlanned() == true && CheckNeededForBuilding() == true)
			return true;
	}
	return false;
}

// BW1W120 00758ef0 BW1M119 0157d720
bool32_t Villager::ArrivesAtRockForWood()
{
	return true;
}

// BW1W120 00758f00 BW1M119 0157d5c0
bool32_t Villager::GotWoodFromRock()
{
	BuildingSite* site = building_site;
	if (GetTown()->IsBuildingSiteValid(site))
	{
		site->GetBuilding()->GetNearestEdgeOfObject(this);
		if (GotoBuildingSite(site))
			return true;
	}
	return GotoStoragePitForDropOff();
}

bool32_t Villager::ReenterBuildingState()
{
	BuildingSite* site = building_site;
	if (GetTown() != NULL && GetTown()->IsBuildingSiteValid(site))
	{
		if (!site->ShouldIGetWood(this))
		{
			MapCoords position = site->GetRandomBuildPos(this, &BuildPosIndex);
			if (IsTouching(site->GetBuilding(), 0.001f))
			{
				SetTopState(VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
				return true;
			}
			if (GUtils::GetDistanceInMetres(Pos, position) > BuildingSiteFootpathDistance)
			{
				SetupMoveToOnFootpath(*site->GetBuilding(), position, VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
				return true;
			}
			SetupMoveToWithHug(position, VILLAGER_STATE_ARRIVES_AT_BUILDING_SITE);
			return true;
		}
		if (SetupGetBuildingSupplies(site) == true)
			return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

static ClearAreaPoint g_ClearAreaPoint;

bool32_t Villager::CheckForClearArea(const MapCoords& centre, float radius)
{
	g_ClearAreaPoint.BestDist = 99999.0f;
	g_ClearAreaPoint.BestObject = NULL;
	g_ClearAreaPoint.SearchVillager = this;

	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(centre, point);
	GUtils::Circle::Process(point, radius, ClearAreaPoint::ProcessPoint, ClearAreaSearchStep, true);

	if (g_ClearAreaPoint.BestObject != NULL)
	{
		if (g_ClearAreaPoint.BestDist < 2.0f)
		{
			float angle = GUtils::Get3DAngleFromXZ(centre, g_ClearAreaPoint.BestObject->Pos);
			SetGameAngle(GUtils::ConvertAngle3DToGame(angle));
			SetTopState(VILLAGER_STATE_ARRIVE_AT_PUSH_OBJECT);
			PlayAnimThenSetState(VILLAGER_STATE_ARRIVE_AT_PUSH_OBJECT, 1);
			g_ClearAreaPoint.BestObject->PushObject(this);
			return true;
		}
		SetupMoveToWithHug(g_ClearAreaPoint.BestPos, VILLAGER_STATE_ARRIVE_AT_PUSH_OBJECT);
		StateMapPos.Init(centre);
		ClearAreaRadius = radius;
		return true;
	}
	return false;
}

// BW1W120 007591e0 BW1M119 0157d1a0
bool32_t ClearAreaPoint::ProcessPoint(const LHPoint& point)
{
	MapCoords mapPosition;
	mapPosition.SetX(point.x);
	mapPosition.SetZ(point.z);
	mapPosition.altitude = 0.0f;
	for (Object* object = mapPosition.FindType(OBJECT_TYPE_ANY, NULL); object != NULL;
	     object = mapPosition.FindType(OBJECT_TYPE_ANY, object))
	{
		if (object->IsPushable() && object->CalculateForceAppliedBy(g_ClearAreaPoint.SearchVillager) > 0.05f)
		{
			MapCoords edge = object->GetNearestEdgeToPos(mapPosition);
			float     edgeDistance = GUtils::GetDistanceInMetres(g_ClearAreaPoint.SearchVillager->Pos, edge);
			if (edgeDistance < g_ClearAreaPoint.BestDist)
			{
				g_ClearAreaPoint.BestDist = edgeDistance;
				g_ClearAreaPoint.BestObject = object;
				g_ClearAreaPoint.BestPos = edge;
			}
		}
	}
	return true;
}

// BW1W120 007592e0 BW1M119 0157cf30
bool32_t Villager::ArriveAtPushObject()
{
	MapCoords pushPos(&StateMapPos);
	float     radius = ClearAreaRadius;
	if (CheckForClearArea(pushPos, radius) == true)
		return true;
	return ReenterBuildingState();
}

// BW1W120 00759330 BW1M119 0157cdc0
bool32_t Villager::CheckSatisfyToBuild()
{
	Town* town = GetTown();
	if (town != NULL)
	{
		bool32_t      isBuilder = DiscipleType == VILLAGER_DISCIPLE_BUILDER;
		BuildingSite* site = town->GetBestBuildingSite(Pos, isBuilder);
		if (site != NULL && SetupBuildingObject(site) == true)
			return true;
	}
	return false;
}

// BW1W120 00759370 BW1M119 0157cc70
bool32_t Villager::CheckSatisfyToRepair()
{
	Town* town = GetTown();
	if (town != NULL)
	{
		BuildingSite* site = town->GetBestRepairBuildingSite();
		if (site != NULL && SetupBuildingObject(site) == true)
			return true;
	}
	return false;
}

// BW1W120 007593a0 BW1M119 0157cb10
bool32_t Villager::CheckSatisfySupplyWorkshop()
{
	Town* town = GetTown();
	if (town != NULL)
	{
		Workshop* workshop = town->GetBestWorkshop(Pos, true, true);
		if (workshop != NULL)
		{
			if (ResourceHeld[RESOURCE_TYPE_WOOD] != 0)
			{
				SetupMoveToOnFootpath(*workshop, workshop->GetArrivePos(),
				                      VILLAGER_STATE_ARRIVES_AT_WORKSHOP_FOR_DROP_OFF);
				return true;
			}
			StoragePit* storagePit = GetStoragePit();
			if (storagePit != NULL && static_cast<int32_t>(storagePit->GetResource(RESOURCE_TYPE_WOOD)) > 0)
			{
				SetupMoveToOnFootpath(*storagePit, storagePit->GetArrivePos(),
				                      VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_WORKSHOP_MATERIALS);
				return true;
			}
		}
	}
	return false;
}

// BW1W120 00759450 BW1M119 0157c990
bool32_t Villager::ArrivesAtStoragePitForWorkshopMaterials()
{
	Town* town = GetTown();
	if (town == NULL)
		return false;
	StoragePit* storagePit = GetStoragePit();
	if (storagePit != NULL && storagePit->IsFunctional())
	{
		if (AreWeThere(0.0f))
		{
			Workshop* workshop = town->GetBestWorkshop(Pos, true, true);
			if (workshop != NULL)
			{
				int woodCapacity = static_cast<int16_t>(GetWoodCapacity());
				if (woodCapacity != 0)
				{
					ArrivesAtStoragePitForResource(RESOURCE_TYPE_WOOD, woodCapacity,
					                               VILLAGER_STATE_ARRIVES_AT_WORKSHOP_FOR_DROP_OFF,
					                               VILLAGER_STATE_DECIDE_WHAT_TO_DO);
					return true;
				}
			}
		}
		else
		{
			SetupMoveToOnFootpath(*storagePit, storagePit->GetArrivePos(),
			                      VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_WORKSHOP_MATERIALS);
			return true;
		}
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 00759520 BW1M119 0157c800
bool32_t Villager::ArrivesAtWorkshopForDropOff()
{
	Town* town = GetTown();
	if (town == NULL)
		return false;
	Workshop* workshop = town->GetBestWorkshop(Pos, true, true);
	if (workshop != NULL)
	{
		if (AreWeThere(workshop->GetArrivePos(), 0.0f))
		{
			int amount = ResourceHeld[RESOURCE_TYPE_WOOD];
			DropWood(amount);
			workshop->AddResource(RESOURCE_TYPE_WOOD, amount, NULL, false, NULL, 0);
		}
		else
		{
			SetupMoveToOnFootpath(*workshop, workshop->GetArrivePos(), VILLAGER_STATE_ARRIVES_AT_WORKSHOP_FOR_DROP_OFF);
			return true;
		}
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

// BW1W120 007595e0 BW1M119 0157c7a0
uint32_t Villager::CheckForScaffoldForBuildingSite(BuildingSite*)
{
	return 0x2b;
}

// BW1W120 007595f0 BW1M119 0157c760
bool Villager::IsScaffoldValid()
{
	return false;
}

// BW1W120 00759600 BW1M119 0157c710
bool32_t Villager::ExitBringScaffoldToBuildingSite(unsigned char)
{
	return true;
}

#ifndef VERSION_BW1W100
MapCoords Villager::GetPosForPushObject(Object* object, MapCoords& origin)
{
	LHPoint sphereCentre;
	LHPoint originPoint;
	GLandscape::ConvertMapCoordToLandscapePoint(origin, originPoint);

	float objectRadius;
	object->GetBoundingSphere(sphereCentre, objectRadius);
	LHPoint offset(sphereCentre);
	offset -= originPoint;
	const float offsetX = offset.x;
	float       offsetScale = GetRadius() + objectRadius;
	const float offsetY = offset.y;
	const float offsetZ = offset.z;
	if (offsetX != 0.0f || offsetY != 0.0f || offsetZ != 0.0f)
	{
		offsetScale /= SquareRoot(offsetZ * offsetZ + offsetY * offsetY + offsetX * offsetX);
		offset.x = offsetScale * offsetX;
		offset.y = offsetScale * offsetY;
		offset.z = offsetScale * offsetZ;
	}
	const float sphereZ = sphereCentre.z;
	sphereCentre.x += offset.x;
	sphereCentre.y += offset.y;
	sphereCentre.z = sphereZ + offset.z;
	MapCoords result;
	result.SetX(sphereCentre.x);
	result.SetZ(sphereCentre.z);
	result.altitude = 0.0f;
	return result;
}
#endif

bool32_t Villager::EnterBuilding(unsigned char previousState, unsigned char nextState)
{
	BuildingSite* site = building_site;
	if (!GetTown()->IsBuildingSiteValid(site))
		return false;
	if (!IsStateEntryFunctionSameAs(previousState, nextState))
		site->AddToBuildingWorkers(this);
	return true;
}

bool32_t Villager::ExitBuilding(unsigned char state)
{
	if (!IsStateExitFunctionSameAs(state))
	{
		if (GetTown() != NULL)
		{
			BuildingSite* site = building_site;
			if (GetTown()->IsBuildingSiteValid(site))
				building_site->RemoveFromBuildingWorkers(this);
		}
		building_site = NULL;
	}
	return true;
}
