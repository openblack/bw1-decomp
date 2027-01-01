#ifndef BW1_DECOMP_FIRE_FLY_INCLUDED_H
#define BW1_DECOMP_FIRE_FLY_INCLUDED_H

#include <assert.h>                               /* For static_assert */
#include <stdint.h>                               /* For uint32_t, uint8_t */
#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>     /* For struct LHListNode */

#include "MapCoords.h" /* For struct MapCoords */
#include "Object.h"    /* For struct Object */

// Forward Declares

class Base;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct LH3DSprite;
class LHOSFile;
class PhysicsObject;

enum FIRE_FLY_STATE
{
	FIRE_FLY_STATE_HIDDEN = 0,
	FIRE_FLY_STATE_MILLING = 1,
	FIRE_FLY_STATE_GOING_HOME = 2,
	FIRE_FLY_STATE_GOING_TO_MILL = 3,
};

enum FIRE_FLY_FLAG
{
	FIRE_FLY_FLAG_HIDING = 1 << 0,
};

class FireFly : public Object
{
public:
	// BW1W120 0052b600 BW1M119 010dcb20
	static void CheckForFireFly(const MapCoords& coords);
	// BW1W120 0052b790 BW1M119 010152e0
	static void DrawAll();
	// BW1W120 0052a1e0 BW1M119 010deda0
	static void OnClearMap();
	// BW1W120 0052b7a0 BW1M119 0107fcb0
	static void ProcessAll();
	// BW1W120 0052b4c0 BW1M119 010dcc30
	static void SendAllHome();
	// BW1W120 0052b350 BW1M119 010dcf00
	static void SendAllOut();
	// BW1W120 0052b200 BW1M119 010dd200
	static void SendAllOutOnce();

	LHListNode<FireFly> next;               /* 0x54 */
	LH3DSprite*         Sprite;             /* 0x58 */
	FIRE_FLY_STATE      State;              /* 0x5c */
	MapCoords           HidePos;            /* 0x60 */
	MapCoords           MillPos;            /* 0x6c */
	MapCoords           OldPos;             /* 0x78 */
	LHPoint             DrawPos;            /* 0x84 */
	float               Time;               /* 0x90 */
	float               Brightness;         /* 0x94 */
	float               Progress;           /* 0x98 */
	float               JourneyTime;        /* 0x9c */
	float               Speed;              /* 0xa0 */
	float               WobbleSpeed;        /* 0xa4 */
	float               LargeOrbitPhase[3]; /* 0xa8 */
	float               SmallOrbitPhase[3]; /* 0xb4 */
	uint8_t             FireFlyFlags;       /* 0xc0 */

	// Override methods

	// BW1W120 0052a490 BW1M119 010de920
	virtual ~FireFly();
	// BW1W120 0052a4c0 BW1M119 010de7f0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0052a2f0 BW1M119 010db2b0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_FIREFLY; }
	// BW1W120 0052bbc0 BW1M119 010db470
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0052b870 BW1M119 010dbcb0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0052a300 BW1M119 010db2f0
	virtual char* GetDebugText() { return "FireFly:"; }
	// BW1W120 0052a1d0 BW1M119 010deeb0
	virtual bool32_t IsMoving() const;
	// BW1W120 0052aa90 BW1M119 010dde70
	virtual void Draw();
	// BW1W120 0052a510 BW1M119 010de690
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 0052a1a0 BW1M119 010def70
	virtual bool InteractsWithPhysicsObjects();
	// BW1W120 0052a1b0 BW1M119 010def20
	virtual void ReactToPhysicsImpact(PhysicsObject* physics, bool transferred_damage);
	// BW1W120 0052a1c0 BW1M119 010deee0
	virtual bool32_t CanBecomeAPhysicsObject();
	// BW1W120 0052bf10 BW1M119 010db330
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);

	// BW1W120 0052a200 BW1M119 010dec40
	static FireFly* Create(const MapCoords& coords);

	// Constructors

	// BW1W120 0052a280 BW1M119 010deb50
	FireFly(const MapCoords& coords);
	// BW1W120 0052a340 BW1M119 010deac0
	FireFly();

	// BW1W120 0052b630 BW1M119 010dc9e0
	static void SetSpellRewardProbability(MAGIC_TYPE type, float probability);
	// BW1W120 0052b670 BW1M119 010dc900
	static void SaveSpellRewardProbs(LHOSFile& file);
	// BW1W120 0052b6f0 BW1M119 010dc730
	static void CreateRandomSpell(const MapCoords& coords);
	// BW1W120 0052a5d0 BW1M119 010de580
	static void FindLightToMillAt(const MapCoords& pos, MapCoords* result);
	// BW1W120 0052a670 BW1M119 010de360
	static Object* FindRandomMillObjectForFly(const MapCoords& pos, float radius);
	// BW1W120 0052a7a0 BW1M119 010de140
	static Object* FindRandomHideObjectForFly(const MapCoords& pos, float radius);
	// BW1W120 0052a8d0 BW1M119 010de070
	static void FindPlaceToHide(const MapCoords& pos, MapCoords* result);

	// BW1W120 0052a380 BW1M119 010de9c0
	void SetToZero();
	// BW1W120 0052aa10 BW1M119 010ddec0
	void GoHideAtPos(const MapCoords& pos);
	// BW1W120 0052a950 BW1M119 010ddf80
	void GoMillAtPos(const MapCoords& pos);
	// BW1W120 0052af90 BW1M119 010dd590
	void ProcessFly();
	// BW1W120 0052abc0 BW1M119 010dd940
	void UpdateDrawPos();
	// BW1W120 0052aaa0 BW1M119 010ddd20
	void DrawFly();
};

static_assert(sizeof(FireFly) == 0xc4, "Data type is of wrong size");

#endif /* BW1_DECOMP_FIRE_FLY_INCLUDED_H */
