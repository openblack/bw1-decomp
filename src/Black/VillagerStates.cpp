#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h> /* For EighthScale */
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>  /* For PI_OVER_2 */
#include "GameYearConstants.h"
#include "VillagerStates.h"
#include "VillagerStateTableInfo.h"

#include <stdlib.h> /* For max */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>    /* For LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h> /* For struct LH3DMapCoords */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>      /* For LH3DAnim::GetPackedAnim */
#include <Lionhead/LH3DLib/development/LH3DMath.h>      /* For TWO_PI, QUARTER_PI_F, EIGHTH_PI_F */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>      /* For LH3DMesh::GetPackedMesh */
#include <Lionhead/LH3DLib/development/EvilOrAngel.h>   /* For EvilOrAngel */
#include <Lionhead/LH3DLib/development/LHPoint.h>       /* For struct LHPoint */

#include "chlasm/Enum.h"

#include "Abode.h"
#include "ColourConstants.h" /* For White */
#include "TownInfo.h"        /* For GTownInfo */
#include "MaxFloat.h"        /* For MaxFloat */
#include "Player.h"          /* For GPlayer::GetTempFirstInterfaceStatus */
#include "Creature.h"
#include "CreaturePhysical.h" /* For CreaturePhysical::ObjectCarried */
#include "FireEffect.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "GameThing.h"
#include "GraveYard.h"
#include "Interface.h"
#include "VillagerInfo.h"
#include "MapCoords.h"
#include "MultiMapFixed.h"
#include "Object.h"
#include "Pot.h"
#include "Rand.h"
#include "Reaction.h"
#include "ReactionInfo.h"
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include "SpecialVillagerInfo.h"
#endif
#include "StoragePit.h"
#include "Town.h"
#include "Utils.h"
#include "Villager.h"

// BW1W120 00db9e58 BW1M119 null
static float UnusedStaticAngle;
// BW1W120 00dcb160 BW1M119 null
static float UnusedStaticFloat;

GVillagerStateTableInfo GVillagerStateTableInfo::Info[VILLAGER_STATE_LAST_STATE];

bool32_t Villager::GotoStoragePitForDropOff()
{
	if (GetStoragePit() != NULL && GetStoragePit()->IsFunctional())
	{
		MapCoords arrivePos = GetStoragePit()->GetArrivePos();
		SetupMoveToOnFootpath(*GetStoragePit(), arrivePos, VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_DROP_OFF);
		return true;
	}
	RESOURCE_TYPE resourceType;
	GetResourceHeld(resourceType);
	if (resourceType == RESOURCE_TYPE_FOOD || resourceType == RESOURCE_TYPE_WOOD)
	{
		MapCoords dropoffPos = GetResourceDropoffPos(resourceType);
		SetupMoveToWithHug(dropoffPos, VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_DROP_OFF);
		return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return false;
}

bool32_t Villager::ArrivesAtStoragePitForDropOff()
{
	RESOURCE_TYPE resourceHeld;
	unsigned long held = GetResourceHeld(resourceHeld);
	if (held)
	{
		StoragePit* storagePit = GetStoragePit();
		if (storagePit != NULL && storagePit->IsFunctional())
		{
			if (AtStructureAddResource(storagePit, resourceHeld, held, false) == VILLAGER_STATE_GO_HOME)
			{
				return true;
			}
			SetupMoveToOnFootpath(*storagePit, storagePit->GetArrivePos(), VILLAGER_STATE_DECIDE_WHAT_TO_DO);
			return true;
		}
		if (GetTown() != NULL)
		{
			MapCoords storePos;
			Pot*      pot = (Pot*)GetTown()->GetTemporaryResourceStorePotOrPos(Pos, storePos, resourceHeld);
			if (pot != NULL)
			{
				if (AreWeThere(storePos, 0.0f))
				{
					pot->AddResource(resourceHeld, held, NULL, false, NULL, 0);
					if (resourceHeld == RESOURCE_TYPE_FOOD)
					{
						DropFood((uint16_t)held);
					}
					else
					{
						DropWood((uint16_t)held);
					}
				}
				else
				{
					SetupMoveToWithHug(storePos, GetFinalState());
					return true;
				}
			}
		}
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::GotoStoragePitForFood()
{
	if (GetStoragePit() != NULL && GetStoragePit()->IsFunctional())
	{
		MapCoords arrivePos = GetStoragePit()->GetArrivePos();
		SetupMoveToOnFootpath(*GetStoragePit(), arrivePos, VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_FOOD);
		return true;
	}
	else
	{
		MapCoords dropoffPos = GetResourceDropoffPos(RESOURCE_TYPE_FOOD);
		SetupMoveToWithHug(dropoffPos, VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_FOOD);
		return true;
	}
}

bool32_t Villager::ArrivesAtStoragePitForFood()
{
	return ArrivesAtStoragePitForResource(RESOURCE_TYPE_FOOD, GetAmountOfFoodRequiredForMeal(),
	                                      VILLAGER_STATE_DECIDE_WHAT_TO_DO, VILLAGER_STATE_DECIDE_WHAT_TO_DO);
}

bool32_t Villager::ArrivesAtStoragePitForResource(RESOURCE_TYPE resource_type, unsigned long amount,
                                                  VILLAGER_STATES arrive_state, VILLAGER_STATES fail_state)
{
	if (amount > 0)
	{
		if (GetStoragePit() != NULL && GetStoragePit()->IsFunctional())
		{
			amount = min(amount, GetStoragePit()->GetResource(resource_type));
			if (amount > 0)
			{
				uint32_t result = AtStructureRemoveResource(GetStoragePit(), resource_type, amount, NULL);
				if (result == VILLAGER_STATE_GO_HOME)
				{
					return VILLAGER_STATE_GO_HOME;
				}
				if (result == 1 && arrive_state != VILLAGER_STATE_INVALID_STATE)
				{
					SetupMoveToOnFootpath(*GetStoragePit(), GetStoragePit()->GetArrivePos(), arrive_state);
					return true;
				}
			}
			SetTopState(fail_state);
			return false;
		}
		if (GetTown() != NULL)
		{
			MapCoords storePos;
			Pot*      pot = (Pot*)GetTown()->GetTemporaryResourceStorePotOrPos(Pos, storePos, resource_type);
			if (pot != NULL)
			{
				LHPoint edgePos = pot->GetNearestEdgeOfObject(this);
				storePos.SetX(edgePos.x);
				storePos.SetZ(edgePos.z);
				storePos.SetAltitude(edgePos.y - LH3DIsland::GetAltitude(edgePos));
				if (AreWeThere(storePos, 0.0f))
				{
					pot->RemoveResource(resource_type, amount, NULL, NULL);
					PickupResource(resource_type, (int16_t)amount, (uint8_t)pot->GetCarriedTreeType());
					if (arrive_state != VILLAGER_STATE_INVALID_STATE)
					{
						SetTopState(arrive_state);
						return true;
					}
					SetTopState(fail_state);
					return false;
				}
				SetupMoveToWithHug(storePos, GetFinalState());
				return VILLAGER_STATE_GO_HOME;
			}
		}
	}
	SetTopState(fail_state);
	return true;
}

bool32_t Villager::ArrivesAtHomeWithFood()
{
	if (GetAbode())
	{
		GetAbode()->AddResource(RESOURCE_TYPE_FOOD, (int16_t)DropFood(0), NULL, false, NULL, 0);
	}
	return ArrivesHome();
}

bool32_t Villager::CheckTrader()
{
	if (TradeTown == NULL)
	{
		return false;
	}
	float woodDesire = TradeTown->desire.RawDesire[TOWN_DESIRE_INFO_FOR_WOOD] +
	                   TradeTown->desire.DesireBoost[TOWN_DESIRE_INFO_FOR_WOOD] +
	                   TradeTown->desire.DesireCheat[TOWN_DESIRE_INFO_FOR_WOOD];
	float foodDesire = TradeTown->desire.RawDesire[TOWN_DESIRE_INFO_FOR_FOOD] +
	                   TradeTown->desire.DesireBoost[TOWN_DESIRE_INFO_FOR_FOOD] +
	                   TradeTown->desire.DesireCheat[TOWN_DESIRE_INFO_FOR_FOOD];
	if (foodDesire > woodDesire)
	{
		TradeResource = RESOURCE_TYPE_FOOD;
		VILLAGER_STATES state = (VILLAGER_STATES)CheckTraderPickUpOrDropOff(RESOURCE_TYPE_FOOD);
		SetTopState(state);
		return true;
	}
	if (woodDesire != 0.0f)
	{
		TradeResource = RESOURCE_TYPE_WOOD;
		VILLAGER_STATES state = (VILLAGER_STATES)CheckTraderPickUpOrDropOff(RESOURCE_TYPE_WOOD);
		SetTopState(state);
		return true;
	}
	return SetTraderNothingToDo();
}

#ifndef VERSION_BW1W100
bool32_t Villager::CheckMissionary()
{
	return false;
}
#endif

bool32_t Villager::CheckTraderPickUpOrDropOff(RESOURCE_TYPE resource_type)
{
	MapCoords dropoffPos = GetResourceDropoffPos(resource_type);
	Town*     town = GetTown();
	SetTown(TradeTown);
	MapCoords tradeDropoffPos = GetResourceDropoffPos(resource_type);
	SetTown(town);
	float dropOffScore = (float)GetResourceHeld(resource_type) / GetInfo()->MaxTraderFoodCarried;
	float pickUpScore = 1.0f - dropOffScore;
	dropOffScore *=
		GUtils::GetDistanceModifier(GUtils::GetDistanceInMetres(Pos, tradeDropoffPos), VILLAGER_TRADE_DISTANCE);
	pickUpScore *= GUtils::GetDistanceModifier(GUtils::GetDistanceInMetres(Pos, dropoffPos), VILLAGER_TRADE_DISTANCE);
	return pickUpScore > dropOffScore ? VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_TRADER_PICK_UP
	                                  : VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_TRADER_DROP_OFF;
}

bool32_t Villager::ArrivesAtStoragePitForTraderPickUp()
{
	RESOURCE_TYPE resourceType = TradeResource;
	if (resourceType != RESOURCE_TYPE_FOOD && resourceType != RESOURCE_TYPE_WOOD)
	{
		return false;
	}
	float amount =
		resourceType == RESOURCE_TYPE_FOOD ? GetInfo()->MaxTraderFoodCarried : GetInfo()->MaxTraderWoodCarried;
	amount -= GetResourceHeld(resourceType);
	bool32_t arrived = ArrivesAtStoragePitForResource(resourceType, amount, VILLAGER_STATE_DECIDE_WHAT_TO_DO,
	                                                  VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	if (!arrived)
	{
		return SetTraderNothingToDo();
	}
	return arrived;
}

bool32_t Villager::ArrivesAtStoragePitForTraderDropOff()
{
	Town* town = GetTown();
	Town* tradeTown = TradeTown;
	SetTown(tradeTown);
	int16_t  woodDropped = ResourceHeld[RESOURCE_TYPE_WOOD];
	int16_t  foodDropped = ResourceHeld[RESOURCE_TYPE_FOOD];
	bool32_t result = ArrivesAtStoragePitForDropOff();
	woodDropped -= ResourceHeld[RESOURCE_TYPE_WOOD];
	foodDropped -= ResourceHeld[RESOURCE_TYPE_FOOD];
	SetTown(town);
	if (town != NULL)
	{
		town->stats.TotalWood -= woodDropped;
		town->stats.TotalFood -= foodDropped;
	}
	if (tradeTown != NULL)
	{
		tradeTown->stats.TotalWood += woodDropped;
		tradeTown->stats.TotalFood += foodDropped;
	}
	return result;
}

bool32_t Villager::SetTraderNothingToDo()
{
	Town* town = GetTown();

	SetTown(TradeTown);
	if (!SetDiscipleNothingToDo())
	{
		SetTown(town);
		return false;
	}
	SetTown(town);
	return true;
}

bool32_t Villager::SetupBreederDisciple()
{
	if (IsPregnant())
	{
		SetTopState(VILLAGER_STATE_GO_HOME);
		return true;
	}
	Town* town = GetTown();
	if (town != NULL &&
	    (float)(int)(town->stats.NumChildren - town->stats.MaxChildrenInAbodes) <
	        town->GetInfo()->BreederPopulationMargin &&
	    (float)(int)(town->stats.NumAdults - town->stats.MaxVillagersInAbodes) <
	        town->GetInfo()->BreederPopulationMargin * 4.0f)
	{
		Abode* closestAbode = NULL;
		float  closestDistance = VILLAGER_BREEDER_ABODE_DISTANCE;
		for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
		{
			float distance = GUtils::GetDistanceInMetres(Pos, abode->Pos);
			if (distance < closestDistance)
			{
				closestDistance = distance;
				closestAbode = abode;
			}
		}
		MapCoords destination;
		if (closestAbode == NULL)
		{
			destination = GetResourceDropoffPos(RESOURCE_TYPE_FOOD);
			destination =
				destination + GUtils::GetPosFromAngle((GAME_FLOAT_RAND(345, TWO_PI)),
			                                          (GAME_FLOAT_RAND(345, VILLAGER_BREEDER_NO_ABODE_RANGE)) +
			                                              VILLAGER_BREEDER_NO_ABODE_MIN);
			SetupMoveToPos(destination, VILLAGER_STATE_BREEDER_DISCIPLE);
		}
		else
		{
			destination = closestAbode->GetArrivePos();
			float angle = GUtils::Get3DAngleFromXZ(closestAbode->Pos, destination);
			float sign = GAME_RAND(352, 2) != 0 ? 1.0f : -1.0f;
			angle += (GAME_FLOAT_RAND(352, QUARTER_PI_F)) * sign;
			float radius =
				(GAME_FLOAT_RAND(353, closestAbode->Get2DRadius() * 0.5f)) + closestAbode->Get2DRadius() * 0.5f;
			destination = destination + GUtils::GetPosFromAngle(angle, radius);
			SetupMoveToOnFootpath(*closestAbode, destination, VILLAGER_STATE_BREEDER_DISCIPLE);
		}
		Partner = NULL;
		WanderArea.Init(destination);
		return true;
	}
	return false;
}

bool32_t Villager::BreederDisciple()
{
	if (!IsPregnant())
	{
		if (GetTown()->desire.GetSortedDesire(0)->Type != TOWN_DESIRE_INFO_FOR_SLEEP)
		{
			if (TurnsUntilNextStateChange-- > 0)
			{
				return true;
			}
			SetupWander(WanderArea, VILLAGER_STATE_BREEDER_DISCIPLE);
			return true;
		}
	}
	SetTopState(VILLAGER_STATE_GO_HOME);
	return true;
}

bool32_t Villager::MissionaryDisciple()
{
	Abode* abode = GUtils::FindClosestAbode(Pos, TRIBE_TYPE_NONE, false, false, false);
	if (abode != NULL)
	{
		abode->GetTown()->AddMissionary(this, GetTown()->GetPlayer());
		ForceMoveVillagerToAbode(abode);
		SetTopState(VILLAGER_STATE_GO_HOME_AND_CHANGE);
		return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::EnterBreeder(uint8_t current, uint8_t destination)
{
	if ((GGame::g_game->GameFlags & GAME_FLAG_CLEARING_MAP) == 0)
	{
		Reaction::CreateReaction(this, REACTION_REACT_TO_BREEDER, GetPlayer(), 1);
	}
	return true;
}

bool32_t Villager::ExitBreeder(uint8_t state)
{
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(this, REACTION_REACT_TO_BREEDER);
	return true;
}

uint32_t Villager::AtStructureRemoveResource(MultiMapFixed* structure, RESOURCE_TYPE resource_type,
                                             unsigned long amount, bool* unused)
{
	MapCoords workingPos;
	workingPos = structure->GetResourceNearestEdge(resource_type, this, 1);
	if (Pos.IsCloseToEqual(workingPos, GetRadius()) == 1)
	{
		int taken = (int16_t)GetResourceFrom(structure, resource_type, (int16_t)amount);
		if (taken == 0)
		{
			return 0;
		}
		return taken < amount ? VILLAGER_STATE_GO_HOME : 1;
	}
	SetupMoveToWithHug(workingPos, GetFinalState());
	return VILLAGER_STATE_GO_HOME;
}

uint32_t Villager::AtStructureAddResource(MultiMapFixed* structure, RESOURCE_TYPE resource_type, unsigned long& amount,
                                          bool unused)
{
	MapCoords workingPos;
	GPlayer*  player = GetPlayer();
	if (player == structure->GetPlayer())
	{
		player = NULL;
	}
	GInterfaceStatus* status = NULL;
	if (player != NULL)
	{
		status = player->GetTempFirstInterfaceStatus();
	}
	workingPos = structure->GetResourceNearestEdge(resource_type, this, 0);
	if (Pos.IsCloseToEqual(workingPos, GetSpeedInMetres()) == 1)
	{
		uint32_t added = structure->AddResource(resource_type, amount, status, false, NULL, status != NULL);
		if (added != 0)
		{
			DropResource(resource_type, (uint16_t)added);
			amount = added;
			return 1;
		}
		return 0;
	}
	SetupMoveToWithHug(workingPos, GetFinalState());
	amount = 0;
	return VILLAGER_STATE_GO_HOME;
}

bool32_t Villager::SetDying()
{
	Town* town = GetTown();
	if ((status & LIVING_STATUS_DYING) != LIVING_STATUS_DYING)
	{
		SetLife(0.0f);
		SetTopState(VILLAGER_STATE_DYING);
		status |= LIVING_STATUS_DYING;
		DeleteDependancys();
		StatusFallSide = 3;
	}
	if (town != NULL && town->graveyard.Get() != NULL && town->graveyard->IsFunctional())
	{
		TurnsUntilNextStateChange = (int16_t)GetInfo()->DyingTimeWithGraveyard;
	}
	else
	{
		TurnsUntilNextStateChange = (int16_t)GetInfo()->DyingTimeWithoutGraveyard;
	}
	if (!(Flags & VILLAGER_FLAG_REMOVED_FROM_POPULATION))
	{
		GGame::g_game->data.WorldPopulation--;
		Flags |= VILLAGER_FLAG_REMOVED_FROM_POPULATION;
	}
	return true;
}

bool32_t Villager::Dying()
{
	if (GetDeathReason() != DEATH_REASON_SACRIFICE)
	{
		PlayAnimThenSetState(VILLAGER_STATE_DEAD, 1);
	}
	else
	{
		SetTopState(VILLAGER_STATE_DEAD);
	}
	if ((Flags & VILLAGER_FLAG_AT_HOME) == 0)
	{
		if (GetTown() != NULL)
		{
			Town* town = GetTown();
			if (town->graveyard.Get() != NULL)
			{
				return true;
			}
		}
		Reaction::CreateReaction(this, REACTION_REACT_TO_DEATH, NULL, 0);
	}
	return true;
}

bool32_t Villager::Dead()
{
	if (GetFireEffect() != NULL)
	{
		Object::fire_effect.Get()->ToBeDeleted(false);
		Object::fire_effect.Clear();
	}
	// BW1W120 00dcb164 BW1M119 016d4f1c
	static LH3DMesh* villagerSkeletonMesh = LH3DMesh::GetPackedMesh(VILLAGER_SKELETON_MESH);
	if (!(GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT))
	{
		if (Game3dObject->GetMesh() != villagerSkeletonMesh)
		{
			CreateSmokyStuff(0, 1.0f, VILLAGER_CHANGE_TRIBE_SMOKE_COLOUR);
			if (!Pos.IsWater())
			{
				if (EvilOrAngel::g_list[EVIL_OR_ANGEL_ANIM_ANGEL] == NULL)
				{
					EvilOrAngel::g_list[EVIL_OR_ANGEL_ANIM_ANGEL] = LH3DAnim::GetPackedAnim(ANM_P_DEAD1_GOTO_HEAVEN);
					EvilOrAngel::g_list[EVIL_OR_ANGEL_ANIM_ANGEL_DEAD1] =
						LH3DAnim::GetPackedAnim(ANM_P_DEAD2_GOTO_HEAVEN);
					EvilOrAngel::g_list[EVIL_OR_ANGEL_ANIM_EVIL] = LH3DAnim::GetPackedAnim(ANM_P_DEAD1_GOTO_HELL);
					EvilOrAngel::g_list[EVIL_OR_ANGEL_ANIM_EVIL_DEAD1] = LH3DAnim::GetPackedAnim(ANM_P_DEAD2_GOTO_HELL);
				}
				if (GetAge() < GetInfo()->TeenAge)
				{
					NEW(568) EvilOrAngel(Game3dObject, GetInfo()->ChildMeshHigh, true);
				}
				else
				{
					NEW(571) EvilOrAngel(Game3dObject, GetInfo()->GetMesh(), false);
				}
			}
		}
		Game3dObject->SetMesh(villagerSkeletonMesh, villagerSkeletonMesh, villagerSkeletonMesh);
		Game3dObject->SetHumanShadowed(false);
	}
	return Living::Dead();
}

bool32_t Villager::Drowning()
{
	if (GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE)
	{
		TurnsUntilNextStateChange = VILLAGER_DROWNING_TURNS;
	}
	if (--TurnsUntilNextStateChange == 0)
	{
		GPlayer* player = NULL;
		if (GetPlayerWhoLastDroppedMe() != NULL)
		{
			player = GetPlayerWhoLastDroppedMe()->GetPlayer();
		}
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
		if (player == NULL)
		{
			player = LastPlayerToInteract;
		}
#endif
		VillagerDead(DEATH_REASON_PLAYER_INTERACTION_DROWN, player, VILLAGER_DROWNING_DAMAGE, true);
	}
	return true;
}

bool32_t Villager::MakeScaredStiff()
{
	TurnsUntilNextStateChange =
		(int16_t)max((float)(uint32_t)GAME_RAND(604, GetInfo()->ScaredStiffTime), (GAME_FLOAT_RAND(604, 5.0f)) + 10.0f);
	SetTopState(VILLAGER_STATE_SCARED_STIFF);
	ScaredStiff();
	return true;
}

bool32_t Villager::ScaredStiff()
{
	if (--TurnsUntilNextStateChange == 0)
	{
		GoHome();
	}
	return true;
}

bool32_t Villager::VagrantStart()
{
	Town* town = Pos.GetNearestTown(VILLAGER_VAGRANT_TOWN_DISTANCE);
	if (town != NULL && town->GetTribe() == GetTribe() && town->AddVillagerToTown(this))
	{
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		return true;
	}
	if (GetLife() < GetInfo()->DamageThresholdToGoHome)
	{
		MapCoords tentPos = Pos + GUtils::GetPosFromAngle((GAME_FLOAT_RAND(639, TWO_PI)),
		                                                  (GAME_FLOAT_RAND(639, VILLAGER_VAGRANT_TENT_DISTANCE)));
		if (GetTentPos(tentPos))
		{
			SetupMoveToWithHug(tentPos, VILLAGER_STATE_SLEEP_IN_TENT);
		}
		return true;
	}
	float     angle = GetYAngle() + ((GAME_FLOAT_RAND(647, QUARTER_PI_F)) - EIGHTH_PI_F);
	MapCoords pos = Pos + GUtils::GetPosFromAngle(angle, (GAME_FLOAT_RAND(648, VILLAGER_VAGRANT_WANDER_RANGE)) +
	                                                         VILLAGER_VAGRANT_WANDER_MIN);
	if (pos.InBounds())
	{
		SetupMoveToWithHug(pos, VILLAGER_STATE_VAGRANT_START);
	}
	return true;
}

bool32_t Villager::MornDeath()
{
	return GoHome();
}

bool32_t Villager::EatOutside()
{
	return true;
}

float Villager::GetImportance()
{
	return GetAge() / VILLAGER_IMPORTANCE_AGE_SCALE;
}

bool32_t Villager::SetupInspectObject(Object* object)
{
	InteractObject.Set(object);
	MapCoords inspectPos;
	if (object->GetInspectObjectPos(this, &inspectPos) != 1)
	{
		inspectPos = object->Pos;
	}
	float distance = GUtils::GetDistanceInMetres(Pos, inspectPos);
	if (distance - object->Get2DRadius() > VILLAGER_INSPECT_OBJECT_DISTANCE)
	{
		float     angle = (float)GUtils::GetAngleFromXZ(inspectPos, Pos);
		LHPoint   edgePos = inspectPos.Get3DPoint() +
		                    GUtils::GetPointFromAngle(angle, object->Get2DRadius() + VILLAGER_INSPECT_OBJECT_DISTANCE);
		MapCoords moveToPos;
		moveToPos.SetX(edgePos.x);
		moveToPos.SetZ(edgePos.z);
		moveToPos.SetAltitude(edgePos.y - LH3DIsland::GetAltitude(edgePos));
		return SetupMoveToWithHug(moveToPos, VILLAGER_STATE_INSPECT_OBJECT);
	}
	return SetTopState(VILLAGER_STATE_INSPECT_OBJECT);
}

bool32_t Villager::InspectObject()
{
	GameThingWithPos* target = (GameThingWithPos*)TargetThing;
	if (target != NULL && LookAtObject(target, LIVING_LOOK_AT_SPEED_NORMAL) == false)
	{
		return true;
	}
	if (IsReadyForNewAnimation(1))
	{
		if (DiscipleType == VILLAGER_DISCIPLE_BUILDER && target != NULL &&
		    (target->Flags & GAME_THING_WITH_POS_FLAG_FIXED))
		{
			if (TargetThing == NULL)
			{
				return false;
			}
			if (SetupBuildingObject((MultiMapFixed*)TargetThing) == 1)
			{
				return true;
			}
		}
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	}
	return true;
}

bool32_t Villager::ExitInFlying(uint8_t state)
{
	return state == VILLAGER_STATE_IN_HAND || state == VILLAGER_STATE_LANDED || state == VILLAGER_STATE_DYING ||
	       state == VILLAGER_STATE_DEAD || state == VILLAGER_STATE_DROWNING;
}

bool32_t Villager::EnterSex(uint8_t current, uint8_t destination)
{
	return true;
}

void Villager::SetupWander(JustWholeMapXZ& wander_area, VILLAGER_STATES state)
{
	MapCoords pos(wander_area);
	float     angle = (GAME_FLOAT_RAND(756, TWO_PI));
	float     distance = (GAME_FLOAT_RAND(757, VILLAGER_WANDER_RADIUS));
	GUtils::AddDistanceFromAngle(&pos, angle, distance);
	SetupMoveToWithHug(pos, state);
	TurnsUntilNextStateChange = GAME_RAND(761, VILLAGER_WANDER_TURNS_RANGE) + VILLAGER_WANDER_MIN_TURNS;
}

bool32_t Villager::ExitSex(uint8_t state)
{
	if (!IsStateExitFunctionSameAs(state))
	{
		Villager* partner = Partner.Get();
		Partner = NULL;
		if (partner != NULL && (void*)partner > (void*)Base::ObjectHeap &&
		    partner->action.states[LIVING_ACTION_INDEX_TOP] == action.states[LIVING_ACTION_INDEX_TOP])
		{
			partner->Partner = NULL;
			partner->SetTopState(VILLAGER_STATE_STOP_HAVING_SEX);
		}
	}
	return true;
}

bool32_t Villager::InHand()
{
	if (GetAbode() != NULL)
	{
		Abode* abode = GetAbode();
		abode->VillagerInHand = true;
	}
	LHOrderedLinkedList<SortedObject> objects;
	if (!IsInACreaturesHand())
	{
		if (FindCloseObjectsForInteract(&objects, Pos))
		{
			for (OrderedNode<SortedObject>* node = objects.GetHead(); node != NULL; node = node->next)
			{
				SortedObject*     object = node->data;
				GInterfaceStatus* status = GetInterfaceStatusHoldingThis();
				if (status == NULL)
				{
					continue;
				}
				object->DiscipleInHandNear(*this, *status);
				VILLAGER_DISCIPLE disciple = (VILLAGER_DISCIPLE)object->GetDiscipleStateIfInteractedWith(status, this);
				bool32_t          accept = false;
				if (((uint8_t)((uint16_t)~GameThingWithPos::Flags >>
				               GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT_BIT) &
				     1) &&
				    IsAvailable() && !IsChild() && !IsSkeleton() && !IsDead()
#ifndef VERSION_BW1W100
				    && !(Flags & VILLAGER_FLAG_PLAYING_FOOTBALL)
#endif
				)
				{
					accept = true;
				}
				if (!accept && disciple == VILLAGER_DISCIPLE_WORSHIP && IsChild())
				{
					accept = true;
				}
				if (accept)
				{
					if (disciple == VILLAGER_DISCIPLE_TRADER)
					{
						TradeTown = object->GetTown();
					}
					if (disciple != VILLAGER_DISCIPLE_NONE)
					{
						SetVillagerDisciple(object, disciple, 0);
						return true;
					}
				}
			}
		}
		SetVillagerDisciple(NULL, DiscipleOnPickUp, 0);
	}
	return true;
}

bool32_t Villager::EnterInHand(uint8_t current, uint8_t destination)
{
	uint32_t discipleType = DiscipleType;
	if (discipleType == VILLAGER_DISCIPLE_MISSIONARY)
	{
		discipleType = VILLAGER_DISCIPLE_NONE;
	}
	DiscipleOnPickUp = (VILLAGER_DISCIPLE)discipleType;
	return true;
}

bool32_t Villager::ExitInHand(uint8_t state)
{
	bool32_t result = Living::ExitInHand(state);
	if (result == true)
	{
		Abode* abode = GetAbode();
		if (abode != NULL)
		{
			abode->VillagerInHand = false;
		}
	}
	return result;
}

bool32_t Villager::IsInACreaturesHand()
{
	for (LHLinkedNode<Creature*>* node = Creature::CreatureList.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->physical->ObjectCarried == this)
		{
			return true;
		}
	}
	return false;
}

bool32_t Villager::SetupWaitForCounter(uint16_t counter, VILLAGER_STATES state)
{
	if (SetCurrentAndDestinationState(VILLAGER_STATE_WAIT_FOR_COUNTER, state) == 1)
	{
		TurnsUntilNextStateChange = counter;
		return true;
	}
	return false;
}

uint32_t Villager::SetupPauseForASecond(VILLAGER_STATES state)
{
	return SetCurrentAndDestinationState(VILLAGER_STATE_PAUSE_FOR_A_SECOND, state) == 1;
}

bool32_t Villager::PauseForASecond()
{
	if (IsReadyForNewAnimation(1))
	{
		PopFromAgenda();
	}
	return true;
}

void Villager::SetupPanicReaction(Reaction* reaction, MapCoords& pos)
{
	if (SetupGoAndHideInNearbyBuilding(NULL) != 1)
	{
		ReactionPos.Init(pos);
		float angle = GUtils::Get3DAngleFromXZ(pos, Pos);
		angle += (GAME_FLOAT_RAND(906, QUARTER_PI_F)) - EIGHTH_PI_F;
		float     distance = (GAME_FLOAT_RAND(907, reaction->GetInfo()->MaxDistanceToRunAwayFromObject -
		                                               reaction->GetInfo()->MinDistanceToRunAwayFromObject)) +
		                     reaction->GetInfo()->MinDistanceToRunAwayFromObject;
		MapCoords destination = Pos + GUtils::GetPosFromAngle(angle, distance);
		AddMoveToPosReaction(reaction, destination, VILLAGER_STATE_PANIC_REACTION, true);
	}
}

bool32_t Villager::PanicReaction()
{
	if (LookAtPos(MapCoords(&ReactionPos), LIVING_LOOK_AT_SPEED_FAST))
	{
		PlayAnimThenSetState(VILLAGER_STATE_DECIDE_WHAT_TO_DO, 1);
	}
	return true;
}

bool32_t Villager::GotoCongregateInTownAfterEmergency()
{
	if (GetTown() == NULL)
	{
		return false;
	}
	MapCoords pos = GetTown()->GetCongregationPos();
	float     radius = min((float)GetTown()->stats.GetPopulation() / VILLAGER_CONGREGATE_FULL_POPULATION,
	                       VILLAGER_CONGREGATE_MAX_SCALE) *
	                       VILLAGER_CONGREGATE_RADIUS_RANGE +
	                   VILLAGER_CONGREGATE_MIN_RADIUS;
	pos += GUtils::GetPosFromAngle((GAME_FLOAT_RAND(929, TWO_PI)), radius);
	SetupMoveToWithHug(pos, VILLAGER_STATE_CONGREGATE_IN_TOWN_AFTER_EMERGENCY);
	return true;
}

bool32_t Villager::CongregateInTownAfterEmergency()
{
	if (GetTown() != NULL && GetTown()->IsInStateOfEmergency())
	{
		int state =
			GAME_RAND(944, 12) ? VILLAGER_STATE_GOTO_CONGREGATE_IN_TOWN_AFTER_EMERGENCY : VILLAGER_STATE_GO_HOME;
		PlayAnimThenSetState(state, 1);
		return true;
	}
	int state =
		GAME_RAND(940, 5) ? VILLAGER_STATE_GOTO_CONGREGATE_IN_TOWN_AFTER_EMERGENCY : VILLAGER_STATE_DECIDE_WHAT_TO_DO;
	PlayAnimThenSetState(state, 1);
	return true;
}

bool32_t Villager::BeingEaten()
{
	if (--TurnsUntilNextStateChange == 0)
	{
		TurnsUntilNextStateChange = LIVING_BEING_EATEN_TURNS;
		if (GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE)
		{
			PlayAnimThenSetState(VILLAGER_STATE_LANDED, 1);
			return true;
		}
		float life = GetLife();
		SetLife(0.0f);
		VillagerDead(DEATH_REASON_ANIMAL, GetPlayer(), life, true);
	}
	return true;
}

bool32_t Villager::GoAndChilloutOutsideHome()
{
	Abode* abode = GetAbode();
	if (abode != NULL)
	{
		Town* town = GetTown();
		if (town != NULL)
		{
			float     outsideHouseDistance = town->GetInfo()->OutsideHouseDistance;
			MapCoords arrivePos = abode->GetArrivePos();
			MapCoords outsidePos = arrivePos;
			outsidePos +=
				GUtils::GetPosFromAngle(GUtils::Get3DAngleFromXZ(abode->Pos, arrivePos), outsideHouseDistance * 10.0f);
			GetMeToMyChillOutPos(&Villager::GetPosOutsideMyHouse, arrivePos, outsideHouseDistance, outsidePos);
			return true;
		}
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::SitAndChillout()
{
	if (TurnsUntilNextStateChange-- > 0)
	{
		return true;
	}
	TurnsUntilNextStateChange = 0;
	Town* town = GetTown();
	if (town != NULL && town->IsInStateOfEmergency())
	{
		SetTopState(VILLAGER_STATE_GOTO_CONGREGATE_IN_TOWN_AFTER_EMERGENCY);
		return true;
	}
	if (CheckNeededForSomething())
	{
		return true;
	}
	if (GAME_RAND(1023, 10) == 0)
	{
		SetupNothingToDo();
		return true;
	}
	TurnsUntilNextStateChange = GetInfo()->SubsequentChillOutTime;
	return true;
}

bool32_t Villager::EnterSitAndChillOut(uint8_t current, uint8_t destination)
{
	TurnsUntilNextStateChange = GetInfo()->InitialChillOutTime;
	return true;
}

bool32_t Villager::GoAndChilloutInTown()
{
	Town* town = GetTown();
	if (town != NULL)
	{
		MapCoords congregationPos = town->GetCongregationPos();
		GetMeToMyChillOutPos((int (Villager::*)(MapCoords&))&Villager::GetChillOutPos, congregationPos,
		                     town->GetInfo()->ChillOutRadius, congregationPos);
		return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

void Villager::GetMeToMyChillOutPos(int (Villager::*callback)(MapCoords&), MapCoords& centre, float radius,
                                    const MapCoords& look_at_pos)
{
	float distance = centre.GetDistance(Pos);
	if (distance > radius)
	{
		MapCoords pos;
		if ((this->*callback)(pos))
		{
			SetupMoveToWithHug(pos, GetFinalState());
			return;
		}
		return;
	}
	else
	{
		MapCoords pos = Pos;
		float     clearRadius = Get2DRadius() * VILLAGER_CHILL_OUT_CLEAR_SCALE;
		if (Town::CheckForClearArea(pos, clearRadius, &Object::IsObject, this))
		{
			if (&look_at_pos != NULL)
			{
				LookAtPos(look_at_pos, LIVING_LOOK_AT_SPEED_FAST);
			}
			SetTopState(VILLAGER_STATE_SIT_AND_CHILLOUT);
			return;
		}
		if (radius + VILLAGER_CHILL_OUT_SPIRAL_RADIUS < distance)
		{
			float angle = GUtils::Get3DAngleFromXZ(pos, centre);
			pos += GUtils::GetPosFromAngle(angle, VILLAGER_CHILL_OUT_SPIRAL_RADIUS);
		}
		if (Town::FindClearArea(pos, pos, VILLAGER_CHILL_OUT_SPIRAL_RADIUS, VILLAGER_CHILL_OUT_SPIRAL_STEP, clearRadius,
		                        &Object::IsObject, this))
		{
			SetupMoveToWithHug(pos, GetFinalState());
			return;
		}
		if ((this->*callback)(pos))
		{
			SetupMoveToWithHug(pos, GetFinalState());
		}
	}
}

bool32_t Villager::ArrivesHomeFromWorship()
{
	return ArrivesHome();
}

bool32_t Villager::SleepInTentFromWorship()
{
	return SleepInTent();
}

bool32_t Villager::BreederJustLanded()
{
	MapCoords searchPos = Pos;
	float     closestDistance = MaxFloat;
	Villager* mate = NULL;
	SEX_TYPE  mateSex = IsFemaleVillager() ? SEX_MALE : SEX_FEMALE;
	long      spiralX = 1;
	long      spiralZ = 1;
	int       count = VILLAGER_BREEDER_SEARCH_CELLS;
	do
	{
		Villager* candidate = dynamic_cast<Villager*>(searchPos.FindType(OBJECT_TYPE_VILLAGER, NULL));
		if (candidate != NULL && candidate->IsSexuallyActive() && candidate->GetInfo()->sex == mateSex)
		{
			float distance = candidate->Pos.GetDistance(Pos);
			if (distance < closestDistance)
			{
				closestDistance = distance;
				mate = candidate;
			}
		}
		searchPos += *GUtils::Spiral(spiralX, spiralZ);
		--count;
	} while (count != 0);
	if (mate != NULL)
	{
		GoAndHaveSexWith(mate);
		return true;
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}
