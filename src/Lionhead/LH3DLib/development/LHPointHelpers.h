#ifndef BW1_DECOMP_LH_POINT_HELPERS_INCLUDED_H
#define BW1_DECOMP_LH_POINT_HELPERS_INCLUDED_H

#include "LHPoint.h" /* For struct LHPoint */

// This can't live in LHPoint.h: every game unit sees that header through BlackPCH.h, so declaring it there moves c2's
// symbol numbering and takes matched functions such as WorshipSite::SaveObject out of their matching windows.

// Inliner IL size: 92
// BW1W120 inlined BW1M119 inlined
inline float GetDistanceSq(const LHPoint& from, const LHPoint& to)
{
	return (from.x - to.x) * (from.x - to.x) + (from.y - to.y) * (from.y - to.y) + (from.z - to.z) * (from.z - to.z);
}

#endif
