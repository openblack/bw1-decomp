#ifndef BW1_DECOMP_JOB_INFO_INCLUDED_H
#define BW1_DECOMP_JOB_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For JOB_INFO_LAST, SEASON_LAST, enum JOB_ACTIVITY, enum VILLAGER_JOB */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class Villager;

#define JOB_INFO_VILLAGER_JOB_COUNT 6

class GJobInfo : public GBaseInfo
{
public:
	VILLAGER_JOB     VillagerJobs[JOB_INFO_VILLAGER_JOB_COUNT];
	JOB_ACTIVITY     Activity[SEASON_LAST];
	uint32_t         JobTime;
	uint32_t         InJobSpiralArea;
	uint32_t         NurtureValue;
	float            LookForJobLocationMaxDistance;
	uint32_t         MaxLookForsPerTurn;
	EFFECT_INFO      NurtureEffect;
	EFFECT_INFO      HarvestEffect;
	TOWN_DESIRE_INFO SatisfyWhichTownDesire;

	// Static data

	// BW1W120 00d19cc8
	static GJobInfo InfoList[JOB_INFO_LAST];

	// Override methods

	// BW1W120 005e16c0 BW1M119 011083e0
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = JOB_INFO_LAST;
		return InfoList;
	}

	// Static methods

	// BW1W120 inlined BW1M119 011081e0
	static GJobInfo* GetInfo() { return InfoList; }

	// Non-virtual methods

	// BW1W120 005e1740 BW1M119 01108170
	uint32_t GetJobActivity() const;
#ifndef VERSION_BW1W100
	// BW1W120 005e1760 BW1M119 null
	uint32_t GetJobTime(const Villager* villager) const;
#endif

	// TODO(#377): The original declared this class in Job.h.
	INFO_DATA_BLOCK(VillagerJobs, SatisfyWhichTownDesire)
	INFO_ROOT_LOADERS(15, "Job.h")
};

static_assert(sizeof(GJobInfo) == 0x58, "Data type is of wrong size");

#endif /* BW1_DECOMP_JOB_INFO_INCLUDED_H */
