#ifndef BW1_DECOMP_PHYSICAL_SHIELD_INCLUDED_H
#define BW1_DECOMP_PHYSICAL_SHIELD_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For enum LH3DObject__ObjectType */
#include <Lionhead/LH3DLib/development/LHMatrix.h>   /* For struct LHMatrix */

#include "MapShield.h" /* For struct MapShield */

#define PHYSICAL_SHIELD_IMPACT_COST_SCALE 0.0001f
#define PHYSICAL_SHIELD_MIN_ALPHA         40
#define PHYSICAL_SHIELD_DELETE_TIME_SCALE 1.5f
#define PHYSICAL_SHIELD_RESCALE_THRESHOLD 0.3f

// Forward Declares

class Base;
class EffectValues;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class Living;
struct MapCoords;
class Object;
struct PhysOb;
class PhysicsObject;
class PSysInterface;
class Reaction;
class SpellShield;
class GMapShieldInfo;

struct PhysicalShieldTransform
{
	LHMatrix Matrix;
	float    Scale;
};
static_assert(sizeof(PhysicalShieldTransform) == 0x34, "Data type is of wrong size");

class PhysicalShield : public MapShield
{
public:
	float                   UnusedSavedValue;
	uint32_t                CreationTurn;   /* 0x6c */
	uint8_t                 Alpha;          /* 0x70 */
	PhysicalShieldTransform Transform;      /* 0x74 */
	PhysicalShieldTransform LastTransform;  /* 0xa8 */
	float                   StartScale;     /* 0xdc */
	float                   Scale;          /* 0xe0 */
	float                   StartSpinSpeed; /* 0xe4 */
	float                   EndSpinSpeed;   /* 0xe8 */
	float                   Angle;          /* 0xec */
	float                   BobPhase;       /* 0xf0 */
	GJPSysInterface*        ParticleSystem; /* 0xf4 */
	bool                    Dying;          /* 0xf8 */
	float                   DyingTime;      /* 0xfc */

	// Override methods

	// BW1W120 0072cc50 BW1M119 01538b60
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0072caf0 BW1M119 0153c9c0
	virtual bool GetAlwaysRemainsInPhysicsInternalSystem() { return true; }
	// BW1W120 0072c410 BW1M119 01539430
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0072c700 BW1M119 01538fb0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0072cb00 BW1M119 0153ca20
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PHYSICAL_SHIELD; }
	// BW1W120 0072d7f0 BW1M119 015376a0
	virtual float GetImpressiveValue(Living* living, Reaction* reaction);
	// BW1W120 0072ce60 BW1M119 01538690
	virtual float ApplyEffect(EffectValues& values, int unused);
	// BW1W120 0072ce80 BW1M119 01538620
	virtual uint32_t DestroyedByEffect(GPlayer* player, float damage);
	// BW1W120 0072cea0 BW1M119 015385f0
	virtual void Draw();
	// BW1W120 0072ccb0 BW1M119 01538990
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 0072ce50 BW1M119 01538700
	virtual LH3DObject::ObjectType Get3DType();
	// BW1W120 0072d170 BW1M119 01538120
	virtual bool32_t SetDying();
	// BW1W120 0072cc80 BW1M119 01538ae0
	virtual bool32_t IsEffectReceiver(EffectValues* values);
	// BW1W120 0072d7e0 BW1M119 015377d0
	virtual PHYSICS_CONSTANTS_TYPE GetPhysicsConstantsType();
	// BW1W120 0072ceb0 BW1M119 01538560
	virtual void SetUpPhysOb(PhysOb* phys_ob);
	// BW1W120 0072d600 BW1M119 01537b40
	virtual bool InteractsWithPhysicsObjects();
	// BW1W120 0072d610 BW1M119 01537820
	virtual void ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage);
	// BW1W120 0072cb10 BW1M119 0153ca60
	virtual char* GetDebugText() { return "PhysicalShield:"; }
	// BW1W120 0072d190 BW1M119 01537b90
	virtual void ProcessShield();
	// BW1W120 0072ced0 BW1M119 01538200
	virtual void DrawShield();
	// BW1W120 0072b8e0 BW1M119 0153b740
	virtual bool IsPointDefinietlyWithinShieldVolume(const MapCoords& pos);

	// BW1W120 0072c9f0 BW1M119 01538dd0
	PhysicalShield(const MapCoords& coords, GMapShieldInfo* info, SpellShield* spell, float radius);
	// BW1W120 0072cb50 BW1M119 01538cd0
	PhysicalShield();

	// Non-virtual methods

	// BW1W120 0072cb70 BW1M119 01538c00
	void SetToZero();
	// BW1W120 0072cd40 BW1M119 01538740
	void DoPostCallVirtualFunctionThings(float radius);
	// BW1W120 0072d5e0 BW1M119 inlined
	void SetShieldScale(float scale);
};

static_assert(sizeof(PhysicalShield) == 0x100, "Data type is of wrong size");

#endif /* BW1_DECOMP_PHYSICAL_SHIELD_INCLUDED_H */
