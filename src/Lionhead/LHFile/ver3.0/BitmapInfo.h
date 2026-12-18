#ifndef BW1_DECOMP_BITMAP_INFO_INCLUDED_H
#define BW1_DECOMP_BITMAP_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t, uint16_t, uint32_t */

#include <re_common.h> /* For bool32_t */
#include <windows.h>   /* For MAX_PATH */

#include "LHOSFile.h" /* For class LHOSFile */

#define BITMAP_INFO_FILE_TYPE       0x4d42
#define BITMAP_INFO_DEFAULT_BITS    24
#define BITMAP_INFO_BYTES_PER_PIXEL 3
#define BITMAP_INFO_GREEN_MASK_555  0x3e0
#define BITMAP_INFO_ROW_ALIGNMENT   4
#define BITMAP_INFO_SCALE_5_BITS    3
#define BITMAP_INFO_SCALE_6_BITS    2
#define BITMAP_INFO_PLANES          1

class BitmapInfo
{
public:
	char     FileName[MAX_PATH]; /* 0x0 */
	uint32_t Width;              /* 0x104 */
	uint32_t Height;             /* 0x108 */
	uint16_t BitCount;           /* 0x10c */
	uint32_t Pitch;              /* 0x110 */
	uint16_t RedMask;            /* 0x114 */
	uint16_t GreenMask;          /* 0x116 */
	uint16_t BlueMask;           /* 0x118 */
	uint16_t field_0x11a;        /* 0x11a */

	// BW1W120 008a5440 BW1M119 0116d8f0 (LHCombined Release)
	BitmapInfo();
	// BW1W120 008a5480 BW1M119 0116d880 (LHCombined Release)
	~BitmapInfo();
	// BW1W120 008a5490 BW1M119 0116d7f0 (LHCombined Release)
	bool32_t WriteWord(LHOSFile* file, uint16_t value);
	// BW1W120 008a54c0 BW1M119 0116d760 (LHCombined Release)
	bool32_t WriteLong(LHOSFile* file, unsigned long value);
	// BW1W120 008a54f0 BW1M119 0116d560 (LHCombined Release)
	bool32_t WriteHeader(LHOSFile* file);
	// BW1W120 008a5560 BW1M119 0116d4e0 (LHCombined Release)
	uint8_t Shift(unsigned long value, long shift);
	// BW1W120 008a5590 BW1M119 0116ce40 (LHCombined Release)
	bool32_t WriteBitmap(void* data);
};
static_assert(sizeof(BitmapInfo) == 0x11c, "Data type is of wrong size");

#endif /* BW1_DECOMP_BITMAP_INFO_INCLUDED_H */
