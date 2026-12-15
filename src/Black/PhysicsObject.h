#ifndef BW1_DECOMP_PHYSICS_OBJECT_INCLUDED_H
#define BW1_DECOMP_PHYSICS_OBJECT_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LHMatrix.h> /* For struct LHMatrix */
#include <Lionhead/LH3DLib/development/LHPoint.h>  /* For struct LHPoint */

#include <Lionhead/LH3DLib/development/PhysOb.h> /* For struct PhysOb */

#include "Base.h" /* For struct Base */

#define PHYSICS_OBJECT_ALLOCATION_STEP 16
#define PHYSICS_PREDICTION_FRAMES      16
#define PHYSICS_STEPS_PER_TURN         20

#define PHYSICS_MAX_SOUND_EVENTS       128
#define PHYSICS_SOUND_EVENT_TURNS      2
#define PHYSICS_DUST_COLOUR            0x50806040
#define PHYSICS_SPLASH_COLOUR          0x28c8f0f4
#define PHYSICS_DRY_LAND_ALTITUDE      3
#define PHYSICS_SPLASH_FRAME           63
#define PHYSICS_RIPPLE_ALTITUDE        0.1f
#define PHYSICS_IMPACT_PARTICLES       6
#define PHYSICS_PARTICLE_RANGE         100
#define PHYSICS_PARTICLE_SPEED_DIVISOR 50.0f

#define PHYSICS_UNDERWATER_ROOT_SCALE 0.2f

#define PHYSICS_LOW_LIFE          0.01f
#define PHYSICS_SINK_DENSITY_STEP 0.01f
#define PHYSICS_MAX_VISITED_CELLS 512
#define PHYSICS_TURN_DURATION     0.1f
#define PHYSICS_FLYBY_DISTANCE_SQ (10.0f * 10.0f)
#define PHYSICS_FLYBY_SPEED_SQ    (20.0f * 20.0f)
#define PHYSICS_FLYBY_SAMPLES     (LH_SAMPLE_G_ROCKPAST_05 - LH_SAMPLE_G_ROCKPAST_01 + 1)
#define PHYSICS_TREE_TILT         0.98f
#define PHYSICS_TREE_SOUND_HEIGHT 10.0f
#define PHYSICS_MIN_IMPACT_SQ     0.0001f
#define PHYSICS_LIGHT_IMPACT      1.25f
#define PHYSICS_HEAVY_IMPACT      3.0f

class GInterfaceStatus;
class GPlayer;
class Object;

enum PHYSICS_OBJECT_FLAG
{
	PHYSICS_OBJECT_FLAG_ACTIVE = 0x1,
	PHYSICS_OBJECT_FLAG_PUSHED = 0x2,
	PHYSICS_OBJECT_FLAG_FROM_HAND = 0x4,
	PHYSICS_OBJECT_FLAG_LANDED = 0x8,
	PHYSICS_OBJECT_FLAG_SKIP_VERTEX_CHECKS = 0x10,
	PHYSICS_OBJECT_FLAG_WAS_PAPER = 0x20,
	PHYSICS_OBJECT_FLAG_WAS_DISAPPEARING = 0x40,
	PHYSICS_OBJECT_FLAG_ALWAYS_REMAINS_IN_SYSTEM = 0x80,
};

enum PHYSICS_OBJECT_TYPE
{
	PHYSICS_OBJECT_TYPE_NORMAL = 0,
	PHYSICS_OBJECT_TYPE_VILLAGER = 1,
	PHYSICS_OBJECT_TYPE_FALLING_TREE = 2,
	PHYSICS_OBJECT_TYPE_FALLEN_TREE = 3,
};

class PhysicsObject : public Base
{
public:
	// BW1W120 006442b0 BW1M119 0111dbd0
	static void DeleteAll();
	// BW1W120 00644fc0 BW1M119 0103b7a0
	static void GameTurnUpdate();
	// BW1W120 00646de0 BW1M119 01015f30
	static void DrawAll();
	// BW1W120 00646950 BW1M119 0111bc70
	static PhysicsObject* SearchForPhysicsObject(Object* object);
	// BW1W120 00646980 BW1M119 0111bb70
	static Object* FindObject(bool32_t(__cdecl* check)(GameThingWithPos* thing, SCRIPT_OBJECT_TYPE type,
	                                                   uint32_t subtype),
	                          SCRIPT_OBJECT_TYPE type, uint32_t subtype);
	// BW1W120 006443a0 BW1M119 0111d510
	static PhysicsObject* AddObject(Object* object, const LHPoint& velocity, const LHPoint& angular_velocity,
	                                Object* thrower, GInterfaceStatus* status);
	// BW1W120 00646a00 BW1M119 0111b470
	static Object* RemoveObject(Object* object, bool insert_back_into_map, bool end_physics);
	// BW1W120 00644800 BW1M119 0111d080
	static void RaiseUntilNotIntersecting(PhysicsObject** physics_object);
	// BW1W120 00646fe0 BW1M119 01092110
	static void DrawAllUnderWater();
	// BW1W120 00646d60 BW1M119 0111b350
	static void RemoveReferencesToObject(Object* object);
	// BW1W120 006464f0 BW1M119 0111bd00
	static void AttemptToAddSoundEvent(PhysicsObject* physics_object, LHPoint& position, Object* object, Object* hit_by,
	                                   long type);
	// BW1W120 00644f20 BW1M119 0111cb40
	static void UpdateFakeObject(long count);
	// BW1W120 00644df0 BW1M119 0111cd50
	static void InternalAddToSystem(Object* object);
	// BW1W120 00644c40 BW1M119 0111cf00
	static void MakeSureEndSlotIsFree();

	// BW1W120 00644f00 BW1M119 0111ccf0
	Object* GetGameObjectWhoHitMe();
	// BW1W120 00644f10 BW1M119 0111cc90
	GInterfaceStatus* GetInterfaceStatusWhoHitMe();

	// BW1W120 00d47814
	static PhysicsObject* Objects;
	// BW1W120 00d47818
	static int NumObjects;
	// BW1W120 00d4781c
	static int MaxObjects;
	// BW1W120 00d47820
	static int NumSoundEvents;
	// BW1W120 00d4782c
	static bool32_t UpdatingPhysics;
	// BW1W120 00d47088 BW1M119 01a202b4
	static PhysOb PredictionPhysOb;
	// BW1W120 00d47824 BW1M119 01a20430
	static uint32_t PredictionActive;
	// BW1W120 00d47828 BW1M119 01a202b0
	static Object* PredictionObject;

	float               ImpactDamage;
	LHPoint             ImpactForce;
	Object*             object;
	Object*             CollidedWith;
	PhysicsObject*      WhoHitMe;
	GInterfaceStatus*   status;
	PhysOb              Physics;
	PHYSICS_OBJECT_TYPE Type;
	LHMatrix            Matrix;
	union {
		uint32_t Flags;
		struct
		{
			uint32_t Active : 1;
			uint32_t Pushed : 1;
			uint32_t FromHand : 1;
			uint32_t Landed : 1;
			uint32_t SkipVertexChecks : 1;
			uint32_t WasPaper : 1;
			uint32_t WasDisappearing : 1;
			uint32_t AlwaysRemainsInSystem : 1;
		};
	};

	// Override methods

	// BW1W120 00644390 BW1M119 0111d940
	virtual ~PhysicsObject();

	// Constructors

	// BW1W120 00644330 BW1M119 0111d9d0
	PhysicsObject();

	// Non-virtual methods

	// BW1W120 00647460 BW1M119 0111b100
	GPlayer* GetPlayer();
#ifndef VERSION_BW1W100
	// BW1W120 006469d0
	static PhysicsObject* GetLastObject();
	// BW1W120 00647470
	GPlayer* GetPlayerWhoHitMe();
#endif
};

#endif /* BW1_DECOMP_PHYSICS_OBJECT_INCLUDED_H */
