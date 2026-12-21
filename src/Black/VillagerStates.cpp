#include "GameTimeConstants.h"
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
#include "Game3DObject.h"
#include "Game.h"
#include "GameThing.h"
#include "GraveYard.h"
#include "VillagerInfo.h"
#include "MapCoords.h"
#include "MultiMapFixed.h"
#include "Object.h"
#include "Rand.h"
#include "Reaction.h"
#include "ReactionInfo.h"
#include "StoragePit.h"
#include "Town.h"
#include "Utils.h"
#include "Villager.h"

GVillagerStateTableInfo GVillagerStateTableInfo::Infos[VILLAGER_STATE_LAST_STATE];

// BW1W120 00769580 BW1M119 015a35b0
GBaseInfo* GVillagerStateTableInfo::GetBaseInfo(uint32_t& count)
{
	count = sizeof(Infos) / sizeof(Infos[0]);
	return (GBaseInfo*)Infos;
}

// BW1W120 007695f0
GVillagerStateTableInfo::~GVillagerStateTableInfo() {}

// BW1W120 00769620 BW1M119 01098850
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

// BW1W120 007696d0 BW1M119 010061f0
// TODO: GetResourceHeld should return a 32-bit type (target stores raw eax with no
// widening); AreWeThere should return bool32_t (target tests full eax); push/lea
// scheduling also differs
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
			Object*   pot = (Object*)GetTown()->GetTemporaryResourceStorePotOrPos(Pos, storePos, resourceHeld);
			if (pot != NULL)
			{
				if (AreWeThere(storePos, 0.0f))
				{
					pot->AddResource(resourceHeld, held, NULL, false, NULL, 0);
					if (resourceHeld == RESOURCE_TYPE_FOOD)
					{
						DropFood((unsigned short)held);
					}
					else
					{
						DropWood((unsigned short)held);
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

// BW1W120 00769830 BW1M119 01098a10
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

// BW1W120 007698b0 BW1M119 015a3030
bool32_t Villager::ArrivesAtStoragePitForFood()
{
	return ArrivesAtStoragePitForResource(RESOURCE_TYPE_FOOD, GetAmountOfFoodRequiredForMeal(),
	                                      VILLAGER_STATE_DECIDE_WHAT_TO_DO, VILLAGER_STATE_DECIDE_WHAT_TO_DO);
}

// BW1W120 007698d0 BW1M119 015a2c50
// TODO: the shared 0.001f constant is pooled in another unit's .rdata (byte-identical after
// link); AreWeThere should return bool32_t (target tests full eax); push/lea scheduling
// also differs
bool32_t Villager::ArrivesAtStoragePitForResource(RESOURCE_TYPE resourceType, unsigned long amount,
                                                  VILLAGER_STATES arriveState, VILLAGER_STATES failState)
{
	if (amount > 0)
	{
		if (GetStoragePit() != NULL && GetStoragePit()->IsFunctional())
		{
			if (amount >= GetStoragePit()->GetResource(resourceType))
			{
				amount = GetStoragePit()->GetResource(resourceType);
			}
			if (amount > 0)
			{
				uint32_t result = AtStructureRemoveResource(GetStoragePit(), resourceType, amount, NULL);
				if (result == VILLAGER_STATE_GO_HOME)
				{
					return VILLAGER_STATE_GO_HOME;
				}
				if (result == 1 && arriveState != VILLAGER_STATE_INVALID_STATE)
				{
					SetupMoveToOnFootpath(*GetStoragePit(), GetStoragePit()->GetArrivePos(), arriveState);
					return true;
				}
			}
			SetTopState(failState);
			return false;
		}
		if (GetTown() != NULL)
		{
			MapCoords storePos;
			Object*   pot = (Object*)GetTown()->GetTemporaryResourceStorePotOrPos(Pos, storePos, resourceType);
			if (pot != NULL)
			{
				LHPoint edgePos = pot->GetNearestEdgeOfObject(this);
				storePos.SetX(edgePos.x);
				storePos.SetZ(edgePos.z);
				storePos.altitude = edgePos.y - LH3DIsland::GetAltitude(LH3DMapCoords(edgePos.x, edgePos.z));
				if (AreWeThere(storePos, 0.0f))
				{
					pot->RemoveResource(resourceType, amount, NULL, NULL);
					PickupResource(resourceType, (short)amount, (unsigned char)pot->GetCarriedTreeType());
					if (arriveState != VILLAGER_STATE_INVALID_STATE)
					{
						SetTopState(arriveState);
						return true;
					}
					SetTopState(failState);
					return false;
				}
				SetupMoveToWithHug(storePos, GetFinalState());
				return VILLAGER_STATE_GO_HOME;
			}
		}
	}
	SetTopState(failState);
	return true;
}

// BW1W120 00769b30 BW1M119 015a2b80
// TODO: 86% — semantics verified, but the 8966 scheduler places `mov esi,eax` (save Abode*) and
// `mov ebx,[esi]` (vtable load) later among the constant arg pushes than our source produces.
// Pure scheduler tie-break, not a semantic bug (see CHEATSHEET save-across-call-spill).
bool32_t Villager::ArrivesAtHomeWithFood()
{
	if (GetAbode())
	{
		GetAbode()->AddResource(RESOURCE_TYPE_FOOD, (int16_t)DropFood(0), NULL, false, NULL, 0);
	}
	return ArrivesHome();
}

// BW1W120 00769b80 BW1M119 015a2a60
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
		TargetThing = NULL;
		VILLAGER_STATES state = (VILLAGER_STATES)CheckTraderPickUpOrDropOff(RESOURCE_TYPE_FOOD);
		SetTopState(state);
		return true;
	}
	if (woodDesire != 0.0f)
	{
		TargetThing = (GameThing*)1; // fabricated cast: the binary stores literal 1 into the pointer
		VILLAGER_STATES state = (VILLAGER_STATES)CheckTraderPickUpOrDropOff(RESOURCE_TYPE_WOOD);
		SetTopState(state);
		return true;
	}
	return SetTraderNothingToDo();
}

// BW1W120 00769c10 BW1M119 015a2a20
bool32_t Villager::CheckMissionary()
{
	return false;
}

// BW1W120 00769c20 BW1M119 015a2810
// TODO: our build computes `remainder` after the distance calls (target stores it first);
// the target's distance calls land on the unnamed GetDistanceInMetres copy at 0x74cd70;
// GetResourceHeld should return a 32-bit type
bool32_t Villager::CheckTraderPickUpOrDropOff(RESOURCE_TYPE resourceType)
{
	MapCoords dropoffPos = GetResourceDropoffPos(resourceType);
	Town*     town = GetTown();
	SetTown(TradeTown);
	MapCoords tradeDropoffPos = GetResourceDropoffPos(resourceType);
	SetTown(town);
	const GVillagerInfo* villagerInfo = (const GVillagerInfo*)info;
	unsigned long        held = GetResourceHeld(resourceType);
	float                fraction = (float)held / villagerInfo->MaxTraderFoodCarried;
	float                remainder = 1.0f - fraction;
	float                dropScore =
		GUtils::GetDistanceModifier(GUtils::GetDistanceInMetres(Pos, tradeDropoffPos), 5000.0f) * fraction;
	float pickScore = GUtils::GetDistanceModifier(GUtils::GetDistanceInMetres(Pos, dropoffPos), 5000.0f) * remainder;
	return pickScore <= dropScore ? VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_TRADER_DROP_OFF
	                              : VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_TRADER_PICK_UP;
}

// BW1W120 00769d20 BW1M119 015a26e0
// TODO: GetResourceHeld should return a 32-bit type (the widening it forces perturbs the
// float-conversion tails)
bool32_t Villager::ArrivesAtStoragePitForTraderPickUp()
{
	RESOURCE_TYPE resourceType = (RESOURCE_TYPE)(int)TargetThing; // trader stashes the resource type in TargetThing
	if (resourceType != RESOURCE_TYPE_FOOD && resourceType != RESOURCE_TYPE_WOOD)
	{
		return false;
	}
	float maxCarried;
	if (resourceType == RESOURCE_TYPE_FOOD)
	{
		maxCarried = (float)((const GVillagerInfo*)info)->MaxTraderFoodCarried;
	}
	else
	{
		maxCarried = (float)((const GVillagerInfo*)info)->MaxTraderWoodCarried;
	}
	unsigned long held = GetResourceHeld(resourceType);
	uint32_t      result =
		ArrivesAtStoragePitForResource(resourceType, (unsigned long)(maxCarried - (float)held),
	                                   VILLAGER_STATE_DECIDE_WHAT_TO_DO, VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	if (result == 0)
	{
		return SetTraderNothingToDo();
	}
	return result;
}

// BW1W120 00769dc0 BW1M119 015a2540
// TODO: register allocation differs — target keeps the held counts in memory slots, ours
// registerizes them
bool32_t Villager::ArrivesAtStoragePitForTraderDropOff()
{
	Town* tradeTown = TradeTown;
	Town* town = GetTown();
	SetTown(tradeTown);
	uint32_t woodHeld = (uint16_t)ResourceHeld[RESOURCE_TYPE_WOOD];
	uint32_t foodHeld = (uint16_t)ResourceHeld[RESOURCE_TYPE_FOOD];
	uint32_t result = ArrivesAtStoragePitForDropOff();
	short    woodDropped = (short)(woodHeld - ResourceHeld[RESOURCE_TYPE_WOOD]);
	short    foodDropped = (short)(foodHeld - ResourceHeld[RESOURCE_TYPE_FOOD]);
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

// BW1W120 00769ea0 BW1M119 015a2470
bool32_t Villager::SetTraderNothingToDo()
{
	Town* town = GetTown();

	// TODO: 84% — prologue scheduling differs: target emits `push edi` after the vtbl load and sinks the
	// town spill (`mov edi,eax`) below `mov ecx,esi`; toy variants (inline getter, decl order, ==0) all
	// produce our shape. Semantics verified against 0x769ea0.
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
			destination = destination + GUtils::GetPosFromAngle(GAME_FLOAT_RAND(345, TWO_PI),
			                                                    GAME_FLOAT_RAND(345, VILLAGER_BREEDER_NO_ABODE_RANGE) +
			                                                        VILLAGER_BREEDER_NO_ABODE_MIN);
			SetupMoveToPos(destination, VILLAGER_STATE_BREEDER_DISCIPLE);
		}
		else
		{
			destination = closestAbode->GetArrivePos();
			float angle = GUtils::Get3DAngleFromXZ(closestAbode->Pos, destination);
			float sign = GAME_RAND(352, 2) != 0 ? 1.0f : -1.0f;
			angle += GAME_FLOAT_RAND(352, QUARTER_PI_F) * sign;
			float radius =
				GAME_FLOAT_RAND(353, closestAbode->Get2DRadius() * 0.5f) + closestAbode->Get2DRadius() * 0.5f;
			destination = destination + GUtils::GetPosFromAngle(angle, radius);
			SetupMoveToOnFootpath(*closestAbode, destination, VILLAGER_STATE_BREEDER_DISCIPLE);
		}
		Partner = NULL;
		WanderArea.Init(destination);
		return true;
	}
	return false;
}

// BW1W120 0076a1b0 BW1M119 015a1fd0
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

// BW1W120 0076a2a0 BW1M119 015a1e10
bool32_t Villager::EnterBreeder(unsigned char param_1, unsigned char param_2)
{
	if ((GGame::g_game->GameFlags & GAME_FLAG_CLEARING_MAP) == 0)
	{
		Reaction::CreateReaction(this, REACTION_REACT_TO_BREEDER, GetPlayer(), 1);
	}
	return true;
}

// BW1W120 0076a2d0 BW1M119 015a1db0
bool32_t Villager::ExitBreeder(unsigned char state)
{
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(this, REACTION_REACT_TO_BREEDER);
	return true;
}

// BW1W120 0076a2f0 BW1M119 015a1c40
// TODO: GetResourceNearestEdge dispatches through the wrong vtable slot (the Object.h
// virtual list ends short of the real vtable); push/lea scheduling also differs
uint32_t Villager::AtStructureRemoveResource(MultiMapFixed* structure, RESOURCE_TYPE resourceType, unsigned long amount,
                                             bool* unused)
{
	MapCoords workingPos;
	workingPos = structure->GetResourceNearestEdge(resourceType, this, 1);
	if (Pos.IsCloseToEqual(workingPos, GetRadius()) == 1)
	{
		int taken = (short)GetResourceFrom(structure, resourceType, (short)amount);
		if (taken == 0)
		{
			return 0;
		}
		return taken < amount ? VILLAGER_STATE_GO_HOME : 1;
	}
	SetupMoveToWithHug(workingPos, GetFinalState());
	return VILLAGER_STATE_GO_HOME;
}

uint32_t Villager::AtStructureAddResource(MultiMapFixed* structure, RESOURCE_TYPE resourceType, unsigned long& amount,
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
	workingPos = structure->GetResourceNearestEdge(resourceType, this, 0);
	if (Pos.IsCloseToEqual(workingPos, GetSpeedInMetres()) == 1)
	{
		uint32_t added = structure->AddResource(resourceType, amount, status, false, NULL, status != NULL);
		if (added != 0)
		{
			DropResource(resourceType, (unsigned short)added);
			amount = added;
			return 1;
		}
		return 0;
	}
	SetupMoveToWithHug(workingPos, GetFinalState());
	amount = 0;
	return VILLAGER_STATE_GO_HOME;
}

// BW1W120 0076a4c0 BW1M119 015a1a80
bool32_t Villager::SetDying()
{
	Town* town = GetTown();
	if ((status & 1) != 1)
	{
		SetLife(0.0f);
		SetTopState(VILLAGER_STATE_DYING);
		status |= 1;
		DeleteDependancys();
		status |= 0x30;
	}
#ifndef VERSION_BW1W100 // The BW1W100 build does not check the town's graveyard here.
	if (town != NULL && town->graveyard.Get() != NULL && town->graveyard->IsFunctional())
	{
		TurnsUntilNextStateChange = (int16_t)((const GVillagerInfo*)info)->DyingTimeWithGraveyard;
	}
	else
#endif
	{
		TurnsUntilNextStateChange = (int16_t)((const GVillagerInfo*)info)->DyingTimeWithoutGraveyard;
	}
	if (!(Flags & 0x40))
	{
		GGame::g_game->data.WorldPopulation--;
		Flags |= 0x40;
	}
	return true;
}

// BW1W120 0076a570 BW1M119 015a1980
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
	if ((Flags & 4) == 0)
	{
#ifndef VERSION_BW1W100 // The BW1W100 build does not check the town's graveyard here.
		if (GetTown() != NULL)
		{
			Town* town = GetTown();
			if (town->graveyard.Get() != NULL)
			{
				return true;
			}
		}
#endif
		Reaction::CreateReaction(this, REACTION_REACT_TO_DEATH, NULL, 0);
	}
	return true;
}

bool32_t Villager::Dead()
{
	if (this->Object::fire_effect.Get() != NULL)
	{
		this->Object::fire_effect->ToBeDeleted(false);
		this->Object::fire_effect = NULL;
	}
	static LH3DMesh* skeletonMesh = LH3DMesh::GetPackedMesh(VILLAGER_SKELETON_MESH);
	if (!(GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT))
	{
		if (Game3dObject->GetMesh() != skeletonMesh)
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
		Game3dObject->SetMesh(skeletonMesh, skeletonMesh, skeletonMesh);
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

// BW1W120 0076a7e0 BW1M119 015a1430
// TODO: the max() macro double-evaluates both arms; register allocation differs
bool32_t Villager::MakeScaredStiff()
{
	TurnsUntilNextStateChange =
		(int16_t)max((float)(uint32_t)GAME_RAND(604, GetInfo()->ScaredStiffTime), GAME_FLOAT_RAND(604, 5.0f) + 10.0f);
	SetTopState(VILLAGER_STATE_SCARED_STIFF);
	ScaredStiff();
	return true;
}

// BW1W120 0076a8b0 BW1M119 015a13c0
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
		MapCoords tentPos = Pos + GUtils::GetPosFromAngle(GAME_FLOAT_RAND(639, TWO_PI),
		                                                  GAME_FLOAT_RAND(639, VILLAGER_VAGRANT_TENT_DISTANCE));
		if (GetTentPos(tentPos))
		{
			SetupMoveToWithHug(tentPos, VILLAGER_STATE_SLEEP_IN_TENT);
		}
		return true;
	}
	float     angle = GetYAngle() + (GAME_FLOAT_RAND(647, QUARTER_PI_F) - EIGHTH_PI_F);
	MapCoords pos = Pos + GUtils::GetPosFromAngle(angle, GAME_FLOAT_RAND(648, VILLAGER_VAGRANT_WANDER_RANGE) +
	                                                         VILLAGER_VAGRANT_WANDER_MIN);
	if (pos.InBounds())
	{
		SetupMoveToWithHug(pos, VILLAGER_STATE_VAGRANT_START);
	}
	return true;
}

// BW1W120 0076aa60 BW1M119 015a1100
bool32_t Villager::MornDeath()
{
	return GoHome();
}

// BW1W120 0076aa70 BW1M119 015a10c0
bool32_t Villager::EatOutside()
{
	return true;
}

// BW1W120 0076aa80 BW1M119 015a1030
float Villager::GetImportance()
{
	return (float)GetAge() * 0.001f;
}

bool32_t Villager::SetupInspectObject(Object* object)
{
	TargetThing = object;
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
		moveToPos.altitude = edgePos.y - LH3DIsland::GetAltitude(LH3DMapCoords(edgePos.x, edgePos.z));
		return SetupMoveToWithHug(moveToPos, VILLAGER_STATE_INSPECT_OBJECT);
	}
	return SetTopState(VILLAGER_STATE_INSPECT_OBJECT);
}

// BW1W120 0076ac40 BW1M119 015a0cf0
// TODO: IsReadyForNewAnimation is mangled void (QAEXI) but Living.h declares it bool;
// caller does `test eax,eax` on a void call (void-call-eax-probed-by-caller idiom). Costs the
// al-vs-eax test until the shared header return type is fixed (dispatcher). Rest matches.
bool32_t Villager::InspectObject()
{
	GameThingWithPos* target = (GameThingWithPos*)TargetThing;
	if (target != NULL && LookAtObject(target, LIVING_LOOK_AT_SPEED_NORMAL) == false)
	{
		return true;
	}
	if (IsReadyForNewAnimation(1))
	{
		if (DiscipleType == VILLAGER_DISCIPLE_BUILDER && target != NULL && (target->Flags & 2))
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

// BW1W120 0076acb0 BW1M119 inlined
bool32_t Villager::ExitInFlying(uint8_t state)
{
	return (uint8_t)state == VILLAGER_STATE_IN_HAND || (uint8_t)state == VILLAGER_STATE_LANDED ||
	       (uint8_t)state == VILLAGER_STATE_DYING || (uint8_t)state == VILLAGER_STATE_DEAD ||
	       (uint8_t)state == VILLAGER_STATE_DROWNING;
}

// BW1W120 0076ace0 BW1M119 015a0c40
bool32_t Villager::EnterSex(unsigned char param_1, unsigned char param_2)
{
	return true;
}

bool32_t Villager::SetupWander(JustWholeMapXZ& wander_area, VILLAGER_STATES state)
{
	MapCoords pos(wander_area);
	float     angle = GAME_FLOAT_RAND(756, TWO_PI);
	float     distance = GAME_FLOAT_RAND(757, VILLAGER_WANDER_RADIUS);
	GUtils::AddDistanceFromAngle(&pos, angle, distance);
	SetupMoveToWithHug(pos, state);
	TurnsUntilNextStateChange = GAME_RAND(761, VILLAGER_WANDER_TURNS_RANGE) + VILLAGER_WANDER_MIN_TURNS;
	return true;
}

bool32_t Villager::ExitSex(unsigned char state)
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
		GetAbode()->VillagerInHand = true;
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
				    IsAvailable() && !IsChild() && !IsSkeleton() && !IsDead() &&
				    !(Flags & VILLAGER_FLAG_PLAYING_FOOTBALL))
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

// BW1W120 0076afe0 BW1M119 inlined
bool32_t Villager::EnterInHand(uint8_t param_1, uint8_t param_2)
{
	uint32_t discipleType = DiscipleType;
	if (discipleType == VILLAGER_DISCIPLE_MISSIONARY)
	{
		discipleType = VILLAGER_DISCIPLE_NONE;
	}
	DiscipleOnPickUp = (VILLAGER_DISCIPLE)discipleType;
	return 1;
}

// BW1W120 0076b000 BW1M119 inlined
// TODO: 88.9% — semantics verified. Only diff is the epilogue: target sandwiches
// `mov eax,esi` between `pop edi` and `pop esi`; ours emits it before both pops.
// Toy-tested (named-result, !=0 test, early-return) — the result/if/return-result form
// is confirmed correct (early-return diverges into 1-reg + immediate return), leaving a
// whole-TU epilogue scheduler tie (bool-return-full-eax-epilogue family). Defer.
bool32_t Villager::ExitInHand(uint8_t state)
{
	int result = Living::ExitInHand(state);
	if (result == 1)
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

// BW1W120 0076b060 BW1M119 015a0700
bool32_t Villager::SetupWaitForCounter(unsigned short counter, VILLAGER_STATES state)
{
	if (SetCurrentAndDestinationState(VILLAGER_STATE_WAIT_FOR_COUNTER, state) == 1)
	{
		TurnsUntilNextStateChange = counter;
		return true;
	}
	return false;
}

// BW1W120 0076b090 BW1M119 0109fbb0
uint32_t Villager::SetupPauseForASecond(VILLAGER_STATES state)
{
	return SetCurrentAndDestinationState(VILLAGER_STATE_PAUSE_FOR_A_SECOND, state) == 1;
}

// BW1W120 0076b0b0 BW1M119 01011190
// TODO: 98.6% — semantics verified. Residual: target calls Living::IsReadyForNewAnimation
// as the void-mangled symbol (?...@QAEXI@Z) and does `test eax,eax`; ours calls the
// bool-mangled symbol (Living.h declares it `bool`) and does `test al,al`. Target's 32-bit
// eax test implies a 32-bit return, but the real symbol is `void` (QAEXI) — the
// void-call-eax-probed-by-caller idiom. Fixing needs Living.h's return type (shared header,
// affects Living.cpp + symbols.txt) — dispatcher territory. Defer.
bool32_t Villager::PauseForASecond()
{
	if (IsReadyForNewAnimation(1))
	{
		SetTopStateToFinal();
	}
	return true;
}

bool32_t Villager::SetupPanicReaction(Reaction* reaction, MapCoords& pos)
{
	if (SetupGoAndHideInNearbyBuilding(NULL) != 1)
	{
		ReactionPos.Init(pos);
		float angle = GUtils::Get3DAngleFromXZ(pos, Pos);
		angle += GAME_FLOAT_RAND(906, QUARTER_PI_F) - EIGHTH_PI_F;
		float     distance = GAME_FLOAT_RAND(907, reaction->GetInfo()->MaxDistanceToRunAwayFromObject -
		                                              reaction->GetInfo()->MinDistanceToRunAwayFromObject) +
		                     reaction->GetInfo()->MinDistanceToRunAwayFromObject;
		MapCoords destination = Pos + GUtils::GetPosFromAngle(angle, distance);
		AddMoveToPosReaction(reaction, destination, VILLAGER_STATE_PANIC_REACTION, true);
	}
	return true;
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
	float     radius =
		min((float)GetTown()->GetPopulation() * VILLAGER_CONGREGATE_PER_VILLAGER, VILLAGER_CONGREGATE_MAX_SCALE) *
			VILLAGER_CONGREGATE_RADIUS_RANGE +
		VILLAGER_CONGREGATE_MIN_RADIUS;
	pos += GUtils::GetPosFromAngle(GAME_FLOAT_RAND(929, TWO_PI), radius);
	SetupMoveToWithHug(pos, VILLAGER_STATE_CONGREGATE_IN_TOWN_AFTER_EMERGENCY);
	return true;
}

// BW1W120 0076b300 BW1M119 015a0190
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

// BW1W120 0076b4e0 BW1M119 010623b0
bool32_t Villager::SitAndChillout()
{
	uint16_t turns = TurnsUntilNextStateChange;
	TurnsUntilNextStateChange = turns - 1;
	if ((int16_t)turns > 0)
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
	TurnsUntilNextStateChange = ((const GVillagerInfo*)info)->SubsequentChillOutTime;
	return true;
}

// BW1W120 0076b570 BW1M119 01005570
// TODO: 76% — semantics verified (2 loads + store + `mov eax,1`). Target schedules the
// `mov [ecx+0x58],dx` store BEFORE `mov eax,1`; ours emits `mov eax,1` first. Toy-tested
// (return 1/true, value-local, ptr-local, this-> forms) all reproduce our order under the
// exact build flags — a whole-TU scheduler tie-break, not a local source shape. Defer.
bool32_t Villager::EnterSitAndChillOut(unsigned char param_1, unsigned char param_2)
{
	TurnsUntilNextStateChange = ((const GVillagerInfo*)info)->InitialChillOutTime;
	return true;
}

// BW1W120 0076b590 BW1M119 0159fd20
// TODO: the target passes the member-function pointer in the 16-byte general representation
// (/vmg); our build uses the 4-byte single-inheritance one. The cast bridges
// GetChillOutPos's int/uint return mismatch.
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

// BW1W120 0076b7e0 BW1M119 0159fc60
bool32_t Villager::ArrivesHomeFromWorship()
{
	return ArrivesHome();
}

// BW1W120 0076b7f0 BW1M119 0159fc00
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
