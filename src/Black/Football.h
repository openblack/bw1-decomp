#ifndef BW1_DECOMP_FOOTBALL_INCLUDED_H
#define BW1_DECOMP_FOOTBALL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For enum LH3DObject__ObjectType */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>      /* For struct LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>        /* For struct LHListNode */

#include "Abode.h"     /* For struct Abode */
#include "LHPTR.h"     /* For class LHPTR */
#include "MapCoords.h" /* For struct MapCoords */

enum FOOTBALL_SUBSTATES_ATTACKER
{
	FOOTBALL_SUBSTATES_ATTACKER_SHOOT = 0x0,
	FOOTBALL_SUBSTATES_ATTACKER_PASS = 0x1,
	FOOTBALL_SUBSTATES_ATTACKER_LOB_NEAR_GOAL = 0x2,
	FOOTBALL_SUBSTATES_ATTACKER_DRIBBLE = 0x3,
	FOOTBALL_SUBSTATES_ATTACKER_MOVE_TO_BE_PASSED = 0x4,
	FOOTBALL_SUBSTATES_ATTACKER_GO_TO_BALL = 0x5,
	FOOTBALL_SUBSTATES_ATTACKER_GO_HOME = 0x6,
	FOOTBALL_SUBSTATES_ATTACKER_IDLE = 0x7,
	_FOOTBALL_SUBSTATES_ATTACKER_COUNT = 0x8
};

enum FOOTBALL_SUBSTATES_DEFENDER
{
	FOOTBALL_SUBSTATES_DEFENDER_SAVE = 0x0,
	FOOTBALL_SUBSTATES_DEFENDER_CLEAR = 0x1,
	FOOTBALL_SUBSTATES_DEFENDER_DRIBBLE = 0x2,
	FOOTBALL_SUBSTATES_DEFENDER_PASS = 0x3,
	FOOTBALL_SUBSTATES_DEFENDER_MARK = 0x4,
	FOOTBALL_SUBSTATES_DEFENDER_GO_TO_BALL = 0x5,
	FOOTBALL_SUBSTATES_DEFENDER_GO_HOME = 0x6,
	FOOTBALL_SUBSTATES_DEFENDER_IDLE = 0x7,
	_FOOTBALL_SUBSTATES_DEFENDER_COUNT = 0x8
};

enum FOOTBALL_SUBSTATES_GOALIE
{
	FOOTBALL_SUBSTATES_GOALIE_SAVE = 0x0,
	FOOTBALL_SUBSTATES_GOALIE_CLEAR = 0x1,
	FOOTBALL_SUBSTATES_GOALIE_LOOK = 0x2,
	FOOTBALL_SUBSTATES_GOALIE_PASS = 0x3,
	FOOTBALL_SUBSTATES_GOALIE_GO_TO_BALL = 0x4,
	FOOTBALL_SUBSTATES_GOALIE_GO_HOME = 0x5,
	FOOTBALL_SUBSTATES_GOALIE_IDLE = 0x6,
	_FOOTBALL_SUBSTATES_GOALIE_COUNT = 0x7
};

// Forward Declares

class Ball;
class Base;
class Creature;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct LH3DBoundingBox;
struct LH3DMesh;
struct MapCoords;
class MultiMapFixed;
class Object;
class Villager;

class Football : public Abode
{
public:
	enum FOOTBALL_STATES // fabricated enumerator names
	{
		FOOTBALL_STATES_0 = 0x0,
		FOOTBALL_STATES_1 = 0x1,
		FOOTBALL_STATES_2 = 0x2,
		FOOTBALL_STATES_3 = 0x3,
		FOOTBALL_STATES_4 = 0x4,
	};

	GameThing*           SavedThing;
	Villager*            Players[10];
	uint32_t             field_0xf0[20];
	uint32_t             field_0x140;
	LHListNode<Football> next;
	uint32_t             field_0x148;
	LH3DMapCoords        field_0x14c[12];
	uint32_t             Functional;
	uint32_t             field_0x1e0;
	uint8_t              field_0x1e4;
	uint32_t             field_0x1e8;
#if !defined(VERSION_BW1W100)
	uint32_t field_0x1ec;
#endif
	uint8_t                 field_0x1f0;
	uint32_t                field_0x1f4;
	uint8_t                 field_0x1f8;
	uint32_t                field_0x1fc;
	FOOTBALL_STATES         PlayState;
	uint32_t                field_0x204;
	uint32_t                field_0x208;
	uint32_t                field_0x20c;
	uint32_t                field_0x210;
	uint8_t                 HomeScore;
	uint8_t                 AwayScore;
	uint32_t                field_0x218;
	uint32_t                field_0x21c;
	Villager*               Referee;
	LHLinkedList<Villager*> HomeTeam;
	LHLinkedList<Villager*> AwayTeam;
	LHLinkedList<Villager*> NearestToEnemyGoal[2];
	Object*                 MarkTargets[2];
	uint32_t                field_0x24c;
	uint32_t                field_0x250;
	Villager*               BallChaser;
	Ball*                   TheBall;
	LHPTR<Villager>         MexicanWave[40];
	bool32_t                AvailableToVillagers;
	uint32_t                GoalTimer;
	int                     ScoringSide;
	uint32_t                PlayStateTimer;
	float                   field_0x30c;
	uint32_t                field_0x310;
	uint32_t                field_0x314;

	// Override methods

	// BW1W120 00531430 BW1M119 012c07e0
	virtual void DeleteDependancys();
	// BW1W120 00531380 BW1M119 012c0b20
	virtual void MakeFunctional();
	// BW1W120 00531300 BW1M119 012bc180
	virtual bool32_t CanBeHiddenIn();
	// BW1W120 00531360 BW1M119 012c0c20
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00532220 BW1M119 012bf2b0
	virtual float GetVillagerActivityDesire(Villager* param_1);
	// BW1W120 00532190 BW1M119 012bf3e0
	virtual uint32_t SetVillagerActivity(Villager* param_1);
	// BW1W120 00531320 BW1M119 012bc200
	virtual char* GetDebugText();
	// BW1W120 005336e0 BW1M119 012bc370
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 005332a0 BW1M119 012bcc70
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00531310 BW1M119 012bc1c0
	virtual uint32_t GetSaveType();
	// BW1W120 00531180 BW1M119 012c0e50
	virtual uint32_t GetCreatureBeliefType();
	// BW1W120 00531280 BW1M119 012bbfa0
	virtual bool32_t IsFootball();
	// BW1W120 00531e40 BW1M119 012bfa40
	virtual float ReduceLife(float value, GPlayer* player);
	// BW1W120 00533e40 BW1M119 012c1cc0
	virtual uint32_t Process();
	// BW1W120 00531610 BW1M119 012c0660
	virtual void Draw();
	// BW1W120 00530f80 BW1M119 012c0e90
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 005312e0 BW1M119 012bc0f0
	virtual LH3DObject::ObjectType Get3DType();
	// BW1W120 00531930 BW1M119 012c0490
	virtual bool InteractsWithPhysicsObjects();
	// BW1W120 005312f0 BW1M119 012bc130
	virtual bool32_t CreatureMustAvoid(Creature* param_1);
	// BW1W120 00533b30 BW1M119 012bc240
	virtual MapCoords GetDoorPos();
	// BW1W120 00531290 BW1M119 012bbfe0
	virtual bool32_t IsRepaired();
	// BW1W120 005312b0 BW1M119 012bc050
	virtual bool32_t IsBuilt();

	// BW1W120 inlined BW1M119 inlined
	Football() : SavedThing(NULL) {}
	// BW1W120 00531190 BW1M119 012c0ca0
	Football(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale, float food,
	         int wood);

	// BW1W120 00cd01d0 BW1M119 null
	// BW1WCI 00d4a210 BW1MCI119 null
	static LH3DMesh* Mesh;

	// Static methods

	// BW1W120 005315a0 BW1M119 012c06b0
	static Football* Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
	                        float food, int wood);

	// Non-virtual methods

	// BW1W120 005313e0 BW1M119 012c0aa0
	void CreateBall();
	// BW1W120 00531410 BW1M119 012c0a10
	Ball* GetBall();
	// BW1W120 00531c20 BW1M119 012bfdb0
	bool32_t StopGame();
	// BW1W120 00531fd0 BW1M119 012bf550
	void StopFootballGame();
	// BW1W120 00532500 BW1M119 012bedd0
	bool32_t AddVillagerToTeam(Villager* villager, int side);
	// BW1W120 005325d0 BW1M119 012bebf0
	bool32_t RemoveVillagerFromTeam(Villager* villager);
	// BW1W120 00532730 BW1M119 012be950
	bool32_t AddReferee(Villager* villager);
	// BW1W120 00532810 BW1M119 012be680
	bool32_t RemovePlayerFromSide(int side);
	// BW1W120 inlined BW1M119 014f88c0
	uint32_t GetNumberOfPeopleInHomeTeam() const { return HomeTeam.count; }
	// BW1W120 inlined BW1M119 014f8870
	uint32_t GetNumberOfPeopleInAwayTeam() const { return AwayTeam.count; }
	// BW1W120 inlined BW1M119 014e5230
	uint32_t GetNumberOfPeoplePlayingFootball() const
	{
		return GetNumberOfPeopleInHomeTeam() + GetNumberOfPeopleInAwayTeam();
	}
	// BW1W120 005326e0 BW1M119 012be9e0
	bool32_t RemoveVillagerFromMexicanWave(Villager* villager);
	// BW1W120 00532eb0 BW1M119 012bdc40
	void PerturbTarget(MapCoords* target, Villager* player);
	// BW1W120 00532960 BW1M119 012be4d0
	bool32_t IsPlayerOnHomeTeam(Villager* villager);
	// BW1W120 00532c80 BW1M119 012bdfa0
	MapCoords GetGoalPosition(unsigned long home_team);
	// BW1W120 005347c0 BW1M119 012c19c0
	int GetHowCloseToBallIndex(Villager* villager);
	// BW1W120 00534820 BW1M119 012c18f0
	int GetHowCloseToGoalIndex(Villager* villager);
	// BW1W120 00534860 BW1M119 012c1840
	void SetPlayState(FOOTBALL_STATES state);
	// BW1W120 00531ce0 BW1M119 012bfa80
	void SetToZero();
	// BW1W120 00531940 BW1M119 012c0370
	void GoalHasBeenScored(int side);
	// BW1W120 005324c0 BW1M119 012bef70
	void GetPointInfoFromMesh();
	// BW1W120 005319e0 BW1M119 null
	void SetFunctional(uint32_t functional);
	// BW1W120 005319f0 BW1M119 null
	uint32_t GetFunctional();
	// BW1W120 00531e50 BW1M119 012bf890
	bool32_t ProcessBall(Ball* ball);
	// BW1W120 00532990 BW1M119 012be160
	bool32_t IsInsideGoal(Ball* ball, unsigned long side);
	// BW1W120 005324d0 BW1M119 null
	bool32_t IsInsidePitch(const LH3DBoundingBox& box, LHPoint point);
};

#endif /* BW1_DECOMP_FOOTBALL_INCLUDED_H */
