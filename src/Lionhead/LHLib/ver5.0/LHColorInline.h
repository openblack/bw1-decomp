#ifndef BW1_DECOMP_LH_COLOR_INLINE_INCLUDED_H
#define BW1_DECOMP_LH_COLOR_INLINE_INCLUDED_H

#include <Lionhead/LH3DLib/development/LHColor.h> /* For struct LHColor */

#include "LHScreen.h" /* For struct LHScreen */
#include "LHSystem.h" /* For struct LHSys */

inline void LHColor::Set(LHColor color)
{
	r = color.GetR();
	g = color.GetR();
	b = color.GetB();
}

inline void LHColor::Glass(LHColor color)
{
	Set((color.GetR() + GetR()) / 2, (color.GetG() + GetG()) / 2, (color.GetB() + GetB()) / 2);
}

inline void LHColor::Brighten(LHColor color)
{
	Set(min(color.GetR() + GetR(), LHSys::TheSystem.screen.GetMaxRed()),
	    min(color.GetG() + GetG(), LHSys::TheSystem.screen.GetMaxGreen()),
	    min(color.GetB() + GetB(), LHSys::TheSystem.screen.GetMaxBlue()));
}

inline void LHColor::Fade(LHColor color)
{
	Set(max(GetR() - color.GetR(), 0), max(GetG() - color.GetG(), 0), max(GetB() - color.GetB(), 0));
}

#endif /* BW1_DECOMP_LH_COLOR_INLINE_INCLUDED_H */
