#ifndef BW1_DECOMP_SPELL_SYSTEM_INFO_INCLUDED_H
#define BW1_DECOMP_SPELL_SYSTEM_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum GESTURE_TYPE, enum LEASH_TYPE */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;

class GSpellSystemInfo : public GBaseInfo
{
public:
	GESTURE_TYPE RepeatSpellGesture;
	GESTURE_TYPE FirstSpellSelectionGesture;
	GESTURE_TYPE SecondSpellSelectionGesture;
	float        SpellSelectionTimeOut; /* 0x1c */
	uint8_t      field_0x20[0x4];
	float        SeedWaitBeforeActiveTime; /* 0x24 */
	uint32_t     SpecialMoveGesture;       /* 0x28 */
	float        LeashSelectionTimeOut;
	GESTURE_TYPE LeashGesture;
	GESTURE_TYPE LeashTypeGestures[LEASH_TYPE_LAST + 1]; /* 0x34 */
	uint8_t      field_0x44[0x8];

	// Override methods

	// BW1W120 0072adb0 BW1M119 01536740
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = SPELL_SYSTEM_INFO_LAST;
		return GetInfo();
	}

	// Static data

	// BW1W120 00da0560 BW1M119 01b5363c
	static GSpellSystemInfo Info[SPELL_SYSTEM_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 01074fa0
	static GSpellSystemInfo* GetInfo() { return Info; }

	// TODO(#377): The original declared this class in SpellSeedInfo.h.
	INFO_DATA_BLOCK(RepeatSpellGesture, field_0x44)
	INFO_ROOT_LOADERS(21, "SpellSeedInfo.h")
};

#endif /* BW1_DECOMP_SPELL_SYSTEM_INFO_INCLUDED_H */
