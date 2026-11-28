#ifndef BW1_DECOMP_LH_DRAW_INCLUDED_H
#define BW1_DECOMP_LH_DRAW_INCLUDED_H

#include <stdint.h>

#include <Lionhead/LHLib/ver5.0/LHReturn.h> /* For enum LH_RETURN */

struct LHColor;
struct LHRegion;
struct LHSprite;

enum LH_BOX_EDGE
{
	LH_BOX_EDGE_TOP,
	LH_BOX_EDGE_RIGHT,
	LH_BOX_EDGE_BOTTOM,
	LH_BOX_EDGE_LEFT,
	LH_BOX_EDGE_LAST
};

enum LH_DRAW_STYLE
{
	LH_DRAW_STYLE_SOLID = 0x1,
	LH_DRAW_STYLE_BLEND = 0x2,
	LH_DRAW_STYLE_ADD = 0x4,
	LH_DRAW_STYLE_SUBTRACT = 0x8,
	LH_DRAW_STYLE_FILL = 0x10,
	LH_DRAW_STYLE_NO_FILL = 0x100,
	LH_DRAW_STYLE_BLEND_FILL = 0x200,
	LH_DRAW_STYLE_SUNKEN = 0x400,
	LH_DRAW_STYLE_TINT_ADD = 0x800,
	LH_DRAW_STYLE_TINT_SUBTRACT = 0x1000,
	LH_DRAW_STYLE_ALPHA = 0x4000
};

#define LH_DRAW_EFFECT_MASK                                                                                            \
	(LH_DRAW_STYLE_BLEND | LH_DRAW_STYLE_ADD | LH_DRAW_STYLE_SUBTRACT | LH_DRAW_STYLE_TINT_ADD |                       \
	 LH_DRAW_STYLE_TINT_SUBTRACT | LH_DRAW_STYLE_ALPHA)

#define LH_SPRITE_ALPHA_ONE 0x8000

#define LH_SPRITE_SCALE_ONE           0x1000
#define LH_SPRITE_SCALE_FRACTION_MASK (LH_SPRITE_SCALE_ONE - 1)

enum LH_SPRITE_DRAW
{
	LH_SPRITE_DRAW_FLIP_X = 0x20,
	LH_SPRITE_DRAW_FLIP_Y = 0x40,
	LH_SPRITE_DRAW_FROM_BOTTOM = 0x2000
};

class LHPixel16
{
public:
	uint16_t value;

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	LHPixel16() {}
	// BW1W120 0057ba90 BW1M119 0114b2f0 (LHCombined Release)
	LHPixel16(LHColor color);

	// BW1W120 00449650 BW1M119 0114d640 (LHCombined Release)
	void Set(LHColor color);
	// BW1W120 inlined BW1M119 01133f90 (LHCombined Release)
	void Set(LHColor* color);
	// BW1W120 00521a90
	void Set(uint8_t red, uint8_t green, uint8_t blue);
	// BW1W120 inlined BW1M119 01132d20 (LHCombined Release)
	uint8_t GetR();
	// BW1W120 inlined BW1M119 01132d70 (LHCombined Release)
	uint8_t GetG();
	// BW1W120 inlined BW1M119 01132dc0 (LHCombined Release)
	uint8_t GetB();
	// BW1W120 inlined BW1M119 0113fbb0 (LHCombined Release)
	uint32_t GetRShifted();
	// BW1W120 inlined BW1M119 0113fb20 (LHCombined Release)
	uint32_t GetGShifted();
	// BW1W120 inlined BW1M119 0113fc40 (LHCombined Release)
	uint32_t GetBShifted();
	// BW1W120 007ea470 BW1M119 01148560 (LHCombined Release)
	int FadeColor(long amount);
	// BW1W120 inlined BW1M119 inlined
	bool operator==(LHPixel16 color) const { return color.value == value; }
	// BW1W120 inlined BW1M119 0114af70 (LHCombined Release)
	void Fade(LHPixel16 color);
	// BW1W120 inlined BW1M119 0114b100 (LHCombined Release)
	void Brighten(LHPixel16 color);
	// BW1W120 inlined BW1M119 0114b290 (LHCombined Release)
	void Glass(LHPixel16 color);
};

class LHDraw
{
public:
	uint32_t drawAddress;
	int      pixelPitch;

	// BW1W120 007deef0 BW1M119 01141af0 (LHCombined Release)
	LH_RETURN HVLine16(long x0, long y0, long x1, long y1, LHPixel16 color);
	// BW1W120 007defa0 BW1M119 01141960 (LHCombined Release)
	LH_RETURN HVLine24(long x0, long y0, long x1, long y1, LHColor color);
	// BW1W120 007df060 BW1M119 01141250 (LHCombined Release)
	LH_RETURN HVLine16(long x0, long y0, long x1, long y1, LHPixel16 color, unsigned long mode);
	// BW1W120 007df430 BW1M119 01140900 (LHCombined Release)
	LH_RETURN HVLine24(long x0, long y0, long x1, long y1, LHColor color, unsigned long mode);
	// BW1W120 inlined BW1M119 inlined
	LH_RETURN HVLine(long x0, long y0, long x1, long y1, const LHColor& color, unsigned long mode);

	// BW1W120 007dfe70 BW1M119 0113f130 (LHCombined Release)
	LH_RETURN Line16(long x0, long y0, long x1, long y1, LHPixel16 color, unsigned long mode, LHPixel16* drawBuffer,
	                 unsigned long pixelPitch);
	// BW1W120 007df870 BW1M119 0113fcd0 (LHCombined Release)
	LH_RETURN Line24(long x0, long y0, long x1, long y1, LHColor color, unsigned long mode, LHColor* drawBuffer,
	                 unsigned long pixelPitch);

	// BW1W120 inlined BW1M119 inlined
	LH_RETURN Line(long x0, long y0, long x1, long y1, LHColor color, unsigned long mode, uint32_t drawBuffer,
	               unsigned long pixelPitch);

	// BW1W120 0057af50 BW1M119 null
	LH_RETURN Box(long left, long top, long right, long bottom, LHColor color);
	// BW1W120 0057b010 BW1M119 null
	LH_RETURN Box(long left, long top, long right, long bottom, LHColor color, unsigned long style);
	// BW1W120 inlined BW1M119 inlined
	LH_RETURN Box(const LHRegion& region, LHColor color);
	// BW1W120 inlined BW1M119 inlined
	LH_RETURN Box(const LHRegion& region, LHColor color, unsigned long style);
	// BW1W120 007e2810 BW1M119 011335e0 (LHCombined Release)
	LH_RETURN Box16(long left, long top, long right, long bottom, LHPixel16 color);
	// BW1W120 007e2880 BW1M119 01133510 (LHCombined Release)
	LH_RETURN Box24(long left, long top, long right, long bottom, LHColor color);
	// BW1W120 007e2910 BW1M119 01133190 (LHCombined Release)
	LH_RETURN Box16(long left, long top, long right, long bottom, LHPixel16 color, unsigned long style);
	// BW1W120 007e2b40 BW1M119 01132e10 (LHCombined Release)
	LH_RETURN Box24(long left, long top, long right, long bottom, LHColor color, unsigned long style);
	// BW1W120 007e2df0 BW1M119 01131f90 (LHCombined Release)
	LH_RETURN EmbossedBox16(long left, long top, long right, long bottom, LHPixel16 fillColor, LHPixel16 edgeColor,
	                        uint8_t lightDir, uint8_t bevelWidth, unsigned long style);
	// BW1W120 007e3630 BW1M119 01131200 (LHCombined Release)
	LH_RETURN EmbossedBox24(long left, long top, long right, long bottom, LHColor fillColor, LHColor edgeColor,
	                        uint8_t lightDir, uint8_t bevelWidth, unsigned long style);

	// BW1W120 inlined BW1M119 inlined
	LH_RETURN Pixel(unsigned long x, unsigned long y, LHColor color, unsigned long mode);
	// BW1W120 007ea0b0 BW1M119 01148bb0 (LHCombined Release)
	LH_RETURN Pixel16(unsigned long x, unsigned long y, LHPixel16 color, unsigned long mode);
	// BW1W120 007ea240 BW1M119 01148770 (LHCombined Release)
	LH_RETURN Pixel24(unsigned long x, unsigned long y, LHColor color, unsigned long mode);

	// BW1W120 007ea570 BW1M119 01133930 (LHCombined Release)
	LH_RETURN Circle16(long centerX, long centerY, unsigned long radius, LHPixel16 color, unsigned long mode);
	// BW1W120 007ea810 BW1M119 011336b0 (LHCombined Release)
	LH_RETURN Circle24(long centerX, long centerY, unsigned long radius, LHColor color, unsigned long mode);

	// BW1W120 inlined BW1M119 inlined
	int Sprite(long x, long y, LHSprite* sprite);
	// BW1W120 007eab90 BW1M119 01159b60 (LHCombined Release)
	int Sprite16(long x, long y, LHSprite* sprite);
	// BW1W120 007eac00 BW1M119 01159a10 (LHCombined Release)
	int Sprite24(long x, long y, LHSprite* sprite);
	// BW1W120 007eacb0 BW1M119 01159850 (LHCombined Release)
	int Sprite24To16(long x, long y, LHSprite* sprite);

	// BW1W120 inlined BW1M119 inlined
	LH_RETURN Sprite(long x, long y, LHSprite* sprite, unsigned long flags, uint32_t drawBuffer,
	                 unsigned long pixelPitch);
	// BW1W120 inlined BW1M119 inlined
	LH_RETURN Sprite24Col(long x, long y, LHSprite* sprite, unsigned long flags, uint32_t drawBuffer,
	                      unsigned long pixelPitch);
	// BW1W120 007eadb0 BW1M119 011590a0 (LHCombined Release)
	LH_RETURN Sprite24(long x, long y, LHSprite* sprite, unsigned long flags, LHColor* drawBuffer,
	                   unsigned long pixelPitch);
	// BW1W120 007eb250 BW1M119 01158a20 (LHCombined Release)
	LH_RETURN Sprite24To16(long x, long y, LHSprite* sprite, unsigned long flags, LHPixel16* drawBuffer,
	                       unsigned long pixelPitch);
	// BW1W120 007eb870 BW1M119 011582c0 (LHCombined Release)
	LH_RETURN Sprite16(long x, long y, LHSprite* sprite, unsigned long flags, unsigned short alpha,
	                   LHPixel16* drawBuffer, unsigned long pixelPitch);

	// BW1W120 007ebde0 BW1M119 01157c40 (LHCombined Release)
	LH_RETURN HeightSprite16(long x, long y, LHSprite* sprite, unsigned long height, unsigned long flags);
	// BW1W120 007ec210 BW1M119 01157470 (LHCombined Release)
	LH_RETURN HeightSprite24(long x, long y, LHSprite* sprite, unsigned long height, unsigned long flags);
	// BW1W120 007ec6b0 BW1M119 01156e40 (LHCombined Release)
	LH_RETURN HeightSprite24To16(long x, long y, LHSprite* sprite, unsigned long height, unsigned long flags);

	// BW1W120 007ecc90 BW1M119 01156790 (LHCombined Release)
	LH_RETURN RegionSprite16(long x, long y, LHSprite* sprite, LHRegion* region, unsigned long flags);
	// BW1W120 007ed0e0 BW1M119 01155f90 (LHCombined Release)
	LH_RETURN RegionSprite24(long x, long y, LHSprite* sprite, LHRegion* region, unsigned long flags);
	// BW1W120 007ed580 BW1M119 01155930 (LHCombined Release)
	LH_RETURN RegionSprite24To16(long x, long y, LHSprite* sprite, LHRegion* region, unsigned long flags);

	// BW1W120 inlined BW1M119 inlined
	LH_RETURN OneColorSprite(long x, long y, LHSprite* sprite, LHColor color, unsigned long flags);
	// BW1W120 007edb90 BW1M119 011551c0 (LHCombined Release)
	LH_RETURN OneColorSprite16(long x, long y, LHSprite* sprite, LHPixel16 color, unsigned long flags);
	// BW1W120 007ee050 BW1M119 011548a0 (LHCombined Release)
	LH_RETURN OneColorSprite24(long x, long y, LHSprite* sprite, LHColor color, unsigned long flags);

	// BW1W120 007f1990 BW1M119 0114bc00 (LHCombined Release)
	LH_RETURN ScaledSprite16(long x, long y, unsigned long destWidth, unsigned long destHeight, LHSprite* sprite,
	                         unsigned long flags);
	// BW1W120 007f1e70 BW1M119 0114b400 (LHCombined Release)
	LH_RETURN ScaledSprite24(long x, long y, unsigned long destWidth, unsigned long destHeight, LHSprite* sprite,
	                         unsigned long flags);
	// BW1W120 007f23b0 BW1M119 0114a910 (LHCombined Release)
	LH_RETURN ScaledSprite24To16(long x, long y, unsigned long destWidth, unsigned long destHeight, LHSprite* sprite,
	                             unsigned long flags);
	// BW1W120 inlined BW1M119 inlined
	LH_RETURN ScaledSpriteCol(long x, long y, unsigned long destWidth, unsigned long destHeight, LHSprite* sprite,
	                          unsigned long flags);
	// BW1W120 inlined BW1M119 0115ba80 (LHCombined Release)
	LH_RETURN ScaledSprite24Col(long x, long y, unsigned long destWidth, unsigned long destHeight, LHSprite* sprite,
	                            unsigned long flags);
	// BW1W120 007f2a50 BW1M119 0114a240 (LHCombined Release)
	LH_RETURN ScaledSprite16xxx(long x, long y, unsigned long destWidth, unsigned long destHeight, LHSprite* sprite,
	                            unsigned long flags);
	// BW1W120 007f2f30 BW1M119 01149960 (LHCombined Release)
	LH_RETURN OneColorScaledSprite16(long x, long y, unsigned long destWidth, unsigned long destHeight,
	                                 LHSprite* sprite, LHPixel16 color, unsigned long flags);
	// BW1W120 007f3530 BW1M119 01148ed0 (LHCombined Release)
	LH_RETURN OneColorScaledSprite24(long x, long y, unsigned long destWidth, unsigned long destHeight,
	                                 LHSprite* sprite, LHColor color, unsigned long flags);
};

#endif /* BW1_DECOMP_LH_DRAW_INCLUDED_H */
