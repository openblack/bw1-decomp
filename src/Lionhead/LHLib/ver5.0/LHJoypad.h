#ifndef BW1_DECOMP_LH_JOYPAD_INCLUDED_H
#define BW1_DECOMP_LH_JOYPAD_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

struct LHJoypad
{
	uint32_t field_0x0;
	uint8_t  field_0x4;
	uint8_t  field_0x5;
	uint8_t  field_0x6[0x2];
#ifdef VERSION_BW1WCI
	uint8_t  field_0x8[0x102];
	uint8_t  Buttons[0x20];
	uint32_t NumButtons;
	float    LeftStick[2];
	float    RightStick[2];
#else
	uint8_t field_0x8[0x138];
#endif

	// BW1W120 inlined BW1M119 0115dcc0 (LHCombined Release)
	LHJoypad();
};
static_assert(sizeof(LHJoypad) == 0x140, "Data type is of wrong size");

struct LHJoypads
{
	struct LHJoypad joypads[0x2]; /* 0x0 */
	uint32_t        count;        /* 0x280 */

	// BW1W120 inlined BW1M119 0115dc40 (LHCombined Release)
	LHJoypads();
#ifdef VERSION_BW1WCI
	// BW1WCI 008075f0 BW1MCI119 null
	int Poll();
	// BW1WCI 00807770 BW1MCI119 null
	LHJoypad* GetJoypad(int index);
#endif
};
static_assert(sizeof(LHJoypads) == 0x284, "Data type is of wrong size");

#endif /* BW1_DECOMP_LH_JOYPAD_INCLUDED_H */
