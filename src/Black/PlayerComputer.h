#ifndef BW1_DECOMP_PLAYER_COMPUTER_INCLUDED_H
#define BW1_DECOMP_PLAYER_COMPUTER_INCLUDED_H

#include <chlasm/CreatureEnum.h> /* For enum CREATURE_TYPE */
#include <chlasm/Enum.h>         /* For enum MAGIC_TYPE */
#include <assert.h>              /* For static_assert */
#include <stddef.h>              /* For NULL */
#include <stdint.h>              /* For int8_t, uint32_t, uint8_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>   /* For class LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHListHead.h>     /* For struct LHListHead */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>     /* For struct LHListNode */
#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include "GameThing.h"           /* For struct GameThing */
#include "GameThingWithPos.h"    /* For struct GameThingWithPos */
#include "PlayerSubActionType.h" /* For enum PLAYER_SUB_ACTION */

// Forward Declares

enum PLAYER_ACTION;
enum PLAYER_DESIRE;
enum PLAYER_INTERACTS_WITH;

class Base;
class Creature;
class Object;
class WorshipSpellIcon;
class OneOffSpellSeed;
class LHOSFile;
class CPDesireNodeInfo;
class CPDesireNode;
class CPDecisionPlayer;
class GameThingWithPos;
class GComputerLookAndLearn;
class GComputerPlayerQueue;
class GComputerSeen;
class GComputerSpellCast;
class GPlayer;
class Scaffold;
class Spell;
class Town;
class Villager;
class PlayerActionState;
class PlayerSubAction;
class PlayerSubActionArgument;
class GameOSFile;

#define COMPUTER_PLAYER_SCRIPT_PAUSE_TIME   60.0f
#define COMPUTER_PLAYER_THOUGHT_DELAY_TURNS 30
#define COMPUTER_PLAYER_MIN_DESIRE          0.001f

#define COMPUTER_PLAYER_MIN_FIELD_DESIRE           0.1f
#define COMPUTER_PLAYER_FOOD_RATIO_BIAS            0.001f
#define COMPUTER_PLAYER_NEAR_RESOURCE_DISTANCE     250.0f
#define COMPUTER_PLAYER_REPAIR_LIFE_THRESHOLD      0.9f
#define COMPUTER_PLAYER_CHARGE_UP_MAX_DISTANCE     200.0f
#define COMPUTER_PLAYER_TAKE_VILLAGER_MIN_DISTANCE 50.0f
#define COMPUTER_PLAYER_TAKE_VILLAGER_HAND_SPEED   900.0f
#define COMPUTER_PLAYER_MIN_REST_DESIRE            0.2f
#define COMPUTER_PLAYER_SHIELD_DESIRE              1.0f
#define COMPUTER_PLAYER_PHYSICAL_SHIELD_DESIRE     0.9f
#define COMPUTER_PLAYER_SHIELD_RADIUS_SCALE        1.2f
#define COMPUTER_PLAYER_TAKE_VILLAGER_MIN_REST     0.25f
#define COMPUTER_PLAYER_TAKE_VILLAGER_MAX_DESIRE   0.75
#define COMPUTER_PLAYER_TOWN_DROP_RADIUS_SCALE     1.25
#define COMPUTER_PLAYER_CAST_SPELL_RADIUS_SCALE    1.5
#define COMPUTER_PLAYER_SPELL_CAST_LINE_HEIGHT     20.0f
#define COMPUTER_PLAYER_SPELL_MAX_TURNS_TO_CREATE  2000.0f
#define COMPUTER_PLAYER_LEASH_HEIGHT_SCALE         10.0f
#define COMPUTER_PLAYER_LEASH_DISTANCE             200.0f
#define COMPUTER_PLAYER_FOOD_SEARCH_CELLS          15
#define COMPUTER_PLAYER_WORSHIPPER_RATIO_MIN_COUNT 0.0001f
#define COMPUTER_PLAYER_ATTACK_MEMORY_TURNS        1200.0f
#define COMPUTER_PLAYER_MAX_RESOURCE_TO_TAKE       1000.0f
#define COMPUTER_PLAYER_MIN_RESOURCE_TO_TAKE       50.0f
#define COMPUTER_PLAYER_VILLAGER_SEARCH_CELLS      36
#define COMPUTER_PLAYER_TAKE_OVER_DISTANCE         250.0f
#define COMPUTER_PLAYER_MAX_DEFENCE                0.85
#define COMPUTER_PLAYER_SCAFFOLD_SEARCH_MARGIN     50.0f
#define COMPUTER_PLAYER_MAX_VILLAGERS_IN_ABODES    175
#define COMPUTER_PLAYER_MAX_CAST_REQUESTS          100.0f
#define COMPUTER_PLAYER_BREEDERS_PER_TOWN          2.0f
#define COMPUTER_PLAYER_DISCIPLE_RATIO_BIAS        0.001f
#define COMPUTER_PLAYER_THROW_SEARCH_RADIUS        250.0f
#define COMPUTER_PLAYER_THROW_MIN_SCORE            0.01f
#define COMPUTER_PLAYER_THROW_MIN_SEPARATION       30.0f
#define COMPUTER_PLAYER_DIRECT_PREFIX              "DIRECT"

#define PLAYER_ACTION_ESTIMATE_TIME_VERY_SHORT  0.1f
#define PLAYER_ACTION_ESTIMATE_TIME_FOR_GESTURE 8.0f
#define PLAYER_ACTION_LEASH_ATTACH_DISTANCE     30.0f
#define PLAYER_ACTION_NEAR_POS_STEP             1.4142f
#define PLAYER_ACTION_NEAR_OBJECT_STEP          1.41421f
#define PLAYER_ACTION_LONG_DISTANCE             300.0f
#define PLAYER_ACTION_MEDIUM_DISTANCE           100.0f
#define PLAYER_ACTION_LONG_STEP                 100.0f
#define PLAYER_ACTION_MEDIUM_STEP               10.0f
#define PLAYER_ACTION_REACH_DISTANCE            1.0f
#define PLAYER_ACTION_SAY_SECONDS               5.0f
#define PLAYER_ACTION_LEASH_SECONDS             2.0f
#define PLAYER_ACTION_HAND_HEIGHT_FACTOR        2.5f
#define PLAYER_ACTION_FEEDBACK_MIN_SECONDS      3.0f
#define PLAYER_ACTION_FEEDBACK_EXTRA_SECONDS    2.0f
#define PLAYER_ACTION_WAIT_SECONDS              60.0f
#define PLAYER_ACTION_LONG_JOURNEY              100.0f
#define PLAYER_ACTION_JOURNEY_SPEED_SCALE       1.5f
#define PLAYER_ACTION_JOURNEY_SPEED_VARIATION   0.4f
#define PLAYER_ACTION_CHARGE_SECONDS            5.0f
#define PLAYER_ACTION_CHANT_SECONDS             60.0f

class GComputerAttitudeToPlayer : public GameThing
{
public:
	float Attitude;

	// Override methods

	// BW1W120 0055e300 BW1M119 014ac400
	virtual char* GetDebugText() { return "ComputerAttitudeToPlayer:"; }
	// BW1W120 006587d0 BW1M119 014acfa0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00658830 BW1M119 014aceb0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055e2f0 BW1M119 014ac3b0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_GCOMPUTER_ATTITUDE_TO_PLAYER; }

	// BW1W120 0055e2d0 BW1M119 inlined
	GComputerAttitudeToPlayer() { Attitude = 1.0f; }

	// Non-virtual methods

	// BW1W120 00658890 BW1M119 null
	bool SaveAttitude(LHOSFile& file);
	// BW1W120 006588b0 BW1M119 null
	bool LoadAttitude(LHOSFile& file);
};

class GComputerPlayer;

typedef float (GComputerPlayer::*BestSpellToCastFunction)(MAGIC_TYPE type, const MapCoords& pos);

#define CP_DESIRE_NODE_MAX_CHILDREN 8

class CPDesireNodeInfo
{
public:
	char* Name;                                                       /* 0x8 */
	float (GComputerPlayer::*FindFunction)(CPDesireNode& node);       /* 0x18 */
	float (GComputerPlayer::*CheatFunction)(CPDesireNode& node);      /* 0x28 */
	bool32_t (GComputerPlayer::*PerformFunction)(CPDesireNode& node); /* 0x38 */
	float         IntensityMultiplier;
	float         SuppressionOnSuccess;
	float         SuppressionRecoveryFactor;
	unsigned long ProcessIntervalTurns;
	long          ChildIndices[CP_DESIRE_NODE_MAX_CHILDREN];

	// BW1W120 inlined BW1M119 014b31c0
	CPDesireNodeInfo(char* name, float (GComputerPlayer::*find_function)(CPDesireNode& node),
	                 float (GComputerPlayer::*cheat_function)(CPDesireNode& node),
	                 bool32_t (GComputerPlayer::*perform_function)(CPDesireNode& node), float intensity_multiplier,
	                 float suppression_on_success, float suppression_recovery_factor,
	                 unsigned long process_interval_turns, long child0 = -1, long child1 = -1, long child2 = -1,
	                 long child3 = -1, long child4 = -1, long child5 = -1, long child6 = -1, long child7 = -1)
	{
		Name = name;
		FindFunction = find_function;
		CheatFunction = cheat_function;
		PerformFunction = perform_function;
		IntensityMultiplier = intensity_multiplier;
		SuppressionOnSuccess = suppression_on_success;
		SuppressionRecoveryFactor = suppression_recovery_factor;
		ProcessIntervalTurns = process_interval_turns;
		ChildIndices[0] = child0;
		ChildIndices[1] = child1;
		ChildIndices[2] = child2;
		ChildIndices[3] = child3;
		ChildIndices[4] = child4;
		ChildIndices[5] = child5;
		ChildIndices[6] = child6;
		ChildIndices[7] = child7;
	}

	// Override methods

	// BW1W120 00655b70 BW1M119 014b2f20
	virtual int GetNumChildren();
};

enum COMPUTER_PLAYER_PROCESS_MODE
{
	COMPUTER_PLAYER_PROCESS_MODE_SIMPLE,
	COMPUTER_PLAYER_PROCESS_MODE_INTERRUPTIBLE,
};

class GComputerPlayer : public GameThingWithPos
{
public:
	GPlayer*                          Player;
	CPDecisionPlayer*                 DecisionPlayer;
	COMPUTER_PLAYER_PROCESS_MODE      ProcessMode; /* 0x30 */
	PlayerActionState*                ActionState;
	LHLinkedList<GComputerSpellCast*> SpellCasts;
	LHLinkedList<GComputerSeen*>      Seen;
	LHListHead<GComputerLookAndLearn> LookAndLearn;
	LHListHead<GComputerPlayerQueue>  Queue;
	float                             HandSpeed;                         /* 0x58 */
	float                             SeenRadius;                        /* 0x5c */
	uint32_t                          MaxSeen;                           /* 0x60 */
	bool32_t                          Initialised;                       /* 0x64 */
	uint32_t                          CastRequestCount[MAGIC_TYPE_LAST]; /* 0x68 */
	float                             MaxRequestedCastCost;              /* 0x110 */
	uint32_t                          ImpressiveMagicNeed;               /* 0x114 */
	uint32_t                          CompassionateMagicNeed;            /* 0x118 */
	uint32_t                          AggressiveMagicNeed;               /* 0x11c */
	uint8_t                           field_0x120[0x94];
	uint32_t                          NothingToDoTurn; /* 0x1b4 */
	bool32_t                          Active;
	bool32_t                          Paused;
	bool32_t                          DecisionsPaused;   /* 0x1c0 */
	bool32_t                          ProcessAllDesires; /* 0x1c4 */
	bool32_t                          WasBusy;           /* 0x1c8 */
	bool32_t                          HasProcessed;
	int8_t                            CreatureSizeMode;
	uint32_t                          field_0x1d4;
	GComputerAttitudeToPlayer*        AttitudeToPlayer[0x8];  /* 0x1d8 */
	bool                              PerformingForcedAction; /* 0x1f8 */

	// BW1W120 00656d40 BW1M119 014b0ad0
	GComputerPlayer(GPlayer* player, float hand_speed, float seen_radius, unsigned long max_seen);
	// BW1W120 00656e60 BW1M119 014b09b0
	void Init();
	// BW1W120 006572c0 BW1M119 014afe20
	void Reset();
	// BW1W120 006573c0 BW1M119 01091300
	void Draw();
	// BW1W120 00657420 BW1M119 01057350
	void NewProcess();
	// BW1W120 00658040 BW1M119 014ae0b0
	bool32_t GiveChildGameThingToGameThing(CPDesireNode& node);
	// BW1W120 00658110 BW1M119 014adf40
	bool32_t GiveChildObjectToRelevantObject(CPDesireNode& node);
	// BW1W120 006581d0 BW1M119 01070c50
	void ValidateLookAndLearn();
	// BW1W120 00658010 BW1M119 null
	void DropObjectInHand(CPDesireNode& node);
	// BW1W120 00658030 BW1M119 null
	void ClearCastRequested(MAGIC_TYPE type);
	// BW1W120 006583d0 BW1M119 null
	GComputerLookAndLearn* FindLookAndLearn(GameThing* object);
	// BW1W120 00658770 BW1M119 null
	void RequestCast(MAGIC_TYPE type);
	// BW1W120 006588f0 BW1M119 014acc50
	float GetMyCreaturesDesireToLearnSpell(MAGIC_TYPE magic_type);
	// BW1W120 00656c60 BW1M119 null
	float FindSeenSpellSeed(MAGIC_TYPE magic_type, OneOffSpellSeed** seed);
	// BW1W120 006588d0 BW1M119 014ace40
	void OnEndOfClearMap();
	// BW1W120 00657060 BW1M119 014b03b0
	void InGameInit();
	// BW1W120 006573d0 BW1M119 inlined
	void fn_006573D0();
	// BW1W120 006573e0 BW1M119 inlined
	void ProcessActionState();
	// BW1W120 00657d90 BW1M119 014ae4b0
	void ProcessSeen();
	// BW1W120 006589f0 BW1M119 014acaf0
	void ProcessLeashes();
	// BW1W120 00658b70 BW1M119 014ac610
	bool IsGameInPause();
	// BW1W120 00665c70 BW1M119 01070b00
	void ValidateSpells();
	// BW1W120 00658020 BW1M119 014ae250
	void SetCastRequested(MAGIC_TYPE type);
	// BW1W120 00658700 BW1M119 014ad1f0
	float CastEffectivenessAtPos(const MapCoords& pos, MAGIC_TYPE type);

	// Override methods

	// BW1W120 00656f20 BW1M119 014b06a0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0055e3b0 BW1M119 0149d0b0
	virtual GPlayer* GetPlayer() { return Player; }
	// BW1W120 0055e380 BW1M119 014b3440
	virtual char* GetDebugText() { return "GComputerPlayer:"; }
	// BW1W120 006579a0 BW1M119 014ae9d0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00657640 BW1M119 014af650
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055e370 BW1M119 014b3400
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_GCOMPUTER_PLAYER; }
	// BW1W120 00657cd0 BW1M119 014ae8f0
	virtual void SaveExtraData(GameOSFile& file);
	// BW1W120 0055e390 BW1M119 014b3480
	virtual void SetSpeedInMetres(float speed_in_metres, bool32_t scale_speed) { SetSpeed(speed_in_metres); }
	// BW1W120 0055e3a0 BW1M119 014b34e0
	virtual const char* GetText() { return GetDebugText(); }
	// BW1W120 0055e3c0 BW1M119 014b3540
	virtual bool32_t IsComputerPlayer() { return true; }
	// BW1W120 006587b0 BW1M119 014ad090
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();

	// BW1W120 inlined BW1M119 inlined
	GComputerPlayer()
	{
		Player = NULL;
		DecisionPlayer = NULL;
		ActionState = NULL;
		CreatureSizeMode = -1;
	}

	// Non-virtual methods

	// BW1W120 00657fe0 BW1M119 010572a0
	MapCoords GetHandPos();
	// BW1W120 00658510 BW1M119 014ad590
	void ForceComputerPlayerToMoveToPointAndPause(LHPoint& point, float hand_speed);
	// BW1W120 006583f0 BW1M119 inlined
	void SetSpeed(float speed);
	// BW1W120 00658410 BW1M119 014ad840
	void ForceComputerPlayerToPointAndPause(LHPoint& point);
	// BW1W120 00658490 BW1M119 014ad6f0
	void ForceComputerPlayerToPointAndPauseDirectY(LHPoint& point);
	// BW1W120 00658590 BW1M119 014ad420
	void ForceComputerPlayerToMoveToPointAndPauseDirectYInterpolation(LHPoint& point, float hand_speed);
	// BW1W120 00658610 BW1M119 014ad3d0
	void Pause(bool32_t paused);
	// BW1W120 006587c0 BW1M119 inlined
	void ClearAction();
	// BW1W120 00658b30 BW1M119 014ac700
	void ClearActionAndQueue();

	// BW1W120 0065ba40 BW1M119 014b5d40
	void CreateCreatureFromFile(CREATURE_TYPE type, const MapCoords& coords, char* file_name);
	// BW1W120 00658230 BW1M119 014adbd0
	bool32_t ValidateObject(bool32_t valid, char* failure_text);
	// BW1W120 00658bc0 BW1M119 014ac450
	float GetDesireToUseCreature();
	// BW1W120 00664790 BW1M119 014c4dd0
	bool32_t DirectPerformPickupAndDropObject(CPDesireNode& node);
	// BW1W120 00664b50 BW1M119 014c6e60
	float FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayer(CPDesireNode& node);
	// BW1W120 00664d30 BW1M119 014c6dd0
	bool32_t ThrowSomethingAtPlayer(CPDesireNode& node);
	// BW1W120 00664d50 BW1M119 014c6d50
	float FindPlayerToGiveToAndReturnHowSensibleToGivePlayer(CPDesireNode& node);
	// BW1W120 00664d60 BW1M119 014c6cd0
	float FindPlayerToTalkToAndReturnHowSensibleToTalkToPlayer(CPDesireNode& node);
	// BW1W120 00664d70 BW1M119 014c6c50
	float FindPlayerToThrowToAndReturnHowSensibleToThrowToPlayer(CPDesireNode& node);
	// BW1W120 00664da0 BW1M119 014c6b20
	float FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnSuperiorCreature(CPDesireNode& node);
	// BW1W120 00664e10 BW1M119 014c6a80
	float FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnNumberOfSpells(CPDesireNode& node);
	// BW1W120 00664e20 BW1M119 014c68a0
	float FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnNumberOfWorshippers(CPDesireNode& node);
	// BW1W120 00664fa0 BW1M119 015e1690
	float FindOtherPlayerAndReturnHowMuchStuffHeIsThrowingAtMe(CPDesireNode& node);
	// BW1W120 00665030 BW1M119 015e1610
	float FindOtherPlayerAndReturnHowMuchAggressiveMagicHeIsChuckingAtMe(CPDesireNode& node);
	// BW1W120 00665040 BW1M119 015e13c0
	float FindOtherCreatureAndReturnHowAggressiveAndNear(CPDesireNode& node);
	// BW1W120 00665200 BW1M119 015e1270
	float FindSpellIconAndReturnHowMuchMannaForPhysicalShieldSpell(CPDesireNode& node);
	// BW1W120 00665290 BW1M119 015e1040
	float FindThingToThrowAtTownAndReturnNearnessAndSizeOfObject(CPDesireNode& node);
	// BW1W120 00665500 BW1M119 015e0c00
	float FindThingToThrowAndReturnNearnessAndSizeOfObject(CPDesireNode& node);
	// BW1W120 00665660 BW1M119 015e08b0
	bool32_t CastShieldToProtect(CPDesireNode& node);
	// BW1W120 00665870 BW1M119 015e0840
	bool32_t UseCreatureAsDiversionAgainstPlayer(CPDesireNode& node);
	// BW1W120 00665880 BW1M119 015e0660
	bool32_t ThrowRockAtCreature(CPDesireNode& node);
	// BW1W120 00665a00 BW1M119 014c8ed0
	bool32_t CastSpellOnObject(CPDesireNode& node);
	// BW1W120 00666850 BW1M119 014c7700
	float FindSpellIconAndReturnDesireToCast(BestSpellToCastFunction best_spell, const MapCoords& pos,
	                                         WorshipSpellIcon** icon);
	// BW1W120 00666820 BW1M119 014c7870
	float FindSpellIconAndReturnDesireToCast(CPDesireNode& node, MAGIC_TYPE type, const MapCoords& pos);
	// BW1W120 00667440 BW1M119 null
	float FindSpellIconAndReturnDesireToCast(CPDesireNode& node, MAGIC_TYPE type);
	// BW1W120 00664a50 BW1M119 014c7170
	float GetSpellAvailableTimeDesireAndIcon(MAGIC_TYPE type, WorshipSpellIcon** icon);
	// BW1W120 00664910 BW1M119 null
	float GetSpellChargeDesireAndIcon(MAGIC_TYPE type, WorshipSpellIcon** icon);
	// BW1W120 00664c20 BW1M119 null
	GPlayer* FindPlayerWithBestAttitude(CPDesireNode& node);
	// BW1W120 00664c90 BW1M119 null
	Object* FindFoodNearHand(CPDesireNode& node);
	// BW1W120 00664d80 BW1M119 null
	bool32_t fn_00664D80(CPDesireNode& node);
	// BW1W120 00664d90 BW1M119 null
	bool32_t fn_00664D90(CPDesireNode& node);
	// BW1W120 00665cf0 BW1M119 014c8a90
	void AddSpellCast(Spell* spell);
	// BW1W120 006669d0 BW1M119 014c7410
	void ConsiderTeachingCreatureSpell(MAGIC_TYPE type);

	// BW1W120 00658ff0 BW1M119 null
	Creature* GetMyCreature(CPDesireNode& node);
	// BW1W120 00659000 BW1M119 014bae40
	float FindMyCreatureAndReturnHowSensibleToInteractWith(CPDesireNode& node);
	// BW1W120 00659040 BW1M119 014bad90
	float FindMyCreatureAndReturnHowHungryIsCreature(CPDesireNode& node);
	// BW1W120 00659070 BW1M119 014bace0
	float FindMyCreatureAndReturnHowThirstyIsCreature(CPDesireNode& node);
	// BW1W120 006590a0 BW1M119 014bac30
	float FindMyCreatureAndReturnHowTiredIsCreature(CPDesireNode& node);
	// BW1W120 006590d0 BW1M119 014bab70
	float FindMyCreatureAndReturnHowMuchCreatureNeedsToGoHome(CPDesireNode& node);
	// BW1W120 00659100 BW1M119 014baab0
	float FindMyCreatureAndReturnHowColdIsCreature(CPDesireNode& node);
	// BW1W120 00659140 BW1M119 014ba9f0
	float FindMyCreatureAndReturnHowHotIsCreature(CPDesireNode& node);
	// BW1W120 00659180 BW1M119 014ba910
	float FindMyCreatureAndReturnHowImportantToTeachNormalAction(CPDesireNode& node);
	// BW1W120 006591c0 BW1M119 014ba7f0
	float FindMyCreatureAndReturnHowImportantToTeachAggressiveMagic(CPDesireNode& node);
	// BW1W120 00659250 BW1M119 014ba6d0
	float FindMyCreatureAndReturnHowImportantToTeachCompassionateMagic(CPDesireNode& node);
	// BW1W120 006592e0 BW1M119 014ba5b0
	float FindMyCreatureAndReturnHowImportantToTeachImpressiveMagic(CPDesireNode& node);
	// BW1W120 00659370 BW1M119 014ba4d0
	float FindMyCreatureAndReturnHowSensibleToPlayfullyThrowFoodAtCreature(CPDesireNode& node);
	// BW1W120 006593b0 BW1M119 014ba400
	float FindMyCreatureAndReturnHowSensibleToPlayfullySlapCreature(CPDesireNode& node);
	// BW1W120 006593f0 BW1M119 014ba330
	float FindMyCreatureAndReturnHowSensibleToPlayfullyStrokeCreature(CPDesireNode& node);
	// BW1W120 00659430 BW1M119 014ba250
	float FindMyCreatureAndReturnHowSensibleToPlayfullyLeashCreature(CPDesireNode& node);
	// BW1W120 00659480 BW1M119 014ba170
	float FindMyCreatureAndReturnHowSensibleToPlayfullyCastSpellAtCreature(CPDesireNode& node);
	// BW1W120 006594c0 BW1M119 014ba060
	float FindMyCreatureAndReturnHowStarvingIsCreature(CPDesireNode& node);
	// BW1W120 00659540 BW1M119 014b9f60
	float FindMyCreatureAndReturnHowDamagedIsCreature(CPDesireNode& node);
	// BW1W120 00659590 BW1M119 014b9e90
	float FindMyCreatureAndReturnHowIllIsCreature(CPDesireNode& node);
	// BW1W120 006595d0 BW1M119 014b9e00
	float FindObjectLeashIsAttachedToAndReturnHowSensibleToLeashCreatureTo(CPDesireNode& node);
	// BW1W120 006595e0 BW1M119 014b9d70
	float FindMyCreatureAndReturnHowSensibleToUseCreatureToHelpTown(CPDesireNode& node);
	// BW1W120 006595f0 BW1M119 014b9c10
	float FindMyCreatureAndReturnHowSensibleToUseCreatureToImpressTown(CPDesireNode& node);
	// BW1W120 00659680 BW1M119 014b9b70
	float FindMyCreatureAndReturnHowSensibleToUseCreatureToDestroyTown(CPDesireNode& node);
	// BW1W120 00659690 BW1M119 014b9a50
	float FindMyCreatureAndReturnHowSensibleToUseCreatureToAttackCreature(CPDesireNode& node);
	// BW1W120 00659700 BW1M119 014b98d0
	float FindSpellIconAndReturnHowMuchMannaForAggressiveCreatureSpell(CPDesireNode& node);
	// BW1W120 00659800 BW1M119 014b9810
	float BestAggressiveCreatureSpellToCast(MAGIC_TYPE type, const MapCoords& pos);
	// BW1W120 00659830 BW1M119 014b9670
	float FindSpellIconAndReturnHowMuchMannaForImpressiveSpell(CPDesireNode& node);
	// BW1W120 00659940 BW1M119 014b95e0
	float BestImpressiveSpellToCast(MAGIC_TYPE type, const MapCoords& pos);
	// BW1W120 00659960 BW1M119 014b9500
	float FindSpellIconAndReturnHowMuchMannaForCompassionateSpell(CPDesireNode& node);
	// BW1W120 006599b0 BW1M119 014b9440
	float BestCompassionateSpellToCast(MAGIC_TYPE type, const MapCoords& pos);
	// BW1W120 006599e0 BW1M119 014b9380
	float FindSpellIconAndReturnHowMuchMannaForHealSpell(CPDesireNode& node);

	// BW1W120 006581c0 BW1M119 014adee0
	void AddLookAndLearn(CPDesireNode* node, GameThing* object, float& value, int count, unsigned long time);
	// BW1W120 00658aa0 BW1M119 014ac990
	bool ActionPickupObject(GameThingWithPos* object);
	// BW1W120 00659a00 BW1M119 014b91f0
	bool32_t GiveObjectToCreature(CPDesireNode& node);
	// BW1W120 00659ad0 BW1M119 014b8f00
	bool32_t CastFoodForMyCreature(CPDesireNode& node);
	// BW1W120 00659c90 BW1M119 014b8c10
	bool32_t MakeCreatureDrink(CPDesireNode& node);
	// BW1W120 00659e60 BW1M119 014b8910
	bool32_t RestoreMyCreatureHealth(CPDesireNode& node);
	// BW1W120 0065a020 BW1M119 014b8650
	bool32_t MakeCreatureSleep(CPDesireNode& node);
	// BW1W120 0065a1c0 BW1M119 014b8390
	bool32_t SendCreatureHome(CPDesireNode& node);
	// BW1W120 0065a370 BW1M119 014b81a0
	bool32_t MoveCreatureToWarmerArea(CPDesireNode& node);
	// BW1W120 0065a470 BW1M119 014b7fb0
	bool32_t MoveCreatureToCoolerArea(CPDesireNode& node);
	// BW1W120 0065a570 BW1M119 014b7ca0
	bool32_t TeachCreatureNormalAction(CPDesireNode& node);
	// BW1W120 0065a6d0 BW1M119 014b7a10
	bool32_t TeachCreatureAggressiveMagic(CPDesireNode& node);
	// BW1W120 0065a7f0 BW1M119 014b7780
	bool32_t TeachCreatureCompassionateMagic(CPDesireNode& node);
	// BW1W120 0065a900 BW1M119 014b74f0
	bool32_t TeachCreatureImpressiveMagic(CPDesireNode& node);
	// BW1W120 0065aa20 BW1M119 014b70e0
	bool32_t ThrowFoodAtCreature(CPDesireNode& node);
	// BW1W120 0065ad40 BW1M119 014b6f50
	bool32_t SlapCreature(CPDesireNode& node);
	// BW1W120 0065ae00 BW1M119 014b6db0
	bool32_t StrokeCreature(CPDesireNode& node);
	// BW1W120 0065aec0 BW1M119 014b6ae0
	bool32_t AttachLeashFromCreatureToObject(CPDesireNode& node);
	// BW1W120 0065b070 BW1M119 014b6760
	bool32_t CastSpellOnMyCreatureForALaugh(CPDesireNode& node);
	// BW1W120 0065b2a0 BW1M119 014b6700
	bool32_t RestoreMyCreatureFromIllness(CPDesireNode& node);
	// BW1W120 0065b2b0 BW1M119 inlined
	bool32_t AddSubActionsToTeachCreature(Creature* creature, GameThingWithPos* object,
	                                      CREATURE_ACTION_LEARNING_TYPE type, unsigned long action);
	// BW1W120 0065b380 BW1M119 014b6560
	bool32_t AddSubActionsToTeachCreatureNormalAction(Creature* creature, GameThingWithPos* object,
	                                                  unsigned long action);
	// BW1W120 0065b4b0 BW1M119 014b61a0
	bool32_t AddSubActionsToTeachCreatureMagicAction(Creature* creature, GameThingWithPos* object,
	                                                 unsigned long action);
	// BW1W120 0065b6c0 BW1M119 null
	bool32_t UnreferencedEmptyTeachFunction1(Creature* creature);
	// BW1W120 0065b6d0 BW1M119 null
	bool32_t AddSubActionsToThrowTreeNearCreature(Creature* creature);
	// BW1W120 0065b7d0 BW1M119 null
	bool32_t AddSubActionsToThrowTreeAtCreature(Creature* creature);
	// BW1W120 0065b880 BW1M119 null
	bool32_t UnreferencedEmptyTeachFunction2(Creature* creature);
	// BW1W120 0065b890 BW1M119 null
	bool32_t UnreferencedEmptyTeachFunction3(Creature* creature);
	// BW1W120 0065b8a0 BW1M119 null
	bool32_t UnreferencedEmptyTeachFunction4(Creature* creature);
	// BW1W120 0065b8b0 BW1M119 null
	bool32_t UnreferencedEmptyTeachFunction5(Creature* creature);
	// BW1W120 0065b8c0 BW1M119 null
	bool32_t UnreferencedEmptyTeachFunction6(Creature* creature);
	// BW1W120 0065b8d0 BW1M119 014b5f60
	bool32_t AddSubActionsToTeachCreatureToUseTotem(Creature* creature);
	// BW1W120 0065ba10 BW1M119 null
	bool32_t UnreferencedEmptyTeachFunction7(Creature* creature);
	// BW1W120 0065ba20 BW1M119 null
	bool32_t UnreferencedEmptyTeachFunction8(Creature* creature);
	// BW1W120 0065ba30 BW1M119 null
	bool32_t UnreferencedEmptyTeachFunction9(Creature* creature);

	// BW1W120 0065bcb0 BW1M119 014b5c90
	Creature* GetCreature();

	// BW1W120 0065bdf0 BW1M119 014b5970
	float FindMyCreatureAndReturnNearnessAndAvailabilityOfCreature(CPDesireNode& node);
	// BW1W120 0065be90 BW1M119 014b5610
	bool32_t ForceCreatureToHelpTown(CPDesireNode& node);
	// BW1W120 0065c0c0 BW1M119 014b51c0
	bool32_t ForceCreatureToHelpTownBuild(CPDesireNode& node);
	// BW1W120 0065c370 BW1M119 014b4dc0
	bool32_t ForceCreatureToImpressTown(CPDesireNode& node);
	// BW1W120 0065c5e0 BW1M119 014b4ab0
	bool32_t ForceCreatureToAttackTown(CPDesireNode& node);
	// BW1W120 0065c7b0 BW1M119 014b49d0
	bool32_t IsCreatureAttachedToObject(GameThingWithPos* object);
	// BW1W120 0065c800 BW1M119 014b4760
	bool32_t ForceCreatureToAttackCreature(CPDesireNode& node);
	// BW1W120 0065c960 BW1M119 014b4630
	bool32_t ForceCreatureToDefendTown(CPDesireNode& node);
	// BW1W120 0065ca10 BW1M119 014b42e0
	bool32_t AttackCreatureWithSpells(CPDesireNode& node);
	// BW1W120 0065cc50 BW1M119 014b40e0
	bool32_t ThrowDestructiveObjectAtTown(CPDesireNode& node);
	// BW1W120 0065cd60 BW1M119 014b3d90
	bool32_t ImpressTownWithSpells(CPDesireNode& node);
	// BW1W120 0065cf50 BW1M119 014b3b50
	bool32_t ThrowObjectToImpressTown(CPDesireNode& node);
	// BW1W120 0065d0d0 BW1M119 014b39c0
	float FindOtherCreatureAndReturnHowSensibleToAttack(CPDesireNode& node);
	// BW1W120 0065d1c0 BW1M119 014b3940
	float GetHeightOfCreatureIgnoringShrinkingNearCitadel(Creature& creature);
	// BW1W120 0065d1e0 BW1M119 014b37b0
	float GetMyCreaturesDesireGotoObject(Object* object, bool same_town_counts);
	// BW1W120 0065d2c0 BW1M119 014b3720
	float MaxDistanceToAttackOtherCreature();
	// BW1W120 0065d2e0 BW1M119 014b3690
	GameThingWithPos* GetObjectCreatureLeashedTo();
	// BW1W120 0065d3c0 BW1M119 015e0560
	float CheatFindAnyOldTown(CPDesireNode& node);
	// BW1W120 0065d470 BW1M119 015e0400
	float CheatFindAnyOldTownToTakeOver(CPDesireNode& node);
	// BW1W120 0065d550 BW1M119 015e0330
	float CheatFindAnyOldPlayer(CPDesireNode& node);
	// BW1W120 0065d5b0 BW1M119 015e0290
	float CheatFindMyCreature(CPDesireNode& node);
	// BW1W120 0065d5e0 BW1M119 015e0160
	float CheatFindAnyOldWorshipSite(CPDesireNode& node);
	// BW1W120 0065d6b0 BW1M119 015e0070
	float CheatFindAnyOldOtherCreature(CPDesireNode& node);
	// BW1W120 0065d720 BW1M119 015dff80
	float CheatFindAnyOldSpellIcon(CPDesireNode& node);
	// BW1W120 0065d790 BW1M119 015dfea0
	float CheatFindAnyOldField(CPDesireNode& node);
	// BW1W120 0065d7f0 BW1M119 015dfdc0
	float CheatFindAnyOldFishFarm(CPDesireNode& node);
	// BW1W120 0065d850 BW1M119 015dfd50
	float CheatFindAnyOldFoodPotFromOtherTown(CPDesireNode& node);
	// BW1W120 0065d860 BW1M119 015dfc40
	float CheatFindAnyOldTree(CPDesireNode& node);
	// BW1W120 0065d8c0 BW1M119 015dfbd0
	float CheatFindAnyOldWoodPotFromOtherTown(CPDesireNode& node);
	// BW1W120 0065d8d0 BW1M119 015dfb00
	float CheatFindAnyOldVillager(CPDesireNode& node);
	// BW1W120 0065d930 BW1M119 015dfa10
	float CheatFindAnyOldThingToThrow(CPDesireNode& node);
	// BW1W120 0065d990 BW1M119 015df8a0
	float CheatFindAnyOldAggressiveSpellIcon(CPDesireNode& node);
	// BW1W120 0065da40 BW1M119 015df770
	float CheatFindAnyOldImpressiveSpellIcon(CPDesireNode& node);
	// BW1W120 0065dac0 BW1M119 015df6f0
	float CheatFindAnyObjectToAttachLeashTo(CPDesireNode& node);
	// BW1W120 0065dad0 BW1M119 015df5d0
	float CheatFindAnyOldAbode(CPDesireNode& node);
	// BW1W120 00664b40 BW1M119 014c6fe0
	float FindPlayerToDefeatAndReturnHowSensibleToDefeat(CPDesireNode& node);
	// BW1W120 006642b0 BW1M119 014c5ba0
	bool LoadPersonalltyTree(char* file_name);
	// BW1W120 00664000 BW1M119 014c6210
	bool SetPersonality(char* name, float value);
	// BW1W120 00664040 BW1M119 014c6140
	bool SetSuppression(char* name, float value);
	// BW1W120 00664240 BW1M119 014c5c70
	bool SavePersonalltyTree(char* file_name);
	// BW1W120 00663bb0 BW1M119 014c6820
	bool32_t QueueAction(char* action, GameThing* object, GameThing* target);
	// BW1W120 00663be0 BW1M119 014c66a0
	bool ForceAction(char* action, GameThing* object, GameThing* target, float desire);
	// BW1W120 00663cb0 BW1M119 null
	bool ForceAction(char* action, GameThing* object, float value, float desire);
	// BW1W120 00663cf0 BW1M119 null
	bool ForceAction(char* action, GameThing* object, LHPoint point, float desire);
	// BW1W120 00663d40 BW1M119 null
	bool ForceAction(char* action, GameThing* object, MAGIC_TYPE magic_type, float desire);
	// BW1W120 00664b00 BW1M119 014c70e0
	float GetAttitudeToPlayer(GPlayer* player);
	// BW1W120 00664b20 BW1M119 014c7050
	void SetAttitudeToPlayer(GPlayer* player, float attitude);
	// BW1W120 00657f30 BW1M119 014ae430
	float GetDesireDistanceModifier(float distance, float max_distance);
	// BW1W120 00657f50 BW1M119 014ae360
	float GetDesireDistanceModifier(GameThingWithPos* object);
	// BW1W120 00657f90 BW1M119 null
	float GetDesireDistanceModifier(const MapCoords& pos);
	// BW1W120 00657fd0 BW1M119 014ae2f0
	float GetMaxDistance();
	// BW1W120 inlined BW1M119 inlined
	float GetHandSpeed() { return HandSpeed; }
	// BW1W120 00658630 BW1M119 014ad270
	float ActionEffectivenessAtPos(const MapCoords& pos);
	// BW1W120 00658710 BW1M119 014ad0e0
	float ThrowEffectivenessAtPos(const MapCoords& target, MapCoords& pos);
#ifndef VERSION_BW1W100
	// BW1W120 00665420 BW1M119 null
	float DesireToThrowObjectToDamageTown(Object* object);
#endif
	// BW1W120 00665460 BW1M119 015e0f50
	float DesireToThrowObjectToDamageCreature(Object* object);
	// BW1W120 006654b0 BW1M119 015e0e60
	float DesireToThrowObjectToImpress(Object* object);
	// BW1W120 00665d40 BW1M119 014c88d0
	bool IsSpellAtPos(const MapCoords& pos, MAGIC_TYPE type, float radius);
	// BW1W120 00665dd0 BW1M119 014c8670
	bool CastSpellFromGestureOrIcon(WorshipSpellIcon* icon);
	// BW1W120 00665fc0 BW1M119 014c7f20
	bool CastSpell(Object* object, WorshipSpellIcon* icon, float amount);
	// BW1W120 00666410 BW1M119 014c7930
	bool CastSpell(const MapCoords& pos, WorshipSpellIcon* icon, float amount);
	// BW1W120 006668f0 BW1M119 014c7550
	float FindSpellIconAndReturnDesireToCast(MAGIC_TYPE type, const MapCoords& pos, WorshipSpellIcon** icon);
	// BW1W120 00666ae0 BW1M119 014d1340
	float FindTownThatHasBeedAttacked(GPlayer** attacker, Town** town);
	// BW1W120 00667140 BW1M119 014d07b0
	float FindOtherTownToGetResourceFrom(CPDesireNode& node, TOWN_DESIRE_INFO desire_type);
	// BW1W120 00668510 BW1M119 014ce5a0
	bool32_t GetVillagersDesireToBePickedUp(Villager* villager, float& distance);
	// BW1W120 00669580 BW1M119 014cc4f0
	float FindScaffoldAndDesireToUse(Scaffold** scaffold);
	// BW1W120 00668e20 BW1M119 014cd370
	float FindBestTownToTakeOver(GPlayer* player, Town** best_town);
	// BW1W120 00666c50 BW1M119 014d11f0
	float FindTownToLookAfterAndReturnHowMuchTownNeedsFood(CPDesireNode& node);
	// BW1W120 00666cf0 BW1M119 014d0f00
	float FindTreeAndReturnWoodDesireAndNearness(CPDesireNode& node);
	// BW1W120 00666eb0 BW1M119 014d0de0
	float FindTownToLookAfterAndReturnHowMuchTownNeedsWood(CPDesireNode& node);
	// BW1W120 00666f20 BW1M119 014d0c80
	float FindFieldAndReturnHowNearIsField(CPDesireNode& node);
	// BW1W120 00667030 BW1M119 014d0b30
	float FindFishFarmAndReturnHowNearIsFishFarm(CPDesireNode& node);
	// BW1W120 00667120 BW1M119 014d0a90
	float FindPotOfOtherTownAndReturnOneMinusHowMuchTownDesiresFood(CPDesireNode& node);
	// BW1W120 00667130 BW1M119 014d09f0
	float FindPotOfOtherTownAndReturnOneMinusHowMuchTownDesiresWood(CPDesireNode& node);
	// BW1W120 006672e0 BW1M119 014d0630
	float FindSpellIconAndReturnHowMuchMannaForFoodSpell(CPDesireNode& node);
	// BW1W120 00667360 BW1M119 014d0460
	float FindSpellIconAndReturnHowMuchMannaForWoodSpell(CPDesireNode& node);
	// BW1W120 00667460 BW1M119 014d0280
	bool32_t GiveObjectToStoragePit(CPDesireNode& node);
	// BW1W120 00667560 BW1M119 014cffa0
	bool32_t GetFoodFromOtherTownForStoragePit(CPDesireNode& node);
	// BW1W120 00667730 BW1M119 014cfd10
	bool32_t GetFoodFromOtherTownForObject(CPDesireNode& node);
	// BW1W120 006678c0 BW1M119 014cfb80
	bool32_t CastSpellInStoragePit(CPDesireNode& node);
	// BW1W120 006679a0 BW1M119 014cf900
	bool32_t RaiseTotemInTown(CPDesireNode& node);
	// BW1W120 00667b20 BW1M119 014cf7d0
	float FindWorshipSiteAndReturnHowHungryIsWorshipSite(CPDesireNode& node);
	// BW1W120 00667bb0 BW1M119 014cf660
	bool32_t GiveObjectToWorshipSite(CPDesireNode& node);
	// BW1W120 00667c90 BW1M119 014cf410
	float FindBuildingSiteAndReturnHowMuchBuildingSiteNeedsWood(CPDesireNode& node);
	// BW1W120 00667e20 BW1M119 014cf1a0
	float FindBuildingSiteAndReturnHowMuchBuildingSiteNeedsWorkers(CPDesireNode& node);
	// BW1W120 00667fc0 BW1M119 014cefb0
	bool32_t GiveObjectToBuildingSite(CPDesireNode& node);
	// BW1W120 006680f0 BW1M119 014ced80
	bool32_t GiveWoodToBuildingSite(CPDesireNode& node);
	// BW1W120 00668210 BW1M119 014ceaa0
	bool32_t DropObjectByObject(CPDesireNode& node);
	// BW1W120 006683d0 BW1M119 014ce960
	bool32_t CastSpellOnWorshipSite(CPDesireNode& node);
	// BW1W120 00668480 BW1M119 014ce7f0
	bool32_t CastSpellOnBuildingSite(CPDesireNode& node);
	// BW1W120 00668650 BW1M119 014ce360
	float FindFreeVillagerInTownAndReturnDesireToPickup(CPDesireNode& node);
	// BW1W120 00668790 BW1M119 014ce130
	float FindFreeBreederInTownAndReturnDesireToPickup(CPDesireNode& node);
	// BW1W120 00668900 BW1M119 014cdfb0
	float FindFreeVillagerInAreaAndReturnDesireToPickup(CPDesireNode& node);
	// BW1W120 006689c0 BW1M119 014cde80
	float FindTownToDefendAndReturnHowMuchTownNeedsDefending(CPDesireNode& node);
	// BW1W120 00668a50 BW1M119 014cdcd0
	float FindSpellIconAndReturnHowMuchMannaForShieldSpell(CPDesireNode& node);
	// BW1W120 00668b30 BW1M119 014cdb10
	bool32_t CastShieldOnTownObject(CPDesireNode& node);
	// BW1W120 00668c30 BW1M119 014cd980
	bool32_t CastShieldOnObject(CPDesireNode& node);
	// BW1W120 00668d10 BW1M119 014cd890
	float FindTownAndReturnHowMuchIWantToTakeOver(CPDesireNode& node);
	// BW1W120 00668d70 BW1M119 014cd740
	float FindAnyPlayersTownAndReturnHowMuchIWantToTakeOver(CPDesireNode& node);
	// BW1W120 00668e10 BW1M119 014cd6c0
	float FindTownAndReturnHowMuchIWantToDestroy(CPDesireNode& node);
	// BW1W120 00669080 BW1M119 014cd220
	float FindAbodeAndReturnDesireToRepair(CPDesireNode& node);
	// BW1W120 00669150 BW1M119 014cd120
	float FindBurningAbodeAndReturnHowSensibleToReact(CPDesireNode& node);
	// BW1W120 006691b0 BW1M119 014cd030
	float FindDamagedAbodeAndReturnHowSensibleToReact(CPDesireNode& node);
	// BW1W120 00669200 BW1M119 014ccef0
	float FindUnprotectedAbodeAndReturnHowSensibleToReact(CPDesireNode& node);
	// BW1W120 00669270 BW1M119 014ccd70
	float FindSpellIconAndReturnHowPosibleIsShieldSpell(CPDesireNode& node);
	// BW1W120 00669310 BW1M119 014ccc60
	float FindSpellIconAndReturnHowMuchMannaForWaterSpell(CPDesireNode& node);
	// BW1W120 00669350 BW1M119 014ccb20
	float FindScaffoldAndReturnHowSensibleToCombine(CPDesireNode& node);
	// BW1W120 00669400 BW1M119 014cca20
	float FindScaffoldAndReturnHowSuitibleToCombine(CPDesireNode& node);
	// BW1W120 00669470 BW1M119 014cc890
	bool32_t CombineTwoScaffolds(CPDesireNode& node);
	// BW1W120 00669540 BW1M119 014cc7d0
	float FindScaffoldAndReturnHowSensibleToUse(CPDesireNode& node);
	// BW1W120 00669790 BW1M119 014cc1f0
	float FindLocationAndReturnHowSuitibleToApply(CPDesireNode& node);
	// BW1W120 00669a30 BW1M119 014cc010
	bool32_t DropObjectAtPos(CPDesireNode& node);
	// BW1W120 00669b50 BW1M119 014cbe70
	float FindWorkShopAndReturnHowSensibleToFillWithWood(CPDesireNode& node);
	// BW1W120 00669c00 BW1M119 014cbbd0
	bool32_t PickupWoodFromPile(CPDesireNode& node);
	// BW1W120 00669da0 BW1M119 014cba30
	float FindSpellIconAndReturnHowSutibleToCastToImpress(CPDesireNode& node);
	// BW1W120 00669e90 BW1M119 014cb890
	float FindSpellIconAndReturnHowMuchMannaForAggressiveSpell(CPDesireNode& node);
	// BW1W120 00669f90 BW1M119 014cb800
	float BestAggressiveSpellToCast(MAGIC_TYPE type, const MapCoords& pos);
	// BW1W120 00669fb0 BW1M119 014cb5e0
	bool32_t AttackTownWithSpells(CPDesireNode& node);
	// BW1W120 0066a0d0 BW1M119 014cb3c0
	float FindSpellIconAndReturnHowMuchItNeedsCharging(CPDesireNode& node);
	// BW1W120 0066a220 BW1M119 014cb120
	bool32_t ChargeUpSpellIcon(CPDesireNode& node);
	// BW1W120 0066a3b0 BW1M119 014caff0
	float FindWorshipSiteAndReturnHowMuchWorshipSiteNeedsVillagers(CPDesireNode& node);
	// BW1W120 0066a420 BW1M119 014caf80
	float FindTotemAndReturnDesireToRaise(CPDesireNode& node);
	// BW1W120 0066a430 BW1M119 014cad30
	float FindVillagerAndReturnDesireToBeTakenToWorshipSite(CPDesireNode& node);
	// BW1W120 0066a5f0 BW1M119 014caa20
	bool32_t PerformTakeVillagerToWorshipSite(CPDesireNode& node);
	// BW1W120 0066a7f0 BW1M119 014ca8b0
	float FindWorshipSiteAndReturnHowMuchWorshipSiteNeedsRest(CPDesireNode& node);
	// BW1W120 0066a8a0 BW1M119 014ca720
	float FindVillagerAndReturnDesireToBeTakenToTown(CPDesireNode& node);
	// BW1W120 0066a980 BW1M119 014ca3e0
	bool32_t PerformTakeVillagerToTown(CPDesireNode& node);
	// BW1W120 0066aba0 BW1M119 014ca280
	float FindTownAndReturnDesireToDefendAgainstBeliefAttack(CPDesireNode& node);
	// BW1W120 0066ac60 BW1M119 014ca120
	float FindSpellIconAndReturnDesireToUseAgainsBeliefAttack(CPDesireNode& node);
	// BW1W120 0066ad20 BW1M119 014ca020
	float BestShieldSpellToCast(MAGIC_TYPE type, const MapCoords& pos);
	// BW1W120 0066ad70 BW1M119 014c9e30
	bool32_t CastShieldToDefendAgainstBeliefAttack(CPDesireNode& node);
	// BW1W120 0066ae60 BW1M119 014c9d00
	float FindParentTownAndReturnDesireToFulfillFoodDesire(CPDesireNode& node);
	// BW1W120 0066aee0 BW1M119 014c9bd0
	float FindParentTownAndReturnDesireToFulfillWoodDesire(CPDesireNode& node);
	// BW1W120 0066af60 BW1M119 014c97d0
	float FindVillagerAndReturnDesireToMakeDisciple(CPDesireNode& node);
	// BW1W120 0066b150 BW1M119 014c95e0
	bool32_t MakeVillagerDisciple(CPDesireNode& node);
	// BW1W120 0066b290 BW1M119 014c9430
	bool32_t CastSpellOnWorshippers(CPDesireNode& node);
	// BW1W120 0066b390 BW1M119 014c92d0
	float FindTownAndReturnDesireToProtect(CPDesireNode& node);
	// BW1W120 0066b470 BW1M119 014c9140
	float FindTownAndReturnHowMuchTownNeedsPopulation(CPDesireNode& node);
};

class GComputerPlayerQueue : public GameThing
{
public:
	char                             Name[0x104];
	GameThing*                       Target;
	GameThing*                       Target2;
	uint32_t                         QueuedTurn; /* 0x120 */
	LHListNode<GComputerPlayerQueue> next;

	// Override methods

	// BW1W120 00664380 BW1M119 014c5a10
	virtual ~GComputerPlayerQueue();
	// BW1W120 00561c20 BW1M119 014c4d80
	virtual char* GetDebugText() { return "GComputerPlayerQueue:"; }
	// BW1W120 00664660 BW1M119 014c4fb0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00664530 BW1M119 014c52c0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00561c10 BW1M119 014c4d40
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_GCOMPUTER_PLAYER_QUEUE; }

	// BW1W120 00561bf0 BW1M119 inlined
	GComputerPlayerQueue() {}
	// BW1W120 00664320 BW1M119 014c5ab0
	GComputerPlayerQueue(char* name, GameThing* object, GameThing* target);

	// BW1W120 00664390 BW1M119 014c5920
	void Add(GComputerPlayer& player);
	// BW1W120 006643d0 BW1M119 014c57f0
	void Remove(GComputerPlayer& player);
	// BW1W120 00664420 BW1M119 014c56f0
	static GComputerPlayerQueue* Create(GComputerPlayer& player, char* name, GameThing* object, GameThing* target);
	// BW1W120 00664470 BW1M119 014c5680
	void Destroy(GComputerPlayer& player);
	// BW1W120 006644d0 BW1M119 01070f80
	static void ValidateAll(GComputerPlayer& player);
	// BW1W120 00664480 BW1M119 014c55c0
	static bool ForceNext(GComputerPlayer& player);
};

class GComputerSeen : public GameThing
{
public:
	GameThing* Target;
	uint32_t   SeenTurn; /* 0x18 */

	// Override methods

	// BW1W120 0055e340 BW1M119 014b3650
	virtual char* GetDebugText() { return "ComputerSeen:"; }
	// BW1W120 00656bf0 BW1M119 014b0e50
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00656b80 BW1M119 014b0f40
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055e330 BW1M119 014b3610
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_GCOMPUTER_SEEN; }

	// BW1W120 00656a20 BW1M119 inlined
	bool32_t IsTargetAvailable();
	// BW1W120 00656a30 BW1M119 01070e10
	static void ValidateAll(LHLinkedList<GComputerSeen*>& list);
	// BW1W120 00656aa0 BW1M119 014b1160
	static void CleanList(LHLinkedList<GComputerSeen*>& list, unsigned long max_age);
	// BW1W120 00656b30 BW1M119 014b1030
	static GComputerSeen* GetComputerSeen(LHLinkedList<GComputerSeen*>& list, GameThing* thing);
	// BW1W120 006569f0 BW1M119 014b1360
	GComputerSeen(GameThing* target);

	// BW1W120 inlined BW1M119 inlined
	GComputerSeen() {}
};

class GComputerSpellCast : public GameThing
{
public:
	GameThing* CastSpell;
	uint32_t   StartTurn;

	// Override methods

	// BW1W120 005614a0 BW1M119 014c7340
	virtual char* GetDebugText() { return "ComputerSpellCast:"; }
	// BW1W120 00665c00 BW1M119 014c8cf0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00665b90 BW1M119 014c8de0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00561490 BW1M119 014c7300
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_GCOMPUTER_SPELL_CAST; }

	// BW1W120 inlined BW1M119 inlined
	GComputerSpellCast() {}
	// BW1W120 00665b60 BW1M119 inlined
	GComputerSpellCast(Spell* spell);
	// BW1W120 00665f10 BW1M119 null
	static void DrawAll(LHLinkedList<GComputerSpellCast*>& list);
};

#define PLAYER_ACTION_DEBUG_CATEGORY 4
#define PLAYER_ACTION_HAND_HEIGHT    10.0f
#define PLAYER_ACTION_GESTURE_SCALE  30.0f

class PlayerActionState : public GameThingWithPos
{
public:
	LHLinkedList<PlayerSubAction*> SubActions;           /* 0x28 */
	bool32_t                       NeedPreSubAction;     /* 0x30 */
	bool32_t                       PreSubActionInserted; /* 0x34 */
	uint32_t                       SubActionPart;        /* 0x38 */
	uint32_t                       StartTurn;            /* 0x3c */
	float                          EstimatedTime;        /* 0x40 */
	int                            Timer;                /* 0x44 */
	bool32_t                       field_0x48;
	uint32_t                       PlayerNumber;   /* 0x4c */
	LHPoint                        HandPoint;      /* 0x50 */
	LHPoint                        TargetPoint;    /* 0x5c */
	float                          HandSpeed;      /* 0x68 */
	GComputerPlayer*               ComputerPlayer; /* 0x6c */
	uint32_t                       field_0x70;
	GameThingWithPos*              SpellTarget;             /* 0x74 */
	float                          GestureProgress;         /* 0x78 */
	LHPoint                        HandPointBeforeGesture;  /* 0x7c */
	bool32_t                       Uninterruptible;         /* 0x88 */
	char                           FailureText[0x100];      /* 0x8c */
	char                           SetupFailureText[0x100]; /* 0x18c */

	// Override methods

	// BW1W120 00650100 BW1M119 014a3620
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 006508e0 BW1M119 014a26e0
	virtual GPlayer* GetPlayer();
	// BW1W120 00651a20 BW1M119 014a03d0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00651740 BW1M119 014a0c20
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055e290 BW1M119 014a4e30
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PLAYER_ACTION_STATE; }
	// BW1W120 00651d20 BW1M119 014a02f0
	virtual void SaveExtraData(GameOSFile& file);
	// BW1W120 0055e280 BW1M119 014a4df0
	virtual const char* GetText() { return "Player Action"; }

	// BW1W120 0055e230 BW1M119 inlined
	PlayerActionState() { SetToZero(); }
	// BW1W120 0064ffd0 BW1M119 014a3780
	PlayerActionState(GComputerPlayer* computer_player, unsigned long player_number, float hand_speed);

	// BW1W120 006500c0 BW1M119 014a36f0
	void SetToZero();
	// BW1W120 00650170 BW1M119 014a3400
	void CodeCommonToClearAndClearMap();
	// BW1W120 00650250 BW1M119 014a3380
	void Clear();
	// BW1W120 00650270 BW1M119 014a3320
	void OnClearMap();
	// BW1W120 00650280 BW1M119 014a3160
	void AddSubAction(PLAYER_SUB_ACTION type, LHLinkedList<PlayerSubActionArgument*>* arguments);
	// BW1W120 00650300 BW1M119 010710f0
	bool CheckForDeletedObjectsInAgenda();
	// BW1W120 00650370 BW1M119 014a2a50
	bool Process();
	// BW1W120 006506e0 BW1M119 014a28a0
	void NextSubActionPart();
	// BW1W120 006507d0 BW1M119 014a2790
	void AllSubActionsAddedNow();
	// BW1W120 00650840 BW1M119 014a2740
	bool32_t IsBusy();
	// BW1W120 00650850 BW1M119 null
	float GetProgress();
	// BW1W120 006508f0 BW1M119 014a2640
	void UpdateHandPointAltitude();
	// BW1W120 00650950 BW1M119 null
	void fn_00650950(LHPoint* points);
	// BW1W120 00650a70 BW1M119 014a2560
	void GetGesturePoint(GESTURE_TYPE type, float fraction, LHPoint* point);
	// BW1W120 00650ae0 BW1M119 014a24b0
	GESTURE_TYPE GetGesture(MAGIC_TYPE magic, unsigned long index);
	// BW1W120 00650b20 BW1M119 014a2430
	bool32_t ValidateSetup(bool32_t valid, char* failure_text);
	// BW1W120 00652300 BW1M119 0149f370
	void DropObjectInHand();

	// BW1W120 006525b0 BW1M119 014ac150
	int SubStateInitiatePickUpObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652620 BW1M119 014abf40
	int SubStatePerformPickUpObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652740 BW1M119 014abec0
	int SubStateFinishPickUpObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652750 BW1M119 014abe00
	int SubStateInitiateMoveHandToPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652790 BW1M119 014abba0
	int SubStatePerformMoveHandToPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006528e0 BW1M119 014ab890
	int SubStatePerformMoveHandToPosInInfluence(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652a90 BW1M119 014ab650
	int SubStatePerformMoveHandToPosDirectYInterpolation(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652bd0 BW1M119 014ab5d0
	int SubStateFinishMoveHandToPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652be0 BW1M119 014ab500
	int SubStatePerformSetHandToPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652c40 BW1M119 014ab430
	int SubStatePerformSetHandToPosDirectY(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652ca0 BW1M119 014ab340
	int SubStateInitiateMoveHandToObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652d10 BW1M119 014ab090
	int SubStatePerformMoveHandToObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652e80 BW1M119 014ab010
	int SubStateFinishMoveHandToObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652e90 BW1M119 014aaed0
	int SubStateInitiateMoveHandToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00652f30 BW1M119 014aab20
	int SubStatePerformMoveHandToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006531a0 BW1M119 014aaaa0
	int SubStateFinishMoveHandToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006531b0 BW1M119 014aa9e0
	int SubStateInitiateMoveHandNearPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006531f0 BW1M119 014aa670
	int SubStatePerformMoveHandNearPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006533e0 BW1M119 014aa5f0
	int SubStateFinishMoveHandNearPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006533f0 BW1M119 014aa500
	int SubStateInitiateMoveHandNearObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653460 BW1M119 014aa180
	int SubStatePerformMoveHandNearObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653650 BW1M119 014aa100
	int SubStateFinishMoveHandNearObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653660 BW1M119 014aa070
	int SubStateInitiateThrowObjectInHandAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653670 BW1M119 014a9db0
	int SubStatePerformThrowObjectInHandAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653800 BW1M119 014a9d30
	int SubStateFinishThrowObjectInHandAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653810 BW1M119 014a9cb0
	int SubStateInitiateDropObjectInHand(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653820 BW1M119 014a9b60
	int SubStatePerformDropObjectInHand(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006538c0 BW1M119 014a9ae0
	int SubStateFinishDropObjectInHand(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006538d0 BW1M119 014a99e0
	int SubStatePerformSayText(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653940 BW1M119 014a9950
	int SubStateFinishSayText(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653960 BW1M119 014a98c0
	int SubStateInitiateGiveObjectInHandToCreature(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653970 BW1M119 014a95d0
	int SubStatePerformGiveObjectInHandToCreature(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653b10 BW1M119 014a9540
	int SubStateFinishGiveObjectInHandToCreature(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653b20 BW1M119 014a94c0
	int SubStateInitiateSetLeash(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653b30 BW1M119 014a9350
	int SubStatePerformSetLeash(LHLinkedList<PlayerSubActionArgument*>& arguments);
#ifndef VERSION_BW1W100
	// BW1W120 00653be0 BW1M119 null
	int fn_00653BE0(LHLinkedList<PlayerSubActionArgument*>& arguments);
#endif
	// BW1W120 00653bf0 BW1M119 014a9190
	int SubStateInitiateAttachLeashToObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653cc0 BW1M119 014a8fa0
	int SubStatePerformAttachLeashToObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653de0 BW1M119 014a8e60
	int SubStateFinishAttachLeashToObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00653e70 BW1M119 014a8b90
	void KeepHandOverObject(GameThingWithPos* object);
	// BW1W120 00654050 BW1M119 014a8b10
	int SubStateInitiateSlapCreature(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654060 BW1M119 014a89d0
	int SubStatePerformSlapCreature(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654100 BW1M119 014a88f0
	int SubStateFinishSlapCreature(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654140 BW1M119 014a8870
	int SubStateInitiateStrokeCreature(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654150 BW1M119 014a8720
	int SubStatePerformStrokeCreature(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006541f0 BW1M119 014a8640
	int SubStateFinishStrokeCreature(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654230 BW1M119 014a8530
	int SubStateInitiateCastSpellAtObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006542a0 BW1M119 014a82f0
	int SubStatePerformCastSpellAtObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654450 BW1M119 014a8200
	int SubStateFinishCastSpellAtObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006544a0 BW1M119 014a8130
	int SubStateInitiateCastSpellAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006544f0 BW1M119 014a7f20
	int SubStatePerformCastSpellAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654670 BW1M119 014a7e90
	int SubStateFinishCastSpellAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654690 BW1M119 014a7c80
	int SubStatePerformCastShieldAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654800 BW1M119 014a7c00
	int SubStatePerformCloseDownCurrentSpell(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654810 BW1M119 014a7a30
	int SubStateInitiateRaiseTotem(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654900 BW1M119 014a79b0
	int SubStatePerformRaiseTotem(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654910 BW1M119 014a7930
	int SubStateFinishRaiseTotem(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654920 BW1M119 014a77e0
	int SubStateInitiateLowerTotem(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006549b0 BW1M119 014a7760
	int SubStatePerformLowerTotem(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006549c0 BW1M119 014a76e0
	int SubStateFinishLowerTotem(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006549d0 BW1M119 014a7590
	int SubStateInitiateMakeGesture(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654a70 BW1M119 014a73e0
	int SubStatePerformMakeGesture(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654b50 BW1M119 014a7290
	int SubStateFinishMakeGesture(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654be0 BW1M119 014a71a0
	int SubStateInitiateWait(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654c40 BW1M119 014a7110
	int SubStatePerformWait(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654c60 BW1M119 014a7090
	int SubStateInitiateDropObjectOnObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654c70 BW1M119 014a6f40
	int SubStatePerformDropObjectOnObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654d00 BW1M119 014a6ec0
	int SubStateFinishDropObjectOnObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654d10 BW1M119 014a6cd0
	int SubStateInitiateForceCreatureToPerformAction(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654e30 BW1M119 014a6bb0
	int SubStatePerformForceCreatureToPerformAction(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654ea0 BW1M119 014a6b20
	int SubStateFinishForceCreatureToPerformAction(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654eb0 BW1M119 014a6990
	int SubStateInitiateForceCreatureDominantDesire(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654f80 BW1M119 014a6900
	int SubStatePerformForceCreatureDominantDesire(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654f90 BW1M119 014a6870
	int SubStateInitiateWaitForObjectToBeNear(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00654fa0 BW1M119 014a6610
	int SubStatePerformWaitForObjectToBeNear(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006550f0 BW1M119 014a6510
	int SubStatePerformWaitForSpellToWearOff(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655150 BW1M119 014a6470
	int SubStatePerformCreateFoodFromContainer(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655160 BW1M119 014a63d0
	int SubStatePerformCreateWoodFromContainer(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655170 BW1M119 014a6090
	int SupportSubStatePerformCreateResourceFromContainer(LHLinkedList<PlayerSubActionArgument*>& arguments,
	                                                      RESOURCE_TYPE                           type);
	// BW1W120 00655330 BW1M119 014a5e60
	int SubStatePerformSetCreatureSpeedForJourney(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655470 BW1M119 014a5cf0
	int SubStateInitiateMakeWorshippersChantForSpell(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006554d0 BW1M119 014a5ac0
	int SubStatePerformMakeWorshippersChantForSpell(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655600 BW1M119 014a5930
	int SubStateFinishMakeWorshippersChantForSpell(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006556d0 BW1M119 014a58b0
	float EstimateTimeForPickUp(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006556e0 BW1M119 014a57b0
	float EstimateTimeForMoveToPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655750 BW1M119 014a5600
	float EstimateTimeForMoveToObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 006557f0 BW1M119 014a5560
	float EstimateTimeForMoveToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655800 BW1M119 014a5430
	float EstimateTimeForMoveNearPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655890 BW1M119 014a5170
	float EstimateTimeForMoveNearObject(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655930 BW1M119 014a50f0
	float EstimateTimeForThrowObjectAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655940 BW1M119 014a5070
	float EstimateTimeGiveObjectToCreature(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655950 BW1M119 014a4fc0
	float EstimateTimeForWait(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655980 BW1M119 014a4f40
	float EstimateTimeForGesture(LHLinkedList<PlayerSubActionArgument*>& arguments);
	// BW1W120 00655990 BW1M119 014a4ec0
	float EstimateTimeVeryShort(LHLinkedList<PlayerSubActionArgument*>& arguments);
};

class PlayerSubAction : public GameThing
{
public:
	PLAYER_SUB_ACTION                      Type;      /* 0x14 */
	LHLinkedList<PlayerSubActionArgument*> Arguments; /* 0x18 */

	// Override methods

	// BW1W120 00650c40 BW1M119 014a20b0
	virtual ~PlayerSubAction();
	// BW1W120 00651e70 BW1M119 0149fc50
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00651d80 BW1M119 014a0130
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055e200 BW1M119 014a4d10
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PLAYER_SUB_ACTION; }

	// BW1W120 0055e1e0 BW1M119 inlined
	PlayerSubAction() {}
	// BW1W120 00650b60 BW1M119 014a22a0
	PlayerSubAction(PLAYER_SUB_ACTION type, LHLinkedList<PlayerSubActionArgument*>* arguments);

	// BW1W120 00650cb0 BW1M119 014a1f80
	char* GetText();
};

enum PLAYER_SUB_ACTION_ARGUMENT_TYPE
{
	PLAYER_SUB_ACTION_ARGUMENT_TYPE_THING = 0,
	PLAYER_SUB_ACTION_ARGUMENT_TYPE_POINT = 1,
	PLAYER_SUB_ACTION_ARGUMENT_TYPE_TEXT = 2,
	PLAYER_SUB_ACTION_ARGUMENT_TYPE_INT = 3,
	PLAYER_SUB_ACTION_ARGUMENT_TYPE_PLAYER = 4,
	PLAYER_SUB_ACTION_ARGUMENT_TYPE_FLOAT = 5,
};

class PlayerSubActionArgument : public GameThing
{
public:
	PLAYER_SUB_ACTION_ARGUMENT_TYPE Type;
	GameThingWithPos*               Thing;
	char                            Text[0x40]; /* 0x1c */
	long                            IntValue;
	GPlayer*                        Player;
	float                           FloatValue;
	LHPoint                         PointValue;

	// Override methods

	// BW1W120 00652140 BW1M119 0149f4d0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00651f80 BW1M119 0149f8b0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055e1b0 BW1M119 0149f280
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PLAYER_SUB_ACTION_ARGUMENT; }

	// BW1W120 0055e180 BW1M119 inlined
	PlayerSubActionArgument()
	{
		SetToZero();
		Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_FLOAT;
		FloatValue = 0.0f;
	}

	// BW1W120 006510f0 BW1M119 014a1540
	PlayerSubActionArgument(GameThingWithPos* thing);
	// BW1W120 00651120 BW1M119 014a1490
	PlayerSubActionArgument(const LHPoint& point);
	// BW1W120 006511b0 BW1M119 014a1400
	PlayerSubActionArgument(int value);
	// BW1W120 00651210 BW1M119 014a1370
	PlayerSubActionArgument(float value);

	// BW1W120 00651160 BW1M119 null
	PlayerSubActionArgument(char* text);
	// BW1W120 006511e0 BW1M119 null
	PlayerSubActionArgument(GPlayer* player);
	// BW1W120 00651240 BW1M119 014a1320
	void SetToZero();

	// BW1W120 00651250 BW1M119 null
	PlayerSubActionArgument& operator=(const PlayerSubActionArgument& other);
	// BW1W120 00651280 BW1M119 null
	PlayerSubActionArgument& operator=(GameThingWithPos* value);
	// BW1W120 006512a0 BW1M119 null
	PlayerSubActionArgument& operator=(const LHPoint& value);
	// BW1W120 006512d0 BW1M119 null
	PlayerSubActionArgument& operator=(char* value);
	// BW1W120 00651300 BW1M119 null
	PlayerSubActionArgument& operator=(int value);
	// BW1W120 00651320 BW1M119 null
	PlayerSubActionArgument& operator=(GPlayer* value);
	// BW1W120 00651340 BW1M119 null
	PlayerSubActionArgument& operator=(float value);
	// BW1W120 00651360 BW1M119 null
	bool operator==(const PlayerSubActionArgument& other);
	// BW1W120 00651400 BW1M119 null
	bool operator!=(const PlayerSubActionArgument& other);
	// BW1W120 00651420 BW1M119 null
	bool operator>=(const PlayerSubActionArgument& other);
	// BW1W120 006514a0 BW1M119 null
	bool operator<=(const PlayerSubActionArgument& other);
	// BW1W120 00651520 BW1M119 null
	bool operator<(const PlayerSubActionArgument& other);
	// BW1W120 006515a0 BW1M119 null
	bool operator>(const PlayerSubActionArgument& other);

	// BW1W120 00651620 BW1M119 014a1180
	char* GetText();
	// BW1W120 006510c0 BW1M119 014a15e0
	static LHLinkedList<PlayerSubActionArgument*>* NullList();
	// BW1W120 00650d70 BW1M119 014a1e60
	static LHLinkedList<PlayerSubActionArgument*>* CreateList(PlayerSubActionArgument* first);
	// BW1W120 00650df0 BW1M119 014a1cb0
	static LHLinkedList<PlayerSubActionArgument*>* CreateList(PlayerSubActionArgument* first,
	                                                          PlayerSubActionArgument* second);
	// BW1W120 00650ea0 BW1M119 014a1aa0
	static LHLinkedList<PlayerSubActionArgument*>* CreateList(PlayerSubActionArgument* first,
	                                                          PlayerSubActionArgument* second,
	                                                          PlayerSubActionArgument* third);
	// BW1W120 00650f90 BW1M119 014a16e0
	static LHLinkedList<PlayerSubActionArgument*>* CreateList(PlayerSubActionArgument* first,
	                                                          PlayerSubActionArgument* second,
	                                                          PlayerSubActionArgument* third,
	                                                          PlayerSubActionArgument* fourth);
};

class CPDesireNode
{
public:
	float                       Suppression;
	float                       Personality;
	CPDesireNodeInfo*           Info;              /* 0x8 */
	CPDesireNode*               Parent;            /* 0xc */
	uint32_t                    LastProcessedTurn; /* 0x10 */
	uint32_t                    LastPerformedTurn; /* 0x14 */
	bool32_t                    Enabled;           /* 0x18 */
	PlayerSubActionArgument     Argument;          /* 0x1c */
	float                       LearntValue;       /* 0x90 */
	GameThing*                  RelevantObject;    /* 0x94 */
	uint32_t                    field_0x98;
	LHLinkedList<CPDesireNode*> Children;      /* 0x9c */
	float                       Desire;        /* 0xa4 */
	CPDesireNode*               RelevantChild; /* 0xa8 */

	// BW1W120 00655b90 BW1M119 014b2e00
	CPDesireNode(CPDesireNodeInfo* info, CPDesireNode* parent);
	// BW1W120 00655c20 BW1M119 014b2c20
	~CPDesireNode();
	// BW1W120 00655cb0 BW1M119 014b2bb0
	GameThing* GetRelevantObject();
	// BW1W120 00655cc0 BW1M119 014b2b30
	GameThing* GetParentObject();
	// BW1W120 00655cd0 BW1M119 014b2ad0
	CPDesireNode* GetRelevantChild();
	// BW1W120 00655cf0 BW1M119 014b2a30
	GameThing* GetChildObject();
	// BW1W120 00655a50 BW1M119 014b3330
	float CallProcessIntensity(GComputerPlayer* player);
	// BW1W120 00655df0 BW1M119 014b2830
	float Process(GComputerPlayer* player);
	// BW1W120 00655eb0 BW1M119 014b26f0
	void CallChildren(GComputerPlayer* player);
	// BW1W120 00655f60 BW1M119 014b2600
	void UpdateSuppression();
	// BW1W120 00656010 BW1M119 014b2550
	float ProcessWhenApplicable(GComputerPlayer* player);
	// BW1W120 00656040 BW1M119 014b24a0
	bool32_t IsProcessedThisGameTurn();
	// BW1W120 00656080 BW1M119 014b23c0
	bool32_t PerformAction(GComputerPlayer* player);
	// BW1W120 006560d0 BW1M119 014b2340
	bool32_t IsCallProcessIntensity();
	// BW1W120 00656120 BW1M119 014b22b0
	bool32_t IsCallPerformAction();
	// BW1W120 00656170 BW1M119 014b21b0
	bool32_t CallPerformAction(GComputerPlayer* player);
	// BW1W120 006562a0 BW1M119 014b2170
	CPDesireNodeInfo* GetInfo() const;
	// BW1W120 006563d0 BW1M119 014b2120
	bool IsChildren();
	// BW1W120 inlined BW1M119 014c6660
	CPDesireNode* GetParent() { return Parent; }
	// BW1W120 inlined BW1M119 inlined
	char* GetName() { return GetInfo()->Name; }
	// BW1W120 006563e0 BW1M119 014b20a0
	bool32_t PerformDecidedAction(GComputerPlayer* player);
	// BW1W120 00663da0 BW1M119 014c6490
	bool ForceAction(GComputerPlayer* player, GameThing* object, GameThing* target, float desire);
	// BW1W120 00663ea0 BW1M119 014c62e0
	bool ForceAction(GComputerPlayer* player, GameThing* object, LHPoint point, float desire);
	// BW1W120 00663f60 BW1M119 null
	bool ForceAction(GComputerPlayer* player, GameThing* object, float value, float desire);
	// BW1W120 006640a0 BW1M119 014c5f80
	CPDesireNode* FindDesireNode(char* name, unsigned long& index);
	// BW1W120 00664160 BW1M119 014c5e60
	bool SaveNode(GameOSFile& file);
	// BW1W120 006641d0 BW1M119 014c5d40
	bool LoadNode(GameOSFile& file);
	// BW1W120 00655d10 BW1M119 null
	void SetEnabledOfTree(bool32_t enabled);
	// BW1W120 00655fd0 BW1M119 null
	void ClearUnavailableObjects();
	// BW1W120 00656220 BW1M119 null
	int CallCheatFunction(GComputerPlayer* player);
	// BW1W120 006562b0 BW1M119 null
	CPDesireNode* GetRootNode();
	// BW1W120 006562d0 BW1M119 null
	CPDesireNode* GetTopLayerNode();
	// BW1W120 006562f0 BW1M119 null
	bool32_t IsInTree(CPDesireNode* node);
	// BW1W120 00656330 BW1M119 null
	float GetTimeSinceProcessed();
	// BW1W120 00656400 BW1M119 014b1f50
	bool32_t Save(GameOSFile& file);
	// BW1W120 006564b0 BW1M119 014b1e10
	bool32_t Load(GameOSFile& file);
};

class GComputerLookAndLearn
{
public:
	CPDesireNode*          Node;
	GameThing*             Object;
	uint32_t               Duration; /* 0x8 */
	float*                 Value;
	float                  StartValue; /* 0x10 */
	float                  LastValue;
	uint32_t               StartTurn; /* 0x18 */
	int                    Count;     /* 0x1c */
	GComputerLookAndLearn* next;      /* 0x20 */

	// BW1W120 00658250 BW1M119 null
	GComputerLookAndLearn(CPDesireNode* node, GameThing* object, float& value, int count, unsigned long time);
	// BW1W120 00658290 BW1M119 014ad990
	bool32_t UpdateAndValidate();
};

class CPObject : public CPDesireNode
{
public:
	// BW1W120 00656820 BW1M119 014b1880
	CPObject(PLAYER_ACTION action, unsigned long index, CPDesireNode* parent);
	// BW1W120 00656860 BW1M119 inlined
	long GetChildIndex(unsigned long action, unsigned long index);
};

class CPAction : public CPDesireNode
{
public:
	// BW1W120 00656720 BW1M119 014b1960
	CPAction(PLAYER_DESIRE desire, unsigned long index, CPDesireNode* parent);
	// BW1W120 00656800 BW1M119 inlined
	long GetChildIndex(unsigned long desire, unsigned long index);
};

class CPDesire : public CPDesireNode
{
public:
	// BW1W120 00656640 BW1M119 014b1af0
	CPDesire(PLAYER_INTERACTS_WITH top_layer, unsigned long index, CPDesireNode* parent);
	// BW1W120 00656560 BW1M119 inlined
	long GetChildIndex(unsigned long top_layer, unsigned long index);
};

class CPDesireTopLayer : public CPDesireNode
{
public:
	// BW1W120 00656580 BW1M119 014b1c90
	CPDesireTopLayer(PLAYER_INTERACTS_WITH top_layer, CPDesireNode* parent);
};

class CPDecisionPlayer : public CPDesireNode
{
public:
	uint32_t field_0xac;
	uint32_t field_0xb0;
	float    PerformedDesire; /* 0xb4 */

	// BW1W120 00656880 BW1M119 014b15f0
	CPDecisionPlayer();

	// BW1W120 00656930 BW1M119 inlined
	float ProcessOneGameTurn(GComputerPlayer* player);
	// BW1W120 00656950 BW1M119 014b1550
	bool32_t PerformDecidedAction(GComputerPlayer* player);
	// BW1W120 00656980 BW1M119 014b1400
	float NewProcessOneGameTurn(GComputerPlayer* player);
	// BW1W120 00664080 BW1M119 014c60d0
	CPDesireNode* FindDesireNode(char* name, unsigned long index);
};

#endif /* BW1_DECOMP_PLAYER_COMPUTER_INCLUDED_H */
