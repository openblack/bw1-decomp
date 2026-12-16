#ifndef BW1_DECOMP_FLOWERS_INFO_INCLUDED_H
#define BW1_DECOMP_FLOWERS_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "FeatureInfo.h" /* For struct GFeatureInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GObjectInfo;

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 10)
#endif

class GFlowersInfo : public GFeatureInfo
{
public:
	float GrowthSpeed;

	// Override methods

	// BW1W120 005278b0 BW1M119 010d60c0
	virtual MESH_LIST GetMesh() const { return Mesh; }

	// Static data

	// BW1W120 00cc9748
	static GFlowersInfo Infos[FLOWERS_INFO_LAST];

	// BW1W120 inlined BW1M119 010d4ae0
	// BW1WCI inlined BW1MCI119 010e6780
	static GFlowersInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in Feature.h.
	INFO_DATA_BLOCK(GrowthSpeed, GrowthSpeed)
	INFO_DERIVED_LOADERS(106, "Feature.h", GFeatureInfo)
};

#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) (line)

#endif /* BW1_DECOMP_FLOWERS_INFO_INCLUDED_H */
