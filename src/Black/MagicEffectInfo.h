#ifndef BW1_DECOMP_MAGIC_EFFECT_INFO_INCLUDED_H
#define BW1_DECOMP_MAGIC_EFFECT_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum CREATURE_DESIRES, MAGIC_TYPE_LAST */

#include <chlasm/HelpTextEnums.h> /* For enum HELP_TEXT */

#include "EffectInfo.h" /* For struct GEffectInfo */
#include "HelpSystemTypes.h"
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;
class GPlayer;

class GMagicEffectInfo : public GEffectInfo
{
public:
	char                    name[0x30]; /* 0x34 */
	float                   TimerWhenOneShot;
	float                   TimerWhenPlayerCasting;
	float                   TimerWhenCreatureCasting;
	float                   TimerWhenComputerPlayerCasting;
	float                   Life;
	float                   CostToCreate;
	float                   CostPerEvent;
	float                   CostPerGameTurn;
	float                   CostPerShieldCollision;
	bool32_t                DivideCostsByTribalPower;
	bool32_t                CreateReactionOnCast;
	bool32_t                CreateReactionOnEvent;
	REACTION                ReactionType;
	CREATURE_DESIRES        PerceivedPlayerDesire;
	CREATURE_DESIRES        SecondPerceivedPlayerDesire;
	TOWN_DESIRE_INFO        TownDesireBeingHelped;
	float                   AggressiveRangeMin;
	float                   AggressiveRangeMax;
	float                   CalculatedCostForOneTurn;
	float                   CostForOneAppliedEffect;
	float                   GameTurnsToCreateForOneVillager;
	float                   TempNumVillagers;
	float                   CostForTempVillagers;
	float                   CostInRealTimeToCreate;
	float                   ImpressiveValue;
	float                   Impressiveness;
	bool32_t                UsesTribalPower[TRIBE_TYPE_LAST];
	uint32_t                field_0xf0;
	uint32_t                field_0xf4;
	HELP_TEXT               HelpEnum;
	HELP_TEXT               HelpEndEnum;
	uint32_t                NearlyLearntHelpText;
	uint32_t                LearntHelpText;
	HELP_SYSTEM_MESSAGE_SET HelpMessage;
	HELP_SYSTEM_CONDITION   HelpCondition;
	HELP_TEXT               ToolTip;
	float                   AggressiveAttackValue;
	float                   ComputerCastDuration;
#ifdef VERSION_BW1WCI
	uint32_t field_0x11c;
#endif

	// Override methods

	// BW1W120 00524e30 BW1M119 010d0e50
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count);

	// BW1W120 005fb6a0 BW1M119 013b5b30
	float GetTribalPower(GPlayer* player) const;
	// BW1W120 005fb710 BW1M119 013b5a30
	TRIBE_TYPE GetTribalPowerTribe(GPlayer* player) const;

	// Static data

	// BW1W120 00cc6630
	static GMagicEffectInfo Infos[MAGIC_TYPE_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 010d0ba0
	static GMagicEffectInfo* GetInfo() { return Infos; }

	// Out of line: LoadBinary at 0042d5e0, Load at 0042d570.
#ifdef VERSION_BW1WCI
	INFO_DATA_BLOCK(name, field_0x11c)
#else
	INFO_DATA_BLOCK(name, ComputerCastDuration)
#endif
	INFO_DERIVED_LOADERS(38, "Effect.h", GEffectInfo)
};
#ifdef VERSION_BW1WCI
static_assert(sizeof(GMagicEffectInfo) == 0x120, "Data type is of wrong size");
#else
static_assert(sizeof(GMagicEffectInfo) == 0x11c, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_MAGIC_EFFECT_INFO_INCLUDED_H */
