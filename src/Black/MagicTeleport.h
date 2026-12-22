#ifndef BW1_DECOMP_MAGIC_TELEPORT_INCLUDED_H
#define BW1_DECOMP_MAGIC_TELEPORT_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "LHPTR.h"        /* For class LHPTR */
#include "MobileStatic.h" /* For struct MobileStatic */

#define MAGIC_TELEPORT_SCALE                0.01f
#define MAGIC_TELEPORT_COLLISION_RADIUS     3.0f
#define MAGIC_TELEPORT_FORCED_MIN_SAVING    (-1000000.0f)
#define MAGIC_TELEPORT_KILOMETRES_PER_METRE 0.001f

// Forward Declares

class Base;
class Creature;
class GMobileStaticInfo;
class EffectValues;
class GInterfaceStatus;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class Living;
class Object;
class PSysInterface;
class Reaction;
class SpellTeleport;
class Villager;

struct LivingDestPosPair
{
	Living*   LivingThing;
	MapCoords Pos;

	// BW1W120 inlined BW1M119 inlined
	LivingDestPosPair() : LivingThing(NULL), Pos((unsigned short)0, (unsigned short)0) {}
	// BW1W120 inlined BW1M119 inlined
	LivingDestPosPair(Living* living) : LivingThing(living), Pos((unsigned short)0, (unsigned short)0) {}
	// BW1W120 inlined BW1M119 inlined
	LivingDestPosPair(Living* living, const MapCoords& pos) : LivingThing(living), Pos(pos) {}
	// BW1W120 inlined BW1M119 013b76d0
	bool operator==(const LivingDestPosPair& other) const { return other.LivingThing == LivingThing; }
	// BW1W120 inlined BW1M119 013b8000
	operator bool() const { return LivingThing != NULL; }
};

class MagicTeleport : public MobileStatic
{
public:
	LHListNode<MagicTeleport>       next;
	LHLinkedList<LivingDestPosPair> LivingMapCoordsPairs; /* 0x8c */
	LHPTR<Reaction>                 TeleportReaction;
	PSysInterface*                  PSys;
	LHPTR<SpellTeleport>            Spell;
	LHPTR<GPlayer>                  Player; /* 0xa0 */

	// Override methods

	// BW1W120 005fc100 BW1M119 013b8af0
	virtual ~MagicTeleport();
	// BW1W120 005fc310 BW1M119 013b8630
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 005fc430 BW1M119 013b85f0
	virtual GPlayer* GetPlayer();
	// BW1W120 005fccb0 BW1M119 013b7460
	virtual float Get2DRadius();
	// BW1W120 005fbf50 BW1M119 013b9350
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 005fbfa0 BW1M119 013b92a0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 005fc040 BW1M119 013b6d40
	virtual bool32_t CanBePickedUpByCreature(Creature* creature) { return false; }
	// BW1W120 005fc050 BW1M119 013b6d90
	virtual bool32_t CanBeSetOnFire(Creature* creature) { return false; }
	// BW1W120 005fc060 BW1M119 013b6de0
	virtual bool32_t CanBeStompedOnByCreature(Creature* creature) { return false; }
	// BW1W120 005fc070 BW1M119 013b6e30
	virtual bool32_t CanBeThrownByCreature(Creature* creature) { return false; }
	// BW1W120 005fc080 BW1M119 013b6e80
	virtual bool32_t CanBePutInAStoragePit(Creature* creature) { return false; }
	// BW1W120 005fc090 BW1M119 013b6ed0
	virtual bool32_t CanBeDestroyedByStoning(Creature* creature) { return false; }
	// BW1W120 005fc0a0 BW1M119 013b6f20
	virtual bool32_t CanBeStonedAndEatenByCreature(Creature* creature) { return false; }
	// BW1W120 005fc0b0 BW1M119 013b6f80
	virtual bool32_t CanBeExaminedByCreature(Creature* creature) { return false; }
	// BW1W120 005fc0c0 BW1M119 013b6fd0
	virtual bool32_t CanBeFoughtByCreature(Creature* creature) { return false; }
	// BW1W120 005fc0d0 BW1M119 013b7020
	virtual bool32_t CanActAsAContainer(Creature* creature) { return false; }
	// BW1W120 005fc0e0 BW1M119 013b7070
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_MAGIC_TELEPORT; }
	// BW1W120 005fc0f0 BW1M119 013b70b0
	virtual char* GetDebugText() { return "MagicTeleport:"; }
	// BW1W120 005fc960 BW1M119 013b7860
	virtual void ActualMoveMapObject(const MapCoords& coords);
	// BW1W120 005fccc0 BW1M119 013b7280
	virtual void Draw();
	// BW1W120 005fc260 BW1M119 013b8b80
	virtual void CallVirtualFunctionsForCreation(const MapCoords& param_1);
	// BW1W120 005fc440 BW1M119 013b8540
	virtual bool32_t ValidForPlaceInHand(GInterfaceStatus* status);
	// BW1W120 005fc470 BW1M119 013b8490
	virtual bool32_t InterfaceSetInMagicHand(GInterfaceStatus* status);
	// BW1W120 005fce00 BW1M119 013b7190
	virtual bool32_t IsEffectReceiver(EffectValues* values);
	// BW1W120 005fcde0 BW1M119 013b7230
	virtual bool InteractsWithPhysicsObjects();
	// BW1W120 005fcdf0 BW1M119 013b71e0
	virtual bool32_t CanBecomeAPhysicsObject();
	// BW1W120 005fc4a0 BW1M119 013b8450
	virtual bool32_t IsSolidToNewAbode();

	// BW1W120 005fbff0 BW1M119 013b91f0
	MagicTeleport();
	// BW1W120 005fc130 BW1M119 013b8e60
	MagicTeleport(const MapCoords& pos, SpellTeleport* spell);

	// Non-virtual methods

	// BW1W120 005fc790 BW1M119 013b7950
	int DoTeleport(Living* living, bool force);
	// BW1W120 005fc4f0 BW1M119 013b81d0
	bool32_t ApplyVillagerDirectlyToTeleport(GInterfaceStatus* status, Villager* villager);
	// BW1W120 005fc4b0 BW1M119 013b8340
	bool32_t ValidToApplyVillagerDirectlyToTeleport(GInterfaceStatus* status, Villager* villager);
	// BW1W120 005fc590 BW1M119 013b8050
	bool ShouldLivingThingReact(Living* living);
	// BW1W120 005fc6a0 BW1M119 013b7ca0
	void AddLivingMapCoordsPair(Living* living, const MapCoords& pos);
	// BW1W120 005fcba0 BW1M119 013b74e0
	bool32_t ProcessTeleport();
	// BW1W120 005fc1f0 BW1M119 013b8d30
	static MagicTeleport* Create(const MapCoords& pos, SpellTeleport* spell);
	// BW1W120 005fc420 BW1M119 inlined
	GMobileStaticInfo* GetMobileStaticInfo();
	// BW1W120 005fc1e0 BW1M119 inlined
	void SetToZero();
};

static_assert(sizeof(MagicTeleport) == 0xa4, "Data type is of wrong size");

#endif /* BW1_DECOMP_MAGIC_TELEPORT_INCLUDED_H */
