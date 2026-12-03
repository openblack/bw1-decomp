#ifndef BW1_DECOMP_ANIMAL_INCLUDED_H
#define BW1_DECOMP_ANIMAL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t, uint32_t, uint8_t */

#include <chlasm/AllMeshes.h>   /* For enum ANIM_LIST */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */
#include <chlasm/Enum.h>        /* For enum DEATH_REASON, enum HOLD_TYPE, enum RESOURCE_TYPE */
#include <chlasm/GStates.h>     /* For ANIMAL_STATE_LAST_STATE, enum VILLAGER_STATES */

#include <Lionhead/LH3DLib/development/LH3DMapCoords.h> /* For class JustXZ */
#include <Lionhead/LH3DLib/development/Zoomer.h>        /* For struct Zoomer */

#include "AnimalStateTableInfo.h" /* For class GAnimalStateTableInfo */
#include "AnimalInfo.h"           /* For class GAnimalInfo */
#include "Living.h"               /* For struct Living */

// Forward Declares

class Animal;
class Base;
class Creature;
class Flock;
class Flocking;
class GAnimalInfo;
class GInterfaceStatus;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct GestureSystemPacketData;
class LHOSFile;
struct MapCoords;
class MobileWallHug;
class Object;
struct PhysOb;
class PhysicsObject;
class Reaction;
class Spell;
class Town;

#define ANIMAL_SCRIPT_TOWN_RADIUS 500.0f

struct AnimalStateTableEntry
{
	int (Animal::*State)();
	bool32_t (Animal::*EntryState)(uint8_t current, uint8_t destination);
	bool32_t (Animal::*ExitState)(uint8_t state);
	bool32_t (Animal::*SaveState)(GameOSFile& file);
	bool32_t (Animal::*LoadState)(GameOSFile& file);
	uint32_t (Animal::*ReactToTownEmergency)();
	uint32_t (Animal::*Animation)();
	uint32_t (Animal::*TransitionAnimation)(uint8_t into, uint8_t state);
	void (Animal::*Validate)();
};
static_assert(sizeof(AnimalStateTableEntry) == 0x90, "Data type is of wrong size");

enum ANIMAL_NEEDS
{
	ANIMAL_NEEDS_NONE = 0,
	ANIMAL_NEEDS_FOOD = 1,
	ANIMAL_NEEDS_SLEEP = 2,
	ANIMAL_NEEDS_BREED = 3,
};

enum ANIMAL_BEHAVIOUR_RESULT
{
	ANIMAL_BEHAVIOUR_RESULT_NO_ACTION = 0,
	ANIMAL_BEHAVIOUR_RESULT_IN_POSITION = 1,
	ANIMAL_BEHAVIOUR_RESULT_HANDLED = 35,
	ANIMAL_BEHAVIOUR_RESULT_UNHANDLED = 36,
};

#define ANIMAL_FLOCK_SEARCH_RADIUS_MULTIPLIER 2
#define ANIMAL_BREEDING_URGE_NONE             0
#define ANIMAL_SLEEP_POS_UNSET                0
#define ANIMAL_HOLD_LOWERING_MULTIPLIER       0.65f
#define ANIMAL_ENVIRONMENT_FULLY_SUITABLE     100
#define ANIMAL_POT_FOOD_PER_MEAL              50
#define ANIMAL_MIN_FLYING_ALTITUDE            2.0
#define ANIMAL_DEFAULT_POUNCE_DISTANCE        0.5f
#define ANIMAL_POUNCE_ANIM_DISTANCE_FRACTION  0.5f
#define ANIMAL_POUNCE_FIELD_OF_VIEW           0x100
#define ANIMAL_POUNCE_CATCH_DISTANCE          1.0f
#define ANIMAL_EAT_PREY_DISTANCE              1.0f
#define ANIMAL_HUNT_SPRINT_CYCLE_TURNS        100
#define ANIMAL_HUNT_SPRINT_TURNS              33
#define ANIMAL_MAX_FOOD_ALTITUDE              2.0f
#define ANIMAL_SPEED_TO_METRES_PER_SECOND     100.0f
#define ANIMAL_MILLISECONDS_PER_SECOND        1000.0f
#define ANIMAL_ENVIRONMENT_UNSUITABLE         0
#define ANIMAL_NEEDS_FLOCK_SEARCH_DISTANCE    30
#define ANIMAL_BETTER_FOOD_DISTANCE_SCALE     2
#define ANIMAL_RANDOM_AGE_MIN                 5
#define ANIMAL_RANDOM_AGE_RANGE               40
#define ANIMAL_FLOCK_MEMBER_RANDOM_AGE_RANGE  20
#define ANIMAL_NEEDS_SEARCH_INTERVAL          20
#define ANIMAL_SLEEP_TIREDNESS_RECOVERY       2
#define ANIMAL_ADULT_INITIAL_SCALE            0.9f
#define ANIMAL_MIN_FLOCK_SIZE_TO_BREED        2

class Animal : public Living
{
public:
	Town*          town; /* 0xe0 */
	int16_t        Hunger;
	int16_t        Thirst;
	int16_t        Tiredness;
	int16_t        BreedingUrge;
	int16_t        EnvironmentSuitability;
	uint32_t       HuntStartTurn; /* 0xf0 */
	JustWholeMapXZ FoodPos;
	Object*        FoodObject;
	JustMapXZ      PhysObPos; /* 0x100 */
	JustMapXZ      SleepPos;
	JustMapXZ      EnvironmentPos;
	uint8_t        DeathReason;
	Zoomer         AngleZoomer; /* 0x110 */
#ifdef VERSION_BW1WCI
	uint32_t ScriptULData1;
	uint32_t ScriptULData2;
#endif
	LHPTR<Object> LandedOn;
	uint8_t       LandingPointIndex;

	// Override methods

#ifdef VERSION_BW1WCI
	// BW1WCI 00418030 BW1MCI119 0114aa10
	virtual uint32_t GetScriptULData1() { return ScriptULData1; }
	// BW1WCI 00418040 BW1MCI119 0114aa50
	virtual void SetScriptULData1(unsigned long data) { ScriptULData1 = data; }
	// BW1WCI 00418050 BW1MCI119 0114aa90
	virtual uint32_t GetScriptULData2() { return ScriptULData2; }
	// BW1WCI 00418060 BW1MCI119 0114aad0
	virtual void SetScriptULData2(unsigned long data) { ScriptULData2 = data; }
	// BW1WCI 0041c8f0 BW1MCI119 011826a0
	virtual bool32_t IsStateEntryFunctionSameAs(unsigned long state, unsigned long other_state) const;
#else
	// BW1W120 inlined BW1M119 010073d0
	int GetSpeed() const { return speed; }
#endif
	// BW1W120 0041a9f0 BW1M119 0116f250
	virtual bool32_t MoveInFlock();
	// BW1W120 0041a0a0 BW1M119 011703a0
	virtual bool32_t ArrivesAtFoodReaction();
	// BW1W120 004179c0 BW1M119 011750d0
	virtual void SetAge(uint32_t age);
	// BW1W120 00417b80 BW1M119 01174cd0
	virtual ~Animal();
	// BW1W120 00417b60 BW1M119 01174d70
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0071be10 BW1M119 01517730
	virtual uint32_t GetGuidanceResourceType();
	// BW1W120 0041b710 BW1M119 0116daa0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0041b460 BW1M119 0116de20
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0041b9a0 BW1M119 0116da50
	virtual void ResolveLoad();
	// BW1W120 004e4ae0 BW1M119 015ebea0
	virtual bool32_t IsAnimalBelongingToOtherPlayer(Creature* creature);
	// BW1W120 004eabd0 BW1M119 012721e0
	virtual uint32_t GetCreatureMimicType();
	// BW1W120 004d1b20 BW1M119 012479b0
	virtual float GetHowMuchCreatureWantsToLookAtMe();
	// BW1W120 0041b200 BW1M119 0116e640
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 00419310 BW1M119 01172060
	virtual HOLD_TYPE GetHoldType();
	// BW1W120 00419320 BW1M119 01172010
	virtual float GetHoldLoweringMultiplier();
	// BW1W120 0041b1b0 BW1M119 0116e810
	virtual uint32_t DestroyedByEffect(GPlayer* player, float damage);
	// BW1W120 0051c310 BW1M119 010443e0
	virtual void Draw();
	// BW1W120 00417ee0 BW1M119 0104eae0
	virtual uint32_t ProcessState();
	// BW1W120 0041a040 BW1M119 011704d0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 0041bc80 BW1M119 0116d110
	virtual int GetDefaultResource();
	// BW1W120 00419b40 BW1M119 01170cd0
	virtual bool32_t ValidForPlaceInHand(GInterfaceStatus* status);
	// BW1W120 00419b60 BW1M119 01170bd0
	virtual bool32_t InterfaceSetInMagicHand(GInterfaceStatus* status);
	// BW1W120 0041b320 BW1M119 0116e480
	virtual uint32_t ValidToApplyThisToObject(GInterfaceStatus* status, Object* object);
	// BW1W120 0041b360 BW1M119 0116e2e0
	virtual uint32_t ApplyThisToObject(GInterfaceStatus* status, Object* object, GestureSystemPacketData* packet);
	// BW1W120 005f04d0 BW1M119 0138d240
	virtual PHYSICS_CONSTANTS_TYPE GetPhysicsConstantsType();
	// BW1W120 005f04e0 BW1M119 0138ccb0
	virtual void SetUpPhysOb(PhysOb* phys_ob);
	// BW1W120 005f0d80 BW1M119 0138c700
	virtual Object* EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map);
	// BW1W120 0041bc10 BW1M119 0116d180
	virtual void ReactToPhysicsImpact(PhysicsObject* physics_object, bool hit_ground);
	// BW1W120 0041a130 BW1M119 011701c0
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);
	// BW1W120 00417fe0 BW1M119 01086670
	virtual void SetSpeed(int new_speed);
	// BW1W120 00418560 BW1M119 0104bb20
	virtual void SetTowardsAngle(uint16_t angle);
	// BW1W120 00418aa0 BW1M119 0104ac50
	virtual int MoveTo3D();
	// BW1W120 0041baf0 BW1M119 01051680
	virtual bool32_t MoveToPos();
	// BW1W120 00417d50 BW1M119 01174660
	virtual bool32_t Landed();
	// BW1W120 00417c90 BW1M119 01098600
	virtual bool32_t StartWander();
	// BW1W120 00418010 BW1M119 01173ed0
	virtual bool32_t Wander();
	// BW1W120 004182d0 BW1M119 01014f60
	virtual bool32_t Eat();
	// BW1W120 004180d0 BW1M119 01173d20
	virtual bool32_t SeekSleep();
	// BW1W120 00418330 BW1M119 01080970
	virtual bool32_t Sleeps();
	// BW1W120 004181b0 BW1M119 01173bf0
	virtual bool32_t SeekEnvironment();
	// BW1W120 00418370 BW1M119 01173720
	virtual bool32_t StandardAction();
	// BW1W120 00418280 BW1M119 01173980
	virtual bool32_t StartToEat();
	// BW1W120 00418320 BW1M119 010a0b70
	virtual bool32_t FinishEating();
	// BW1W120 00419010 BW1M119 01172460
	virtual bool32_t TargetPounce();
	// BW1W120 00418db0 BW1M119 01172720
	virtual bool32_t HuntingMoveToPos();
	// BW1W120 00417d40 BW1M119 011746f0
	virtual bool32_t MoveToPosAndLookAround();
	// BW1W120 0041ad10 BW1M119 0116ed20
	virtual bool32_t SpecialMoveToPos();
	// BW1W120 0041ad00 BW1M119 0116ed60
	virtual bool32_t FollowFlock();
	// BW1W120 0041ad20 BW1M119 0116ece0
	virtual bool32_t LandOnObject();
	// BW1W120 0041ad30 BW1M119 0116ecb0
	virtual bool32_t LandAtPos();
	// BW1W120 00417d80 BW1M119 011745a0
	virtual bool32_t InteractDecideWhatToDo();
	// BW1W120 004201f0 BW1M119 0117f6b0
	virtual bool32_t FleeingFromPredatorReaction();
	// BW1W120 00418230 BW1M119 01173a20
	virtual bool32_t GivesBirth();
	// BW1W120 0041b450 BW1M119 0116e1d0
	virtual bool32_t HideInLair();
	// BW1W120 004180a0 BW1M119 01173e30
	virtual bool32_t SeekFood();
	// BW1W120 00417dc0 BW1M119 0104e720
	virtual uint32_t ProcessNeeds();
	// BW1W120 00418450 BW1M119 010060e0
	virtual uint32_t CheckNeeds();
	// BW1W120 00417520 BW1M119 0113bc20
	virtual bool32_t IsOkToBeShepherd() { return false; }
	// BW1W120 0041a3e0 BW1M119 0116fcf0
	virtual uint32_t AddToFlock(Flocking* flocking);
	// BW1W120 0041b0f0 BW1M119 0116ea00
	virtual uint16_t GetPositionInFlock();
	// BW1W120 00419120 BW1M119 01172110
	virtual uint32_t FinishPouncing(Living* prey);
	// BW1W120 00418da0 BW1M119 01172b10
	virtual uint32_t IsHuntingTargetValid(Object* target);
	// BW1W120 00418fd0 BW1M119 01172660
	virtual uint32_t HuntingMoveToPosAbaondon();
	// BW1W120 004183c0 BW1M119 011735e0
	virtual ANIMAL_BEHAVIOUR_RESULT ReactToAnimalNeeds();
	// BW1W120 004184d0 BW1M119 011732e0
	virtual ANIMAL_BEHAVIOUR_RESULT ReactToAnimalFoodNeeds();
	// BW1W120 0041ad50 BW1M119 0116ec70
	virtual bool32_t LookForFoodPos(MapCoords* pos);
	// BW1W120 0041ad60 BW1M119 0116ec30
	virtual uint32_t LookForSleepPos(MapCoords* pos);
	// BW1W120 00417530 BW1M119 01137480
	virtual RESOURCE_TYPE GetResourceType() { return RESOURCE_TYPE_FOOD; }
	// BW1W120 00417540 BW1M119 011374c0
	virtual MESH_LIST GetMesh() const { return GetInfo()->DetailMeshes[DETAIL_LEVEL_NORMAL]; }
	// BW1W120 00417550 BW1M119 01137570
	virtual int GetDetailMesh(int detail) const { return GetInfo()->DetailMeshes[detail]; }
	// BW1W120 00417570 BW1M119 011375f0
	virtual bool32_t IsScriptState(unsigned long state) const
	{
		return GAnimalStateTableInfo::GetInfo()[state].IsScriptState;
	}
	// BW1W120 00417590 BW1M119 01137660
	virtual bool32_t IsScriptInterruptableState(unsigned long state) const
	{
		return GAnimalStateTableInfo::GetInfo()[state].IsScriptInterruptableState;
	}
	// BW1W120 004175b0 BW1M119 011376e0
	virtual bool32_t IAmABird() { return false; }
	// BW1W120 004175c0 BW1M119 01137710
	virtual uint8_t FollowObjectPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004175d0 BW1M119 01137760
	virtual uint8_t LookAtSpellPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004175e0 BW1M119 011377b0
	virtual uint8_t LookAtNiceSpellPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004175f0 BW1M119 01137800
	virtual uint8_t FollowSpellPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417600 BW1M119 01137850
	virtual uint8_t ReactToWoodPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417610 BW1M119 011378a0
	virtual uint8_t ReactToMagicTreePriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417620 BW1M119 01137900
	virtual uint8_t ReactToBallPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004203a0 BW1M119 0117f640
	virtual uint8_t ReactToFirePriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 00417630 BW1M119 01137950
	virtual uint8_t ReactToMagicShieldPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417640 BW1M119 011379b0
	virtual uint8_t ReactToCreatureGiftPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417650 BW1M119 01137a10
	virtual uint8_t ReactToNewBuildingPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417660 BW1M119 01137a70
	virtual uint8_t ReactToHandPickUpPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417670 BW1M119 01137ad0
	virtual uint8_t ReactToHandUsingTotemPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417680 BW1M119 01137b30
	virtual uint8_t ReactToObjectCrushedPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 00417690 BW1M119 01137b90
	virtual uint8_t ReactToFightPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004176a0 BW1M119 01137be0
	virtual uint8_t ReactToTeleportPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004176b0 BW1M119 01137c30
	virtual uint8_t ReactToHandPuttingStuffInStoragePitPriority(Reaction* reaction, Reaction* current_reaction)
	{
		return 0;
	}
	// BW1W120 004176c0 BW1M119 01137ca0
	virtual uint8_t ReactToDeathPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004176d0 BW1M119 01137cf0
	virtual uint8_t ReactToDroppedByHandPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004176e0 BW1M119 01137d50
	virtual uint8_t ReactToFaintingPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004176f0 BW1M119 01137da0
	virtual uint8_t ReactToConfusedPriority(Reaction* reaction, Reaction* current_reaction) { return 0; }
	// BW1W120 004203b0 BW1M119 0117f5c0
	virtual uint8_t ReactToFallingTreePriority(Reaction* reaction, Reaction* current_reaction);
	// BW1W120 00417700 BW1M119 01137df0
	virtual uint32_t ProcessBySpell(Spell* spell) { return ProcessFadeOut(); }
	// BW1W120 0041b420 BW1M119 0116e270
	virtual void CalculeLairPos();
	// BW1W120 004192e0 BW1M119 011720e0
	virtual void StartFadeOut(float time);
	// BW1W120 004192f0 BW1M119 011720a0
	virtual uint32_t ProcessFadeOut();
	// BW1W120 0041b1d0 BW1M119 010337b0
	virtual float GetTimeToBank();
	// BW1W120 0041b1e0 BW1M119 01022a10
	virtual float GetBankAngle(float speed, float angle);
	// BW1W120 00417710 BW1M119 01175ca0
	virtual uint32_t MoveAnimation() { return ANM_INVALID; }
	// BW1W120 00417720 BW1M119 01175ce0
	virtual uint32_t DyingAnimation() { return ANM_INVALID; }
	// BW1W120 00417730 BW1M119 01175d20
	virtual uint32_t DeadAnimation() { return ANM_INVALID; }
	// BW1W120 00417740 BW1M119 01175d60
	virtual uint32_t EatAnimation() { return ANM_INVALID; }
	// BW1W120 00417750 BW1M119 01175da0
	virtual uint32_t StartToEatAnimation() { return ANM_INVALID; }
	// BW1W120 00417760 BW1M119 01175de0
	virtual uint32_t FinishEatingAnimation() { return ANM_INVALID; }
	// BW1W120 00417770 BW1M119 01175e20
	virtual uint32_t SleepAnimation() { return ANM_INVALID; }
	// BW1W120 00417780 BW1M119 01137fe0
	virtual uint32_t StandAnimation() { return ANM_INVALID; }
	// BW1W120 00417790 BW1M119 01137e50
	virtual uint32_t LayDownAnimation() { return ANM_INVALID; }
	// BW1W120 004177a0 BW1M119 01137e90
	virtual uint32_t PounceAnimation() { return ANM_INVALID; }
	// BW1W120 004177b0 BW1M119 01137ed0
	virtual uint32_t HideAnimation() { return ANM_INVALID; }
	// BW1W120 004177c0 BW1M119 01137f10
	virtual uint32_t StalkAnimation() { return ANM_INVALID; }
	// BW1W120 004177d0 BW1M119 01137f50
	virtual uint32_t StandardAnimation() { return ANM_INVALID; }
	// BW1W120 004177e0 BW1M119 01175e60
	virtual uint32_t InHandAnimation() { return ANM_INVALID; }
	// BW1W120 004177f0 BW1M119 01175ea0
	virtual uint32_t LandedAnimation() { return ANM_INVALID; }
	// BW1W120 00417800 BW1M119 01175ee0
	virtual uint32_t ThrownAnimation() { return ANM_INVALID; }
	// BW1W120 00417810 BW1M119 0109e9f0
	virtual uint32_t DecideAnimation() { return StandAnimation(); }
	// BW1W120 00417820 BW1M119 01080b00
	virtual int CallIntoAnimationFunction(uint8_t state) { return ANM_INVALID; }
	// BW1W120 00417830 BW1M119 01080ab0
	virtual int CallOutofAnimationFunction(uint8_t state) { return ANM_INVALID; }
	// BW1W120 00417840 BW1M119 01138230
	virtual uint32_t GetCreatureBeliefType() { return CREATURE_BELIEF_TYPE_ANIMAL; }
	// BW1W120 00417850 BW1M119 01138270
	virtual uint32_t CheckSuitableEnvironment(const MapCoords& coords) { return ANIMAL_ENVIRONMENT_FULLY_SUITABLE; }
	// BW1W120 00417860 BW1M119 011382c0
	virtual uint32_t GetTastiness() { return OBJECT_TASTINESS_LIVING; }
	// BW1W120 00417870 BW1M119 01138300
	virtual bool32_t CanBeGivenToTown(Creature* creature) { return true; }
	// BW1W120 00417880 BW1M119 01051a00
	virtual bool32_t IsAnimal() { return true; }
	// BW1W120 00417890 BW1M119 011383c0
	virtual DEATH_REASON GetDeathReason() { return (DEATH_REASON)DeathReason; }
	// BW1W120 0041a3f0 BW1M119 0100eaf0
	virtual void SetNewWander(const MapCoords* centre, long min_dist, long max_dist);
	// BW1W120 0041acc0 BW1M119 0116eda0
	virtual int DecideWhatToDo();
	// BW1W120 0041a2b0 BW1M119 0107ec70
	virtual void SetStateSpeed();
	// BW1W120 0041b430 BW1M119 0116e200
	virtual bool32_t IsFinalState(uint8_t state);
	// BW1W120 00417fa0 BW1M119 01057730
	virtual ANIM_LIST GetAnimId();
	// BW1W120 0041a2c0 BW1M119 0107eba0
	virtual uint32_t CallExitStateFunction(uint8_t state);
	// BW1W120 0041a370 BW1M119 01078880
	virtual uint32_t CallEntryStateFunction(uint8_t current, uint8_t destination);
	// BW1W120 0041a310 BW1M119 01078350
	virtual uint32_t CallEntryStateFunction(uint8_t state);
	// BW1W120 0041b170 BW1M119 0116e880
	virtual bool32_t ExitReaction(uint8_t state);
	// BW1W120 0041b100 BW1M119 0116e930
	virtual bool32_t IsStateExitFunctionSameAs(unsigned long state) const;
	// BW1W120 0041b1c0 BW1M119 0116e740
	virtual void DebugShowTime(uint32_t turns, uint8_t state, uint8_t final_state);
	// BW1W120 00419bc0 BW1M119 01170ad0
	virtual bool32_t IsInterestedInFoodObject(Object* object);
	// BW1W120 0041a280 BW1M119 0116fe90
	virtual void ResetStateAfterReacting();
	// BW1W120 00420440 BW1M119 0117f3b0
	virtual void SetupReactToCreature(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 004204a0 BW1M119 0117f120
	virtual void SetupReactToFlyingObject(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 00420460 BW1M119 0117f330
	virtual void SetupReactToFire(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 00420480 BW1M119 0117f2b0
	virtual void SetupReactToFallingTree(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 00420410 BW1M119 0117f430
	virtual void SetupFleeFromPredator(GameThingWithPos* thing, Reaction* reaction);
	// BW1W120 0041bb00 BW1M119 0116d410
	virtual bool32_t IsChild();
	// BW1W120 00420550 BW1M119 0117edd0
	virtual void GetFleeingPositionFromMovingObject(MapCoords* pos, GameThingWithPos* object, float distance);
	// BW1W120 0041a240 BW1M119 0107eb10
	virtual uint8_t GetFinalState() const;
	// BW1W120 0041b210 BW1M119 010585e0
	virtual bool32_t IsPosValidForTurnAngle(const MapCoords& pos);

	// Static methods

	// BW1W120 00419c20 BW1M119 01170920
	static Animal* CreateFromType(const MapCoords& coords, const GAnimalInfo* info, Town* town, unsigned long age);
	// BW1W120 00419d10 BW1M119 01170710
	static Animal* CreateFromType(const MapCoords& coords, const GAnimalInfo* info, Town* town, Flock* flock,
	                              unsigned long age);
	// BW1W120 00419e00 BW1M119 01170570
	static Animal* CreateNewAnimal(const MapCoords& coords, const GAnimalInfo* info, unsigned long age);

	// Non-virtual methods

	// BW1W120 inlined BW1M119 0104d660
	const GAnimalInfo* GetInfo() const { return (const GAnimalInfo*)info; }
	// BW1W120 inlined BW1M119 inlined
	uint16_t GetTurnAngle() const;
	// BW1W120 inlined BW1M119 inlined
	int16_t GetHunger() const { return Hunger; }
	// BW1W120 00417900 BW1M119 01175150
	void SetToZero();
	// BW1W120 004179f0 BW1M119 0104edf0
	void CheckGrownUp();
	// BW1W120 00417a40 BW1M119 01174eb0
	void SetScaleForAge(uint32_t age);
	// BW1W120 00417b20 BW1M119 01174de0
	void InitialiseScale(uint32_t age);
	// BW1W120 00417ba0 BW1M119 01174b90
	void DeleteDependancys();
	// BW1W120 00417c20 BW1M119 01174b10
	void SetTownIfNearby(float radius);
	// BW1W120 00417c50 BW1M119 01174910
	void SetTown(Town* new_town);
	// BW1W120 00417e90 BW1M119 0104e9a0
	void Validate();
	// BW1W120 004181a0 BW1M119 01173cc0
	bool32_t SeekDrink();
	// BW1W120 00418210 BW1M119 01173b90
	bool32_t SeekBreed();
	// BW1W120 00418220 BW1M119 01081640
	void IncreaseBreed();
	// BW1W120 00418cd0 BW1M119 0107a090
	bool32_t InFieldOfView(const MapCoords& pos, long field_of_view);
	// BW1W120 00418d20 BW1M119 01172b60
	void SetupMoveToTarget(Object* target);
	// BW1W120 00419340 BW1M119 01171e60
	bool32_t TargetFoodInRange();
	// BW1W120 004193e0 BW1M119 01171d10
	int CheckForNeedsInSpiral(const MapCoords& pos, uint16_t max_distance);
	// BW1W120 00419490 BW1M119 011714e0
	bool32_t FindATargetInSpiral(const MapCoords& pos, uint16_t max_distance);
	// BW1W120 00419580 BW1M119 011712e0
	bool32_t CheckForNeedsAt(const MapCoords& pos);
	// BW1W120 004196d0 BW1M119 01171030
	bool32_t RecordBestFood(Object* food);
	// BW1W120 004198b0 BW1M119 01170ee0
	bool32_t FindGrazingPosition(const MapCoords& pos);
	// BW1W120 00419980 BW1M119 01034920
	bool32_t IsOnlyFlockMemberAtPos(const MapCoords& pos, ANIMAL_INFO type);
	// BW1W120 00419a60 BW1M119 01170d50
	void DebugText(bool32_t drawing);
	// BW1W120 0041a590 BW1M119 0116fb90
	long Fraction(long value, long numerator, long denominator);
	// BW1W120 0041a5b0 BW1M119 01007410
	bool32_t Accumulate(JustXZ* movement, JustXZ* step);
	// BW1W120 0041a660 BW1M119 010075b0
	long GetAccumulateRemaining(JustXZ* movement);
	// BW1W120 0041a690 BW1M119 01006420
	bool32_t LookForFlocksInSpiral(const MapCoords& coords, const GAnimalInfo* info, long max_dist, bool32_t can_flock);
	// BW1W120 0041a790 BW1M119 0116f470
	bool32_t LookForFlocksAtPos(const MapCoords& coords, const GAnimalInfo* info);
	// BW1W120 0041a8b0 BW1M119 01035660
	bool32_t LookForGrazePos(const MapCoords& coords, long max_dist, MapCoords* pos);
	// BW1W120 0041a980 BW1M119 010281b0
	bool32_t IsGrazingPos(const MapCoords& pos);
	// BW1W120 0041aa00 BW1M119 0116f0a0
	void ReleaseFromScript();
	// BW1W120 0041aad0 BW1M119 01007d40
	ANIMAL_BEHAVIOUR_RESULT KeepLeaderWithinDomain();
	// BW1W120 0041abb0 BW1M119 01089fb0
	ANIMAL_BEHAVIOUR_RESULT KeepFlockMemberWithinFlockArea();
	// BW1W120 0041ad40 BW1M119 null
	bool32_t UnreferencedEmptyFunction();
	// BW1W120 0041ad70 BW1M119 0101d760
	bool32_t CalculateFlockingMovement(JustXZ* movement);
	// BW1W120 0041b1f0 BW1M119 01034ef0
	void DebugShowText();
	// BW1W120 0041b9b0 BW1M119 0116d960
	bool32_t CallSaveStateFunction(GameOSFile& file, STATE_TYPE type);
	// BW1W120 0041ba20 BW1M119 0116d870
	bool32_t CallLoadStateFunction(GameOSFile& file, STATE_TYPE type);
	// BW1W120 0041ba90 BW1M119 0116d810
	void SaveStateFunction(GameOSFile& file);
	// BW1W120 0041baa0 BW1M119 0116d7b0
	void LoadStateFunction(GameOSFile& file);
#ifdef VERSION_BW1WCI
	// BW1WCI 0041c950 BW1MCI119 01182580
	bool32_t SaveScriptPos(GameOSFile& file);
	// BW1WCI 0041c9f0 BW1MCI119 01182470
	bool32_t LoadScriptPos(GameOSFile& file);
	// BW1WCI 0041c8e0 BW1MCI119 01182750
	uint32_t ScriptAnimation();
#endif

	// State-table handlers reached only through the villager/animal state
	// tables in GStates.cpp. The signature of each is fixed by the table
	// slot it is stored in.

	// EntryState slot
	// BW1W120 0041bab0 BW1M119 010a0590
	bool32_t EnterWandering(uint8_t current, uint8_t destination);
	// BW1W120 0041bac0 BW1M119 0116d720
	bool32_t EnterSleep(uint8_t current, uint8_t destination);
	// BW1W120 0041bad0 BW1M119 0116d6e0
	bool32_t EnterHideInLair(uint8_t current, uint8_t destination);
	// BW1W120 0041bae0 BW1M119 0116d6a0
	bool32_t EnterSeekFood(uint8_t current, uint8_t destination);

	// BW1W120 0055e400 BW1M119 0130e110
	Animal() { SetToZero(); }
	// BW1W120 00416eb0 BW1M119 01175200
	Animal(const MapCoords& coords, const GAnimalInfo* info, unsigned long age);

	// BW1W120 00d12108
	static AnimalStateTableEntry StateTable[ANIMAL_STATE_LAST_STATE];

	// BW1W120 inlined BW1M119 0100e9e0 (Black & White Support)
	static AnimalStateTableEntry* GetStateTable();
};

#endif /* BW1_DECOMP_ANIMAL_INCLUDED_H */
