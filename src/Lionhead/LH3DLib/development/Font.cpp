#include <Lionhead/LH3DLib/development/Font.h>

#include <stdio.h>   /* For fopen, fread, fwrite, fclose */
#include <string.h>  /* For strlen */
#include <windows.h> /* For HINSTANCE */

#include <LHALL/Released/Headers/LHReleasedOSFile.h> /* For LHReleasedOSFile */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>          /* For LHSys */

#include "LH3DTech.h"  /* For LH3DTech */
#include "LH3DVideo.h" /* For LH3DVideo */

#define FONT_PALETTE_SIZE   256
#define FONT_CURSOR_PERIOD  1000
#define FONT_CURSOR_ON_TIME 500

// BW1W120 008446d0 BW1M119 inlined
void SetPalette(LH3DVideo::Col* colour, LH3DVideo::Col* background);
// BW1W120 00844a80 BW1M119 inlined
int ReadInt(FILE* file);
// BW1W120 00844aa0 BW1M119 inlined
void WriteInt(FILE* file, int value);

static char* g_font_names[FONT_SIZE_LAST] = {
	"DATA\\SmlFont.fff", //
	"DATA\\MedFont.fff", //
	"DATA\\LrgFont.fff", //
};

static uint32_t g_last_background = 0;
static uint32_t g_last_colour = 0;
static uint16_t g_palette[FONT_PALETTE_SIZE] = {0};
Font            Fonts[FONT_SIZE_LAST] = {0};
// BW1W120 00ef74e8 BW1M119 011f6384 (LHCombined Release)
static int cursor_flash = 0;

bool32_t LoadFonts()
{
	for (int i = 0; i < FONT_SIZE_LAST; i++)
	{
		Fonts[i].LoadAlexData(g_font_names[i]);
	}
	return true;
}

void FreeFonts()
{
	for (int i = 0; i < FONT_SIZE_LAST; i++)
	{
		Fonts[i].Free();
	}
}

void Font::Free()
{
	if (Data)
	{
		delete[] Data;
	}
}

void Font::Central(char* text, int y, LH3DVideo::Col* colour, LH3DVideo::Col* background)
{
	int x = (LH3DVideo::screen_width - Length(text)) >> 1;
	Mess(text, x, y, colour, background, FONT_NO_CURSOR);
}

void SetPalette(LH3DVideo::Col* colour, LH3DVideo::Col* background)
{
	uint32_t colourKey = (colour->b << 16) + (colour->g << 8) + colour->r;
	uint32_t backgroundKey = (background->b << 16) + (background->g << 8) + background->r;
	if (colourKey != g_last_colour || backgroundKey != g_last_background)
	{
		g_last_background = backgroundKey;
		g_last_colour = colourKey;
		for (int i = 0; i < FONT_PALETTE_SIZE; i++)
		{
			int r = (colour->r * i + background->r * (FONT_PALETTE_SIZE - i)) >> 8;
			int g = (colour->g * i + background->g * (FONT_PALETTE_SIZE - i)) >> 8;
			int b = (colour->b * i + background->b * (FONT_PALETTE_SIZE - i)) >> 8;
			g_palette[i] = LH3DVideo::RGB16(r, g, b);
		}
	}
}

void Font::Mess(char* text, int x, int y, LH3DVideo::Col* colour, LH3DVideo::Col* background, int cursor)
{
	int length = strlen(text);
	SetPalette(colour, background);
	if (cursor >= 0)
	{
		cursor_flash += LH3DTech::g_delta_time;
		if (cursor_flash > FONT_CURSOR_PERIOD)
		{
			cursor_flash -= FONT_CURSOR_PERIOD;
		}
		if (cursor_flash > FONT_CURSOR_ON_TIME)
		{
			cursor = FONT_NO_CURSOR;
		}
	}

	int      pitch = LHSys.screen.backPixelPitch * (int)sizeof(uint16_t);
	uint8_t* line = (uint8_t*)LHSys.screen.backAddress + pitch * y;
	int      i;
	for (i = 0; i < length; i++)
	{
		char ch = text[i];
		int  c = ch - FONT_FIRST_CHAR;
		if (c >= 0 && c < FONT_NUM_CHARS)
		{
			uint16_t* dest = (uint16_t*)line + x;
			uint8_t*  src = CharData[c];
			int       skip = pitch / (int)sizeof(uint16_t) - CharWidth[c];
			if (i == cursor)
			{
				long cursorColour = g_palette[FONT_PALETTE_SIZE - 1];
				for (int j = 0; j < Height; j++)
				{
					LH3DVideo::Dot(x - 1, y + j, cursorColour);
				}
			}
			if (CharWidth[c] != 0)
			{
				for (int row = 0; row < Height; row++)
				{
					int n = CharWidth[c];
					if ((uint32_t)dest & sizeof(uint16_t))
					{
						*dest++ = g_palette[*src++];
						n--;
					}
					int odd = n & 1;
					for (n >>= 1; n != 0; n--)
					{
						*(uint32_t*)dest = (g_palette[src[1]] << 16) + g_palette[src[0]];
						dest += 2;
						src += 2;
					}
					if (odd)
					{
						*dest++ = g_palette[*src++];
					}
					dest += skip;
				}
			}
			x += CharWidth[c] + 1;
		}
		else if (ch == '\t')
		{
			x += CharWidth[FONT_TAB_CHAR - FONT_FIRST_CHAR] * FONT_TAB_WIDTH;
		}
	}

	if (i == cursor)
	{
		long cursorColour = LH3DVideo::RGB16(colour->r, colour->g, colour->b);
		for (int j = 0; j < Height; j++)
		{
			LH3DVideo::Dot(x, y + j, cursorColour);
		}
	}
}

int Font::Length(char* text)
{
	int n = strlen(text);
	int length = 0;
	for (int i = 0; i < n; i++)
	{
		char ch = text[i];
		int  c = ch - FONT_FIRST_CHAR;
		if (c >= 0 && c < FONT_NUM_CHARS)
		{
			length += CharWidth[c] + 1;
		}
		else if (ch == '\t')
		{
			length += CharWidth[FONT_TAB_CHAR - FONT_FIRST_CHAR] * FONT_TAB_WIDTH;
		}
	}
	return length;
}

int ReadInt(FILE* file)
{
	int value;
	fread(&value, 1, sizeof(value), file);
	return value;
}

void WriteInt(FILE* file, int value)
{
	fwrite(&value, 1, sizeof(value), file);
}

void Font::SaveAlexData(char* name)
{
	FILE* file = fopen(name, "wb");
	WriteInt(file, Width);
	WriteInt(file, Height);
	for (int i = 0; i < FONT_NUM_CHARS; i++)
	{
		WriteInt(file, CharX[i]);
		WriteInt(file, CharWidth[i]);
	}
	fwrite(Data, Width, Height, file);
	fclose(file);
}

void Font::LoadAlexData(char* name)
{
	LHReleasedOSFile file;
	file.Open(name, LH_FILE_READ_ONLY);
	file.Read(&Width, sizeof(Width), NULL);
	file.Read(&Height, sizeof(Height), NULL);
	Data = new uint8_t[Width * Height];
	uint8_t* data = Data;
	for (int i = 0; i < FONT_NUM_CHARS; i++)
	{
		file.Read(&CharX[i], sizeof(CharX[i]), NULL);
		file.Read(&CharWidth[i], sizeof(CharWidth[i]), NULL);
		CharData[i] = data;
		data += CharWidth[i] * Height;
	}
	file.Read(Data, Width * Height, NULL);
	file.Close();
}
