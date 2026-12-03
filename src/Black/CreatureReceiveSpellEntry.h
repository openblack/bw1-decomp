#ifndef BW1_DECOMP_CREATURE_RECEIVE_SPELL_ENTRY_INCLUDED_H
#define BW1_DECOMP_CREATURE_RECEIVE_SPELL_ENTRY_INCLUDED_H

#include <assert.h> /* For static_assert */

#include "CreatureReceiveSpell.h" /* For enum CREATURE_SPELL_SUBTYPE, CREATURE_RECEIVE_SPELL_SLOTS */

// Forward Declares

class Creature;

struct CreatureReceiveSpellEntry
{
	CREATURE_SPELL_SUBTYPE SubType;
	void (Creature::*Start)();
	void (Creature::*Transition)();
	void (Creature::*InitialiseFinish)();
	void (Creature::*Finish)();
	void (Creature::*Perform)();
	long Sound;

	// BW1W120 inlined BW1M119 01285b30
	static CreatureReceiveSpellEntry* GetInfo() { return Table; }

	// BW1W120 00be0380
	static CreatureReceiveSpellEntry Table[CREATURE_RECEIVE_SPELL_SLOTS];
};
static_assert(sizeof(CreatureReceiveSpellEntry) == 0x68, "Data type is of wrong size");

#endif /* BW1_DECOMP_CREATURE_RECEIVE_SPELL_ENTRY_INCLUDED_H */
