#ifndef BW1_DECOMP_SPELL_STORM_AND_TORNADO_INCLUDED_H
#define BW1_DECOMP_SPELL_STORM_AND_TORNADO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHListHead.h> /* For struct LHListHead */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "Spell.h" /* For struct Spell */

// Forward Declares

class Base;
class GJPSysInterface;
class GMagicStormAndTornadoInfo;
class GameThing;
class Reaction;
struct MapCoords;
struct PSysProcessInfo;
struct SpellCastData;

class SpellStormAndTornado : public Spell
{
public:
	// BW1W120 0072dcc0 BW1M119 01536ae0
	static void CreatePuttingOutFireReactionAtPosIfNecessary(MapCoords& pos);

	// BW1W120 00da07f8
	static LHListHead<SpellStormAndTornado> StormsAndTornados;

	GJPSysInterface*                 ParticleSystem;
	Reaction*                        PuttingOutFireReaction;
	LHListNode<SpellStormAndTornado> next;

	// Override methods

	// BW1W120 0072da20 BW1M119 01537090
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0072d940 BW1M119 01536930
	virtual SpellStormAndTornado* IsSpellStormAndTornado() { return this; }
	// BW1W120 0072d950 BW1M119 01536980
	virtual float Get2DRadius() { return GetSpellMagnitude(); }
	// BW1W120 0072d960 BW1M119 015369e0
	virtual float GetRadius() { return Get2DRadius(); }
	// BW1W120 0072d970 BW1M119 01536a50
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPELL_STORM_AND_TORNADO; }
	// BW1W120 0072db90 BW1M119 01536c80
	virtual uint32_t Process();
	// BW1W120 0072d980 BW1M119 01536a90
	virtual char* GetDebugText() { return "SpellStormAndTornado:"; }
	// BW1W120 0072dca0 BW1M119 01536c00
	virtual void Draw();
	// BW1W120 0072daa0 BW1M119 01536f30
	virtual bool32_t InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
	                             const PSysProcessInfo& process_info);
	// BW1W120 0072db50 BW1M119 01536e80
	virtual float CalculateCostToMaintain();

	// BW1W120 0072d9c0 BW1M119 01537440
	SpellStormAndTornado(MAGIC_TYPE type, GameThing* creator);
	// BW1W120 0072d900 BW1M119 01537510
	SpellStormAndTornado();

	// BW1W120 0072da10 BW1M119 inlined
	void SetToZero();
	// BW1W120 0072db80 BW1M119 01536e30
	GMagicStormAndTornadoInfo* GetMagicInfo() const;
};
#ifdef VERSION_BW1WCI
static_assert(sizeof(SpellStormAndTornado) == 0xfc, "Data type is of wrong size");
#else
static_assert(sizeof(SpellStormAndTornado) == 0xf8, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_SPELL_STORM_AND_TORNADO_INCLUDED_H */
