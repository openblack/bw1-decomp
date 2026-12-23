#ifndef BW1_DECOMP_FIELD_INCLUDED_H
#define BW1_DECOMP_FIELD_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h>                        /* For enum RESOURCE_TYPE */
#include <re_common.h>                          /* For bool32_t */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For class LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>   /* For struct LHListNode */

#include "Abode.h"                               /* For struct Abode */
#include <Lionhead/LH3DLib/development/Zoomer.h> /* For struct Zoomer */
#include "LHPTR.h"                               /* For class LHPTR */

// Forward Declares

class Base;
struct ControlHandUpdateInfo;
class Creature;
class EffectValues;
class GAbodeInfo;
class GFieldTypeInfo;
class GInterfaceStatus;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class LHOSFile;
struct MapCoords;
class MultiMapFixed;
class Object;
class Spell;
class SpellWater;
class Town;
class Villager;
class GMobileStaticInfo;

#define FIELD_RADIUS 5.0f
#define FIELD_WIDTH  10.0

enum FIELD_ACTIVITY
{
	FIELD_ACTIVITY_GROWING = 0,
	FIELD_ACTIVITY_PLANTING = 1,
	FIELD_ACTIVITY_HARVESTING = 2,
};

class Field : public Abode
{
public:
	LHListNode<Field>       next;
	bool32_t                CropsCreated;
	uint8_t                 NumCrops;
	float                   Ripeness;
	LHLinkedList<Villager*> Farmers;
	float                   FoodAmount;
	bool                    field_0xe0;
	float                   GrowthTarget;
	Zoomer                  GrowthZoomer;
	LHPTR<Town>             town;
	int                     ProcessOffset;
	const GFieldTypeInfo*   type_info;

	// Override methods

	// BW1W120 00528c80 BW1M119 010d8e10
	virtual MapCoords GetDoorPos();
	// BW1W120 0052a0b0 BW1M119 010d65e0
	virtual bool32_t Built();
	// BW1W120 00527f10 BW1M119 010dab80
	virtual PlannedMultiMapFixed* ConvertToPlanned();
	// BW1W120 00528100 BW1M119 010d9e30
	virtual void DeleteDependancys();
	// BW1W120 00528060 BW1M119 010db120
	virtual bool32_t CanBeHiddenIn();
	// BW1W120 005280f0 BW1M119 010da4d0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00528940 BW1M119 010d94c0
	virtual GPlayer* GetPlayer();
	// BW1W120 00528960 BW1M119 01058a30
	virtual Town* GetTown();
	// BW1W120 00528e80 BW1M119 010d8a50
	virtual float Get2DRadius();
	// BW1W120 00528080 BW1M119 010db190
	virtual char* GetDebugText();
	// BW1W120 00529d60 BW1M119 010d69b0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00529b10 BW1M119 010d6f10
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00528070 BW1M119 010db160
	virtual uint32_t GetSaveType();
	// BW1W120 00529330 BW1M119 010d8300
	virtual MapCoords GetArrivePos();
	// BW1W120 00527f20 BW1M119 010dabc0
	virtual uint32_t GetCreatureBeliefType();
	// BW1W120 0052a000 BW1M119 010d6820
	virtual uint32_t GetOverwriteInteractableToolTip();
	// BW1W120 00527f30 BW1M119 010dac30
	virtual bool32_t IsField(Creature* creature);
	// BW1W120 00527f40 BW1M119 010dac00
	virtual bool32_t IsField();
	// BW1W120 00527fd0 BW1M119 010daf10
	virtual bool32_t CanBeEatenByCreature(Creature* creature);
	// BW1W120 00527fe0 BW1M119 010daf60
	virtual bool32_t CanBeSleptNextToByCreature(Creature* creature);
	// BW1W120 00527f70 BW1M119 010dad30
	virtual bool32_t CanBePickedUpByCreature(Creature* creature);
	// BW1W120 00527f80 BW1M119 010dad80
	virtual bool32_t CanBeStompedOnByCreature(Creature* creature);
	// BW1W120 00527f90 BW1M119 010dadd0
	virtual bool32_t CanBeGivenToVillager(Creature* creature);
	// BW1W120 00527fa0 BW1M119 010dae20
	virtual bool32_t CanBePutInAStoragePit(Creature* creature);
	// BW1W120 00527fb0 BW1M119 010dae70
	virtual bool32_t CanBeDestroyedByStoning(Creature* creature);
	// BW1W120 00527fc0 BW1M119 010daec0
	virtual bool32_t CanBeExaminedByCreature(Creature* creature);
	// BW1W120 00527ff0 BW1M119 010dafb0
	virtual bool32_t IsBeingBuilt(Creature* creature);
	// BW1W120 00528000 BW1M119 010daff0
	virtual bool32_t NeedsRepair(Creature* creature);
	// BW1W120 00527f60 BW1M119 010dacf0
	virtual bool32_t CanBePoodOn(Creature* creature);
	// BW1W120 004e4970 BW1M119 015ec3e0
	virtual bool32_t IsFieldWhichNeedsWatering(Creature* creature);
	// BW1W120 004e4930 BW1M119 015ec460
	virtual bool32_t IsFieldWithFoodInIt(Creature* creature);
	// BW1W120 004e4900 BW1M119 015ec4d0
	virtual bool32_t IsFieldBelongingToAnotherPlayer(Creature* creature);
	// BW1W120 00527f50 BW1M119 010dac70
	virtual bool32_t BenefitsFromHavingWaterSprinkledOnIt(Creature* creature);
	// BW1W120 00528a30 BW1M119 010d92d0
	virtual float GetMeshRadius() const;
	// BW1W120 0052a0a0 BW1M119 010d6650
	virtual float ReduceLife(float value, GPlayer* player);
	// BW1W120 0052a050 BW1M119 010d6700
	virtual float ReduceLifeDueToBurning(float damage, GPlayer* player);
	// BW1W120 005288d0 BW1M119 010d9600
	virtual void GetFireGPHXDrawn(bool* draw_flames, bool* draw_smoke, bool* draw_steam, bool* draw_light);
	// BW1W120 0052a010 BW1M119 010d6770
	virtual uint32_t DestroyedByEffect(GPlayer* player, float damage);
	// BW1W120 00529020 BW1M119 01055d40
	virtual uint32_t Process();
	// BW1W120 00528570 BW1M119 01039a50
	virtual void Draw();
	// BW1W120 00529fb0 BW1M119 010d68b0
	virtual uint32_t GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager);
	// BW1W120 00528a40 BW1M119 010d9070
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 00528f30 BW1M119 010d8810
	virtual float ApplyWaterSpell(SpellWater* spell);
	// BW1W120 00528010 BW1M119 010d77d0
	virtual RESOURCE_TYPE GetResourceType();
	// BW1W120 00528050 BW1M119 010db0e0
	virtual bool32_t IsLockedInInteract();
	// BW1W120 00529290 BW1M119 010d83a0
	virtual bool32_t IsTouching(const MapCoords& coords);
	// BW1W120 005299e0 BW1M119 010d75b0
	virtual bool32_t ValidForLockedSelectProcess(GInterfaceStatus* status);
	// BW1W120 00529900 BW1M119 010d7630
	virtual bool32_t NetworkFriendlyStartLockedSelect(GInterfaceStatus* status);
	// BW1W120 00529a20 BW1M119 010d7520
	virtual bool32_t NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info);
	// BW1W120 00529a60 BW1M119 010d7420
	virtual bool32_t NetworkUnfriendlyEndLockedSelect();
	// BW1W120 00529af0 BW1M119 010d73a0
	virtual bool32_t NetworkFriendlyEndLockedSelect(GInterfaceStatus* status);
	// BW1W120 00528ef0 BW1M119 010d89d0
	virtual bool32_t ValidForPlaceInHand(GInterfaceStatus* status);
	// BW1W120 00529520 BW1M119 010d7e60
	virtual bool32_t InterfaceSetInMagicHand(GInterfaceStatus* status);
	// BW1W120 00528040 BW1M119 010db0b0
	virtual bool32_t IsTuggable();
	// BW1W120 00528900 BW1M119 010d9550
	virtual bool32_t IsEffectReceiver(EffectValues* values);
	// BW1W120 00529ff0 BW1M119 010d6870
	virtual bool32_t CanBeDestroyedBySpell(Spell* spell);
	// BW1W120 00528020 BW1M119 010db030
	virtual bool InteractsWithPhysicsObjects();
	// BW1W120 00528030 BW1M119 010db070
	virtual bool32_t CanBecomeAPhysicsObject();
	// BW1W120 005280c0 BW1M119 010da520
	virtual bool32_t CreatureMustAvoid(Creature* creature);
	// BW1W120 00529730 BW1M119 010d7950
	virtual uint32_t ProcessInInteract(GInterfaceStatus* status);
	// BW1W120 00528ce0 BW1M119 010d8b50
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);
#ifdef VERSION_BW1WCI
	// BW1WCI 0053ef40 BW1MCI119 010e7e10
	virtual void SetHeight(float height);
	// BW1WCI 0053ef70 BW1MCI119 010e7dd0
	virtual float GetHeight();
	// BW1WCI 0053ef20 BW1MCI119 010e7ea0
	virtual HELP_TEXT GetQueryFirstEnumText();
	// BW1WCI 0053ef30 BW1MCI119 010e7e60
	virtual HELP_TEXT GetQueryLastEnumText();
	// BW1WCI 0053ef10 BW1MCI119 010e7ee0
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1WCI 0053ef00 BW1MCI119 010e7f20
	virtual MESH_LIST GetMesh() const;
#endif

	// Static methods

	// BW1W120 00528280 BW1M119 010d9c90
	static Field* Create(const MapCoords& coords, const GFieldTypeInfo* type_info, Town* town, float y_angle,
	                     float food, int wood);

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	Field() { CollideData = NULL; }
	// BW1W120 00527dd0 BW1M119 010da5b0
	Field(const MapCoords& coords, const GFieldTypeInfo* type_info, const GAbodeInfo* abode_info, Town* town,
	      float y_angle, float food, int wood);

	// Non-virtual methods
	// BW1W120 00528970 BW1M119 010d9310
	MapCoords GetRandomFieldPos();
	// BW1W120 00529240 BW1M119 010d8630
	bool32_t GetHarvestCropPos(Villager* villager, MapCoords& pos);
	// BW1W120 00528340 BW1M119 010d9a20
	void RemoveFarmer(Villager* villager);

	// BW1W120 005283e0 BW1M119 010d9920
	void AddFarmer(Villager* villager);
	// BW1W120 005291a0 BW1M119 010d8750
	bool32_t PlantCrop(const MapCoords& coords);
#ifdef VERSION_BW1W100
	// BW1W120 00529210 BW1M119 010d86e0
	bool32_t GetPlantCropPos(Villager* villager, MapCoords& pos);
#else
	// BW1W120 00529210 BW1M119 010d86e0
	bool32_t GetPlantCropPos();
#endif
	// BW1W120 00529350 BW1M119 01000690
	int GetFieldActivity(int unused);
	// BW1W120 00529500 BW1M119 01000730
	float GetPercentFull();
	// BW1W120 005293a0 BW1M119 010d8040
	float GetDesireToBeFarmed();
	// BW1W120 0052a080 BW1M119 010d66b0
	float GetPercentFullWithFood();
	// BW1W120 005295a0 BW1M119 010d7c70
	int RemoveFood(float amount);
	// BW1W120 00529700 BW1M119 010d7c10
	float GetFoodValue();
	// BW1W120 005298d0 BW1M119 01097400
	bool32_t IsUnripe();
	// BW1W120 00528b70 BW1M119 inlined
	bool32_t Destroyed();
	// BW1W120 00528ca0 BW1M119 null
	void DeleteCrops();
	// BW1W120 0052a030 BW1M119 inlined
	void ClearCrops();
#ifndef VERSION_BW1W100
	// BW1W120 00528b80 BW1M119 null
	bool32_t ToggleFieldCrop(const MapCoords& coords, const GMobileStaticInfo* info, float y_angle, float scale,
	                         bool32_t dont_create);
	// BW1W120 00528e90 BW1M119 null
	bool32_t GetWaterCropPos(Villager* villager, MapCoords& pos);
	// BW1W120 00528ea0 BW1M119 null
	bool32_t WaterCrop(Villager* villager, const MapCoords& coords, float amount);
	// BW1W120 005291f0 BW1M119 null
	bool32_t IsInField(const MapCoords& coords);

	// BW1W120 00528cb0 BW1M119 null
	static bool32_t IsFieldAtPos(const MapCoords& coords);
	// BW1W120 00528cd0 BW1M119 null
	static Object* FindFieldAtPos(const MapCoords& coords);
	// BW1W120 00528eb0 BW1M119 null
	static int GetWidthInMapCells();
	// BW1W120 00528ed0 BW1M119 null
	static int GetDepthInMapCells();
	// BW1W120 005294b0 BW1M119 null
	static Field* FindNearestField(const MapCoords& coords, float max_dist);
#endif
};

#ifdef VERSION_BW1WCI
class SpecialField : public Field
{
public:
	// BW1WCI 0073a2a0 BW1MCI119 0162fb60
	virtual ~SpecialField();
	// BW1WCI 0073a220 BW1MCI119 0162f7b0
	virtual char* GetDebugText();
	// BW1WCI 0073a380 BW1MCI119 0162f900
	virtual bool32_t Load(GameOSFile& file);
	// BW1WCI 0073a3a0 BW1MCI119 0162f890
	virtual bool32_t Save(GameOSFile& file);
	// BW1WCI 0073a210 BW1MCI119 0162f770
	virtual uint32_t GetSaveType();
	// BW1WCI 0073a3d0 BW1MCI119 0162f7f0
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1WCI 0073a360 BW1MCI119 0162f970
	virtual uint32_t Process();
	// BW1WCI 0073a3c0 BW1MCI119 0162f830
	virtual float ApplyWaterSpell(SpellWater* spell);

	// BW1WCI 0073a2b0 BW1MCI119 0162f9b0
	static SpecialField* Create(const MapCoords& coords, const GFieldTypeInfo* type_info, Town* town, float y_angle,
	                            float food, int wood);

	// BW1WCI 0073a1a0 BW1MCI119 0162fc10
	SpecialField();
};
#endif

#endif /* BW1_DECOMP_FIELD_INCLUDED_H */
