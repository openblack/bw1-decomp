#ifndef BW1_DECOMP_MAGIC_HEAL_INFO_INCLUDED_H
#define BW1_DECOMP_MAGIC_HEAL_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "MagicInfo.h" /* For struct GMagicInfo */

// Forward Declares

class Base;
class GameThing;
class Spell;
struct MapCoords;

class GMagicHealInfo : public GMagicInfo
{
public:
	float   Radius;     /* 0x58 */
	int32_t MaxTargets; /* 0x5c */

	// Override methods

	// BW1W120 005fbd20 BW1M119 013b65f0
	virtual bool32_t CanCast(const MapCoords& coords, GameThing* caster) const;
	// BW1W120 005fbd40 BW1M119 013b6500
	virtual Spell* AllocSpell(GameThing* caster) const;

	// Non-virtual methods

	// BW1W120 005fbb00 BW1M119 013b6680
	bool32_t FindTargets(const MapCoords& pos, Spell* spell) const;
	// BW1W120 005fbaf0 BW1M119 inlined
	float GetRadius() const;

	// TODO(#377): The original declared this class in MagicShieldInfo.h.
	// Out of line: LoadBinary at 0042dc20, Load at 0042dbb0.
	INFO_DATA_BLOCK(Radius, MaxTargets)
	INFO_DERIVED_LOADERS(40, "MagicShieldInfo.h", GMagicInfo)
};
static_assert(sizeof(GMagicHealInfo) == 0x60, "Data type is of wrong size");

#endif /* BW1_DECOMP_MAGIC_HEAL_INFO_INCLUDED_H */
