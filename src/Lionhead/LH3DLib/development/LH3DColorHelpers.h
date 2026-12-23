#ifndef BW1_DECOMP_LH3D_COLOR_HELPERS_INCLUDED_H
#define BW1_DECOMP_LH3D_COLOR_HELPERS_INCLUDED_H

#include "LH3DColor.h" /* For struct LH3DColor */

// These can't live in LH3DColor.h: every game unit sees that header through BlackPCH.h, so adding to it reorders
// their RTTI and moves c2's symbol numbering.

// Scales every channel, alpha included, by scale/256.
#define LH3D_SCALE_COLOR_AND_ALPHA(color, scale)                                                                       \
	((((((((color) >> 8) & 0xff0000) * (scale) & 0xff00ffff) | (((color) >> 8) & 0xff00) * (scale)) & 0xffff00ff) |    \
	  (((color) >> 8) & 0xff) * (scale)) &                                                                             \
	     0xffffff00 |                                                                                                  \
	 (((color) & 0xff) * (scale)) >> 8)

// Inliner IL size: 90
// BW1W120 inlined BW1M119 inlined
inline void ScaleColourAndAlpha(LH3DColor& colour, uint8_t scale)
{
	colour.a = colour.a * scale >> 8;
	colour.r = colour.r * scale >> 8;
	colour.g = colour.g * scale >> 8;
	colour.b = colour.b * scale >> 8;
}

#endif /* BW1_DECOMP_LH3D_COLOR_HELPERS_INCLUDED_H */
