#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */
#include "Living.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For TWO_PI, WRAP_ABOVE */

#include "Creature.h"
#include "Dance.h"
#include "DanceGroup.h"
#include "DanceInfo.h"
#include "GroupBehaviour.h"
#include "Town.h"
#include "TownInfo.h"
#include "Utils.h"
#include "Villager.h"

#define LIVING_DANCE_BELIEF_POPULATION_EPSILON 0.001f
#define LIVING_DANCE_HUG_DISTANCE              4.0f

inline GameThingWithPos* Dance::GetTarget() const
{
	return Target;
}

inline long DanceGroup::GetActionGroupID()
{
	return Action.Param1.Integer;
}

void Living::AddToDanceGroup(DanceGroup* group)
{
	if (group != NULL)
	{
		dance_group = group;
		DanceIndex = group->Dancers.count;
		group->Dancers.AddToLast(this);
	}
}

void Living::RemoveFromDance(bool32_t is_worshipping)
{
	if (dance_group.Get() != NULL)
	{
		dance_group->behaviour->NumDancers--;
		if (dance_group->Proportion.Fixed)
		{
			dance_group->NumDancersAssigned--;
		}
		dance_group->Dancers.Remove(this);
		dance_group->ReassignIndices();
		dance_group = NULL;
	}
}

void Living::CalculateDancePosition(const MapCoords& centre, MapCoords* pos)
{
	GroupBehaviour::CalculateDancePosition(centre, pos, dance_group.Get(), DanceIndex);
}

bool32_t Living::PerformDance(const MapCoords& centre, uint8_t state, unsigned long kind)
{
	MapCoords dancePos;
	CalculateDancePosition(centre, &dancePos);
	GUtils::GetDistanceInMetres(centre, dancePos);
	float distance = GUtils::GetDistanceInMetres(&Pos, &dancePos);
	switch (kind)
	{
	case DANCE_GROUP_MOVEMENT_KIND_FACE_IN:
		SetGameAngle(dance_group->GetAngleFromPosToGroupCentre(Pos));
		break;
	case DANCE_GROUP_MOVEMENT_KIND_FACE_OUT: {
		float angle = dance_group->GetAngleFromPosToGroupCentre(Pos) + GAME_ANGLE_HALF_TURN;
		WRAP_ABOVE(angle, GAME_ANGLE_FULL_TURN, GAME_ANGLE_FULL_TURN);
		SetGameAngle(angle);
		break;
	}
	case DANCE_GROUP_MOVEMENT_KIND_FACE_DIRECTION: {
		float angle = dance_group->behaviour->GetAngle() + dance_group->Action.Param2;
		WRAP_ABOVE(angle, TWO_PI, TWO_PI);
		SetGameAngle(GUtils::ConvertAngle3DToGame(angle));
		break;
	}
	case DANCE_GROUP_MOVEMENT_KIND_ROTATE_SHAPE:
		if (distance == 0.0f)
		{
			float angle = dance_group->Angle + GAME_ANGLE_HALF_TURN;
			WRAP_ABOVE(angle, GAME_ANGLE_FULL_TURN, GAME_ANGLE_FULL_TURN);
			SetGameAngle(angle);
		}
		break;
	case DANCE_GROUP_MOVEMENT_KIND_LOOK_AT:
		ReactionObject = dance_group->GetGroup(dance_group->GetActionGroupID())->Dancers.GetHead();
		LookAtObject(ReactionObject.Get(), LIVING_LOOK_AT_SPEED_NORMAL);
		break;
	case DANCE_GROUP_MOVEMENT_KIND_SPIN_AROUND:
		SpinAround();
		break;
	case DANCE_GROUP_MOVEMENT_KIND_IMPRESSED: {
		Villager* villager = dynamic_cast<Villager*>(this);
		if (villager != NULL)
		{
			Town* town = villager->GetTown();
			if (town != NULL)
			{
				GameThingWithPos* target = dance_group->Dancer != NULL ? dance_group->Dancer->GetTarget() : NULL;
				GPlayer*          player = target != NULL ? target->GetPlayer() : NULL;
				if (player != NULL)
				{
					Creature* creature = target->CastCreature();
					if (creature != NULL)
					{
						float impressiveness =
							dance_group->Dancer != NULL
								? creature->GetImpressiveSize() * dance_group->Dancer->GetInfo()->Impressiveness
								: 0.0f;
						town->belief.AddToBelief(player,
						                         impressiveness *
						                             ((town->GetInfo()->PopulationForUnmodifiedBelief +
						                               LIVING_DANCE_BELIEF_POPULATION_EPSILON) /
						                              (town->GetPopulation() + LIVING_DANCE_BELIEF_POPULATION_EPSILON)),
						                         villager, true, GUIDANCE_ALIGNMENT_GOOD);
					}
				}
			}
		}
		break;
	}
	default:
		break;
	}
	if (distance > 0.0f)
	{
		Villager* villager = dynamic_cast<Villager*>(this);
		if (villager != NULL)
		{
			if (distance > LIVING_DANCE_HUG_DISTANCE)
			{
				villager->SetupMoveToWithHug(dancePos, state);
			}
			else
			{
				villager->SetupMoveToPos(dancePos, (VILLAGER_STATES)state);
			}
			villager->action.SetState(LIVING_ACTION_INDEX_TOP, VILLAGER_STATE_MOVE_TO_DANCE_POS);
		}
		else
		{
			SetupMoveToPos(dancePos, state);
		}
		MoveToPos();
	}
	return true;
}
