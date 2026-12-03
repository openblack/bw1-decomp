#ifndef BW1_DECOMP_CREATURE_INFO_INCLUDED_H
#define BW1_DECOMP_CREATURE_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/CreatureEnum.h> /* For CREATURE_TYPE_LAST, THING_TO_LOOK_AT_TYPE_LAST */

#include "LivingInfo.h"  /* For struct GLivingInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;

class CreatureInfo : public GLivingInfo
{
public:
	uint32_t CreatureType; /* 0x1f4 */
	float    field_0x1f8;
	float    StartSize;             /* 0x1fc */
	float    StartFatness;          /* 0x200 */
	float    StartEnergy;           /* 0x204 */
	float    Warmth;                /* 0x208 */
	float    PreferredTemperature;  /* 0x20c */
	uint32_t SecondsPerAgeIncrease; /* 0x210 */
	float    GrowthTime;            /* 0x214 */
	float    field_0x218;
	float    StarvingEnergy;           /* 0x21c */
	float    ExhaustionIncrease;       /* 0x220 */
	float    DehydrationTime;          /* 0x224 */
	float    StrengthDecay;            /* 0x228 */
	float    CarryingStrengthGainTime; /* 0x22c */
	float    EnergyLoss;               /* 0x230 */
	float    FatnessLoss;              /* 0x234 */
	float    FoodEnergyGain;           /* 0x238 */
	float    RestLifeGain;             /* 0x23c */
	float    RestExhaustionLoss;       /* 0x240 */
	float    field_0x244[0x3];
	float    KnackeredSpeed; /* 0x250 */
	float    WalkSpeed;      /* 0x254 */
	float    RunSpeed;       /* 0x258 */
	float    LookTurnRate;   /* 0x25c */
	float    field_0x260[0x2];
	uint32_t field_0x268;
	uint32_t field_0x26c;
	uint32_t field_0x270;
	float    MinDesireLevel;
	float    field_0x278;
	float    MinDesireIncreaseTime;
	float    MaxDesireIncreaseTime;
	uint32_t field_0x284;
	float    field_0x288[0x2];
	float    ObservedActionIncreaseTimeScale; /* 0x290 */
	float    SpellChantsPerEnergy;            /* 0x294 */
	float    MinSpellCastingEnergy;           /* 0x298 */
	float    field_0x29c;
	float    WatchingFeedback;
	float    MinFeedback;
	uint32_t ActionNoveltyTurns;
	float    field_0x2ac[0x6];
	float    DistancePriorityRange;
	float    CarriedObjectDistancePriority;
	float    field_0x2cc;
	float    MaxDesireLevelFeedbackScale;
	float    field_0x2d4[0x2];
	float    SecondsBeforeReactingToSameCreatureAgain;
	float    field_0x2e0[0x2];
	float    RunAwayDistance;
	float    LookSideToSideMaxAngle;
	float    LookSideToSideSpeed;
	float    LookPitchStart;
	float    LookPitchMax;
	float    LookPitchSpeed;
	float    RunAwayLookDuration;
	float    RunAwayLookAwayDuration;
	float    LookTowardsMaxDistance;
	float    ProblemHelpIntervalSeconds;
	float    field_0x310;
	float    TutorialHelpIntervalSeconds;
	float    EnergyHelpThreshold[2];
	float    LifeHelpThreshold[2];
	float    ExhaustionHelpThreshold[2];
	float    DehydrationHelpThreshold[2];
	float    EmpathySourceIncrease; /* 0x338 */
	float    field_0x33c[0x2];
	uint32_t field_0x344;
	float    MaxAlignmentChangePerGameTurn;
	float    field_0x34c;
	float    InnateNiceness; /* 0x350 */
	float    InnateAggression;
	float    InnateLethargy;
	float    InnateFriendliness;
	float    InnateCommunicativeness; /* 0x360 */
	float    InnateExtroversion;
	float    InterestInThingToLookAt[THING_TO_LOOK_AT_TYPE_LAST];
	float    SleepTimeScale;
	float    FoodSizeScale; /* 0x378 */
	float    TimesToSeeBeforeLearntScale;
	float    PooPerFood;
	float    AlignmentChangeScale; /* 0x384 */
	float    ImpressiveSizeBonus;
	float    ImpressiveSizeScale;
	float    SpellChantSizeScale;

	// TODO(#377): The original declared this class in Creature.h.
	// Out of line: LoadBinary at 0042e6c0, Load at 0042e620.
	INFO_DATA_BLOCK(CreatureType, SpellChantSizeScale)
	INFO_DERIVED_LOADERS(160, "Creature.h", GLivingInfo)

	// Override methods

	// BW1W120 00472c80 BW1M119 011d9dd0
	virtual ~CreatureInfo();
	// BW1W120 00472c10 BW1M119 011e9f90
	virtual GBaseInfo* GetBaseInfo(uint32_t& param_1);

	// BW1W120 00477dd0 BW1M119 inlined
	float GetObservedActionIncreaseTimeDivisor(CREATURE_DESIRES desire) const;

	// Static data

	// BW1W120 00c60460
	static CreatureInfo Infos[CREATURE_TYPE_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 011e9e60
	static CreatureInfo* GetInfo() { return Infos; }
};

#endif /* BW1_DECOMP_CREATURE_INFO_INCLUDED_H */
