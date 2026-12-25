#ifndef BW1_DECOMP_SPELL_SHIELD_INCLUDED_H
#define BW1_DECOMP_SPELL_SHIELD_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHListHead.h>   /* For struct LHListHead */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>   /* For struct LHListNode */

#include "SpellWithObjects.h" /* For struct SpellWithObjects */

#define SHIELD_REACTION_EXTRA_RADIUS           30.0f
#define SHIELD_NEAREST_TOWN_DISTANCE           500.0f
#define SHIELD_DESTROYED_IMPRESSIVE_MULTIPLIER 4.0f

// Forward Declares

class Base;
class GMagicShieldInfo;
class GameThingWithPos;
class InfluenceRing;
class Town;
class Villager;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class Living;
struct MapCoords;
struct PSysProcessInfo;
class Reaction;
class Spell;
struct SpellCastData;

enum SHIELD_TYPE
{
	SHIELD_TYPE_PHYSICAL = 1,
	SHIELD_TYPE_MAGIC = 2,
};

class SpellShield : public SpellWithObjects
{
public:
	// BW1W120 0072ba00 BW1M119 0153b560
	static Spell* IsPointInAShield(const MapCoords& pos, SHIELD_TYPE type);
	// BW1W120 0072b990 BW1M119 0100f6e0
	static bool IsThingShieldedFromReactionInitiator(GameThingWithPos* thing, GameThingWithPos* initiator);

	// BW1W120 00da07f0
	static LHListHead<SpellShield> Shields;

	Reaction*                    StruckReaction;
	Reaction*                    ShieldReaction;
	Town*                        NearestTown;
	LHListNode<SpellShield>      next;
	LHLinkedList<InfluenceRing*> InfluenceRings;

	// Override methods

	// BW1W120 0072b500 BW1M119 0153bfd0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0072b430 BW1M119 0153cde0
	virtual SpellShield* IsSpellShield() { return this; }
	// BW1W120 0072b440 BW1M119 0153acc0
	virtual float Get2DRadius() { return GetSpellMagnitude(); }
	// BW1W120 0072b450 BW1M119 0153ac60
	virtual float GetRadius() { return Get2DRadius(); }
	// BW1W120 0072bb40 BW1M119 0153af90
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0072bc40 BW1M119 0153ad10
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0072b460 BW1M119 0153ce20
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPELL_SHIELD; }
	// BW1W120 0072ba80 BW1M119 0153b430
	virtual float GetImpressiveValue(Living* living, Reaction* reaction);
	// BW1W120 0072b470 BW1M119 0153ce60
	virtual char* GetDebugText() { return "SpellShield:"; }
	// BW1W120 0072b780 BW1M119 0153bbe0
	virtual void UpdateStruckReaction();
	// BW1W120 0072b7c0 BW1M119 0153bb40
	virtual void SetUpDestroyedReaction();
	// BW1W120 0072b750 BW1M119 0153bc90
	virtual uint32_t Process();
	// BW1W120 0072b840 BW1M119 0153ba00
	virtual void CloseDown();
	// BW1W120 0072b5f0 BW1M119 0153bd20
	virtual bool32_t InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
	                             const PSysProcessInfo& process_info);
	// BW1W120 0072b7f0 BW1M119 0153baa0
	virtual float CalculateCostToMaintain();

	// BW1W120 0072b4b0 BW1M119 0153c500
	SpellShield(MAGIC_TYPE type, GameThing* creator);
	// BW1W120 0072b3f0 BW1M119 0153c6b0
	SpellShield();

	// Non-virtual methods

	// BW1W120 0072b3c0 BW1M119 0153c760
	void SetToZero();
	// BW1W120 0072b820 BW1M119 0153ba50
	GMagicShieldInfo* GetMagicInfo() const;
	// BW1W120 0072b830 BW1M119 inlined
	float PayForDamage(float cost);
	// BW1W120 0072bb00 BW1M119 0153b3b0
	void AddVillagerToShieldReaction(Villager* villager);
	// BW1W120 inlined BW1M119 01593dd0
	Reaction* GetShieldReaction() { return ShieldReaction; }
	// BW1W120 0072bd20 BW1M119 0153abb0
	bool32_t IsUnder(MapCoords& pos, float extra_distance);
};

#ifdef VERSION_BW1WCI
static_assert(sizeof(SpellShield) == 0x110, "Data type is of wrong size");
#else
static_assert(sizeof(SpellShield) == 0x10c, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_SPELL_SHIELD_INCLUDED_H */
