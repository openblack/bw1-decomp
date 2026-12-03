#include "LH3DMath.h"

#include <math.h> /* For atan2, sqrt */
#include <string.h>

#include "LH3DMem.h" /* For LH3DMem */
#include "LHPoint.h" /* For struct LHPoint */

// BW1W120 00eea394
uint8_t (*LH3DMath::g_inverse_sqrt_lookup_table)[0x80];

float __cdecl InverseSquareRoot(float x)
{
	union FloatBits {
		float    value;
		uint32_t bits;
	};

	uint32_t inputBits;
	memcpy(&inputBits, &x, sizeof(inputBits));

	const uint32_t exponentMask = 0xff;
	const uint32_t exponentBias = 127;
	const uint32_t biasedExponent = (inputBits >> 23) & exponentMask;
	const uint32_t seedExponent = (3 * exponentBias - 1 - biasedExponent) / 2;
	const uint32_t lookupIndex = (inputBits >> 17) & (sizeof(*LH3DMath::g_inverse_sqrt_lookup_table) - 1);
	const uint32_t seedMantissa = (*LH3DMath::g_inverse_sqrt_lookup_table)[lookupIndex];

	FloatBits seed;
	seed.bits = (seedExponent << 23) | (seedMantissa << 15);

	float scaledSquare = x;
	scaledSquare *= seed.value;
	scaledSquare *= seed.value;
	return (3.0f - scaledSquare) * seed.value * 0.5f;
}

void LH3DMath::MakeInverseSqrtLookupTable()
{
	union FloatBits {
		float    value;
		uint32_t bits;
	};

	uint8_t* table = (uint8_t*)LH3DMem::Alloc(sizeof(*LH3DMath::g_inverse_sqrt_lookup_table));
	g_inverse_sqrt_lookup_table = (uint8_t (*)[0x80])table;
	for (int i = 0; i < (int)sizeof(*LH3DMath::g_inverse_sqrt_lookup_table); i++)
	{
		// Seed for the Newton step: the exponent bits put the value in [0.5, 2.0) and the
		// index supplies the top mantissa bits, so the seed ramps one octave per 64 entries.
		FloatBits seed;
		seed.bits = (i | 0x1f80) << 17;

		FloatBits inv;
		inv.value = 1.0 / sqrt(seed.value);
		// Pack the reciprocal's mantissa bits 15-22 into this entry's byte.
		*table++ = (uint8_t)((inv.bits + 0x2000) >> 15);
	}
	(*g_inverse_sqrt_lookup_table)[sizeof(*LH3DMath::g_inverse_sqrt_lookup_table) / 2] = 0xff;
}

void LH3DMath::Open()
{
	MakeInverseSqrtLookupTable();
}

void LH3DMath::Close()
{
	LH3DMem::Free(g_inverse_sqrt_lookup_table);
	g_inverse_sqrt_lookup_table = NULL;
}

float LH3DMath::GetYAngle(LHPoint* from, LHPoint* to)
{
	float angle = (float)atan2(to->z - from->z, to->x - from->x);
	if (angle < 0.0f)
	{
		angle += TWO_PI;
	}
	return angle;
}

float LH3DMath::GetYAngle(LHPoint* point)
{
	float angle = (float)atan2(point->z, point->x);
	if (angle < 0.0f)
	{
		angle += TWO_PI;
	}
	return angle;
}
