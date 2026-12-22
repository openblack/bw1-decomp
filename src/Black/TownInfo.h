#ifndef BW1_DECOMP_TOWN_INFO_INCLUDED_H
#define BW1_DECOMP_TOWN_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h> /* For VILLAGER_JOB_LAST */

#include "ContainerInfo.h"     /* For struct GContainerInfo */
#include "GameLandConstants.h" /* For GAME_NUM_CAMPAIGN_LANDS */
#include "InfoLoaders.h"       /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;
struct LH3DColor;

class GTownInfo : public GContainerInfo
{
public:
	uint8_t  field_0x14[0x34];
	uint32_t FemalePercentage;
	uint32_t AbodeProcessIntervalInTurns;
	uint32_t MinTurnsBetweenAbodes;
	uint32_t JobWeights[VILLAGER_JOB_LAST];
	uint8_t  field_0x74[0x4];
	float    BaseInfluence;
	uint8_t  field_0x7c[0x20];
	float    InteractionDecrease;
	float    InteractionIncrease;
	uint8_t  field_0xa4[0x8];
	float    FirstAttackAggressorBonus;
	uint8_t  field_0xb0[0x8];
	float    InitialBeliefInNeutralPlayer;
	float    DesireAlignmentScale;
	float    BaseInfluenceByLand[GAME_NUM_CAMPAIGN_LANDS];
	float    SleepDesireThreshold;
	float    DinnerFoodReserveMultiplier;
	float    MinimumWoodReserve;
	float    MaximumWoodReserve;
	float    BuildingsPerWoodReserve;
	float    RelaxationTimeBeforeDusk;
	float    StartingBeliefForCreatedTown;
	int      DefaultVillagerCapacity;
	float    ResourceBeliefMultiplier;
	float    ForeignResourceBeliefMultiplier;
	uint32_t ResourceRemovedRecoveryTurns;
	float    FootballMatchDuration;
	float    FootballBeliefMultiplier;
	float    RepairDesireThreshold;
	uint32_t EmergencyDurationInTurns;
	uint8_t  field_0x114[0x10];
	float    DiscipleMinDesire;
	float    DiscipleMaxDesire;
	uint32_t ArtifactBeliefGiftTurns;
	float    PopulationForUnmodifiedBelief;
	float    MultiplierForBeliefFromVillagersDancingAroundArtifact;
	float    StoragePitGiveAlignment; /* 0x138 */
	float    StoragePitTakeAlignment;
	float    ChillOutRadius;
	float    OutsideHouseDistance;
	float    MaxDistanceThatVillagersWillGoToWorship;
	float    BreederPopulationMargin;
	uint32_t MinAdultsForLosingVillagersHelp;
	float    field_0x154;
	float    VillagerDissatisfactionDivisor;
	float    VillagerUnhappyGuidanceThreshold;
	float    DiscipleAlignmentChange;
	float    ForestSearchDistance;
	uint32_t ShuffleVillagersIntervalInTurns;
	float    SkirmishBeliefSpeedModifier;
	float    LandBeliefSpeedModifier[GAME_NUM_CAMPAIGN_LANDS];
	float    field_0x188;

	// Static data

	// BW1W120 00da2780
	static GTownInfo Definitions[1];

	// Override methods

	// BW1W120 0073fd80 BW1M119 01553de0
	virtual LH3DColor GetDebugColor() const;
	// BW1W120 00738f70 BW1M119 0154f5e0
	virtual GBaseInfo* GetBaseInfo(uint32_t& num_infos)
	{
		num_infos = sizeof(Definitions) / sizeof(Definitions[0]);
		return GetInfo();
	}

	// Static methods

	// BW1W120 inlined BW1M119 01562350
	static GTownInfo* GetInfo() { return Definitions; }

	// TODO(#377): The original declared this class in Town.h.
	INFO_DATA_BLOCK(field_0x14, field_0x188)
	INFO_DERIVED_LOADERS(110, "Town.h", GContainerInfo)
};

#endif /* BW1_DECOMP_TOWN_INFO_INCLUDED_H */
