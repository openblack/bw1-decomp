#ifndef BW1_DECOMP_ROCK_INCLUDED_H
#define BW1_DECOMP_ROCK_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h>        /* For enum RESOURCE_TYPE */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include "MobileStatic.h" /* For struct MobileStatic */

// Forward Declares

class Base;
class Creature;
class GInterfaceStatus;
class GMobileStaticInfo;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct MapCoords;
class Object;
class PhysicsObject;

class Rock : public MobileStatic
{
public:
	float    UnusedZero;
	float    UnusedMinusOne;
	GPlayer* Player;

	// Override methods

	// BW1W120 00439730 BW1M119 010b6b00
	virtual bool32_t IsRock() { return true; }
	// BW1W120 006e77a0 BW1M119 01145620
	virtual GPlayer* GetPlayer();
	// BW1W120 00439720 BW1M119 010b6ac0
	virtual void SetPlayer(GPlayer* new_player) { Player = new_player; }
	// BW1W120 006e7170 BW1M119 01145c20
	virtual uint32_t AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
	                             const MapCoords* coords, int from_other_player);
	// BW1W120 006e70d0 BW1M119 01145d90
	virtual uint32_t RemoveResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool* poisoned);
	// BW1W120 00561390 BW1M119 010c72b0
	virtual char* GetDebugText() { return "Rock:"; }
	// BW1W120 0071bcd0 BW1M119 01517920
	virtual uint32_t GetSampleForAttack();
	// BW1W120 006e7870 BW1M119 011453d0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006e77b0 BW1M119 011454f0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00561380 BW1M119 010c7280
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_ROCK; }
	// BW1W120 006e79f0 BW1M119 01145160
	virtual void PhysicsEditorCreate(int type);
	// BW1W120 006e7a60 BW1M119 01145120
	virtual uint32_t GetOverwriteTapToolTip();
	// BW1W120 00439760 BW1M119 010b6ba0
	virtual bool32_t CanBeAttackedByCreature(Creature* creature) { return true; }
	// BW1W120 006e7a70 BW1M119 011450c0
	virtual bool32_t CanBePickedUpByCreature(Creature* creature);
	// BW1W120 00439750 BW1M119 010b6b60
	virtual uint32_t GetCreatureMimicType() { return CREATURE_MIMIC_TYPE_ROCK; }
	// BW1W120 006e7070 BW1M119 01145fe0
	virtual bool32_t CanBeThrownByPlayer();
	// BW1W120 006e79e0 BW1M119 01011a70
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 006e7210 BW1M119 01145b30
	virtual void ActualMoveMapObject(const MapCoords& coords);
	// BW1W120 00517f10 BW1M119 01045a20
	virtual void Draw();
	// BW1W120 00439710 BW1M119 010b6a70
	virtual bool32_t IsResourceStore(RESOURCE_TYPE resource_type) { return false; }
	// BW1W120 006e70c0 BW1M119 01145ef0
	virtual RESOURCE_TYPE GetResourceType();
	// BW1W120 006e7090 BW1M119 01145f30
	virtual int GetDefaultResource();
	// BW1W120 006e7030 BW1M119 01146060
	virtual bool32_t ValidForPlaceInHand(GInterfaceStatus* status);
	// BW1W120 006e7450 BW1M119 01145aa0
	virtual uint32_t InterfaceValidToTap(GInterfaceStatus* status);
	// BW1W120 006e7480 BW1M119 01145900
	virtual uint32_t InterfaceTap(GInterfaceStatus* status);
	// BW1W120 006e6ff0 BW1M119 01146180
	virtual PHYSICS_CONSTANTS_TYPE GetPhysicsConstantsType();
#ifndef VERSION_BW1WCI
	// BW1W120 006e7000 BW1M119 01146120
	virtual Object* EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map);
#endif
	// BW1W120 00561370 BW1M119 010c7240
	virtual bool InteractsWithPhysicsObjects() { return true; }
	// BW1W120 006e7930 BW1M119 01145270
	virtual void ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage);
	// BW1W120 00439770 BW1M119 010b6bf0
	virtual bool32_t ShouldFootpathsGoRound() { return true; }
	// BW1W120 00439740 BW1M119 010b6b30
	virtual bool IsMovable() { return true; }

	// Constructors

	// BW1W120 00561350 BW1M119 0130e5d0
	Rock() {}
	// BW1W120 006e6f70 BW1M119 011461c0
	Rock(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent, GPlayer* player, float y_angle,
	     float scale);

	// Non-virtual methods

	// BW1W120 006e7020 BW1M119 null
	bool32_t UnreferencedEmptyFunction(int value);
	// BW1W120 006e7560 BW1M119 01145650
	void SplitInTwo();
};

#endif /* BW1_DECOMP_ROCK_INCLUDED_H */
