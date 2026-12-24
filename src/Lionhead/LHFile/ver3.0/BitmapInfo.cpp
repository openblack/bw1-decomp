#include "BitmapInfo.h"

#include <stdlib.h>
#include <string.h>
#include <windows.h>

BitmapInfo::BitmapInfo()
{
	memset(FileName, 0, sizeof(FileName));
	Width = 0;
	Height = 0;
	BitCount = BITMAP_INFO_DEFAULT_BITS;
	RedMask = 0;
	GreenMask = 0;
	BlueMask = 0;
}

BitmapInfo::~BitmapInfo() {}

bool32_t BitmapInfo::WriteWord(LHOSFile* file, uint16_t value)
{
	uint32_t written;
	if (file->Write(&value, sizeof(value), &written) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	return written == sizeof(value);
}

bool32_t BitmapInfo::WriteLong(LHOSFile* file, unsigned long value)
{
	uint32_t written;
	if (file->Write(&value, sizeof(value), &written) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	return written == sizeof(value);
}

bool32_t BitmapInfo::WriteHeader(LHOSFile* file)
{
	if (!WriteWord(file, BITMAP_INFO_FILE_TYPE))
	{
		return false;
	}
	if (!WriteLong(file, 0))
	{
		return false;
	}
	if (!WriteWord(file, 0))
	{
		return false;
	}
	if (!WriteWord(file, 0))
	{
		return false;
	}
	if (!WriteLong(file, sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER)))
	{
		return false;
	}
	return true;
}

uint8_t BitmapInfo::Shift(unsigned long value, long shift)
{
	if (shift > 0)
	{
		return value >> shift;
	}
	return value << abs(shift);
}

bool32_t BitmapInfo::WriteBitmap(void* data)
{
	LHOSFile file;
	uint8_t* buffer = new uint8_t[Width * Height * BITMAP_INFO_BYTES_PER_PIXEL];
	int      redShift = 0;
	int      greenShift = 0;
	int      blueShift = 0;
	uint16_t red = RedMask;
	uint16_t green = GreenMask;
	uint16_t blue = BlueMask;
	uint32_t index = 0;
	uint32_t x = 0;
	uint32_t y = 0;
	uint32_t written;

	if (file.Open(FileName, LH_FILE_NEW) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	if (!WriteHeader(&file))
	{
		return false;
	}
	if (!WriteLong(&file, sizeof(BITMAPINFOHEADER)))
	{
		return false;
	}
	if (!WriteLong(&file, Width))
	{
		return false;
	}
	if (!WriteLong(&file, Height))
	{
		return false;
	}
	if (!WriteWord(&file, BITMAP_INFO_PLANES))
	{
		return false;
	}
	if (!WriteWord(&file, BitCount))
	{
		return false;
	}
	if (!WriteLong(&file, BI_RGB))
	{
		return false;
	}
	if (!WriteLong(&file, 0))
	{
		return false;
	}
	if (!WriteLong(&file, 0))
	{
		return false;
	}
	if (!WriteLong(&file, 0))
	{
		return false;
	}
	if (!WriteLong(&file, 1 << BitCount))
	{
		return false;
	}
	if (!WriteLong(&file, 0))
	{
		return false;
	}

	while (!(red & 1))
	{
		red >>= 1;
		redShift++;
	}
	while (!(green & 1))
	{
		green >>= 1;
		greenShift++;
	}
	while (!(blue & 1))
	{
		blue >>= 1;
		blueShift++;
	}
	if (GreenMask == BITMAP_INFO_GREEN_MASK_555)
	{
		greenShift -= BITMAP_INFO_SCALE_5_BITS;
	}
	else
	{
		greenShift -= BITMAP_INFO_SCALE_6_BITS;
	}
	redShift -= BITMAP_INFO_SCALE_5_BITS;
	blueShift -= BITMAP_INFO_SCALE_5_BITS;

	for (uint32_t i = 0; i < Width * Height * BITMAP_INFO_BYTES_PER_PIXEL; i += BITMAP_INFO_BYTES_PER_PIXEL)
	{
		uint16_t pixel = ((uint16_t*)data)[index++];
		if (++x >= Width)
		{
			y++;
			x = 0;
			index = y * Pitch;
		}
		uint8_t r = Shift(pixel & RedMask, redShift);
		uint8_t g = Shift(pixel & GreenMask, greenShift);
		uint8_t b = Shift(pixel & BlueMask, blueShift);
		buffer[i] = b;
		buffer[i + 1] = g;
		buffer[i + 2] = r;
	}

	for (uint32_t row = 0; row < Height; row++)
	{
		file.Write(buffer + (Height - row) * Width * BITMAP_INFO_BYTES_PER_PIXEL, Width * BITMAP_INFO_BYTES_PER_PIXEL,
		           &written);
		uint32_t padding = (Width * BITMAP_INFO_BYTES_PER_PIXEL) % BITMAP_INFO_ROW_ALIGNMENT;
		if (padding != 0)
		{
			file.Write(NULL, (Width * BITMAP_INFO_BYTES_PER_PIXEL) % BITMAP_INFO_ROW_ALIGNMENT, &written);
		}
	}

	delete[] buffer;
	file.Close();
	return true;
}
