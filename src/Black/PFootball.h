#ifndef BW1_DECOMP_P_FOOTBALL_INCLUDED_H
#define BW1_DECOMP_P_FOOTBALL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum PFOOTBALL_POSITION_INFO */
#include <re_common.h>   /* For bool32_t */

#include "LHPTR.h"                /* For class LHPTR */
#include "MapCoords.h"            /* For struct MapCoords */
#include "MultiMapFixed.h"        /* For struct MultiMapFixed */
#include "PlannedMultiMapFixed.h" /* For struct PlannedMultiMapFixed */

#define PFOOTBALL_MESH_PATH ".\\data\\football.l3d"

// Forward Declares

class Base;
class GPFootballInfo;
class GPlayer;
class GameThing;
struct LH3DMesh;
class LHOSFile;
class Object;
class PBall;
class Town;
class Villager;

enum PFOOTBALL_STATE
{
	PFOOTBALL_STATE_NONE = 0x0,
	PFOOTBALL_STATE_WAITING_FOR_PLAYERS = 0x1,
	PFOOTBALL_STATE_FULL = 0x2,
	PFOOTBALL_STATE_STARTED = 0x3,
};

enum PFOOTBALL_BALL_STATE
{
	PFOOTBALL_BALL_STATE_NONE = 0x0,
	PFOOTBALL_BALL_STATE_NOT_READY = 0x1,
	PFOOTBALL_BALL_STATE_READY = 0x2,
};

class PFootball : public MultiMapFixed
{
public:
	PFOOTBALL_STATE      State; /* 0x7c */
	PFOOTBALL_BALL_STATE BallState;
	LHPTR<PBall>         Ball;
	LHPTR<Town>          town;
	LHPTR<Villager>      Players[PFOOTBALL_POSITION_INFO_LAST];
	uint8_t              field_0xb4[0x8];

	// Override methods

	// BW1W120 006438e0 BW1M119 null
	virtual GPlayer* GetPlayer() { return NULL; }
	// BW1W120 006438f0 BW1M119 null
	virtual bool32_t IsRepaired() { return GetPercentRepaired() >= 1.0f; }
	// BW1W120 00643910 BW1M119 null
	virtual bool32_t IsBuilt()
	{
		if ((FixedFlags & FIXED_FLAG_UNDER_CONSTRUCTION) == FIXED_FLAG_UNDER_CONSTRUCTION)
		{
			return false;
		}
		return GetPercentBuilt() >= 1.0f;
	}
	// BW1W120 00643940 BW1M119 null
	virtual MESH_LIST GetMesh() const { return info->GetMesh(); }
	// BW1W120 00643950 BW1M119 null
	virtual bool32_t IsPlaytimeStructure() { return true; }
	// BW1W120 00643960 BW1M119 null
	virtual bool32_t IsPlaytimeStarted() { return State == PFOOTBALL_STATE_STARTED; }
	// BW1W120 00643970 BW1M119 null
	virtual void SetTown(Town* town) { this->town = town; }
	// BW1W120 00643980 BW1M119 null
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords) { return 0; }
	// BW1W120 006439c0 BW1M119 null
	virtual ~PFootball();
	// BW1W120 00643a60 BW1M119 null
	virtual PlannedMultiMapFixed* ConvertToPlanned();
	// BW1W120 00643fd0 BW1M119 null
	virtual void Draw();
	// BW1W120 00644030 BW1M119 null
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 00644200 BW1M119 null
	virtual bool32_t AddPlaytimeVillager(Villager* villager);

	// Constructors

	// BW1W120 00643820 BW1M119 null
	PFootball(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle, float scale,
	          float percent_built);

	// Static data

	// BW1W120 00d46d78 BW1M119 null
	static LH3DMesh* Mesh;

	// Static methods

	// BW1W120 006439f0 BW1M119 null
	static PFootball* Create(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle,
	                         float scale, float percent_built);

	// Non-virtual methods

	// BW1W120 inlined BW1M119 null
	const GPFootballInfo* GetInfo() const { return (const GPFootballInfo*)info; }
	// BW1W120 00643ad0 BW1M119 null
	PFOOTBALL_POSITION_INFO AddPlayer(Villager* villager);
	// BW1W120 00643b10 BW1M119 null
	PFOOTBALL_POSITION_INFO GetPlayerPosition(Villager* villager);
	// BW1W120 00643b30 BW1M119 null
	MapCoords GetPlayerStartPos(Villager* villager);
	// BW1W120 00643bd0 BW1M119 null
	MapCoords GetRandomEdgePos();
	// BW1W120 00643c10 BW1M119 null
	bool32_t IsReadyForKickOff();
	// BW1W120 00643c30 BW1M119 null
	bool32_t GetDistanceAndAngleToGoal(Villager* villager, uint32_t* distance, uint32_t* angle);
	// BW1W120 00643d10 BW1M119 null
	Villager* GetNearestOpponent(Villager* villager, uint32_t* distance);
	// BW1W120 00643dc0 BW1M119 null
	Villager* GetNearestTeamMate(Villager* villager, uint32_t* distance);
	// BW1W120 00643e70 BW1M119 null
	Villager* GetFurthestOpponent(Villager* villager, uint32_t* distance);
	// BW1W120 00643f20 BW1M119 null
	Villager* GetFurthestTeamMate(Villager* villager, uint32_t* distance);
	// BW1W120 00643fe0 BW1M119 null
	void SetBall(PBall* ball);
	// BW1W120 00644000 BW1M119 null
	void RemoveBall();
	// BW1W120 00644010 BW1M119 null
	void SetBallReady();
	// BW1W120 00644020 BW1M119 null
	void SetBallNotReady();
	// BW1W120 006441d0 BW1M119 null
	void Reset();
};

class PPlannedFootball : public PlannedMultiMapFixed
{
public:
	LHPTR<Town> town;

	// Override methods

	// BW1W120 00643780 BW1M119 null
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 006437b0 BW1M119 null
	virtual MultiMapFixed* CreatePlanned(float percent_built);

	// Constructors

	// BW1W120 00643710 BW1M119 null
	PPlannedFootball(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle, float scale,
	                 float percent_built);

	// Non-virtual methods

	// BW1W120 006437a0 BW1M119 null
	const GPFootballInfo* GetInfo();
};

#endif /* BW1_DECOMP_P_FOOTBALL_INCLUDED_H */
