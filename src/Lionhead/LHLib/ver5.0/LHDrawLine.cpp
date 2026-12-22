#include <Lionhead/LHLib/ver5.0/LHDraw.h>

#include <stdlib.h>

#include <Lionhead/LH3DLib/development/LHColor.h>
#include <Lionhead/LHLib/ver5.0/LHColorInline.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

LH_RETURN LHDraw::HVLine16(long x0, long y0, long x1, long y1, LHPixel16 color)
{
	if (x0 > x1)
	{
		x0 ^= x1;
		x1 ^= x0;
		x0 ^= x1;
	}
	else if (y0 > y1)
	{
		y0 ^= y1;
		y1 ^= y0;
		y0 ^= y1;
	}

	LHPixel16* p = (LHPixel16*)LHSys::TheSystem.screen.BackAddress();
	if (y0 == y1)
	{
		uint16_t value = color.value;
		long     count = x1 - x0 + 1;
		p += x0 + y0 * LHSys::TheSystem.screen.BackPixelPitch();
		__asm
		{
			mov edi, p
			mov ecx, count
			mov ax, value
			rep stosw
		}
		return LH_OK;
	}
	else if (x0 == x1)
	{
		p += x0 + y0 * LHSys::TheSystem.screen.BackPixelPitch();
		for (long n = y1 - y0 + 1; n; --n)
		{
			*p = color;
			p += LHSys::TheSystem.screen.BackPixelPitch();
		}
		return LH_OK;
	}
	return LH_ERROR;
}

LH_RETURN LHDraw::HVLine24(long x0, long y0, long x1, long y1, LHColor color)
{
	if (x0 > x1)
	{
		x0 ^= x1;
		x1 ^= x0;
		x0 ^= x1;
	}
	else if (y0 > y1)
	{
		y0 ^= y1;
		y1 ^= y0;
		y0 ^= y1;
	}

	LHColor* p = (LHColor*)LHSys::TheSystem.screen.BackAddress();
	if (y0 == y1)
	{
		p += x0 + y0 * LHSys::TheSystem.screen.BackPixelPitch();
		for (long n = x1 - x0 + 1; n; --n)
		{
			p->Set(color);
			++p;
		}
		return LH_OK;
	}
	else if (x0 == x1)
	{
		p += x0 + y0 * LHSys::TheSystem.screen.BackPixelPitch();
		for (long n = y1 - y0 + 1; n; --n)
		{
			p->Set(color);
			p += LHSys::TheSystem.screen.BackPixelPitch();
		}
		return LH_OK;
	}
	return LH_ERROR;
}

LH_RETURN LHDraw::HVLine16(long x0, long y0, long x1, long y1, LHPixel16 color, unsigned long mode)
{
	LHRegion window = LHSys::TheSystem.screen.GetGraphicsWindow();

	if (x0 > x1)
	{
		x0 ^= x1;
		x1 ^= x0;
		x0 ^= x1;
	}
	else if (y0 > y1)
	{
		y0 ^= y1;
		y1 ^= y0;
		y0 ^= y1;
	}

	LHPixel16* p = (LHPixel16*)LHSys::TheSystem.screen.BackAddress();
	if (y0 == y1)
	{
		if (y0 > window.Y2() || y0 < window.Y1() || x0 > window.X2() || x1 < window.X1())
			return LH_FAIL;
		if (x0 < window.X1())
			x0 = window.X1();
		if (x1 > window.X2())
			x1 = window.X2();
		p += x0 + y0 * LHSys::TheSystem.screen.BackPixelPitch();
		for (long n = x1 - x0 + 1; n; --n)
		{
			if (!(mode & LH_DRAW_EFFECT_MASK))
				*p = color;
			else if (mode & LH_DRAW_STYLE_BLEND)
				p->Glass(color);
			else if (mode & LH_DRAW_STYLE_ADD)
				p->Brighten(color);
			else if (mode & LH_DRAW_STYLE_SUBTRACT)
				p->Fade(color);
			else
				*p = color;
			++p;
		}
		return LH_OK;
	}
	else if (x0 == x1)
	{
		if (x0 > window.X2() || x0 < window.X1() || y0 > window.Y2() || y1 < window.Y1())
			return LH_FAIL;
		if (y0 < window.Y1())
			y0 = window.Y1();
		if (y1 > window.Y2())
			y1 = window.Y2();
		p += x0 + y0 * LHSys::TheSystem.screen.BackPixelPitch();
		for (long n = y1 - y0 + 1; n; --n)
		{
			if (!(mode & LH_DRAW_EFFECT_MASK))
				*p = color;
			else if (mode & LH_DRAW_STYLE_BLEND)
				p->Glass(color);
			else if (mode & LH_DRAW_STYLE_ADD)
				p->Brighten(color);
			else if (mode & LH_DRAW_STYLE_SUBTRACT)
				p->Fade(color);
			else
				*p = color;
			p += LHSys::TheSystem.screen.BackPixelPitch();
		}
		return LH_OK;
	}
	return LH_ERROR;
}

LH_RETURN LHDraw::HVLine24(long x0, long y0, long x1, long y1, LHColor color, unsigned long mode)
{
	LHRegion window = LHSys::TheSystem.screen.GetGraphicsWindow();

	if (x0 > x1)
	{
		x0 ^= x1;
		x1 ^= x0;
		x0 ^= x1;
	}
	else if (y0 > y1)
	{
		y0 ^= y1;
		y1 ^= y0;
		y0 ^= y1;
	}

	LHColor* p = (LHColor*)LHSys::TheSystem.screen.BackAddress();
	if (y0 == y1)
	{
		if (y0 > window.Y2() || y0 < window.Y1() || x0 > window.X2() || x1 < window.X1())
			return LH_FAIL;
		if (x0 < window.X1())
			x0 = window.X1();
		if (x1 > window.X2())
			x1 = window.X2();
		p += x0 + y0 * LHSys::TheSystem.screen.BackPixelPitch();
		for (long n = x1 - x0 + 1; n; --n)
		{
			if (!(mode & LH_DRAW_EFFECT_MASK))
				p->Set(color);
			else if (mode & LH_DRAW_STYLE_BLEND)
				p->Glass(color);
			else if (mode & LH_DRAW_STYLE_ADD)
				p->Brighten(color);
			else if (mode & LH_DRAW_STYLE_SUBTRACT)
				p->Fade(color);
			else
				p->Set(color);
			++p;
		}
		return LH_OK;
	}
	else if (x0 == x1)
	{
		if (x0 > window.X2() || x0 < window.X1() || y0 > window.Y2() || y1 < window.Y1())
			return LH_FAIL;
		if (y0 < window.Y1())
			y0 = window.Y1();
		if (y1 > window.Y2())
			y1 = window.Y2();
		p += x0 + y0 * LHSys::TheSystem.screen.BackPixelPitch();
		for (long n = y1 - y0 + 1; n; --n)
		{
			if (!(mode & LH_DRAW_EFFECT_MASK))
				p->Set(color);
			else if (mode & LH_DRAW_STYLE_BLEND)
				p->Glass(color);
			else if (mode & LH_DRAW_STYLE_ADD)
				p->Brighten(color);
			else if (mode & LH_DRAW_STYLE_SUBTRACT)
				p->Fade(color);
			else
				p->Set(color);
			p += LHSys::TheSystem.screen.BackPixelPitch();
		}
		return LH_OK;
	}
	return LH_ERROR;
}

LH_RETURN LHDraw::Line24(long x0, long y0, long x1, long y1, LHColor color, unsigned long mode, LHColor* drawBuffer,
                         unsigned long pixelPitch)
{
	LHRegion window = LHSys::TheSystem.screen.GetGraphicsWindow();

	if (x0 < window.X1())
	{
		if (x1 < window.X1())
			return LH_FAIL;
		long startDelta = (y0 - y1) * (x0 - window.X1()) / (x0 - x1);
		x0 = window.X1();
		y0 -= startDelta;
		if (x1 >= window.X2())
		{
			long endDelta = (y1 - y0) * (x1 - (window.X2() - 1)) / (x1 - x0);
			x1 = window.X2() - 1;
			y1 -= endDelta;
		}
	}
	else if (x0 > window.X2())
	{
		if (x1 > window.X2())
			return LH_FAIL;
		long startDelta = (y0 - y1) * (x0 - window.X2()) / (x0 - x1);
		x0 = window.X2();
		y0 -= startDelta;
		if (x1 < window.X1())
		{
			long endDelta = (y1 - y0) * (x1 - window.X1()) / (x1 - x0);
			x1 = window.X1();
			y1 -= endDelta;
		}
	}
	else
	{
		if (x1 < window.X1())
		{
			long endDelta = (y1 - y0) * (x1 - window.X1()) / (x1 - x0);
			x1 = window.X1();
			y1 -= endDelta;
		}
		else if (x1 > window.X2())
		{
			long endDelta = (y1 - y0) * (x1 - window.X2()) / (x1 - x0);
			x1 = window.X2();
			y1 -= endDelta;
		}
	}

	if (y0 < window.Y1())
	{
		if (y1 < window.Y1())
			return LH_FAIL;
		long startDelta = (x0 - x1) * (y0 - window.Y1()) / (y0 - y1);
		y0 = window.Y1();
		x0 -= startDelta;
		if (y1 > window.Y2())
		{
			long endDelta = (x1 - x0) * (y1 - window.Y2()) / (y1 - y0);
			y1 = window.Y2();
			x1 -= endDelta;
		}
	}
	else if (y0 > window.Y2())
	{
		if (y1 > window.Y2())
			return LH_FAIL;
		long startDelta = (x0 - x1) * (y0 - window.Y2()) / (y0 - y1);
		y0 = window.Y2();
		x0 -= startDelta;
		if (y1 < window.Y1())
		{
			long endDelta = (x1 - x0) * (y1 - window.Y1()) / (y1 - y0);
			y1 = window.Y1();
			x1 -= endDelta;
		}
	}
	else
	{
		if (y1 < window.Y1())
		{
			long endDelta = (x1 - x0) * (y1 - window.Y1()) / (y1 - y0);
			y1 = window.Y1();
			x1 -= endDelta;
		}
		else if (y1 > window.Y2())
		{
			long endDelta = (x1 - x0) * (y1 - window.Y2()) / (y1 - y0);
			y1 = window.Y2();
			x1 -= endDelta;
		}
	}

	long     dx = x1 - x0;
	long     dx2 = abs(dx) << 1;
	long     xinc = dx > 0 ? 1 : -1;
	long     dy = y1 - y0;
	long     dy2 = abs(dy) << 1;
	long     yinc = dy > 0 ? 1 : -1;
	long     rowStep = pixelPitch * yinc;
	LHColor* p = &drawBuffer[y0 * pixelPitch + x0];
	long     x = x0;
	long     y = y0;
	long     err;
	if (dx2 > dy2)
	{
		err = dy2 - (dx2 >> 1);
		for (;;)
		{
			if (!(mode & LH_DRAW_EFFECT_MASK))
				p->Set(color);
			else if (mode & LH_DRAW_STYLE_BLEND)
				p->Glass(color);
			else if (mode & LH_DRAW_STYLE_ADD)
				p->Brighten(color);
			else if (mode & LH_DRAW_STYLE_SUBTRACT)
				p->Fade(color);
			else
				p->Set(color);
			if (x == x1)
				return LH_OK;
			if (err >= 0)
			{
				p += rowStep;
				err -= dx2;
			}
			x += xinc;
			p += xinc;
			err += dy2;
		}
	}
	else
	{
		err = dx2 - (dy2 >> 1);
		for (;;)
		{
			if (!(mode & LH_DRAW_EFFECT_MASK))
				p->Set(color);
			else if (mode & LH_DRAW_STYLE_BLEND)
				p->Glass(color);
			else if (mode & LH_DRAW_STYLE_ADD)
				p->Brighten(color);
			else if (mode & LH_DRAW_STYLE_SUBTRACT)
				p->Fade(color);
			else
				p->Set(color);
			if (y == y1)
				return LH_OK;
			if (err >= 0)
			{
				p += xinc;
				err -= dy2;
			}
			y += yinc;
			p += rowStep;
			err += dx2;
		}
	}
}

LH_RETURN LHDraw::Line16(long x0, long y0, long x1, long y1, LHPixel16 color, unsigned long mode, LHPixel16* drawBuffer,
                         unsigned long pixelPitch)
{
	LHRegion window = LHSys::TheSystem.screen.GetGraphicsWindow();

	if (x0 < window.X1())
	{
		if (x1 < window.X1())
			return LH_FAIL;
		long startDelta = (y0 - y1) * (x0 - window.X1()) / (x0 - x1);
		x0 = window.X1();
		y0 -= startDelta;
		if (x1 >= window.X2())
		{
			long endDelta = (y1 - y0) * (x1 - (window.X2() - 1)) / (x1 - x0);
			x1 = window.X2() - 1;
			y1 -= endDelta;
		}
	}
	else if (x0 > window.X2())
	{
		if (x1 > window.X2())
			return LH_FAIL;
		long startDelta = (y0 - y1) * (x0 - window.X2()) / (x0 - x1);
		x0 = window.X2();
		y0 -= startDelta;
		if (x1 < window.X1())
		{
			long endDelta = (y1 - y0) * (x1 - window.X1()) / (x1 - x0);
			x1 = window.X1();
			y1 -= endDelta;
		}
	}
	else
	{
		if (x1 < window.X1())
		{
			long endDelta = (y1 - y0) * (x1 - window.X1()) / (x1 - x0);
			x1 = window.X1();
			y1 -= endDelta;
		}
		else if (x1 > window.X2())
		{
			long endDelta = (y1 - y0) * (x1 - window.X2()) / (x1 - x0);
			x1 = window.X2();
			y1 -= endDelta;
		}
	}

	if (y0 < window.Y1())
	{
		if (y1 < window.Y1())
			return LH_FAIL;
		long startDelta = (x0 - x1) * (y0 - window.Y1()) / (y0 - y1);
		y0 = window.Y1();
		x0 -= startDelta;
		if (y1 > window.Y2())
		{
			long endDelta = (x1 - x0) * (y1 - window.Y2()) / (y1 - y0);
			y1 = window.Y2();
			x1 -= endDelta;
		}
	}
	else if (y0 > window.Y2())
	{
		if (y1 > window.Y2())
			return LH_FAIL;
		long startDelta = (x0 - x1) * (y0 - window.Y2()) / (y0 - y1);
		y0 = window.Y2();
		x0 -= startDelta;
		if (y1 < window.Y1())
		{
			long endDelta = (x1 - x0) * (y1 - window.Y1()) / (y1 - y0);
			y1 = window.Y1();
			x1 -= endDelta;
		}
	}
	else
	{
		if (y1 < window.Y1())
		{
			long endDelta = (x1 - x0) * (y1 - window.Y1()) / (y1 - y0);
			y1 = window.Y1();
			x1 -= endDelta;
		}
		else if (y1 > window.Y2())
		{
			long endDelta = (x1 - x0) * (y1 - window.Y2()) / (y1 - y0);
			y1 = window.Y2();
			x1 -= endDelta;
		}
	}

	long       dx = x1 - x0;
	long       dx2 = abs(dx) << 1;
	long       xinc = dx > 0 ? 1 : -1;
	long       dy = y1 - y0;
	long       dy2 = abs(dy) << 1;
	long       yinc = dy > 0 ? 1 : -1;
	long       rowStep = pixelPitch * yinc;
	LHPixel16* p = &drawBuffer[y0 * pixelPitch + x0];
	long       x = x0;
	long       y = y0;
	long       err;
	if (dx2 > dy2)
	{
		err = dy2 - (dx2 >> 1);
		for (;;)
		{
			if (!(mode & LH_DRAW_EFFECT_MASK))
				*p = color;
			else if (mode & LH_DRAW_STYLE_BLEND)
				p->Glass(color);
			else if (mode & LH_DRAW_STYLE_ADD)
				p->Brighten(color);
			else if (mode & LH_DRAW_STYLE_SUBTRACT)
				p->Fade(color);
			else
				*p = color;
			if (x == x1)
				return LH_OK;
			if (err >= 0)
			{
				p += rowStep;
				err -= dx2;
			}
			x += xinc;
			p += xinc;
			err += dy2;
		}
	}
	else
	{
		err = dx2 - (dy2 >> 1);
		for (;;)
		{
			if (!(mode & LH_DRAW_EFFECT_MASK))
				*p = color;
			else if (mode & LH_DRAW_STYLE_BLEND)
				p->Glass(color);
			else if (mode & LH_DRAW_STYLE_ADD)
				p->Brighten(color);
			else if (mode & LH_DRAW_STYLE_SUBTRACT)
				p->Fade(color);
			else
				*p = color;
			if (y == y1)
				return LH_OK;
			if (err >= 0)
			{
				p += xinc;
				err -= dy2;
			}
			y += yinc;
			p += rowStep;
			err += dx2;
		}
	}
}
