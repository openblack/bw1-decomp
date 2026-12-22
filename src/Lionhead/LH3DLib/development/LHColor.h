#ifndef BW1_DECOMP_LH_COLOR_INCLUDED_H
#define BW1_DECOMP_LH_COLOR_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

struct LHColor
{
	uint8_t b;
	uint8_t g;
	uint8_t r;

	// BW1W120 inlined BW1M119 011346a0 (LHCombined Release)
	LHColor() {}
	// BW1W120 inlined BW1M119 011855a0
	LHColor(uint8_t red, uint8_t green, uint8_t blue) : b(blue), g(green), r(red) {}

	// BW1W120 007df850 BW1M119 011408c0 (LHCombined Release)
	void Set(uint8_t red, uint8_t green, uint8_t blue)
	{
		r = red;
		g = green;
		b = blue;
	}
	// BW1W120 inlined BW1M119 inlined
	void Set(LHColor color);
	// BW1W120 inlined BW1M119 inlined
	void Glass(LHColor color);
	// BW1W120 inlined BW1M119 inlined
	void Brighten(LHColor color);
	// BW1W120 inlined BW1M119 inlined
	void Fade(LHColor color);
	// BW1W120 007ea410 BW1M119 011486f0 (LHCombined Release)
	int FadeColor(long amount);
	// BW1W120 inlined BW1M119 inlined
	bool operator==(LHColor color) const { return r == color.r && g == color.g && b == color.b; }
	// BW1W120 inlined BW1M119 inlined
	bool operator==(LHColor* color) const { return r == color->r && g == color->g && b == color->b; }
	// BW1W120 inlined BW1M119 01131cb0 (LHCombined Release)
	uint8_t GetR() const { return r; }
	// BW1W120 inlined BW1M119 01131d20 (LHCombined Release)
	uint8_t GetG() const { return g; }
	// BW1W120 inlined BW1M119 01131d90 (LHCombined Release)
	uint8_t GetB() const { return b; }
};
static_assert(sizeof(LHColor) == 0x3, "Data type is of wrong size");

#define LH_COLOR_LEVELS 256

#endif /* BW1_DECOMP_LH_COLOR_INCLUDED_H */
