#ifndef BW1_DECOMP_MAGIC_EFFECT_INFO_INCLUDED_H
#define BW1_DECOMP_MAGIC_EFFECT_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum CREATURE_DESIRES, MAGIC_TYPE_LAST */

#include <chlasm/HelpTextEnums.h> /* For enum HELP_TEXT */

#include "EffectInfo.h"  /* For struct GEffectInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;
class GPlayer;

class GMagicEffectInfo : public GEffectInfo
{
public:
	char             name[0x30]; /* 0x34 */
	uint32_t         field_0x64;
	uint32_t         field_0x68;
	float            TimerWhenCreatureCasting;
	uint32_t         field_0x70;
	float            Life;
	float            CostToCreate;
	float            CostPerEvent;
	float            CostToMaintain;
	float            StruckSpellCostMultiplier;
	bool32_t         CostDividedByTribalPower;
	bool32_t         CreatesReactionOnCast;
	bool32_t         CreatesReactionOnEvent;
	REACTION         ReactionType;
	CREATURE_DESIRES PerceivedPlayerDesire;
	uint32_t         field_0x9c;
	TOWN_DESIRE_INFO PerceivedPlayerTownDesire;
	uint32_t         field_0xa4;
	float            field_0xa8;
	float            field_0xac;
	float            field_0xb0;
	float            field_0xb4;
	float            field_0xb8;
	float            field_0xbc;
	float            field_0xc0;
	float            ImpressiveMultiplier;
	float            Impressiveness;
	uint32_t         field_0xcc;
	uint32_t         field_0xd0;
	uint32_t         field_0xd4;
	uint32_t         field_0xd8;
	uint32_t         field_0xdc;
	uint32_t         field_0xe0;
	uint32_t         field_0xe4;
	uint32_t         field_0xe8;
	uint32_t         field_0xec;
	uint32_t         field_0xf0;
	uint32_t         field_0xf4;
	HELP_TEXT        HelpEnum;
	HELP_TEXT        LastHelpEnum;
	uint32_t         NearlyLearntHelpText;
	uint32_t         LearntHelpText;
#ifdef VERSION_BW1WCI
	uint32_t field_0x108;
#endif
	uint32_t FOVHelpMessageSet;
	uint32_t FOVHelpCondition;
	uint32_t ToolTip;
	float    field_0x114;
	float    field_0x118;

	// Override methods

	// BW1W120 00524e30 BW1M119 010d0e50
	virtual GBaseInfo* GetBaseInfo(uint32_t& param_1);

	// Static data

	// BW1W120 00cc6630
	static GMagicEffectInfo Infos[MAGIC_TYPE_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 010d0ba0
	static GMagicEffectInfo* GetInfo() { return Infos; }

	// BW1W120 005fb6a0 BW1M119 013b5b30
	float GetTribalPower(GPlayer* player) const;
	// BW1W120 005fb710 BW1M119 013b5a30
	TRIBE_TYPE GetTribalPowerTribe(GPlayer* player) const;

	// Out of line: LoadBinary at 0042d5e0, Load at 0042d570.
	INFO_DATA_BLOCK(name, field_0x118)
	INFO_DERIVED_LOADERS(38, "Effect.h", GEffectInfo)
};
#ifdef VERSION_BW1WCI
static_assert(sizeof(GMagicEffectInfo) == 0x120, "Data type is of wrong size");
#else
static_assert(sizeof(GMagicEffectInfo) == 0x11c, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_MAGIC_EFFECT_INFO_INCLUDED_H */
