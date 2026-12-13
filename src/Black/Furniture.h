#ifndef BW1_DECOMP_FURNITURE_INCLUDED_H
#define BW1_DECOMP_FURNITURE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "FurnitureInfo.h" /* For class GFurnitureInfo */
#include "Object.h"        /* For struct Object */

// Forward Declares

class Base;
class GameThing;
class LHOSFile;
struct MapCoords;

class Furniture : public Object
{
public:
	// BW1W120 inlined BW1M119 inlined
	Furniture(const MapCoords& coords, const GFurnitureInfo* info) : Object(coords, info) {}

	// BW1W120 0054a3f0 BW1M119 null
	static Furniture* Create(const MapCoords& coords, const GFurnitureInfo* info);

	// Override methods

	// BW1W120 0054a470 BW1M119 inlined
	virtual ~Furniture() {}
	// BW1W120 0054a440 BW1M119 inlined
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords) { return 1; }
	// BW1W120 0054a450 BW1M119 inlined
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_NONE; }
	// BW1W120 0054a460 BW1M119 inlined
	virtual char* GetDebugText() { return "Furniture:"; }
};

#endif /* BW1_DECOMP_FURNITURE_INCLUDED_H */
