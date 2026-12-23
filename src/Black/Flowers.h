#ifndef BW1_DECOMP_FLOWERS_INCLUDED_H
#define BW1_DECOMP_FLOWERS_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For enum LH3DObject__ObjectType */

#include "Feature.h" /* For struct Feature */

// Forward Declares

class GFlowersInfo;
class Base;
class GameThing;
class LHOSFile;
struct MapCoords;
class Object;

class Flowers : public Feature
{
public:
	// Override methods

#ifdef VERSION_BW1WCI
	// BW1WCI 0053c5a0 BW1MCI119 010e61b0
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
#endif
	// BW1W120 00527980 BW1M119 010d4600
	virtual LH3DObject::ObjectType Get3DType() { return LH3DObject::MORPHABLE; }
	// BW1W120 00527990 BW1M119 010d4630
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_FLOWERS; }
	// BW1W120 005279a0 BW1M119 010d4670
	virtual char* GetDebugText() { return "Flowers:"; }
	// BW1W120 00527a30 BW1M119 010d4850
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 00527a80 BW1M119 010d46b0
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* origin);

	// BW1W120 00560fa0 BW1M119 inlined
	Flowers() {}
	// BW1W120 00527940 BW1M119 010d4a50
	Flowers(const MapCoords& coords, const GFlowersInfo* info, float y_angle, float scale);
	// BW1W120 005279b0 BW1M119 010d4570
	~Flowers() {}

	// BW1W120 005279e0 BW1M119 010d4930
	static Flowers* Create(const MapCoords& coords, const GFlowersInfo* info, float y_angle, float scale);
};

#endif /* BW1_DECOMP_FLOWERS_INCLUDED_H */
