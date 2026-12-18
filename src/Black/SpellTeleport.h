#ifndef BW1_DECOMP_SPELL_TELEPORT_INCLUDED_H
#define BW1_DECOMP_SPELL_TELEPORT_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "SpellWithObjects.h" /* For struct SpellWithObjects */

// Forward Declares

class Base;
class GameThing;
struct MapCoords;
struct PSysProcessInfo;
class Spell;
struct SpellCastData;

class SpellTeleport : public SpellWithObjects
{
public:
	// Override methods

	// BW1W120 0055d860 BW1M119 013b9a20
	virtual char* GetDebugText() { return "SpellTeleport:"; }
	// BW1W120 0055d850 BW1M119 013b99e0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPELL_TELEPORT; }
	// BW1W120 005fbeb0 BW1M119 013b94a0
	virtual bool32_t InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
	                             const PSysProcessInfo& process_info);

	// BW1W120 inlined BW1M119 inlined
	SpellTeleport() {}
};

#endif /* BW1_DECOMP_SPELL_TELEPORT_INCLUDED_H */
