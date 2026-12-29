#ifndef BW1_DECOMP_SCAFFOLD_INCLUDED_H
#define BW1_DECOMP_SCAFFOLD_INCLUDED_H

#include <assert.h>                           /* For static_assert */
#include <stdint.h>                           /* For uint32_t, uint8_t */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include <chlasm/Enum.h>        /* For enum RESOURCE_TYPE */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include "MobileObject.h" /* For struct MobileObject */

// Forward Declares

class Base;
class BuildingSite;
class Creature;
class GInterfaceStatus;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct GestureSystemPacketData;
class LHOSFile;
struct LHPoint;
class Living;
struct MapCoords;
class Object;
class PhysicsObject;
class Reaction;
class Town;
class Game3DObject;
class GScaffoldInfo;
class GPlayer;
class PlannedAbode;

enum PLANNED_TYPE
{
	PLANNED_TYPE_CURRENT = 0x0,
	PLANNED_TYPE_NEXT = 0x1,
};

class Scaffold : public MobileObject
{
public:
	BuildingSite* building_site;
	PlannedAbode* Planned;
	PlannedAbode* SecondPlanned;
	Game3DObject* HandObject;
	uint32_t      FadeTime;
	GPlayer*      HoldingPlayer;
	float         HandAngle;
	float         HandScale;
	union {
		uint16_t ScaffoldFlags;
		struct
		{
			uint16_t Appearing : 1;
			uint16_t HeldAndChecked : 1;
			uint16_t SpotVisualTimer : 4;
			uint16_t WorkshopPosition : 2;
			uint16_t TownCentrePlanned : 1;
			uint16_t HandAngleSet : 1;
			uint16_t BuildOnLanding : 1;
			uint16_t DestroyWhenFinished : 1;
		};
	};
	Town*                town;
	ABODE_NUMBER         BuildingType;
	uint32_t             PlacedGameTurn;
	LHListNode<Scaffold> next;

	// Override methods

	// BW1W120 006e83d0 BW1M119 0114c0b0
	virtual ~Scaffold();
	// BW1W120 006e83e0 BW1M119 0114bf80
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0055e120 BW1M119 01146a60
	virtual Town* GetTown() { return town; }
	// BW1W120 006eaef0 BW1M119 01146dc0
	virtual uint32_t AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
	                             const MapCoords* coords, int from_other_player);
	// BW1W120 005181a0 BW1M119 010cc610
	virtual void DrawInHand(GInterfaceStatus* status);
	// BW1W120 0055e140 BW1M119 01146ad0
	virtual char* GetDebugText() { return "Scaffold:"; }
	// BW1W120 006ea3d0 BW1M119 011483d0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006ea240 BW1M119 01148610
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055e130 BW1M119 01146a90
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SCAFFOLD; }
	// BW1W120 006ea560 BW1M119 01148290
	virtual void ResolveLoad();
	// BW1W120 006ea9d0 BW1M119 011479a0
	virtual uint32_t GetOverwritePickUpToolTip();
	// BW1W120 006e9860 BW1M119 01149920
	virtual uint32_t GetOverwriteDropToolTip();
	// BW1W120 006ea770 BW1M119 01147e70
	virtual float GetImpressiveValue(Living* living, Reaction* reaction);
	// BW1W120 006ea9e0 BW1M119 01147940
	virtual float GetUpdateOfBoredomValue(Reaction* reaction, GameThingWithPos* reactor);
	// BW1W120 004e3fc0 BW1M119 015ee030
	virtual bool32_t CanBePickedUpByCreature(Creature* creature);
	// BW1W120 004e3ff0 BW1M119 015edf20
	virtual bool32_t CanBeStolenByCreature(Creature* creature);
	// BW1W120 004e4070 BW1M119 015ede00
	virtual bool32_t IsStealableScaffold(Creature* creature);
	// BW1W120 0055e100 BW1M119 011469d0
	virtual bool32_t IsScaffold() { return true; }
	// BW1W120 006eab60 BW1M119 01147550
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 006e9890 BW1M119 01149860
	virtual void ActualMoveMapObject(const MapCoords& coords);
	// BW1W120 006ea5c0 BW1M119 01148000
	virtual void Draw();
	// BW1W120 006e8540 BW1M119 0114bd20
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 006eaea0 BW1M119 01146ef0
	virtual bool32_t IsResourceStore(RESOURCE_TYPE type);
	// BW1W120 006eaec0 BW1M119 01146e60
	virtual bool32_t DeleteObjectAndTakeResource(Object* object, GInterfaceStatus* status);
	// BW1W120 0055e0f0 BW1M119 01146990
	virtual RESOURCE_TYPE GetResourceType() { return RESOURCE_TYPE_WOOD; }
	// BW1W120 006e9d30 BW1M119 011490a0
	virtual int GetDefaultResource();
	// BW1W120 006e96a0 BW1M119 01149de0
	virtual bool32_t ValidForPlaceInHand(GInterfaceStatus* status);
	// BW1W120 006e96e0 BW1M119 01149c70
	virtual bool32_t InterfaceSetInMagicHand(GInterfaceStatus* status);
	// BW1W120 006e9770 BW1M119 011499f0
	virtual bool32_t InterfaceSetOutMagicHand(GInterfaceStatus* status);
	// BW1W120 006e9900 BW1M119 01149670
	virtual uint32_t ValidToApplyThisToObject(GInterfaceStatus* status, Object* target);
	// BW1W120 006e99e0 BW1M119 01149400
	virtual uint32_t ApplyThisToObject(GInterfaceStatus* status, Object* target, GestureSystemPacketData* gesture);
	// BW1W120 006e9d80 BW1M119 01148f20
	virtual uint32_t InterfaceValidToTap(GInterfaceStatus* status);
	// BW1W120 006e9dd0 BW1M119 01148dc0
	virtual uint32_t InterfaceTap(GInterfaceStatus* status);
	// BW1W120 006eab70 BW1M119 011474e0
	virtual uint32_t ThrowObjectFromHand(GInterfaceStatus* status, bool32_t dont_replant);
	// BW1W120 006ea8a0 BW1M119 01147c70
	virtual PhysicsObject* InitialisePhysicsFromHand(LHPoint& velocity, LHPoint& angular_velocity,
	                                                 GInterfaceStatus* status, Object* thrower, bool32_t dont_replant);
	// BW1W120 006ea840 BW1M119 01147d70
	virtual PhysicsInitialisation InitialisePhysics(const LHPoint& velocity, const LHPoint& angular_velocity,
	                                                Object* thrower, bool create_physics, GInterfaceStatus* status);
	// BW1W120 006e8770 BW1M119 0114b930
	virtual PHYSICS_CONSTANTS_TYPE GetPhysicsConstantsType();
	// BW1W120 006e8780 BW1M119 0114b790
	virtual Object* EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map);
	// BW1W120 0055e110 BW1M119 01146a10
	virtual bool InteractsWithPhysicsObjects() { return true; }
	// BW1W120 006ea940 BW1M119 01147b60
	virtual void ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage);
	// BW1W120 006ea910 BW1M119 01147bb0
	virtual bool32_t CanBecomeAPhysicsObject();
	// BW1W120 006e8570 BW1M119 0114b970
	virtual uint32_t ProcessInHand();
	// BW1W120 006eaf30 BW1M119 01146b10
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* origin);

	// BW1W120 inlined BW1M119 inlined
	Scaffold() { SetToZero(); }
	// BW1W120 006e8390 BW1M119 0114c140
	Scaffold(const MapCoords& coords, const GScaffoldInfo* info, Object* parent, float y_angle, float scale);

	// Static methods

	// BW1W120 006e8460 BW1M119 0114be20
	static Scaffold* Create(const MapCoords& coords, const GScaffoldInfo* info, Town* town, Object* parent,
	                        float y_angle, float scale);

	// Non-virtual methods

	// BW1W120 006e8ed0 BW1M119 0114aba0
	Town* GetCombinedTown(Scaffold* other);
	// BW1W120 006e8f50 BW1M119 0114ab20
	void SetCombinedTown(Scaffold* other);
	// BW1W120 006e8500 BW1M119 0114bdb0
	void SetToZero();
	// BW1W120 006e8860 BW1M119 0114b700
	void ForceBuildBuilding(GPlayer* player);
	// BW1W120 006e9d10 BW1M119 01149150
	uint32_t GetScaffoldValue();
	// BW1W120 006e9d40 BW1M119 01149010
	void SetScaffoldValue(uint32_t value);
	// BW1W120 006ea950 BW1M119 01147a60
	bool32_t IsPlannedValid(PLANNED_TYPE type);
	// BW1W120 006e8c60 BW1M119 0114b120
	void SwapPlannedAbodes();
	// BW1W120 006ea9f0 BW1M119 01147810
	void SetPlannedAbode(PlannedAbode* planned);
	// BW1W120 006e9060 BW1M119 0114a920
	PlannedAbode* GetPlannedAbodeForBuilding(Town* town);
	// BW1W120 006e9610 BW1M119 01149e90
	void RemoveOldBuildingSite();
	// BW1W120 inlined BW1M119 010c7770
	uint8_t GetWorkshopPosition() { return WorkshopPosition; }
	// BW1W120 006e9200 BW1M119 0114a5d0
	void RemoveFromWorkshop();
	// BW1W120 006e8b10 BW1M119 0114b420
	bool32_t IsAvailableToBeBuiltWith();
	// BW1W120 006e8890 BW1M119 0114b470
	void SetPhantomMeshAndPosition();
	// BW1W120 006e9250 BW1M119 0114a1e0
	bool32_t BuildBuilding(GPlayer* player, bool32_t destroy_things_in_way);
	// BW1W120 006ea9b0 BW1M119 011479f0
	void SetPlannedInvalid(PLANNED_TYPE type);
	// BW1W120 006eaa40 BW1M119 01147750
	bool32_t OnlyRecentlyPlaced();
	// BW1W120 006e8f70 BW1M119 0114a9e0
	Town* GetTownForBuilding();
	// BW1W120 006e8d20 BW1M119 0114ad70
	bool32_t CheckPosForTownBuild(Town* town);
	// BW1W120 006e8b20 BW1M119 0114b1a0
	void UpdatePhantomBuildingPointers();
	// BW1W120 006e9ea0 BW1M119 01148860
	void ChipOneOff();
	// BW1W120 006eab90 BW1M119 01146f60
	void DestroyThingsInWay();
	// BW1W120 006e8eb0 BW1M119 inlined
	bool32_t CheckPosAndUpdatePhantomBuilding(Town* town);
	// BW1W120 006e8c80 BW1M119 0114b000
	Scaffold* GetTouchingScaffold();
	// BW1W120 006e9080 BW1M119 0114a6b0
	bool32_t TryToBuildPlannedBuilding(Town* town, bool32_t destroy_things_in_way);
	// BW1W120 006e94a0 BW1M119 01149fc0
	void DeletePlannedBuildingsUnderMe();
	// BW1W120 006e9b60 BW1M119 011491d0
	void Combine(Scaffold* other);
	// BW1W120 006eaa80 BW1M119 01147590
	void GiveBeliefToNearbyTowns(Reaction* reaction);
#ifndef VERSION_BW1W100
	// BW1W120 006ea820 BW1M119 null
	void FreeWorkshopSlot();
#endif
};

#endif /* BW1_DECOMP_SCAFFOLD_INCLUDED_H */
