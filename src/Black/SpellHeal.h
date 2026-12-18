#ifndef BW1_DECOMP_SPELL_HEAL_INCLUDED_H
#define BW1_DECOMP_SPELL_HEAL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "Spell.h" /* For struct Spell */

// Forward Declares

class Base;
class GMagicHealInfo;
class GameThing;
struct MapCoords;
struct PSysProcessInfo;
struct SpellCastData;

class SpellHeal : public Spell
{
public:
	// Override methods

	// BW1W120 0055d1a0 BW1M119 0153c8e0
	virtual char* GetDebugText() { return "SpellHeal:"; }
	// BW1W120 0055d190 BW1M119 0153c8a0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPELL_HEAL; }
	// BW1W120 0072d870 BW1M119 015375d0
	virtual bool32_t InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
	                             const PSysProcessInfo& process_info);

	// BW1W120 inlined BW1M119 inlined
	SpellHeal(MAGIC_TYPE type, GameThing* creator) : Spell(type, creator) {}
	// BW1W120 inlined BW1M119 inlined
	SpellHeal() {}

	// BW1W120 0072d860 BW1M119 inlined
	GMagicHealInfo* GetMagicInfo() const;
};

#endif /* BW1_DECOMP_SPELL_HEAL_INCLUDED_H */
