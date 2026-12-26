#ifndef BW1_DECOMP_CREATURE_ISLES_BUILDING_INCLUDED_H
#define BW1_DECOMP_CREATURE_ISLES_BUILDING_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For enum LH3DObject::ObjectType */
#include <chlasm/Enum.h>                             /* For enum CREATURE_ISLES_BUILDINGS_INFO */
#include <chlasm/ScriptEnums.h>                      /* For enum SCRIPT_OBJECT_TYPE */

#include "Feature.h" /* For class Feature */

#define CREATURE_ISLES_BUILDING_IMPORTANCE 1000.0f

#define DOJO_TOTEM_COUNT             18
#define DOJO_CAMERA_EXCLUSION_Z      155.0f
#define DOJO_CAMERA_EXCLUSION_RADIUS 102.0f
#define DOJO_CAMERA_EXCLUSION_HEIGHT 60.0f
#define DOJO_GATE_POST_X             15.32f
#define DOJO_GATE_POST_Z             -94.0f
#define DOJO_PORCH_Z                 110.0f
#define DOJO_PORCH_ROUTE_RADIUS      32.0f
#define DOJO_HALL_FRONT_Z            145.8f
#define DOJO_HALL_BACK_Z             185.7f
#define DOJO_HALL_ROUTE_RADIUS       46.0f

#define TOTEM_ANGLE_STEP    (TWO_PI / DOJO_TOTEM_COUNT)
#define TOTEM_CIRCLE_RADIUS 65.0f
#define TOTEM_ROUTE_RADIUS  6.0f
#define TOTEM_RAISE_START   0.0001f
#define TOTEM_RAISE_SPEED   (1.0f / 3000.0f)
#define TOTEM_RAISE_HEIGHT  11.0f
#define TOTEM_TOP_HEIGHT    4.0f

#define STADIUM_CAMERA_EXCLUSION_RADIUS 111.0f
#define STADIUM_CAMERA_EXCLUSION_HEIGHT 80.0f
#define STADIUM_ROUTE_POINTS            32
#define STADIUM_ROUTE_ANGLE_STEP        (TWO_PI / STADIUM_ROUTE_POINTS)
#define STADIUM_ROUTE_RADIUS_X          120.0f
#define STADIUM_ROUTE_RADIUS_Z          100.0f
#define STADIUM_ROUTE_CENTRE_Z          5.0f
#define STADIUM_FRONT_GAP_FIRST         5
#define STADIUM_FRONT_GAP_LAST          9
#define STADIUM_BACK_GAP_FIRST          21
#define STADIUM_BACK_GAP_LAST           25
#define STADIUM_WALL_ROUTE_RADIUS       30.0f
#define STADIUM_CORNER_ROUTE_RADIUS     22.8f
#define STADIUM_BACK_RIGHT_CORNER_X     49.414f
#define STADIUM_BACK_RIGHT_CORNER_Z     -91.877f
#define STADIUM_BACK_LEFT_CORNER_X      -49.094f
#define STADIUM_BACK_LEFT_CORNER_Z      -91.85f
#define STADIUM_FRONT_LEFT_CORNER_X     -47.657f
#define STADIUM_FRONT_LEFT_CORNER_Z     107.178f
#define STADIUM_FRONT_RIGHT_CORNER_X    50.169f
#define STADIUM_FRONT_RIGHT_CORNER_Z    106.056f
#define STADIUM_BARRIER_POINTS          10
#define STADIUM_BARRIER_START_Z         -50.0f
#define STADIUM_BARRIER_STEP            11.0f
#define STADIUM_BARRIER_ROUTE_RADIUS    8.0f

// Forward Declares

class Creature;
class GameOSFile;
class GCreatureIslesBuldingsInfo;
class LHOSFile;
struct CameraExclusion;
struct MapCoords;
struct Point2D;
struct RPHolder;

class CreatureIslesBuilding : public Feature
{
public:
	CreatureIslesBuilding* Next;                          /* 0x7c */
	float                  TotemRaised[DOJO_TOTEM_COUNT]; /* 0x80 */
	CameraExclusion*       Exclusion;                     /* 0xc8 */

	// Static data

	// BW1WCI 00cfa2f8 BW1MCI119 01c57218
	static CreatureIslesBuilding* First;
	// BW1WCI 00cfa2f4 BW1MCI119 01c5721c
	static LH3DObject* TotemObject;

	// Override methods

	// BW1WCI 004ddb80 BW1MCI119 01628340
	virtual void Draw() {}
	// BW1WCI 004ddb90 BW1MCI119 01628380
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_CREATURE_ISLES_BUILDING; }
	// BW1WCI 004ddba0 BW1MCI119 016283d0
	virtual char* GetDebugText() { return "CreatureIslesBuilding:"; }
	// BW1WCI 004deac0 BW1MCI119 01628420
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1WCI 004de840 BW1MCI119 016289a0
	virtual bool32_t Load(GameOSFile& file);
	// BW1WCI 004de910 BW1MCI119 01628740
	virtual bool32_t Save(GameOSFile& file);
	// BW1WCI 004deab0 BW1MCI119 016284c0
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1WCI 004ddce0 BW1MCI119 01629c50
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1WCI 004de9f0 BW1MCI119 01628700
	virtual LH3DObject::ObjectType Get3DType();
	// BW1WCI 004de230 BW1MCI119 01628ef0
	virtual void AddToRoutePlan(RPHolder* holder, Creature* creature, bool32_t update,
	                            void(__cdecl* add_function)(int, Point2D, float, int));
	// BW1WCI 004dde40 BW1MCI119 01629aa0
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* origin);
	// BW1WCI 004dea80 BW1MCI119 01628510
	virtual void RaiseTotem(long totem);

	// Virtual methods

	// BW1WCI 004ddf60 BW1MCI119 016295f0
	virtual void Draw2();

	// Constructors

	// BW1WCI 004ddb40 BW1MCI119 0162a190
	CreatureIslesBuilding();
	// BW1WCI 004ddbe0 BW1MCI119 0162a0a0
	CreatureIslesBuilding(const MapCoords& coords, const GCreatureIslesBuldingsInfo* info, float y_angle, float scale);

	// Destructors

	// BW1WCI 004ddc40 BW1MCI119 01629fa0
	~CreatureIslesBuilding();

	// Non-virtual methods

	// BW1WCI 004dea00 BW1MCI119 01628640
	bool32_t IsDojo();
	// BW1WCI 004dea40 BW1MCI119 01628580
	bool32_t IsStadium();

	// Static methods

	// BW1WCI 004ddc80 BW1MCI119 01629e70
	static CreatureIslesBuilding* Create(const MapCoords& coords, const GCreatureIslesBuldingsInfo* info, float y_angle,
	                                     float scale);
	// BW1WCI 004de7f0 BW1MCI119 01628c50
	static CREATURE_ISLES_BUILDINGS_INFO GetInfoFromText(char* text);
	// BW1WCI 004ddf40 BW1MCI119 01629a10
	static void DrawAll();
};
static_assert(sizeof(CreatureIslesBuilding) == 0xCC, "Data type is of wrong size");

#endif /* BW1_DECOMP_CREATURE_ISLES_BUILDING_INCLUDED_H */
