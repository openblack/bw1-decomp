#ifndef BW1_DECOMP_SPELL_INCLUDED_H
#define BW1_DECOMP_SPELL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t, uintptr_t */

#include <chlasm/Enum.h>                          /* For enum IMPRESSIVE_TYPE, enum MAGIC_TYPE */
#include <chlasm/HelpTextEnums.h>                 /* For enum HELP_TEXT */
#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>     /* For struct LHListNode */

#include "GameThingWithPos.h" /* For struct GameThingWithPos */
#include "LHPTR.h"            /* For class LHPTR */
#include "MapCoords.h"        /* For struct MapCoords */
#include "PSysProcessInfo.h"  /* For struct PSysProcessInfo */

// Forward Declares

class Base;
class EffectValues;
class Creature;
class GInterfaceStatus;
class GMagicEffectInfo;
class GMagicInfo;
class GPlayer;
class GameOSFile;
class GameThing;
class Living;
class Object;
class PSysInterface;
class SpellCreature;
class SpellSeed;
class Reaction;
class SpellSeedGraphic;
class SpellStormAndTornado;
struct SpellEventInfo;
class WorshipSite;

#define SPELL_CAST_NO_TARGET             (-1)
#define SPELL_DEBUG_CATEGORY             7
#define SPELL_SAVE_CHECK_PARTICLE_SYSTEM 0x12c859
#define SPELL_SAVE_CHECK_REACTION        0x2a1c9a
#define SPELL_DEFAULT_MAGNITUDE          40.0f
#define SPELL_SECONDS_PER_MILLISECOND    0.001f
#define SPELL_MINI_MAP_ACTIVITY_MAX      0xff
#define SPELL_MINI_MAP_SIZE              64
#define SPELL_MINI_MAP_CELLS_PER_ENTRY   8
#define SPELL_MINI_MAP_DECAY_STEP        0x20
#define SPELL_MINI_MAP_DECAY_MAX         0x100

struct GestureSystemPacketData;

struct SpellCastData
{
	float Radius;
	float Life;
	float Duration;
	long  Target;
#ifdef VERSION_BW1WCI
	bool32_t CreatesReaction;
#endif

	// BW1W120 0071fa10 BW1M119 015214c0
	SpellCastData(GestureSystemPacketData* data, long target);
	// BW1W120 inlined BW1M119 inlined
	SpellCastData() {}
};

class Spell : public GameThingWithPos
{
public:
	// BW1W120 00d9c370 BW1M119 01b4f490
	static uint8_t MiniMapActivity[SPELL_MINI_MAP_SIZE][SPELL_MINI_MAP_SIZE];
	// BW1W120 00c22570 BW1M119 019b0e98
	static uint32_t MiniMapActivityDecay;

	// BW1W120 00720300 BW1M119 0107fb80
	static void ProcessSpells();
	// BW1W120 007217a0 BW1M119 0151d960
	static Spell* FindSpellWithinRadius(MAGIC_TYPE type, const MapCoords& pos, float radius);
	// BW1W120 00721540 BW1M119 null
	static uint8_t MiniMapActivityGet(uint8_t x, uint8_t z);
	// BW1W120 00721570 BW1M119 0151de00
	static void MiniMapActivitySet(MapCoords pos, uint8_t activity);
	// BW1W120 00721800 BW1M119 null
	static Spell* FindNearestSpellOrShieldWithinRadius(const MapCoords& pos, float radius);
	// BW1W120 007202e0 BW1M119 01520310
	void SetSpellMagnitude(float magnitude);
	// BW1W120 inlined BW1M119 01505670
	GameThing* GetCreator() { return creator.Get(); }
	// BW1W120 007203f0 BW1M119 01020c10
	static void DrawSpells();
	// BW1W120 007215c0 BW1M119 0108f120
	static void ProcessMiniMap();
	// BW1W120 00721480 BW1M119 0100cd40
	static bool SpellsNeedContinualPackets(GInterfaceStatus* status);
	// BW1W120 00721730 BW1M119 0151da60
	void CreatureNoticesPlayerCastingSpell(const MapCoords& pos);
	// BW1W120 00720b20 BW1M119 0151f290
	bool32_t InitialiseDefaultEffectAndPayForIt(EffectValues* values);
	// BW1W120 00720ae0 BW1M119 0151f350
	void InitialiseDefaultEffect(EffectValues* values);
	// BW1W120 00720b70 BW1M119 0151f140
	bool32_t ApplyEffectToSpell(EffectValues* values, Spell* spell);
	// BW1W120 007201f0 BW1M119 015205f0
	void SetInterfaceCasting(GInterfaceStatus* status);
	// BW1W120 00720140 BW1M119 01520890
	void AddTarget(Object* target);
	// BW1W120 00720460 BW1M119 0151ff90
	bool32_t IsCastRuleOKAtPos();
	// BW1W120 0071fcf0 BW1M119 01520fb0
	void SetToZero();
	// BW1W120 00720f90 BW1M119 0151eb00
	void SetInitialAge(float age);
	// BW1W120 00720fa0 BW1M119 0151eac0
	void SetInitialChants(float chants);
	// BW1W120 00720f60 BW1M119 null
	void ScaleLife(float scale);
	// BW1W120 00720fb0 BW1M119 inlined
	float IncreaseLife(float amount);
	// BW1W120 00720fc0 BW1M119 inlined
	float ReduceLife(float amount);
	// BW1W120 007202d0 BW1M119 01520390
	float GetAngularVelocity();

	LHPTR<Reaction> SpellReaction;
	LHPoint         MovementDirection;
	float           Life;
	float           InitialChants;
	bool32_t        ClosedDown;
	bool32_t        MyInterfaceCasting;
	bool32_t        CreatureCasting;
	bool32_t        HumanPlayerCasting;
	float           TimeRemaining;
	float           HandSpellPointAmount;
	float           SpellPointAmount;
	bool            Free;
#ifndef VERSION_BW1WCI
	bool field_0x5d;
#endif
	SpellSeedGraphic* SeedGraphic;
#ifdef VERSION_BW1WCI
	bool32_t CreatesReaction;
#endif
	PSysProcessInfo         ProcessInfo;
	LHPTR<GameThing>        creator;
	LHPTR<GPlayer>          Player;
	LHPTR<GInterfaceStatus> InterfaceStatus;
	LHPTR<SpellSeed>        SpellSeedLink;
	PSysInterface*          ParticleSystem;
	MAGIC_TYPE              magic_type;
	float                   Age;
	float                   SpellMagnitude;
	MapCoords               InitialCastPos;
	MapCoords               SpellCastPos;
	LHPoint                 Velocity;
	float                   StrengthMult;
	LHListNode<Spell>       next;

	// Override methods

	// BW1W120 0071fd90 BW1M119 01520dd0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0055cdf0 BW1M119 010d89a0
	virtual GPlayer* GetPlayer() { return Player.Get(); }
	// BW1W120 0055cdc0 BW1M119 013b9b80
	virtual bool32_t IsFunctional() { return GetLife() != 0.0f && IsAvailable(); }
	// BW1W120 0071faf0 BW1M119 0151c780
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPELL; }
	// BW1W120 0071fb00 BW1M119 0151c7b0
	virtual char* GetDebugText() { return "Spell:"; }
	// BW1W120 0071bc30 BW1M119 015179f0
	virtual uint32_t GetSampleForAttack();
	// BW1W120 00721cd0 BW1M119 0151c7f0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00721930 BW1M119 0151cef0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055cec0 BW1M119 013b9ef0
	virtual uint32_t GetCreatureBeliefType() { return CREATURE_BELIEF_TYPE_SPELL; }
	// BW1W120 0055ceb0 BW1M119 013b9eb0
	virtual uint32_t GetCreatureBeliefListType() { return CREATURE_BELIEF_LIST_TYPE_OBJECT; }
	// BW1W120 0055cef0 BW1M119 013b9fc0
	virtual uint32_t GetOrigin() { return OBJECT_ORIGIN_MAGIC; }
	// BW1W120 0055cdb0 BW1M119 013b9b50
	virtual float GetLife() { return Life; }
	// BW1W120 00721340 BW1M119 0151e340
	virtual void GetMovementDirection(LHPoint* direction);
	// BW1W120 007202b0 BW1M119 01520410
	virtual IMPRESSIVE_TYPE GetImpressiveType();
	// BW1W120 0055cf20 BW1M119 013ba070
	virtual float GetImpressiveIntensity(IMPRESSIVE_TYPE type) { return GetSpellStrength(); }
	// BW1W120 00721630 BW1M119 0151dc80
	virtual float GetImpressiveValue(Living* living, Reaction* reaction);
	// BW1W120 007216d0 BW1M119 0151dc10
	virtual float GetUpdateOfBoredomValue(Reaction* reaction, GameThingWithPos* reactor);
	// BW1W120 0055cee0 BW1M119 013b9f80
	virtual bool32_t IsSuitableForCreatureAction() { return true; }
	// BW1W120 0055ced0 BW1M119 013b9f30
	virtual bool32_t CanBeFrighteningToCreature(Creature* creature) { return true; }
	// BW1W120 00720240 BW1M119 015204d0
	virtual WorshipSite* GetWorshipSite();
	// BW1W120 0055ce50 BW1M119 013b9d40
	virtual bool32_t IsSpell() const { return true; }
	// BW1W120 0055cf00 BW1M119 013b9ff0
	virtual const char* GetText() { return "Spell"; }
	// BW1W120 007218a0 BW1M119 0151d8f0
	virtual HELP_TEXT GetQueryFirstEnumText();
	// BW1W120 007218b0 BW1M119 0151d880
	virtual HELP_TEXT GetQueryLastEnumText();
	// BW1W120 007218c0 BW1M119 0151d810
	virtual uint32_t GetFOVHelpMessageSet();
	// BW1W120 007218d0 BW1M119 0151d7a0
	virtual uint32_t GetFOVHelpCondition();
	// BW1W120 0055cf10 BW1M119 013ba020
	virtual float GetReactionPower() { return GetSpellStrength(); }
	// BW1W120 0055cd80 BW1M119 013b9ab0
	virtual MapCoords GetSpellCastPos() { return SpellCastPos; }
	// BW1W120 00721370 BW1M119 0151e240
	virtual uint32_t ProcessSpellSeed();
	// BW1W120 00720130 BW1M119 01520900
	virtual PARTICLE_TYPE GetParticleType();
	// BW1W120 00721360 BW1M119 0151e2e0
	virtual void DrawSpellSeed();
	// BW1W120 00720430 BW1M119 01520060
	virtual void Draw();
	// BW1W120 007203e0 BW1M119 01520170
	virtual void DebugDraw();
	// BW1W120 007214c0 BW1M119 0151df20
	virtual bool NeedsContinualPackets(GInterfaceStatus* status);
	// BW1W120 0055ce00 BW1M119 013b9c30
	virtual bool HasEnoughChantsAndLifeForRecast() { return true; }
	// BW1W120 0055ce10 BW1M119 013b9c80
	virtual void UpdateStruckReaction() {}
	// BW1W120 0055ce20 BW1M119 013b9cc0
	virtual void SetUpDestroyedReaction() {}
	// BW1W120 0055ce30 BW1M119 013b9d00
	virtual Creature* GetCreatureCastOn() { return NULL; }
	// BW1W120 00720710 BW1M119 0151fb80
	virtual uint32_t Process();
	// BW1W120 00720f40 BW1M119 0151eb40
	virtual bool32_t SpellEvent(const SpellEventInfo& info);
	// BW1W120 0055ce40 BW1M119 01284790
	virtual void CloseDown() { CoreCloseDown(); }
	// BW1W120 0071fe50 BW1M119 01520a30
	virtual bool32_t InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
	                             const PSysProcessInfo& process_info);
	// BW1W120 007200e0 BW1M119 01520950
	virtual bool32_t InitWithObject(GameThing* creator, Object* object, SpellCastData* cast_data,
	                                const PSysProcessInfo& process_info);
	// BW1W120 00720810 BW1M119 0151f980
	virtual float CalculateCostToMaintain();
	// BW1W120 0055ce60 BW1M119 013b9d70
	virtual void AdjustSpellSeedPos(MapCoords* pos) {}
	// BW1W120 0055ce70 BW1M119 013b9db0
	virtual SpellCreature* IsSpellCreature() { return NULL; }
	// BW1W120 0055ce80 BW1M119 013b9df0
	virtual SpellStormAndTornado* IsSpellStormAndTornado() { return NULL; }
	// BW1W120 0055ce90 BW1M119 013b9e30
	virtual void SetMaxObjectsToCreate(int count) {}
	// BW1W120 0055cea0 BW1M119 013b9e70
	virtual int GetMaxObjectsToCreate() { return -1; }

	// Constructors

	// BW1W120 0071fa30 BW1M119 01521370
	Spell();
	// BW1W120 0071fb40 BW1M119 015210d0
	Spell(MAGIC_TYPE type, GameThing* creator);
	// BW1W120 007218e0 BW1M119 0151d760
	GInterfaceStatus* GetInterfaceStatus();
	// BW1W120 007218f0 BW1M119 0151d6e0
	void SetHasAlreadyBeenLearnedFrom(bool learned);
	// BW1W120 00721910 BW1M119 0151d660
	bool GetHasAlreadyBeenLearnedFrom();
	// BW1W120 007201d0 BW1M119 01520760
	GMagicInfo* GetMagicInfo() const;
	// BW1W120 00720730 BW1M119 0151fb10
	GMagicEffectInfo* GetMagicEffectInfo() const;
	// BW1W120 0079ddf0 BW1M119 015aed70
	void CreateSpellSeedGraphic();
	// BW1W120 0079dd20 BW1M119 015af130
	void DeleteSpellSeedGraphic();
	// BW1W120 00720160 BW1M119 01520810
	void CoreCloseDown();
	// BW1W120 00720750 BW1M119 0151f9f0
	float GetSpellStrength();
	// BW1W120 007213b0 BW1M119 0151e1d0
	void ClearSpellSeedLink();
	// BW1W120 007201e0 BW1M119 01520710
	bool32_t NetUnsafeIsMyInterfaceCasting();
	// BW1W120 00720220 BW1M119 015205b0
	bool32_t IsCreatureCasting();
	// BW1W120 00720230 BW1M119 01520570
	bool32_t IsHumanPlayerCasting();
	// BW1W120 00720270 BW1M119 01520470
	bool32_t IsScriptCasting();
	// BW1W120 007202c0 BW1M119 015203d0
	float GetSpellMagnitude();
	// BW1W120 00720390 BW1M119 0108f420
	static void ProcessMaintainRequests();
	// BW1W120 007204d0 BW1M119 0151fd20
	bool32_t ProcessMaintainRequest();
	// BW1W120 00720660 BW1M119 0151fbf0
	float CoreProcess();
	// BW1W120 00720880 BW1M119 0151f7b0
	float GetChantSafetyLevel();
	// BW1W120 00720990 BW1M119 0151f500
	float PayFor(float cost, bool reclaim_all);
	// BW1W120 00720a90 BW1M119 0151f450
	float PayForOneEvent();
	// BW1W120 00720c30 BW1M119 0151ebc0
	bool32_t ApplyDefaultSpellEffect(const SpellEventInfo& info);
	// BW1W120 007213d0 BW1M119 0151e0a0
	void CreateSpellPoint(float amount, int from_hand);
	// BW1W120 007216f0 BW1M119 0151db80
	float GetTribalPower();
	// BW1W120 00721510 BW1M119 0151deb0
	bool32_t IsCastFromHand() const;
	// BW1W120 inlined BW1M119 01509300
	float GetStrengthMult() { return StrengthMult; }
	// BW1W120 inlined BW1M119 inlined
	float GetAge() { return Age; }
	// BW1W120 inlined BW1M119 0128f520
	MAGIC_TYPE GetType() const { return magic_type; }
	// BW1W120 inlined BW1M119 01521f00
	float GetMaxDuration() { return TimeRemaining; }
	// BW1W120 00720190 BW1M119 015207a0
	void CloseParticleSystem();
	// BW1W120 007201b0 BW1M119 null
	void DeleteParticleSystem();
	// BW1W120 00720820 BW1M119 null
	void SetFree(bool free);
	// BW1W120 00721710 BW1M119 null
	TRIBE_TYPE GetTribalPowerTribe();
	// BW1W120 00720830 BW1M119 0151f8c0
	float PayForOneGameTurn();
	// BW1W120 00720910 BW1M119 0151f6e0
	float TryReclaimAnyShortfall();
	// BW1W120 00720970 BW1M119 0151f660
	bool IsCostDividedByTribalPower();
};

#endif /* BW1_DECOMP_SPELL_INCLUDED_H */
