#ifndef BW1_DECOMP_DANCE_INCLUDED_H
#define BW1_DECOMP_DANCE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h>                      /* For enum DANCE_INFO */
#include <chlasm/GStates.h>                   /* For enum VILLAGER_STATES */
#include <chlasm/ScriptEnums.h>               /* For enum SCRIPT_OBJECT_TYPE */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "GroupBehaviour.h" /* For struct GroupBehaviour */

// Forward Declares

class Base;
class WorshipSite;
class GDanceInfo;
class GFootpath;
class GFootpathLink;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class Living;
struct LHPoint;
struct MapCoords;
class Town;

#define DANCE_LABEL_LENGTH                    16
#define DANCE_MAX_SECONDS_WAITING_FOR_DANCERS 90
#define DANCE_WORSHIP_SPEED_STEPS             10.0f
#define DANCE_DEFAULT_WORSHIP_SPEED           0.25f

enum DANCE_STATE
{
	DANCE_STATE_DANCING = 0,
	DANCE_STATE_WAITING = 1,
};

class Dance : public GroupBehaviour
{
public:
	// BW1W120 0050bb60 BW1M119 0108ff50
	static void ProcessDances();

	GFootpathLink*    FootpathLink; /* 0xe8 */
	LHListNode<Dance> next;
	DANCE_INFO        Type; /* 0xf0 */
	uint32_t          Unused;
	float             WorshipSpeed;
	GameThingWithPos* Target;
	DANCE_STATE       State; /* 0x100 */
	uint32_t          Duration;
	uint32_t          StartTurn;
	bool32_t          WaitingForDancers;
	uint32_t          WaitStartTurn; /* 0x110 */
	uint32_t          NumDancersExpected;
	char              Label[DANCE_LABEL_LENGTH];
	bool32_t          FollowTarget; /* 0x128 */

	// Override methods

	// BW1W120 0050b960 BW1M119 012ad180
	virtual ~Dance();
	// BW1W120 0050b970 BW1M119 012ace10
	virtual void ToBeDeleted(int delete_now);
	// BW1W120 0050c250 BW1M119 012ac440
	virtual int Get3DSoundPos(LHPoint* param_1);
#ifndef VERSION_BW1W100
	// BW1W120 0050b710 BW1M119 012ab1d0
	virtual bool32_t IsScriptContainer() const { return true; }
#endif
	// BW1W120 0050b720 BW1M119 012ab210
	virtual GFootpathLink* GetFootpathLink() { return FootpathLink; }
#ifndef VERSION_BW1W100
	// BW1W120 0050b730 BW1M119 012ab250
	virtual bool32_t IsDance() const { return true; }
	// BW1W120 0050b740 BW1M119 012ab280
	virtual const char* GetText() { return "Dance"; }
#endif
	// BW1W120 0050b750 BW1M119 012ab2b0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_DANCE; }
	// BW1W120 0050b760 BW1M119 012ab2e0
	virtual char* GetDebugText() { return "Dance:"; }
	// BW1W120 0050ca60 BW1M119 012ab4c0
	virtual bool32_t AddFootpath(GFootpath* footpath);
	// BW1W120 0050cb10 BW1M119 012ab420
	virtual bool32_t RemoveFootpath(GFootpath* footpath);
	// BW1W120 0050c760 BW1M119 012ab680
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0050c480 BW1M119 012aba40
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0050cb40 BW1M119 inlined
	virtual MapCoords GetArrivePos();
	// BW1W120 0050c3c0 BW1M119 012ac1e0
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 0050bb30 BW1M119 012acd30
	virtual void CleanUpBeforeReset();
	// BW1W120 0050bb90 BW1M119 012ac8e0
	virtual void Process();
	// BW1W120 0050c310 BW1M119 012ac300
	virtual float GetAngle();

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	Dance() {}
	// BW1W120 0050b6a0 BW1M119 012ad5a0
	Dance(const MapCoords& pos, const GDanceInfo* info, const GameThingWithPos* target, uint32_t duration,
	      bool32_t follow_target, Town* town);

	// Non-virtual methods

	// BW1W120 0050b7a0 BW1M119 012ad210
	void Initialise(const char* file_name, DANCE_INFO type, const MapCoords& pos, GameThingWithPos* target,
	                uint32_t duration, bool32_t follow_target, Town* town);
	// BW1W120 0050bb40 BW1M119 012acce0
	void StartDance();
	// BW1W120 0050baf0 BW1M119 012acd70
	void SetState(DANCE_STATE state);
	// BW1W120 0050c290 BW1M119 012ac380
	bool32_t HasDanceProperlyStarted();
	// BW1W120 0050c440 BW1M119 012ac050
	uint32_t GetGameTurnsActiveFor();
	// BW1W120 inlined BW1M119 inlined
	uint32_t GetDuration() const { return Duration; }
	// BW1W120 0050c460 BW1M119 012abe30
	GDanceInfo* GetInfo();
	// BW1W120 0050c340 BW1M119 012ac220
	void SetWorshipSpeed(float speed);
	// BW1W120 0050c090 BW1M119 012ac5b0
	void SetStateOfEveryVillagerDancing(VILLAGER_STATES state);
	// BW1W120 0050c0f0 BW1M119 012ac4a0
	void SetStateOfEveryVillagerDancingToDecideWhatToDo();
	// BW1W120 0050beb0 BW1M119 012ac7c0
	float CalculateAverageLifeDesiredByDancers();
	// BW1W120 0050bf20 BW1M119 012ac6a0
	float CalculateFoodNeededByDancers();
	// BW1W120 0050c3d0 BW1M119 012ac0d0
	Living* FindLiving(int(__cdecl* callback)(GameThingWithPos*, SCRIPT_OBJECT_TYPE, uint32_t), SCRIPT_OBJECT_TYPE type,
	                   uint32_t subtype);
#ifndef VERSION_BW1W100
	// BW1W120 0050c150 BW1M119 null
	void ValidateDancers(WorshipSite* site);
	// BW1W120 0050bd90 BW1M119 null
	bool32_t AreMostDancersMoving();
	// BW1W120 0050be20 BW1M119 null
	float CalculateAverageFoodDesireByDancers();
	// BW1W120 0050bfb0 BW1M119 null
	void CallFunctionOnDancersWithLife(void (Living::*function)(), float life);
	// BW1W120 0050c030 BW1M119 null
	void CallFunctionOnDancers(void (Living::*function)());
	// BW1W120 0050c1a0 BW1M119 null
	bool32_t GetRandomVillagerDancer(Living** dancer);
	// BW1W120 0050c220 BW1M119 null
	static void LoadDanceForAllDances(const char* file_name);
#endif
};

#endif /* BW1_DECOMP_DANCE_INCLUDED_H */
