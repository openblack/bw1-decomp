#ifndef BW1_DECOMP_LH_DRAW_INLINE_INCLUDED_H
#define BW1_DECOMP_LH_DRAW_INLINE_INCLUDED_H

#include <Lionhead/LH3DLib/development/LHColor.h> /* For struct LHColor */

#include "LHDraw.h"   /* For class LHDraw */
#include "LHSystem.h" /* For struct LHSys */

inline LH_RETURN LHDraw::Sprite(long x, long y, LHSprite* sprite, unsigned long flags, void* drawBuffer,
                                unsigned long pixelPitch)
{
	if (LHSys::GetScreen().depth == 16)
		return Sprite16(x, y, sprite, flags, 0, (LHPixel16*)drawBuffer, pixelPitch);
	return Sprite24(x, y, sprite, flags, (LHColor*)drawBuffer, pixelPitch);
}

inline LH_RETURN LHDraw::OneColorSprite(long x, long y, LHSprite* sprite, LHColor color, unsigned long flags)
{
	if (LHSys::GetScreen().depth == 16)
	{
		LHPixel16 pixel;
		pixel.Set(color);
		return OneColorSprite16(x, y, sprite, pixel, flags);
	}
	return OneColorSprite24(x, y, sprite, color, flags);
}

#endif /* BW1_DECOMP_LH_DRAW_INLINE_INCLUDED_H */
