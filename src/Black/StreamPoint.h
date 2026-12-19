#ifndef BW1_DECOMP_STREAM_POINT_INCLUDED_H
#define BW1_DECOMP_STREAM_POINT_INCLUDED_H

#include <assert.h>                               /* For static_assert */
#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>     /* For struct LHListNode */

struct GStreamPoint
{
	LHPoint                  Pos;  /* 0x0 */
	LHListNode<GStreamPoint> next; /* 0xc */

	// BW1W120 inlined BW1M119 0115bcf0
	GStreamPoint() {}
	// BW1W120 00733c10 BW1M119 inlined
	GStreamPoint(LHPoint pos);
};

static_assert(sizeof(GStreamPoint) == 0x10, "Data type is of wrong size");

#endif /* BW1_DECOMP_STREAM_POINT_INCLUDED_H */
