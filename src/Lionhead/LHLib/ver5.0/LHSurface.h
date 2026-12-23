#ifndef BW1_DECOMP_LH_SURFACE_INCLUDED_H
#define BW1_DECOMP_LH_SURFACE_INCLUDED_H

#include <assert.h>
#include <stdint.h>

#include <ddraw.h>

#include <Lionhead/LH3DLib/development/LHColor.h>

#include <Lionhead/LHLib/ver5.0/LHReturn.h> /* For enum LH_RETURN */

#include "LHScreen.h"

struct LHRegion;
struct LHCoord;
class LHSpriteFrame;
struct LHSprite;

enum LH_SURFACE_IMAGE_TYPE
{
	LH_SURFACE_IMAGE_TYPE_SPRITE_FRAME = 0x0,
	LH_SURFACE_IMAGE_TYPE_SPRITE = 0x1,
	_LH_SURFACE_IMAGE_TYPE_COUNT = 0x2
};

enum LH_COPY_DIRECTION
{
	LH_COPY_DIRECTION_OUT = 0x0,
	LH_COPY_DIRECTION_IN = 0x1,
	_LH_COPY_DIRECTION_COUNT = 0x2
};

struct LHSurface
{
	IDirectDrawSurface7*  Surface;             /* 0x00 */
	LHColor               TransparentColor;    /* 0x04 */
	int                   HasTransparentColor; /* 0x08 */
	int                   PixelPitch;          /* 0x0c */
	int                   Pitch;               /* 0x10 */
	uint16_t              Width;               /* 0x14 */
	uint16_t              Height;              /* 0x16 */
	void*                 LockedAddress;       /* 0x18 */
	void*                 Image;               /* 0x1c */
	LH_SURFACE_IMAGE_TYPE ImageType;           /* 0x20 */
	uint32_t              SpriteFlags;         /* 0x24 */
	LHSurface*            Next;                /* 0x28 */
	int                   Valid;               /* 0x2c */

	// BW1W120 00e90670
	static DDBLTFX BltFx;
	// BW1W120 00e906d4 BW1M119 01380f90 (LHCombined Release)
	static uint16_t Count;
	// BW1W120 00e906d8 BW1M119 01380f94 (LHCombined Release)
	static LHSurface* Head;

	// Inliner IL size: 31
	// BW1W120 inlined
	static void* operator new(size_t size, const char* file_name, uint32_t line);
	// Inliner IL size: 29
	// BW1W120 inlined
	static void operator delete(void* surface);
	// BW1W120 007e5320
	static void operator delete(void* surface, const char* file_name, uint32_t line);

	// Inliner IL size: 77
	// BW1W120 inlined BW1M119 inlined
	LHSurface(uint16_t width, uint16_t height)
		: HasTransparentColor(0), Width(width), Height(height), Image(NULL), SpriteFlags(0), Next(NULL)
	{
	}
	// BW1W120 007e6290 BW1M119 0115d950 (LHCombined Release)
	LHSurface(LHSprite* sprite, unsigned long flags);
	// BW1W120 007e62d0 BW1M119 0115d840 (LHCombined Release)
	LHSurface(LHSpriteFrame* frame, unsigned long flags);

	// BW1W120 inlined BW1M119 01145f20 (LHCombined Release)
	uint16_t GetWidth() { return Width; }
	// BW1W120 inlined BW1M119 01145f60 (LHCombined Release)
	uint16_t GetHeight() { return Height; }
	// BW1W120 inlined BW1M119 011459b0 (LHCombined Release)
	void* GetAddress() { return LockedAddress; }
	// BW1W120 inlined BW1M119 011459f0 (LHCombined Release)
	int GetPixelPitch() { return PixelPitch; }

	// BW1W120 007e6330 BW1M119 0115d790 (LHCombined Release)
	LH_RETURN Initialise();
	// BW1W120 007e6350 BW1M119 0115d6d0 (LHCombined Release)
	LH_RETURN InitialiseSurface();
	// BW1W120 007e63b0 BW1M119 0115d5c0 (LHCombined Release)
	LH_RETURN Reset();
	// BW1W120 007e6450 BW1M119 0115d500 (LHCombined Release)
	LH_RETURN Lock();
	// BW1W120 007e64a0 BW1M119 0115d490 (LHCombined Release)
	LH_RETURN Unlock();
	// BW1W120 007e64c0 BW1M119 0115d3f0 (LHCombined Release)
	LH_RETURN Clear();
	// BW1W120 007e6500 BW1M119 0115d370 (LHCombined Release)
	LH_RETURN SetTransparentColor(LHColor* color);
	// BW1W120 007e6530 BW1M119 0115d290 (LHCombined Release)
	LH_RETURN SetTransparentColorSurface();
	// BW1W120 007e6590 BW1M119 0115d010 (LHCombined Release)
	LH_RETURN CopyImageIn();
	// BW1W120 007e66e0 BW1M119 0115cfa0 (LHCombined Release)
	LH_RETURN SetSpriteFlags(unsigned long flags);
	// BW1W120 007e6700 BW1M119 0115cf30 (LHCombined Release)
	LH_RETURN SetImage(void* image, LH_SURFACE_IMAGE_TYPE image_type);
	// BW1W120 007e6720 BW1M119 0115ce40 (LHCombined Release)
	LH_RETURN GetScreenSurface(LHRegion* rect, LHCoord* coord, LH_SCREEN_BUFFER screen_buffer);
	// BW1W120 007e67c0 BW1M119 0115cd60 (LHCombined Release)
	~LHSurface();
	// BW1W120 007e67e0 BW1M119 0115cb60 (LHCombined Release)
	LH_RETURN CopySurface(LHRegion* region, LHCoord* coord, IDirectDrawSurface7* dest, LH_COPY_DIRECTION direction,
	                      int use_color_key);
	// BW1W120 007dc8b0 BW1M119 01145740 (LHCombined Release)
	LH_RETURN Blit(LHRegion* region, LHRegion* position, LH_SCREEN_BUFFER buffer);
	// BW1W120 007e52b0 BW1M119 01144fe0 (LHCombined Release)
	LH_RETURN Blit(LHRegion* region, LHCoord* position, LH_SCREEN_BUFFER buffer);
	// BW1W120 007e68e0 BW1M119 0115caf0 (LHCombined Release)
	void Add();
	// BW1W120 007e6920 BW1M119 0115ca70 (LHCombined Release)
	void Remove();

	// BW1W120 007e6960 BW1M119 0115c9b0 (LHCombined Release)
	static LH_RETURN RestoreAll(int recreate);
	// BW1W120 007e69b0 BW1M119 0115c950 (LHCombined Release)
	static void InvalidateAll();
};

#endif /* BW1_DECOMP_LH_SURFACE_INCLUDED_H */
