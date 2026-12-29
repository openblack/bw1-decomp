#ifndef BW1_DECOMP_LH_POINT_HELPERS_INCLUDED_H
#define BW1_DECOMP_LH_POINT_HELPERS_INCLUDED_H

#include <math.h> /* For atan2f, sqrt */

#include "LH3DIsland.h" /* For LH3DIsland::GetAltitude */
#include "LH3DMapCoords.h"
#include "LHPoint.h"

inline float LHPoint::GetElevation() const
{
	float horizontal = sqrt(x * x + z * z);
	return atan2f(y, horizontal);
}

inline void LHPoint::SetToLandAltitude()
{
	LH3DMapCoords coords(x, z);
	y = LH3DIsland::GetAltitude(coords);
}

#endif /* BW1_DECOMP_LH_POINT_HELPERS_INCLUDED_H */
