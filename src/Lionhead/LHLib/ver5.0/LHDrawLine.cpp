#include <Lionhead/LHLib/ver5.0/LHDraw.h>

#include <Lionhead/LH3DLib/development/LHColor.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

LH_RETURN LHDraw::HVLine16(long x0, long y0, long x1, long y1, LHPixel16 color)
{
	long left = x0;
	long right = x1;
	long top, bottom;
	if (x0 <= x1)
	{
		top = y0;
		bottom = y1;
		if (y0 > y1)
		{
			bottom = y0;
			top = y1;
		}
	}
	else
	{
		bottom = y1;
		top = y0;
		right = x0;
		left = x1;
	}
	if (top == bottom)
	{
		uint16_t* p =
			(uint16_t*)(LHSystem::GetScreen().backAddress + 2 * (left + top * LHSystem::GetScreen().backPixelPitch));
		for (long i = right - left + 1; i; --i)
			*p++ = color.value;
		return LH_OK;
	}
	else if (left == right)
	{
		long n = bottom - top + 1;
		for (uint16_t* p = (uint16_t*)(LHSystem::GetScreen().backAddress +
		                               2 * (left + top * LHSystem::GetScreen().backPixelPitch));
		     n; p += LHSystem::GetScreen().backPixelPitch)
		{
			*p = color.value;
			--n;
		}
		return LH_OK;
	}
	return LH_ERROR;
}

LH_RETURN LHDraw::HVLine24(long x0, long y0, long x1, long y1, LHColor color)
{
	long right = x1;
	long left = x0;
	long top, bottom;
	if (x0 <= x1)
	{
		top = y0;
		bottom = y1;
		if (y0 > y1)
		{
			bottom = y0;
			top = y1;
		}
	}
	else
	{
		bottom = y1;
		top = y0;
		right = x0;
		left = x1;
	}
	if (top == bottom)
	{
		long     n = right - left + 1;
		uint8_t* p = (uint8_t*)(left + top * LHSystem::GetScreen().backPixelPitch + LHSystem::GetScreen().backAddress +
		                        2 * (left + top * LHSystem::GetScreen().backPixelPitch));
		while (n)
		{
			p[2] = color.r;
			p[1] = color.r; // NOTE: original writes red into the green slot too
			*p = color.b;
			p += 3;
			--n;
		}
		return LH_OK;
	}
	else if (left == right)
	{
		long     n = bottom - top + 1;
		uint8_t* p = (uint8_t*)(left + top * LHSystem::GetScreen().backPixelPitch + LHSystem::GetScreen().backAddress +
		                        2 * (left + top * LHSystem::GetScreen().backPixelPitch));
		while (n)
		{
			p[2] = color.r;
			p[1] = color.r;
			*p = color.b;
			--n;
			p += 3 * LHSystem::GetScreen().backPixelPitch;
		}
		return LH_OK;
	}
	return LH_ERROR;
}

LH_RETURN LHDraw::HVLine16(long x0, long y0, long x1, long y1, LHPixel16 color, unsigned long mode)
{
	long left = x0;
	long right = x1;
	long top, bottom;
	if (x0 <= x1)
	{
		top = y0;
		bottom = y1;
		if (y0 > y1)
		{
			bottom = y0;
			top = y1;
		}
	}
	else
	{
		bottom = y1;
		top = y0;
		right = x0;
		left = x1;
	}

	if (top != bottom)
	{
		// Vertical run.
		if (left != right)
			return LH_ERROR;
		if (left > LHSystem::GetScreen().GraphicsWindow.end.x || left < LHSystem::GetScreen().GraphicsWindow.start.x ||
		    top > LHSystem::GetScreen().GraphicsWindow.end.y || bottom < LHSystem::GetScreen().GraphicsWindow.start.y)
			return LH_FAIL;
		if (top < LHSystem::GetScreen().GraphicsWindow.start.y)
			top = LHSystem::GetScreen().GraphicsWindow.start.y;
		if (bottom > LHSystem::GetScreen().GraphicsWindow.end.y)
			bottom = LHSystem::GetScreen().GraphicsWindow.end.y;
		long      n = bottom - top + 1;
		uint16_t* p =
			(uint16_t*)(LHSystem::GetScreen().backAddress + 2 * (left + top * LHSystem::GetScreen().backPixelPitch));
		if (!n)
			return LH_OK;
		while (true)
		{
			if ((mode & 0x580E) == 0)
			{
				*p = color.value;
			}
			else if ((mode & 2) != 0)
			{
				*p = (uint16_t)(((uint16_t)(LHSystem::GetScreen().ColorLSBMask & *p) +
				                 (uint16_t)(LHSystem::GetScreen().ColorLSBMask & color.value)) >>
				                1);
			}
			else if ((mode & 4) != 0)
			{
				uint16_t r = LHSystem::GetScreen().RedMask;
				uint8_t  d = *(uint8_t*)p;
				int      rr = (uint8_t)(LHSystem::GetScreen().RedMask & color.value) +
				              (uint8_t)(LHSystem::GetScreen().RedMask & d);
				if (rr < (int)LHSystem::GetScreen().RedMask)
					r = (uint16_t)rr;
				uint16_t g = (uint8_t)(LHSystem::GetScreen().GreenMask & color.value) +
				             (uint8_t)(d & LHSystem::GetScreen().GreenMask);
				if ((unsigned)((uint8_t)(LHSystem::GetScreen().GreenMask & color.value) +
				               (uint8_t)(d & LHSystem::GetScreen().GreenMask)) >= LHSystem::GetScreen().GreenMask)
					g = LHSystem::GetScreen().GreenMask;
				unsigned b = (uint8_t)(d & LHSystem::GetScreen().BlueMask) +
				             (uint8_t)(LHSystem::GetScreen().BlueMask & color.value);
				if (b >= LHSystem::GetScreen().BlueMask)
					b = LHSystem::GetScreen().BlueMask;
				*p = (uint16_t)(r + g + b);
			}
			else if ((mode & 8) != 0)
			{
				uint8_t d = *(uint8_t*)p;
				*p = ((uint8_t)(LHSystem::GetScreen().RedMask & d) !=
				              (uint8_t)(LHSystem::GetScreen().RedMask & color.value)
				          ? (uint8_t)(LHSystem::GetScreen().RedMask & d) -
				                (uint8_t)(LHSystem::GetScreen().RedMask & color.value)
				          : 0) +
				     ((uint8_t)(d & LHSystem::GetScreen().GreenMask) !=
				              (uint8_t)(LHSystem::GetScreen().GreenMask & color.value)
				          ? (uint8_t)(d & LHSystem::GetScreen().GreenMask) -
				                (uint8_t)(LHSystem::GetScreen().GreenMask & color.value)
				          : 0) +
				     ((uint8_t)(d & LHSystem::GetScreen().BlueMask) !=
				              (uint8_t)(LHSystem::GetScreen().BlueMask & color.value)
				          ? (uint8_t)(d & LHSystem::GetScreen().BlueMask) -
				                (uint8_t)(LHSystem::GetScreen().BlueMask & color.value)
				          : 0);
			}
			else
			{
				*p = color.value;
			}
			p += LHSystem::GetScreen().backPixelPitch;
			if (!--n)
				return LH_OK;
		}
	}

	// Horizontal run.
	if (top > LHSystem::GetScreen().GraphicsWindow.end.y || top < LHSystem::GetScreen().GraphicsWindow.start.y ||
	    left > LHSystem::GetScreen().GraphicsWindow.end.x || right < LHSystem::GetScreen().GraphicsWindow.start.x)
		return LH_FAIL;
	if (left < LHSystem::GetScreen().GraphicsWindow.start.x)
		left = LHSystem::GetScreen().GraphicsWindow.start.x;
	if (right > LHSystem::GetScreen().GraphicsWindow.end.x)
		right = LHSystem::GetScreen().GraphicsWindow.end.x;
	long      n = right - left + 1;
	uint16_t* p =
		(uint16_t*)(LHSystem::GetScreen().backAddress + 2 * (left + top * LHSystem::GetScreen().backPixelPitch));
	if (!n)
		return LH_OK;
	while (true)
	{
		if ((mode & 0x580E) == 0)
		{
			*p = color.value;
		}
		else if ((mode & 2) != 0)
		{
			*p = (uint16_t)(((uint16_t)(LHSystem::GetScreen().ColorLSBMask & color.value) +
			                 (uint16_t)(LHSystem::GetScreen().ColorLSBMask & *p)) >>
			                1);
		}
		else if ((mode & 4) != 0)
		{
			uint16_t r = LHSystem::GetScreen().RedMask;
			uint8_t  d = *(uint8_t*)p;
			int      rr =
				(uint8_t)(LHSystem::GetScreen().RedMask & color.value) + (uint8_t)(LHSystem::GetScreen().RedMask & d);
			if (rr < (int)LHSystem::GetScreen().RedMask)
				r = (uint16_t)rr;
			uint16_t g = (uint8_t)(LHSystem::GetScreen().GreenMask & color.value) +
			             (uint8_t)(d & LHSystem::GetScreen().GreenMask);
			if ((unsigned)((uint8_t)(LHSystem::GetScreen().GreenMask & color.value) +
			               (uint8_t)(d & LHSystem::GetScreen().GreenMask)) >= LHSystem::GetScreen().GreenMask)
				g = LHSystem::GetScreen().GreenMask;
			unsigned b =
				(uint8_t)(d & LHSystem::GetScreen().BlueMask) + (uint8_t)(LHSystem::GetScreen().BlueMask & color.value);
			if (b >= LHSystem::GetScreen().BlueMask)
				b = LHSystem::GetScreen().BlueMask;
			*p = (uint16_t)(r + g + b);
		}
		else if ((mode & 8) != 0)
		{
			uint8_t d = *(uint8_t*)p;
			*p = ((uint8_t)(LHSystem::GetScreen().RedMask & d) != (uint8_t)(LHSystem::GetScreen().RedMask & color.value)
			          ? (uint8_t)(LHSystem::GetScreen().RedMask & d) -
			                (uint8_t)(LHSystem::GetScreen().RedMask & color.value)
			          : 0) +
			     ((uint8_t)(d & LHSystem::GetScreen().GreenMask) !=
			              (uint8_t)(LHSystem::GetScreen().GreenMask & color.value)
			          ? (uint8_t)(d & LHSystem::GetScreen().GreenMask) -
			                (uint8_t)(LHSystem::GetScreen().GreenMask & color.value)
			          : 0) +
			     ((uint8_t)(d & LHSystem::GetScreen().BlueMask) !=
			              (uint8_t)(LHSystem::GetScreen().BlueMask & color.value)
			          ? (uint8_t)(d & LHSystem::GetScreen().BlueMask) -
			                (uint8_t)(LHSystem::GetScreen().BlueMask & color.value)
			          : 0);
		}
		else
		{
			*p = color.value;
		}
		++p;
		if (!--n)
			return LH_OK;
	}
}

LH_RETURN LHDraw::HVLine24(long x0, long y0, long x1, long y1, LHColor color, unsigned long mode)
{
	long right = x1;
	long left = x0;
	long top, bottom;
	if (x0 <= x1)
	{
		top = y0;
		bottom = y1;
		if (y0 > y1)
		{
			bottom = y0;
			top = y1;
		}
	}
	else
	{
		bottom = y1;
		top = y0;
		right = x0;
		left = x1;
	}

	if (top != bottom)
	{
		if (left != right)
			return LH_ERROR;
		if (left > LHSystem::GetScreen().GraphicsWindow.end.x || left < LHSystem::GetScreen().GraphicsWindow.start.x ||
		    top > LHSystem::GetScreen().GraphicsWindow.end.y || bottom < LHSystem::GetScreen().GraphicsWindow.start.y)
			return LH_FAIL;
		if (top < LHSystem::GetScreen().GraphicsWindow.start.y)
			top = LHSystem::GetScreen().GraphicsWindow.start.y;
		if (bottom > LHSystem::GetScreen().GraphicsWindow.end.y)
			bottom = LHSystem::GetScreen().GraphicsWindow.end.y;
		uint8_t* p = (uint8_t*)(left + top * LHSystem::GetScreen().backPixelPitch + LHSystem::GetScreen().backAddress +
		                        2 * (left + top * LHSystem::GetScreen().backPixelPitch));
		long     n = bottom - top + 1;
		while (n)
		{
			if ((mode & 0x580E) == 0)
			{
				p[2] = color.r;
				p[1] = color.r;
				*p = color.b;
			}
			else if ((mode & 2) != 0)
			{
				p[2] = (uint8_t)((color.r + p[2]) / 2);
				p[1] = (uint8_t)((p[1] + color.g) / 2);
				*p = (uint8_t)((*p + color.b) / 2);
			}
			else if ((mode & 4) != 0)
			{
				int bch = *p + color.b;
				if (bch >= LHSystem::GetScreen().MaxBlue)
					bch = LHSystem::GetScreen().MaxBlue;
				int gch = color.g + p[1];
				if (gch >= LHSystem::GetScreen().MaxGreen)
					gch = LHSystem::GetScreen().MaxGreen;
				uint8_t rch = LHSystem::GetScreen().maxRed;
				if (color.r + p[2] < LHSystem::GetScreen().maxRed)
					rch = (uint8_t)(color.r + p[2]);
				p[2] = rch;
				p[1] = (uint8_t)gch;
				*p = (uint8_t)bch;
			}
			else if ((mode & 8) != 0)
			{
				int rr = p[2] - color.r;
				p[2] = (uint8_t)((rr <= 0) ? 0 : rr);
				int gg = p[1] - color.g;
				p[1] = (uint8_t)((gg <= 0) ? 0 : gg);
				int bb = *p - color.b;
				*p = (uint8_t)((bb <= 0) ? 0 : bb);
			}
			else
			{
				p[2] = color.r;
				p[1] = color.r;
				*p = color.b;
			}
			p += 3 * LHSystem::GetScreen().backPixelPitch;
			--n;
		}
		return LH_OK;
	}

	if (top > LHSystem::GetScreen().GraphicsWindow.end.y || top < LHSystem::GetScreen().GraphicsWindow.start.y ||
	    left > LHSystem::GetScreen().GraphicsWindow.end.x || right < LHSystem::GetScreen().GraphicsWindow.start.x)
		return LH_FAIL;
	if (left < LHSystem::GetScreen().GraphicsWindow.start.x)
		left = LHSystem::GetScreen().GraphicsWindow.start.x;
	if (right > LHSystem::GetScreen().GraphicsWindow.end.x)
		right = LHSystem::GetScreen().GraphicsWindow.end.x;
	uint8_t* p = (uint8_t*)(left + top * LHSystem::GetScreen().backPixelPitch + LHSystem::GetScreen().backAddress +
	                        2 * (left + top * LHSystem::GetScreen().backPixelPitch));
	long     n = right - left + 1;
	while (n)
	{
		if ((mode & 0x580E) == 0)
		{
			p[2] = color.r;
			p[1] = color.r;
			*p = color.b;
		}
		else if ((mode & 2) != 0)
		{
			p[2] = (uint8_t)((color.r + p[2]) / 2);
			p[1] = (uint8_t)((p[1] + color.g) / 2);
			*p = (uint8_t)((*p + color.b) / 2);
		}
		else if ((mode & 4) != 0)
		{
			int bch = color.b + *p;
			if (bch >= LHSystem::GetScreen().MaxBlue)
				bch = LHSystem::GetScreen().MaxBlue;
			int gch = color.g + p[1];
			if (gch >= LHSystem::GetScreen().MaxGreen)
				gch = LHSystem::GetScreen().MaxGreen;
			int rch = p[2] + color.r;
			if (rch >= LHSystem::GetScreen().maxRed)
				rch = LHSystem::GetScreen().maxRed;
			p[2] = (uint8_t)rch;
			p[1] = (uint8_t)gch;
			*p = (uint8_t)bch;
		}
		else if ((mode & 8) != 0)
		{
			int     bb = *p - color.b;
			uint8_t nb = (uint8_t)((bb <= 0) ? 0 : bb);
			int     rv = p[2];
			int     gg = p[1] - color.g;
			p[1] = (uint8_t)((gg <= 0) ? 0 : gg);
			*p = nb;
			int rr = rv - color.r;
			p[2] = (uint8_t)((rr <= 0) ? 0 : rr);
		}
		else
		{
			p[2] = color.r;
			p[1] = color.r;
			*p = color.b;
		}
		p += 3;
		--n;
	}
	return LH_OK;
}

LH_RETURN LHDraw::Line24(long x0, long y0, long x1, long y1, LHColor color, unsigned long mode, LHColor* drawBuffer,
                         unsigned long pixelPitch)
{
	(void)x0;
	(void)y0;
	(void)x1;
	(void)y1;
	(void)color;
	(void)mode;
	(void)drawBuffer;
	(void)pixelPitch;
	return LH_OK;
}

LH_RETURN LHDraw::Line16(long x0, long y0, long x1, long y1, LHPixel16 color, unsigned long mode, LHPixel16* drawBuffer,
                         unsigned long pixelPitch)
{
	(void)x0;
	(void)y0;
	(void)x1;
	(void)y1;
	(void)color;
	(void)mode;
	(void)drawBuffer;
	(void)pixelPitch;
	return LH_OK;
}
