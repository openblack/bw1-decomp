#ifndef BW1_DECOMP_BONFIRE_INCLUDED_H
#define BW1_DECOMP_BONFIRE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h>        /* For enum IMMERSION_EFFECT_TYPE */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include "Rock.h" /* For struct Rock */

// Forward Declares

class Base;
class GInterfaceStatus;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class LHOSFile;
struct MapCoords;
class Object;
class PhysicsObject;

class Bonfire : public Rock
{
public:
	uint32_t UnusedSavedValue;

	// Override methods

	// BW1W120 00439780 BW1M119 010b6810
	virtual uint32_t InterfaceValidToTap(GInterfaceStatus* status) { return false; }
	// BW1W120 00439790 BW1M119 010b6860
	virtual bool32_t ValidForPlaceInHand(GInterfaceStatus* status) { return false; }
	// BW1W120 004397a0 BW1M119 010b68b0
	virtual bool32_t CanBecomeAPhysicsObject() { return false; }
	// BW1W120 004397b0 BW1M119 010b68f0
	virtual bool InteractsWithPhysicsObjects() { return false; }
	// BW1W120 004397c0 BW1M119 010b6940
	virtual void PhysicsEditorCreate(int type) { Pos.SetAltitude(0.0f); }
	// BW1W120 004397d0 BW1M119 010b6990
	virtual IMMERSION_EFFECT_TYPE GetInHandImmersionTexture() { return Object::GetInHandImmersionTexture(); }
	// BW1W120 004397e0 BW1M119 010b69f0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_BONFIRE; }
	// BW1W120 004397f0 BW1M119 010b6a30
	virtual char* GetDebugText() { return "Bonfire:"; }
	// BW1W120 00439840 BW1M119 010b78b0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 004398a0 BW1M119 010b75f0
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);
	// BW1W120 00439990 BW1M119 010b7510
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00439a00 BW1M119 010b7440
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00439a70 BW1M119 010b73e0
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 00439a80 BW1M119 010b7390
	virtual void ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage);
	// BW1W120 00439a90 BW1M119 0101d000
	virtual void Draw();

	// BW1W120 inlined BW1M119 inlined
	Bonfire() { SetToZero(); }
	// BW1W120 004395c0 BW1M119 010b7950
	Bonfire(const MapCoords& coords, float temperature, float y_angle, float scale);

	// BW1W120 00439830 BW1M119 010b7920
	void SetToZero();

	// BW1W120 00439850 BW1M119 010b77a0
	static Bonfire* Create(const MapCoords& coords, float temperature, float y_angle, float scale);
};

#endif /* BW1_DECOMP_BONFIRE_INCLUDED_H */
