#ifndef BW1_DECOMP_MAP_SHIELD_INCLUDED_H
#define BW1_DECOMP_MAP_SHIELD_INCLUDED_H

#include <assert.h>                           /* For static_assert */
#include <stdint.h>                           /* For uint32_t */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include <Lionhead/LHLib/ver5.0/LHFastPointer.h> /* For class LHFastPointer */
#include "Fixed.h"                               /* For struct SingleMapFixed */

// Forward Declares

class Base;
class Creature;
class GInterfaceStatus;
class GMagicShieldInfo;
class GMapShieldInfo;
class GPlayer;
class GameOSFile;
class GameThing;
class LHOSFile;
struct MapCoords;
class Object;
class SpellShield;

class MapShield : public SingleMapFixed
{
public:
	LHListNode<MapShield>           next;
	LHFastPointer<SpellShield>      spell;
	LHFastPointer<GMagicShieldInfo> SpellInfo;

	// Override methods

	// BW1W120 0072c0f0 BW1M119 0153a0c0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0072c150 BW1M119 0153a050
	virtual GPlayer* GetPlayer();
	// BW1W120 0072c040 BW1M119 0153ccf0
	virtual char* GetDebugText();
	// BW1W120 0072c350 BW1M119 015399e0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0072c390 BW1M119 01539940
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0072c030 BW1M119 0153ccb0
	virtual uint32_t GetSaveType();
	// BW1W120 0072c010 BW1M119 0153caf0
	virtual bool32_t HandShouldFeelWithMeshIntersect();
	// BW1W120 0072c1b0 BW1M119 01539f50
	virtual MESH_LIST GetMesh() const;
	// BW1W120 0072c1c0 BW1M119 01539f10
	virtual float GetTopPos();
	// BW1W120 0072c000 BW1M119 0153caa0
	virtual bool32_t ValidForPlaceInHand(GInterfaceStatus* status);
	// BW1W120 0072c1e0 BW1M119 01539e70
	virtual bool ShouldPhysicsRaiseObjectUntilNotIntersectingThis(Object* object);
	// BW1W120 0072c1d0 BW1M119 01539ed0
	virtual bool32_t CanBecomeAPhysicsObject();
	// BW1W120 0072c170 BW1M119 01539f90
	virtual bool32_t CreatureMustAvoid(Creature* creature);
	// BW1W120 0072c020 BW1M119 0153cb40
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);

	// BW1W120 purecall BW1M119 purecall
	virtual void ProcessShield() = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual void DrawShield() = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual bool IsPointDefinietlyWithinShieldVolume(const MapCoords& pos) = 0;

	// Constructors

	// BW1W120 0072c070 BW1M119 0153a280
	MapShield(const MapCoords& coords, GMapShieldInfo* info, SpellShield* spell);
	// BW1W120 0072bfc0 BW1M119 0153a3b0
	MapShield();

	// Non-virtual methods

	// BW1W120 0072c0e0 BW1M119 0153a210
	void SetToZero();
	// BW1W120 0072be20 BW1M119 0153a770
	static MapShield* Create(const MapCoords& coords, SpellShield* shield, float radius);
	// BW1W120 0072bef0 BW1M119 null
	static MapShield* GetNextShieldAtPos(const MapCoords& pos, MapShield* previous);
	// BW1W120 0072bf80 BW1M119 0108e9c0
	static void ProcessShields();
	// BW1W120 0072bf50 BW1M119 01017e70
	static void DrawShields();
};

#endif /* BW1_DECOMP_MAP_SHIELD_INCLUDED_H */
