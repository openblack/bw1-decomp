#ifndef BW1_DECOMP_SPELL_WITH_OBJECTS_INCLUDED_H
#define BW1_DECOMP_SPELL_WITH_OBJECTS_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For LHLinkedList */

#include "Spell.h" /* For struct Spell */

// Forward Declares

class Base;
class GameOSFile;
class GameThing;
class Object;

class SpellWithObjects : public Spell
{
public:
	LHLinkedList<Object*> Objects;

	// Override methods

	// BW1W120 00720fd0 BW1M119 0151ea10
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0055cf70 BW1M119 01521560
	virtual char* GetDebugText() { return "SpellWithObjects:"; }
	// BW1W120 007210f0 BW1M119 0151e710
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 007211d0 BW1M119 0151e540
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055cf60 BW1M119 01521520
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPELL_WITH_OBJECTS; }
	// BW1W120 007212f0 BW1M119 0151e450
	virtual uint32_t ProcessSpellSeed();
	// BW1W120 00721290 BW1M119 0151e4b0
	virtual uint32_t Process();
	// BW1W120 00721300 BW1M119 0151e390
	virtual void CloseDown();
	// BW1W120 0055cf50 BW1M119 013b9a60
	virtual bool GetSetObjectsDyingOnCloseDown() { return true; }

	// BW1W120 00721040 BW1M119 0151e900
	bool32_t ProcessSpellObjectsAndRemoveToBeDeleted();
	// BW1W120 007212c0 BW1M119 null
	float GetImpressivePower();

	// BW1W120 0055cf30 BW1M119 01310d00
	SpellWithObjects() {}
	// BW1W120 inlined BW1M119 013b9890
	SpellWithObjects(MAGIC_TYPE type, GameThing* creator) : Spell(type, creator) {}
};

#endif /* BW1_DECOMP_SPELL_WITH_OBJECTS_INCLUDED_H */
