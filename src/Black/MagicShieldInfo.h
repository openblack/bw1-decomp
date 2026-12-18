#ifndef BW1_DECOMP_MAGIC_SHIELD_INFO_INCLUDED_H
#define BW1_DECOMP_MAGIC_SHIELD_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "MagicRadiusSpellInfo.h" /* For struct GMagicRadiusSpellInfo */

// Forward Declares

class Base;
class GameThing;
class Spell;

class GMagicShieldInfo : public GMagicRadiusSpellInfo
{
public:
	float PhysicalShieldImpactCost;        /* 0x64 */
	float PhysicalShieldBaseHeight;        /* 0x68 */
	float PhysicalShieldHeightPerScale;    /* 0x6c */
	float PhysicalShieldBobHeightPerScale; /* 0x70 */

	// Override methods

	// BW1W120 005fba70 BW1M119 013b6b20
	virtual Spell* AllocSpell(GameThing* caster) const;

	// Non-virtual methods

	// Out of line: LoadBinary at 0042d990, Load at 0042d8f0.
	INFO_DATA_BLOCK(PhysicalShieldImpactCost, PhysicalShieldBobHeightPerScale)
	INFO_DERIVED_LOADERS(17, "MagicShieldInfo.h", GMagicRadiusSpellInfo)
};
static_assert(sizeof(GMagicShieldInfo) == 0x74, "Data type is of wrong size");

#endif /* BW1_DECOMP_MAGIC_SHIELD_INFO_INCLUDED_H */
