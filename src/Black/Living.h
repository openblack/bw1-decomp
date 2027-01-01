#ifndef BW1_DECOMP_LIVING_INCLUDED_H
#define BW1_DECOMP_LIVING_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <limits.h> /* For CHAR_BIT */
#include <stdint.h> /* For int32_t, uint16_t, uint32_t, uint8_t */

#include <chlasm/AllMeshes.h>                       /* For enum ANIM_LIST */
#include <chlasm/CameraPosEnum.h>                   /* For enum SCRIPT_PATH */
#include <chlasm/Enum.h>                            /* For enum IMMERSION_EFFECT_TYPE, enum REACTION */
#include <chlasm/GStates.h>                         /* For enum VILLAGER_STATES */
#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <re_common.h>                              /* For bool32_t */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>     /* For class LHLinkedNode */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>       /* For struct LHListNode */

#include "GameThing.h"        /* For struct GameThing */
#include "GameThingWithPos.h" /* For struct GameThingWithPos */
#include "LHPTR.h"            /* For class LHPTR */
#include "LivingAction.h"     /* For enum LIVING_ACTION_INDEX, struct LivingAction */
#include "MobileWallHug.h"    /* For struct MobileWallHug */
#include "Object.h"           /* For struct Object */

// Forward Declares

class Base;
class Creature;
class DanceGroup;
class DataPath;
class Flock;
class GFootpath;
class GFootpathNode;
class GInterfaceStatus;
class GLivingInfo;
class GPlayer;
class GameOSFile;
struct GestureSystemPacketData;
struct JustMapXZ;
struct LHPoint;
struct MapCoords;
class PhysicsObject;
class Reaction;
struct ReactionDoneWhen;
struct ReactionFunction;

#define LIVING_MAP_CELL_SUBCELLS 20

struct LivingMapCell
{
	uint8_t Occupied[LIVING_MAP_CELL_SUBCELLS][LIVING_MAP_CELL_SUBCELLS / CHAR_BIT];

	// Constructors

	// BW1W120 00767fe0 BW1M119 0159ca00
	LivingMapCell(JustMapXZ& cell);

	// Non-virtual methods

	// BW1W120 007680d0 BW1M119 0159c740
	bool32_t FindFreePosition(JustMapXZ& cell, const MapCoords& target, MapCoords* position);
};
static_assert(sizeof(LivingMapCell) == 0x28, "Data type is of wrong size");

class DataForScriptRemind : public GameThing
{
public:
	LHPTR<Object>  Target;
	MapCoords      Goal;
	uint32_t       field_0x24;
	JustWholeMapXZ ScriptDestinationPos;
	float          ScriptWanderRadius;
	uint32_t       ScriptULData1;
	uint32_t       ScriptULData2;
	int            OverrideAnim;
	LHPTR<Object>  field_0x40;
	uint32_t       OverrideState;

	// Override methods

	// BW1W120 005ef150 BW1M119 01384550
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_DATA_FOR_SCRIPT_REMIND; }
	// BW1W120 005ef160 BW1M119 01384590
	virtual char* GetDebugText() { return "DataForScriptRemind:"; }
	// BW1W120 005ef570 BW1M119 01384620
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 005ef360 BW1M119 01384910
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 005ef1c0 BW1M119 01384f60
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 005ef770 BW1M119 013845e0
	virtual void ResolveLoad();

	// Static methods

	// BW1W120 005ef190 BW1M119 01384fc0
	static DataForScriptRemind* Create();

	// Constructors

	// BW1W120 005ef110 BW1M119 013850d0
	DataForScriptRemind();

	// Non-virtual methods

	// BW1W120 005ef1d0 BW1M119 01384e10
	void KeepThatInMind(Living* living);
	// BW1W120 005ef2a0 BW1M119 01384d30
	void RememberMe(Living* living);
};

enum LIVING_SET_STATE_RESULT
{
	LIVING_SET_STATE_SUCCESS = 0x1,
	LIVING_SET_STATE_EXIT_REFUSED = 0x2e,
	LIVING_SET_STATE_ENTRY_REFUSED = 0x2f,
	LIVING_SET_STATE_REDIRECTED = 0x23
};

enum LIVING_STATUS
{
	LIVING_STATUS_DYING = 0x1,
	LIVING_STATUS_CONTROLLED_BY_CREATURE = 0x4,
	LIVING_STATUS_FOOTPATH_BACKWARDS = 0x8,
	LIVING_STATUS_SKELETON = 0x40,
	LIVING_STATUS_DOWNED = 0x80,
	LIVING_STATUS_SHOW_NAME = 0x100,
	LIVING_STATUS_SHOW_INFO = 0x200,
	LIVING_STATUS_SPECIAL = 0x400,
};

enum LIVING_LOOK_AT_SPEED
{
	LIVING_LOOK_AT_SPEED_SLOW,
	LIVING_LOOK_AT_SPEED_NORMAL,
	LIVING_LOOK_AT_SPEED_FAST,
};

enum LIVING_LOOK_AT_STEPS_PER_FULL_TURN
{
	LIVING_LOOK_AT_STEPS_PER_FULL_TURN_SLOW = 32,
	LIVING_LOOK_AT_STEPS_PER_FULL_TURN_NORMAL = 16,
	LIVING_LOOK_AT_STEPS_PER_FULL_TURN_FAST = 8,
};

template <class T, int N> class ForgetfulLinkedList
{
public:
	LHFastPointer<LHLinkedNode<T> > Head;

	// BW1W120 inlined BW1M119 011e8200
	ForgetfulLinkedList() {}
	// BW1W120 inlined BW1M119 inlined
	uint32_t GetSize() const
	{
		uint32_t size = 0;
		for (LHLinkedNode<T>* node = Head.Get(); node != NULL; node = node->next.Get())
		{
			size++;
		}
		return size;
	}
	// BW1W120 005ef780 BW1M119 inlined
	void Add(T val)
	{
		uint32_t         count = 0;
		LHLinkedNode<T>* last = NULL;
		for (LHLinkedNode<T>* node = Head.Get(); node != NULL; node = node->next.Get())
		{
			last = node;
			count++;
		}
		if (count >= N)
		{
			LHLinkedNode<T>* first = Head.Get();
			Head.Set(first->next.Get());
			delete first->payload;
			delete first;
		}
		LHLinkedNode<T>* added = NEW(134) LHLinkedNode<T>(val, NULL);
		if (count == 0)
		{
			Head.Set(added);
		}
		else
		{
			last->next.Set(added);
		}
	}
	// BW1W120 inlined BW1M119 inlined
	void Remove(LHLinkedNode<T>* node, LHLinkedNode<T>* previous)
	{
		if (previous != NULL)
		{
			previous->next.Set(node->next.Get());
		}
		else
		{
			Head.Set(node->next.Get());
		}
		delete node;
	}
};

#define LIVING_BEING_EATEN_TURNS        50
#define LIVING_REACTION_FORGET_TURNS    1800
#define LIVING_DOMAIN_FULL_RADIUS_SCALE 1.0f
#define LIVING_RANDOM_POS_MIN_DISTANCE  0.0f
#define LIVING_PLAN_MANY_CREATURES      3
#define LIVING_PLAN_GOALS_PER_TURN      2
#define LIVING_PLAN_GOALS_PER_TURN_MANY 1

class Living : public MobileWallHug
{
public:
	// BW1W120 00c09c80 BW1M119 01730978
	static ReactionFunction ReactionFunctionArray[NUM_REACTION_FUNCTIONS];

	LivingAction                              action;
	LHPTR<Reaction>                           reaction;
	ForgetfulLinkedList<ReactionDoneWhen*, 3> reaction_done_when;
	int                                       Strength;
	int32_t                                   BirthTurn;
	LHListNode<Living>                        next;
	uint8_t                                   field_0xa8;
	DataPath*                                 data_path;
	DataForScriptRemind*                      data_for_script_remind;
	union {
		uint16_t status;
		struct
		{
			uint16_t StatusDying : 1;
			uint16_t StatusPoisoned : 1;
			uint16_t StatusControlledByCreature : 1;
			uint16_t StatusFootpathBackwards : 1;
			uint16_t StatusFallSide : 2;
			uint16_t StatusSkeleton : 1;
			uint16_t StatusDowned : 1;
			uint16_t ShowName : 1;
			uint16_t ShowInfo : 1;
			uint16_t StatusSpecial : 1;
#ifdef VERSION_BW1WCI
			uint16_t StatusImmuneToSpells : 1;
#endif
		};
	};
	LHPTR<Flock>            flock;
	LHPTR<GameThingWithPos> ReactionObject;
	Object*                 StructureMovingOn;
	long                    PromenadeState;
	GFootpath*              footpath;
	GFootpathNode*          footpath_node;
	LH3DColor               SpecularColor;
	uint8_t                 FlockRank;
	LHPTR<DanceGroup>       dance_group;
	uint8_t                 DanceIndex;

	// Override methods

#ifdef VERSION_BW1WCI
	// BW1WCI 004f4200 BW1MCI119 016243d0
	virtual bool32_t CanBePickedUpByCreature(Creature* creature);
#endif
	// BW1W120 005ec0a0 BW1M119 0138b460
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 005ee960 BW1M119 013858a0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 005ee630 BW1M119 01385da0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 005eed20 BW1M119 01385850
	virtual void ResolveLoad();
	// BW1W120 00768580 BW1M119 0159bf00
	virtual uint32_t AttitudeToCreatureEating();
	// BW1W120 005ee230 BW1M119 013866d0
	virtual bool32_t MoveAlongPath();
	// BW1W120 0051aec0 BW1M119 010c8e10
	virtual void Draw();
	// BW1W120 005ec9b0 BW1M119 0138a3a0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 005ec390 BW1M119 0138ad10
	virtual bool32_t SetDying();
	// BW1W120 005eccb0 BW1M119 01389390
	virtual bool32_t InterfaceSetInMagicHand(GInterfaceStatus* status);
	// BW1W120 005ed590 BW1M119 013881b0
	virtual uint32_t ValidToApplyThisToObject(GInterfaceStatus* status, Object* object);
	// BW1W120 005ed5c0 BW1M119 01387f10
	virtual uint32_t ApplyThisToObject(GInterfaceStatus* status, Object* object, GestureSystemPacketData* packet);
	// BW1W120 005efd80 BW1M119 0138dbd0
	virtual PhysicsObject* InitialisePhysicsFromHand(LHPoint& velocity, LHPoint& angular_velocity,
	                                                 GInterfaceStatus* status, Object* thrower, bool32_t dont_replant);
	// BW1W120 005efe10 BW1M119 0138daa0
	virtual PhysicsInitialisation InitialisePhysics(const LHPoint& velocity, const LHPoint& angular_velocity,
	                                                Object* thrower, bool dont_replant, GInterfaceStatus* status);
	// BW1W120 005ed2f0 BW1M119 013886c0
	virtual void GetBoundingSphere(LHPoint& centre, float& radius);
	// BW1W120 005ed3e0 BW1M119 01388410
	virtual void ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage);
	// BW1W120 005ed4f0 BW1M119 013883d0
	virtual bool32_t CanBecomeAPhysicsObject();
	// BW1W120 005ed370 BW1M119 013885b0
	virtual bool32_t HasSunk();
	// BW1W120 005edba0 BW1M119 013878d0
	virtual bool32_t CreatureMustAvoid(Creature* creature);
	// BW1W120 005ee560 BW1M119 013862f0
	virtual uint32_t RemoveFromGame();
	// BW1W120 005ef340 BW1M119 01384cf0
	virtual IMMERSION_EFFECT_TYPE GetInHandImmersionTexture();
	// BW1W120 00416f90 BW1M119 0105a140
	virtual bool IsPoisoned() { return StatusPoisoned; }
	// BW1W120 00416fa0 BW1M119 01138400
	virtual void SetPoisoned(bool32_t poisoned) { StatusPoisoned = poisoned; }
	// BW1W120 005f2710 BW1M119 0138ddf0
	virtual bool AmILikelyToMove();
	// BW1W120 00416fd0 BW1M119 01138440
	virtual void SetFoodSpeedup(bool value) {}
	// BW1W120 00416fe0 BW1M119 01138470
	virtual bool IsFoodSpeedUp() { return false; }
	// BW1W120 00416ff0 BW1M119 011384b0
	virtual bool32_t IsSkeleton() const { return StatusSkeleton; }
	// BW1W120 00417000 BW1M119 011384f0
	virtual void SetSkeleton(bool32_t skeleton) { StatusSkeleton = skeleton; }
#ifdef VERSION_BW1WCI
	// BW1WCI 00417b00 BW1MCI119 0114beb0
	virtual bool IsImmuneToSpells() { return StatusImmuneToSpells; }
	// BW1WCI 00417b10 BW1MCI119 0114bf00
	virtual void SetImmuneToSpells(bool immune) { StatusImmuneToSpells = immune; }
#endif
	// BW1W120 005ec3e0 BW1M119 0138acd0
	virtual uint32_t GetNumTurnsToDieOver();
	// BW1W120 005ec1e0 BW1M119 0138b350
	virtual void GetFinalDestPos(MapCoords* out);
	// BW1W120 005f1d10 BW1M119 0138ef00
	virtual bool32_t FleeingFromObjectReaction();
	// BW1W120 005f23a0 BW1M119 0138e560
	virtual bool32_t LookingAtObjectReaction();
	// BW1W120 005f2420 BW1M119 0138e4f0
	virtual bool32_t FleeingAndLookingAtObjectReaction();
	// BW1W120 005f2430 BW1M119 0138e320
	virtual bool32_t FollowingObjectReaction();
	// BW1W120 005f2540 BW1M119 0138e2c0
	virtual bool32_t InspectObjectReaction();
	// BW1W120 005ec3f0 BW1M119 0138ac40
	virtual bool32_t Dying();
	// BW1W120 005ec400 BW1M119 0138ab30
	virtual bool32_t Dead();
	// BW1W120 005ec4b0 BW1M119 0138aa10
	virtual bool32_t Downed();
	// BW1W120 005ec4d0 BW1M119 0138a900
	virtual bool32_t BeingEaten();
	// BW1W120 005f2550 BW1M119 0138e1d0
	virtual bool32_t GotoFoodReaction();
	// BW1W120 005f25c0 BW1M119 0138e0e0
	virtual bool32_t GotoWoodReaction();
	// BW1W120 005ecdb0 BW1M119 01388cf0
	virtual bool32_t MoveInFlock();
#ifndef VERSION_BW1W100
	// BW1W120 005ef350 BW1M119 01034f20
	virtual bool32_t IsMovingForAnimation();
#endif
	// BW1W120 005f2630 BW1M119 0138e070
	virtual bool32_t ArrivesAtFoodReaction();
	// BW1W120 00417030 BW1M119 01138530
	virtual bool32_t ArrivesAtWoodReaction() { return true; }
	// BW1W120 005ec620 BW1M119 0138a690
	virtual bool32_t InHand();
	// BW1W120 00474940 BW1M119 0138baa0
	virtual bool32_t DecideWhatToDo() { return false; }
	// BW1W120 005ec8f0 BW1M119 0138a5a0
	virtual void Birthday();
	// BW1W120 005ecaf0 BW1M119 0104eed0
	virtual uint32_t GetAge();
	// BW1W120 005ed2c0 BW1M119 01388800
	virtual void SetAge(unsigned long age);
	// BW1W120 005f26d0 BW1M119 0138de80
	virtual bool32_t LookAtFlyingObjectReaction();
#ifdef VERSION_BW1WCI
	// BW1WCI 0047e0c0 BW1MCI119 01202930
	virtual uint32_t GetScriptULData1() { return 0; }
	// BW1WCI 0047e0d0 BW1MCI119 01202970
	virtual void SetScriptULData1(unsigned long data) {}
	// BW1WCI 0047e0e0 BW1MCI119 012029b0
	virtual uint32_t GetScriptULData2() { return 0; }
	// BW1WCI 0047e0f0 BW1MCI119 012029f0
	virtual void SetScriptULData2(unsigned long data) {}
#endif
	// BW1W120 005f2980 BW1M119 01078700
	virtual int SetCurrentAndDestinationState(uint8_t current, uint8_t destination);
	// BW1W120 purecall BW1M119 null
	virtual int CallIntoAnimationFunction(uint8_t state) = 0;
	// BW1W120 purecall BW1M119 null
	virtual int CallOutofAnimationFunction(uint8_t state) = 0;
	// BW1W120 005f28e0 BW1M119 01077ec0
	virtual int SetTopState(uint8_t state);
	// BW1W120 00417040 BW1M119 01138570
	virtual void StorePreviousState() { action.SetState(LIVING_ACTION_INDEX_PREVIOUS, GetFinalState()); }
	// BW1W120 00473e50 BW1M119 011eaa80
	virtual void SetStateSpeed() {}
	// BW1W120 purecall BW1M119 null
	virtual bool32_t IsFinalState(uint8_t state) = 0;
	// BW1W120 005ecb80 BW1M119 01089120
	virtual void SetAnim(bool32_t restart);
	// BW1W120 005ecba0 BW1M119 0101e870
	virtual void SetAnim(long anim, bool32_t restart);
	// BW1W120 purecall BW1M119 null
	virtual ANIM_LIST GetAnimId() = 0;
	// BW1W120 purecall BW1M119 null
	virtual uint32_t CallExitStateFunction(uint8_t state) = 0;
	// BW1W120 purecall BW1M119 null
	virtual uint32_t CallEntryStateFunction(uint8_t state) = 0;
	// BW1W120 purecall BW1M119 null
	virtual uint32_t CallEntryStateFunction(uint8_t current, uint8_t destination) = 0;
	// BW1W120 005eccd0 BW1M119 01389300
	virtual bool32_t ExitReaction(uint8_t state);
	// BW1W120 005ed9c0 BW1M119 0109b490
	virtual bool32_t ExitInScript(uint8_t state);
	// BW1W120 005edb10 BW1M119 01387910
	virtual bool32_t ExitDanceInScript(uint8_t state);
	// BW1W120 005ed500 BW1M119 01388330
	virtual bool32_t ExitInHand(uint8_t state);
	// BW1W120 005ed540 BW1M119 01388290
	virtual bool32_t ExitInFlying(uint8_t state);
	// BW1W120 005ed580 BW1M119 01388250
	virtual bool32_t ExitInLanded(uint8_t state);
	// BW1W120 00768780 BW1M119 0159e540
	virtual bool32_t ExitNoChangeState(uint8_t state);
	// BW1W120 005ee090 BW1M119 01386dd0
	virtual bool32_t ExitMoveOnPath(uint8_t state);
	// BW1W120 005edda0 BW1M119 010226e0
	virtual bool32_t ExitMoveToPos(uint8_t state);
	// BW1W120 005eddc0 BW1M119 01387270
	virtual bool32_t ExitBeingEaten(uint8_t state);
	// BW1W120 005f2a80 BW1M119 010749f0
	virtual void SetState(unsigned long index, uint8_t state);
	// BW1W120 005edd90 BW1M119 01387380
	virtual bool32_t EnterMoveToPos(uint8_t current, uint8_t destination);
	// BW1W120 005ed7e0 BW1M119 0109f370
	virtual bool32_t EnterInScript(uint8_t current, uint8_t destination);
	// BW1W120 00417060 BW1M119 01138630
	virtual bool32_t EnterInHand(uint8_t current, uint8_t destination) { return true; }
	// BW1W120 005eddd0 BW1M119 01387230
	virtual bool32_t EnterMoveOnPath(uint8_t current, uint8_t destination);
	// BW1W120 005eda50 BW1M119 01387cd0
	virtual bool32_t EnterDanceInScript(uint8_t current, uint8_t destination);
	// BW1W120 007687d0 BW1M119 0159e4e0
	virtual bool32_t EnterScriptWander(uint8_t current, uint8_t destination);
	// BW1W120 00768830 BW1M119 0159e3e0
	virtual bool32_t ExitScriptWander(uint8_t state);
	// BW1W120 00768840 BW1M119 0159e210
	virtual bool32_t EnterPlayAnim(uint8_t current, uint8_t destination);
	// BW1W120 007689c0 BW1M119 0159e080
	virtual bool32_t ExitPlayAnim(uint8_t state);
	// BW1W120 00473e60 BW1M119 011eaab0
	virtual bool32_t IsScriptState(unsigned long state) const { return false; }
	// BW1W120 00473e70 BW1M119 011eaaf0
	virtual bool32_t IsScriptInterruptableState(unsigned long state) const { return false; }
	// BW1W120 00417070 BW1M119 01138670
	virtual bool32_t IsStateForInterface(unsigned long state) const { return state == VILLAGER_STATE_IN_HAND; }
	// BW1W120 00473e80 BW1M119 011eab40
	virtual bool32_t IsStateExitFunctionSameAs(unsigned long state) const { return false; }
	// BW1W120 005ecaa0 BW1M119 01022a50
	virtual bool32_t IsDeathState(unsigned long state) const;
	// BW1W120 005ed2b0 BW1M119 01388850
	virtual void DebugShowTime(unsigned long time, uint8_t current, uint8_t destination);
	// BW1W120 005ecc10 BW1M119 010866f0
	virtual bool32_t IsDancing();
	// BW1W120 00473e90 BW1M119 011eab90
	virtual bool32_t IsInterestedInFoodObject(Object* object) { return false; }
	// BW1W120 00417080 BW1M119 011386c0
	virtual bool32_t IsInterestedInWoodObject(Object* object) { return false; }
	// BW1W120 005f11f0 BW1M119 0101c640
	virtual bool32_t IsAvailableForReaction(REACTION reaction);
	// BW1W120 00417090 BW1M119 01138710
	virtual bool32_t IsAvailableForBeliefButNotReaction(REACTION reaction) { return false; }
	// BW1W120 004170a0 BW1M119 01138760
	virtual void UpdateHowImpressed(Reaction* reaction, int multiplier) {}
	// BW1W120 005f0f30 BW1M119 01391750
	virtual void AddReaction(Reaction* reaction, uint8_t state);
	// BW1W120 006e4590 BW1M119 0113e4b0
	virtual void StartReacting(REACTION type, GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 005f1140 BW1M119 01391330
	virtual void StopReacting();
	// BW1W120 005f11c0 BW1M119 01391290
	virtual void StopReactingAndSetState();
	// BW1W120 purecall BW1M119 null
	virtual void ResetStateAfterReacting() = 0;
	// BW1W120 005f1360 BW1M119 01390e50
	virtual void SetupFleeFromObject(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 005f13b0 BW1M119 01390d20
	virtual void SetupLookAtObject(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 005f13e0 BW1M119 01390ca0
	virtual void SetupLookAtSpell(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 005f1400 BW1M119 01390c20
	virtual void SetupLookAtNiceSpell(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 005f1420 BW1M119 01390b70
	virtual void SetupFollowObject(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 005f1450 BW1M119 01390a60
	virtual void SetupReactToCreature(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 005f14c0 BW1M119 01390980
	virtual void SetupReactToFood(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 004170b0 BW1M119 011387a0
	virtual void SetupReactToWood(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 005f1500 BW1M119 013908d0
	virtual void SetupReactToMagicTree(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 005f1530 BW1M119 01390820
	virtual void SetupReactToFlyingObject(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 00474950 BW1M119 0138bae0
	virtual void SetupReactToFire(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 005f1560 BW1M119 01390770
	virtual void SetupReactToBall(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 004170c0 BW1M119 011387f0
	virtual void SetupReactToMagicShield(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 005f1590 BW1M119 013906f0
	virtual void SetupReactToCreatureGift(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 005f15b0 BW1M119 01390690
	virtual void SetupReactToNewBuilding(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 004170d0 BW1M119 01138850
	virtual void SetupReactToHandPickUp(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 004170e0 BW1M119 011388b0
	virtual void SetupReactToHandUsingTotem(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 004170f0 BW1M119 01138910
	virtual void SetupReactToObjectCrushed(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 00417100 BW1M119 01138970
	virtual void SetupReactToFight(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 00417110 BW1M119 011389c0
	virtual void SetupReactToTeleport(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 00417120 BW1M119 01138a20
	virtual void SetupReactToHandPuttingStuffInStoragePit(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 00417130 BW1M119 01138a90
	virtual void SetupReactToDeath(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 00417140 BW1M119 01138ae0
	virtual void SetupReactToDroppedByHand(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 00417150 BW1M119 01138b40
	virtual void SetupReactToFainting(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 00417160 BW1M119 01138ba0
	virtual void SetupReactToConfused(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 00473ea0 BW1M119 011eabe0
	virtual void SetupReactToFallingTree(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 00417170 BW1M119 01138c00
	virtual void SetupReactToCrowd(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 00417180 BW1M119 01138c50
	virtual void SetupReactToBreeder(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 005f1390 BW1M119 01390dd0
	virtual void SetupFleeFromPredator(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 00417190 BW1M119 01138cb0
	virtual void SetupReactToTownCelebration(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 004171a0 BW1M119 01138d10
	virtual void SetupReactToVillagerInHand(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 004171b0 BW1M119 01138d70
	virtual void SetupReactToBurningObjectInHand(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 004171c0 BW1M119 01138dd0
	virtual void SetupReactToMagicShieldStruck(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 004171d0 BW1M119 01138e30
	virtual void SetupReactToMagicShieldDestroyed(GameThingWithPos* thing, Reaction* reaction) {}
	// BW1W120 005f15c0 BW1M119 01390620
	virtual uint8_t FleeFromObjectPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f1610 BW1M119 013904e0
	virtual uint8_t LookAtObjectPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f1620 BW1M119 01390470
	virtual uint8_t FollowObjectPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f1630 BW1M119 01390390
	virtual uint8_t FleeFromSpellPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f1690 BW1M119 01390320
	virtual uint8_t LookAtSpellPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f16a0 BW1M119 01390260
	virtual uint8_t LookAtNiceSpellPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f16e0 BW1M119 013901f0
	virtual uint8_t FollowSpellPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f16f0 BW1M119 01390160
	virtual uint8_t ReactToCreaturePriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f1710 BW1M119 01390020
	virtual uint8_t ReactToFoodPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f17a0 BW1M119 0138ff50
	virtual uint8_t ReactToWoodPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f17f0 BW1M119 0138fed0
	virtual uint8_t ReactToMagicTreePriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f1800 BW1M119 0138fe10
	virtual uint8_t ReactToFlyingObjectPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f1820 BW1M119 0138fd70
	virtual uint8_t ReactToBallPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 00474960 BW1M119 0138bb30
	virtual uint8_t ReactToFirePriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 005f1860 BW1M119 0138fcf0
	virtual uint8_t ReactToMagicShieldPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f1870 BW1M119 0138fc70
	virtual uint8_t ReactToCreatureGiftPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f1880 BW1M119 0138fbd0
	virtual uint8_t ReactToNewBuildingPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 00474970 BW1M119 011502a0
	virtual uint8_t ReactToHandPickUpPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00474980 BW1M119 01150300
	virtual uint8_t ReactToHandUsingTotemPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00474990 BW1M119 01150360
	virtual uint8_t ReactToObjectCrushedPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004749a0 BW1M119 0138bb80
	virtual uint8_t ReactToFightPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004749b0 BW1M119 0138bbd0
	virtual uint8_t ReactToTeleportPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004749c0 BW1M119 011503c0
	virtual uint8_t ReactToHandPuttingStuffInStoragePitPriority(Reaction* reaction, Reaction* current_reaction)
	{
		return 0;
	}
	// BW1W120 004749d0 BW1M119 0138bc20
	virtual uint8_t ReactToDeathPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00473eb0 BW1M119 011eac40
	virtual uint8_t ReactToDroppedByHandPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 005f18a0 BW1M119 0138fb60
	virtual uint8_t ReactToFaintingPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 005f18b0 BW1M119 0138faf0
	virtual uint8_t ReactToConfusedPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 00473ec0 BW1M119 011eaca0
	virtual uint8_t ReactToFallingTreePriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004171e0 BW1M119 01138e90
	virtual uint8_t ReactToCrowdPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004171f0 BW1M119 01138ee0
	virtual uint8_t ReactToBreederPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417200 BW1M119 01138f30
	virtual uint8_t ReactToTownCelebrationPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 005f15d0 BW1M119 01390550
	virtual uint8_t FleeFromPredatorPriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 00417210 BW1M119 01138f90
	virtual uint8_t ReactToVillagerInHandPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417220 BW1M119 01138ff0
	virtual uint8_t ReactToBurningObjectInHandPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417230 BW1M119 01139050
	virtual uint8_t ReactToMagicShieldStruckPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417240 BW1M119 011390b0
	virtual uint8_t ReactToMagicShieldDestroyedPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417250 BW1M119 01139110
	virtual uint8_t ReactToScaffoldPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 005f18c0 BW1M119 0138f9d0
	virtual uint32_t StandardNumGameTurnsToReactFunction(GameThingWithPos* thing, unsigned long reaction,
	                                                     float distance);
	// BW1W120 005f1920 BW1M119 01083750
	virtual uint32_t StandardNumGameTurnsBeforeReactingAgainFunction(GameThingWithPos* thing, unsigned long reaction,
	                                                                 float distance);
	// BW1W120 005f1b10 BW1M119 0138f200
	virtual uint32_t NumGameTurnsToReactToCreatureFunction(GameThingWithPos* thing, unsigned long reaction,
	                                                       float distance);
	// BW1W120 005f1c00 BW1M119 0138f000
	virtual uint32_t NumGameTurnsBeforeReactingAgainToCreatureFunction(GameThingWithPos* thing, unsigned long reaction,
	                                                                   float distance);
	// BW1W120 005f1980 BW1M119 0138f770
	virtual uint32_t NumGameTurnsToReactToPredatorFunction(GameThingWithPos* thing, unsigned long reaction,
	                                                       float distance);
	// BW1W120 005f1a00 BW1M119 0138f610
	virtual uint32_t NumGameTurnsBeforeReactingAgainToPredatorFunction(GameThingWithPos* thing, unsigned long reaction,
	                                                                   float distance);
	// BW1W120 005f2720 BW1M119 0138dd50
	virtual uint32_t StandardNumGameTurnsBeforeReactingToWoodAgainFunction(GameThingWithPos* thing,
	                                                                       unsigned long reaction, float distance);
	// BW1W120 005f1a90 BW1M119 0138f580
	virtual uint32_t NumGameTurnsToReactToBurningObjectFunction(GameThingWithPos* thing, unsigned long reaction,
	                                                            float distance);
	// BW1W120 005f1ab0 BW1M119 0138f4e0
	virtual uint32_t NumGameTurnsBeforeReactingAgainToBurningObjectFunction(GameThingWithPos* thing,
	                                                                        unsigned long reaction, float distance);
	// BW1W120 005f1ad0 BW1M119 0138f450
	virtual uint32_t NumGameTurnsToReactToShieldFunction(GameThingWithPos* thing, unsigned long reaction,
	                                                     float distance);
	// BW1W120 005f1af0 BW1M119 0138f3c0
	virtual uint32_t NumGameTurnsBeforeReactingToShieldAgainFunction(GameThingWithPos* thing, unsigned long reaction,
	                                                                 float distance);
	// BW1W120 00417260 BW1M119 01002690
	virtual bool32_t IsPosValidForMapCellExistance(const MapCoords& pos) { return true; }
	// BW1W120 005ec340 BW1M119 0138adf0
	virtual int MoveByTeleport(const MapCoords& pos);
#ifdef VERSION_BW1WCI
	// BW1WCI 0047e180 BW1MCI119 01202cb0
	virtual bool32_t IsStateEntryFunctionSameAs(unsigned long state, unsigned long other_state) const { return false; }
#endif
	// BW1W120 00417270 BW1M119 01139210
	virtual bool32_t IsDead()
	{
		return StatusDying == true || action.GetState(LIVING_ACTION_INDEX_TOP) == VILLAGER_STATE_DEAD ||
		       IsFunctional() != true;
	}
	// BW1W120 004172a0 BW1M119 011392e0
	virtual bool32_t CanBePickedUp() { return !(Flags & GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP); }
	// BW1W120 004172b0 BW1M119 01139320
	virtual bool32_t CanBeCrushed() { return true; }
	// BW1W120 004172c0 BW1M119 01139360
	virtual bool32_t IsStompable() { return !IsDead(); }
	// BW1W120 004172d0 BW1M119 01006720
	virtual bool32_t IsFunctional() { return IsAvailable() == true && GetLife() != 0.0f; }
	// BW1W120 00473ed0 BW1M119 011ead00
	virtual bool32_t IsChild() { return false; }
	// BW1W120 005f2160 BW1M119 0138e660
	virtual void GetFleeingPositionFromMovingObject(MapCoords* pos, GameThingWithPos* object, float distance);
	// BW1W120 005f2010 BW1M119 0138e9b0
	virtual void GetFleeingPositionFromStationaryObject(MapCoords* pos, GameThingWithPos* object, float distance);
	// BW1W120 004749e0 BW1M119 011385f0
	virtual uint8_t GetFinalState() const { return 0; }
	// BW1W120 005ef930 BW1M119 0138c3d0
	virtual void RemoveFromDance(bool32_t is_worshipping);
	// BW1W120 00417300 BW1M119 01139470
	virtual void SetStateAfterFinishingDance() {}
	// BW1W120 00417310 BW1M119 011394b0
	virtual float CalculateLifeDesire() { return 0.0f; }
	// BW1W120 00417320 BW1M119 01101a90
	virtual DANCE_INFO DanceType() { return DANCE_INFO_WORSHIP; }
	// BW1W120 005ee550 BW1M119 01386470
	virtual bool32_t CanBeHealedByHealSpell();
	// BW1W120 00417330 BW1M119 011394f0
	virtual bool32_t IsSuitableForCreatureAction() { return true; }
	// BW1W120 00417340 BW1M119 01139540
	virtual bool32_t CanBeThrownByCreature(Creature* creature) { return false; }
	// BW1W120 00417350 BW1M119 01139590
	virtual bool32_t CanBeAttackedByCreature(Creature* creature)
	{
		return !IsDead() && info->CanCreatureAttackMe && reinterpret_cast<Object*>(creature) != this;
	}
	// BW1W120 00417390 BW1M119 01139670
	virtual bool32_t CanBePlayedWithByCreature(Creature* creature) { return !IsDead() && info->CanCreaturePlayWithMe; }
	// BW1W120 004173c0 BW1M119 01139720
	virtual bool32_t IsAnimate() { return true; }
	// BW1W120 004173d0 BW1M119 01139750
	virtual bool32_t CanBeFrighteningToCreature(Creature* creature) { return false; }
	// BW1W120 004173e0 BW1M119 011397a0
	virtual bool32_t CanBeInspectedByCreature(Creature* creature)
	{
		return !IsDead() && Object::CanBeInspectedByCreature(creature);
	}
	// BW1W120 00417410 BW1M119 01139860
	virtual bool32_t CanBePoodUponByCreature(Creature* creature) { return false; }
	// BW1W120 00417420 BW1M119 011398b0
	virtual bool32_t CanBeDestroyedByStoning(Creature* creature) { return !IsDead(); }
	// BW1W120 00417430 BW1M119 01139930
	virtual bool32_t CanBeStompedOnByCreature(Creature* creature) { return !IsDead(); }
	// BW1W120 00417440 BW1M119 011399b0
	virtual bool32_t CanBeDancedWith(Creature* creature) { return !IsDead(); }
	// BW1W120 00417450 BW1M119 01139a20
	virtual bool32_t IsAggressive(Creature* creature) { return true; }
	// BW1W120 00417460 BW1M119 01006820
	virtual bool32_t IsLiving() { return true; }
	// BW1W120 00417470 BW1M119 01139a60
	virtual bool32_t IsNotLiving() { return false; }
	// BW1W120 00417480 BW1M119 01139aa0
	virtual void SetSpecularColor(unsigned long color) { SpecularColor = color; }
	// BW1W120 00417490 BW1M119 01139ae0
	virtual unsigned long GetSpecularColor() { return SpecularColor.GetColor(); }
	// BW1W120 004174a0 BW1M119 0112aa80
	virtual bool32_t MoveAllowedForChessGame(long x, long z) { return false; }
	// BW1W120 004174b0 BW1M119 0112aac0
	virtual bool32_t AttackAllowedForChessGame(long x, long z) { return false; }
	// BW1W120 004174c0 BW1M119 01139b20
	virtual void AddToBoxPositionForChessGame(long x, long z) {}
	// BW1W120 004174d0 BW1M119 0112ac00
	virtual long GetBoxXForChessGame() { return 0; }
	// BW1W120 004174e0 BW1M119 0112abc0
	virtual long GetBoxZForChessGame() { return 0; }
	// BW1W120 004174f0 BW1M119 0112aa40
	virtual void SetBoxXForChessGame(long x) {}
	// BW1W120 00417500 BW1M119 0112aa00
	virtual void SetBoxZForChessGame(long z) {}
	// BW1W120 00417510 BW1M119 0112ab00
	virtual bool GetTeamForChessGame() { return false; }
	// BW1W120 00473ee0 BW1M119 01150430
	virtual bool32_t IsPosValidForTurnAngle(const MapCoords& pos) { return true; }

	// Static methods

	// BW1W120 005ec810 BW1M119 0104e4c0
	static void ProcessLiving();
	// BW1W120 inlined BW1M119 010e8380
	static bool32_t FlockOrder(Living* a, Living* b) { return a->FlockRank <= b->FlockRank; }

	// Constructors

	// BW1W120 0055c820 BW1M119 013116c0
	Living() { SetToZero(); }
	// BW1W120 005ebec0 BW1M119 0138b7b0
	Living(const MapCoords& coords, const GLivingInfo* info);

	// Non-virtual methods

	// BW1W120 005ec030 BW1M119 0138b700
	void SetToZero();
	// BW1W120 inlined BW1M119 01093dc0
	uint8_t GetState();
	// BW1W120 005ee540 BW1M119 013864e0
	bool32_t IsAtMovePathDestination();
	// BW1W120 005ee4f0 BW1M119 01386620
	bool32_t IsAtLeastAt(float fraction);
	// BW1W120 005ecfe0 BW1M119 01388a00
	bool32_t RemoveFromFlock();
	// BW1W120 005ec900 BW1M119 0138a4f0
	bool32_t CanSee(Object* object);
	// BW1W120 005ec630 BW1M119 0138a630
	bool32_t CreateCreatureFromLiving(GPlayer* player, const MapCoords& coords);
	// BW1W120 005ec600 BW1M119 0138a6c0
	void SpinAround();
	// BW1W120 005ef8d0 BW1M119 0138c530
	void AddToDanceGroup(DanceGroup* group);
	// BW1W120 0051af00 BW1M119 0104b000
	void PreDrawScale(float scale);
	// BW1W120 0051b220 BW1M119 0104cc50
	void PreDrawShear();
	// BW1W120 0051b3d0 BW1M119 0104cde0
	void DrawScale(float scale);
	// BW1W120 0051b4a0 BW1M119 010c8ac0
	void DrawScaleWithPlayerColor(float scale);
	// BW1W120 005ec1d0 BW1M119 0138b420
	bool32_t InvalidState();
#ifdef VERSION_BW1WCI
	// BW1WCI 006064d0 BW1MCI119 013ac560
	bool32_t ScriptPlayAnim();
	// BW1WCI 00606470 BW1MCI119 013ac820
	bool32_t IsScriptAnimationComplete();
#endif
	// BW1W120 005ec270 BW1M119 0104f900
	int MoveToPos();
	// BW1W120 005ec2a0 BW1M119 01052460
	int MoveToPos3D();
	// BW1W120 005ec2c0 BW1M119 0138af80
	bool32_t MoveToObject();
	// BW1W120 005ec240 BW1M119 0138b2b0
	int SimpleMoveTo();
	// BW1W120 005ec330 BW1M119 0138aed0
	bool32_t Flying();
	// BW1W120 005ec480 BW1M119 0138aaa0
	void SetDowned();
	// BW1W120 005ec520 BW1M119 0138a880
	bool32_t LookAtObject(GameThingWithPos* object, unsigned long speed);
	// BW1W120 005ec550 BW1M119 0138a720
	bool32_t LookAtPos(const MapCoords& pos, unsigned long speed);
	// BW1W120 005ec960 BW1M119 010514d0
	bool32_t IsReadyForNewAnimation(unsigned long num_cycles);
	// BW1W120 005ec990 BW1M119 010577c0
	bool32_t WaitForAnimation();
	// BW1W120 005ec9d0 BW1M119 0138a2f0
	float CalculateDesireChangeByDistance(Object* object, float max_distance);
	// BW1W120 005ec9f0 BW1M119 0138a240
	float CalculateDesireChangeByDistance(const MapCoords& pos, float max_distance);
	// BW1W120 005eca20 BW1M119 0138a1b0
	float CalculateDesireChangeByDistance(float distance, float max_distance);
	// BW1W120 005eca60 BW1M119 0138a170
	Reaction* GetReaction();
	// BW1W120 005eca80 BW1M119 01078020
	void PopFromAgenda();
	// BW1W120 005ecac0 BW1M119 01093df0
	void PlayAnimThenSetState(uint8_t state, unsigned long flags);
	// BW1W120 005ecb10 BW1M119 010560e0
	void SetStateAnim();
	// BW1W120 005ecc20 BW1M119 0101bbd0
	bool32_t IsBeingUsedInTheDanceEditor();
	// BW1W120 005ecd00 BW1M119 01389140
	bool32_t MoveOnStructure();
	// BW1W120 inlined BW1M119 0104ec70
	LHPTR<Flock> GetFlock() const;
	// BW1W120 inlined BW1M119 015592d0
	const GLivingInfo* GetInfo() const { return (const GLivingInfo*)info; }
	// BW1W120 005ecf40 BW1M119 0106f650
	MapCoords* GetFlockPos();
	// BW1W120 005ecf60 BW1M119 01067e30
	MapCoords* GetDomainCentrePos();
	// BW1W120 005ecf70 BW1M119 0104e920
	bool32_t IAmFlockLeader();
	// BW1W120 005ecfa0 BW1M119 01067cc0
	uint16_t GetDomainRadius();
	// BW1W120 005ecfc0 BW1M119 0106f4d0
	uint16_t GetFlockDistance();
	// BW1W120 005ed080 BW1M119 01036040
	MapCoords CalcRandomPos(const MapCoords& centre, float min_distance, float max_distance);
	// BW1W120 005ed9a0 BW1M119 0106f6c0
	bool32_t StateInScript();
	// BW1W120 005edad0 BW1M119 01387b80
	bool32_t StateInDance();
	// BW1W120 005edc10 BW1M119 01387610
	int SetupMoveOnFootpath(GFootpath* path, bool32_t backwards, uint8_t state, GFootpathNode* node);
	// BW1W120 005edbb0 BW1M119 01387800
	bool32_t SetupMoveOnCloseFootpath(const MapCoords& coords, uint8_t state);
	// BW1W120 005edd20 BW1M119 0109a030
	bool32_t SetupMoveToOnFootpath(GameThingWithPos& destination, const MapCoords& arrive_position, uint8_t state);
	// BW1W120 005edde0 BW1M119 01386ec0
	bool32_t MoveOnFootpath();
	// BW1W120 005ee5f0 BW1M119 01386270
	void SetFlock(Flock* new_flock);
	// BW1W120 005ed010 BW1M119 01067d10
	bool32_t PosWithinDomain(const MapCoords& coords, float radius_scale);
	// BW1W120 005ef9c0 BW1M119 0138c340
	void CalculateDancePosition(const MapCoords& centre, MapCoords* pos);
	// BW1W120 005ef9f0 BW1M119 0138bec0
	bool32_t PerformDance(const MapCoords& centre, uint8_t state, unsigned long kind);
	// BW1W120 005f1270 BW1M119 0104e360
	void ProcessReaction();
	// BW1W120 005f0fb0 BW1M119 013916d0
	uint32_t GetGameTurnReactionStarted(REACTION reaction);
	// BW1W120 005f0fe0 BW1M119 01391640
	void SetGameTurnReactionFinished(REACTION reaction);
	// BW1W120 005f1010 BW1M119 013914f0
	void AddMoveToPosWithFootpathReaction(Reaction* reaction, GameThingWithPos& thing, uint8_t state, int stop_dancing);
	// BW1W120 005f10b0 BW1M119 013913d0
	void AddMoveToPosReaction(Reaction* reaction, const MapCoords& pos, uint8_t state, int stop_dancing);
	// BW1W120 005f1e60 BW1M119 0138eb40
	bool32_t IsObjectTravellingTowardsMe(GameThingWithPos* object);
	// BW1W120 005f2700 BW1M119 0138de40
	void DrawWallHugDebug();
	// BW1W120 005f1d90 BW1M119 0138ed90
	bool32_t FleeFromObjectIfComingTowardsMe(GameThingWithPos* object, VILLAGER_STATES look_state,
	                                         VILLAGER_STATES flee_state);
	// BW1W120 005f2640 BW1M119 0138dfa0
	bool32_t GotoPickupBallReaction();
	// BW1W120 005f27f0 BW1M119 01058aa0
	uint8_t GetTopState() const;
	// BW1W120 005f2800 BW1M119 01391b50
	bool SetupMoveToObject(Object* object, uint8_t end_state);
	// BW1W120 005f2830 BW1M119 0102bdb0
	bool32_t SetupMoveToPos(const MapCoords& coord, uint8_t end_state);
	// BW1W120 005ee100 BW1M119 01386b70
	bool32_t SetupMoveAlongPath(SCRIPT_PATH path, uint8_t end_state, float start, float end, bool32_t reverse);
	// BW1W120 005ee520 BW1M119 013865a0
	float GetWalkPathPercentage();
	// BW1W120 005f2890 BW1M119 01013b30
	bool32_t SetupMoveToWithHug(const MapCoords& coords, uint8_t state);
	// BW1W120 005f2a30 BW1M119 01391940
	bool32_t SetupMoveOnStructure(Object* structure, const MapCoords& coords, uint8_t end_state);
	// BW1W120 006e4340 BW1M119 01002420
	bool32_t CheckIfIShouldReact(REACTION reaction, unsigned long min_game_turns);
	// BW1W120 006e44a0 BW1M119 0113e540
	void SetReactionDoneWhen(REACTION reaction);
	// BW1W120 00768640 BW1M119 0159e860
	bool32_t CannotExitState(unsigned char state);
	// BW1W120 005ec310 BW1M119 0138af00
	bool32_t WaitForCounter();
	// BW1W120 005f26a0 BW1M119 0138df10
	bool32_t ArrivesAtPickupBallReaction();
};

#endif /* BW1_DECOMP_LIVING_INCLUDED_H */
