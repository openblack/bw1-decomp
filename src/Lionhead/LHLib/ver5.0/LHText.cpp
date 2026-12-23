#include <Lionhead/LHLib/ver5.0/LHText.h>

#include <string.h>
#include <windows.h>

#include <re_common.h>

#include <Lionhead/LH3DLib/development/LHColor.h>
#include <Lionhead/LH3DLib/development/LHCoord.h>
#include <Lionhead/LH3DLib/development/LHRegion.h>
#include <Lionhead/LHLib/ver5.0/LHDraw.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

#define FONT_POINT_SIZE         6
#define POINTS_PER_INCH_DIVISOR 18
#define FONT_FACE               "Arial"
#define LINE_PITCH              13

// BW1W120 00c3417c BW1M119 null
bool32_t g_lhTextFontUninit = true;
// BW1W120 00e90608 BW1M119 null
HFONT g_lhTextFont;
// BW1W120 00e90610 BW1M119 null
LOGFONTA g_lhTextLogFont;

LH_RETURN LHText::LoadFont(char* file_name, unsigned long flags)
{
	int       maxWidth = 0;
	LH_RETURN result = LHSystem::GetConvert().ToSprites(file_name, this, NULL, flags, NULL, NULL, NULL);
	if (result == LH_OK)
	{
		for (char c = LH_TEXT_FIRST_GLYPH; (uint8_t)c < (uint32_t)(Count + LH_TEXT_FIRST_GLYPH); ++c)
		{
			int width = CharacterWidth(c);
			maxWidth = max(width, maxWidth);
		}
		LineHeight = CharacterHeight(LH_TEXT_CHAR_SPACE);
		SpaceWidth = CharacterWidth(LH_TEXT_CHAR_SPACE);
		MaxWidth = maxWidth;
		TabWidth = SpaceWidth * LH_TEXT_DEFAULT_TAB_SIZE;
		TabSize = LH_TEXT_DEFAULT_TAB_SIZE;
		LHColor black;
		black.Set(0, 0, 0);
		Color = black;
	}
	return result;
}

int LHText::FreeFont()
{
	int result = FreeSpriteList(0);
	if (!result)
	{
		Sprites = NULL;
		Count = 0;
	}
	return result;
}

int LHText::StringWidth(char* start, char* end)
{
	int width = 0;
	int maxWidth = 0;
	if (!end)
		end = &start[strlen(start)];
	for (; start < end; ++start)
	{
		switch (*start)
		{
		case 0:
			break;
		case LH_TEXT_CHAR_TAB:
			width += TabWidth;
			break;
		case LH_TEXT_CHAR_NEWLINE:
			if (maxWidth < width)
				maxWidth = width;
			width = 0;
			break;
		default:
			width += CharacterWidth(*start);
			break;
		}
	}
	return max(maxWidth, width);
}

int LHText::StringHeight(char* start, char* end)
{
	if (!end)
		end = &start[strlen(start)];
	int result = 0;
	while (start < end)
	{
		char c = *start;
		if (!c || start == end || c == LH_TEXT_CHAR_NEWLINE)
		{
			result += LineHeight;
			if (!c || start == end)
				break;
		}
		++start;
	}
	return result;
}

int LHText::WordWidth(char* text)
{
	int result = 0;
	for (char c = *text; c != LH_TEXT_CHAR_SPACE; c = *++text)
	{
		if (c == LH_TEXT_CHAR_TAB || c == LH_TEXT_CHAR_NEWLINE || !c)
			break;
		if (c >= LH_TEXT_CHAR_SPACE)
		{
			result += CharacterWidth(c);
		}
	}
	return result;
}

int LHText::DrawActualTextSprites(long x, long y, char* start, char* end, unsigned long extraSpacing)
{
	long startX = x;
	if (Flags & LH_TEXT_ONE_COLOR)
	{
		for (; start < end; ++start)
		{
			char c = *start;
			if (c == LH_TEXT_CHAR_SPACE)
				x += extraSpacing + SpaceWidth;
			else if (c >= LH_TEXT_FIRST_GLYPH)
			{
				c -= LH_TEXT_FIRST_GLYPH;
				LHSystem::GetDraw().OneColorSprite(x, y, &Sprites[c], Color, 1);
				x += CharacterWidth(*start);
			}
			else if (c == LH_TEXT_CHAR_TAB)
				x += TabSize * (extraSpacing + SpaceWidth);
		}
	}
	else if (Flags & LH_TEXT_UNCLIPPED)
	{
		for (; start < end; ++start)
		{
			char c = *start;
			if (c == LH_TEXT_CHAR_SPACE)
				x += extraSpacing + SpaceWidth;
			else if (c >= LH_TEXT_FIRST_GLYPH)
			{
				c -= LH_TEXT_FIRST_GLYPH;
				LHSystem::GetDraw().Sprite(x, y, &Sprites[c]);
				x += CharacterWidth(*start);
			}
			else if (c == LH_TEXT_CHAR_TAB)
				x += TabSize * (extraSpacing + SpaceWidth);
		}
	}
	else
	{
		for (; start < end; ++start)
		{
			char c = *start;
			if (c == LH_TEXT_CHAR_SPACE)
				x += extraSpacing + SpaceWidth;
			else if (c >= LH_TEXT_FIRST_GLYPH)
			{
				c -= LH_TEXT_FIRST_GLYPH;
				LHSystem::GetDraw().Sprite(x, y, &Sprites[c], 1, LHSystem::GetScreen().backAddress,
				                           LHSystem::GetScreen().backPixelPitch);
				x += CharacterWidth(*start);
			}
			else if (c == LH_TEXT_CHAR_TAB)
				x += TabSize * (extraSpacing + SpaceWidth);
		}
	}
	if (Flags & LH_TEXT_UNDERLINE)
		return LHSystem::GetDraw().HVLine(startX, y + CharacterHeight(LH_TEXT_CHAR_SPACE), x,
		                                  y + CharacterHeight(LH_TEXT_CHAR_SPACE), Color, 1);
	return Flags;
}

int LHText::Draw(long x, long y, char* text, unsigned long flags)
{
	char*    lineStart = text;
	int      spaceCount = 0;
	LHRegion savedGraphicsWindow = LHSystem::GetScreen().GetGraphicsWindow();
	LHSystem::GetScreen().GraphicsWindow = LHSystem::GetScreen().GetTextWindow();
	int  lineWidth = LHSystem::GetScreen().GetTextWindow().Width();
	long textX = LHSystem::GetScreen().GetTextWindow().X1();
	x += textX;
	y += LHSystem::GetScreen().GetTextWindow().Y1();
	Flags = flags;
	long startX = x;
	for (; *text; ++text)
	{
		switch (*text)
		{
		case LH_TEXT_CHAR_TAB:
			x += TabWidth;
			if (x + WordWidth(text + 1) > lineWidth)
			{
				int  extra = 0;
				long lineX;
				if (flags & LH_TEXT_RIGHT)
					lineX = startX + lineWidth - (x - TabWidth - startX);
				else if (flags & LH_TEXT_CENTRE)
					lineX = startX + (lineWidth - (x - TabWidth - startX)) / 2;
				else
				{
					if ((flags & LH_TEXT_JUSTIFY) && spaceCount)
						extra = (lineWidth - (x - SpaceWidth - startX)) / spaceCount;
					lineX = startX;
				}
				DrawActualTextSprites(lineX, y, lineStart, text, extra);
				lineStart = text + 1;
				x = startX;
				y += LineHeight;
				spaceCount = 0;
			}
			else
				spaceCount += TabSize;
			break;
		case LH_TEXT_CHAR_NEWLINE: {
			long lineX;
			if (flags & LH_TEXT_RIGHT)
				lineX = startX + lineWidth - (x - startX);
			else
			{
				lineX = startX;
				if (flags & LH_TEXT_CENTRE)
					lineX = startX + (lineWidth - (x - startX)) / 2;
			}
			DrawActualTextSprites(lineX, y, lineStart, text, 0);
			lineStart = text;
			x = startX;
			y += LineHeight;
			spaceCount = 0;
			break;
		}
		case LH_TEXT_CHAR_SPACE:
			x += SpaceWidth;
			if (x - textX + WordWidth(text + 1) > lineWidth)
			{
				int  extra = 0;
				long lineX;
				if (flags & LH_TEXT_RIGHT)
					lineX = startX + lineWidth - (x - SpaceWidth - startX);
				else if (flags & LH_TEXT_CENTRE)
					lineX = startX + (lineWidth - (x - SpaceWidth - startX)) / 2;
				else
				{
					if ((flags & LH_TEXT_JUSTIFY) && spaceCount)
						extra = (lineWidth - (x - SpaceWidth - startX)) / spaceCount;
					lineX = startX;
				}
				if (lineStart == text)
					DrawActualTextSprites(lineX, y, lineStart, text + 1, extra);
				else
					DrawActualTextSprites(lineX, y, lineStart, text, extra);
				lineStart = text + 1;
				x = startX;
				y += LineHeight;
				spaceCount = 0;
			}
			else
				spaceCount++;
			break;
		default:
			x += CharacterWidth(*text);
			if (x - textX > lineWidth && !(flags & LH_TEXT_NO_BREAK))
			{
				long lineX;
				if (flags & LH_TEXT_RIGHT)
					lineX = startX + lineWidth - (x - CharacterWidth(*text) - startX);
				else if (flags & LH_TEXT_CENTRE)
					lineX = startX + (lineWidth - (x - CharacterWidth(*text) - startX)) / 2;
				else
					lineX = startX;
				if (lineStart == text)
					++text;
				DrawActualTextSprites(lineX, y, lineStart, text, 0);
				lineStart = text;
				--text;
				x = startX;
				y += LineHeight;
				spaceCount = 0;
			}
			break;
		}
	}
	long lineX;
	if (flags & LH_TEXT_RIGHT)
		lineX = startX + lineWidth - (x - startX);
	else
	{
		lineX = startX;
		if (flags & LH_TEXT_CENTRE)
			lineX = startX + (lineWidth - (x - startX)) / 2;
	}
	DrawActualTextSprites(lineX, y, lineStart, text, 0);
	LHSystem::GetScreen().GraphicsWindow = savedGraphicsWindow;
	return 0;
}

int LHText::DrawSimple(long x, long y, char* text, LHColor* color, int mode)
{
	HDC       hdc;
	LH_RETURN result = LH_OK;
	uint8_t   r = 0;
	uint8_t   g = 0;
	uint8_t   b = 0;
	if (LHSystem::GetScreen().GetBackSurface()->GetDC(&hdc))
		result = LH_FAIL;
	if (result == LH_OK)
	{
		if (g_lhTextFontUninit)
		{
			g_lhTextFontUninit = false;
			g_lhTextLogFont.lfHeight =
				-MulDiv(FONT_POINT_SIZE, GetDeviceCaps(hdc, LOGPIXELSY), POINTS_PER_INCH_DIVISOR);
			g_lhTextLogFont.lfWidth = 0;
			g_lhTextLogFont.lfEscapement = 0;
			g_lhTextLogFont.lfOrientation = 0;
			g_lhTextLogFont.lfWeight = FW_THIN;
			g_lhTextLogFont.lfItalic = false;
			g_lhTextLogFont.lfUnderline = false;
			g_lhTextLogFont.lfStrikeOut = false;
			g_lhTextLogFont.lfCharSet = ANSI_CHARSET;
			g_lhTextLogFont.lfOutPrecision = OUT_DEFAULT_PRECIS;
			g_lhTextLogFont.lfClipPrecision = CLIP_DEFAULT_PRECIS;
			g_lhTextLogFont.lfQuality = DEFAULT_QUALITY;
			g_lhTextLogFont.lfPitchAndFamily = DEFAULT_PITCH | FF_DONTCARE;
			strcpy(g_lhTextLogFont.lfFaceName, FONT_FACE);
			g_lhTextFont = CreateFontIndirectA(&g_lhTextLogFont);
			if (g_lhTextFont)
				SelectObject(hdc, g_lhTextFont);
		}
		if (color)
		{
			r = color->GetR();
			g = color->GetG();
			b = color->GetB();
		}
		if (mode == 1)
			SetBkColor(hdc, RGB((uint8_t)(255 - r), (uint8_t)(255 - g), (uint8_t)(255 - b)));
		else
			SetBkMode(hdc, TRANSPARENT);
		SetTextColor(hdc, RGB(r, g, b));

		int      lineBreak = -1;
		bool32_t done = false;
		do
		{
			int i = lineBreak + 1;
			if (i == -1)
				i = 0;
			char* line = &text[i];
			while (text[i])
			{
				if (text[i] == LH_TEXT_CHAR_NEWLINE)
				{
					lineBreak = i;
					break;
				}
				++i;
			}
			if (!text[i])
				done = true;
			if (lineBreak != -1)
				text[lineBreak] = 0;
			TextOutA(hdc, x, y, line, strlen(line));
			if (lineBreak != -1)
				text[lineBreak] = LH_TEXT_CHAR_NEWLINE;
			y += LINE_PITCH;
		} while (!done);

		LHSystem::GetScreen().GetBackSurface()->ReleaseDC(hdc);
	}
	return result;
}
