#ifndef BW1_DECOMP_FRAGMENT_INCLUDED_H
#define BW1_DECOMP_FRAGMENT_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h>        /* For enum IMMERSION_EFFECT_TYPE, enum SOUND_COLLISION_TYPE */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include "Rock.h" /* For struct Rock */

#define FRAGMENT_TIME_TO_LIVE_PER_TRIANGLE 100

// Forward Declares

class Base;
class Creature;
struct FragMesh;
class GInterfaceStatus;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct MapCoords;
class Object;
struct PhysOb;
class PhysicsObject;

class Fragment : public Rock
{
public:
	// BW1W120 0076eaf0 BW1M119 011641b0
	void ProcessTimer();

	FragMesh*         frag_mesh; /* 0x94 */
	int32_t           TimeToLive;
	int32_t           MeshId;
	float             Area;
	GameThingWithPos* Owner;

	// Override methods

	// BW1W120 0076ea70 BW1M119 01164260
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0076e990 BW1M119 01162e60
	virtual char* GetDebugText();
	// BW1W120 0076f6a0 BW1M119 01163180
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0076f5d0 BW1M119 01163310
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0076e980 BW1M119 01162e20
	virtual uint32_t GetSaveType();
	// BW1W120 0076f7b0 BW1M119 01163130
	virtual void ResolveLoad();
	// BW1W120 0076e930 BW1M119 01162c90
	virtual bool32_t CanBePickedUpByCreature(Creature* creature);
	// BW1W120 0076e960 BW1M119 01162d80
	virtual bool32_t CanBeThrownByPlayer();
	// BW1W120 0076f7c0 BW1M119 011630d0
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 0076ec00 BW1M119 01163fc0
	virtual void Draw();
	// BW1W120 0076e940 BW1M119 01162ce0
	virtual bool32_t ValidForPlaceInHand(GInterfaceStatus* status);
	// BW1W120 0076e950 BW1M119 01162d30
	virtual uint32_t InterfaceValidToTap(GInterfaceStatus* status);
	// BW1W120 0076ec40 BW1M119 01163f80
	virtual PHYSICS_CONSTANTS_TYPE GetPhysicsConstantsType() { return PHYSICS_CONSTANTS_TYPE_FRAGMENT; }
	// BW1W120 0076ec50 BW1M119 01163710
	virtual void SetUpPhysOb(PhysOb* phys_ob);
	// BW1W120 0076f3f0 BW1M119 01163450
	virtual Object* EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map);
	// BW1W120 0076f3d0 BW1M119 011636c0
	virtual bool InteractsWithPhysicsObjects();
	// BW1W120 0076f3e0 BW1M119 01163670
	virtual void ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage);
	// BW1W120 0076f7f0 BW1M119 01162fe0
	virtual bool32_t CreatureMustAvoid(Creature* creature);
	// BW1W120 0076f7d0 BW1M119 01163090
	virtual SOUND_COLLISION_TYPE GetCollideSoundType();
	// BW1W120 0076e970 BW1M119 01162dc0
	virtual IMMERSION_EFFECT_TYPE GetInHandImmersionTexture();
	// BW1W120 0076f7e0 BW1M119 01163050
	virtual bool32_t ShouldFootpathsGoRound();

	// Constructors

	// BW1W120 0076e900 BW1M119 011645c0
	Fragment();
	// BW1W120 0076e9d0 BW1M119 01164400
	Fragment(const MapCoords& coords, FragMesh* frag_mesh, GPlayer* player);
	// BW1W120 0076eb20 BW1M119 01164040
	static Fragment* Create(const MapCoords& coords, FragMesh* frag_mesh, GPlayer* player, Object* object);
};

#endif /* BW1_DECOMP_FRAGMENT_INCLUDED_H */
