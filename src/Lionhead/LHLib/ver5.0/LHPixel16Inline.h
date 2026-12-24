#ifndef BW1_DECOMP_LH_PIXEL16_INLINE_INCLUDED_H
#define BW1_DECOMP_LH_PIXEL16_INLINE_INCLUDED_H

#include <stdint.h> /* For uint8_t */

#include "LHDraw.h"   /* For class LHPixel16 */
#include "LHSystem.h" /* For LHSys */

inline void LHPixel16::Set(uint8_t red, uint8_t green, uint8_t blue)
{
	value = ((red >> LHSys.screen.GetRedScale()) << LHSys.screen.GetRedShift()) +
	        ((green >> LHSys.screen.GetGreenScale()) << LHSys.screen.GetGreenShift()) +
	        ((blue >> LHSys.screen.GetBlueScale()) << LHSys.screen.GetBlueShift());
}

#endif /* BW1_DECOMP_LH_PIXEL16_INLINE_INCLUDED_H */
