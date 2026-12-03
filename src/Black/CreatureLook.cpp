#include "MaxFloat.h"
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"

#include "MapCoordsMeters.h"
#include "CreatureLook.h"

#include "ColourConstants.h" /* For White */

#include "Abode.h"
#include "Animal.h"
#include "AnimalDove.h"
#include "Citadel.h"
#include "CitadelHeart.h"
#include "Creature.h"
#include "Creature3D.h"
#include "CreatureActionInfo.h"
#include "CreatureInfo.h"
#include "CreatureMental.h"
#include "CreatureMentalBelief.h"
#include "CreaturePhysical.h"
#include "Fixed.h"
#include "Game3DObject.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include "Game.h"
#include "GameInfo.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "Map.h"
#include "Player.h"
#include "MobileStatic.h"
#include "Rand.h"
#include "Tree.h"
#include "Utils.h"
#include "Town.h"
#include "StoragePit.h"
#include "Villager.h"

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 5)
#endif

void Creature::Look()
{
	uint16_t cellX = Pos.MapX();
	uint16_t cellZ = Pos.MapZ();
	LookAtSquaresInSpiral(cellX, cellZ, physical->GetVisionRange());
	Pos.SetMapX(cellX);
	Pos.SetMapZ(cellZ);
	if (physical->ObjectCarried != NULL)
	{
		if (physical->ObjectCarried->IsAvailable())
		{
			mind->AddBeliefAboutObject(this, physical->ObjectCarried);
		}
		else
		{
			physical->ObjectCarried = NULL;
			physical->Creature3d->HeldObject = NULL;
			mind->agenda.Clear();
		}
	}
	mind->VisionState.ThingToLookAt.Process(this);
}

float MobileStatic::GetHowMuchCreatureWantsToLookAtMe()
{
	return IsToy(NULL) ? 0.9f : 0.4f;
}

float Dove::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.9f;
}

float Animal::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.7f;
}

float Creature::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.85f;
}

float Villager::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.5f;
}

float Citadel::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.9f;
}

float Abode::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.4f;
}

float Tree::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.3f;
}

float Fixed::GetHowMuchCreatureWantsToLookAtMe()
{
	return 0.25f;
}

CreatureVisionState::CreatureVisionState()
{
	Reset();
	SpiralSquaresLeft = 0;
}

void CreatureVisionState::Reset()
{
	LookedAtPosOfObjectToUse = false;
	SeenObjectToUse = false;
	LookedAtPosOfObjectToActOn = false;
	SeenObjectToActOn = false;
	NumObjectsSeen = 0;
}

void Creature::UpdateLongRangeVision()
{
	Town*         town;
	unsigned long distance;
	if (Pos.GetNearestTown(&town, &distance, LastTownSeen, TRIBE_TYPE_NONE) && town != NULL && town != LastTownSeen)
	{
		LastTownSeen = town;
		mind->AddBeliefAboutObject(this, town);
		StoragePit* pit = town->GetStoragePit();
		if (pit != NULL)
			mind->AddBeliefAboutObject(this, pit);
	}
	Citadel* citadel = Pos.GetNearestCitadel(MaxFloat);
	if (citadel != NULL && citadel != LastCitadelSeen)
	{
		LastCitadelSeen = citadel;
		mind->AddBeliefAboutObject(this, citadel);
		if (citadel->heart.Get() != NULL)
			mind->AddBeliefAboutObject(this, citadel->heart.Get());
	}
}

CreatureLookState::CreatureLookState(const CreatureInfo* info)
{
	GameTurn = 0;
	Priority = 0;
	PhaseTurns = 0;
	Phase = CREATURE_LOOK_PHASE_AT_DESTINATION;
	SideToSideAngle = 0;
	SideToSideSpeed = info->LookSideToSideSpeed;
	Pitch = info->LookPitchStart;
	PitchSpeed = info->LookPitchSpeed;
	RunAwayLooking = false;
	RunAwayTurns = 0;
	ScriptFocus = false;
}

int Creature::LookWhileGoingTowardsObject(MapCoords* destination)
{
	CreatureBelief* belief = mind->agenda.SubActionAgenda.GetObjectArgument();
	Object*         object = dynamic_cast<Object*>(belief->GetPointer());
	MapCoords*      pos = object != NULL ? &object->Pos : &belief->Pos;
	LHPoint         point;
	GLandscape::ConvertMapCoordToLandscapePoint(*pos, point);
	if (object != NULL)
		point.y += object->GetHeight();
	return LookTowardsPos(&point, destination);
}

int Creature::LookWhileGoingTowardsPoint(MapCoords* destination)
{
	LHPoint point = *mind->agenda.SubActionAgenda.GetPositionArgument();
	return LookTowardsPos(&point, destination);
}

int Creature::LookDown(MapCoords* destination)
{
	*destination = Pos;
	destination->altitude = 0;
	return true;
}

int Creature::LookStoned(MapCoords* destination)
{
	GetCreature3D()->EyeState = LH3D_CREATURE_EYE_STATE_WIDE;
	return LookAround(destination);
}

int Creature::LookJustWokenUp(MapCoords* destination)
{
	GetCreature3D()->EyeLidLevel = CREATURE_LOOK_JUST_WOKEN_EYE_LID_LEVEL;
	GetCreature3D()->BlinkPeriod = LH3D_CREATURE_DEFAULT_BLINK_PERIOD / 2;
	return LookAround(destination);
}

int Creature::LookAtPartner(MapCoords* destination)
{
	if (mind->agenda.SubActionAgenda.Partner != NULL)
	{
		destination->x = mind->agenda.SubActionAgenda.Partner->Pos.x;
		destination->z = mind->agenda.SubActionAgenda.Partner->Pos.z;
		destination->altitude = mind->agenda.SubActionAgenda.Partner->GetHeight();
		return true;
	}
	return false;
}

int Creature::LookAtDependents(MapCoords* destination)
{
	if (ControlledVillagers.count > 0)
	{
		Villager* villager = ControlledVillagers.GetAtPosition(GAME_RAND(515, ControlledVillagers.count));
		destination->x = villager->Pos.x;
		destination->z = villager->Pos.z;
		destination->altitude = villager->GetHeight();
		return true;
	}
	return false;
}

int Creature::LookAtObjectFlutteringEyelids(MapCoords* destination)
{
	GetCreature3D()->BlinkPeriod = LH3D_CREATURE_DEFAULT_BLINK_PERIOD / 4;
	return LookAtObjectArgument(destination);
}

int Creature::LookFrightened(MapCoords* destination)
{
	GetCreature3D()->EyeState = LH3D_CREATURE_EYE_STATE_FRIGHTENED;
	return LookAround(destination);
}

void Creature::LookAtObjectsOnMapcell(long cell_x, long cell_z)
{
	if (mind->agenda.CurrentPlan.ObjectToActOn != NULL &&
	    mind->agenda.CurrentPlan.ObjectToActOn->Pos.MapX() == cell_x &&
	    mind->agenda.CurrentPlan.ObjectToActOn->Pos.MapZ() == cell_z)
		mind->VisionState.LookedAtPosOfObjectToActOn = true;
	if (mind->agenda.CurrentPlan.ObjectToUse != NULL && mind->agenda.CurrentPlan.ObjectToUse->Pos.MapX() == cell_x &&
	    mind->agenda.CurrentPlan.ObjectToUse->Pos.MapZ() == cell_z)
		mind->VisionState.LookedAtPosOfObjectToUse = true;
	MapCell* cell = GGame::g_game->map.ToMap(cell_x, cell_z);
	for (MapCellIterator it = cell->GetFirstIterator(); it.object != NULL;
	     it.object = it.object->GetMapChild(*it.cell), it.MoveToMobileObsIfNeededAndPoss())
	{
		if ((it.object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
		{
			CreatureBelief* belief = mind->AddBeliefAboutObject(this, it.object);
			mind->VisionState.ThingToLookAt.ConsiderNewObjectToLookAt(it.object, this);
			mind->VisionState.NumObjectsSeen++;
			if (GetPlayer() != NULL && GetPlayer()->GetCitadel() != NULL &&
			    it.object == GetPlayer()->GetCitadel()->heart.Get())
				mind->CitadelHeartBelief = belief;
		}
	}
}

void CreatureVisionState::CalculatePosToLookAt(uint16_t cell_x, uint16_t cell_z, MapCoords* out)
{
	if (SpiralRing > 1)
	{
		uint32_t half = SpiralRing - 1;
		uint32_t along = SpiralStep % (SpiralRing * 2 - 2);
		switch (SpiralStep * 4 / (half * 8))
		{
		case 0:
			out->CellX = cell_x + along - half;
			out->CellZ = cell_z - half;
			break;
		case 1:
			out->CellX = cell_x + half;
			out->CellZ = cell_z + along - half;
			break;
		case 2:
			out->CellX = cell_x + half - along;
			out->CellZ = cell_z + half;
			break;
		case 3:
			out->CellX = cell_x - half;
			out->CellZ = cell_z + half - along;
			break;
		}
	}
	else
	{
		out->CellX = cell_x;
		out->CellZ = cell_z;
	}
}

void Creature::LookAtSquaresInSpiral(uint16_t cell_x, uint16_t cell_z, uint16_t range)
{
	if (mind->VisionState.SpiralSquaresLeft == 0)
	{
		mind->VisionState.SpiralSquaresLeft = range;
		mind->VisionState.SpiralRing = 1;
		mind->VisionState.SpiralStep = 0;
		if (CreatureActionInfo::g_CreatureActionInfos[mind->agenda.CurrentPlan.creature_action].NeedsToSeeObjects)
			mind->CheckIfIHaveSeenTheMostImportantObjects();
		mind->VisionState.Reset();
	}
	MapCoords coords;
	int       count = min(range / CREATURE_LOOK_MAX_SQUARES_PER_TURN, CREATURE_LOOK_MAX_SQUARES_PER_TURN);
	for (int i = 0; i < count; i++)
	{
		mind->VisionState.CalculatePosToLookAt(cell_x, cell_z, &coords);
		if (coords.InBounds() && CanSeePos(coords))
			LookAtObjectsOnMapcell(coords.MapX(), coords.MapZ());
		mind->VisionState.SpiralSquaresLeft--;
		if (mind->VisionState.SpiralSquaresLeft == 0)
			return;
		mind->VisionState.SpiralStep++;
		if (mind->VisionState.SpiralRing == 1 || mind->VisionState.SpiralStep >= mind->VisionState.SpiralRing * 8 - 8)
		{
			mind->VisionState.SpiralRing++;
			mind->VisionState.SpiralStep = 0;
		}
	}
}

bool32_t Creature::LookTowardsPos(LHPoint* pos, MapCoords* destination)
{
	LHPoint   point = *pos;
	MapCoords target;
	GLandscape::ConvertLandscapePointToMapCoord(point, target);
	float distance = GUtils::GetDistanceInMetres(&Pos, &target);
	if (distance <= CREATURE_LOOK_TOWARDS_MIN_DISTANCE)
	{
		return false;
	}
	if (distance <= GetInfo()->LookTowardsMaxDistance)
	{
		*destination = target;
	}
	else if (mind->LookState.Priority == 1.0f)
	{
		LookAtInterestingThingsEnRoute(destination);
		return true;
	}
	else
	{
		switch (mind->LookState.Phase)
		{
		case CREATURE_LOOK_PHASE_AT_DESTINATION:
			*destination = target;
			break;
		case CREATURE_LOOK_PHASE_EN_ROUTE:
			if (!LookAtInterestingThingsEnRoute(destination))
			{
				*destination = target;
			}
			break;
		case CREATURE_LOOK_PHASE_SIDE_TO_SIDE:
			LookFromSideToSide(destination);
			break;
		}
		mind->LookState.PhaseTurns++;
		if (mind->LookState.PhaseTurns >
		    (uint32_t)(GGameInfo::Info.NumGameTicksPerSecond() * CREATURE_LOOK_PHASE_SECONDS))
		{
			mind->LookState.PhaseTurns = 0;
			mind->LookState.Phase = (CREATURE_LOOK_PHASE)(mind->LookState.Phase + 1);
			if (mind->LookState.Phase == CREATURE_LOOK_PHASE_LAST)
			{
				mind->LookState.Phase = CREATURE_LOOK_PHASE_AT_DESTINATION;
			}
		}
	}
	return true;
}

bool32_t Creature::LookAtInterestingThingsEnRoute(MapCoords* destination)
{
	if (mind->VisionState.ThingToLookAt.Active)
	{
		*destination = mind->VisionState.ThingToLookAt.GetPosToLookAt();
		return true;
	}
	if (GGame::g_game->data.GameTurn - mind->LookState.GameTurn <
	    (uint32_t)(GGameInfo::Info.NumGameTicksPerSecond() * CREATURE_LOOK_PHASE_SECONDS))
	{
		*destination = mind->LookState.coords;
		return true;
	}
	mind->LookState.Priority = 0;
	return false;
}

bool32_t Creature::LookFromSideToSide(MapCoords* destination)
{
	mind->LookState.SideToSideAngle += mind->LookState.SideToSideSpeed;
	if (!(-GetInfo()->LookSideToSideMaxAngle < mind->LookState.SideToSideAngle &&
	      mind->LookState.SideToSideAngle < GetInfo()->LookSideToSideMaxAngle))
	{
		mind->LookState.SideToSideSpeed = -mind->LookState.SideToSideSpeed;
		mind->LookState.Pitch += mind->LookState.PitchSpeed;
		if (!(mind->LookState.Pitch < GetInfo()->LookPitchMax))
		{
			mind->LookState.Pitch = GetInfo()->LookPitchStart;
		}
	}
	float    scawenAngle = physical->Creature3d->GetHeading() + mind->LookState.SideToSideAngle;
	uint32_t angle = GUtils::ConvertScawenAngleToGameAngle(scawenAngle);
	*destination = Pos;
	float dx = GUtils::GetXByAngle(angle, mind->LookState.Pitch);
	destination->SetMetersX(destination->MetersX() + dx);
	float dz = GUtils::GetZByAngle(angle, mind->LookState.Pitch);
	destination->SetMetersZ(destination->MetersZ() + dz);
	return true;
}

int Creature::LookWhileRunningAwayFromObject(MapCoords* destination)
{
	GetCreature3D()->EyeState = LH3D_CREATURE_EYE_STATE_FRIGHTENED;
	mind->LookState.RunAwayTurns++;
	if (mind->LookState.RunAwayLooking)
	{
		if (mind->LookState.RunAwayTurns >
		    (uint32_t)(GGameInfo::Info.NumGameTicksPerSecond() * GetInfo()->RunAwayLookDuration))
		{
			mind->LookState.RunAwayLooking = false;
			mind->LookState.RunAwayTurns = 0;
		}
		return LookAtObjectArgument(destination);
	}
	if (mind->LookState.RunAwayTurns >
	    (uint32_t)(GGameInfo::Info.NumGameTicksPerSecond() * GetInfo()->RunAwayLookAwayDuration))
	{
		mind->LookState.RunAwayLooking = true;
		mind->LookState.RunAwayTurns = 0;
	}
	return false;
}

int Creature::LookWhileRunningAwayFromHand(MapCoords* destination)
{
	mind->LookState.RunAwayTurns++;
	if (mind->LookState.RunAwayLooking)
	{
		if (mind->LookState.RunAwayTurns >
		    (uint32_t)(GGameInfo::Info.NumGameTicksPerSecond() * GetInfo()->RunAwayLookDuration))
		{
			mind->LookState.RunAwayLooking = false;
			mind->LookState.RunAwayTurns = 0;
		}
		return LookAtHand(destination);
	}
	if (mind->LookState.RunAwayTurns >
	    (uint32_t)(GGameInfo::Info.NumGameTicksPerSecond() * GetInfo()->RunAwayLookAwayDuration))
	{
		mind->LookState.RunAwayLooking = true;
		mind->LookState.RunAwayTurns = 0;
	}
	return false;
}

int Creature::LookAtPlayer(MapCoords* destination)
{
	if (mind->AttitudeToPlayer.HandMovement > CREATURE_LOOK_AT_HAND_MOVEMENT)
	{
		return LookAtHand(destination);
	}
	return LookAtCamera(destination);
}

int Creature::LookAtPosition(MapCoords* destination)
{
	MapCoords coords;
	GLandscape::ConvertLandscapePointToMapCoord(*mind->agenda.SubActionAgenda.GetPositionArgument(), coords);
	*destination = coords;
	float distance = GUtils::GetDistanceInMetres(&Pos, destination);
	if (physical->Creature3d->IsMoving() && distance < CREATURE_LOOK_MIN_DISTANCE_WHEN_MOVING)
	{
		return false;
	}
	return true;
}

int Creature::LookAtObjectArgumentTop(MapCoords* destination)
{
	CreatureBelief* belief = mind->agenda.CurrentPlan.ObjectToActOn;
	Object*         object = dynamic_cast<Object*>(belief->GetPointer());
	float           distance = GUtils::GetDistanceInMetres(&Pos, &object->Pos);
	if (physical->Creature3d->IsMoving() && distance < CREATURE_LOOK_MIN_DISTANCE_WHEN_MOVING)
	{
		return false;
	}
	destination->x = belief->Pos.x;
	destination->z = belief->Pos.z;
	Creature* creature = dynamic_cast<Creature*>(object);
	if (creature != NULL)
	{
		if (creature->IsInHandInteract())
		{
			destination->altitude = creature->GetHeight();
			return true;
		}
		LH3DCreature* creature3d = creature->physical->Creature3d;
		float         groundAltitude = destination->GetAltitude();
		destination->altitude = creature3d->GetHeadPos()->y - groundAltitude;
		return true;
	}
	if (object->Game3dObject != NULL)
	{
		float scale = object->GetScale();
		destination->altitude = scale * object->Game3dObject->GetMesh()->BoundingBox.size.y * 2;
		return true;
	}
	destination->altitude = 0;
	return true;
}

int Creature::LookAtObjectArgumentBottom(MapCoords* destination)
{
	float distance = GUtils::GetDistanceInMetres(&Pos, &mind->agenda.CurrentPlan.ObjectToActOn->GetPointer()->Pos);
	if (physical->Creature3d->IsMoving() && distance < CREATURE_LOOK_MIN_DISTANCE_WHEN_MOVING)
	{
		return false;
	}
	destination->x = mind->agenda.CurrentPlan.ObjectToActOn->Pos.x;
	destination->z = mind->agenda.CurrentPlan.ObjectToActOn->Pos.z;
	return true;
}

int Creature::LookAtObjectArgument(MapCoords* destination)
{
	if (mind->agenda.SubActionAgenda.GetObjectArgument() != NULL)
	{
		CreatureBelief* belief = mind->agenda.SubActionAgenda.GetObjectArgument();
		Object*         object = dynamic_cast<Object*>(belief->GetPointer());
		if (object != physical->ObjectCarried)
		{
			float distance = GUtils::GetDistanceInMetres(&Pos, &belief->Pos);
			if (!(physical->Creature3d->IsMoving() && distance < CREATURE_LOOK_MIN_DISTANCE_WHEN_MOVING))
			{
				destination->x = object != NULL ? object->Pos.x : belief->Pos.x;
				destination->z = object != NULL ? object->Pos.z : belief->Pos.z;
				if (object != NULL)
				{
					float groundAltitude = object->Pos.altitude;
					destination->altitude = object->GetHeight() + groundAltitude;
					return true;
				}
				destination->altitude = 0;
				return true;
			}
		}
	}
	return false;
}

int Creature::LookAtFlyingObject(MapCoords* destination)
{
	if (mind->agenda.SubActionAgenda.GetObjectArgument() != NULL)
	{
		CreatureBelief* belief = mind->agenda.SubActionAgenda.GetObjectArgument();
		Object*         object = dynamic_cast<Object*>(belief->GetPointer());
		if (object != physical->ObjectCarried)
		{
			MapCoords* pos;
			if (object != NULL)
			{
				pos = &object->Pos;
			}
			else
			{
				pos = &belief->GetPointer()->Pos;
			}
			*destination = *pos;
			return true;
		}
	}
	return false;
}

int Creature::LookAround(MapCoords* destination)
{
	if (mind->VisionState.ThingToLookAt.Active)
	{
		*destination = mind->VisionState.ThingToLookAt.GetPosToLookAt();
	}
	else
	{
		*destination = DestPos;
	}
	return true;
}

int Creature::LookAtHand(MapCoords* destination)
{
	if (GetPlayer() != NULL)
	{
		LHPoint point = GetNearestHandInterfaceStatus()->ReportedHandPos;
		GLandscape::ConvertLandscapePointToMapCoord(point, *destination);
		destination->altitude = point.y - LH3DIsland::GetAltitude(point);
		return true;
	}
	return false;
}

int Creature::LookAtFeet(MapCoords* destination)
{
	float    heading = physical->Creature3d->Heading;
	uint32_t angle = GUtils::ConvertScawenAngleToGameAngle(heading);
	destination->SetMetersX(Pos.MetersX() + GUtils::GetXByAngle(angle, CREATURE_LOOK_AT_FEET_DISTANCE));
	destination->SetMetersZ(Pos.MetersZ() + GUtils::GetZByAngle(angle, CREATURE_LOOK_AT_FEET_DISTANCE));
	return true;
}

int Creature::LookAtCamera(MapCoords* destination)
{
	if (GetPlayer() != NULL)
	{
		LHPoint point = GetNearestCameraInterfaceStatus()->CameraPos;
		GLandscape::ConvertLandscapePointToMapCoord(point, *destination);
		destination->altitude = point.y - LH3DIsland::GetAltitude(point);
		return true;
	}
	return false;
}

CreatureInterestingThingToLookAt::CreatureInterestingThingToLookAt()
{
	Active = false;
	Thing = NULL;
	Priority = 0.0f;
	TurnsLooked = 0;
}

MapCoords CreatureInterestingThingToLookAt::GetPosToLookAt()
{
	if (Type == THING_TO_LOOK_AT_TYPE_OBJECT && Thing != NULL)
	{
		MapCoords pos = Thing->Pos;
		float     height = Thing->GetHeight();
		pos.altitude = height;
		return pos;
	}
	return coords;
}

float CreatureInterestingThingToLookAt::CalculateDistance(Creature* creature)
{
	MapCoords creaturePos = creature->Pos;
	MapCoords pos;
	if (Active)
	{
		if (Type == THING_TO_LOOK_AT_TYPE_OBJECT && Thing != NULL)
		{
			pos = Thing->Pos;
		}
		else
		{
			pos = coords;
		}
		return GUtils::GetDistanceInMetres(creaturePos, pos);
	}
	return MaxFloat;
}

float CreatureInterestingThingToLookAt::CalculateOverallPriority(Creature* creature)
{
	if (Active)
	{
		float distance = CalculateDistance(creature);
		float range = sqrt((double)creature->physical->GetVisionRange()) * MetresPerMapCell;
		if (distance < 0)
		{
			distance = 0;
		}
		else if (distance > range)
		{
			distance = range;
		}
		float nearness = distance < range * 0.5f ? 1.0f : 1.0f - distance / range;
		return nearness * (creature->mind->InnatePersonality.InterestInThingToLookAt[Type] * Priority);
	}
	return 0.0f;
}

void CreatureInterestingThingToLookAt::Process(Creature* creature)
{
	if (Active)
	{
		if (Type == THING_TO_LOOK_AT_TYPE_OBJECT)
		{
			if (Thing != NULL)
			{
				if ((Thing->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) || !creature->CanSeePos(Thing->Pos) ||
				    !creature->IsHeadingTowardsPos(Thing->Pos, CREATURE_LOOK_HEADING_TOLERANCE))
				{
					Active = false;
					Thing = NULL;
					return;
				}
			}
			else
			{
				Active = false;
				return;
			}
		}
		else if (!creature->CanSeePos(coords) ||
		         !creature->IsHeadingTowardsPos(coords, CREATURE_LOOK_HEADING_TOLERANCE))
		{
			Active = false;
			return;
		}
		TurnsLooked++;
	}
}

void CreatureInterestingThingToLookAt::ConsiderNewObjectToLookAt(GameThingWithPos* thing, Creature* creature)
{
	if (thing != creature && creature->CanSeePos(thing->Pos) &&
	    creature->IsHeadingTowardsPos(thing->Pos, CREATURE_LOOK_HEADING_TOLERANCE))
	{
		float priority = thing->GetHowMuchCreatureWantsToLookAtMe();
		float distance = GUtils::GetDistanceInMetres(thing->Pos, creature->Pos);
		float range = sqrt((double)creature->physical->GetVisionRange()) * MetresPerMapCell;
		float nearness = distance < range * 0.5f ? 1.0f : 1.0f - distance / range;
		float weight = creature->mind->InnatePersonality.InterestInThingToLookAt[THING_TO_LOOK_AT_TYPE_OBJECT];
		float seconds = (float)(TurnsLooked / GGameInfo::Info.NumGameTicksPerSecond());
		if (seconds < 0)
		{
			seconds = 0;
		}
		else if (seconds > ThingToLookAtMaxSeconds)
		{
			seconds = ThingToLookAtMaxSeconds;
		}
		float candidate = (1.0f - seconds / ThingToLookAtMaxSeconds) * weight * nearness * priority;
		float current = CalculateOverallPriority(creature);
		if (!Active || candidate > current)
		{
			Active = true;
			Type = THING_TO_LOOK_AT_TYPE_OBJECT;
			Thing = thing;
			Priority = priority;
			TurnsLooked = 0;
		}
	}
}

void CreatureInterestingThingToLookAt::ConsiderNewMountainsToLookAt(Creature* creature)
{
	MapCoords nearest;
	if (creature->mind->ExplorationMap.FindNearest(REGION_TYPE_HILL, creature->Pos, &nearest,
	                                               PREFERENCE_THAT_REGION_HAS_NOT_BEEN_VISITED_0, true))
	{
		float priority = ThingToLookAtMountainsPriority;
		float distance = GUtils::GetDistanceInMetres(nearest, creature->Pos);
		float range = sqrt((double)creature->physical->GetVisionRange()) * MetresPerMapCell;
		float nearness = distance < range * 0.5f ? 1.0f : 1.0f - distance / range;
		float weight = creature->mind->InnatePersonality.InterestInThingToLookAt[THING_TO_LOOK_AT_TYPE_MOUNTAIN];
		float seconds = (float)(TurnsLooked / GGameInfo::Info.NumGameTicksPerSecond());
		if (seconds < 0)
		{
			seconds = 0;
		}
		else if (seconds > ThingToLookAtMaxSeconds)
		{
			seconds = ThingToLookAtMaxSeconds;
		}
		float candidate = (1.0f - seconds / ThingToLookAtMaxSeconds) * weight * nearness * priority;
		float current = CalculateOverallPriority(creature);
		if (!Active || candidate > current)
		{
			Active = true;
			Type = THING_TO_LOOK_AT_TYPE_MOUNTAIN;
			coords = nearest;
			Priority = priority;
			TurnsLooked = 0;
		}
	}
}

void CreatureInterestingThingToLookAt::ConsiderNewWaterToLookAt(Creature* creature)
{
	MapCoords nearest;
	if (creature->mind->ExplorationMap.FindNearest(REGION_TYPE_WATER, creature->Pos, &nearest,
	                                               PREFERENCE_THAT_REGION_HAS_NOT_BEEN_VISITED_0, true))
	{
		float priority = ThingToLookAtWaterPriority;
		float distance = GUtils::GetDistanceInMetres(nearest, creature->Pos);
		float range = sqrt((double)creature->physical->GetVisionRange()) * MetresPerMapCell;
		float nearness = distance < range * 0.5f ? 1.0f : 1.0f - distance / range;
		float weight = creature->mind->InnatePersonality.InterestInThingToLookAt[THING_TO_LOOK_AT_TYPE_SEA];
		float seconds = (float)(TurnsLooked / GGameInfo::Info.NumGameTicksPerSecond());
		if (seconds < 0)
		{
			seconds = 0;
		}
		else if (seconds > ThingToLookAtMaxSeconds)
		{
			seconds = ThingToLookAtMaxSeconds;
		}
		float candidate = (1.0f - seconds / ThingToLookAtMaxSeconds) * weight * nearness * priority;
		float current = CalculateOverallPriority(creature);
		if (!Active || candidate > current)
		{
			Active = true;
			Type = THING_TO_LOOK_AT_TYPE_SEA;
			coords = nearest;
			Priority = priority;
			TurnsLooked = 0;
		}
	}
}

void Creature::LookAtMostInterestingObject()
{
	LHPoint point;
#ifdef VERSION_BW1WCI
	if (ConfinedToObject && ConfinementObject != NULL)
	{
		LH3DCreature* creature3d = physical->Creature3d;
		creature3d->SetLookPoint(((Creature*)ConfinementObject)->GetCreature3D()->GetHeadPos());
		return;
	}
#endif
	if (mind->LookState.ScriptFocus)
	{
		switch (mind->LookState.ScriptFocusType)
		{
		case CREATURE_LOOK_FOCUS_TYPE_OBJECT:
			if (mind->LookState.ScriptFocusObject != NULL)
			{
				GLandscape::ConvertMapCoordToLandscapePoint(mind->LookState.ScriptFocusObject->Pos, point);
				physical->Creature3d->SetLookPoint(&point);
			}
			break;
		case CREATURE_LOOK_FOCUS_TYPE_POINT:
			point = mind->LookState.ScriptFocusPoint;
			physical->Creature3d->SetLookPoint(&point);
			break;
		}
		return;
	}
	if (physical->Exhaustion > CREATURE_LOOK_EXHAUSTION_LEVEL &&
	    !(GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) &&
	    (mind->agenda.SubActionAgenda.TurnsInPart / CREATURE_LOOK_EXHAUSTION_TURNS & 1) == 1)
	{
		GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
		physical->Creature3d->SetLookPoint(&point);
	}
	CreatureAgenda* agenda = &mind->agenda;
	if (agenda->CurrentPlan.IsValid() && agenda->SubActionAgenda.IsValid())
	{
		MapCoords coords;
		int (Creature::*look)(MapCoords* destination) =
			mind->agenda.SubActionAgenda.SubActions[mind->agenda.SubActionAgenda.CurrentSubAction].LookFunction;
		if (look != NULL && !mind->agenda.SubActionAgenda.WaitingForBodyAction)
		{
			int (Creature::*function)(MapCoords* destination) =
				mind->agenda.SubActionAgenda.SubActions[mind->agenda.SubActionAgenda.CurrentSubAction].LookFunction;
			if ((this->*function)(&coords))
			{
				GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
				physical->Creature3d->SetLookPoint(&point);
				return;
			}
		}
	}
	MapCoords coords;
	LookAround(&coords);
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	physical->Creature3d->SetLookPoint(&point);
}
