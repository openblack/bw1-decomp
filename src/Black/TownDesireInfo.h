#ifndef BW1_DECOMP_TOWN_DESIRE_INFO_INCLUDED_H
#define BW1_DECOMP_TOWN_DESIRE_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/AllMeshes.h>     /* For enum MESH_LIST */
#include <chlasm/Enum.h>          /* For enum VILLAGER_BASIC_INFO */
#include <chlasm/HelpTextEnums.h> /* For enum HELP_TEXT */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */
#include "TownDesire.h"  /* For class TownDesire */

// Forward Declares

class Base;
class GPrayerIconInfo;
class DesireFunctions;

class GTownDesireInfo : public GBaseInfo
{
public:
	GPrayerIconInfo*    AssociatedPrayerSite; /* 0x10 */
	float               ShowsAfterPercent;
	float               DesireTriggersVillagerAction;
	float               DesireTriggersVillagerEmergencyAction;
	VILLAGER_BASIC_INFO AssociatedVillagerBirth[0x3]; /* 0x20 */
	MESH_LIST           WorshipSiteMesh;
	int                 WorshipSiteSlot; /* 0x30 */
	float               WorshipSiteScale;
	float               DesireToBeliefScale;
	float               DesireAffectsBeliefAfter;
	float               DesireBuildWonderReducer; /* 0x40 */
	float               DesireValueGreaterCausesDecayInBelief;
	float               DesireToBeliefThresholdDecay;
	float               DesireAffectsAlignmentAfter;
	float               HowImportantDesireIsToAlignment; /* 0x50 */
	uint32_t            MaxTimeForAlignmentChange;
	float               TribeMultiplier[0x9];
	HELP_TEXT           HelpStartEnum; /* 0x7c */
	HELP_TEXT           HelpEndEnum;   /* 0x80 */
	HELP_TEXT           HelpStatEnum;
	uint32_t            HelpMessage;
	uint32_t            HelpCondition;

	// Static data

	// BW1W120 00da2930
	static GTownDesireInfo InfoList[TOWN_DESIRE_INFO_LAST];

	// Override methods

	// BW1W120 00744b20 BW1M119 015681c0
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count);

	// Static methods

	// BW1W120 inlined BW1M119 01568120
	static GTownDesireInfo* GetInfo() { return InfoList; }

	// Non-virtual methods

	// BW1W120 00746580 BW1M119 010612e0
	DesireFunctions* GetDesireFunctions() const;

	// TODO(#377): The original declared this class in TownDesire.h.
	INFO_DATA_BLOCK(AssociatedPrayerSite, HelpCondition)
	INFO_ROOT_LOADERS(46, "TownDesire.h")
};

#ifndef VERSION_BW1W100
// BW1W120 007465b0 BW1M119 null
TOWN_DESIRE_INFO& operator++(TOWN_DESIRE_INFO& desire);
// BW1W120 007465c0 BW1M119 null
TOWN_DESIRE_INFO& operator++(TOWN_DESIRE_INFO& desire, int);
#endif

// BW1W120 inlined BW1M119 inlined
inline float GetTotalRawDesire(TownDesire& desire, TOWN_DESIRE_INFO type)
{
	return desire.RawDesire[type] + desire.DesireBoost[type] + desire.DesireCheat[type];
}

#endif /* BW1_DECOMP_TOWN_DESIRE_INFO_INCLUDED_H */
