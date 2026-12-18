#ifndef BW1_DECOMP_MAGIC_INFO_INCLUDED_H
#define BW1_DECOMP_MAGIC_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/AllMeshes.h>
#include <chlasm/Enum.h> /* For enum GESTURE_TYPE, enum MAGIC_TYPE, enum POWER_UP_TYPE, enum SPELL_SEED_TYPE */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK, INFO_ROOT_LOADERS */

// Forward Declares

class Base;
class GameThing;
class GMagicCreatureSpellInfo;
class GMagicEffectInfo;
class GPlayer;
class GSpellSeedInfo;
class Object;
class Spell;
struct MapCoords;
struct PSysProcessInfo;
struct SpellCastData;

class GMagicInfo : public GBaseInfo
{
public:
	MAGIC_TYPE            MagicType;
	IMMERSION_EFFECT_TYPE ImmersionEffectType;
	bool32_t              StopImmersion;
	float                 PerceivedPower;
	PARTICLE_TYPE         ParticleType;
	IMPRESSIVE_TYPE       ImpressiveType;
	SPELL_SEED_TYPE       SpellSeedType;
	GESTURE_TYPE          GestureType;
	POWER_UP_TYPE         PowerUpType;
	CAST_RULE_TYPE        CastRule;
	bool32_t              SpellSeedDrawnInHand;
	bool32_t              CanReclaimShortfall;
	bool32_t              CreatureCastsFromAbove;
	bool32_t              OneOffSpellIsPlayful;
	bool32_t              OneOffSpellIsAggressive;
	bool32_t              OneOffSpellIsCompassionate;
	bool32_t              OneOffSpellIsToRestoreHealth;
	PARTICLE_TYPE         InHandParticleType;

	// Out of line: LoadBinary at 0042d6b0, Load at 0042d670.
	INFO_DATA_BLOCK(MagicType, InHandParticleType)
	INFO_ROOT_LOADERS(37, "MagicInfo.h")

	// Override methods

	// BW1W120 0042d700 BW1M119 011a1280
	virtual GBaseInfo* GetBaseInfo(uint32_t& num_infos)
	{
		num_infos = MAGIC_TYPE_LAST;
		return Infos[0];
	}

	// Virtual methods

	// BW1W120 005fb420 BW1M119 013b6200
	virtual bool32_t CanCast(const MapCoords& coords, GameThing* caster) const;
	// BW1W120 005fb430 BW1M119 013b6190
	virtual bool32_t CanCast(Object* object, GameThing* caster) const;
	// BW1W120 005fb450 BW1M119 013b60c0
	virtual Spell* AllocSpell(GameThing* caster) const;
	// BW1W120 005fb780 BW1M119 013b5990
	virtual const GMagicCreatureSpellInfo* AsMagicCreatureSpellInfo() const;
	// BW1W120 005fb790 BW1M119 013b59e0
	virtual GMagicCreatureSpellInfo* AsMagicCreatureSpellInfo();

	// Static methods

	// BW1W120 005fb3b0 BW1M119 013b6320
	static MAGIC_TYPE GetInfoFromText(const char* text);
	// BW1W120 inlined BW1M119 01504d50
	static GMagicInfo** GetInfo() { return Infos; }

	// Static members

	// BW1W120 00d37d10
	static GMagicInfo* Infos[MAGIC_TYPE_LAST];

	// Non-virtual methods

	// BW1W120 005fb3f0 BW1M119 013b62c0
	const char* GetMagicInfoText() const;
	// BW1W120 005fb400 BW1M119 013b6250
	GSpellSeedInfo* GetSpellSeedInfo() const;
	// BW1W120 005fb490 BW1M119 013b5f80
	bool32_t Cast(const MapCoords& coords, GameThing* creator, SpellCastData* data, Spell** spell,
	              const PSysProcessInfo& info) const;
	// BW1W120 005fb520 BW1M119 013b5e00
	bool32_t Cast(Object* object, GameThing* creator, SpellCastData* data, Spell** spell,
	              const PSysProcessInfo& info) const;
	// BW1W120 005fb680 BW1M119 013b5c30
	GMagicEffectInfo* GetMagicEffectInfo() const;
	// BW1W120 005fb760 BW1M119 null
	GMagicEffectInfo* GetEffectInfo() const;
	// BW1W120 005fb7a0 BW1M119 013b5920
	float GetTimerWhenPlayerCasting() const;
	// BW1W120 005fb7b0 BW1M119 013b58b0
	float GetTimerWhenCreatureCasting() const;
	// BW1W120 005fb7c0 BW1M119 null
	float GetTimerWhenOneShot() const;
	// BW1W120 005fb7d0 BW1M119 013b5840
	float GetTimerWhenComputerPlayerCasting() const;
	// BW1W120 005fb7e0 BW1M119 013b57f0
	bool IsCreatureCastsFromAbove() const;
	// BW1W120 005fb7f0 BW1M119 null
	MESH_LIST GetSpellSeedMesh() const;
	// BW1W120 005fb800 BW1M119 013b5790
	float GetCreateCost() const;
	// BW1W120 inlined BW1M119 013b4610
	MAGIC_TYPE GetMagicType() const { return MagicType; }
	// BW1W120 005fb5d0 BW1M119 013b5ca0
	bool32_t IsCastRuleOKAtPos(const MapCoords& pos, GPlayer* player) const;
	// BW1W120 005fb810 BW1M119 013b5720
	bool IsMaintainedSpell() const;
	// BW1W120 005fb830 BW1M119 013b56b0
	float GetChantsRequiredToCreate() const;
	// BW1W120 005fb840 BW1M119 null
	float GetAggressiveRangeFactor(float distance) const;
};
static_assert(sizeof(GMagicInfo) == 0x58, "Data type is of wrong size");

#endif /* BW1_DECOMP_MAGIC_INFO_INCLUDED_H */
