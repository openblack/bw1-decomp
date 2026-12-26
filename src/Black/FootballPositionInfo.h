#ifndef BW1_DECOMP_FOOTBALL_POSITION_INFO_INCLUDED_H
#define BW1_DECOMP_FOOTBALL_POSITION_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For FOOTBALL_POSITION_INFO_LAST, PFOOTBALL_POSITION_INFO_LAST */
#include <re_common.h>   /* For ARRAY_SIZE */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;

class GFootballPositionInfo : public GBaseInfo
{
public:
	float   XOffset;
	float   ZOffset;
	uint8_t field_0x18[0xc];

	// Override methods

	// BW1W120 00530f00 BW1M119 012c1180
	virtual GBaseInfo* GetBaseInfo(uint32_t& num_infos)
	{
		num_infos = ARRAY_SIZE(Infos);
		return GetInfo();
	}

	// Static data

	// BW1W120 00cd01e0 BW1M119 01b13a30
	static GFootballPositionInfo Infos[FOOTBALL_POSITION_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 012c10d0
	static GFootballPositionInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in Football.h.
	INFO_DATA_BLOCK(XOffset, field_0x18)
	INFO_ROOT_LOADERS(58, "Football.h")
};

class GPFootballPositionInfo : public GBaseInfo
{
public:
	float    XOffset;
	float    ZOffset;
	uint8_t  field_0x18[0x8];
	uint32_t Side;

	// Override methods

	// BW1W120 00643690 BW1M119 0111afb0
	virtual GBaseInfo* GetBaseInfo(uint32_t& num_infos)
	{
		num_infos = ARRAY_SIZE(Infos);
		return GetInfo();
	}

	// Static data

	// BW1W120 00d46c10 BW1M119 01a1fd0c
	static GPFootballPositionInfo Infos[PFOOTBALL_POSITION_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 0111ad60
	static GPFootballPositionInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in PFootball.h.
	INFO_DATA_BLOCK(XOffset, Side)
	INFO_ROOT_LOADERS(24, "PFootball.h")
};

#endif /* BW1_DECOMP_FOOTBALL_POSITION_INFO_INCLUDED_H */
