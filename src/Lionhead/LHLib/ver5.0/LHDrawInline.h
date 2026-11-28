#ifndef BW1_DECOMP_LH_DRAW_INLINE_INCLUDED_H
#define BW1_DECOMP_LH_DRAW_INLINE_INCLUDED_H

// The colour-depth dispatchers only the sprite banks use. Their bodies live here rather than in
// LHSystem.h: more inline bodies there reorder the inline COMDATs of game units such as Camera.cpp.

#include "LHDraw.h"   /* For class LHDraw */
#include "LHScreen.h" /* For LH_SCREEN_DEPTH_16 */
#include "LHSystem.h" /* For LHSys::GetScreen */

inline LH_RETURN Sprite24Col(long x, long y, LHSprite* sprite, unsigned long flags, uint32_t drawBuffer,
                             unsigned long pixelPitch)
{
	if (LHSys::GetScreen().depth == LH_SCREEN_DEPTH_16)
		return LHSys::GetDraw().Sprite24To16(x, y, sprite, flags, (LHPixel16*)drawBuffer, pixelPitch);
	return LHSys::GetDraw().Sprite24(x, y, sprite, flags, (LHColor*)drawBuffer, pixelPitch);
}

inline LH_RETURN LHDraw::ScaledSpriteCol(long x, long y, unsigned long destWidth, unsigned long destHeight,
                                         LHSprite* sprite, unsigned long flags)
{
	if (LHSys::GetScreen().depth == LH_SCREEN_DEPTH_16)
		return ScaledSprite16(x, y, destWidth, destHeight, sprite, flags);
	return ScaledSprite24(x, y, destWidth, destHeight, sprite, flags);
}

inline LH_RETURN LHDraw::ScaledSprite24Col(long x, long y, unsigned long destWidth, unsigned long destHeight,
                                           LHSprite* sprite, unsigned long flags)
{
	if (LHSys::GetScreen().depth == LH_SCREEN_DEPTH_16)
		return ScaledSprite24To16(x, y, destWidth, destHeight, sprite, flags);
	return ScaledSprite24(x, y, destWidth, destHeight, sprite, flags);
}

#endif /* BW1_DECOMP_LH_DRAW_INLINE_INCLUDED_H */
