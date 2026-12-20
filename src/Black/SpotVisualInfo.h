#ifndef BW1_DECOMP_SPOT_VISUAL_INFO_INCLUDED_H
#define BW1_DECOMP_SPOT_VISUAL_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum PARTICLE_TYPE, enum REACTION, SPOT_VISUAL_TYPE_LAST */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;

class GSpotVisualInfo : public GBaseInfo
{
public:
	uint8_t       field_0x10[0x30];
	PARTICLE_TYPE ParticleType;
	int32_t       DefaultDuration;
	REACTION      Reaction;
	bool32_t      DeferredDrawing;
	bool32_t      AddsTarget;

	// Override methods

	// BW1W120 0063e020 BW1M119 0111a740
	virtual GBaseInfo* GetBaseInfo(uint32_t& param_1);

	// Static data

	// BW1W120 00d44470
	static GSpotVisualInfo Infos[SPOT_VISUAL_TYPE_LAST];

	INFO_DATA_BLOCK(field_0x10, AddsTarget)
	INFO_ROOT_LOADERS(7, "SpotVisualInfo.h")
};

#endif /* BW1_DECOMP_SPOT_VISUAL_INFO_INCLUDED_H */
