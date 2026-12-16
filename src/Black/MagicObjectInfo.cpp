#include <stdint.h>

static uint32_t UnusedStatic[2] = {0};

#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include "MagicObjectInfo.h"

#include "MapCoords.h" /* For struct MapCoords */

bool32_t GMagicObjectInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	return coords.IsLand() != false;
}
