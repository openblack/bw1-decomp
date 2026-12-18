#ifndef BW1_DECOMP_SPELL_SEED_INCLUDED_H
#define BW1_DECOMP_SPELL_SEED_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h> /* For enum GESTURE_TYPE, enum HOLD_TYPE, enum IMMERSION_EFFECT_TYPE, enum MAGIC_TYPE, enum PARTICLE_TYPE, enum POWER_UP_TYPE, enum SPELL_SEED_TYPE, enum TRIBE_TYPE */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For LHListNode */

#include "LHPTR.h"  /* For LHPTR */
#include "Object.h" /* For struct Object */

// Forward Declares

class Base;
class EffectValues;
class GInterfaceStatus;
class GMagicInfo;
class GPlayer;
class GSpellSeedInfo;
class Game3DObject;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct GestureSystemPacketData;
class Spell;
class LHOSFile;
struct MapCoords;
struct PSysProcessInfo;
struct SpellCastData;
class WorshipSite;
class WorshipSpellIcon;

enum SPELL_SEED_FLAG
{
	SPELL_SEED_FLAG_IN_SPELL_ICON_LIST = 0x1,
	SPELL_SEED_FLAG_DELETE_ON_PLACE_IN_HAND = 0x2,
};

class SpellSeed : public Object
{
public:
	uint8_t                 SpellSeedFlags; /* 0x54 */
	uint8_t                 field_0x55[0x3];
	const GSpellSeedInfo*   SeedInfo; /* 0x58 */
	LHPTR<WorshipSpellIcon> Icon;     /* 0x5c */
	LHPTR<Spell>            SpellLink;
	GInterfaceStatus*       Status;
	LHPTR<GameThing>        Creator;
	POWER_UP_TYPE           PowerUp;                   /* 0x6c */
	bool                    SpellCast;                 /* 0x70 */
	bool                    HasAlreadyBeenLearnedFrom; /* 0x71 */
	bool                    IsOneShotSpell;
	float                   ChantStore; /* 0x74 */
	float                   ChantStoreCopy;
	float                   InitialChants;      /* 0x7c */
	int                     MaxObjectsToCreate; /* 0x80 */
	float                   InitialAge;         /* 0x84 */
	float                   DurationMultiplier; /* 0x88 */
	float                   PSysPower;          /* 0x8c */
	bool                    DrawnInHand;        /* 0x90 */
	uint8_t                 field_0x91[0x3];
	long                    HandFrames;
	MAGIC_TYPE              CastMagicType; /* 0x98 */
	LHListNode<SpellSeed>   next;          /* 0x9c */

	// BW1W120 00728280 BW1M119 01534b90
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00727f50 BW1M119 015353b0
	virtual SpellSeed* IsSpellSeed() { return this; }
	// BW1W120 00727f60 BW1M119 015353e0
	virtual bool32_t HandShouldFeelWithMeshIntersect() { return false; }
	// BW1W120 00727f70 BW1M119 01535430
	virtual uint32_t GetCreatureBeliefType() { return CREATURE_BELIEF_TYPE_SPELL_SEED; }
	// BW1W120 00727f80 BW1M119 01535470
	virtual uint32_t GetOrigin() { return OBJECT_ORIGIN_MAGIC; }
	// BW1W120 00727f90 BW1M119 015354b0
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* origin) { return 0; }
	// BW1W120 00727fa0 BW1M119 01535500
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPELL_SEED; }
	// BW1W120 00727fb0 BW1M119 01535540
	virtual char* GetDebugText() { return "SpellSeed:"; }
	// BW1W120 00729fb0 BW1M119 01530530
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00729ca0 BW1M119 01530a30
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 007298b0 BW1M119 01531840
	virtual float GetPower() const;
	// BW1W120 007298f0 BW1M119 01531800
	virtual float GetPSysPower() const;
	// BW1W120 00728a00 BW1M119 01533790
	virtual WorshipSite* GetWorshipSite();
	// BW1W120 00729c90 BW1M119 01530f80
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 00728f30 BW1M119 01532c20
	virtual void InsertMapObject();
	// BW1W120 00728f40 BW1M119 01532be0
	virtual void RemoveMapObject();
	// BW1W120 00728680 BW1M119 01534080
	virtual HOLD_TYPE GetHoldType();
	// BW1W120 00728640 BW1M119 015341c0
	virtual float GetHoldRadius();
	// BW1W120 00728660 BW1M119 01534150
	virtual float GetHoldLoweringMultiplier();
	// BW1W120 00728670 BW1M119 015340f0
	virtual float GetHoldYRotate();
	// BW1W120 00729850 BW1M119 01531a10
	virtual MESH_LIST GetMesh() const;
	// BW1W120 00518710 BW1M119 010cc360
	virtual void Draw();
	// BW1W120 005190a0 BW1M119 010cb620
	virtual void DrawOutOfMap(bool selectable);
	// BW1W120 00728600 BW1M119 015342c0
	virtual bool IsG3DObjectDrawnInHand();
	// BW1W120 00728360 BW1M119 015346f0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 00728580 BW1M119 015343a0
	virtual bool32_t ValidForPlaceInHand(GInterfaceStatus* status);
	// BW1W120 00728810 BW1M119 015339f0
	virtual bool32_t InterfaceSetInMagicHand(GInterfaceStatus* status);
	// BW1W120 00728940 BW1M119 015338d0
	virtual bool32_t InterfaceSetOutMagicHand(GInterfaceStatus* status);
	// BW1W120 00728760 BW1M119 01533cf0
	virtual bool32_t ValidToRemoveFromHand(GInterfaceStatus* status, const MapCoords& coords);
	// BW1W120 00728f00 BW1M119 01532c60
	virtual uint32_t RemoveFromHand(GInterfaceStatus* status, const MapCoords& coords);
	// BW1W120 007286d0 BW1M119 01533ed0
	virtual uint32_t ValidToApplyThisToObject(GInterfaceStatus* status, Object* object);
	// BW1W120 00728d10 BW1M119 01532f20
	virtual uint32_t ApplyThisToObject(GInterfaceStatus* status, Object* object, GestureSystemPacketData* packet);
	// BW1W120 00728720 BW1M119 01533e00
	virtual uint32_t ValidToApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords);
	// BW1W120 00728e20 BW1M119 01532dd0
	virtual uint32_t ApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords,
	                                     GestureSystemPacketData* packet);
	// BW1W120 00728750 BW1M119 01533d80
	virtual uint32_t ValidForLockedApplyProcess(GInterfaceStatus* status);
	// BW1W120 00728eb0 BW1M119 01532d00
	virtual uint32_t ApplyUnlockProcess(GInterfaceStatus* status);
	// BW1W120 007286a0 BW1M119 01534030
	virtual uint32_t IsInterfacePowerUpWhenInHand() const;
	// BW1W120 007286b0 BW1M119 01533fc0
	virtual uint32_t ApplyOnlyAfterRecSystem();
	// BW1W120 0072acd0 BW1M119 0152ebf0
	virtual uint32_t ThrowObjectFromHand(GInterfaceStatus* status, bool32_t dont_replant);
	// BW1W120 00728f50 BW1M119 01532b90
	virtual bool32_t IsEffectReceiver(EffectValues* values);
	// BW1W120 00728570 BW1M119 015344a0
	virtual bool InteractsWithPhysicsObjects();
	// BW1W120 00729930 BW1M119 01531560
	virtual uint32_t ProcessInHand();
	// BW1W120 0072a2d0 BW1M119 015304c0
	virtual IMMERSION_EFFECT_TYPE GetInHandImmersionTexture();

	// BW1W120 00727f20 BW1M119 01535290
	SpellSeed();
	// BW1W120 007280a0 BW1M119 01534f40
	SpellSeed(const MapCoords& coords, const GSpellSeedInfo* info, GInterfaceStatus* status, POWER_UP_TYPE power_up,
	          float scale);
	// BW1W120 00727ff0 BW1M119 01535110
	SpellSeed(const MapCoords& coords, WorshipSpellIcon* icon, GInterfaceStatus* status, POWER_UP_TYPE power_up,
	          float scale);

	// Non-virtual methods

	// BW1W120 00728200 BW1M119 01534c10
	void ClearSpellLink();
	// BW1W120 00728140 BW1M119 01534eb0
	void SetToZero();
	// BW1W120 007281c0 BW1M119 01534de0
	void RemoveFromSpellIcon();
	// BW1W120 007281d0 BW1M119 01534d70
	void ClearSpellIconLink();
	// BW1W120 00729800 BW1M119 01531b60
	GPlayer* GetPlayer() const;
	// BW1W120 00729810 BW1M119 01531b20
	GInterfaceStatus* GetInterfaceStatus();
	// BW1W120 00729a50 BW1M119 inlined
	float SetChantStore(float amount);
	// BW1W120 inlined BW1M119 015311e0
	float GetChantStore() const { return ChantStore; }
	// BW1W120 00729a70 BW1M119 01531480
	SPELL_SEED_TYPE GetSeedType() const;
	// BW1W120 00729860 BW1M119 01531970
	float GetChantNeededForSpellSeed(POWER_UP_TYPE power_up);
	// BW1W120 00729890 BW1M119 015318e0
	float GetChantRequiredForSpellSeed(POWER_UP_TYPE power_up);
	// BW1W120 00729900 BW1M119 015317a0
	void SetWaitBeforeActive(bool wait);
	// BW1W120 00729a30 BW1M119 015314e0
	float AddToChantStore(float amount);
	// BW1W120 007289c0 BW1M119 01533820
	uint32_t ApplyToWorshipSite(WorshipSite* site);
	// BW1W120 00729a80 BW1M119 015313b0
	uint32_t ApplyToWorshipSite();
	// BW1W120 00729150 BW1M119 01532630
	bool32_t CanCast(const MapCoords& coords, GPlayer* player) const;
	// BW1W120 00729190 BW1M119 01532450
	bool32_t CanCast(Object* object, GPlayer* player) const;
	// BW1W120 00728a20 BW1M119 015336e0
	bool32_t ValidToApplyToMagicFireBall(GPlayer* player, Object* object) const;
	// BW1W120 00729b30 BW1M119 01530fd0
	void SetPowerUp(POWER_UP_TYPE power_up);
	// BW1W120 inlined BW1M119 01509390
	float GetDurationMultiplier() { return DurationMultiplier; }

	// Static methods

	// BW1W120 00728450 BW1M119 015344f0
	static void ReplaceMeshGivenSeedType(SPELL_SEED_TYPE type, Game3DObject* object, GPlayer* player);
	// BW1W120 007282a0 BW1M119 01534a60
	static SpellSeed* Create(const MapCoords& coords, WorshipSpellIcon* icon, GInterfaceStatus* status,
	                         POWER_UP_TYPE power_up, float power);
	// BW1W120 00728300 BW1M119 01534940
	static SpellSeed* Create(const MapCoords& coords, const GSpellSeedInfo* info, GInterfaceStatus* status,
	                         POWER_UP_TYPE power_up, float power);

	// Non-virtual methods

	// BW1W120 007290e0 BW1M119 01532850
	GSpellSeedInfo* GetSpellSeedInfo() const;
	// BW1W120 007290f0 BW1M119 015327e0
	GMagicInfo* GetMagicInfo() const;
	// BW1W120 007285e0 BW1M119 01534330
	PARTICLE_TYPE GetInHandParticleType() const;
	// BW1W120 00728620 BW1M119 01534250
	bool IsDrawAtGraspPos();
	// BW1W120 007281a0 BW1M119 01534e60
	void SetSpell(Spell* spell);
	// BW1W120 007281f0 BW1M119 01534d10
	bool32_t IsThisSeedDeletedOnceCast();
	// BW1W120 00728780 BW1M119 01533be0
	bool32_t StoreChantsAndAgeFromSpell();
	// BW1W120 00728a50 BW1M119 01533590
	bool32_t ValidToApplyToWorshipSite(GPlayer* player, Object* object) const;
	// BW1W120 00728ae0 BW1M119 015334d0
	bool32_t ApplyToMagicFireBall(GPlayer* player, Object* object);
	// BW1W120 00728b30 BW1M119 015332b0
	uint32_t ApplyToWorshipSite(GPlayer* player, Object* object);
	// BW1W120 00728c50 BW1M119 inlined
	bool32_t ValidToApplyToSpellDispenser(GPlayer* player, Object* object) const;
	// BW1W120 00728c80 BW1M119 01533160
	bool32_t ApplyToSpellDispenser(GPlayer* player, Object* object);
	// BW1W120 00728f70 BW1M119 01532ac0
	bool32_t ProcessFromSpell();
	// BW1W120 00728fc0 BW1M119 015329e0
	bool IsDrawFromSpell();
	// BW1W120 00729020 BW1M119 01532890
	void DrawFromSpell();
	// BW1W120 00729110 BW1M119 015327a0
	GameThing* GetCreator() const;
	// BW1W120 00729120 BW1M119 015326f0
	bool32_t CanCastAtPosition(const MapCoords& coords) const;
	// BW1W120 00729260 BW1M119 015320d0
	void DoPostCastThings(const MapCoords& coords, Spell* spell);
	// BW1W120 00729460 BW1M119 01531f70
	void DoPreCastThings(const GMagicInfo* info, PSysProcessInfo* process_info, SpellCastData* cast_data);
	// BW1W120 00729520 BW1M119 01531da0
	bool32_t Cast(const MapCoords& coords, Spell** spell, GestureSystemPacketData* packet);
	// BW1W120 00729690 BW1M119 01531bd0
	bool32_t Cast(Object* object, Spell** spell, GestureSystemPacketData* packet);
	// BW1W120 00729820 BW1M119 01531ac0
	bool32_t IsSpellCastInHand() const;
	// BW1W120 00729840 BW1M119 01531a60
	bool32_t IsSpellKeptInHand() const;
	// BW1W120 00729ac0 BW1M119 01531350
	GESTURE_TYPE GetCastGesture() const;
	// BW1W120 00729ad0 BW1M119 015312c0
	TRIBE_TYPE GetTribalPowerTribe() const;
	// BW1W120 00729af0 BW1M119 01531220
	bool32_t GestureWillCast(uint8_t gesture) const;
	// BW1W120 00729c40 BW1M119 inlined
	void PlayPowerUpSound(POWER_UP_TYPE power_up);
	// BW1W120 00728f60 BW1M119 null
	float ApplyEffect(EffectValues& values);
};

#endif /* BW1_DECOMP_SPELL_SEED_INCLUDED_H */
