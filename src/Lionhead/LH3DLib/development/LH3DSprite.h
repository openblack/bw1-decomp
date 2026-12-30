#ifndef BW1_DECOMP_LH3D_SPRITE_INCLUDED_H
#define BW1_DECOMP_LH3D_SPRITE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For int32_t, uint16_t, uint32_t, uint8_t */

#include "LH3DColor.h" /* For struct LH3DColor */
#include "LHPoint.h"   /* For struct LHPoint, bool32_t */

struct LH3DMaterial;
struct LHMatrix;

#define LH3D_SPRITE_DEFAULT_FRAMES_PER_ROW 8

#define LH3D_SPRITE_FRAME_MASK 0x3f

#define LH3D_SPRITE_CORNER_COUNT 4

struct LH3DSprite
{
	LHPoint   pos;
	float     Size;
	float     Aspect;
	float     angle;
	float     OffsetX;
	float     OffsetY;
	LH3DColor colour;
	LH3DColor specular;
	// A Horizontal sprite lies flat in the x/z plane instead of facing the camera; a UseMaterial one sets its own
	// material before it is drawn.
	union {
		uint32_t Flags;
		struct
		{
			uint32_t Frame : 6;
			uint32_t Horizontal : 1;
			uint32_t UseMaterial : 1;
			uint32_t Unused : 24;
		};
	};
	LH3DMaterial* material;
	uint8_t       FramesPerRow;
	uint8_t       field_0x31;
	uint8_t       field_0x32;
	uint8_t       field_0x33;

	// BW1W120 008404a0 BW1M119 010b4f00 (LHCombined Release)
	static LH3DSprite* __fastcall Create(long count, bool32_t use_material);

	// BW1W120 inlined BW1M119 01577070
	void SetMaterial(LH3DMaterial* new_material) { material = new_material; }
	// BW1W120 inlined BW1M119 010d77f0 (LHCombined Release)
	void SetRotation(float rotation) { angle = rotation; }
	// BW1W120 inlined BW1M119 0112c210 (LHCombined Release)
	void SetShapeOnly(float size, float aspect)
	{
		Size = size;
		Aspect = aspect;
	}
	// BW1W120 inlined BW1M119 inlined
	void SetSizeOnly(float size) { Size = size; }
	// BW1W120 inlined BW1M119 0111b7a0
	void SetHorizontal() { Horizontal = true; }
	// BW1W120 inlined BW1M119 01142940
	unsigned long GetAlphaColor() { return colour.GetColor(); }
#ifdef VERSION_BW1WCI
	// BW1WCI inlined BW1MCI119 0162bb80
	void SetNumPerRow(uint8_t num_per_row) { FramesPerRow = num_per_row; }
	// BW1WCI inlined BW1MCI119 0162b9a0
	void SetAlphaColor(unsigned long color) { colour = LH3DColor(color); }
#endif
	// BW1W120 inlined BW1M119 inlined
	void SetFrame(uint32_t frame) { Frame = frame; }
	// BW1W120 inlined BW1M119 inlined
	// BW1WCI inlined BW1MCI119 0162bb20
	void SetOffset(unsigned long offset)
	{
		offset &= LH3D_SPRITE_FRAME_MASK;
		Flags &= ~LH3D_SPRITE_FRAME_MASK;
		Flags |= offset;
	}
	// BW1W120 inlined BW1M119 inlined
	void SetSize(float size)
	{
		if (size < 0.0001f)
		{
			size = 0.0001f;
		}
		OffsetX *= size / Size;
		OffsetY *= size / Size;
		Size = size;
	}
	// BW1W120 inlined BW1M119 inlined
	void SetShape(float size, float aspect)
	{
		if (size < 0.0001f)
		{
			size = 0.0001f;
		}
		OffsetX *= size / Size;
		OffsetY *= (size * aspect) / (Size * Aspect);
		Size = size;
		Aspect = aspect;
	}
	// BW1W120 008404f0 BW1M119 0100c840 (LHCombined Release)
	void SetToZero();
	// BW1W120 00840520 BW1M119 010b4e50 (LHCombined Release)
	void Release();
	// BW1W120 00840530 BW1M119 0102a970 (LHCombined Release)
	void Draw();
	// BW1W120 00840c70 BW1M119 0101bec0 (LHCombined Release)
	void AddDrawing();
	// BW1W120 00840cc0 BW1M119 010b44d0 (LHCombined Release)
	void DrawSpecial1(LHMatrix* matrix);
};

// Texture coordinates of the four corners of a frame, in units of a 1/8 frame grid.
// BW1W120 00c390cc BW1M119 011d14ac (LHCombined Release)
extern float utex[LH3D_SPRITE_CORNER_COUNT];
// BW1W120 00c390dc BW1M119 011d14bc (LHCombined Release)
extern float vtex[LH3D_SPRITE_CORNER_COUNT];

#endif /* BW1_DECOMP_LH3D_SPRITE_INCLUDED_H */
