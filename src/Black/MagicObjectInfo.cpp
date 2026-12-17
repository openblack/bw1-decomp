#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h> /* For EighthScale */
#include "MagicObjectInfo.h"
#include "MapCoords.h"

static float unused[2];

bool32_t GMagicObjectInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	return coords.IsLand() != false;
}
