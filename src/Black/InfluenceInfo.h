#ifndef BW1_DECOMP_INFLUENCE_INFO_INCLUDED_H
#define BW1_DECOMP_INFLUENCE_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;

class GInfluenceInfo : public GBaseInfo
{
public:
	float FullInfluenceRadius;
	float FalloffRadius;
	float FalloffDrop;

	// BW1W120 00d17cc0
	static GInfluenceInfo Info;

	// Override methods

	// BW1W120 005cd110 BW1M119 011071a0
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count);

	// TODO(#377): The original declared this class in Influence.h.
	// Out of line: LoadBinary at 0042f700, Load at 0042f6b0.
	INFO_DATA_BLOCK(FullInfluenceRadius, FalloffDrop)
	INFO_ROOT_LOADERS(19, "Influence.h")
};

#endif /* BW1_DECOMP_INFLUENCE_INFO_INCLUDED_H */
