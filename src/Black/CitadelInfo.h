#ifndef BW1_DECOMP_CITADEL_INFO_INCLUDED_H
#define BW1_DECOMP_CITADEL_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "ContainerInfo.h" /* For struct GContainerInfo */
#include "InfoLoaders.h"   /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;

class GCitadelInfo : public GContainerInfo
{
public:
	uint8_t  field_0x14[0x2c];
	uint16_t PrayerSiteAngle;
	uint8_t  field_0x42[2];
	float    PrayerSiteDistance;
	float    VirtualInfluenceDistance;
	uint32_t VirtualInfluenceTime;
	float    VirtualInfluenceChantScale;

	// Override methods

	// BW1W120 00462980 BW1M119 011c36f0
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = ARRAY_SIZE(Infos);
		return Infos;
	}

	// Static data

	// BW1W120 00c5e1e8
	static GCitadelInfo Infos[1];

	// Static methods

	// BW1W120 inlined BW1M119 01069960
	static GCitadelInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in Citadel.h.
	// Out of line: LoadBinary at 0042ed50, Load at 0042ecf0.
	INFO_DATA_BLOCK(field_0x14, VirtualInfluenceChantScale)
	INFO_DERIVED_LOADERS(45, "Citadel.h", GContainerInfo)
};

#endif /* BW1_DECOMP_CITADEL_INFO_INCLUDED_H */
