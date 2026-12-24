#include "GameTimeConstants.h"
#include "Villager.h"

#include <math.h>

#include <Lionhead/LH3DLib/development/LH3DMath.h>

#include "EffectValues.h"
#include "FireEffect.h"
#include "Game.h"
#include "GameThingWithPos.h"
#include "MapCoords.h"
#include "Rand.h"
#include "Reaction.h"
#include "Town.h"
#include "Utils.h"
#include "VillagerStateTableInfo.h"
#include "VillagerStates.h"

// BW1W120 0075a440 BW1M119 01581cb0
float GetViaPoint(const MapCoords& from, const MapCoords& to, const MapCoords& obstacle, float obstacle_radius,
                  MapCoords& via, float mover_radius, bool* via_found, bool* start_inside, float side);

const float FireBeatingValue = -8.0f;
const float WholePerMetre = MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL;

bool32_t Villager::DecideHowToPutOutFire(FireEffect* fire)
{
	MapCoords pos;
	fire_effect = fire->GetNearestFireTo(Pos);
	if (fire_effect != NULL && GetFireFightingPos(fire_effect, &pos))
	{
		SetupMoveAroundFire(pos, VILLAGER_STATE_PUT_OUT_FIRE_BY_BEATING);
		return true;
	}
	return false;
}

float GetViaPoint(const MapCoords& from, const MapCoords& to, const MapCoords& obstacle, float obstacle_radius,
                  MapCoords& via, float mover_radius, bool* via_found, bool* start_inside, float side)
{
	float toObstacleX;
	float toObstacleZ;
	float obstacleDistance;
	float clearance;
	float sine;
	float cosine;
	float obstacleDirX;
	float obstacleDirZ;
	float toTargetX;
	float toTargetZ;
	float targetDistance;
	float targetDirX;
	float targetDirZ;
	float dot;
	float negObstacleDirX;
	float cross;
	float result;
	float toViaX;
	float toViaZ;
	float viaDistX;
	float viaDistZ;
	obstacle_radius = obstacle_radius * WholePerMetre;
	mover_radius = mover_radius * WholePerMetre;
	if (via_found != NULL)
		*via_found = false;
	if (start_inside != NULL)
		*start_inside = false;
	toObstacleX = obstacle.WholeX() - from.WholeX();
	toObstacleZ = obstacle.WholeZ() - from.WholeZ();
	obstacleDistance = (float)sqrt(toObstacleZ * toObstacleZ + toObstacleX * toObstacleX);
	if (obstacleDistance <= obstacle_radius)
	{
		if (start_inside != NULL)
			*start_inside = true;
		return 0.0f;
	}
	clearance = obstacle_radius + mover_radius;
	sine = clearance / obstacleDistance;
	cosine = (float)sqrt(1.0f - sine * sine);
	obstacleDirX = toObstacleX / obstacleDistance;
	obstacleDirZ = toObstacleZ / obstacleDistance;
	toTargetX = to.WholeX() - from.WholeX();
	toTargetZ = to.WholeZ() - from.WholeZ();
	targetDistance = (float)sqrt(toTargetZ * toTargetZ + toTargetX * toTargetX);
	if (targetDistance < 0.0001f)
		return 0.0f;
	targetDirX = toTargetX / targetDistance;
	targetDirZ = toTargetZ / targetDistance;
	dot = targetDirX * obstacleDirX + targetDirZ * obstacleDirZ;
	if (!(dot > cosine))
		return 0.0f;
	negObstacleDirX = -obstacleDirX;
	cross = negObstacleDirX * targetDirZ + targetDirX * obstacleDirZ;
	if ((cross < 0.0f && side <= 0.0f) || side < 0.0f)
	{
		via.SetWholeX(
			(long)((-(cosine * obstacleDirZ) - sine * obstacleDirX) * clearance + (uint32_t)obstacle.WholeX()));
		via.SetWholeZ((long)((cosine * obstacleDirX - sine * obstacleDirZ) * clearance + (uint32_t)obstacle.WholeZ()));
		result = -(float)acos(dot);
		if (via_found != NULL)
			*via_found = true;
	}
	else
	{
		via.SetWholeX((long)((cosine * obstacleDirZ - sine * obstacleDirX) * clearance + (uint32_t)obstacle.WholeX()));
		via.SetWholeZ(
			(long)((-(cosine * obstacleDirX) - sine * obstacleDirZ) * clearance + (uint32_t)obstacle.WholeZ()));
		result = (float)acos(dot);
		if (via_found != NULL)
			*via_found = true;
	}
	toViaX = to.WholeX() - obstacle.WholeX();
	toViaZ = to.WholeZ() - obstacle.WholeZ();
	if ((float)sqrt(toViaZ * toViaZ + toViaX * toViaX) < obstacle_radius)
	{
		if (start_inside != NULL)
			*start_inside = true;
		return result;
	}
	viaDistX = via.WholeX() - from.WholeX();
	viaDistZ = via.WholeZ() - from.WholeZ();
	if ((float)sqrt(viaDistZ * viaDistZ + viaDistX * viaDistX) < targetDistance)
		return result;
	return 0.0f;
}

void Villager::FUN_0075a760() {}

bool32_t Villager::SetupMoveAroundFire(const MapCoords& pos, VILLAGER_STATES state)
{
	if (SetTopState(VILLAGER_STATE_MOVE_AROUND_FIRE) == 1)
	{
		FirePos.Init(pos);
		SetState(LIVING_ACTION_INDEX_PREVIOUS, state);
		if (state == VILLAGER_STATE_ARRIVES_AT_WORSHIP_SITE_FOR_WORSHIP)
		{
			if (GetTown())
			{
				GetTown()->AddVillagerOnWayToWorshipSite(this);
				Flags |= VILLAGER_FLAG_ON_WAY_TO_WORSHIP_SITE;
			}
		}
		return true;
	}
	return false;
}

bool32_t Villager::MoveAroundFire()
{
	MapCoords pos(&FirePos);
	if (AreWeThere(pos, 0.0f))
	{
		PopFromPrevious();
		action.SetState(LIVING_ACTION_INDEX_PREVIOUS, VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		return true;
	}
	FireEffect* fire = fire_effect;
	uint32_t    count = 0;
	if (fire == NULL || fire->GetObjectA() == NULL)
		return false;
	goal = pos;
	bool      viaFound = false;
	bool      startInside = false;
	bool      found = false;
	MapCoords via;
	float     side = 0.0f;
	float     result = GetViaPoint(Pos, *GetDestPos(), fire->GetObjectA()->Pos, fire->GetSafeFireRadius(), via,
	                               Get2DRadius() + 1.0f, &viaFound, &startInside, 0.0f);
	if (result != 0.0f)
	{
		side = result;
		pos = via;
		found = true;
	}
	if (viaFound && startInside)
	{
		SetState(LIVING_ACTION_INDEX_PREVIOUS, VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		goal = pos;
		FirePos.Init(pos);
		return true;
	}
	FireEffect* other = fire->GetFirstCaused();
	while (other != NULL)
	{
		result = GetViaPoint(Pos, pos, other->GetObjectA()->Pos, other->GetSafeFireRadius(), via, Get2DRadius() + 1.0f,
		                     &viaFound, &startInside, side);
		if (result == 0.0f && (!viaFound || !startInside))
		{
			other = other->GetNextCaused();
		}
		else
		{
			side = result;
			pos = via;
			found = true;
			other = other->GetFirstCaused();
			if (++count >= VILLAGER_MOVE_AROUND_FIRE_MAX_ITERATIONS)
				return false;
		}
	}
	if (!found)
		pos.Set(&FirePos);
	if (SetupMoveToWithHug(pos, VILLAGER_STATE_MOVE_AROUND_FIRE))
	{
		SetStateSpeed(action.states[LIVING_ACTION_INDEX_PREVIOUS]);
		return true;
	}
	return false;
}

bool32_t Villager::GetFireFightingPos(FireEffect* fire, MapCoords* pos)
{
	if (fire != NULL)
	{
		Object* object = fire->GetObjectA();
		if (object != NULL)
		{
			MapCoords centre;
			fire->GetFireCentre(&centre);
			float angle = GUtils::Get3DAngleFromXZ(centre, Pos);
			float radius = Get2DRadius() + max(object->Get2DRadius(), fire->GetSafeFireRadius());
			float random = GAME_FLOAT_RAND(307, 1.0f);
			float distance = radius + random;
			*pos = object->Pos + GUtils::GetPosFromAngle(angle, distance);
			return true;
		}
	}
	return false;
}

bool32_t Villager::AreWeAtFireFightingPos(FireEffect* fire, float extra_distance)
{
	if (fire != NULL)
	{
		Object* object = fire->GetObjectA();
		if (object != NULL)
		{
			float distance = GUtils::GetDistanceInMetres(Pos, object->Pos);
			float radius = Get2DRadius() + max(object->Get2DRadius(), fire->GetSafeFireRadius());
			if (distance > radius && radius + extra_distance > distance)
				return true;
		}
	}
	return false;
}

bool32_t Villager::PutOutFireByBeating()
{
	if (AreWeAtFireFightingPos(fire_effect, 2.0f))
	{
		if (!LookAtObject(fire_effect->GetObjectA(), LIVING_LOOK_AT_SPEED_FAST) || !IsReadyForNewAnimation(1))
			return true;
		if (fire_effect != NULL && fire_effect->IsAboveReactionTemperature() && fire_effect->IsAvailable())
		{
			if (fire_effect->GetObjectA() == NULL)
				return false;
			EffectValues values(EFFECT_TYPE_BURN, FireBeatingValue, NULL, 1.0f, NULL);
			FireEffect::ApplyEffectToFireEffectIfNecessary(fire_effect->GetObjectA(), values);
			return true;
		}
	}
	else
	{
		MapCoords pos;
		if (GetFireFightingPos(fire_effect, &pos))
		{
			SetupMoveAroundFire(pos, VILLAGER_STATE_PUT_OUT_FIRE_BY_BEATING);
			return true;
		}
	}
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::IsValidFire(FireEffect* fire_effect)
{
	FOREACH_LH_LIST_HEAD(FireEffect, fire, GGame::g_game->GameLists.FireEffects)
	{
		if (fire == fire_effect)
			return true;
	}
	return false;
}

bool32_t Villager::EnterPutOutFire(unsigned char current_state, unsigned char destination_state)
{
	if (!IsStateEntryFunctionSameAs(current_state, destination_state))
	{
		if (fire_effect != NULL)
		{
			if (IsValidFire(fire_effect))
			{
				if (fire_effect->IsAvailable() && reaction.Get() != NULL && !reaction->ShuttingDown)
				{
					FireEffect* group = fire_effect->GetFirstCaused();
					if (group->Firemen.IsThisInList(this))
						return false;
					fire_effect->AddFireman(this);
					return true;
				}
			}
			else
			{
				fire_effect = NULL;
			}
		}
		if (GVillagerStateTableInfo::Infos[current_state].isReactiveState)
			StopReacting();
		return false;
	}
	return true;
}

bool32_t Villager::ExitPutOutFire(unsigned char state)
{
	if (!IsStateExitFunctionSameAs((VILLAGER_STATES)state))
	{
		if (fire_effect != NULL)
		{
			FireEffect* group = fire_effect->GetFirstCaused();
			if (!group->Firemen.IsThisInList(this))
			{
				fire_effect = NULL;
				return true;
			}
			fire_effect->RemoveFireman(this);
		}
		fire_effect = NULL;
		Town* currentTown = GetTown();
		if (currentTown != NULL && currentTown->VillagersOnWayToWorshipSite.IsThisInList(this))
			currentTown->RemoveVillagerOnWayToWorshipSite(this);
	}
	ExitReaction(state);
	return true;
}

bool32_t Villager::EnterOnFire(unsigned char current_state, unsigned char destination_state)
{
	if (fire_effect != NULL && fire_effect->IsAvailable())
	{
		FireEffect* group = fire_effect->GetFirstCaused();
		if (group->Firemen.IsThisInList(this))
			return false;
		fire_effect->AddFireman(this);
	}
	return true;
}

bool32_t Villager::ExitOnFire(unsigned char state)
{
	if (fire_effect != NULL)
	{
		FireEffect* group = fire_effect->GetFirstCaused();
		for (LHLinkedNode<Villager*>* node = group->Firemen.head.Get(); node != NULL; node = node->next.Get())
		{
			if (node->payload == this)
			{
				fire_effect->RemoveFireman(this);
				fire_effect = NULL;
				return true;
			}
		}
		fire_effect = NULL;
	}
	return true;
}

bool32_t Villager::PutOutFireWithWater()
{
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::GetWaterToPutOutFire()
{
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::StopFireFighting()
{
	if (fire_effect != NULL)
	{
		if (GetFinalState() == VILLAGER_STATE_MOVE_AROUND_FIRE)
		{
			int newState = GVillagerStateTableInfo::Infos[action.states[LIVING_ACTION_INDEX_PREVIOUS]].ReturnState;
			if (VillagerStateTableEntry::StateTable[newState].ExitState == &Villager::ExitPutOutFire)
				newState = VILLAGER_STATE_DECIDE_WHAT_TO_DO;
			if (fire_effect != NULL)
			{
				fire_effect->RemoveFireman(this);
				fire_effect = NULL;
			}
			if (action.states[LIVING_ACTION_INDEX_TOP] == VILLAGER_STATE_MOVE_AROUND_FIRE)
			{
				SetTopState(newState);
			}
			else
			{
				CallExitStateFunction(newState);
				action.SetState(LIVING_ACTION_INDEX_FINAL, newState);
				action.SetState(LIVING_ACTION_INDEX_PREVIOUS, VILLAGER_STATE_INVALID_STATE);
			}
			bool32_t (Villager::*exitState)(uint8_t) =
				VillagerStateTableEntry::StateTable[action.states[LIVING_ACTION_INDEX_TOP]].ExitState;
			if (exitState == &Villager::ExitPutOutFire &&
			    action.states[LIVING_ACTION_INDEX_PREVIOUS] == VILLAGER_STATE_INVALID_STATE)
			{
				SetState(LIVING_ACTION_INDEX_PREVIOUS, VILLAGER_STATE_DECIDE_WHAT_TO_DO);
			}
		}
		else
		{
			fire_effect->RemoveFireman(this);
			fire_effect = NULL;
			return SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		}
	}
}

bool32_t Villager::SetupOnFire(FireEffect* new_fire_effect)
{
	if (!(((GameThingWithPos*)this)->Flags &
	      (GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE | GAME_THING_WITH_POS_FLAG_IN_PHYSICS)) &&
	    IsAvailable() && (status & LIVING_STATUS_DYING) != LIVING_STATUS_DYING)
	{
		StorePreviousState();
		FirePos.Init(*GetDestPos());
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		fire_effect = new_fire_effect;
		return SetTopState(VILLAGER_STATE_ON_FIRE);
	}
}

bool32_t Villager::OnFire()
{
	if (Object::fire_effect.Get() == NULL)
		return FinishBeingOnFire();
	MapCoords destination;
	if (fire_effect != NULL)
	{
		if (fire_effect->GetObjectA() == NULL)
			return false;
		FireEffect* fire = fire_effect;
		float       distance;
		if (Object::fire_effect->IsOnFire())
		{
			distance = GAME_FLOAT_RAND(616, 10.0f) + fire->GetMaxFireRadius();
		}
		else
		{
			float fireDistance = GUtils::GetDistanceInMetres(Pos, fire->GetObjectA()->Pos);
			if (fire->GetMaxFireRadius() < fireDistance)
				return FinishBeingOnFire();
			float fireRadius = fire_effect->GetFireRadius();
			distance = GAME_FLOAT_RAND(626, fire_effect->GetMaxFireRadius() - fireRadius + 1.0f) + fireRadius;
		}
		GetFleeingPositionFromStationaryObject(&destination, fire_effect->GetObjectA(), distance);
	}
	else
	{
		if (!Object::fire_effect->IsOnFire())
			return FinishBeingOnFire();
		float angle = GAME_FLOAT_RAND(637, TWO_PI);
		destination = Pos + GUtils::GetPosFromAngle(angle, GAME_FLOAT_RAND(638, 6.0f) + 4.0f);
	}
	SetupMoveToWithHug(destination, VILLAGER_STATE_ON_FIRE);
	if (action.states[LIVING_ACTION_INDEX_PREVIOUS] == VILLAGER_STATE_INVALID_STATE)
		SetState(LIVING_ACTION_INDEX_PREVIOUS, VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::FinishBeingOnFire()
{
	goal.Set(&FirePos);
	PopFromPrevious();
	return true;
}

bool32_t Villager::IsFireMan()
{
	uint8_t state = GetFinalState();
	return VillagerStateTableEntry::StateTable[state].ExitState == &Villager::ExitPutOutFire ||
	       state == VILLAGER_STATE_REACT_TO_FIRE;
}
