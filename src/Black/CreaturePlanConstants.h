#ifndef BW1_DECOMP_CREATURE_PLAN_CONSTANTS_INCLUDED_H
#define BW1_DECOMP_CREATURE_PLAN_CONSTANTS_INCLUDED_H

#include <re_common.h> /* For CLAMP */

const float MaximumActionPriority = 0.01f;
const float MinimumUsefulness = 0.1f;

struct PercentageBounds
{
	// BW1W120 inlined BW1M119 01235430
	static float GetUpper() { return 1.0f; }
	// BW1W120 inlined BW1M119 01235470
	static float GetLower() { return 0.0f; }
};

template <class Bounds> class BoundedNumber
{
public:
	// BW1W120 inlined BW1M119 inlined
	BoundedNumber() {}
	// BW1W120 inlined BW1M119 012354b0
	BoundedNumber(const BoundedNumber& other) { Value = other.Value; }
	// BW1W120 inlined BW1M119 01235520
	BoundedNumber(float value)
	{
		CLAMP(value, Bounds::GetLower(), Bounds::GetUpper());
		Value = value;
	}
	// BW1W120 inlined BW1M119 inlined
	BoundedNumber operator=(const BoundedNumber& other)
	{
		Value = other.Value;
		return *this;
	}
	// BW1W120 inlined BW1M119 null
	BoundedNumber operator*=(float value)
	{
		Value *= value;
		CLAMP(Value, Bounds::GetLower(), Bounds::GetUpper());
		return *this;
	}
	// BW1W120 inlined BW1M119 null
	BoundedNumber operator+=(float value)
	{
		Value += value;
		CLAMP(Value, Bounds::GetLower(), Bounds::GetUpper());
		return *this;
	}
	// BW1W120 inlined BW1M119 inlined
	operator float() const { return Value; }

private:
	float Value;
};

#endif /* BW1_DECOMP_CREATURE_PLAN_CONSTANTS_INCLUDED_H */
