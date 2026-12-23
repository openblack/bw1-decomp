#ifndef BW1_DECOMP_CITADEL_PART_INCLUDED_H
#define BW1_DECOMP_CITADEL_PART_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For enum LH3DObject__ObjectType */
#include <Lionhead/LHLib/ver5.0/LHFastPointer.h>     /* For LHFastPointer */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>        /* For LHListNode */

#include "CitadelPartInfo.h" /* For class GCitadelPartInfo */
#include "MultiMapFixed.h"   /* For struct MultiMapFixed */

// Forward Declares

class Base;
class Citadel;
class Creature;
class GCitadelPartInfo;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class LHOSFile;
struct MapCoords;
class Object;
class PhysicsObject;
class PlannedMultiMapFixed;
class Spell;

enum CITADEL_PART_PADDING
{
	CITADEL_PART_PADDING_0,
	CITADEL_PART_PADDING_1,
	CITADEL_PART_PADDING_2,
	CITADEL_PART_PADDING_3,
	CITADEL_PART_PADDING_4,
	CITADEL_PART_PADDING_5,
	CITADEL_PART_PADDING_6,
	CITADEL_PART_PADDING_7,
	CITADEL_PART_PADDING_8,
	CITADEL_PART_PADDING_9,
	CITADEL_PART_PADDING_10,
	CITADEL_PART_PADDING_11,
	CITADEL_PART_PADDING_12,
	CITADEL_PART_PADDING_13,
	CITADEL_PART_PADDING_14,
	CITADEL_PART_PADDING_15,
	CITADEL_PART_PADDING_16,
	CITADEL_PART_PADDING_17,
	CITADEL_PART_PADDING_18,
	CITADEL_PART_PADDING_19,
	CITADEL_PART_PADDING_20,
	CITADEL_PART_PADDING_21,
	CITADEL_PART_PADDING_22,
	CITADEL_PART_PADDING_23,
	CITADEL_PART_PADDING_24,
	CITADEL_PART_PADDING_25,
	CITADEL_PART_PADDING_26,
	CITADEL_PART_PADDING_27,
	CITADEL_PART_PADDING_28,
	CITADEL_PART_PADDING_29,
	CITADEL_PART_PADDING_30,
	CITADEL_PART_PADDING_31,
	CITADEL_PART_PADDING_32,
	CITADEL_PART_PADDING_33,
	CITADEL_PART_PADDING_34,
	CITADEL_PART_PADDING_35,
	CITADEL_PART_PADDING_36,
	CITADEL_PART_PADDING_37,
	CITADEL_PART_PADDING_38,
	CITADEL_PART_PADDING_39,
	CITADEL_PART_PADDING_40,
	CITADEL_PART_PADDING_41,
	CITADEL_PART_PADDING_42,
	CITADEL_PART_PADDING_43,
	CITADEL_PART_PADDING_44,
	CITADEL_PART_PADDING_45,
	CITADEL_PART_PADDING_46,
	CITADEL_PART_PADDING_47,
	CITADEL_PART_PADDING_48,
};

class CitadelPart : public MultiMapFixed
{
public:
	float                   Influence;
	LHFastPointer<Citadel>  citadel;
	LHListNode<CitadelPart> next;
	LHFastPointer<Citadel>  field_0x88;

	// Override methods

	// BW1W120 00469490 BW1M119 011c27d0
	virtual uint32_t Process() { return 1; }
	// BW1W120 004694a0 BW1M119 011c20d0
	virtual PlannedMultiMapFixed* ConvertToPlanned() { return NULL; }
	// BW1W120 004694b0 BW1M119 011caf10
	virtual LH3DObject::ObjectType Get3DType() { return LH3DObject::MORPHABLE; }
	// BW1W120 004694c0 BW1M119 011caf50
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords) { return 0; }
	// BW1W120 004694d0 BW1M119 011cafa0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_CITADEL_PART; }
	// BW1W120 004694e0 BW1M119 011cafe0
	virtual char* GetDebugText() { return "CitadelPart:"; }
	// BW1W120 004694f0 BW1M119 011cb020
	virtual bool32_t ShouldFootpathsGoRound() { return true; }
	// BW1W120 00469530 BW1M119 011cad30
	virtual ~CitadelPart();
	// BW1W120 00469540 BW1M119 011cab30
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00469750 BW1M119 010784f0
	virtual GPlayer* GetPlayer();
	// BW1W120 004698b0 BW1M119 011ca160
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00469830 BW1M119 011ca250
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00469780 BW1M119 011ca430
	virtual void* GetActualObjectToEffect(GPlayer* player, bool show_effect);
	// BW1W120 004695c0 BW1M119 011caae0
	virtual uint32_t DestroyedByEffect(GPlayer* player, float damage);
	// BW1W120 00469760 BW1M119 011ca550
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 004695d0 BW1M119 011caa90
	virtual bool32_t CanBeDestroyedBySpell(Spell* spell);
	// BW1W120 004697f0 BW1M119 011ca350
	virtual void ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage);
	// BW1W120 00464a80 BW1M119 0108cdc0
	virtual Citadel* GetCitadel() { return citadel.Get(); }
	// BW1W120 00464a90 BW1M119 011c9de0
	virtual MESH_LIST GetMesh() const { return ((const GCitadelPartInfo*)info)->mesh; }
	// BW1W120 00464aa0 BW1M119 011c9e40
	virtual uint32_t GetCreatureBeliefType() { return CREATURE_BELIEF_TYPE_CITADEL_PART; }
	// BW1W120 00464ab0 BW1M119 011c82c0
	virtual bool32_t IsRepaired() { return GetPercentRepaired() >= 1.0f; }
	// BW1W120 00464ad0 BW1M119 010834a0
	virtual bool32_t IsBuilt() { return !UnderConstruction && GetPercentBuilt() >= 1.0f; }
	// BW1W120 00464b00 BW1M119 011c9ee0
	virtual bool32_t IsCitadelPart() { return true; }
	// BW1W120 00464b10 BW1M119 011c9e90
	virtual bool32_t IsCitadelPart(Creature* creature) { return true; }

	// Constructors

	// BW1W120 inlined BW1M119 01310780
	CitadelPart() { SetToZero(); }

	// BW1W120 inlined BW1M119 013109e0
	void SetToZero()
	{
		FixedFlags = 0;
		Influence = 0.0f;
	}
	// BW1W120 004693f0 BW1M119 011cadc0
	CitadelPart(const MapCoords& coords, const GCitadelPartInfo* info, Citadel* parent_citadel, float y_angle,
	            float scale, float food, int wood);

	// BW1W120 inlined BW1M119 015b80e0
	bool32_t IsPlanned();
};

#endif /* BW1_DECOMP_CITADEL_PART_INCLUDED_H */
