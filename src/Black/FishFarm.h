#ifndef BW1_DECOMP_FISH_FARM_INCLUDED_H
#define BW1_DECOMP_FISH_FARM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h>                        /* For enum RESOURCE_TYPE */
#include <re_common.h>                          /* For bool32_t */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For struct LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>   /* For struct LHListNode */

#include "LHPTR.h"         /* For class LHPTR */
#include "MultiMapFixed.h" /* For struct MultiMapFixed */
#include "Object.h"        /* For enum FOOD_TYPE */
#include "Villager.h"      /* For struct Villager */

#define FISH_FARM_RADIUS              5.0f
#define FISH_FARM_SHORE_DIRECTIONS    32
#define FISH_FARM_SHORE_RADIUS_STEP   2.0f
#define FISH_FARM_SHORE_RADIUS_MAX    50.0f
#define FISH_FARM_SHORE_WATER_REPEATS 2

// Forward Declares

class Villager;
class Base;
struct ControlHandUpdateInfo;
class Creature;
class FishRush;
class GFishFarmInfo;
class GInterfaceStatus;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class LHOSFile;
struct MapCell;
struct MapCoords;
class Object;
class PlannedMultiMapFixed;
class Town;

class FishFarm : public MultiMapFixed
{
public:
	LHListNode<FishFarm>    next;
	LHLinkedList<Villager*> villagers;
	FishRush*               Rush;
	LHPTR<Town>             town;
	float                   field_0x90;
	float                   FoodAmount;

	// BW1W120 0052c450 BW1M119 010df950
	virtual Town* GetTown() { return town.Get(); }
#ifdef VERSION_BW1WCI
	// BW1WCI 00541270 BW1MCI119 010f3770
	virtual void SetTown(Town* town) { this->town = town; }
#endif
	// BW1W120 0052c460 BW1M119 010e29e0
	virtual bool32_t CreatureMustAvoid(Creature* creature) { return false; }
	// BW1W120 0052c470 BW1M119 010e1630
	virtual float Get2DRadius() { return FISH_FARM_RADIUS; }
	// BW1W120 0052c480 BW1M119 010e2a30
	virtual float GetMeshRadius() const { return FISH_FARM_RADIUS; }
	// BW1W120 0052c490 BW1M119 010e2a70
	virtual MapCoords GetArrivePos() { return Pos; }
	// BW1W120 0052c4b0 BW1M119 010e2b10
	virtual bool InteractsWithPhysicsObjects() { return false; }
	// BW1W120 0052c4c0 BW1M119 010e2b60
	virtual PlannedMultiMapFixed* ConvertToPlanned() { return NULL; }
	// BW1W120 0052c4d0 BW1M119 010e2ba0
	virtual uint32_t GetCreatureBeliefType() { return CREATURE_BELIEF_TYPE_FIELD; }
	// BW1W120 0052c4e0 BW1M119 010e2be0
	virtual bool32_t CanBePoodOn(Creature* creature) { return false; }
	// BW1W120 0052c4f0 BW1M119 010e2c20
	virtual bool32_t CanBePickedUpByCreature(Creature* creature) { return false; }
	// BW1W120 0052c500 BW1M119 010e2c70
	virtual bool32_t CanBeStompedOnByCreature(Creature* creature) { return false; }
	// BW1W120 0052c510 BW1M119 010e2cc0
	virtual bool32_t CanBeGivenToVillager(Creature* creature) { return false; }
	// BW1W120 0052c520 BW1M119 010e2d10
	virtual bool32_t CanBePutInAStoragePit(Creature* creature) { return false; }
	// BW1W120 0052c530 BW1M119 010e2d60
	virtual bool32_t CanBeDestroyedByStoning(Creature* creature) { return false; }
	// BW1W120 0052c540 BW1M119 010e2db0
	virtual bool32_t CanBeExaminedByCreature(Creature* creature) { return false; }
	// BW1W120 0052c550 BW1M119 010e2e00
	virtual bool32_t CanBeEatenByCreature(Creature* creature) { return true; }
	// BW1W120 0052c560 BW1M119 010e2e50
	virtual bool32_t CanBeSleptNextToByCreature(Creature* creature) { return false; }
	// BW1W120 0052c570 BW1M119 010e2ea0
	virtual bool32_t IsBeingBuilt(Creature* creature) { return false; }
	// BW1W120 0052c580 BW1M119 010e2ee0
	virtual bool32_t NeedsRepair(Creature* creature) { return false; }
	// BW1W120 0052c590 BW1M119 010e2f20
	virtual bool32_t IsLockedInInteract() { return true; }
	// BW1W120 0052c5a0 BW1M119 010e2f60
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PILE_FISH_FARM; }
	// BW1W120 0052c5b0 BW1M119 010e2fa0
	virtual char* GetDebugText() { return "FishFarm:"; }

	// BW1W120 0052c5f0 BW1M119 010e25a0
	virtual ~FishFarm();
	// BW1W120 0052c690 BW1M119 010e2530
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0052c850 BW1M119 010e1670
	virtual GPlayer* GetPlayer();
	// BW1W120 0052cf20 BW1M119 010e09f0
	virtual uint32_t RemoveResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool* poisoned);
	// BW1W120 0052d4f0 BW1M119 010dfcb0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0052d3b0 BW1M119 010dff40
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0052c980 BW1M119 010e1390
	virtual bool32_t IsObjectInMap();
	// BW1W120 0052cad0 BW1M119 0109c180
	virtual Object* GetMapChild(const MapCell& cell);
	// BW1W120 0052cb70 BW1M119 010e0ef0
	virtual void SetMapChild(Object* child, MapCell* cell);
	// BW1W120 0052ca10 BW1M119 010e12e0
	virtual void InsertMapObject();
	// BW1W120 0052ca70 BW1M119 010e1230
	virtual void RemoveMapObject();
	// BW1W120 0052d130 BW1M119 01061af0
	virtual uint32_t Process();
	// BW1W120 0052c830 BW1M119 010285d0
	virtual void Draw();
	// BW1W120 0052d720 BW1M119 010dfa20
	virtual uint32_t GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager);
	// BW1W120 0052c840 BW1M119 010e1710
	virtual float GetHeightForHandAboveInteractObject();
	// BW1W120 0052cc10 BW1M119 010e0ae0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 0052d1e0 BW1M119 01064e40
	virtual float GetFoodValue(FOOD_TYPE type);
	// BW1W120 0052d760 BW1M119 010df980
	virtual RESOURCE_TYPE GetResourceType();
	// BW1W120 0052d750 BW1M119 010df9c0
	virtual bool32_t ValidForLockedSelectProcess(GInterfaceStatus* status);
	// BW1W120 0052d770 BW1M119 010df6c0
	virtual bool32_t NetworkFriendlyStartLockedSelect(GInterfaceStatus* status);
	// BW1W120 0052d880 BW1M119 010df660
	virtual bool32_t NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info);
	// BW1W120 0052d890 BW1M119 010df610
	virtual bool32_t NetworkUnfriendlyEndLockedSelect();
	// BW1W120 0052d8a0 BW1M119 010df4f0
	virtual bool32_t NetworkFriendlyEndLockedSelect(GInterfaceStatus* status);
	// BW1W120 0052d670 BW1M119 010dfc00
	virtual bool32_t ValidForPlaceInHand(GInterfaceStatus* status);
	// BW1W120 0052d6b0 BW1M119 010dfaf0
	virtual bool32_t InterfaceSetInMagicHand(GInterfaceStatus* status);
	// BW1W120 0052d950 BW1M119 010df200
	virtual uint32_t ProcessInInteract(GInterfaceStatus* status);
	// BW1W120 0052cf90 BW1M119 010e0750
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* origin);
	// BW1W120 0052cf40 BW1M119 010e0950
	virtual MapCoords GetDoorPos();

	// Static methods

	// BW1W120 0052d360 BW1M119 010e01a0
	static FishFarm* FindClosestFishFarm(const MapCoords& pos, float max_distance);
	// BW1W120 0052cf60 BW1M119 null
	static bool32_t IsFishFarmAtPos(const MapCoords& pos);
	// BW1W120 0052cf80 BW1M119 null
	static FishFarm* GetFishFarmAtPos(const MapCoords& pos);

	// Non-virtual methods
	// BW1W120 0052d250 BW1M119 010e0400
	void AddFisherman(Villager* villager);
	// BW1W120 0052d240 BW1M119 010e04e0
	float GetPercentFull();
	// BW1W120 0052c870 BW1M119 010e14d0
	MapCoords GetRandomFishFarmPos();

	// BW1W120 0052c6b0 BW1M119 010e1980
	void DeleteDependancys();
	// BW1W120 0052d290 BW1M119 010a19c0
	void RemoveFisherman(Villager* villager);
	// BW1W120 0052d2f0 BW1M119 010e0270
	uint32_t GetDesireToBeFished();
	// BW1W120 0052ced0 BW1M119 inlined
	uint32_t RemoveFood(int amount);
	// BW1W120 0052d0e0 BW1M119 null
	float GetFoodValueForVillager(Villager* villager);
	// BW1W120 0052d0f0 BW1M119 null
	float GetWoodValueForVillager(Villager* villager);
	// BW1W120 0052d230 BW1M119 inlined
	int GetNumFishermenSpaces();
	// BW1W120 0052d940 BW1M119 inlined
	uint32_t GetHandPotInfoType() const;

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	FishFarm() {}
	// BW1W120 0052c360 BW1M119 010e26d0
	FishFarm(const MapCoords& coords, const GFishFarmInfo* info, Town* town);

	// BW1W120 0052c7b0 BW1M119 010e1820
	static FishFarm* Create(const MapCoords& coords, const GFishFarmInfo* info, Town* town);
	// BW1W120 0052c940 BW1M119 01007120
	bool32_t GetNextPos(MapCoords& pos, unsigned long& index);
};

#endif /* BW1_DECOMP_FISH_FARM_INCLUDED_H */
