#ifndef BW1_DECOMP_TERRAIN_MAP_INFO_INCLUDED_H
#define BW1_DECOMP_TERRAIN_MAP_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For ARRAY_SIZE */

#include "BaseInfo.h"           /* For struct GBaseInfo */
#include "Terrain.h"            /* For enum ATMOS_TYPE */
#include "TerrainMapTypeInfo.h" /* For struct TerrainMapTypeInfo */

// Forward Declares

class Base;

class TerrainMapInfo : public GBaseInfo
{
public:
	TerrainMapTypeInfo TypeInfo[ATMOS_TYPE_WIND + 1]; /* 0x10 */

	// Override methods

	// BW1W120 0054bd80 BW1M119 0136d370
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = ARRAY_SIZE(TypeInfo);
		return TypeInfo;
	}

	// Constructors

	// BW1W120 inlined BW1M119 0149b1b0
	TerrainMapInfo() {}

	// BW1W120 007354a0 BW1M119 0154b530
	void Clear();
	// BW1W120 00735440 BW1M119 0154b5a0
	void Init(uint32_t x, uint32_t z);
#ifndef VERSION_BW1W100
	// BW1W120 007354c0 BW1M119 null
	void AddWeighted(TerrainMapInfo& source, float weight);
#endif // VERSION_BW1W100
	// BW1W120 inlined BW1M119 0154b4e0
	TerrainMapTypeInfo* GetInfo(ATMOS_TYPE type) { return &TypeInfo[type]; }
};

#endif /* BW1_DECOMP_TERRAIN_MAP_INFO_INCLUDED_H */
