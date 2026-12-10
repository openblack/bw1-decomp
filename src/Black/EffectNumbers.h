#ifndef BW1_DECOMP_EFFECT_NUMBERS_INCLUDED_H
#define BW1_DECOMP_EFFECT_NUMBERS_INCLUDED_H

#include <chlasm/Enum.h> /* For EFFECT_TYPE_LAST, enum EFFECT_TYPE */

class GEffectInfo;

struct EffectNumbers
{
	float values[EFFECT_TYPE_LAST]; /* 0x0 */

	// Constructors

	// BW1W120 inlined BW1M119 0151f0e0
	EffectNumbers()
	{
		for (int i = 0; i < EFFECT_TYPE_LAST; i++)
			values[i] = 0.0f;
	}

	// BW1W120 inlined BW1M119 null
	EffectNumbers(const EffectNumbers& rhs)
	{
		for (int i = 0; i < EFFECT_TYPE_LAST; i++)
			values[i] = rhs.values[i];
	}

	// Non-virtual methods

	// BW1W120 005256d0 BW1M119 010cfe00
	EffectNumbers& operator=(const EffectNumbers& rhs);
	// BW1W120 00525700 BW1M119 null
	void operator+=(const EffectNumbers& rhs);
	// BW1W120 00525720 BW1M119 010cfd50
	void operator*=(const float& rhs);
	// BW1W120 005257c0 BW1M119 null
	void operator+=(const GEffectInfo& rhs);
	// BW1W120 005258c0 BW1M119 010cfcd0
	bool32_t IsDestructive();
};

#endif /* BW1_DECOMP_EFFECT_NUMBERS_INCLUDED_H */
