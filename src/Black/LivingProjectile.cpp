#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */
#include "Animal.h"
#include "PhysicsConstantsType.h" /* For enum PHYSICS_CONSTANTS_TYPE */
#include "Villager.h"

#include <Lionhead/LH3DLib/development/PhysOb.h> /* For struct IPoint, struct PhysOb, struct PTri */
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For HALF_PI_F, PI_F, TWO_PI, angle_correct, heading_from_direction_vector */

#include "Creature.h"
#include "Dance.h"
#include "EditorPhysics.h"
#include "Game.h"
#include "DanceGroup.h"
#include "DanceInfo.h"
#include "GroupBehaviour.h"
#include "PhysicsObject.h"
#include "Town.h"
#include "TownInfo.h"
#include "Utils.h"
#include "VillagerInfo.h"
#include "VillagerStateTableInfo.h"

#define LIVING_DANCE_BELIEF_POPULATION_EPSILON 0.001f
#define LIVING_DANCE_HUG_DISTANCE              4.0f
#define LIVING_FALL_SIDE_THRESHOLD             0.5f
#define LIVING_MINIMUM_PHYSICS_WEIGHT          0.01f
#define LIVING_PHYS_OB_NUM_VERTICES            12
#define LIVING_PHYS_OB_NUM_FACES               20
#define LIVING_PHYS_OB_WIND_RESIST_SCALE       2.0f
#define VILLAGER_PHYS_OB_MIDDLE_WIDTH          0.9f
#define VILLAGER_PHYS_OB_OUTER_WIDTH           0.8f
#define ANIMAL_PHYS_OB_MIDDLE_WIDTH            0.3f
#define ANIMAL_PHYS_OB_MIDDLE_DEPTH            0.9f
#define ANIMAL_PHYS_OB_OUTER_WIDTH             0.25f
#define ANIMAL_PHYS_OB_OUTER_DEPTH             0.8f
#define VILLAGER_LANDED_ON_SIDE_EMPATHY        0.5f
#define VILLAGER_LANDED_UPRIGHT_EMPATHY        0.1f
#define VILLAGER_DROWN_DAMAGE                  0.01f

static const float PhysObDepths[] = {0.7f, 0.32f};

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
		if (angle > GAME_ANGLE_FULL_TURN)
		{
			angle -= GAME_ANGLE_FULL_TURN;
		}
		SetGameAngle(angle);
		break;
	}
	case DANCE_GROUP_MOVEMENT_KIND_FACE_DIRECTION: {
		float angle = dance_group->behaviour->GetAngle() + dance_group->Action.Param2;
		if (angle > TWO_PI)
		{
			angle -= TWO_PI;
		}
		SetGameAngle(GUtils::ConvertAngle3DToGame(angle));
		break;
	}
	case DANCE_GROUP_MOVEMENT_KIND_ROTATE_SHAPE:
		if (distance == 0.0f)
		{
			float angle = dance_group->Angle + GAME_ANGLE_HALF_TURN;
			if (angle > GAME_ANGLE_FULL_TURN)
			{
				angle -= GAME_ANGLE_FULL_TURN;
			}
			SetGameAngle(angle);
		}
		break;
	case DANCE_GROUP_MOVEMENT_KIND_LOOK_AT:
#ifdef VERSION_BW1WCI
		ReactionObject = dance_group->GetGroup(dance_group->Action.Param1.Direction)->Dancers.GetHead();
#else
		ReactionObject = dance_group->GetGroup(dance_group->Action.Param1.Integer)->Dancers.GetHead();
#endif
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
				GameThingWithPos* target = dance_group->Dancer != NULL ? dance_group->Dancer->Target : NULL;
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

PhysicsObject* Living::InitialisePhysicsFromHand(LHPoint& velocity, LHPoint& angular_velocity, GInterfaceStatus* status,
                                                 Object* thrower, bool32_t dont_replant)
{
	if (IsDancing())
	{
		RemoveFromDance(true);
	}
	if (GetTopState() != VILLAGER_STATE_IN_HAND)
	{
		StorePreviousState();
	}
	PhysicsObject* physics =
		Object::InitialisePhysicsFromHand(velocity, angular_velocity, status, thrower, dont_replant);
	if (physics != NULL)
	{
		if (!(physics->Flags & PHYSICS_OBJECT_FLAG_LANDED) && physics->object == this)
		{
			SetTopState(VILLAGER_STATE_FLYING);
		}
	}
	else
	{
		EndPhysics(NULL, true);
	}
	return physics;
}

PhysicsInitialisation Living::InitialisePhysics(const LHPoint& velocity, const LHPoint& angular_velocity,
                                                Object* thrower, bool dont_replant, GInterfaceStatus* status)
{
	if (GetTopState() != VILLAGER_STATE_FLYING)
	{
		if (GetTopState() != VILLAGER_STATE_IN_HAND)
		{
			StorePreviousState();
		}
		if (SetTopState(VILLAGER_STATE_FLYING) != true)
		{
			return PhysicsInitialisation(NULL, false);
		}
	}
	return Object::InitialisePhysics(velocity, angular_velocity, thrower, dont_replant, status);
}

PhysicsObject* Villager::InitialisePhysicsFromHand(LHPoint& velocity, LHPoint& angular_velocity,
                                                   GInterfaceStatus* status, Object* thrower, bool32_t dont_replant)
{
	PhysicsObject* physics =
		Living::InitialisePhysicsFromHand(velocity, angular_velocity, status, thrower, dont_replant);
	if (physics == NULL || (!(physics->Flags & PHYSICS_OBJECT_FLAG_LANDED) && physics->object == this))
	{
		SetVillagerDisciple(NULL, DiscipleOnPickUp, 0);
	}
	return physics;
}

PhysicsInitialisation Villager::InitialisePhysics(const LHPoint& velocity, const LHPoint& angular_velocity,
                                                  Object* thrower, bool dont_replant, GInterfaceStatus* status)
{
	CreateDroppedResource((LHPoint*)&velocity, (LHPoint*)&angular_velocity, NULL);
	return Living::InitialisePhysics(velocity, angular_velocity, thrower, dont_replant, status);
}

PHYSICS_CONSTANTS_TYPE Villager::GetPhysicsConstantsType()
{
#ifdef VERSION_BW1WCI
	return info == &GVillagerInfo::InfoList[VILLAGER_INFO_MULE_HEAD] ? PHYSICS_CONSTANTS_TYPE_MULE_MAN
	                                                                 : PHYSICS_CONSTANTS_TYPE_VILLAGER;
#else
	return PHYSICS_CONSTANTS_TYPE_VILLAGER;
#endif
}

void Villager::SetUpPhysOb(PhysOb* phys_ob)
{
	float weight = GetWeight();
	if (weight < LIVING_MINIMUM_PHYSICS_WEIGHT)
	{
		weight = LIVING_MINIMUM_PHYSICS_WEIGHT;
	}
	phys_ob->SetUpConstants(weight, &EditorPhysics::PhysicsConstants[GetPhysicsConstantsType()], true);
	phys_ob->NumVertices = LIVING_PHYS_OB_NUM_VERTICES;
	phys_ob->Vertices = NEW(134) IPoint[phys_ob->NumVertices];
	phys_ob->CentreOfMass.Set(0.0f, GetHeight() * (0.5f / GetScale()), 0.0f);
	float halfHeight = GetHeight() * 0.5f;
	float radius = Get2DRadius();
	float middleWidth = radius * VILLAGER_PHYS_OB_MIDDLE_WIDTH;
	float middleDepth = radius;
	middleDepth *= PhysObDepths[1];
	float outerWidth = radius * VILLAGER_PHYS_OB_OUTER_WIDTH;
	float outerDepth = radius;
	outerDepth *= PhysObDepths[1];
	LHMatrix matrix;
	matrix.SetRotationY(HALF_PI_F);
	IPoint* vertex = phys_ob->Vertices;
	for (int i = 0; i < phys_ob->NumVertices; vertex++, i++)
	{
		vertex->Clear();
		switch (i)
		{
		case 0:
			vertex->Pos.Set(outerWidth, halfHeight, outerDepth);
			break;
		case 1:
			vertex->Pos.Set(-outerWidth, halfHeight, -outerDepth);
			break;
		case 2:
			vertex->Pos.Set(-outerWidth, halfHeight, outerDepth);
			break;
		case 3:
			vertex->Pos.Set(outerWidth, halfHeight, -outerDepth);
			break;
		case 4:
			vertex->Pos.Set(middleWidth, 0.0f, middleDepth);
			break;
		case 5:
			vertex->Pos.Set(-middleWidth, 0.0f, -middleDepth);
			break;
		case 6:
			vertex->Pos.Set(-middleWidth, 0.0f, middleDepth);
			break;
		case 7:
			vertex->Pos.Set(middleWidth, 0.0f, -middleDepth);
			break;
		case 8:
			vertex->Pos.Set(outerWidth, -halfHeight, outerDepth);
			break;
		case 9:
			vertex->Pos.Set(-outerWidth, -halfHeight, -outerDepth);
			break;
		case 10:
			vertex->Pos.Set(-outerWidth, -halfHeight, outerDepth);
			break;
		case 11:
			vertex->Pos.Set(outerWidth, -halfHeight, -outerDepth);
			break;
		}
		matrix.TransformPoint(vertex->Pos);
		phys_ob->Radius = max(phys_ob->Radius, vertex->Pos.GetNorme());
	}
	phys_ob->NumFaces = LIVING_PHYS_OB_NUM_FACES;
	PTri* faces = NEW(204) PTri[phys_ob->NumFaces];
	phys_ob->Faces = faces;
	faces[0].Set(1, 2, 0);
	faces[1].Set(0, 3, 1);
	faces[2].Set(5, 1, 3);
	faces[3].Set(7, 5, 3);
	faces[4].Set(7, 3, 0);
	faces[5].Set(4, 7, 0);
	faces[6].Set(6, 4, 0);
	faces[7].Set(2, 6, 0);
	faces[8].Set(6, 2, 1);
	faces[9].Set(5, 6, 1);
	faces[10].Set(9, 5, 7);
	faces[11].Set(11, 9, 7);
	faces[12].Set(11, 7, 4);
	faces[13].Set(8, 11, 4);
	faces[14].Set(10, 8, 4);
	faces[15].Set(6, 10, 4);
	faces[16].Set(10, 6, 5);
	faces[17].Set(9, 10, 5);
	faces[18].Set(11, 10, 9);
	faces[19].Set(8, 10, 11);
	phys_ob->SetUpMoi();
	phys_ob->WindResist *= LIVING_PHYS_OB_WIND_RESIST_SCALE;
	phys_ob->SetUpPos();
}

PHYSICS_CONSTANTS_TYPE Animal::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_ANIMAL;
}

void Animal::SetUpPhysOb(PhysOb* phys_ob)
{
	float weight = GetWeight();
	if (weight < LIVING_MINIMUM_PHYSICS_WEIGHT)
	{
		weight = LIVING_MINIMUM_PHYSICS_WEIGHT;
	}
	phys_ob->SetUpConstants(weight, &EditorPhysics::PhysicsConstants[GetPhysicsConstantsType()], true);
	phys_ob->NumVertices = LIVING_PHYS_OB_NUM_VERTICES;
	phys_ob->Vertices = NEW(289) IPoint[phys_ob->NumVertices];
	phys_ob->CentreOfMass.Set(0.0f, GetHeight() * (0.5f / GetScale()), 0.0f);
	float    halfHeight = GetHeight() * 0.5f;
	float    radius = Get2DRadius();
	IPoint*  vertex = phys_ob->Vertices;
	float    middleWidth = radius * ANIMAL_PHYS_OB_MIDDLE_WIDTH;
	float    middleDepth = radius * ANIMAL_PHYS_OB_MIDDLE_DEPTH;
	float    outerWidth = radius * ANIMAL_PHYS_OB_OUTER_WIDTH;
	float    outerDepth = radius * ANIMAL_PHYS_OB_OUTER_DEPTH;
	LHMatrix matrix;
	matrix.SetRotationY(HALF_PI_F);
	for (int i = 0; i < phys_ob->NumVertices; vertex++, i++)
	{
		vertex->Clear();
		switch (i)
		{
		case 0:
			vertex->Pos.Set(outerWidth, halfHeight, outerDepth);
			break;
		case 1:
			vertex->Pos.Set(-outerWidth, halfHeight, -outerDepth);
			break;
		case 2:
			vertex->Pos.Set(-outerWidth, halfHeight, outerDepth);
			break;
		case 3:
			vertex->Pos.Set(outerWidth, halfHeight, -outerDepth);
			break;
		case 4:
			vertex->Pos.Set(middleWidth, 0.0f, middleDepth);
			break;
		case 5:
			vertex->Pos.Set(-middleWidth, 0.0f, -middleDepth);
			break;
		case 6:
			vertex->Pos.Set(-middleWidth, 0.0f, middleDepth);
			break;
		case 7:
			vertex->Pos.Set(middleWidth, 0.0f, -middleDepth);
			break;
		case 8:
			vertex->Pos.Set(outerWidth, -halfHeight, outerDepth);
			break;
		case 9:
			vertex->Pos.Set(-outerWidth, -halfHeight, -outerDepth);
			break;
		case 10:
			vertex->Pos.Set(-outerWidth, -halfHeight, outerDepth);
			break;
		case 11:
			vertex->Pos.Set(outerWidth, -halfHeight, -outerDepth);
			break;
		}
		matrix.TransformPoint(vertex->Pos);
		phys_ob->Radius = max(phys_ob->Radius, vertex->Pos.GetNorme());
	}
	phys_ob->NumFaces = LIVING_PHYS_OB_NUM_FACES;
	PTri* faces = NEW(362) PTri[phys_ob->NumFaces];
	phys_ob->Faces = faces;
	faces[0].Set(1, 2, 0);
	faces[1].Set(0, 3, 1);
	faces[2].Set(5, 1, 3);
	faces[3].Set(7, 5, 3);
	faces[4].Set(7, 3, 0);
	faces[5].Set(4, 7, 0);
	faces[6].Set(6, 4, 0);
	faces[7].Set(2, 6, 0);
	faces[8].Set(6, 2, 1);
	faces[9].Set(5, 6, 1);
	faces[10].Set(9, 5, 7);
	faces[11].Set(11, 9, 7);
	faces[12].Set(11, 7, 4);
	faces[13].Set(8, 11, 4);
	faces[14].Set(10, 8, 4);
	faces[15].Set(6, 10, 4);
	faces[16].Set(10, 6, 5);
	faces[17].Set(9, 10, 5);
	faces[18].Set(11, 10, 9);
	faces[19].Set(8, 10, 11);
	phys_ob->SetUpMoi();
	phys_ob->WindResist *= LIVING_PHYS_OB_WIND_RESIST_SCALE;
	phys_ob->SetUpPos();
}

Object* Villager::EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map)
{
	LANDED_TYPES side = LANDED_DEFAULT;
	if (physics_object != NULL)
	{
		float angle;
		if (physics_object->Physics.OldMatrix.GetVectorX().y < -LIVING_FALL_SIDE_THRESHOLD)
		{
			side = LANDED_ON_RIGHT_SIDE;
			angle = heading_from_direction_vector(physics_object->Physics.OldMatrix.GetVectorY());
			if (physics_object->GetPlayer() != NULL)
			{
				physics_object->GetPlayer()->MakeCreatureEmpathiseWithPlayer(CREATURE_DESIRE_ANGER,
				                                                             VILLAGER_LANDED_ON_SIDE_EMPATHY, Pos);
			}
		}
		else if (physics_object->Physics.OldMatrix.GetVectorX().y > LIVING_FALL_SIDE_THRESHOLD)
		{
			side = LANDED_ON_LEFT_SIDE;
			angle = angle_correct(heading_from_direction_vector(physics_object->Physics.OldMatrix.GetVectorY()) + PI_F);
			if (physics_object->GetPlayer() != NULL)
			{
				physics_object->GetPlayer()->MakeCreatureEmpathiseWithPlayer(CREATURE_DESIRE_ANGER,
				                                                             VILLAGER_LANDED_ON_SIDE_EMPATHY, Pos);
			}
		}
		else
		{
			side = LANDED_STANDING;
			angle = angle_correct(heading_from_direction_vector(physics_object->Physics.OldMatrix.GetVectorZ()) + PI_F);
			if (physics_object->GetPlayer() != NULL)
			{
				physics_object->GetPlayer()->MakeCreatureEmpathiseWithPlayer(CREATURE_DESIRE_COMPASSION,
				                                                             VILLAGER_LANDED_UPRIGHT_EMPATHY, Pos);
			}
		}
		SetYAngle(angle);
		if (!(physics_object->Flags & PHYSICS_OBJECT_FLAG_LANDED))
		{
			Flags &= ~VILLAGER_FLAG_BEEN_PICKED_UP;
		}
	}
	Object* object = Object::EndPhysics(physics_object, insert_back_into_map);
	StatusFallSide = side;
	Pos.SetAltitude(0.0f);
	if (Pos.IsWater())
	{
		if (GetLife() <= 0.0f)
		{
			if (IsDead())
			{
				SetTopState(VILLAGER_STATE_DYING);
				TurnsUntilNextStateChange = GetInfo()->DyingTimeWithoutGraveyard;
			}
			else
			{
				TurnsUntilNextStateChange = 0;
				VillagerDead(DEATH_REASON_PLAYER_INTERACTION_DROWN,
				             physics_object != NULL ? physics_object->GetPlayer() : GGame::g_game->GetNeutralPlayer(),
				             VILLAGER_DROWN_DAMAGE, true);
			}
		}
		else
		{
			TurnsUntilNextStateChange = GetInfo()->DrowningTime;
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
			LastPlayerToInteract = physics_object != NULL ? physics_object->GetPlayer() : NULL;
#endif
			SetTopState(VILLAGER_STATE_DROWNING);
		}
	}
	else if (GetLife() <= 0.0f)
	{
		GPlayer* player = physics_object != NULL ? physics_object->GetPlayer() : NULL;
		if (StatusDying == true)
		{
			SetTopState(VILLAGER_STATE_DEAD);
		}
		else
		{
			VillagerDead(DEATH_REASON_PLAYER_INTERACTION, player, 0.0f, true);
		}
		StatusFallSide = side;
	}
	else
	{
		if (status & LIVING_STATUS_SPECIAL)
		{
			TestSpecial();
		}
		uint8_t previousState = action.states[LIVING_ACTION_INDEX_PREVIOUS];
		SetTopState(VILLAGER_STATE_LANDED);
		if ((GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) ||
		    GVillagerStateTableInfo::Infos[previousState].ResumeAfterLanding)
		{
			SetTopState(previousState);
		}
	}
	return object;
}

Object* Animal::EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map)
{
	LANDED_TYPES side = LANDED_DEFAULT;
	if (physics_object != NULL)
	{
		if (physics_object->Physics.OldMatrix.GetVectorX().y > LIVING_FALL_SIDE_THRESHOLD)
		{
			side = LANDED_ON_RIGHT_SIDE;
		}
		else if (physics_object->Physics.OldMatrix.GetVectorX().y < -LIVING_FALL_SIDE_THRESHOLD)
		{
			side = LANDED_ON_LEFT_SIDE;
		}
		else
		{
			side = LANDED_STANDING;
		}
		float angle = angle_correct(heading_from_direction_vector(physics_object->Physics.Matrix.GetVectorZ()) + PI_F);
		SetYAngle(angle);
	}
	Object* object = Object::EndPhysics(physics_object, insert_back_into_map);
	StatusFallSide = side;
	Pos.SetAltitude(0.0f);
	if (GetLife() <= 0.0f)
	{
		bool32_t dying = StatusDying == true;
		SetDying();
		StatusFallSide = side;
		if (dying)
		{
			SetTopState(ANIMAL_STATE_DEAD);
		}
	}
	else
	{
		SetTopState(ANIMAL_STATE_LANDED);
	}
	return object;
}
