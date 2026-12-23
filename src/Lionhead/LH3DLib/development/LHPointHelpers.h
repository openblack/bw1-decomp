#ifndef BW1_DECOMP_LH_POINT_HELPERS_INCLUDED_H
#define BW1_DECOMP_LH_POINT_HELPERS_INCLUDED_H

#include "LHPoint.h" /* For struct LHPoint */

// These can't live in LHPoint.h: every game unit sees that header through BlackPCH.h, so declaring them there moves c2's
// symbol numbering and takes matched functions such as WorshipSite::SaveObject out of their matching windows.

// Inliner IL size: 108
// BW1W120 inlined BW1M119 inlined
inline void ToBoxFraction(LHPoint& point, const LHPoint& box_min, const LHPoint& box_max)
{
	point.x = (point.x - box_min.x) / (box_max.x - box_min.x);
	point.y = (point.y - box_min.y) / (box_max.y - box_min.y);
	point.z = (point.z - box_min.z) / (box_max.z - box_min.z);
}

#endif /* BW1_DECOMP_LH_POINT_HELPERS_INCLUDED_H */
