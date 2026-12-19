#ifndef BW1_DECOMP_STORAGE_PIT_INCLUDED_H
#define BW1_DECOMP_STORAGE_PIT_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h>                             /* For enum RESOURCE_TYPE */
#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For enum LH3DObject__ObjectType */

#include "Abode.h" /* For struct Abode */

// Forward Declares

class Base;
class Creature;
class GInterfaceStatus;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct MapCoords;
class MultiMapFixed;
class Object;
class PhysicsObject;
class PileFood;
class PileResource;
class PileWood;
class PotStructure;
class Villager;

#define MAX_FOOD_PILES 1
#define MAX_WOOD_PILES 5

#define TOWN_DESIRE_FLAG_SPECIAL_POS_FIRST 12
#define STORAGE_PIT_MAX_PILE_DISTANCE      9999999.0f

class StoragePit : public Abode
{
public:
	PileFood* FoodPiles[MAX_FOOD_PILES]; /* 0xc4 */
	PileWood* WoodPiles[MAX_WOOD_PILES]; /* 0xc8 */

	// Override methods

	// BW1W120 00732c00 BW1M119 0115b6a0
	virtual ~StoragePit();
	// BW1W120 00732c10 BW1M119 0115b630
	virtual void Delete();
	// BW1W120 00732c30 BW1M119 0115b4d0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00732f60 BW1M119 01003d50
	virtual uint32_t AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
	                             const MapCoords* coords, int from_other_player);
	// BW1W120 007332a0 BW1M119 0115a790
	virtual uint32_t RemoveResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool* poisoned);
	// BW1W120 0055cd40 BW1M119 01159850
	virtual char* GetDebugText() { return "StoragePit:"; }
	// BW1W120 00733920 BW1M119 01159b00
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 007338d0 BW1M119 01159ba0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055cd30 BW1M119 01159810
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_STORAGE_PIT; }
	// BW1W120 0055ccb0 BW1M119 01007ec0
	virtual MapCoords GetArrivePos() { return GetDoorPos(); }
	// BW1W120 0055ccf0 BW1M119 011596e0
	virtual bool32_t IsCastShadowAtNight() { return false; }
	// BW1W120 0055cd10 BW1M119 01159770
	virtual bool32_t CanBeEatenByCreature(Creature* creature) { return true; }
	// BW1W120 0055cd00 BW1M119 01159720
	virtual bool32_t CanActAsAContainer(Creature* creature) { return true; }
	// BW1W120 004e4b50 BW1M119 015ebd20
	virtual bool32_t CanHaveMagicFoodCastOnMe(Creature* creature);
	// BW1W120 004e4b70 BW1M119 015ebc50
	virtual bool32_t CanHaveMagicWoodCastOnMe(Creature* creature);
	// BW1W120 004e4990 BW1M119 015ec370
	virtual bool32_t IsStoragePit(Creature* creature);
	// BW1W120 004e4d90 BW1M119 015eb560
	virtual bool32_t IsStoragePitWithFoodInIt(Creature* creature);
	// BW1W120 004e49a0 BW1M119 015ec280
	virtual bool32_t IsStoragePitBelongingToAnotherPlayer(Creature* creature);
	// BW1W120 004e49e0 BW1M119 015ec1a0
	virtual bool32_t IsStoragePitBelongingToMyPlayer(Creature* creature);
	// BW1W120 007336b0 BW1M119 0115a140
	virtual bool IsPoisoned();
	// BW1W120 00519350 BW1M119 0101d500
	virtual void Draw();
	// BW1W120 00733a20 BW1M119 01159890
	virtual uint32_t GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager);
	// BW1W120 00732e80 BW1M119 0115b080
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 0055ccd0 BW1M119 01159650
	virtual LH3DObject::ObjectType Get3DType() { return LH3DObject::MORPHABLE; }
	// BW1W120 0055cd20 BW1M119 011597c0
	virtual bool32_t IsResourceStore(RESOURCE_TYPE type) { return true; }
	// BW1W120 00733750 BW1M119 01159ed0
	virtual bool32_t DeleteObjectAndTakeResource(Object* object, GInterfaceStatus* status);
	// BW1W120 00733810 BW1M119 01159c40
	virtual bool32_t DoCreatureMimicAfterAddingResource(RESOURCE_TYPE type, GInterfaceStatus& status);
	// BW1W120 007335f0 BW1M119 0115a1f0
	virtual void SetPoisonedResource(RESOURCE_TYPE type, int poisoned);
	// BW1W120 007335d0 BW1M119 0115a370
	virtual void SetPoisoned(bool32_t poisoned);
	// BW1W120 00733730 BW1M119 01159ff0
	virtual void ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage);
	// BW1W120 00733550 BW1M119 0115a3e0
	virtual bool IsPoisonedResource(RESOURCE_TYPE type);
	// BW1W120 00733400 BW1M119 01002830
	virtual MapCoords GetResourceNearestEdge(RESOURCE_TYPE type, Object* object, int index);
	// BW1W120 00733260 BW1M119 0115a910
	virtual int CalulateAmountOverMaximum(RESOURCE_TYPE type);
	// BW1W120 007331d0 BW1M119 0115a9e0
	virtual void RemovePotFromStructure(PotStructure* pot);
	// BW1W120 00732cd0 BW1M119 0115b390
	virtual void DeleteDependancys();
	// BW1W120 00732f30 BW1M119 0115aeb0
	virtual void MakeFunctional();
	// BW1W120 00733960 BW1M119 01159a00
	virtual void StopBeingFunctional(GPlayer* player);
	// BW1W120 007339d0 BW1M119 01159920
	virtual void RestartBeingFunctional();
	// BW1W120 0055cce0 BW1M119 01159690
	virtual bool32_t CausesTownEmergencyIfDamaged() { return true; }

	// BW1W120 inlined BW1M119 inlined
	StoragePit() {}
	// BW1W120 00732b90 BW1M119 inlined
	StoragePit(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale, float food,
	           int wood);

	// Static methods

	// BW1W120 00732d60 BW1M119 0115b120
	static StoragePit* Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
	                          float food, int wood);

	// Non-virtual methods

	// BW1W120 00732ea0 BW1M119 0115af50
	void InitDesireFlags();
#ifndef VERSION_BW1W100
	// BW1W120 00732f20 BW1M119 null
	void Unused(int);
	// BW1W120 007333e0 BW1M119 null
	MapCoords GetResourceArrivePos();
	// BW1W120 00733420 BW1M119 null
	MapCoords GetNearestPilePos(RESOURCE_TYPE type, Object* object);
#endif
	// BW1W120 00733350 BW1M119 0115a5e0
	MapCoords GetResourcePos(RESOURCE_TYPE type, unsigned long index);
	// BW1W120 007336e0 BW1M119 0115a060
	MapCoords GetTownDesireFlagPos(unsigned long index);
	// BW1W120 007337d0 BW1M119 01159e10
	PileResource* GetResourcePile(RESOURCE_TYPE type, unsigned long index);
};

#endif /* BW1_DECOMP_STORAGE_PIT_INCLUDED_H */
