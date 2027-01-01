#include <Lionhead/LHLib/ver5.0/LHDraw.h>

#include <string.h>

#include <Lionhead/LH3DLib/development/LHColor.h>
#include <Lionhead/LH3DLib/development/LHCoord.h>
#include <Lionhead/LH3DLib/development/LHRegion.h>
#include <Lionhead/LHLib/ver5.0/LHReturn.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLib/ver5.0/LHPixel16Inline.h>

// BW1W120 00c34178 BW1M119 011da6f0 (LHCombined Release)
static int8_t light_table[LH_BOX_EDGE_LAST] = {2, 1, -2, -1};

LH_RETURN LHDraw::Box16(long left, long top, long right, long bottom, LHPixel16 color)
{
	LHSystem::GetDraw().HVLine16(left, top, right, top, color);
	LHSystem::GetDraw().HVLine16(right, top, right, bottom, color);
	LHSystem::GetDraw().HVLine16(left, bottom, right, bottom, color);
	return LHSystem::GetDraw().HVLine16(left, top, left, bottom, color);
}

LH_RETURN LHDraw::Box24(long left, long top, long right, long bottom, LHColor color)
{
	LHSystem::GetDraw().HVLine24(left, top, right, top, color);
	LHSystem::GetDraw().HVLine24(right, top, right, bottom, color);
	LHSystem::GetDraw().HVLine24(left, bottom, right, bottom, color);
	return LHSystem::GetDraw().HVLine24(left, top, left, bottom, color);
}

LH_RETURN LHDraw::Box16(long left, long top, long right, long bottom, LHPixel16 color, unsigned long style)
{
	LH_RETURN result = LH_FAIL;
	uint32_t  clip = 0;
	LHRegion  window = LHSystem::GetScreen().GetGraphicsWindow();
	if (left > right)
	{
		left ^= right;
		right ^= left;
		left ^= right;
	}
	if (top > bottom)
	{
		top ^= bottom;
		bottom ^= top;
		top ^= bottom;
	}
	if (left > window.X2() || right < window.X1() || top > window.Y2() || bottom < window.Y1())
		return LH_FAIL;
	if (left < window.X1())
	{
		clip |= 1 << LH_BOX_EDGE_LEFT;
		left = window.X1();
	}
	if (right > window.X2())
	{
		clip |= 1 << LH_BOX_EDGE_RIGHT;
		right = window.X2();
	}
	if (top < window.Y1())
	{
		clip |= 1 << LH_BOX_EDGE_TOP;
		top = window.Y1();
	}
	if (bottom > window.Y2())
	{
		clip |= 1 << LH_BOX_EDGE_BOTTOM;
		bottom = window.Y2();
	}

	if (style == LH_DRAW_STYLE_SOLID)
	{
		if (!(clip & (1 << LH_BOX_EDGE_TOP)))
			result = LHSystem::GetDraw().HVLine16(left, top, right, top, color);
		if (!(clip & (1 << LH_BOX_EDGE_RIGHT)))
			result = LHSystem::GetDraw().HVLine16(right, top, right, bottom, color);
		if (!(clip & (1 << LH_BOX_EDGE_BOTTOM)))
			result = LHSystem::GetDraw().HVLine16(left, bottom, right, bottom, color);
		if (!(clip & (1 << LH_BOX_EDGE_LEFT)))
			result = LHSystem::GetDraw().HVLine16(left, top, left, bottom, color);
	}
	else
	{
		if (style & LH_DRAW_STYLE_FILL)
		{
			if (style == (LH_DRAW_STYLE_FILL | LH_DRAW_STYLE_SOLID))
			{
				for (; top <= bottom; top++)
					LHSystem::GetDraw().HVLine16(left, top, right, top, color);
			}
			else
			{
				for (; top <= bottom; top++)
					LHSystem::GetDraw().HVLine16(left, top, right, top, color, style);
			}
			return LH_OK;
		}
		if (!(clip & (1 << LH_BOX_EDGE_TOP)))
			result = LHSystem::GetDraw().HVLine16(left, top, right, top, color, style);
		if (!(clip & (1 << LH_BOX_EDGE_RIGHT)))
			result = LHSystem::GetDraw().HVLine16(right, top, right, bottom, color, style);
		if (!(clip & (1 << LH_BOX_EDGE_BOTTOM)))
			result = LHSystem::GetDraw().HVLine16(left, bottom, right, bottom, color, style);
		if (!(clip & (1 << LH_BOX_EDGE_LEFT)))
			result = LHSystem::GetDraw().HVLine16(left, top, left, bottom, color, style);
	}
	return result;
}

LH_RETURN LHDraw::Box24(long left, long top, long right, long bottom, LHColor color, unsigned long style)
{
	LH_RETURN result = LH_FAIL;
	uint32_t  clip = 0;
	LHRegion  window = LHSystem::GetScreen().GetGraphicsWindow();
	if (left > right)
	{
		left ^= right;
		right ^= left;
		left ^= right;
	}
	if (top > bottom)
	{
		top ^= bottom;
		bottom ^= top;
		top ^= bottom;
	}
	if (left > window.X2() || right < window.X1() || top > window.Y2() || bottom < window.Y1())
		return LH_FAIL;
	if (left < window.X1())
	{
		clip |= 1 << LH_BOX_EDGE_LEFT;
		left = window.X1();
	}
	if (right > window.X2())
	{
		clip |= 1 << LH_BOX_EDGE_RIGHT;
		right = window.X2();
	}
	if (top < window.Y1())
	{
		clip |= 1 << LH_BOX_EDGE_TOP;
		top = window.Y1();
	}
	if (bottom > window.Y2())
	{
		clip |= 1 << LH_BOX_EDGE_BOTTOM;
		bottom = window.Y2();
	}

	if (style == LH_DRAW_STYLE_SOLID)
	{
		if (!(clip & (1 << LH_BOX_EDGE_TOP)))
			result = LHSystem::GetDraw().HVLine24(left, top, right, top, color);
		if (!(clip & (1 << LH_BOX_EDGE_RIGHT)))
			result = LHSystem::GetDraw().HVLine24(right, top, right, bottom, color);
		if (!(clip & (1 << LH_BOX_EDGE_BOTTOM)))
			result = LHSystem::GetDraw().HVLine24(left, bottom, right, bottom, color);
		if (!(clip & (1 << LH_BOX_EDGE_LEFT)))
			result = LHSystem::GetDraw().HVLine24(left, top, left, bottom, color);
	}
	else
	{
		if (style & LH_DRAW_STYLE_FILL)
		{
			if (style == (LH_DRAW_STYLE_FILL | LH_DRAW_STYLE_SOLID))
			{
				for (; top <= bottom; top++)
					LHSystem::GetDraw().HVLine24(left, top, right, top, color);
			}
			else
			{
				for (; top <= bottom; top++)
					LHSystem::GetDraw().HVLine24(left, top, right, top, color, style);
			}
			return LH_OK;
		}
		if (!(clip & (1 << LH_BOX_EDGE_TOP)))
			result = LHSystem::GetDraw().HVLine24(left, top, right, top, color, style);
		if (!(clip & (1 << LH_BOX_EDGE_RIGHT)))
			result = LHSystem::GetDraw().HVLine24(right, top, right, bottom, color, style);
		if (!(clip & (1 << LH_BOX_EDGE_BOTTOM)))
			result = LHSystem::GetDraw().HVLine24(left, bottom, right, bottom, color, style);
		if (!(clip & (1 << LH_BOX_EDGE_LEFT)))
			result = LHSystem::GetDraw().HVLine24(left, top, left, bottom, color, style);
	}
	return result;
}

LH_RETURN LHDraw::EmbossedBox16(long left, long top, long right, long bottom, LHPixel16 fill, LHPixel16 edge,
                                uint8_t light_dir, uint8_t bevel_width, unsigned long style)
{
	LH_RETURN result = LH_FAIL;
	long      x0 = left;
	long      y0 = top;
	long      x1 = right;
	long      y1 = bottom;
	LHRegion  window = LHSystem::GetScreen().GetGraphicsWindow();
	uint32_t  clip[LH_BOX_EDGE_LAST];
	int       shade[LH_BOX_EDGE_LAST];
	int       i;
	LHPixel16 pixel;
	long      pos;
	long      start;
	long      end;

	memset(clip, 0, sizeof(clip));

	if (left > right)
	{
		left ^= right;
		right ^= left;
		left ^= right;
	}
	if (top > bottom)
	{
		top ^= bottom;
		bottom ^= top;
		top ^= bottom;
	}
	int minSize = bevel_width * 2 + 1;
	if (bottom - top < minSize)
		return LH_FAIL;
	if (right - left < minSize)
		return LH_FAIL;
	if (left > window.X2() || right < window.X1() || top > window.Y2() || bottom < window.Y1())
		return LH_FAIL;
	if (left < window.X1())
	{
		clip[LH_BOX_EDGE_LEFT] = window.X1() - left;
		left = window.X1();
	}
	if (right > window.X2())
	{
		clip[LH_BOX_EDGE_RIGHT] = right - window.X2();
		right = window.X2() - 1;
	}
	if (top < window.Y1())
	{
		clip[LH_BOX_EDGE_TOP] = window.Y1() - top;
		top = window.Y1();
	}
	if (bottom > window.Y2())
	{
		clip[LH_BOX_EDGE_BOTTOM] = bottom - window.Y2();
		bottom = window.Y2() - 1;
	}

	if (style & LH_DRAW_STYLE_SUNKEN)
		light_dir ^= LH_BOX_EDGE_LAST / 2;
	int side = light_dir;
	for (start = 0; start < LH_BOX_EDGE_LAST; start++)
	{
		shade[side] = light_table[start];
		if (++side >= LH_BOX_EDGE_LAST)
			side = 0;
	}

	if (!(style & LH_DRAW_STYLE_NO_FILL))
	{
		if (style == 0)
		{
			for (pos = top; pos <= bottom; pos++)
				result = LHSystem::GetDraw().HVLine16(left, pos, right, pos, fill);
		}
		else if (style & LH_DRAW_STYLE_BLEND_FILL)
		{
			for (pos = top; pos <= bottom; pos++)
				result = LHSystem::GetDraw().HVLine16(left, pos, right, pos, fill, style | LH_DRAW_STYLE_BLEND);
		}
		else
		{
			for (pos = top; pos <= bottom; pos++)
				result = LHSystem::GetDraw().HVLine16(left, pos, right, pos, fill, style);
		}
	}

	pos = y0;
	start = x0;
	end = x1;
	for (i = bevel_width; i; i--)
	{
		if (clip[LH_BOX_EDGE_TOP] == 0)
		{
			pixel.Set(min(fill.GetR() + shade[LH_BOX_EDGE_TOP] * edge.GetR(), LHSystem::GetScreen().GetMaxRed()),
			          min(fill.GetG() + shade[LH_BOX_EDGE_TOP] * edge.GetG(), LHSystem::GetScreen().GetMaxGreen()),
			          min(fill.GetB() + shade[LH_BOX_EDGE_TOP] * edge.GetB(), LHSystem::GetScreen().GetMaxBlue()));
			result = LHSystem::GetDraw().HVLine16(start++, pos, end--, pos, pixel, style | LH_DRAW_STYLE_SOLID);
			pos++;
		}
		else
		{
			clip[LH_BOX_EDGE_TOP]--;
		}
	}
	pos = x1;
	start = y0;
	end = y1;
	for (i = bevel_width; i; i--)
	{
		if (clip[LH_BOX_EDGE_RIGHT] == 0)
		{
			pixel.Set(min(fill.GetR() + shade[LH_BOX_EDGE_RIGHT] * edge.GetR(), LHSystem::GetScreen().GetMaxRed()),
			          min(fill.GetG() + shade[LH_BOX_EDGE_RIGHT] * edge.GetG(), LHSystem::GetScreen().GetMaxGreen()),
			          min(fill.GetB() + shade[LH_BOX_EDGE_RIGHT] * edge.GetB(), LHSystem::GetScreen().GetMaxBlue()));
			result = LHSystem::GetDraw().HVLine16(pos, start++, pos, end--, pixel, style | LH_DRAW_STYLE_SOLID);
			pos--;
		}
		else
		{
			clip[LH_BOX_EDGE_RIGHT]--;
		}
	}
	pos = y1;
	start = x0;
	end = x1;
	for (i = bevel_width; i; i--)
	{
		if (clip[LH_BOX_EDGE_BOTTOM] == 0)
		{
			pixel.Set(min(fill.GetR() + shade[LH_BOX_EDGE_BOTTOM] * edge.GetR(), LHSystem::GetScreen().GetMaxRed()),
			          min(fill.GetG() + shade[LH_BOX_EDGE_BOTTOM] * edge.GetG(), LHSystem::GetScreen().GetMaxGreen()),
			          min(fill.GetB() + shade[LH_BOX_EDGE_BOTTOM] * edge.GetB(), LHSystem::GetScreen().GetMaxBlue()));
			result = LHSystem::GetDraw().HVLine16(start++, pos, end--, pos, pixel, style | LH_DRAW_STYLE_SOLID);
			pos--;
		}
		else
		{
			clip[LH_BOX_EDGE_BOTTOM]--;
		}
	}
	pos = x0;
	start = y0;
	end = y1;
	for (i = bevel_width; i; i--)
	{
		if (clip[LH_BOX_EDGE_LEFT] == 0)
		{
			pixel.Set(min(fill.GetR() + shade[LH_BOX_EDGE_LEFT] * edge.GetR(), LHSystem::GetScreen().GetMaxRed()),
			          min(fill.GetG() + shade[LH_BOX_EDGE_LEFT] * edge.GetG(), LHSystem::GetScreen().GetMaxGreen()),
			          min(fill.GetB() + shade[LH_BOX_EDGE_LEFT] * edge.GetB(), LHSystem::GetScreen().GetMaxBlue()));
			result = LHSystem::GetDraw().HVLine16(pos, start++, pos, end--, pixel, style | LH_DRAW_STYLE_SOLID);
			pos++;
		}
		else
		{
			clip[LH_BOX_EDGE_LEFT]--;
		}
	}
	return result;
}

LH_RETURN LHDraw::EmbossedBox24(long left, long top, long right, long bottom, LHColor fill, LHColor edge,
                                uint8_t light_dir, uint8_t bevel_width, unsigned long style)
{
	LH_RETURN result = LH_FAIL;
	long      x0 = left;
	long      y0 = top;
	long      x1 = right;
	long      y1 = bottom;
	LHRegion  window = LHSystem::GetScreen().GetGraphicsWindow();
	uint32_t  clip[LH_BOX_EDGE_LAST];
	int       shade[LH_BOX_EDGE_LAST];
	int       i;
	LHColor   color;
	long      pos;
	long      start;
	long      end;

	memset(clip, 0, sizeof(clip));

	if (left > right)
	{
		left ^= right;
		right ^= left;
		left ^= right;
	}
	if (top > bottom)
	{
		top ^= bottom;
		bottom ^= top;
		top ^= bottom;
	}
	int minSize = bevel_width * 2 + 1;
	if (bottom - top < minSize)
		return LH_FAIL;
	if (right - left < minSize)
		return LH_FAIL;
	if (left > window.X2() || right < window.X1() || top > window.Y2() || bottom < window.Y1())
		return LH_FAIL;
	if (left < window.X1())
	{
		clip[LH_BOX_EDGE_LEFT] = window.X1() - left;
		left = window.X1();
	}
	if (right > window.X2())
	{
		clip[LH_BOX_EDGE_RIGHT] = right - window.X2();
		right = window.X2() - 1;
	}
	if (top < window.Y1())
	{
		clip[LH_BOX_EDGE_TOP] = window.Y1() - top;
		top = window.Y1();
	}
	if (bottom > window.Y2())
	{
		clip[LH_BOX_EDGE_BOTTOM] = bottom - window.Y2();
		bottom = window.Y2() - 1;
	}

	if (style & LH_DRAW_STYLE_SUNKEN)
		light_dir ^= LH_BOX_EDGE_LAST / 2;
	int side = light_dir;
	for (start = 0; start < LH_BOX_EDGE_LAST; start++)
	{
		shade[side] = light_table[start];
		if (++side >= LH_BOX_EDGE_LAST)
			side = 0;
	}

	if (!(style & LH_DRAW_STYLE_NO_FILL))
	{
		if (style == 0)
		{
			for (pos = top; pos <= bottom; pos++)
				result = LHSystem::GetDraw().HVLine24(left, pos, right, pos, fill);
		}
		else if (style & LH_DRAW_STYLE_BLEND_FILL)
		{
			for (pos = top; pos <= bottom; pos++)
				result = LHSystem::GetDraw().HVLine24(left, pos, right, pos, fill, style | LH_DRAW_STYLE_BLEND);
		}
		else
		{
			for (pos = top; pos <= bottom; pos++)
				result = LHSystem::GetDraw().HVLine24(left, pos, right, pos, fill, style);
		}
	}

	pos = y0;
	start = x0;
	end = x1;
	for (i = bevel_width; i; i--)
	{
		if (clip[LH_BOX_EDGE_TOP] == 0)
		{
			color.Set(min(fill.GetR() + shade[LH_BOX_EDGE_TOP] * edge.GetR(), LHSystem::GetScreen().GetMaxRed()),
			          min(fill.GetG() + shade[LH_BOX_EDGE_TOP] * edge.GetG(), LHSystem::GetScreen().GetMaxGreen()),
			          min(fill.GetB() + shade[LH_BOX_EDGE_TOP] * edge.GetB(), LHSystem::GetScreen().GetMaxBlue()));
			result = LHSystem::GetDraw().HVLine24(start++, pos, end--, pos, color, style | LH_DRAW_STYLE_SOLID);
			pos++;
		}
		else
		{
			clip[LH_BOX_EDGE_TOP]--;
		}
	}
	pos = x1;
	start = y0;
	end = y1;
	for (i = bevel_width; i; i--)
	{
		if (clip[LH_BOX_EDGE_RIGHT] == 0)
		{
			color.Set(min(fill.GetR() + shade[LH_BOX_EDGE_RIGHT] * edge.GetR(), LHSystem::GetScreen().GetMaxRed()),
			          min(fill.GetG() + shade[LH_BOX_EDGE_RIGHT] * edge.GetG(), LHSystem::GetScreen().GetMaxGreen()),
			          min(fill.GetB() + shade[LH_BOX_EDGE_RIGHT] * edge.GetB(), LHSystem::GetScreen().GetMaxBlue()));
			result = LHSystem::GetDraw().HVLine24(pos, start++, pos, end--, color, style | LH_DRAW_STYLE_SOLID);
			pos--;
		}
		else
		{
			clip[LH_BOX_EDGE_RIGHT]--;
		}
	}
	pos = y1;
	start = x0;
	end = x1;
	for (i = bevel_width; i; i--)
	{
		if (clip[LH_BOX_EDGE_BOTTOM] == 0)
		{
			color.Set(min(fill.GetR() + shade[LH_BOX_EDGE_BOTTOM] * edge.GetR(), LHSystem::GetScreen().GetMaxRed()),
			          min(fill.GetG() + shade[LH_BOX_EDGE_BOTTOM] * edge.GetG(), LHSystem::GetScreen().GetMaxGreen()),
			          min(fill.GetB() + shade[LH_BOX_EDGE_BOTTOM] * edge.GetB(), LHSystem::GetScreen().GetMaxBlue()));
			result = LHSystem::GetDraw().HVLine24(start++, pos, end--, pos, color, style | LH_DRAW_STYLE_SOLID);
			pos--;
		}
		else
		{
			clip[LH_BOX_EDGE_BOTTOM]--;
		}
	}
	pos = x0;
	start = y0;
	end = y1;
	for (i = bevel_width; i; i--)
	{
		if (clip[LH_BOX_EDGE_LEFT] == 0)
		{
			color.Set(min(fill.GetR() + shade[LH_BOX_EDGE_LEFT] * edge.GetR(), LHSystem::GetScreen().GetMaxRed()),
			          min(fill.GetG() + shade[LH_BOX_EDGE_LEFT] * edge.GetG(), LHSystem::GetScreen().GetMaxGreen()),
			          min(fill.GetB() + shade[LH_BOX_EDGE_LEFT] * edge.GetB(), LHSystem::GetScreen().GetMaxBlue()));
			result = LHSystem::GetDraw().HVLine24(pos, start++, pos, end--, color, style | LH_DRAW_STYLE_SOLID);
			pos++;
		}
		else
		{
			clip[LH_BOX_EDGE_LEFT]--;
		}
	}
	return result;
}
