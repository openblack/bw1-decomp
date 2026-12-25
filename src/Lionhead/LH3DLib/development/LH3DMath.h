#ifndef BW1_DECOMP_LH3D_MATH_INCLUDED_H
#define BW1_DECOMP_LH3D_MATH_INCLUDED_H

#define TWO_PI             6.2831855f
#define PI_F               3.1415927f
#define HALF_PI_F          1.5707964f
#define QUARTER_PI_F       0.7853982f
#define EIGHTH_PI_F        0.3926991f
#define DEGREES_TO_RADIANS (PI_F / 180.0f)

#define WRAP_ABOVE(value, high, period)                                                                                \
	if (value > high)                                                                                                  \
	{                                                                                                                  \
		value -= period;                                                                                               \
	}

#ifdef VERSION_BW1WCI
#define WRAP_BELOW(value, low, period)                                                                                 \
	if (value < low)                                                                                                   \
	{                                                                                                                  \
		value += period;                                                                                               \
	}
#endif

#define LH3D_BLEND(from, to, t)                 ((from) + ((to) - (from)) * (t))
#define LH3D_WEIGHTED_BLEND(from, to, t)        ((from) * (1.0f - (t)) + ((to) * (t)))
#define LH3D_BLEND2(from, to_b, to_c, t_b, t_c) ((from) + ((to_b) - (from)) * (t_b) + ((to_c) - (from)) * (t_c))
#define LH3D_BLEND3(from, to_b, to_c, to_d, t_b, t_c, t_d)                                                             \
	((from) + ((to_b) - (from)) * (t_b) + ((to_c) - (from)) * (t_c) + ((to_d) - (from)) * (t_d))

#include <math.h>   /* For sqrt */
#include <stdint.h> /* For uint8_t */

#include "LHMatrix.h" /* For struct LHMatrix */
#include "LHPoint.h"  /* For struct LHPoint */

#define LH_SIN_TABLE_ONE           65536.0f
#define LH_SIN_TABLE_COSINE_OFFSET 0x200

// 16.16 sine values for 2048 angle units per turn, with an extra quarter turn for cosine.
// Free global: the Mac symbol is unmangled, and a static data member here would shift the
// compiler-generated $S/$E numbering in every consumer (breaks Object.cpp).
// BW1W120 00c31614 BW1M119 011dc044 (LHCombined Release)
extern long LHSinTable[2560];

struct LH3DMath
{
	// BW1W120 00eea394
	static uint8_t (*g_inverse_sqrt_lookup_table)[0x80];

	// Static methods

	// BW1W120 00841230 BW1M119 010609f0 (LHCombined Release)
	static void Open();
	// BW1W120 00841240 BW1M119 01060990 (LHCombined Release)
	static void Close();
	// BW1W120 008411d0 BW1M119 01060a40 (LHCombined Release)
	static void MakeInverseSqrtLookupTable();
	// BW1W120 00841290 BW1M119 01060850 (LHCombined Release)
	static float GetYAngle(LHPoint* point);
	// BW1W120 00841260 BW1M119 01012630 (LHCombined Release)
	static float GetYAngle(LHPoint* from, LHPoint* to);
	// Inliner IL size: 60
	// BW1W120 inlined BW1M119 inlined
	static float GetDistance(const LHPoint* from, const LHPoint* to)
	{
		LHPoint offset(from);
		offset.Sub(LHPoint(to));
		return offset.GetNorme();
	}
};

// BW1W120 00841170 BW1M119 010d50e0 (LHCombined Release)
float __cdecl InverseSquareRoot(float x);
// BW1W120 inlined BW1M119 010d9260 (LHCombined Release)
inline float SquareRoot(float x)
{
	return (float)sqrt(x);
}

// BW1W120 0074f680 BW1M119 0104c020
int __cdecl hypotenuse(int dx, int dz);
// BW1W120 0074d0c0 BW1M119 0102fd80 (LHCombined Release)
uint16_t __cdecl LHArcTan(long x, long z);
// BW1W120 007fa990 BW1M119 0100f5a0 (LHCombined Release)
float __cdecl atan360(float x, float y);
// BW1W120 007faa50 BW1M119 0100f420 (LHCombined Release)
float __cdecl heading_from_direction_vector(const LHPoint& direction);
// BW1W120 007faaf0 BW1M119 01030540 (LHCombined Release)
float __cdecl angle_correct(float angle);

// Inliner IL size: <= 40, always inlined and never charged
// BW1W120 inlined BW1M119 inlined
inline int FloatToInt(float value)
{
	int  result;
	int* resultPtr = &result;
	__asm
	{
		fld value
		mov edx, resultPtr
		fistp dword ptr [edx]
	}
	return result;
}

// Inliner IL size: 156
// BW1W120 inlined BW1M119 inlined
inline void TransformPoint(LHPoint& result, const LHPoint& point, const LHMatrix& matrix)
{
	result.x = matrix._11 * point.x + matrix._21 * point.y + matrix._31 * point.z + matrix._41;
	result.y = matrix._12 * point.x + matrix._22 * point.y + matrix._32 * point.z + matrix._42;
	result.z = matrix._13 * point.x + matrix._23 * point.y + matrix._33 * point.z + matrix._43;
}

// Inliner IL size: 146
// BW1W120 inlined BW1M119 inlined
inline void AddMatrix(LHMatrix& matrix, const LHMatrix& other)
{
	matrix._11 += other._11;
	matrix._12 += other._12;
	matrix._13 += other._13;
	matrix._21 += other._21;
	matrix._22 += other._22;
	matrix._23 += other._23;
	matrix._31 += other._31;
	matrix._32 += other._32;
	matrix._33 += other._33;
	matrix._41 += other._41;
	matrix._42 += other._42;
	matrix._43 += other._43;
}

#endif /* BW1_DECOMP_LH3D_MATH_INCLUDED_H */
