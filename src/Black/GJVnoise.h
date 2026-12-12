#ifndef BW1_DECOMP_GJ_VNOISE_INCLUDED_H
#define BW1_DECOMP_GJ_VNOISE_INCLUDED_H

#include <stdint.h> /* For uint8_t */

// Forward Declares

struct LHPoint;

#define NOISE_TABLE_SIZE            256
#define NOISE_TABLE_MASK            (NOISE_TABLE_SIZE - 1)
#define NOISE_SPLINE_KNOTS          4
#define NOISE_SECOND_CHANNEL_OFFSET 97.713f

class Noise
{
public:
	// BW1W120 00befdbc BW1M119 01973728
	static uint8_t PermTable[NOISE_TABLE_SIZE];
	// BW1W120 00d066d8
	static float ValueTab[NOISE_TABLE_SIZE];
	// BW1W120 00d06ad8
	static bool Initialised;

	// BW1W120 inlined BW1M119 01057c90
	static uint8_t Perm(unsigned long index) { return PermTable[index & NOISE_TABLE_MASK]; }
	// BW1W120 00590df0 BW1M119 012ffbf0
	static void ValueTabInit();
	// BW1W120 00590eb0 BW1M119 012ffb50
	static float VLattice(long index);
	// BW1W120 00590e30 BW1M119 inlined
	static float VLattice(long x, long y, long z);
	// BW1W120 00590c30 BW1M119 012ffd20
	static float VLNoise1To1(float x);
	// BW1W120 00590ca0 BW1M119 01057cd0
	static float VLNoise3To1(float x, float y, float z);
	// BW1W120 00590860 BW1M119 01057fb0
	static void VLNoise3to2(const LHPoint& point, float* x, float* y);
	// BW1W120 00590bb0 BW1M119 012ffe00
	static float VSNoise1To1(float x);
#ifndef VERSION_BW1W100
	// BW1W120 00590e80 BW1M119 null
	static float VLattice(long x, long y);
	// BW1W120 00590930 BW1M119 null
	static void VLNoise1to2(float x, float* a, float* b);
	// BW1W120 005908e0 BW1M119 null
	static void VLNoise3to3(const LHPoint& point, LHPoint* result);
	// BW1W120 00590ac0 BW1M119 null
	static float VSNoise2To1(float x, float y);
	// BW1W120 00590960 BW1M119 null
	static float VSNoise3To1(float x, float y, float z);
	// BW1W120 005908a0 BW1M119 null
	static void VSNoise3to2(const LHPoint& point, float* x, float* y);
	// BW1W120 00590810 BW1M119 null
	static void VSNoise3to3(const LHPoint& point, LHPoint* result);
#endif
};

#endif /* BW1_DECOMP_GJ_VNOISE_INCLUDED_H */
