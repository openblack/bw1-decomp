#ifndef BW1_DECOMP_SPELL_CREATURE_INCLUDED_H
#define BW1_DECOMP_SPELL_CREATURE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "LHPTR.h" /* For class LHPTR */
#include "Spell.h" /* For struct Spell */

// Forward Declares

class Base;
class Creature;
class GameOSFile;
class GameThing;
class GMagicCreatureSpellInfo;
class Object;
struct PSysProcessInfo;
struct SpellCastData;

class SpellCreature : public Spell
{
public:
	LHPTR<Creature> CreatureCastOn; /* 0xec */
	bool            HandPourStarted;

	// Override methods

	// BW1W120 00722210 BW1M119 015216c0
	virtual SpellCreature* IsSpellCreature() { return this; }
	// BW1W120 00722220 BW1M119 01521700
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPELL_CREATURE; }
	// BW1W120 00722230 BW1M119 01521740
	virtual char* GetDebugText() { return "SpellCreature:"; }
	// BW1W120 00722520 BW1M119 01521870
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00722590 BW1M119 01521780
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00722490 BW1M119 01521a70
	virtual uint32_t ProcessSpellSeed();
	// BW1W120 007222c0 BW1M119 01521f40
	virtual Creature* GetCreatureCastOn();
	// BW1W120 00722380 BW1M119 01521c60
	virtual uint32_t Process();
	// BW1W120 007224f0 BW1M119 01521a20
	virtual void CloseDown();
	// BW1W120 007222d0 BW1M119 01521d90
	virtual bool32_t InitWithObject(GameThing* caster, Object* object, SpellCastData* cast_data,
	                                const PSysProcessInfo& process_info);

	// BW1W120 007221e0 BW1M119 01522010
	SpellCreature();
	// BW1W120 00722270 BW1M119 01521f80
	SpellCreature(MAGIC_TYPE type, GameThing* caster);

	// BW1W120 007222b0 BW1M119 inlined
	void SetToZero();
	// BW1W120 00722400 BW1M119 01521b60
	void PossiblyStartHandPour();
	// BW1W120 00722500 BW1M119 015219d0
	const GMagicCreatureSpellInfo* GetMagicInfo() const;
	// BW1W120 00722510 BW1M119 01521960
	float GetMaxDirnChangeWhenCtrCasting();
};
#ifdef VERSION_BW1WCI
static_assert(sizeof(SpellCreature) == 0xf8, "Data type is of wrong size");
#else
static_assert(sizeof(SpellCreature) == 0xf4, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_SPELL_CREATURE_INCLUDED_H */
