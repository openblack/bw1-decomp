#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "Living.h"

#include "ColourConstants.h" /* For White */
#include <Lionhead/LH3DLib/development/RPHolder.h>
#include "DataPath.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Game3DObject.h"
#include "Interface.h"
#include "ScriptedCamera.h"
#include "Game.h"
#include "GameInfo.h"
#include "Creature3D.h"
#include "FootpathNode.h"
#include "WorshipTotem.h"
#include "Global.h"
#include "PhysicsObject.h"

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) < 2223 ? (line) : (line) + 58)
#endif

const uint32_t NumTurnsToDieOver = 600;
const int16_t  NumTurnsDowned = 300;

uint32_t LivingAction::StateDebugCount;
uint8_t  LivingAction::DebugStates[1000];
uint32_t LivingAction::StateCheckSum;
uint32_t LivingAction::PosCheckSum;
uint32_t LivingAction::DestPosCheckSum;
uint32_t LivingAction::DataCheckSum;
uint32_t LivingAction::ReactionCheckSum;

uint32_t DataForScriptRemind::GetSaveType()
{
	return GAME_THING_TYPE_DATA_FOR_SCRIPT_REMIND;
}

char* DataForScriptRemind::GetDebugText()
{
	return "DataForScriptRemind:";
}

DataForScriptRemind* DataForScriptRemind::Create()
{
	if (GGame::g_game->GameFlags & GAME_FLAG_CLEARING_MAP)
		return NULL;
	return NEW(2223) DataForScriptRemind;
}

uint32_t DataPath::GetSaveType()
{
	return GAME_THING_TYPE_DATA_PATH;
}

char* DataPath::GetDebugText()
{
	return "DataPath:";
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
		file.ReadIt(field_0x2c);
		return true;
	}
	return false;
}

bool32_t DataPath::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(TrackNo);
		file.WriteIt(EndPercentage);
		file.WriteIt(Reverse);
		file.WriteIt(Frame);
		file.WriteIt(FramesPerTurn);
		file.WriteIt(field_0x2c);
		return true;
	}
	return false;
}

DataPath::~DataPath()
{
	if (scripted_camera != NULL)
	{
		scripted_camera->Release();
		scripted_camera = NULL;
	}
}

bool32_t Living::CanBecomeAPhysicsObject()
{
	return true;
}

bool32_t Living::InvalidState()
{
	return false;
}

bool32_t Living::Flying()
{
	return true;
}

bool32_t Living::InHand()
{
	return true;
}

void Living::Birthday() {}

bool32_t Living::ExitInLanded(uint8_t state)
{
	return true;
}

bool32_t Living::CreatureMustAvoid(Creature* param_1)
{
	return false;
}

uint32_t Living::EnterMoveToPos(VILLAGER_STATES param_1, VILLAGER_STATES param_2)
{
	return 1;
}

bool32_t Living::ExitBeingEaten(uint8_t state)
{
	return true;
}

bool32_t Living::EnterMoveOnPath(uint8_t current, uint8_t destination)
{
	return true;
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

void Living::ResolveLoad()
{
	Object::ResolveLoad();
}
#endif

int Living::MoveToPos()
{
	if (GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE)
	{
		return 0;
	}
	int result = MoveTo();
	if (result == MOVE_TO_STATES_REACHED_DESTINATION)
	{
		SetTopStateToFinal();
	}
	return result;
}

bool32_t Living::WaitForCounter()
{
	if (--TurnsUntilNextStateChange <= 0)
	{
		SetTopStateToFinal();
	}
	return true;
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

bool32_t Living::Downed()
{
	PlayAnimThenSetState(VILLAGER_STATE_BEING_EATEN, 1);
	TurnsUntilNextStateChange = NumTurnsDowned;
	return true;
}

bool32_t Living::ExitMoveToPos(uint8_t state)
{
	circle_hug_info.Reset(this);
	target = NULL;
	return true;
}

LivingAction::LivingAction()
{
	states[LIVING_ACTION_INDEX_TOP] = 0;
	states[LIVING_ACTION_INDEX_FINAL] = 0;
	states[LIVING_ACTION_INDEX_PREVIOUS] = 0;
	FootballSubState = 0;
	TurnsSinceStateChange = 0;
}

void LivingAction::SetState(uint32_t index, uint8_t state)
{
	states[index] = state;
	if (index == LIVING_ACTION_INDEX_TOP)
	{
		TurnsSinceStateChange = 0;
	}
}

void Living::SetToZero()
{
	StructureMovingOn = NULL;
	FlockRank = 0;
	field_0x9c = 0;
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
	field_0xc4 = 0;
}

bool32_t Living::IsDancing()
{
	return dance_group.Get() != NULL;
}

bool32_t Living::CanBeHealedByHealSpell()
{
	return !IsDead();
}

bool32_t Living::IsDeathState(uint32_t state) const
{
	return state >= VILLAGER_STATE_SET_DYING && state <= VILLAGER_STATE_DOWNED;
}

uint32_t Living::GetAge()
{
	return (GGame::g_game->data.GameTurn - BirthTurn) / GGameInfo::Info.TimeScale;
}

void Living::SetAge(uint32_t age)
{
	BirthTurn = GGame::g_game->data.GameTurn - age * GGameInfo::Info.TimeScale;
}

void Living::SetTopStateToFinal()
{
	SetTopState(action.states[LIVING_ACTION_INDEX_FINAL]);
}

bool32_t Living::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	StorePreviousState();
	SetTopState(VILLAGER_STATE_IN_HAND);
	return true;
}

bool32_t Living::StateInScript()
{
	if (data_for_script_remind == NULL)
		data_for_script_remind = DataForScriptRemind::Create();
	return true;
}

Reaction* Living::GetReaction()
{
	return dynamic_cast<Reaction*>(reaction.Get());
}

uint32_t Living::ValidToApplyThisToObject(GInterfaceStatus* status, Object* object)
{
	return dynamic_cast<WorshipTotem*>(object) != NULL;
}

void Living::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::CallVirtualFunctionsForCreation(coords);
	SetAnim(1);
}

bool32_t Living::WaitForAnimation()
{
	if (IsReadyForNewAnimation(1))
	{
		SetTopStateToFinal();
		return false;
	}
	return true;
}

bool32_t Living::MoveToPos3D()
{
	int result = MoveTo3D();
	if (result == MOVE_TO_STATES_REACHED_DESTINATION)
		SetTopStateToFinal();
	return result;
}

void Living::GetFinalDestPos(MapCoords* out)
{
	if (footpath != NULL && footpath_node != NULL &&
	    footpath->GetEndNonHiddenNode(*out, (status & LIVING_STATUS_FOOTPATH_BACKWARDS) != 0) != NULL)
		return;
	*out = *GetDestPos();
}

bool32_t Living::SimpleMoveTo()
{
	if (Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE)
		return false;
	int result = MobileWallHug::SimpleMoveTo();
	if (result == MOVE_TO_STATES_REACHED_DESTINATION)
		SetTopStateToFinal();
	return result;
}

void Living::SpinAround()
{
	SetGameAngle((GameAngle + GAME_ANGLE_FULL_TURN / 16) & GAME_ANGLE_MASK);
}

void Living::SetDowned()
{
	status |= LIVING_STATUS_DOWNED;
	SetLife(0.05f);
	SetTopState(VILLAGER_STATE_DOWNED);
}

bool32_t Living::LookAtObject(GameThingWithPos* object, unsigned long speed)
{
	if (object == NULL)
		return true;
	return LookAtPos(object->Pos, speed);
}

void Living::PlayAnimThenSetState(uint8_t state, unsigned long flags)
{
	if (CallExitStateFunction(state))
		CallEntryStateFunction(VILLAGER_STATE_WAIT_FOR_ANIMATION, state);
}

void Living::SetFlock(Flock* new_flock)
{
	if (flock.Get() != NULL)
		flock->RemoveLivingFromFlock(this, true);
	flock = new_flock;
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

bool32_t Living::ExitReaction(uint8_t state)
{
	circle_hug_info.Reset(this);
	if (reaction.Get() != NULL)
		StopReacting();
	return true;
}

float Living::GetWalkPathPercentage()
{
	return data_path->Frame / (float)data_path->scripted_camera->PositionRunning->way->NumFrames;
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

void Living::SetAnim(int anim, int flags)
{
	if (anim < 0)
		return;
	LH3DAnim* packed = LH3DAnim::GetPackedAnim(anim);
	if (packed != Game3dObject->GetCurrentAnim())
	{
		Game3dObject->SetCurrentAnim(packed);
		if (flags && !IsDancing())
			Game3dObject->SetCurrentCycleTime(0);
	}
}

float Living::CalculateDesireChangeByDistance(Object* object, float max_distance)
{
	return CalculateDesireChangeByDistance(object->Pos, max_distance);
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

bool32_t Living::MoveByTeleport(const MapCoords& coords)
{
	SoundTag::Create(Pos, LH_SAMPLE_G_SPELLTELEPORTENERGISEGO, false, 2, 0, false, true, AUDIO_SFX_BANK_TYPE_IN_GAME,
	                 0);
	SoundTag::Create(coords, LH_SAMPLE_G_SPELLTELEPORTENERGISEARRIVE, false, 2, 0, false, true,
	                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
	return MoveMapObject(coords);
}

void Living::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	if (transferred_damage)
	{
		if (!(Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS))
		{
			LHPoint angular_velocity(1.0f, 0.0f, 1.0f);
			LHPoint velocity(0.0f, 30.0f, 0.0f);
			InitialisePhysics(velocity, angular_velocity, NULL, true, NULL);
		}
		return;
	}
	float impact = physics_object->ImpactDamage / (physics_object->Physics.Mass * OBJECT_GRAVITY);
	if (impact > 2.0f)
	{
		float        damage = (impact - 2.0f) * 0.03f;
		EffectValues values(EFFECT_INFO_CRUSH, physics_object->GetGameObjectWhoHitMe(), physics_object->GetPlayer());
		values.numbers *= damage;
		if (IsEffectReceiver(&values))
			ApplyEffect(values, 0);
	}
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

bool32_t Living::EnterDanceInScript(uint8_t current, uint8_t destination)
{
	Villager* villager = dynamic_cast<Villager*>(this);
	if (villager == NULL || villager->IsStateEntryFunctionSameAs(current, destination) ||
	    data_for_script_remind == NULL || data_for_script_remind->OverrideState != destination)
		return true;
	data_for_script_remind->OverrideState = 0;
	SetupMoveToPos(goal, destination);
	return LIVING_SET_STATE_REDIRECTED;
}

bool32_t Living::MoveInFlock()
{
	MapCoords pos;
	pos.Clear();
	if (flock.Get() == NULL || PosWithinDomain(Pos, LIVING_DOMAIN_FULL_RADIUS_SCALE))
		return true;
	if (IAmFlockLeader())
	{
		pos = CalcRandomPos(*GetDomainCentrePos(), LIVING_RANDOM_POS_MIN_DISTANCE, (float)GetDomainRadius());
		SetupMoveToPos(pos, VILLAGER_STATE_MOVE_IN_FLOCK);
		return LIVING_SET_STATE_REDIRECTED;
	}
	float distance = GUtils::GetDistanceInMetres(flock->GetFlockPos(), &Pos);
	if ((float)GetFlockDistance() < distance)
	{
		pos = CalcRandomPos(*flock->GetFlockPos(), LIVING_RANDOM_POS_MIN_DISTANCE, (float)GetFlockDistance());
		bool32_t flockPosInDomain = PosWithinDomain(*flock->GetFlockPos(), LIVING_DOMAIN_FULL_RADIUS_SCALE);
		if (PosWithinDomain(pos, LIVING_DOMAIN_FULL_RADIUS_SCALE) || !flockPosInDomain)
		{
			SetupMoveToPos(pos, VILLAGER_STATE_MOVE_IN_FLOCK);
			return LIVING_SET_STATE_REDIRECTED;
		}
	}
	return false;
}
