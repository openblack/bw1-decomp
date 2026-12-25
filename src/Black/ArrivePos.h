#ifndef BW1_DECOMP_ARRIVE_POS_INCLUDED_H
#define BW1_DECOMP_ARRIVE_POS_INCLUDED_H

#include "MapCoords.h" /* For struct MapCoords */

struct ArrivePos : public MapCoords
{
	// BW1W120 inlined BW1M119 inlined
	ArrivePos(const MapCoords& other)
	{
		SetWholeX(other.WholeX());
		SetWholeZ(other.WholeZ());
		SetAltitude(other.Altitude());
	}
};

#endif /* BW1_DECOMP_ARRIVE_POS_INCLUDED_H */
