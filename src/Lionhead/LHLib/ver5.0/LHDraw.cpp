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
	if (left > window.end.X() || right < window.start.X() || top > window.end.Y() || bottom < window.start.Y())
		return LH_FAIL;
	if (left < window.start.X())
	{
		clip |= 1 << LH_BOX_EDGE_LEFT;
		left = window.start.X();
	}
	if (right > window.end.X())
	{
		clip |= 1 << LH_BOX_EDGE_RIGHT;
		right = window.end.X();
	}
	if (top < window.start.Y())
	{
		clip |= 1 << LH_BOX_EDGE_TOP;
		top = window.start.Y();
	}
	if (bottom > window.end.Y())
	{
		clip |= 1 << LH_BOX_EDGE_BOTTOM;
		bottom = window.end.Y();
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
	if (left > window.end.X() || right < window.start.X() || top > window.end.Y() || bottom < window.start.Y())
		return LH_FAIL;
	if (left < window.start.X())
	{
		clip |= 1 << LH_BOX_EDGE_LEFT;
		left = window.start.X();
	}
	if (right > window.end.X())
	{
		clip |= 1 << LH_BOX_EDGE_RIGHT;
		right = window.end.X();
	}
	if (top < window.start.Y())
	{
		clip |= 1 << LH_BOX_EDGE_TOP;
		top = window.start.Y();
	}
	if (bottom > window.end.Y())
	{
		clip |= 1 << LH_BOX_EDGE_BOTTOM;
		bottom = window.end.Y();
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

LH_RETURN LHDraw::EmbossedBox16(long left, long top, long right, long bottom, LHPixel16 fillColor, LHPixel16 edgeColor,
                                uint8_t lightDir, uint8_t bevelWidth, unsigned long style)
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
	if (bottom - top < bevelWidth * 2 + 1)
		return LH_FAIL;
	if (right - left < bevelWidth * 2 + 1)
		return LH_FAIL;
	if (left > window.end.X() || right < window.start.X() || top > window.end.Y() || bottom < window.start.Y())
		return LH_FAIL;
	if (left < window.start.X())
	{
		clip[LH_BOX_EDGE_LEFT] = window.start.X() - left;
		left = window.start.X();
	}
	if (right > window.end.X())
	{
		clip[LH_BOX_EDGE_RIGHT] = right - window.end.X();
		right = window.end.X() - 1;
	}
	if (top < window.start.Y())
	{
		clip[LH_BOX_EDGE_TOP] = window.start.Y() - top;
		top = window.start.Y();
	}
	if (bottom > window.end.Y())
	{
		clip[LH_BOX_EDGE_BOTTOM] = bottom - window.end.Y();
		bottom = window.end.Y() - 1;
	}

	if (style & LH_DRAW_STYLE_SUNKEN)
		lightDir ^= LH_BOX_EDGE_LAST / 2;
	int side = lightDir;
	for (i = 0; i < LH_BOX_EDGE_LAST; i++)
	{
		shade[side] = light_table[i];
		if (++side >= LH_BOX_EDGE_LAST)
			side = 0;
	}

	if (!(style & LH_DRAW_STYLE_NO_FILL))
	{
		if (style == 0)
		{
			for (pos = top; pos <= bottom; pos++)
				result = LHSystem::GetDraw().HVLine16(left, pos, right, pos, fillColor);
		}
		else if (style & LH_DRAW_STYLE_BLEND_FILL)
		{
			for (pos = top; pos <= bottom; pos++)
				result = LHSystem::GetDraw().HVLine16(left, pos, right, pos, fillColor, style | LH_DRAW_STYLE_BLEND);
		}
		else
		{
			for (pos = top; pos <= bottom; pos++)
				result = LHSystem::GetDraw().HVLine16(left, pos, right, pos, fillColor, style);
		}
	}

	pos = y0;
	start = x0;
	end = x1;
	for (i = bevelWidth; i; i--)
	{
		if (clip[LH_BOX_EDGE_TOP] == 0)
		{
			int blue =
				min(fillColor.GetB() + shade[LH_BOX_EDGE_TOP] * edgeColor.GetB(), LHSystem::GetScreen().GetMaxBlue());
			int green =
				min(fillColor.GetG() + shade[LH_BOX_EDGE_TOP] * edgeColor.GetG(), LHSystem::GetScreen().GetMaxGreen());
			int red =
				min(fillColor.GetR() + shade[LH_BOX_EDGE_TOP] * edgeColor.GetR(), LHSystem::GetScreen().GetMaxRed());
			pixel.Set(red, green, blue);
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
	for (i = bevelWidth; i; i--)
	{
		if (clip[LH_BOX_EDGE_RIGHT] == 0)
		{
			int blue =
				min(fillColor.GetB() + shade[LH_BOX_EDGE_RIGHT] * edgeColor.GetB(), LHSystem::GetScreen().GetMaxBlue());
			int green = min(fillColor.GetG() + shade[LH_BOX_EDGE_RIGHT] * edgeColor.GetG(),
			                LHSystem::GetScreen().GetMaxGreen());
			int red =
				min(fillColor.GetR() + shade[LH_BOX_EDGE_RIGHT] * edgeColor.GetR(), LHSystem::GetScreen().GetMaxRed());
			pixel.Set(red, green, blue);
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
	for (i = bevelWidth; i; i--)
	{
		if (clip[LH_BOX_EDGE_BOTTOM] == 0)
		{
			int blue = min(fillColor.GetB() + shade[LH_BOX_EDGE_BOTTOM] * edgeColor.GetB(),
			               LHSystem::GetScreen().GetMaxBlue());
			int green = min(fillColor.GetG() + shade[LH_BOX_EDGE_BOTTOM] * edgeColor.GetG(),
			                LHSystem::GetScreen().GetMaxGreen());
			int red =
				min(fillColor.GetR() + shade[LH_BOX_EDGE_BOTTOM] * edgeColor.GetR(), LHSystem::GetScreen().GetMaxRed());
			pixel.Set(red, green, blue);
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
	for (i = bevelWidth; i; i--)
	{
		if (clip[LH_BOX_EDGE_LEFT] == 0)
		{
			int blue =
				min(fillColor.GetB() + shade[LH_BOX_EDGE_LEFT] * edgeColor.GetB(), LHSystem::GetScreen().GetMaxBlue());
			int green =
				min(fillColor.GetG() + shade[LH_BOX_EDGE_LEFT] * edgeColor.GetG(), LHSystem::GetScreen().GetMaxGreen());
			int red =
				min(fillColor.GetR() + shade[LH_BOX_EDGE_LEFT] * edgeColor.GetR(), LHSystem::GetScreen().GetMaxRed());
			pixel.Set(red, green, blue);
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

LH_RETURN LHDraw::EmbossedBox24(long left, long top, long right, long bottom, LHColor fillColor, LHColor edgeColor,
                                uint8_t lightDir, uint8_t bevelWidth, unsigned long style)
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
	if (bottom - top < bevelWidth * 2 + 1)
		return LH_FAIL;
	if (right - left < bevelWidth * 2 + 1)
		return LH_FAIL;
	if (left > window.end.X() || right < window.start.X() || top > window.end.Y() || bottom < window.start.Y())
		return LH_FAIL;
	if (left < window.start.X())
	{
		clip[LH_BOX_EDGE_LEFT] = window.start.X() - left;
		left = window.start.X();
	}
	if (right > window.end.X())
	{
		clip[LH_BOX_EDGE_RIGHT] = right - window.end.X();
		right = window.end.X() - 1;
	}
	if (top < window.start.Y())
	{
		clip[LH_BOX_EDGE_TOP] = window.start.Y() - top;
		top = window.start.Y();
	}
	if (bottom > window.end.Y())
	{
		clip[LH_BOX_EDGE_BOTTOM] = bottom - window.end.Y();
		bottom = window.end.Y() - 1;
	}

	if (style & LH_DRAW_STYLE_SUNKEN)
		lightDir ^= LH_BOX_EDGE_LAST / 2;
	int side = lightDir;
	for (i = 0; i < LH_BOX_EDGE_LAST; i++)
	{
		shade[side] = light_table[i];
		if (++side >= LH_BOX_EDGE_LAST)
			side = 0;
	}

	if (!(style & LH_DRAW_STYLE_NO_FILL))
	{
		if (style == 0)
		{
			for (pos = top; pos <= bottom; pos++)
				result = LHSystem::GetDraw().HVLine24(left, pos, right, pos, fillColor);
		}
		else if (style & LH_DRAW_STYLE_BLEND_FILL)
		{
			for (pos = top; pos <= bottom; pos++)
				result = LHSystem::GetDraw().HVLine24(left, pos, right, pos, fillColor, style | LH_DRAW_STYLE_BLEND);
		}
		else
		{
			for (pos = top; pos <= bottom; pos++)
				result = LHSystem::GetDraw().HVLine24(left, pos, right, pos, fillColor, style);
		}
	}

	pos = y0;
	start = x0;
	end = x1;
	for (i = bevelWidth; i; i--)
	{
		if (clip[LH_BOX_EDGE_TOP] == 0)
		{
			int blue =
				min(fillColor.GetB() + shade[LH_BOX_EDGE_TOP] * edgeColor.GetB(), LHSystem::GetScreen().GetMaxBlue());
			int green =
				min(fillColor.GetG() + shade[LH_BOX_EDGE_TOP] * edgeColor.GetG(), LHSystem::GetScreen().GetMaxGreen());
			int red =
				min(fillColor.GetR() + shade[LH_BOX_EDGE_TOP] * edgeColor.GetR(), LHSystem::GetScreen().GetMaxRed());
			color.r = red;
			color.g = green;
			color.b = blue;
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
	for (i = bevelWidth; i; i--)
	{
		if (clip[LH_BOX_EDGE_RIGHT] == 0)
		{
			int blue =
				min(fillColor.GetB() + shade[LH_BOX_EDGE_RIGHT] * edgeColor.GetB(), LHSystem::GetScreen().GetMaxBlue());
			int green = min(fillColor.GetG() + shade[LH_BOX_EDGE_RIGHT] * edgeColor.GetG(),
			                LHSystem::GetScreen().GetMaxGreen());
			int red =
				min(fillColor.GetR() + shade[LH_BOX_EDGE_RIGHT] * edgeColor.GetR(), LHSystem::GetScreen().GetMaxRed());
			color.r = red;
			color.g = green;
			color.b = blue;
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
	for (i = bevelWidth; i; i--)
	{
		if (clip[LH_BOX_EDGE_BOTTOM] == 0)
		{
			int blue = min(fillColor.GetB() + shade[LH_BOX_EDGE_BOTTOM] * edgeColor.GetB(),
			               LHSystem::GetScreen().GetMaxBlue());
			int green = min(fillColor.GetG() + shade[LH_BOX_EDGE_BOTTOM] * edgeColor.GetG(),
			                LHSystem::GetScreen().GetMaxGreen());
			int red =
				min(fillColor.GetR() + shade[LH_BOX_EDGE_BOTTOM] * edgeColor.GetR(), LHSystem::GetScreen().GetMaxRed());
			color.r = red;
			color.g = green;
			color.b = blue;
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
	for (i = bevelWidth; i; i--)
	{
		if (clip[LH_BOX_EDGE_LEFT] == 0)
		{
			int blue =
				min(fillColor.GetB() + shade[LH_BOX_EDGE_LEFT] * edgeColor.GetB(), LHSystem::GetScreen().GetMaxBlue());
			int green =
				min(fillColor.GetG() + shade[LH_BOX_EDGE_LEFT] * edgeColor.GetG(), LHSystem::GetScreen().GetMaxGreen());
			int red =
				min(fillColor.GetR() + shade[LH_BOX_EDGE_LEFT] * edgeColor.GetR(), LHSystem::GetScreen().GetMaxRed());
			color.r = red;
			color.g = green;
			color.b = blue;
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
