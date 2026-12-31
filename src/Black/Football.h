#ifndef BW1_DECOMP_FOOTBALL_INCLUDED_H
#define BW1_DECOMP_FOOTBALL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For enum LH3DObject__ObjectType */
#include <Lionhead/LHLib/ver5.0/LHFastPointer.h>     /* For class LHFastPointer */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>      /* For struct LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>        /* For struct LHListNode */

#include "Abode.h"     /* For struct Abode */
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

#define FOOTBALL_ATTACKERS_PER_ROW  5
#define FOOTBALL_DEFENDERS_PER_ROW  3
#define FOOTBALL_SUB_STATE_TURNS    20
#define FOOTBALL_ATTACKER_ROW_WIDTH 0.8f
#define FOOTBALL_DEFENDER_ROW_WIDTH 0.5f
#define FOOTBALL_ATTACKER_LINE      0.33f
#define FOOTBALL_DEFENDER_LINE      -0.76f
#define FOOTBALL_ROW_SPACING        0.1f
#define FOOTBALL_DOOR_DISTANCE      -8.0f
#define FOOTBALL_TEAM_SIZE          5
#define FOOTBALL_MIN_PLAYER_AGE     15
#define FOOTBALL_DESIRE_TURNS       1800

#define FOOTBALL_DEBUG_CATEGORY         4
#define FOOTBALL_MAX_BALL_DISTANCE      100.0f
#define FOOTBALL_MAX_HELD_BALL_DISTANCE 80.0f
#define FOOTBALL_KICK_OFF_WAIT_SECONDS  30.0f
#define FOOTBALL_ABANDON_SECONDS        180.0f
#define FOOTBALL_MEXICAN_WAVE_TURNS     0x100
#define FOOTBALL_GOAL_CELEBRATION_TURNS 70

enum FOOTBALL_PLAYERS_STATUS
{
	FOOTBALL_PLAYERS_STATUS_WAITING = 0x0,
	FOOTBALL_PLAYERS_STATUS_READY = 0x1,
	FOOTBALL_PLAYERS_STATUS_MISSING = 0x25,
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
	enum FOOTBALL_STATES
	{
		FOOTBALL_STATES_WAITING_FOR_PLAYERS = 0x0,
		FOOTBALL_STATES_IN_PLAY = 0x1,
		FOOTBALL_STATES_PAUSED = 0x2,
		FOOTBALL_STATES_SCORED = 0x3,
		FOOTBALL_STATES_ENDED = 0x4,
		_FOOTBALL_STATES_COUNT = 0x5
	};

	GameThing*           SavedThing;
	Villager*            Players[10];
	GameThing*           Spectators[20];
	GameThing*           TrackedThing;
	LHListNode<Football> next;
	uint32_t             field_0x148;
	LH3DMapCoords        MeshPoints[12];
	uint32_t             Functional;
	uint32_t             field_0x1e0;
	uint8_t              field_0x1e4;
	uint32_t             MatchTicks;
#if !defined(VERSION_BW1W100)
	uint32_t LastMatchTurn;
#endif
	uint8_t                 NumSpectators;
	uint32_t                field_0x1f4;
	uint8_t                 field_0x1f8;
	uint32_t                field_0x1fc;
	FOOTBALL_STATES         PlayState;
	bool32_t                ReadyForKickOff;
	uint32_t                TurnCounter;
	uint32_t                field_0x20c;
	uint32_t                MexicanWaveTimer;
	uint8_t                 HomeScore;
	uint8_t                 AwayScore;
	uint32_t                NumInMexicanWave;
	uint32_t                MexicanWaveIndex;
	Villager*               Referee;
	LHLinkedList<Villager*> HomeTeam;
	LHLinkedList<Villager*> AwayTeam;
	LHLinkedList<Villager*> NearestToEnemyGoal[2];
	Object*                 MarkTargets[2];
	Villager*               NearestDefenderToBall[2];
	Villager*               BallChaser;
	Ball*                   TheBall;
	LHFastPointer<Villager> MexicanWave[40];
	bool32_t                AvailableToVillagers;
	uint32_t                GoalTimer;
	int                     ScoringSide;
	uint32_t                PlayStateTimer;
	LHPoint                 BallDirection;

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
	virtual float GetVillagerActivityDesire(Villager* villager);
	// BW1W120 00532190 BW1M119 012bf3e0
	virtual uint32_t SetVillagerActivity(Villager* villager);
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
	virtual bool32_t CreatureMustAvoid(Creature* creature);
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

	// BW1W120 00cd01d0 BW1M119 01b13a20
	// BW1WCI 00d4a210 BW1MCI119 01ba82d0
	static LH3DMesh* Mesh;

	// Static methods

	// BW1W120 005315a0 BW1M119 012c06b0
	static Football* Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
	                        float food, int wood);

	// Non-virtual methods

#if !defined(VERSION_BW1W100)
	// BW1W120 00531620 BW1M119 null
	int AddPlayer(Villager* villager);
	// BW1W120 005316b0 BW1M119 null
	int GetPlayerIndex(Villager* villager);
	// BW1W120 005316d0 BW1M119 null
	FOOTBALL_PLAYERS_STATUS GetPlayersStatus();
	// BW1W120 00531720 BW1M119 null
	MapCoords GetPlayerStartPos(Villager* villager);
	// BW1W120 005317a0 BW1M119 null
	MapCoords AddSpectatorAtEdge(Villager* villager);
	// BW1W120 005318d0 BW1M119 null
	MapCoords GetCentrePos();
	// BW1W120 005318f0 BW1M119 null
	LH3DMapCoords GetMeshPointForSide(bool home_team);
	// BW1W120 00532790 BW1M119 null
	bool32_t MoveSpectatorToTeam();
	// BW1W120 00532d60 BW1M119 null
	bool32_t IsNearestToBall(Villager* villager);
#endif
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
	// BW1W120 005322e0 BW1M119 012bf110
	MapCoords GetSpectatorPositionInWorld(Villager* villager);
	// BW1W120 00532400 BW1M119 012befb0
	MapCoords GetPlayerPositionInWorld(Villager* villager);
	// BW1W120 00532760 BW1M119 012be8c0
	bool32_t AddSpectator(Villager* villager);
	// BW1W120 005326a0 BW1M119 012beb20
	bool32_t AddVillagerToMexicanWave(Villager* villager);
	// BW1W120 005326e0 BW1M119 012be9e0
	bool32_t RemoveVillagerFromMexicanWave(Villager* villager);
	// BW1W120 00532eb0 BW1M119 012bdc40
	void PerturbTarget(MapCoords* target, Villager* player);
	// BW1W120 00532900 BW1M119 012be570
	bool32_t HasMostPlayersGotIntoPosition();
	// BW1W120 inlined BW1M119 012c2a30
	bool32_t HasMostHomeTeamPositionsBeenFilled() const { return HomeTeam.count > 2; }
	// BW1W120 inlined BW1M119 012c29d0
	bool32_t HasMostAwayTeamPositionsBeenFilled() const { return AwayTeam.count > 2; }
	// BW1W120 00532960 BW1M119 012be4d0
	bool32_t IsPlayerOnHomeTeam(Villager* villager);
	// BW1W120 00532c80 BW1M119 012bdfa0
	MapCoords GetGoalPosition(unsigned long home_team);
	// BW1W120 00532f60 BW1M119 012bdaf0
	MapCoords GetHomePos(Villager* villager, unsigned long side);
	// BW1W120 00533000 BW1M119 012bd970
	MapCoords GetAttackerHomePos(unsigned long index, unsigned long side);
	// BW1W120 00533090 BW1M119 012bd7f0
	MapCoords GetDefenderHomePos(unsigned long index, unsigned long side);
	// BW1W120 00533120 BW1M119 inlined
	float GetPosAcrossRow(unsigned long index, unsigned long count, float width);
	// BW1W120 005331a0 BW1M119 012bd610
	MapCoords GetPosFromCentre(float across, float along, unsigned long side);
	// BW1W120 005346f0 BW1M119 012c1b60
	void AssignTeamMembersTasks(LHLinkedList<Villager*>& team);
	// BW1W120 005347a0 BW1M119 012c1ac0
	void AssignTeamMembersSubTasks(LHLinkedList<Villager*>& team);
	// Inliner IL size: 83
	// BW1W120 inlined BW1M119 inlined
	static int GetIndexInList(LHLinkedList<Villager*>& list, Villager* villager)
	{
		int index = 0;
		for (LHLinkedNode<Villager*>* node = list.GetStart(); node != NULL; node = node->next.Get(), index++)
		{
			if (node->payload == villager)
			{
				return index;
			}
		}
		return -1;
	}
	// BW1W120 005347c0 BW1M119 012c19c0
	int GetHowCloseToBallIndex(Villager* villager);
	// BW1W120 00534820 BW1M119 012c18f0
	int GetHowCloseToGoalIndex(Villager* villager);
	// BW1W120 00534860 BW1M119 012c1840
	void SetPlayState(FOOTBALL_STATES state);
	// BW1W120 005348b0 BW1M119 null
	LHLinkedList<Villager*>& GetTeam(Villager* villager);
#if !defined(VERSION_BW1W100)
	// BW1W120 005348e0 BW1M119 null
	LHLinkedList<Villager*>& GetOpposingTeam(Villager* villager);
#endif
	// BW1W120 00534910 BW1M119 012c1620
	void SortList(LHLinkedList<Villager*>& list, unsigned long side);
	// BW1W120 00534aa0 BW1M119 012c1240
	void SortNearestToEnemyGoal();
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
