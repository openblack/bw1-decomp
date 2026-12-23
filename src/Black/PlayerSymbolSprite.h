#ifndef BW1_DECOMP_PLAYER_SYMBOL_SPRITE_INCLUDED_H
#define BW1_DECOMP_PLAYER_SYMBOL_SPRITE_INCLUDED_H

#include <stdint.h> /* For uint32_t */

// Forward Declares

struct LH3DSprite;
struct LHPoint;

#define PLAYER_SYMBOL_HALO_SCALE 1.5f

class PlayerSymbolSprite
{
public:
	LH3DSprite* Halo; /* 0x0 */
	LH3DSprite* Symbol;
	uint32_t    Colour;
	float       HaloFrame;
	float       GlowFrame; /* 0x10 */
	float       GlowAngle;

	// BW1W120 0069d5a0 BW1M119 inlined
	PlayerSymbolSprite();

	// Destructor

	// BW1W120 0069d600 BW1M119 inlined
	~PlayerSymbolSprite();

	// BW1W120 0069d540 BW1M119 0142e770
	static PlayerSymbolSprite* Create(uint8_t player_number);

	// Non-virtual methods

	// BW1W120 0069d580 BW1M119 0142e6c0
	void Release();

	// BW1W120 0069d630 BW1M119 inlined
	void SetPlayer(uint8_t player_number);
	// BW1W120 0069d690 BW1M119 01083370
	void SetAlphaColor(uint32_t color);
	// BW1W120 0069d730 BW1M119 01083310
	void SetScale(float scale);
	// BW1W120 0069d750 BW1M119 01083430
	void SetPos(const LHPoint& pos);
	// BW1W120 0069d790 BW1M119 01022560
	void AddDrawing();
	// BW1W120 0069d7e0 BW1M119 0102df00
	void Draw();
};

#endif /* BW1_DECOMP_PLAYER_SYMBOL_SPRITE_INCLUDED_H */
