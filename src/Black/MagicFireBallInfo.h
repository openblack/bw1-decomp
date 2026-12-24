#ifndef BW1_DECOMP_MAGIC_FIRE_BALL_INFO_INCLUDED_H
#define BW1_DECOMP_MAGIC_FIRE_BALL_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "ObjectInfo.h"  /* For struct GObjectInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;

class GMagicFireBallInfo : public GObjectInfo
{
public:
	float InitialTemperature; /* 0x100 */
	float MinTemperature;
	float SpellSeedPowerIncrease;

	// Override methods

	// BW1W120 006828a0 BW1M119 01407650
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = MAGIC_FIREBALL_TYPE_LAST;
		return Infos;
	}

	// Static data

	// BW1W120 00d4e3b0 BW1M119 01b42150
	static GMagicFireBallInfo Infos[MAGIC_FIREBALL_TYPE_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 014075a0
	static GMagicFireBallInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in PSysFireBall.h.
	INFO_DATA_BLOCK(InitialTemperature, SpellSeedPowerIncrease)
	INFO_DERIVED_LOADERS(15, "PSysFireBall.h", GObjectInfo)
};

#endif /* BW1_DECOMP_MAGIC_FIRE_BALL_INFO_INCLUDED_H */
