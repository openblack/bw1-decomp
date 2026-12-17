#ifndef BW1_DECOMP_INTERFACE_ACTION_INCLUDED_H
#define BW1_DECOMP_INTERFACE_ACTION_INCLUDED_H

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "MapCoords.h" /* For struct MapCoords */

#define INTERFACE_UPDATE_EPSILON 0.01f

// BW1W120 005d2660 BW1M119 inlined
bool CheckEpsilon(const LHPoint& a, const LHPoint& b);
// BW1W120 005d26b0 BW1M119 0101c320
bool CheckEpsilon(const MapCoords& a, const MapCoords& b);

#endif /* BW1_DECOMP_INTERFACE_ACTION_INCLUDED_H */
