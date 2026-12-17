#ifndef BW1_DECOMP_FIELD_TYPE_INFO_INCLUDED_H
#define BW1_DECOMP_FIELD_TYPE_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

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
	uint32_t field_0x120;
	float    RipenessForFood;
	float    MaxCrops;
	uint32_t field_0x12c;
	float    MaxFood;
	uint32_t Capacity;
	uint8_t  field_0x138[0x1c];
#ifdef VERSION_BW1WCI
	uint8_t field_0x154[4];
#endif

	// Override methods

	// BW1W120 00527da0 BW1M119 010d6540
	virtual ~GFieldTypeInfo();
	// BW1W120 00527d30 BW1M119 010d63c0
	virtual GBaseInfo* GetBaseInfo(uint32_t& param_1);
	// BW1W120 00528e50 BW1M119 010d8a90
	virtual bool32_t IsOkToCreateAtPos(const MapCoords& coords, float y_angle, float scale) const;

	// Static data

	// BW1W120 00ccf070
	static GFieldTypeInfo Infos[FIELD_INFO_TYPE_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 010da840
	static GFieldTypeInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in Field.h.
#ifdef VERSION_BW1WCI
	INFO_DATA_BLOCK(field_0x120, field_0x154)
#else
	INFO_DATA_BLOCK(field_0x120, field_0x138)
#endif
	INFO_DERIVED_LOADERS(49, "Field.h", GMultiMapFixedInfo)
};

#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) (line)

#endif /* BW1_DECOMP_FIELD_TYPE_INFO_INCLUDED_H */
