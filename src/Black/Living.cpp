#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "Living.h"

#include <math.h>  /* For cos, sin, sqrt */
#include <stdio.h> /* For sprintf */

#include "ColourConstants.h" /* For White */
#include <Lionhead/LH3DLib/development/RPHolder.h>
#include "DataPath.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Game3DObject.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "ScriptedCamera.h"
#include "Game.h"
#include "GameInfo.h"
#include "Creature.h"
#include "Creature3D.h"
#include "CreaturePlanSettings.h"
#include "Audio.h"
#include "Footpath.h"
#include "FootpathNode.h"
#include "WorshipSite.h"
#include "WorshipTotem.h"
#include "Global.h"
#include "LivingInfo.h"
#include "ObjectMovementConstants.h"
#include "Rand.h"
#include "ReactionDoneWhen.h"
#include "Utils.h"
#include "Villager.h"
#include "VillagerStateTableInfo.h"
#include "AnimalStateTableInfo.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <Lionhead/LH3DLib/development/ValueSpinner.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LH3DLib/development/RPFollow.h>
#include <Lionhead/LH3DLib/development/LH3DObjectCollide.h>
#include "PhysicsObject.h"
#include "Player.h"
#include "Flock.h"
#include "MapCoordsMeters.h"
#include "GroupBehaviour.h"
#include "DanceGroup.h"
#include "Dance.h"
#include "Landscape.h"

#define LIVING_FOOTPATH_NODE_DISTANCE          0.03f
#define LIVING_FOOTPATH_POS_RANDOM_OFFSET      0x1000
#define LIVING_IMPACT_LAUNCH_SPEED             30.0f
#define LIVING_IMPACT_DAMAGE_THRESHOLD         2.0f
#define LIVING_IMPACT_DAMAGE_SCALE             0.03f
#define LIVING_SPIN_AROUND_STEPS_PER_FULL_TURN 16
#define LIVING_PATH_MIN_TURNS                  0.01f
#define LIVING_PATH_MIN_STEP_DISTANCE_SQ       0.001f
#define LIVING_RANDOM_POS_ATTEMPTS             2
#define LIVING_RANDOM_POS_SPIRAL_COUNT         25
#define LIVING_RANDOM_POS_FALLBACK_DISTANCE    10L

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 1700 ? 0 : (line) < 2000 ? 2 : (line) < 2200 ? 56 : 58))
#endif

// BW1W120 00bf3a60 BW1M119 null
static char VillagerStatesTitle[] = "Villager States";
// BW1W120 00bf3a70 BW1M119 null
static char AnimalStatesTitle[] = "Animal States";

const uint32_t NumTurnsToDieOver = 600;
const int16_t  NumTurnsDowned = 300;

uint8_t  LivingAction::DebugStates[1000];
uint32_t LivingAction::StateDebugCount;
uint32_t LivingAction::StateCheckSum;
uint32_t LivingAction::ReactionCheckSum = 0;
uint32_t LivingAction::DataCheckSum = 0;
uint32_t LivingAction::DestPosCheckSum = 0;
uint32_t LivingAction::PosCheckSum = 0;

Living::Living(const MapCoords& coords, const GLivingInfo* info) : MobileWallHug(coords, info)
{
	SetToZero();
	Strength = GetInfo()->Strength;
	SetLife(GetInfo()->life);
	uint32_t age = GAME_RAND(64, GetInfo()->StartAge / 2) + (GetInfo()->StartAge - GetInfo()->StartAge / 4);
	BirthTurn = 0;
	SetAge(age);
	SpecularColor = 0;
	GGame::g_game->GameLists.LivingList.AddToFirst(this);
	ReactionObject = NULL;
	data_path = NULL;
	data_for_script_remind = NULL;
}

void Living::SetToZero()
{
	StructureMovingOn = NULL;
	FlockRank = 0;
	Strength = 0;
	SetLife(0.0f);
	reaction = NULL;
	dance_group = NULL;
	status = 0;
	data_path = NULL;
	data_for_script_remind = NULL;
	footpath = NULL;
	footpath_node = NULL;
	flock = NULL;
	DanceIndex = 0;
	PromenadeState = 0;
}

void Living::ToBeDeleted(bool32_t delete_now)
{
	IsCreature();
	if (reaction.Get() != NULL)
	{
		StopReacting();
	}
	if (GGame::g_game->GameLists.LivingList.Find(this) != NULL)
	{
		GGame::g_game->GameLists.LivingList.Remove(this);
	}
	if (data_path != NULL)
	{
		data_path->ToBeDeleted(false);
		data_path = NULL;
	}
	if (data_for_script_remind != NULL)
	{
		data_for_script_remind->ToBeDeleted(false);
		data_for_script_remind = NULL;
	}
	if (IsDancing())
	{
		RemoveFromDance(true);
	}
	if (flock.Get() != NULL)
	{
		flock->RemoveLivingFromFlock(this, true);
		SetFlock(NULL);
	}
	MobileWallHug::ToBeDeleted(delete_now);
	LHLinkedNode<ReactionDoneWhen*>* node = reaction_done_when.Head.Get();
	while (node != NULL)
	{
		LHLinkedNode<ReactionDoneWhen*>* next = node->next.Get();
		delete node->payload;
		delete node;
		node = next;
	}
	reaction_done_when.Head = NULL;
}

bool32_t Living::InvalidState()
{
	return false;
}

void Living::GetFinalDestPos(MapCoords* out)
{
	if (footpath != NULL && footpath_node != NULL &&
	    footpath->GetEndNonHiddenNode(*out, StatusFootpathBackwards) != NULL)
		return;
	*out = *GetDestPos();
}

int Living::SimpleMoveTo()
{
	if (Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE)
		return 0;
	int result = MobileWallHug::SimpleMoveTo();
	if (result == MOVE_TO_STATES_REACHED_DESTINATION)
		PopFromAgenda();
	return result;
}

int Living::MoveToPos()
{
	if (Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE)
	{
		return 0;
	}
	int result = MoveTo();
	if (result == MOVE_TO_STATES_REACHED_DESTINATION)
	{
		PopFromAgenda();
	}
	return result;
}

int Living::MoveToPos3D()
{
	int result = MoveTo3D();
	if (result == MOVE_TO_STATES_REACHED_DESTINATION)
		PopFromAgenda();
	return result;
}

bool32_t Living::MoveToObject()
{
	int result = MoveToObjectPos();
	switch (result)
	{
	case MOVE_TO_STATES_REACHED_DESTINATION:
		PopFromAgenda();
		target = NULL;
		break;
	case OBJECT_MOVE_RESULT_TARGET_UNAVAILABLE:
		SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		target = NULL;
		return true;
	}
	return result;
}

bool32_t Living::WaitForCounter()
{
	if (--TurnsUntilNextStateChange <= 0)
	{
		PopFromAgenda();
	}
	return true;
}

bool32_t Living::Flying()
{
	return true;
}

int Living::MoveByTeleport(const MapCoords& pos)
{
	SoundTag::Create(Pos, LH_SAMPLE_G_SPELLTELEPORTENERGISEGO, false, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, true,
	                 AUDIO_SFX_BANK_TYPE_IN_GAME, false);
	SoundTag::Create(pos, LH_SAMPLE_G_SPELLTELEPORTENERGISEARRIVE, false, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, true,
	                 AUDIO_SFX_BANK_TYPE_IN_GAME, false);
	return MoveMapObject(pos);
}

bool32_t Living::SetDying()
{
	if (!(Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS))
	{
		if (StatusDying != true)
		{
			SetLife(0.0f);
			SetTopState(VILLAGER_STATE_DYING);
			StatusDying = true;
			StatusFallSide = LANDED_DEFAULT;
		}
		TurnsUntilNextStateChange = GetNumTurnsToDieOver();
		return true;
	}
	return false;
}

uint32_t Living::GetNumTurnsToDieOver()
{
	return NumTurnsToDieOver;
}

bool32_t Living::Dying()
{
	PlayAnimThenSetState(VILLAGER_STATE_DEAD, 1);
	return true;
}

bool32_t Living::Dead()
{
	if (flock.Get() != NULL)
	{
		flock->RemoveLivingFromFlock(this, true);
		SetFlock(NULL);
	}
	if ((!IsControlledByScript() && TurnsUntilNextStateChange-- == 0) || GetDeathReason() == DEATH_REASON_SACRIFICE)
	{
		CreateSmokyStuff(0, 1.0f, LH3D_COLOR_WHITE);
		ToBeDeleted(false);
		return GAME_RETURNS_TO_BE_DELETED;
	}
	return true;
}

void Living::SetDowned()
{
	StatusDowned = true;
	SetLife(0.05f);
	SetTopState(VILLAGER_STATE_DOWNED);
}

bool32_t Living::Downed()
{
	PlayAnimThenSetState(VILLAGER_STATE_BEING_EATEN, 1);
	TurnsUntilNextStateChange = NumTurnsDowned;
	return true;
}

bool32_t Living::BeingEaten()
{
	if (--TurnsUntilNextStateChange == 0)
	{
		TurnsUntilNextStateChange = LIVING_BEING_EATEN_TURNS;
		if (Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE)
		{
			PlayAnimThenSetState(VILLAGER_STATE_LANDED, 1);
			return true;
		}
		SetLife(0.0f);
		PlayAnimThenSetState(VILLAGER_STATE_DEAD, 1);
	}
	return true;
}

bool32_t Living::LookAtObject(GameThingWithPos* object, unsigned long speed)
{
	if (object == NULL)
		return true;
	return LookAtPos(object->Pos, speed);
}

bool32_t Living::LookAtPos(const MapCoords& pos, unsigned long speed)
{
	long turn;
	switch (speed)
	{
	case LIVING_LOOK_AT_SPEED_SLOW:
		turn = GAME_ANGLE_FULL_TURN / LIVING_LOOK_AT_STEPS_PER_FULL_TURN_SLOW;
		break;
	case LIVING_LOOK_AT_SPEED_NORMAL:
		turn = GAME_ANGLE_FULL_TURN / LIVING_LOOK_AT_STEPS_PER_FULL_TURN_NORMAL;
		break;
	case LIVING_LOOK_AT_SPEED_FAST:
		turn = GAME_ANGLE_FULL_TURN / LIVING_LOOK_AT_STEPS_PER_FULL_TURN_FAST;
		break;
	}
	long angle = GUtils::GetAngleFromXZ(Pos, pos);
	long difference = angle - GetGameAngle();
	if (abs(difference) < turn)
	{
		SetGameAngle(angle);
		return true;
	}
	if (difference > 0 && (unsigned long)difference < GAME_ANGLE_HALF_TURN ||
	    difference <= 0 && (unsigned long)abs(difference) >= GAME_ANGLE_HALF_TURN)
	{
		SetGameAngle((GetGameAngle() + turn) & GAME_ANGLE_MASK);
	}
	else
	{
		SetGameAngle((GetGameAngle() - turn) & GAME_ANGLE_MASK);
	}
	return false;
}

void Living::SpinAround()
{
	SetGameAngle((GetGameAngle() + GAME_ANGLE_FULL_TURN / LIVING_SPIN_AROUND_STEPS_PER_FULL_TURN) & GAME_ANGLE_MASK);
}

bool32_t Living::InHand()
{
	return true;
}

bool32_t Living::CreateCreatureFromLiving(GPlayer* player, const MapCoords& coords)
{
	return true;
}

class ProcessLivingDebugElement
{
public:
	// BW1W120 00d23150 BW1M119 01b26f08
	static ProcessLivingDebugElement VillagerStates[VILLAGER_STATE_LAST_STATE];
	// BW1W120 00d20568 BW1M119 01b24318
	static ProcessLivingDebugElement AnimalStates[ANIMAL_STATE_LAST_STATE];

	int     field_0x0;
	char    Name[200];
	uint8_t field_0xcc;
	int     field_0xd0;

	// BW1W120 inlined BW1M119 0138be70
	ProcessLivingDebugElement()
	{
		field_0x0 = -1;
		Name[0] = '\0';
	}
	// BW1W120 inlined BW1M119 0138bdf0
	~ProcessLivingDebugElement() {}

	// BW1W120 005ec700 BW1M119 null
	static void InitStateNames();
};

ProcessLivingDebugElement ProcessLivingDebugElement::VillagerStates[VILLAGER_STATE_LAST_STATE];
ProcessLivingDebugElement ProcessLivingDebugElement::AnimalStates[ANIMAL_STATE_LAST_STATE];

// BW1W120 00d20560 BW1M119 null
static uint32_t UnusedStatic;

void ProcessLivingDebugElement::InitStateNames()
{
	for (uint8_t state = 0; state < VILLAGER_STATE_LAST_STATE; state++)
	{
		strcpy(VillagerStates[state].Name, "... - ");
		strcat(VillagerStates[state].Name, GVillagerStateTableInfo::Info[state].name);
		VillagerStates[state].field_0xcc = 0;
		VillagerStates[state].field_0xd0 = 0;
	}
	for (uint8_t animalState = 0; animalState < ANIMAL_STATE_LAST_STATE; animalState++)
	{
		strcpy(AnimalStates[animalState].Name, "... - ");
		strcat(AnimalStates[animalState].Name, GAnimalStateTableInfo::Infos[animalState].name);
		AnimalStates[animalState].field_0xcc = 0;
		AnimalStates[animalState].field_0xd0 = 0;
	}
}

void Living::ProcessLiving()
{
	int                      numPlanning = 0;
	LHLinkedNode<Creature*>* node;
	for (node = Creature::CreatureList.GetStart(); node != NULL; node = node->next.Get())
	{
		switch (node->payload->GetCreature3D()->RpFollow->FollowState)
		{
		case RPFOLLOW_STATE_PLANNING:
		case RPFOLLOW_STATE_REPLANNING:
			numPlanning++;
			break;
		}
	}
	if (numPlanning == 0)
	{
		numPlanning = 1;
	}
	int updatesPerTurn = RPFOLLOW_MAX_PLAN_UPDATES / numPlanning;
	updatesPerTurn = max(1, updatesPerTurn);
	for (node = Creature::CreatureList.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->GetCreature3D()->RpFollow->UpdatesPerTurn = updatesPerTurn;
	}
	CreaturePlanSettings::NumGoalsToPlanPerTurn = Creature::CreatureList.count < LIVING_PLAN_MANY_CREATURES
	                                                  ? LIVING_PLAN_GOALS_PER_TURN
	                                                  : LIVING_PLAN_GOALS_PER_TURN_MANY;
	Living* next;
	for (Living* living = GGame::g_game->GameLists.LivingList.Get(); living != NULL; living = next)
	{
		next = living->next;
		living->coords = living->Pos;
		living->ProcessReaction();
		living->ProcessState();
	}
	GGame::g_game->field_0x2502cc = 20;
}

void Living::Birthday() {}

bool32_t Living::CanSee(Object* object)
{
	long angle = GUtils::GetAngleFromDXDZ(object->Pos.MapX() - Pos.MapX(), object->Pos.MapZ() - Pos.MapZ());
	return (unsigned long)abs(angle - GetGameAngle()) < GAME_ANGLE_QUARTER_TURN;
}

bool32_t Living::IsReadyForNewAnimation(unsigned long num_cycles)
{
	uint32_t duration = Game3dObject->GetCurrentAnim()->Duration * num_cycles;
	return action.TurnsSinceStateChange * GameInfo.MillisecondsPerGameTurn >= duration;
}

bool32_t Living::WaitForAnimation()
{
	if (IsReadyForNewAnimation(1))
	{
		PopFromAgenda();
		return false;
	}
	return true;
}

void Living::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::CallVirtualFunctionsForCreation(coords);
	SetAnim(true);
}

float Living::CalculateDesireChangeByDistance(Object* object, float max_distance)
{
	return CalculateDesireChangeByDistance(object->Pos, max_distance);
}

float Living::CalculateDesireChangeByDistance(const MapCoords& pos, float max_distance)
{
	float distance = GUtils::GetDistanceInMetres(Pos, pos);
	return CalculateDesireChangeByDistance(distance, max_distance);
}

float Living::CalculateDesireChangeByDistance(float distance, float max_distance)
{
	return GUtils::SigmoidThreshold(0.5f, 1.0f - min(distance, max_distance) / max_distance);
}

Reaction* Living::GetReaction()
{
	return dynamic_cast<Reaction*>(reaction.Get());
}

void Living::PopFromAgenda()
{
	SetTopState(action.GetState(LIVING_ACTION_INDEX_FINAL));
}

bool32_t Living::IsDeathState(unsigned long state) const
{
	return state >= VILLAGER_STATE_SET_DYING && state <= VILLAGER_STATE_DOWNED;
}

void Living::PlayAnimThenSetState(uint8_t state, unsigned long flags)
{
	if (CallExitStateFunction(state))
		CallEntryStateFunction(VILLAGER_STATE_WAIT_FOR_ANIMATION, state);
}

uint32_t Living::GetAge()
{
	return (GGame::g_game->GetGameTurn() - BirthTurn) / GameInfo.TimeScale;
}

void Living::SetStateAnim()
{
	int anim = GetAnimId();
	if (anim < 0)
		return;
	if (LH3DAnim::GetPackedAnim(anim) != Game3dObject->GetCurrentAnim())
	{
		Game3dObject->SetCurrentAnim(LH3DAnim::GetPackedAnim(anim));
		Game3dObject->SetCurrentCycleTime(0);
		if (data_for_script_remind != NULL)
			data_for_script_remind->OverrideAnim = anim;
	}
}

void Living::SetAnim(bool32_t restart)
{
	int anim = GetAnimId();
	SetAnim(anim, restart);
}

void Living::SetAnim(long anim, bool32_t restart)
{
	if (anim < 0)
		return;
	LH3DAnim* packed = LH3DAnim::GetPackedAnim(anim);
	if (packed != Game3dObject->GetCurrentAnim())
	{
		Game3dObject->SetCurrentAnim(packed);
		if (restart && !IsDancing())
			Game3dObject->SetCurrentCycleTime(0);
	}
}

bool32_t Living::IsDancing()
{
	return dance_group.Get() != NULL;
}

bool32_t Living::IsBeingUsedInTheDanceEditor()
{
	return IsDancing() && dance_group.Get() != NULL && dynamic_cast<DanceEditState*>(dance_group->behaviour) != NULL;
}

LivingAction::LivingAction()
{
	states[LIVING_ACTION_INDEX_TOP] = VILLAGER_STATE_INVALID_STATE;
	states[LIVING_ACTION_INDEX_FINAL] = VILLAGER_STATE_INVALID_STATE;
	states[LIVING_ACTION_INDEX_PREVIOUS] = VILLAGER_STATE_INVALID_STATE;
	FootballSubState = 0;
	TurnsSinceStateChange = 0;
}

void LivingAction::SetState(unsigned long index, uint8_t state)
{
	states[index] = state;
	if (index == LIVING_ACTION_INDEX_TOP)
	{
		TurnsSinceStateChange = 0;
	}
}

bool32_t Living::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	StorePreviousState();
	SetTopState(VILLAGER_STATE_IN_HAND);
	return true;
}

bool32_t Living::ExitReaction(uint8_t state)
{
	circle_hug_info.Reset(this);
	if (reaction.Get() != NULL)
		StopReacting();
	return true;
}

bool32_t Living::MoveOnStructure()
{
	int     result = MoveToPos();
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
	if (StructureMovingOn != NULL && StructureMovingOn->IsAvailable())
	{
		if (StructureMovingOn->GetObjectCollide()->SetAltitude(&point))
		{
			Pos.SetAltitude(point.y - LH3DIsland::GetAltitude(Pos));
			Flags |= GAME_THING_WITH_POS_FLAG_ON_STRUCTURE;
			return result;
		}
	}
	else
	{
		StructureMovingOn = NULL;
	}
	Flags &= ~GAME_THING_WITH_POS_FLAG_ON_STRUCTURE;
	return result;
}

bool32_t Living::MoveInFlock()
{
	MapCoords pos;
	pos.Clear();
	if (flock.Get() == NULL || PosWithinDomain(Pos, LIVING_DOMAIN_FULL_RADIUS_SCALE))
		return true;
	if (IAmFlockLeader())
	{
		pos = CalcRandomPos(*GetDomainCentrePos(), LIVING_RANDOM_POS_MIN_DISTANCE, GetDomainRadius());
		SetupMoveToPos(pos, VILLAGER_STATE_MOVE_IN_FLOCK);
		return LIVING_SET_STATE_REDIRECTED;
	}
	float distance = GUtils::GetDistanceInMetres(flock->GetFlockPos(), &Pos);
	if (GetFlockDistance() < distance)
	{
		pos = CalcRandomPos(*flock->GetFlockPos(), LIVING_RANDOM_POS_MIN_DISTANCE, GetFlockDistance());
		bool32_t flockPosInDomain = PosWithinDomain(*flock->GetFlockPos(), LIVING_DOMAIN_FULL_RADIUS_SCALE);
		if (PosWithinDomain(pos, LIVING_DOMAIN_FULL_RADIUS_SCALE) || !flockPosInDomain)
		{
			SetupMoveToPos(pos, VILLAGER_STATE_MOVE_IN_FLOCK);
			return LIVING_SET_STATE_REDIRECTED;
		}
	}
	return false;
}

MapCoords* Living::GetFlockPos()
{
	if (flock.Get() == NULL)
		return NULL;
	return flock->GetFlockPos();
}

MapCoords* Living::GetDomainCentrePos()
{
	if (flock.Get() == NULL)
		return NULL;
	return flock->GetDomainCentrePos();
}

bool32_t Living::IAmFlockLeader()
{
	if (flock.Get() == NULL)
		return false;
	return this == flock->GetLeader();
}

uint16_t Living::GetDomainRadius()
{
	if (flock.Get() == NULL)
		return 0;
	return flock->GetDomainRadius();
}

uint16_t Living::GetFlockDistance()
{
	if (flock.Get() == NULL)
		return 0;
	return flock->GetFlockDistance();
}

bool32_t Living::RemoveFromFlock()
{
	if (flock.Get() != NULL && flock->RemoveLivingFromFlock(this, true))
		return true;
	return false;
}

bool32_t Living::PosWithinDomain(const MapCoords& coords, float radius_scale)
{
	if (flock.Get() == NULL)
		return false;
	float distance = GUtils::GetDistanceInMetres(GetDomainCentrePos(), &coords);
	if (GetDomainRadius() * radius_scale < distance)
		return false;
	return true;
}

MapCoords Living::CalcRandomPos(const MapCoords& centre, float min_distance, float max_distance)
{
	MapCoords pos;
	float     range = max_distance - min_distance;
	for (uint16_t attempt = 0; attempt < LIVING_RANDOM_POS_ATTEMPTS; attempt++)
	{
		float angle = GAME_FLOAT_RAND(1161, TWO_PI);
		float distance = GAME_FLOAT_RAND(1162, range) + min_distance;
		pos = centre;
		pos.SetMetersX(cos(angle) * distance + pos.MetersX());
		pos.SetMetersZ(sin(angle) * distance + pos.MetersZ());
		int  count = LIVING_RANDOM_POS_SPIRAL_COUNT;
		long spiralX = 1;
		long spiralZ = 1;
		while (count != 0)
		{
			if (pos.InBounds() && !pos.Collide(GetCollideMask()) && IsPosValidForTurnAngle(pos) &&
			    IsPosValidForMapCellExistance(pos))
			{
				return pos;
			}
			count--;
			pos += *GUtils::Spiral(spiralX, spiralZ);
		}
	}
	if (IsPosValidForTurnAngle(centre))
		return MapCoords(&centre);
	pos = Pos + GUtils::GetPosFromAngle(GetGameAngle(), LIVING_RANDOM_POS_FALLBACK_DISTANCE);
	IsPosValidForTurnAngle(pos);
	return pos;
}

void Living::DebugShowTime(unsigned long time, uint8_t current, uint8_t destination) {}

void Living::SetAge(unsigned long age)
{
	BirthTurn = GGame::g_game->GetGameTurn() - age * GameInfo.TimeScale;
}

void Living::GetBoundingSphere(LHPoint& centre, float& radius)
{
	float halfHeight = GetHeight() * 0.5f;
	float halfWidth = Get2DRadius() * 0.5f;
	radius = sqrt(halfHeight * halfHeight + halfWidth * halfWidth);
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, centre);
	centre.y += halfHeight;
}

bool32_t Living::HasSunk()
{
	if (!IsAvailable())
		return false;
	if (GetInterfaceStatusWhoLastDroppedMe() != NULL)
	{
		GInterfaceStatus* status = GetInterfaceStatusWhoLastDroppedMe();
		status->GetPlayer()->ConsiderMakingCreatureMimicPlayer(
			GetInterfaceStatusWhoLastDroppedMe(), DETECTED_PLAYER_ACTION_THROW_IN_THE_SEA, this, MAGIC_TYPE_NONE);
	}
	SetDying();
	SetTopState(VILLAGER_STATE_DEAD);
	ToBeDeleted(false);
	return true;
}

void Living::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	if (transferred_damage)
	{
		if (!(Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS))
		{
			LHPoint angularVelocity(1.0f, 0.0f, 1.0f);
			LHPoint velocity(0.0f, LIVING_IMPACT_LAUNCH_SPEED, 0.0f);
			InitialisePhysics(velocity, angularVelocity, NULL, true, NULL);
		}
		return;
	}
	float impact = physics_object->ImpactDamage / (physics_object->Physics.Mass * OBJECT_GRAVITY);
	if (impact > LIVING_IMPACT_DAMAGE_THRESHOLD)
	{
		float        damage = (impact - LIVING_IMPACT_DAMAGE_THRESHOLD) * LIVING_IMPACT_DAMAGE_SCALE;
		EffectValues values(EFFECT_INFO_CRUSH, physics_object->GetGameObjectWhoHitMe(), physics_object->GetPlayer());
		values.numbers *= damage;
		if (IsEffectReceiver(&values))
			ApplyEffect(values, 0);
	}
}

bool32_t Living::CanBecomeAPhysicsObject()
{
	return true;
}

bool32_t Living::ExitInHand(uint8_t state)
{
	return state == VILLAGER_STATE_FLYING || state == VILLAGER_STATE_LANDED || IsDeathState(state) ||
	       state == VILLAGER_STATE_DROWNING;
}

bool32_t Living::ExitInFlying(uint8_t state)
{
	return state == VILLAGER_STATE_IN_HAND || state == VILLAGER_STATE_LANDED || IsDeathState(state) ||
	       state == VILLAGER_STATE_DROWNING;
}

bool32_t Living::ExitInLanded(uint8_t state)
{
	return true;
}

uint32_t Living::ValidToApplyThisToObject(GInterfaceStatus* status, Object* object)
{
	return dynamic_cast<WorshipTotem*>(object) != NULL;
}

uint32_t Living::ApplyThisToObject(GInterfaceStatus* status, Object* object, GestureSystemPacketData* packet)
{
	WorshipTotem* totem = dynamic_cast<WorshipTotem*>(object);
	if (totem != NULL)
	{
		float        sacrifice = GetSacrificeValue();
		WorshipSite* site = totem->Site.Get();
		sacrifice = (sacrifice * GetLife());
		status->GetPlayer();
		site->AddToChantStore(sacrifice);
		site->TotalSacrificeValue += sacrifice;
		SetLife(0.0f);
		if (status != NULL)
		{
			LHPoint              pos = status->GetHandPos();
			LH_SamplePlayOptions options;
			options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
			options.SampleNumber = LH_SAMPLE_G_SACRIFICE_01;
			options.AttachedObject = this;
			options.Positional = true;
			options.XPos = pos.x;
			options.YPos = pos.y;
			options.ZPos = pos.z;
			options.Follow = false;
			GGlobal::Global.audio->PlaySoundEffect(&options);
		}
		if (status == GGame::g_game->MyInterfaceStatus())
		{
			ValueSpinner* spinner = NEW(1357) ValueSpinner;
			char          text[0x10];
			sprintf(text, "%3.0f", sacrifice);
			LHPoint point;
			GLandscape::ConvertMapCoordToLandscapePoint(GGame::g_game->MyInterface()->GetHandRenderCollidePos(), point);
			spinner->Init(point, CHAR2WCHAR(text), LH3DColor(0xff, 0, 0, 0xff));
		}
		ToBeDeleted(false);
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	return GAME_RETURNS_NONE;
}

bool32_t Living::EnterInScript(uint8_t current, uint8_t destination)
{
#ifdef VERSION_BW1WCI
	if (IsStateEntryFunctionSameAs(current, destination) || data_for_script_remind == NULL ||
	    data_for_script_remind->OverrideState != destination)
#else
	Villager* villager = dynamic_cast<Villager*>(this);
	if (villager == NULL || villager->IsStateEntryFunctionSameAs(current, destination) ||
	    data_for_script_remind == NULL || data_for_script_remind->OverrideState != destination)
#endif
		return true;
	data_for_script_remind->OverrideState = VILLAGER_STATE_INVALID_STATE;
	data_for_script_remind->RememberMe(this);
	if (data_path == NULL)
	{
		SetupMoveToPos(goal, destination);
		return LIVING_SET_STATE_REDIRECTED;
	}
	LHPoint position;
	LHPoint focus;
	if (data_path->Reverse)
	{
		data_path->scripted_camera->GetPositionAndFocus((int)data_path->Frame, &focus, &position);
	}
	else
	{
		data_path->scripted_camera->GetPositionAndFocus(
			(int)(data_path->scripted_camera->GetDuration() - data_path->Frame), &focus, &position);
	}
	MapCoords coords;
	GLandscape::ConvertLandscapePointToMapCoord(position, coords);
	SetupMoveToPos(coords, VILLAGER_STATE_SCRIPT_GO_AND_MOVE_ALONG_PATH);
	return LIVING_SET_STATE_REDIRECTED;
}

bool32_t Living::StateInScript()
{
	if (data_for_script_remind == NULL)
		data_for_script_remind = DataForScriptRemind::Create();
	return true;
}

bool32_t Living::ExitInScript(uint8_t state)
{
	circle_hug_info.Reset(this);
	IsDancing();
	if (IsScriptState(state))
	{
#ifdef VERSION_BW1WCI
		if (data_for_script_remind != NULL)
		{
			data_for_script_remind->KeepThatInMind(this);
			data_for_script_remind->OverrideState = VILLAGER_STATE_INVALID_STATE;
		}
#endif
		return true;
	}
	if (data_for_script_remind != NULL || (data_for_script_remind = DataForScriptRemind::Create()) != NULL)
	{
		data_for_script_remind->OverrideState = GetFinalState();
		data_for_script_remind->KeepThatInMind(this);
	}
	return ExitNoChangeState(state);
}

bool32_t Living::EnterDanceInScript(uint8_t current, uint8_t destination)
{
	Villager* villager = dynamic_cast<Villager*>(this);
	if (villager == NULL || villager->IsStateEntryFunctionSameAs(current, destination) ||
	    data_for_script_remind == NULL || data_for_script_remind->OverrideState != destination)
		return true;
	data_for_script_remind->OverrideState = VILLAGER_STATE_INVALID_STATE;
	SetupMoveToPos(goal, destination);
	return LIVING_SET_STATE_REDIRECTED;
}

bool32_t Living::StateInDance()
{
	if (dance_group.Get() != NULL)
	{
		PerformDance(dance_group->behaviour->Pos, VILLAGER_STATE_IN_DANCE, dance_group->Action.Kind);
		if (data_for_script_remind == NULL)
			data_for_script_remind = DataForScriptRemind::Create();
	}
	return true;
}

bool32_t Living::ExitDanceInScript(uint8_t state)
{
	if (IsScriptState(state))
		return true;
	if (data_for_script_remind == NULL)
		data_for_script_remind = DataForScriptRemind::Create();
	if (data_for_script_remind != NULL)
	{
		data_for_script_remind->OverrideState = VILLAGER_STATE_IN_DANCE;
		data_for_script_remind->KeepThatInMind(this);
	}
	RemoveFromDance(true);
	IsDancing();
	circle_hug_info.Reset(this);
	return ExitNoChangeState(state);
}

bool32_t Living::CreatureMustAvoid(Creature* creature)
{
	return false;
}

bool32_t Living::SetupMoveOnCloseFootpath(const MapCoords& coords, uint8_t state)
{
	GFootpath* path;
	bool32_t   backwards;
	if (GFootpath::FindPathAsRoute(Pos, coords, &path, backwards))
	{
		SetupMoveOnFootpath(path, backwards, state, NULL);
		return true;
	}
	SetupMoveToPos(coords, state);
	return true;
}

int Living::SetupMoveOnFootpath(GFootpath* path, bool32_t backwards, uint8_t state, GFootpathNode* node)
{
	MobileWallHug::footpath = NULL;
	footpath = path;
	if (footpath_node != NULL)
		footpath_node->followers.Remove(this);
	StatusFootpathBackwards = backwards;
	if (node == NULL)
		node = path->GetNearestPos(Pos, StatusFootpathBackwards);
	footpath_node = node;
	if (footpath_node != NULL)
	{
		footpath_node->followers.Add(this);
		SetupMobileMoveToPos(footpath_node->coords, MOVE_TO_STATES_LINEAR);
		int result = SetCurrentAndDestinationState(VILLAGER_STATE_MOVE_ON_PATH, state);
		if (result == LIVING_SET_STATE_SUCCESS)
			SetAnim(true);
		return result;
	}
	return 0;
}

bool32_t Living::SetupMoveToOnFootpath(GameThingWithPos& destination, const MapCoords& arrive_position, uint8_t state)
{
	if (Pos == destination.GetArrivePos() && !(arrive_position == Pos))
		return SetupMoveToWithHug(arrive_position, state);
	return destination.UseFootpathIfNecessary(this, arrive_position, state);
}

bool32_t Living::EnterMoveToPos(uint8_t current, uint8_t destination)
{
	return true;
}

bool32_t Living::ExitMoveToPos(uint8_t state)
{
	circle_hug_info.Reset(this);
	target = NULL;
	return true;
}

bool32_t Living::ExitBeingEaten(uint8_t state)
{
	return true;
}

bool32_t Living::EnterMoveOnPath(uint8_t current, uint8_t destination)
{
	return true;
}

bool32_t Living::MoveOnFootpath()
{
	int result = MoveTo();
	if (result != MOVE_TO_STATES_REACHED_DESTINATION)
		return result;
	MapCoords    pos;
	FOOTPATH_POS next;
	if (footpath_node == NULL)
	{
		next = footpath->GetNextPos(Pos, footpath_node, pos, StatusFootpathBackwards, LIVING_FOOTPATH_NODE_DISTANCE);
	}
	else
	{
		footpath_node->followers.Remove(this);
		next = footpath->GetNextPos(footpath_node, pos, StatusFootpathBackwards);
	}
	if (footpath_node != NULL && next != FOOTPATH_POS_END)
		footpath_node->followers.Add(this);
	if (next == FOOTPATH_POS_NEXT)
	{
		GFootpathNode* nextNode = footpath_node;
		MapCoords      nextPos;
		if (footpath->GetNextPos(nextNode, nextPos, StatusFootpathBackwards) == FOOTPATH_POS_NEXT)
		{
			pos.AddToWholeX(GAME_RAND(1753, LIVING_FOOTPATH_POS_RANDOM_OFFSET * 2) - LIVING_FOOTPATH_POS_RANDOM_OFFSET);
			pos.AddToWholeZ(GAME_RAND(1754, LIVING_FOOTPATH_POS_RANDOM_OFFSET * 2) - LIVING_FOOTPATH_POS_RANDOM_OFFSET);
		}
		SetupMobileMoveToPos(pos, MOVE_TO_STATES_STEP_THROUGH);
		return true;
	}
	if (MobileWallHug::footpath != NULL)
	{
		footpath = MobileWallHug::footpath;
		StatusFootpathBackwards = footpath->nodes.GetLast()->coords.GetMetresDistanceSq(Pos) <
		                          footpath->nodes.Get()->coords.GetMetresDistanceSq(Pos);
		footpath_node = StatusFootpathBackwards ? footpath->nodes.GetLast() : footpath->nodes.Get();
		if (footpath_node != NULL)
		{
			footpath->GetNextPos(footpath_node, pos, StatusFootpathBackwards);
			footpath_node->followers.Add(this);
			SetupMobileMoveToPos(footpath_node->coords, MOVE_TO_STATES_STEP_THROUGH);
			MobileWallHug::footpath = NULL;
			return true;
		}
	}
	footpath_node = NULL;
	PopFromAgenda();
	return MOVE_TO_STATES_REACHED_DESTINATION;
}

bool32_t Living::ExitMoveOnPath(uint8_t state)
{
	if (footpath_node != NULL)
	{
		footpath_node->followers.Remove(this);
		footpath_node = NULL;
	}
	circle_hug_info.Reset(this);
	return true;
}

bool32_t Living::SetupMoveAlongPath(SCRIPT_PATH path, uint8_t end_state, float start, float end, bool32_t reverse)
{
	if (data_path != NULL)
	{
		data_path->ToBeDeleted(false);
		data_path = NULL;
	}
	data_path = NEW(1866) DataPath;
	data_path->scripted_camera = ScriptedCamera::Create(path);
	data_path->TrackNo = path;
	data_path->EndPercentage = end;
	data_path->Reverse = reverse;
	float metres = GetSpeed() / SpeedUnitsPerMetrePerSecond / GAME_TURNS_PER_SECOND;
	float length = data_path->scripted_camera->FocusRunning->way->Length;
	data_path->FramesPerTurn = data_path->scripted_camera->GetDuration() / (length / metres);
	data_path->LastSpeed = GetSpeed();
	data_path->Frame = data_path->scripted_camera->GetDuration() * start;
	if (SetCurrentAndDestinationState(VILLAGER_STATE_MOVE_ALONG_PATH, end_state) == LIVING_SET_STATE_SUCCESS)
	{
		SetAnim(true);
		return true;
	}
	return false;
}

bool32_t Living::MoveAlongPath()
{
	if (data_path != NULL)
	{
		if (data_path->LastSpeed != GetSpeed())
		{
			data_path->LastSpeed = GetSpeed();
			float metres = GetSpeed() / SpeedUnitsPerMetrePerSecond / GAME_TURNS_PER_SECOND;
			float turns = 0.0f;
			if (metres != 0.0f)
				turns = data_path->scripted_camera->FocusRunning->way->Length / metres;
			data_path->FramesPerTurn = 0.0f;
			if (turns > LIVING_PATH_MIN_TURNS)
				data_path->FramesPerTurn = data_path->scripted_camera->GetDuration() / turns;
			SetAnim(true);
			data_path->LastSpeed = GetSpeed();
		}
		LHPoint position;
		LHPoint focus;
		if (data_path->Reverse)
		{
			data_path->scripted_camera->GetPositionAndFocus((int)data_path->Frame, &focus, &position);
		}
		else
		{
			data_path->scripted_camera->GetPositionAndFocus(
				(int)(data_path->scripted_camera->GetDuration() - data_path->Frame), &focus, &position);
		}
		if (GetWalkPathPercentage() < data_path->EndPercentage)
		{
			data_path->Frame += data_path->FramesPerTurn;
			if (data_path->Frame > data_path->scripted_camera->GetDuration())
				data_path->Frame = data_path->scripted_camera->GetDuration();
			LHPoint current;
			GLandscape::ConvertAbsoluteMapCoordToLandscapePoint(coords, current);
			if (current.GetDistance2DSq(position) > LIVING_PATH_MIN_STEP_DISTANCE_SQ)
				SetYAngle(LH3DMath::GetYAngle(&current, &position));
			MapCoords destination;
			GLandscape::ConvertLandscapePointToMapCoord(position, destination);
			MoveMapObject(destination);
			return true;
		}
		PopFromAgenda();
	}
	return true;
}

bool32_t Living::IsAtLeastAt(float fraction)
{
	if (data_path == NULL)
		return true;
	return GetWalkPathPercentage() >= fraction;
}

float Living::GetWalkPathPercentage()
{
	return data_path->Frame / data_path->scripted_camera->GetDuration();
}

#ifdef VERSION_BW1WCI
bool32_t Living::IsScriptAnimationComplete()
{
	uint8_t state = GetTopState();
	if (state == VILLAGER_STATE_WAIT_FOR_ANIMATION)
		return false;
	if ((IsVillager(NULL) && state == VILLAGER_STATE_SCRIPT_PLAY_ANIM) ||
	    (IsAnimal() && state == ANIMAL_STATE_SCRIPT_PLAY_ANIM))
		return GetScriptULData2() == 0;
	return true;
}

bool32_t Living::ScriptPlayAnim()
{
	if (GetScriptULData2() > 0)
	{
		SetScriptULData2(GetScriptULData2() - 1);
		LH3DAnim* anim = Game3dObject->GetCurrentAnim();
		if (anim != NULL && !anim->IsCyclic() && action.TurnsSinceStateChange > 0)
			Game3dObject->SetCurrentCycleTime(0);
		if (GetScriptULData2() > 0)
		{
			if (IsVillager(NULL))
				PlayAnimThenSetState(VILLAGER_STATE_SCRIPT_PLAY_ANIM, 1);
			else
				PlayAnimThenSetState(ANIMAL_STATE_SCRIPT_PLAY_ANIM, 1);
		}
		else
		{
			PlayAnimThenSetState(VILLAGER_STATE_IN_SCRIPT, 1);
		}
		if (data_for_script_remind == NULL)
			data_for_script_remind = DataForScriptRemind::Create();
	}
	return true;
}
#endif

bool32_t Living::IsAtMovePathDestination()
{
	return IsAtLeastAt(data_path->EndPercentage);
}

bool32_t Living::CanBeHealedByHealSpell()
{
	return !IsDead();
}

uint32_t Living::RemoveFromGame()
{
	if (reaction.Get() != NULL)
		StopReacting();
	if (GGame::g_game->GameLists.LivingList.Find(this) != NULL)
		GGame::g_game->GameLists.LivingList.Remove(this);
	return true;
}

void Living::SetFlock(Flock* new_flock)
{
	if (flock.Get() != NULL)
		flock->RemoveLivingFromFlock(this, true);
	flock = new_flock;
}

bool32_t Living::Save(GameOSFile& file)
{
	if (MobileWallHug::Save(file))
	{
		file.WritePtr(footpath);
		file.WritePtr(footpath_node);
		file.WriteIt(action);
		file.WritePtr(reaction.Get());
		file.WriteIt(Strength);
		file.WriteIt(BirthTurn);
		file.WriteIt(field_0xa8);
		file.WritePtr(data_path);
		file.WritePtr(data_for_script_remind);
		file.WriteIt(status);
		file.WritePtr(flock.Get());
		file.WritePtr(ReactionObject.Get());
		file.WritePtr(footpath);
		file.WriteIt(PromenadeState);
		file.WriteIt(SpecularColor);
		file.WriteIt(FlockRank);
		file.WritePtr(dance_group.Get());
		file.WriteIt(DanceIndex);
		uint32_t count = reaction_done_when.GetSize();
		file.WriteIt(count);
		for (LHLinkedNode<ReactionDoneWhen*>* node = reaction_done_when.Head.Get(); node != NULL;
		     node = node->next.Get())
		{
			file.WriteIt(node->payload->ReactionType);
			file.WriteIt(node->payload->GameTurn);
		}
		return true;
	}
	return false;
}

bool32_t Living::Load(GameOSFile& file)
{
	if (MobileWallHug::Load(file))
	{
		file.ReadPtr((GameThing**)&footpath);
		file.ReadPtr((GameThing**)&footpath_node);
		file.ReadIt(action);
		file.ReadPtr((GameThing**)&reaction);
		file.ReadIt(Strength);
		file.ReadIt(BirthTurn);
		file.ReadIt(field_0xa8);
		file.ReadPtr((GameThing**)&data_path);
		file.ReadPtr((GameThing**)&data_for_script_remind);
		file.ReadIt(status);
		file.ReadPtr((GameThing**)&flock);
		file.ReadPtr((GameThing**)&ReactionObject);
		file.ReadPtr((GameThing**)&footpath);
		file.ReadIt(PromenadeState);
		file.ReadIt(SpecularColor);
		file.ReadIt(FlockRank);
		file.ReadPtr((GameThing**)&dance_group);
		file.ReadIt(DanceIndex);
		uint32_t count;
		file.ReadIt(count);
		for (uint32_t i = 0; i < count; i++)
		{
			ReactionDoneWhen* done = NEW(2089) ReactionDoneWhen;
			file.ReadIt(done->ReactionType);
			file.ReadIt(done->GameTurn);
			reaction_done_when.Add(done);
		}
		return true;
	}
	return false;
}

#ifndef VERSION_BW1W100
void Living::ResolveLoad()
{
	Object::ResolveLoad();
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}
#endif

bool32_t DataPath::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(TrackNo);
		file.WriteIt(EndPercentage);
		file.WriteIt(Reverse);
		file.WriteIt(Frame);
		file.WriteIt(FramesPerTurn);
		file.WriteIt(LastSpeed);
		return true;
	}
	return false;
}

bool32_t DataPath::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(TrackNo);
		file.ReadIt(EndPercentage);
		file.ReadIt(Reverse);
		file.ReadIt(Frame);
		file.ReadIt(FramesPerTurn);
		file.ReadIt(LastSpeed);
		return true;
	}
	return false;
}

DataPath::DataPath()
{
	scripted_camera = NULL;
	TrackNo = 0;
	EndPercentage = 0.0f;
	Reverse = false;
	LastSpeed = 0.0f;
	FramesPerTurn = 0.0f;
	Frame = 0.0f;
}

DataPath::~DataPath()
{
	if (scripted_camera != NULL)
	{
		scripted_camera->Release();
		scripted_camera = NULL;
	}
}

void DataPath::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	scripted_camera = ScriptedCamera::Create(TrackNo);
}

void DataPath::ResolveLoad()
{
	CallVirtualFunctionsForCreation(*(const MapCoords*)NULL);
}

DataForScriptRemind::DataForScriptRemind()
{
	field_0x24 = 0;
	ScriptWanderRadius = 0.0f;
	ScriptULData1 = 0;
	ScriptULData2 = 0;
	OverrideAnim = ANM_NO_ANIM_SET;
}

DataForScriptRemind* DataForScriptRemind::Create()
{
	if (GGame::g_game->GameFlags & GAME_FLAG_CLEARING_MAP)
		return NULL;
	return NEW(2223) DataForScriptRemind;
}

void DataForScriptRemind::CallVirtualFunctionsForCreation(const MapCoords& coords) {}

void DataForScriptRemind::KeepThatInMind(Living* living)
{
	Target = living->GetDestObject();
	Goal = *living->GetDestPos();
	Villager* villager = dynamic_cast<Villager*>(living);
	if (villager != NULL)
	{
		ScriptDestinationPos = villager->GetScriptDestinationPos();
		ScriptWanderRadius = villager->GetScriptWanderRadius();
		ScriptULData1 = villager->GetScriptULData1();
		ScriptULData2 = villager->GetScriptULData2();
		if (MapCoords() == Goal && OverrideState != VILLAGER_STATE_SCRIPT_PLAY_ANIM)
			Goal = villager->Pos;
	}
}

void DataForScriptRemind::RememberMe(Living* living)
{
	living->target = Target;
	living->goal = Goal;
	Villager* villager = dynamic_cast<Villager*>(living);
	if (villager != NULL)
	{
		villager->SetScriptDestinationPos(ScriptDestinationPos);
		villager->SetScriptWanderRadius(ScriptWanderRadius);
		villager->SetScriptULData1(ScriptULData1);
		villager->SetScriptULData2(ScriptULData2);
	}
}

IMMERSION_EFFECT_TYPE Living::GetInHandImmersionTexture()
{
	return IMMERSION_EFFECT_TYPE_ANIMATING_IN_HAND;
}

#ifndef VERSION_BW1W100
bool32_t Living::IsMovingForAnimation()
{
	return IsMoving();
}
#endif

bool32_t DataForScriptRemind::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WritePtr(Target.Get());
		file.WriteIt(Goal);
		file.WriteIt(field_0x24);
		file.WriteIt(ScriptDestinationPos);
		file.WriteIt(ScriptWanderRadius);
		file.WriteIt(ScriptULData1);
		file.WriteIt(ScriptULData2);
		file.WriteIt(OverrideAnim);
		file.WriteIt(OverrideState);
		file.WritePtr(field_0x40.Get());
		return true;
	}
	return false;
}

bool32_t DataForScriptRemind::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadPtr((GameThing**)&Target);
		file.ReadIt(Goal);
		file.ReadIt(field_0x24);
		file.ReadIt(ScriptDestinationPos);
		file.ReadIt(ScriptWanderRadius);
		file.ReadIt(ScriptULData1);
		file.ReadIt(ScriptULData2);
		file.ReadIt(OverrideAnim);
		file.ReadIt(OverrideState);
		file.ReadPtr((GameThing**)&field_0x40);
		return true;
	}
	return false;
}

void DataForScriptRemind::ResolveLoad() {}
