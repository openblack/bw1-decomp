#ifndef BW1_DECOMP_DANCE_INFO_INCLUDED_H
#define BW1_DECOMP_DANCE_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h> /* For DANCE_INFO_LAST */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;

class GDanceInfo : public GBaseInfo
{
public:
	uint32_t Duration;
	uint32_t field_0x14;
	uint8_t  field_0x18[0x40];
	char     FileName[0x40];
	bool32_t WaitsForDancers;
	uint8_t  field_0x9c[0x8];
	uint32_t field_0xa4;
	uint32_t MaximumDancers;
	float    Impressiveness;

	// Override methods

	// BW1W120 0050b600 BW1M119 012ad780
	virtual GBaseInfo* GetBaseInfo(uint32_t& num_infos)
	{
		num_infos = DANCE_INFO_LAST;
		return Infos;
	}

	// Static data

	// BW1W120 00cc4b80
	static GDanceInfo Infos[DANCE_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 012ad6e0
	static GDanceInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in Dance.h.
	INFO_DATA_BLOCK(Duration, Impressiveness)
	INFO_ROOT_LOADERS(39, "Dance.h")
};

#endif /* BW1_DECOMP_DANCE_INFO_INCLUDED_H */
