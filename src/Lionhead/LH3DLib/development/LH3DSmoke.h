#ifndef BW1_DECOMP_LH3D_SMOKE_INCLUDED_H
#define BW1_DECOMP_LH3D_SMOKE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "LH3DColor.h" /* For struct LH3DColor */
#include "LHPoint.h"   /* For struct LHPoint */

// Forward Declares

struct LH3DMaterial;
struct LH3DSprite;

#define LH3D_SMOKE_PUFF_COUNT 10

enum LH3D_SMOKE_STATE
{
	LH3D_SMOKE_STATE_EMITTING = 0,
	LH3D_SMOKE_STATE_FADING = 2,
	LH3D_SMOKE_STATE_FINISHED = 3,
};

struct LH3DSmoke
{
	LHPoint       pos;    /* 0x0 */
	int           State;  /* 0xc */
	LH3DSprite*   sprite; /* 0x10 */
	bool          Invisible[LH3D_SMOKE_PUFF_COUNT];
	int           Age[LH3D_SMOKE_PUFF_COUNT];
	float         Angle[LH3D_SMOKE_PUFF_COUNT];
	bool          SpinsForward[LH3D_SMOKE_PUFF_COUNT];
	LHPoint       Velocity[LH3D_SMOKE_PUFF_COUNT];
	LH3DMaterial* material; /* 0xf4 */
	LHPoint       offset;
	float         Scale;
	bool          IgnoreWind;
	bool          Turbulent;
	uint8_t       field_0x10a[2];
	LH3DColor     color;

	// Static methods

	// BW1W120 007f8b60 BW1M119 010b32f0 (LHCombined Release)
	static LH3DSmoke* Create(const LHPoint* position);

	// Non-virtual methods

	// BW1W120 inlined BW1M119 inlined
	void SetMaterial(LH3DMaterial* new_material) { material = new_material; }
	// BW1W120 inlined BW1M119 inlined
	void SetOffset(const LHPoint& new_offset) { offset = new_offset; }
	// BW1W120 inlined BW1M119 01016fe0 (LHCombined Release)
	float GetScale(long age) { return (age * 2.0f / 900.0f + 0.5f) * Scale; }

	// BW1W120 007f8b40 BW1M119 010b3520 (LHCombined Release)
	void SetAllInvisible();
	// BW1W120 007f8d10 BW1M119 010b3290 (LHCombined Release)
	void Release();
	// BW1W120 007f8d30 BW1M119 0100e790 (LHCombined Release)
	void AddDrawing();
	// BW1W120 007f8e00 BW1M119 01019840 (LHCombined Release)
	void Draw();
};

// BW1W120 00e9a100 BW1M119 012d35ec (LHCombined Release)
extern LHPoint g_pos_hand;
// BW1W120 00e9a110 BW1M119 012d35f8 (LHCombined Release)
extern LHPoint g_wind_hand;
// BW1W120 00e9a124 BW1M119 012d35e8 (LHCombined Release)
extern float g_wind_hand_power;

#endif /* BW1_DECOMP_LH3D_SMOKE_INCLUDED_H */
