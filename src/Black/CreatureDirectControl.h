#ifndef BW1_DECOMP_CREATURE_DIRECT_CONTROL_INCLUDED_H
#define BW1_DECOMP_CREATURE_DIRECT_CONTROL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

#include "Base.h"      /* For struct Base */
#include "MapCoords.h" /* For struct MapCoords */

class Object;

class CreatureCommand : public Base
{
public:
	bool32_t  IsObjectCommand;
	Object*   Target;
	MapCoords Coords;

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	CreatureCommand(Object* object)
	{
		IsObjectCommand = true;
		Target = object;
	}
	// BW1W120 inlined BW1M119 inlined
	CreatureCommand(const MapCoords& coords)
	{
		IsObjectCommand = false;
		Coords = coords;
	}
};
static_assert(sizeof(CreatureCommand) == 0x1c, "Data type is of wrong size");

#endif /* BW1_DECOMP_CREATURE_DIRECT_CONTROL_INCLUDED_H */
