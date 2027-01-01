#ifndef BW1_DECOMP_FIELD_TYPE_INFO_INCLUDED_H
#define BW1_DECOMP_FIELD_TYPE_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "FieldInfo.h"         /* For GFieldInfo::Infos */
#include "MultiMapFixedInfo.h" /* For struct GMultiMapFixedInfo */
#include "InfoLoaders.h"       /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;
struct MapCoords;

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 4)
#endif

class GFieldTypeInfo : public GMultiMapFixedInfo
{
public:
	float    SproutedRipeness;
	float    RipeRipeness;
	float    MaxCrops;
	float    HandFoodAmount;
	float    MaxFood;
	uint32_t Capacity;
	float    GrowthRate;
	float    RipeningRate;
	float    RainGrowthRate;
	float    RainRipeningRate;
	float    field_0x148;
	float    UnripeFoodScale;
	float    WaterSpellGrowth;
#ifdef VERSION_BW1WCI
	MESH_LIST Mesh;
#endif

	// Override methods

	// BW1W120 00527d30 BW1M119 010d63c0
	virtual GBaseInfo* GetBaseInfo(uint32_t& num_infos)
	{
		num_infos = ARRAY_SIZE(GFieldInfo::Infos);
		return Infos;
	}
	// BW1W120 00528e50 BW1M119 010d8a90
	virtual bool32_t IsOkToCreateAtPos(const MapCoords& coords, float y_angle, float scale) const;

	// Static data

	// BW1W120 00ccf070
	static GFieldTypeInfo Infos[FIELD_INFO_TYPE_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 010da840
	static GFieldTypeInfo* GetInfo() { return Infos; }

#ifdef VERSION_BW1WCI
	INFO_DATA_BLOCK(SproutedRipeness, Mesh)
#else
	INFO_DATA_BLOCK(SproutedRipeness, WaterSpellGrowth)
#endif
	INFO_DERIVED_LOADERS(49, "Field.h", GMultiMapFixedInfo)
};

#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) (line)

#endif /* BW1_DECOMP_FIELD_TYPE_INFO_INCLUDED_H */
