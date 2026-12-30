#ifndef BW1_DECOMP_FISH_FARM_INFO_INCLUDED_H
#define BW1_DECOMP_FISH_FARM_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "MultiMapFixedInfo.h" /* For struct GMultiMapFixedInfo */
#include "InfoLoaders.h"       /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;
struct MapCoords;

class GFishFarmInfo : public GMultiMapFixedInfo
{
public:
	uint32_t MaxFishermen; /* 0x120 */
	uint32_t FoodGrowthInterval;

	// Override methods

	// BW1W120 0052c2e0 BW1M119 010df100
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = FISH_FARM_INFO_LAST;
		return Infos;
	}
	// BW1W120 0052d100 BW1M119 010e0690
	virtual bool32_t IsOkToCreateAtPos(const MapCoords& coords, float y_angle, float scale) const;

	// Static data

	// BW1W120 00ccfc78
	static GFishFarmInfo Infos[FISH_FARM_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 010e2940
	static GFishFarmInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in FishFarm.h.
	INFO_DATA_BLOCK(MaxFishermen, FoodGrowthInterval)
	INFO_DERIVED_LOADERS(13, "FishFarm.h", GMultiMapFixedInfo)
};

#endif /* BW1_DECOMP_FISH_FARM_INFO_INCLUDED_H */
