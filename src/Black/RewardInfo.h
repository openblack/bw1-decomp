#ifndef BW1_DECOMP_REWARD_INFO_INCLUDED_H
#define BW1_DECOMP_REWARD_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum MAGIC_TYPE, enum SPELL_SEED_TYPE */
#include <re_common.h>   /* For bool32_t */

#include "MobileObjectInfo.h" /* For struct GMobileObjectInfo */
#include "InfoLoaders.h"      /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;

class GRewardInfo : public GMobileObjectInfo
{
public:
	SPELL_SEED_TYPE SpellSeedType;
	uint32_t        field_0x118;
	MAGIC_TYPE      MagicType;
	HELP_TEXT       HelpEnum;
	float           BeliefValue;
	int             MobileStaticIndex;
	bool32_t        IsScaffold;

	// Override methods

	// BW1W120 006e5440 BW1M119 01144f60
	virtual GBaseInfo* GetBaseInfo(uint32_t& param_1);

	// Static data

	// BW1W120 00d50bf8
	static GRewardInfo Infos[REWARD_OBJECT_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 01144ec0
	static GRewardInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in reward.h.
	INFO_DATA_BLOCK(SpellSeedType, IsScaffold)
	INFO_DERIVED_LOADERS(27, "reward.h", GMobileObjectInfo)
};

#endif /* BW1_DECOMP_REWARD_INFO_INCLUDED_H */
