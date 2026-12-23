#ifndef BW1_DECOMP_LH_PIXEL16_INLINE_INCLUDED_H
#define BW1_DECOMP_LH_PIXEL16_INLINE_INCLUDED_H

#include <stdint.h> /* For uint8_t */

#include "LHDraw.h"   /* For class LHPixel16 */
#include "LHSystem.h" /* For LHSys */

inline void LHPixel16::Set(uint8_t red, uint8_t green, uint8_t blue)
{
	value = ((blue >> LHSystem::GetScreen().GetBlueScale()) << LHSystem::GetScreen().GetBlueShift()) +
	        ((green >> LHSystem::GetScreen().GetGreenScale()) << LHSystem::GetScreen().GetGreenShift()) +
	        ((red >> LHSystem::GetScreen().GetRedScale()) << LHSystem::GetScreen().GetRedShift());
}

#endif /* BW1_DECOMP_LH_PIXEL16_INLINE_INCLUDED_H */
