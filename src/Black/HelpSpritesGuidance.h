#ifndef BW1_DECOMP_HELP_SPRITES_GUIDANCE_INCLUDED_H
#define BW1_DECOMP_HELP_SPRITES_GUIDANCE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For HELP_SPRITES_GUIDANCE_LAST */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

#define HELP_SPRITES_GUIDANCE_MAX_SAMPLES 34

// Forward Declares

class Base;

class GHelpSpritesGuidance : public GBaseInfo
{
public:
	uint32_t Samples[HELP_SPRITES_GUIDANCE_MAX_SAMPLES];

	// Override methods

	// BW1W120 0071a9f0 BW1M119 0151a3b0
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = 1;
		return GetInfo();
	}

	// Non-virtual methods

	// BW1W120 0071d390 BW1M119 inlined
	uint32_t GetNumSamples() const;
	// BW1W120 0071d300 BW1M119 01514c60
	uint32_t GetRandomSample() const;
	// BW1W120 0071d320 BW1M119 01514b40
	uint32_t GetRandomSampleBasedOnValue(float value) const;

	// Static data

	// BW1W120 00d99bd8
	static GHelpSpritesGuidance Infos[HELP_SPRITES_GUIDANCE_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 0151a300
	static GHelpSpritesGuidance* GetInfo() { return Infos; }

	INFO_DATA_BLOCK(Samples, Samples)
	INFO_ROOT_LOADERS(27, "SoundGuidance.h")
};

#endif /* BW1_DECOMP_HELP_SPRITES_GUIDANCE_INCLUDED_H */
