#include "GestureSystemPacketData.h"

#include <stddef.h> /* For NULL */

#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>

#include "CellSize.h"
#include "Landscape.h"

void GestureSystemPacketData::SetCastPosition(const MapCoords& coords)
{
	GLandscape::ConvertMapCoordToLandscapePoint(coords, Position);
}
