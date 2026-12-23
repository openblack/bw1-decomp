#ifndef BW1_DECOMP_SPECIAL_VILLAGER_INFO_INCLUDED_H
#define BW1_DECOMP_SPECIAL_VILLAGER_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For SPECIAL_VILLAGER_INFO_LAST */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;

#define SPECIAL_VILLAGER_MAX_CONTACTS 100
#define SPECIAL_VILLAGER_MAX_INFOS    (SPECIAL_VILLAGER_INFO_LAST + SPECIAL_VILLAGER_MAX_CONTACTS)
#define SPECIAL_VILLAGER_MIN_AGE      11
#define SPECIAL_VILLAGER_AGE_RANGE    40

class GSpecialVillagerInfo : public GBaseInfo
{
public:
	// BW1W120 00d9b154 BW1M119 01a69878
	static GSpecialVillagerInfo* InfoList;
	// BW1W120 0071f640 BW1M119 0114e940
	static void InitOnStartup();
	// BW1W120 0071f900 BW1M119 inlined
	static uint32_t GetNumInfos();
	// BW1W120 0071f530 BW1M119 null
	static bool32_t AreAllNamesUsed();
	// BW1W120 0071f930 BW1M119 0114e750
	static void OnClearMap();
	// BW1W120 0071f4b0 BW1M119 0114f0c0
	static GSpecialVillagerInfo* GetRandomName(SEX_TYPE sex, VILLAGER_JOB job, bool32_t);

	char         name[0x30]; /* 0x10 */
	uint32_t     Age;
	SEX_TYPE     Sex;
	VILLAGER_JOB Job;
	uint32_t     field_0x4c;
	uint32_t     field_0x50;
	int          field_0x54;
	uint32_t     field_0x58;
	uint32_t     UseCount;

	// Override methods

	// BW1W120 0071f920 BW1M119 0114e840
	virtual ~GSpecialVillagerInfo();
	// BW1W120 0071ee80 BW1M119 0114e5b0
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count);

	// Static data

	// BW1W120 00d9b168 BW1M119 01a69888
	static GSpecialVillagerInfo Infos[SPECIAL_VILLAGER_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 0114fb60
	static GSpecialVillagerInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in SpecialVillager.h.
	// Out of line: LoadBinary at 0042f9f0, Load at 0042f9b0.
	INFO_DATA_BLOCK(name, field_0x58)
	INFO_ROOT_LOADERS(20, "SpecialVillager.h")
};

#endif /* BW1_DECOMP_SPECIAL_VILLAGER_INFO_INCLUDED_H */
