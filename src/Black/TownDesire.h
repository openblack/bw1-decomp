#ifndef BW1_DECOMP_TOWN_DESIRE_INCLUDED_H
#define BW1_DECOMP_TOWN_DESIRE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h> /* For TOWN_DESIRE_INFO_LAST, enum TOWN_DESIRE_INFO */

#include "Base.h" /* For struct Base */

#define RESOURCE_RATIO_EPSILON        0.0001f
#define LOW_RESOURCE_WARNING_DESIRE   0.95f
#define LOW_RESOURCE_MAXIMUM_STRENGTH 2.0f
#define LOW_FOOD_STRENGTH_OFFSET      0.9f

// Forward Declares

class GTownDesireInfo;
class LHOSFile;
struct MapCoords;
class Town;
class Villager;

struct DesireSort
{
	float                 Modifier;
	float                 Desire;
	enum TOWN_DESIRE_INFO Type;

	// BW1W120 00746570 BW1M119 01080700
	GTownDesireInfo* GetInfo() const;
};

class TownDesire : public Base
{
public:
	float      BaseDesire[TOWN_DESIRE_INFO_LAST];
	float      DesireModifier[TOWN_DESIRE_INFO_LAST];
	float      DesireCheat[TOWN_DESIRE_INFO_LAST];
	float      DesireBoost[TOWN_DESIRE_INFO_LAST];
	float      Desire[TOWN_DESIRE_INFO_LAST];
	uint32_t   LastProcessTurn;
	Town*      town;
	float      OverallDesire;
	float      RawDesire[TOWN_DESIRE_INFO_LAST];
	float      DesireFunctionMinimum[TOWN_DESIRE_INFO_LAST];
	float      DesireFunctionMaximum[TOWN_DESIRE_INFO_LAST];
	float      DesireChange[TOWN_DESIRE_INFO_LAST];
	DesireSort sorts[TOWN_DESIRE_INFO_LAST];
	DesireSort sorts2[TOWN_DESIRE_INFO_LAST];
	long       AlignmentChangeCount[TOWN_DESIRE_INFO_LAST];
	float      PreviousVillagerStateAmount[TOWN_DESIRE_INFO_LAST];
	float      PreviousVillagerStateCount[TOWN_DESIRE_INFO_LAST];
	float      VillagerStateAmount[TOWN_DESIRE_INFO_LAST];
	float      VillagerStateCount[TOWN_DESIRE_INFO_LAST];

	// Override methods

	// BW1W120 00745760 BW1M119 01567d80
	virtual ~TownDesire();

	// Constructors

	// BW1W120 00745710 BW1M119 01567e10
	TownDesire();

	// Non-virtual methods
	// BW1W120 00745780 BW1M119 inlined
	void SetToZero();
	// BW1W120 00745ca0 BW1M119 010613c0
	void ProcessDesire(unsigned long desire);

	// BW1W120 00745770 BW1M119 01567d40
	void Init(Town* town);
	// BW1W120 00746140 BW1M119 01567270
	void SortDesires();
	// BW1W120 00746190 BW1M119 inlined
	void SortRawDesires();
	// BW1W120 007457c0 BW1M119 010732f0
	void LogDesiresForNetworkDebug();
	// BW1W120 00745ae0 BW1M119 0105f590
	void Process();
	// BW1W120 00745d80 BW1M119 0105fde0
	float CallDesireFunction(uint32_t desire);
	// BW1W120 007466d0 BW1M119 01061560
	float GetAlignmentChange();
	// BW1W120 00745ff0 BW1M119 010789f0
	bool32_t CheckVillagerNeededForTownDesire(Villager* villager, float trigger);
	// BW1W120 00745e50 BW1M119 015677d0
	TOWN_DESIRE_INFO GetMostDesired() const;
	// BW1W120 00745f80 BW1M119 0105ff30
	GTownDesireInfo* GetInfo(unsigned long desire) const;
	// Inliner IL size: 51
	// BW1W120 inlined BW1M119 inlined
	float GetTotalDesire(unsigned long desire) { return DesireCheat[desire] + DesireBoost[desire] + Desire[desire]; }
	// BW1W120 007465d0 BW1M119 01566d00
	DesireSort* GetSortedDesire(uint32_t index);
	// BW1W120 00746660 BW1M119 01566c40
	float GetDesireSignificanceToVillager(TOWN_DESIRE_INFO desire);
	// BW1W120 007471c0 BW1M119 015659b0
	uint32_t SaveObject(LHOSFile& file, const MapCoords& offset);
	// BW1W120 00747150 BW1M119 01086730
	float CalculateAverageTownNeeds();
	// BW1W120 00745ea0 BW1M119 01567770
	TOWN_DESIRE_INFO GetMostSignificantRawDesire(float minimum);
	// BW1W120 00745e80 BW1M119 null
	TOWN_DESIRE_INFO GetMostSignificantDesire(float minimum);
	// BW1W120 00745ec0 BW1M119 null
	void ShowDebugText(char* text);
	// BW1W120 00745fa0 BW1M119 null
	bool32_t IsAnyDesireShowing();
	// BW1W120 007461e0 BW1M119 null
	GTownDesireInfo* GetMostSignificantBirthDesire(float minimum);
	// BW1W120 00746220 BW1M119 null
	GTownDesireInfo* GetOtherBirthDesire(VILLAGER_BASIC_INFO excluded);
	// BW1W120 007465f0 BW1M119 null
	float GetBeliefChange(unsigned long desire);
	// BW1W120 007466b0 BW1M119 null
	int IsVillagerJob(unsigned long desire);
	// BW1W120 007468c0 BW1M119 null
	bool32_t HasWorshipSiteSlot(unsigned long desire);
	// BW1W120 007468e0 BW1M119 null
	TOWN_DESIRE_INFO GetMostSignificantWorshipSiteDesire(float& amount);

	// Static methods

	// BW1W120 00746110 BW1M119 0105f520
	static int QSortCompare(const void* a, const void* b);

	// BW1W120 00747270 BW1M119 015658f0
	static int GetDesireFromText(char* text);
	// BW1W120 00746270 BW1M119 0105fd30
	float GetDesireVillagerModification(TOWN_DESIRE_INFO desire);
	// BW1W120 007464f0 BW1M119 0108c210
	float GetTemporaryDesireVillagerModification(TOWN_DESIRE_INFO desire);
};

static_assert(sizeof(TownDesire) == 0x564, "TownDesire size is incorrect");
static_assert(offsetof(TownDesire, RawDesire) == 0x168, "TownDesire::RawDesire offset is incorrect");
static_assert(offsetof(TownDesire, sorts) == 0x278, "TownDesire::sorts offset is incorrect");
static_assert(offsetof(TownDesire, sorts2) == 0x344, "TownDesire::sorts2 offset is incorrect");
static_assert(offsetof(TownDesire, AlignmentChangeCount) == 0x410,
              "TownDesire::AlignmentChangeCount offset is incorrect");
static_assert(offsetof(TownDesire, VillagerStateAmount) == 0x4dc,
              "TownDesire::VillagerStateAmount offset is incorrect");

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

#endif /* BW1_DECOMP_TOWN_DESIRE_INCLUDED_H */
