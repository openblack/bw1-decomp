#include "GameTimeConstants.h"
#include "Villager.h"

#include "BigForest.h"
#include "BuildingSite.h"
#include "FelledTree.h"
#include "Forest.h"
#include "ObjectMovementConstants.h"
#include "Player.h"
#include "StoragePit.h"
#include "Town.h"
#include "TownInfo.h"
#include "Tree.h"
#include "Utils.h"
#include "VillagerInfo.h"

bool32_t Villager::CheckSatisfyWoodDesire()
{
	BigForest* bigForest;
	Forest*    forest;
	switch (DecideHowToGetWood(false, &bigForest, &forest))
	{
	case WOOD_SOURCE_STORAGE_PIT:
		return GotoStoragePitForDropOff();
	case WOOD_SOURCE_BIG_FOREST: {
		SetupMoveToOnFootpath(*bigForest, bigForest->GetArrivePos(this), VILLAGER_STATE_ARRIVES_AT_BIG_FOREST);
		return true;
	}
	case WOOD_SOURCE_FOREST:
		return VillagerGotoForest(forest, VILLAGER_STATE_FORESTER_ARRIVES_AT_FOREST);
	}
	return false;
}

uint32_t Villager::DecideHowToGetWood(int forBuilding, BigForest** bigForest, Forest** forest)
{
	MapCoords   storagePos;
	StoragePit* pit = GetStoragePit();
	float       maxDistance = GTownInfo::GetInfo()->ForestSearchDistance;
	uint32_t    woodInPit;
	if (pit != NULL && pit->IsFunctional())
	{
		storagePos = pit->GetArrivePos();
		woodInPit = pit->GetResource(RESOURCE_TYPE_WOOD);
	}
	else
	{
		Object* source = (Object*)GetTown()->GetTemporaryResourceStorePotOrPos(Pos, storagePos, RESOURCE_TYPE_WOOD);
		woodInPit = source->GetResource(RESOURCE_TYPE_WOOD);
	}

	int16_t woodCapacity = GetWoodCapacity();
	float   pitWeight;
	float   forestWeight;
	if (forBuilding)
	{
		forestWeight = WOOD_DESIRE_FOREST_BUILDING_WEIGHT;
		if (woodInPit > GetWoodCapacity())
			pitWeight = 1.0f;
		else
			pitWeight = 0.0f;
	}
	else
	{
		const GVillagerInfo* villagerInfo = GetInfo();
		pitWeight = 1.0f - ((float)GetWoodCapacity() + WOOD_DESIRE_EPSILON) /
		                       ((float)villagerInfo->MaxWoodCarried + WOOD_DESIRE_EPSILON);
		forestWeight = 1.0f - pitWeight;
	}

	float pitDesire = GUtils::GetDistanceModifier(storagePos.GetDistance(Pos), maxDistance) * pitWeight;

	Forest* nearest = NULL;
	Town*   town = GetTown();
	float   forestDesire;
	if (town != NULL)
	{
		nearest = town->FindNearestForestToPos(Pos);
		if (nearest != NULL)
			forestDesire = GUtils::GetDistanceModifier(nearest->Pos.GetDistance(Pos), maxDistance) * forestWeight;
	}
	if (nearest == NULL)
	{
		nearest = Forest::FindClosestForest(Pos, maxDistance, false);
		if (nearest != NULL)
			forestDesire = GUtils::GetDistanceModifier(nearest->Pos.GetDistance(Pos), maxDistance) * forestWeight;
		else
			forestDesire = 0.0f;
	}

	if (pitDesire > forestDesire)
		return WOOD_SOURCE_STORAGE_PIT;
	if (forestDesire != 0.0f && nearest != NULL)
	{
		if (nearest->BigForestObject != NULL)
		{
			*bigForest = nearest->BigForestObject;
			return WOOD_SOURCE_BIG_FOREST;
		}
		*forest = nearest;
		return WOOD_SOURCE_FOREST;
	}
	return WOOD_SOURCE_NONE;
}

bool32_t Villager::ForesterGotoForest()
{
	return CheckSatisfyWoodDesire();
}

bool32_t Villager::VillagerGotoForest(Forest* forest, VILLAGER_STATES state)
{
	Tree*     centre = forest->GetForestCentreTree();
	MapCoords coords;
	if (centre != NULL)
		coords = centre->GetWorkingPos(this);
	else
		coords = forest->Pos;
	if (SetupMoveToWithHug(coords, state))
	{
		action.SetState(LIVING_ACTION_INDEX_TOP, VILLAGER_STATE_FORESTER_MOVE_TO_FOREST);
		return true;
	}
	return false;
}

bool32_t Villager::ForesterMoveToForest()
{
	switch (MoveToPos())
	{
	case OBJECT_MOVE_RESULT_CHANGED_CELL:
		if (MoveState == MOVE_TO_STATES_MOVING)
		{
			short angleOffsets[3] = {-FORESTER_SEARCH_ANGLE_OFFSET, 0, FORESTER_SEARCH_ANGLE_OFFSET};
			float bestDistance = FORESTER_TREE_SEARCH_START_DISTANCE;
			Tree* bestTree = NULL;
			for (int i = 0; i < 3; i++)
			{
				uint16_t  angle = GetGameAngle() + angleOffsets[i];
				MapCoords searchPos = Pos + GUtils::GetPosFromAngle(angle, FORESTER_NEARBY_TREE_DISTANCE);
				Tree*     tree = dynamic_cast<Tree*>(searchPos.FindType(OBJECT_TYPE_FOREST_TREE, NULL));
				while (tree != NULL)
				{
					if (tree->GetForest() != NULL)
					{
						float distance = GUtils::GetDistanceInMetres(tree->GetWorkingPos(this), searchPos);
						if (distance < bestDistance)
						{
							bestDistance = distance;
							bestTree = tree;
						}
					}
					tree = dynamic_cast<Tree*>(searchPos.FindType(OBJECT_TYPE_FOREST_TREE, tree));
				}
			}
			if (bestTree != NULL)
			{
				SetupMoveToWithHug(bestTree->GetWorkingPos(this), VILLAGER_STATE_FORESTER_ARRIVES_AT_FOREST);
				return true;
			}
		}
		break;
	case MOVE_TO_STATES_REACHED_DESTINATION:
		break;
	}
	return true;
}

bool32_t Villager::ForesterArrivesAtForest()
{
	Tree* tree;
	switch (FindTreeNearVillager(&tree))
	{
	case FOUND_TREE_NONE: {
		Forest* empty = Forest::FindClosestForest(Pos, FORESTER_EMPTY_FOREST_SEARCH_DISTANCE, true);
		if (empty != NULL)
			empty->ToBeDeleted(false);
		break;
	}
	case FOUND_TREE_NEARBY: {
		MapCoords coords = tree->GetWorkingPos(this);
		return SetupMoveToWithHug(coords, VILLAGER_STATE_FORESTER_ARRIVES_AT_FOREST) != 0;
	}
	case FOUND_TREE_TOUCHING:
		TargetThing = NULL;
		SetGameAngle(GameAngle - FORESTER_CHOP_ANGLE_OFFSET);
		PlayAnimThenSetState(VILLAGER_STATE_FORESTER_CHOPS_TREE, 1);
		return true;
	}
	SetTopState(VILLAGER_STATE_FORESTER_FINISHED_FORESTERING);
	return ForesterFinishedForestering();
}

bool32_t Villager::ArrivesAtBigForest()
{
	int   woodCapacity = GetWoodCapacity();
	Town* town = GetTown();
	if (town != NULL && woodCapacity != 0)
	{
		Forest* nearest = town->FindNearestForestToPos(Pos);
		if (nearest != NULL)
		{
			BigForest* bigForest = nearest->BigForestObject;
			if (bigForest != NULL)
			{
				MapCoords arrivePos = bigForest->GetArrivePos(this);
				if (AreWeThere(arrivePos, 0.0f))
				{
					uint32_t wood = bigForest->RemoveResource(RESOURCE_TYPE_WOOD, woodCapacity, NULL, NULL);
					if (wood != 0)
					{
						PickupWood((short)wood, (uint8_t)bigForest->GetCarriedTreeType());
						GotWoodDecideWhatToDo();
					}
				}
				else
				{
					SetupMoveToWithHug(arrivePos, GetFinalState());
					return true;
				}
			}
		}
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::ArrivesAtBigForestForBuilding()
{
	return true;
}

bool32_t Villager::ForesterChopsTree()
{
	if (TargetThing == NULL)
	{
		Tree* tree;
		if (FindTreeNearVillager(&tree))
		{
			TargetThing = FelledTree::Create(tree, this);
			tree->ToBeDeleted(false);
			return true;
		}
	}
	if (TargetThing != NULL && (((GameThingWithPos*)TargetThing)->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) &&
	    TargetThing->IsAvailable() == true)
	{
		return true;
	}
	TargetThing = NULL;
	SetTopState(VILLAGER_STATE_FORESTER_FINISHED_FORESTERING);
	return true;
}

bool32_t Villager::ForesterChopsTreeForBuilding()
{
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::ForesterFinishedForestering()
{
	if (ResourceHeld[RESOURCE_TYPE_WOOD] > 0)
		return GotWoodDecideWhatToDo();
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::TakeWoodFromTreeForBuilding()
{
	return TakeWoodFromTree();
}

bool32_t Villager::TakeWoodFromPotForBuilding()
{
	return TakeWoodFromPot();
}

bool32_t Villager::TakeWoodFromPot()
{
	return true;
}

bool32_t Villager::TakeWoodFromTree()
{
	Tree* tree;
	if (FindTreeNearVillager(&tree))
	{
		if (GetPlayer() != NULL)
			GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_FOR_WOOD, 0.5f, Pos);
		SetTopState(VILLAGER_STATE_FORESTER_ARRIVES_AT_FOREST);
		return ForesterArrivesAtForest();
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::GotWoodDecideWhatToDo()
{
#ifndef VERSION_BW1W100
	if ((uint16_t)ResourceHeld[RESOURCE_TYPE_WOOD] > 0 &&
	    (!IsDisciple() || GVillagerInfo::GetDiscipleInfo()[DiscipleType].UsesNothingToDoState != true))
#else
	if ((uint16_t)ResourceHeld[RESOURCE_TYPE_WOOD] > 0 &&
	    GVillagerInfo::GetDiscipleInfo()[DiscipleType].UsesNothingToDoState != true)
#endif
	{
		if (GetBuildingSite() != NULL)
		{
			Town* town = GetTown();
			if (town != NULL && town->IsBuildingSiteValid(GetBuildingSite()) &&
			    (GetBuildingSite()->IsBuilderNeeded() || DiscipleType == VILLAGER_DISCIPLE_BUILDER) &&
			    GotoBuildingSite(GetBuildingSite()) == true)
			{
				return true;
			}
		}
		if (!CheckNeededForBuilding())
		{
			SetTopState(VILLAGER_STATE_GOTO_STORAGE_PIT_FOR_DROP_OFF);
		}
		return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

int Villager::FindTreeNearVillager(Tree** found_tree)
{
	float     bestDist = FORESTER_NEAR_TREE_START_DISTANCE;
	Tree*     bestTree = NULL;
	MapCoords searchCoords = Pos;
	long      spiralA = 1;
	long      spiralB = 1;
	int       count = FORESTER_NEAR_TREE_SPIRAL_SIZE;
	do
	{
		Tree* tree = dynamic_cast<Tree*>(searchCoords.FindType(OBJECT_TYPE_FOREST_TREE, NULL));
		if (tree != NULL && !(tree->Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE))
		{
			MapCoords workPos = tree->GetWorkingPos(this);
			float     dist = GUtils::GetDistanceInMetres(Pos, workPos);
			if (dist < bestDist)
			{
				bestDist = dist;
				bestTree = tree;
			}
		}
		searchCoords += *GUtils::Spiral(spiralA, spiralB);
		--count;
	} while (count != 0);
	if (bestTree != NULL)
	{
		*found_tree = bestTree;
		MapCoords bp = bestTree->GetWorkingPos(this);
		return IsTouching(bp) ? FOUND_TREE_TOUCHING : FOUND_TREE_NEARBY;
	}
	return FOUND_TREE_NONE;
}

bool32_t Villager::ExitForesting(unsigned char state)
{
	TargetThing = NULL;
	return true;
}
