#ifndef BW1_DECOMP_MOBILE_STATIC_INCLUDED_H
#define BW1_DECOMP_MOBILE_STATIC_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h>        /* For enum HOLD_TYPE, enum RESOURCE_TYPE */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include <Lionhead/LHLib/ver5.0/LHListHead.h> /* For struct LHListHead */

#include "MultiMapFixed.h" /* For struct MultiMapFixed */
#include "Object.h"        /* For struct Object */

// Forward Declares

class Base;
class Creature;
class GInterfaceStatus;
class GMobileStaticInfo;
class GPlayer;
class Game3DObject;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct GestureSystemPacketData;
struct LHMatrix;
class LHOSFile;
struct LH3DJustFootPrint;
struct LHPoint;
struct MapCoords;
class PhysicsObject;
struct RPHolder;

class MobileStatic : public MultiMapFixed
{
public:
	Object* Parent;
	float   XAngle;
	float   ZAngle;

	// Override methods

	// BW1W120 00608750 BW1M119 013c8b90
	virtual ~MobileStatic();
	// BW1W120 00608760 BW1M119 013c8b40
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 006088b0 BW1M119 013c8650
	virtual GPlayer* GetPlayer();
	// BW1W120 00608590 BW1M119 013c8e20
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00608650 BW1M119 013c8ce0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00608b10 BW1M119 013c8190
	virtual uint32_t GetCreatureBeliefType();
	// BW1W120 004e48d0 BW1M119 015ec5e0
	virtual bool32_t CanBeEatenByCreature(Creature* creature);
	// BW1W120 004e4cc0 BW1M119 015eb8c0
	virtual bool32_t CanBePickedUpByCreature(Creature* creature);
	// BW1W120 004e4c40 BW1M119 015eb9d0
	virtual bool32_t IsToyAwayFromHome(Creature* creature);
	// BW1W120 00609020 BW1M119 013c7590
	virtual bool32_t IsToy(Creature* creature);
	// BW1W120 00609050 BW1M119 013c7510
	virtual bool32_t IsToyBall(Creature* creature);
	// BW1W120 00609070 BW1M119 013c7490
	virtual bool32_t IsToyDie(Creature* creature);
	// BW1W120 00609090 BW1M119 013c7410
	virtual bool32_t IsToyCuddly(Creature* creature);
	// BW1W120 00609110 BW1M119 0104fe20
	virtual bool32_t IsFence();
	// BW1W120 0055d710 BW1M119 013b70f0
	virtual uint32_t GetCreatureMimicType() { return CREATURE_MIMIC_TYPE_MOBILE_OBJECT; }
	// BW1W120 0055d720 BW1M119 013b7140
	virtual void PhysicsEditorCreate(int keep_altitude) { Pos.SetAltitude(0.0f); }
	// BW1W120 004d1af0 BW1M119 01247a50
	virtual float GetHowMuchCreatureWantsToLookAtMe();
	// BW1W120 00609330 BW1M119 01008370
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 00439610 BW1M119 010b6c30
	virtual float GetXAngle() { return XAngle; }
	// BW1W120 00439620 BW1M119 010b6c70
	virtual float GetZAngle() { return ZAngle; }
	// BW1W120 00439630 BW1M119 010b6cb0
	virtual bool32_t CanBeStompedOnByCreature(Creature* creature) { return true; }
	// BW1W120 00439640 BW1M119 010b6d00
	virtual bool32_t CanBePlayedWithByCreature(Creature* creature) { return true; }
	// BW1W120 00439650 BW1M119 010b6d50
	virtual bool32_t CanBeThrownInTheSeaPlayfully(Creature* creature) { return true; }
	// BW1W120 00439660 BW1M119 010b6db0
	virtual uint32_t GetTastiness() { return OBJECT_TASTINESS_NONE; }
	// BW1W120 00608ce0 BW1M119 013c7c00
	virtual void SetXYZAngles(float x_angle, float y_angle, float z_angle);
	// BW1W120 00608d60 BW1M119 013c7ad0
	virtual void SetXYZAnglesAndScale(float x_angle, float y_angle, float z_angle, float scale);
	// BW1W120 006096a0 BW1M119 013c6320
	virtual bool32_t BlocksTownClearArea() const;
	// BW1W120 006091b0 BW1M119 01099370
	virtual HOLD_TYPE GetHoldType();
#ifdef VERSION_BW1WCI
	// BW1WCI 00621b70 BW1MCI119 013ef810
	virtual float GetHoldRadius();
#endif
	// BW1W120 00609230 BW1M119 01099460
	virtual float GetHoldLoweringMultiplier();
	// BW1W120 00517f60 BW1M119 01045990
	virtual void Draw();
	// BW1W120 00439670 BW1M119 010b6df0
	virtual bool32_t CanBePickedUp() { return !(Flags & GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP); }
	// BW1W120 00439680 BW1M119 010b6e40
	virtual MESH_LIST GetMesh() const { return info->GetMesh(); }
	// BW1W120 00608de0 BW1M119 013c78c0
	virtual void GetWorldMatrix(LHMatrix* matrix);
	// BW1W120 00609700 BW1M119 013c60f0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 006096b0 BW1M119 013c62b0
	virtual RESOURCE_TYPE GetResourceType();
	// BW1W120 006096d0 BW1M119 013c6210
	virtual int GetDefaultResource();
	// BW1W120 0055d730 BW1M119 013c90b0
	virtual bool32_t ValidForPlaceInHand(GInterfaceStatus* status) { return true; }
	// BW1W120 0055d740 BW1M119 013c1930
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_MOBILE_STATIC; }
	// BW1W120 0055d750 BW1M119 013c1970
	virtual char* GetDebugText() { return "MobileStatic:"; }
	// BW1W120 00608bb0 BW1M119 013c7ee0
	virtual uint32_t ValidToApplyThisToObject(GInterfaceStatus* status, Object* object);
	// BW1W120 00608c30 BW1M119 013c7d30
	virtual uint32_t ApplyThisToObject(GInterfaceStatus* status, Object* object, GestureSystemPacketData* data);
	// BW1W120 00608b30 BW1M119 013c8030
	virtual uint32_t ApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords,
	                                     GestureSystemPacketData* data);
	// BW1W120 00609270 BW1M119 013c6c20
	virtual PHYSICS_CONSTANTS_TYPE GetPhysicsConstantsType();
	// BW1W120 00608f40 BW1M119 013c7780
	virtual void GetBoundingSphere(LHPoint& center, float& radius);
	// BW1W120 006090b0 BW1M119 013c7310
	virtual bool InteractsWithPhysicsObjects();
	// BW1W120 00609260 BW1M119 013c6d90
	virtual bool ChecksVerticesVObjects();
	// BW1W120 00609210 BW1M119 013c6e20
	virtual bool PhysicallyDestroysAbodes();
	// BW1W120 00608fc0 BW1M119 013c7680
	virtual void ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage);
	// BW1W120 00609320 BW1M119 013c6bd0
	virtual bool32_t CanBecomeAPhysicsObject();
	// BW1W120 00609010 BW1M119 013c7620
	virtual bool32_t CreatureMustAvoid(Creature* creature);
	// BW1W120 00608ac0 BW1M119 013c8210
	virtual void AddToRoutePlan(RPHolder* holder, Creature* creature, bool32_t update,
	                            void(__cdecl* add_function)(int, Point2D, float, int));
	// BW1W120 00439690 BW1M119 010b6f90
	virtual bool32_t IsSolidToNewAbode() { return false; }
	// BW1W120 004396a0 BW1M119 010b6fd0
	virtual bool32_t IsFunctional() { return IsAvailable(); }
	// BW1W120 004396b0 BW1M119 010b7030
	virtual uint32_t ApplyOnlyAfterReleased() { return true; }
	// BW1W120 004396c0 BW1M119 010b7080
	virtual uint32_t ValidToApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords) { return true; }
	// BW1W120 004396d0 BW1M119 010b70f0
	virtual bool32_t CanBeUsedForThrowingDamageByCreature(Creature* creature) { return !IsToy(creature); }
	// BW1W120 004396f0 BW1M119 010b7180
	virtual bool32_t IsMobileStatic() { return true; }
	// BW1W120 00439700 BW1M119 010b71c0
	virtual bool32_t IsCastShadowAtNight() { return true; }
	// BW1W120 006088e0 BW1M119 013c82f0
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);

	// Non-virtual methods

	// BW1W120 00609130 BW1M119 01099280
	bool32_t IsOlmechead();
	// BW1W120 00609180 BW1M119 013c6ef0
	bool32_t IsSingingStone();
#ifdef VERSION_BW1WCI
	// BW1WCI 00621ac0 BW1MCI119 013efe40
	bool32_t IsEgg();
#endif

	// Constructors

	// BW1W120 0055d6f0 BW1M119 01164640
	MobileStatic() : Parent(NULL) {}
	// BW1W120 00608710 BW1M119 013c8c20
	MobileStatic(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent, float y_angle, float scale);

	// BW1W120 00608770 BW1M119 013c88d0
	static MobileStatic* Create(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent, GPlayer* player,
	                            float y_angle, float scale);
	// BW1W120 00608840 BW1M119 013c8700
	static MobileStatic* Create(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent, GPlayer* player,
	                            float x_angle, float y_angle, float z_angle, float scale);
};

class GBaseOnly : public Object
{
public:
	GBaseOnly*         next;
	LH3DJustFootPrint* FootPrint;

	// BW1W120 00d3ee54
	// BW1WCI 00dc0138 BW1MCI119 01bd9808
	static GBaseOnly* AllBases;
	// BW1W120 00d3ee58
	// BW1WCI 00dc013c BW1MCI119 01bd9804
	static Game3DObject* BaseObject;

	// BW1W120 006094e0 BW1M119 013c67f0
	static void ReleaseAll();
#ifndef VERSION_BW1W100
	// BW1W120 00609500 BW1M119 null
	static void SetAllInMap(bool32_t in_map);
#endif

	// BW1W120 006094a0 BW1M119 inlined
	void Release();

	// Override methods

#ifdef VERSION_BW1WCI
	// BW1WCI 00621e50 BW1MCI119 013eeef0
	virtual ~GBaseOnly();
#endif
	// BW1W120 006095c0 BW1M119 013c6660
	virtual void ToBeDeleted(int delete_now);
#ifdef VERSION_BW1WCI
	// BW1WCI 00621d80 BW1MCI119 013ee220
	virtual const GMobileStaticInfo* GetInfo() const { return (const GMobileStaticInfo*)info; }
	// BW1WCI 00621d90 BW1MCI119 013ee260
	virtual float GetHeight() { return 0.0f; }
#endif
	// BW1W120 0055d7b0 BW1M119 013c6070
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_GBASE_ONLY; }
	// BW1W120 0055d7c0 BW1M119 013c60b0
	virtual char* GetDebugText() { return "GBaseOnly:"; }
	// BW1W120 00609540 BW1M119 013c6740
	virtual void Draw();
	// BW1W120 006093a0 BW1M119 013c68c0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 006095e0 BW1M119 013c6370
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);

#ifdef VERSION_BW1WCI
	// BW1WCI 00621d60 BW1MCI119 013ef1d0
	GBaseOnly();
#else
	// BW1W120 0055d790 BW1M119 inlined
	GBaseOnly() {}
#endif
#ifdef VERSION_BW1WCI
	// BW1WCI 00621de0 BW1MCI119 013ef020
	GBaseOnly(const MapCoords& coords, const GObjectInfo* info, float y_angle, float scale);
#else
	// BW1W120 inlined BW1M119 inlined
	GBaseOnly(const MapCoords& coords, const GObjectInfo* info) : Object(coords, info) {}
#endif

	// Static methods

#ifdef VERSION_BW1WCI
	// BW1WCI 00621eb0 BW1MCI119 013eede0
	static GBaseOnly* Create(const MapCoords& coords, const GObjectInfo* info, float y_angle, float scale);
#else
	// BW1W120 00609340 BW1M119 013c6a70
	static GBaseOnly* Create(const MapCoords& coords, const GObjectInfo* info);
#endif
};

#endif /* BW1_DECOMP_MOBILE_STATIC_INCLUDED_H */
