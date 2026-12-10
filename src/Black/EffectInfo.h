#ifndef BW1_DECOMP_EFFECT_INFO_INCLUDED_H
#define BW1_DECOMP_EFFECT_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For EFFECT_INFO_LAST */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;

class GEffectInfo : public GBaseInfo
{
public:
	float    Values[EFFECT_TYPE_LAST];
	float    Radius;
	uint32_t field_0x30;

	// BW1W120 inlined BW1M119 inlined
	float GetValue(int type) const { return Values[type]; }
	// BW1W120 inlined BW1M119 inlined
	float GetRadius() const { return Radius; }

	// Override methods

	// BW1W120 00524d70 BW1M119 010d0f00
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count);

	// Static data

	// BW1W120 00cc94c8
	static GEffectInfo Infos[EFFECT_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 010d0db0
	static GEffectInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in Effect.h.
	INFO_DATA_BLOCK(Values, field_0x30)
	INFO_ROOT_LOADERS(27, "Effect.h")
};

#endif /* BW1_DECOMP_EFFECT_INFO_INCLUDED_H */
