#ifndef BW1_DECOMP_CREATURE_ROOM_INCLUDED_H
#define BW1_DECOMP_CREATURE_ROOM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For wchar_t */
#include <stdint.h> /* For uint16_t, uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LHPoint.h>    /* For struct LHPoint */
#include <re_common.h>                               /* For bool32_t */

#include "TempleRoom.h" /* For class TempleRoom */

#define CREATURE_ROOM_ENGINE_PATH "Data\\Citadel\\engine\\"

#define CREATURE_ROOM_CONTROL_COUNT     4
#define CREATURE_ROOM_NUM_SPELL_SEEDS   4
#define CREATURE_ROOM_NUM_ICON_MESHES   53
#define CREATURE_ROOM_NUM_OBJECTS       54
#define CREATURE_ROOM_NUM_SMOKES        16
#define CREATURE_ROOM_NUM_FIRE_SMOKES   2
#define CREATURE_ROOM_NUM_MISTS         4
#define CREATURE_ROOM_FOG_MIN           40.0f
#define CREATURE_ROOM_FOG_MAX           150.0f
#define CREATURE_ROOM_WATER_SPEED       2.1e-05f
#define CREATURE_ROOM_WATER_V_SPEED     10.0f
#define CREATURE_ROOM_SMOKE_X           160.0f
#define CREATURE_ROOM_SMOKE_X_SPREAD    5.0f
#define CREATURE_ROOM_SMOKE_Y           -30.0f
#define CREATURE_ROOM_SMOKE_Y_SPREAD    23.0f
#define CREATURE_ROOM_SMOKE_Z           -16.0f
#define CREATURE_ROOM_SMOKE_Z_SPREAD    1.0f
#define CREATURE_ROOM_SPIN_SPEED        0.001f
#define CREATURE_ROOM_FIRST_SPIN_OBJECT 1
#define CREATURE_ROOM_LAST_SPIN_OBJECT  4
#define CREATURE_ROOM_SPIN_OBJECT_SIZE  5.0f
#define CREATURE_ROOM_LOOK_DISTANCE     3.0f
#define CREATURE_ROOM_HEADING_TOLERANCE 0.01f
#define CREATURE_ROOM_SCROLL_ZOOM       0.5
#define CREATURE_ROOM_CAMERA_FOCUS      49
#define CREATURE_ROOM_CAMERA_POSITION   44

enum CREATURE_ROOM_SCROLL
{
	CREATURE_ROOM_SCROLL_NONE = 0,
	CREATURE_ROOM_SCROLL_CREATURE = 1,
	CREATURE_ROOM_SCROLL_LIKES = 2,
	CREATURE_ROOM_SCROLL_FIGHT = 3,
	CREATURE_ROOM_SCROLL_MAGIC = 4,
};

// Forward Declares

struct CallbackData;
struct ControlDescriptionData;
class LH3DCreature;
struct LH3DMesh;
struct LH3DSmoke;
struct LH3DTexture;
class SpellSeedGraphic;

class CreatureRoom : public TempleRoom
{
public:
	// BW1W120 00d96270
	static bool32_t CreatureInTemple;
	// BW1W120 00de0f48
	static LHPoint CameraFocus;
	// BW1W120 00de0f58
	static LHPoint CameraPosition;
	// BW1W120 00de0fec
	static bool32_t ScrollToolTipSet;
	// BW1W120 00de1000
	static CREATURE_ROOM_SCROLL SelectedScroll;
	// BW1W120 00de1004
	static bool32_t ScrollZoomedIn;

	// BW1W120 00c27838
	static bool32_t (*ControlSetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c27848
	static bool32_t (*ControlGetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c27858
	static ControlDescriptionData Controls[CREATURE_ROOM_CONTROL_COUNT];

	// BW1W120 00789b30 BW1M119 01286900
	virtual bool32_t IsAvailable();
	// BW1W120 00788630 BW1M119 01288620
	virtual void DrawAdditional(bool reflection);
	// BW1W120 00786840 BW1M119 0128a7f0
	virtual void Draw();
	// BW1W120 00787120 BW1M119 0128a750
	virtual void Update();
	// BW1W120 00787160 BW1M119 0128a6d0
	virtual bool32_t UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);
	// BW1W120 00787180 BW1M119 0128a670
	virtual void UpdateKeyboard(LH_KEY key, uint16_t modifiers);
	// BW1W120 007878e0 BW1M119 01288b10
	virtual void InitEngine();
	// BW1W120 007871a0 BW1M119 0128a370
	virtual void CloseEngine();
	// BW1W120 007866c0 BW1M119 0128b380
	virtual void PreToolTipProcess();

	// BW1W120 007866a0 BW1M119 012866d0
	virtual void MakeScrollText(LH3DTexture* texture) {}
	// BW1W120 00787420 BW1M119 01289ad0
	virtual void UpdateBeltsAndMedals();

	SpellSeedGraphic*        SpellSeeds[CREATURE_ROOM_NUM_SPELL_SEEDS]; /* 0xec */
	LH3DCreature*            C3D;                                       /* 0xfc */
	bool32_t                 CreatureAsleep;                            /* 0x100 */
	LHPoint                  CreaturePos;                               /* 0x104 */
	LH3DMesh*                IconMeshes[CREATURE_ROOM_NUM_ICON_MESHES]; /* 0x110 */
	LH3DObject*              Objects[CREATURE_ROOM_NUM_OBJECTS];        /* 0x1e4 */
	LH3DObject::ENV_MAP_TYPE EnvMaps[CREATURE_ROOM_NUM_OBJECTS];        /* 0x2bc */
	unsigned long            Colours[CREATURE_ROOM_NUM_OBJECTS];        /* 0x394 */
	uint32_t                 field_0x46c;
	LH3DMesh*                WaterMesh;   /* 0x470 */
	LH3DObject*              WaterObject; /* 0x474 */
	uint32_t                 field_0x478;
	uint32_t                 field_0x47c;
	LH3DSmoke*               Smokes[CREATURE_ROOM_NUM_SMOKES];          /* 0x480 */
	LH3DSmoke*               FireSmokes[CREATURE_ROOM_NUM_FIRE_SMOKES]; /* 0x4c0 */
	LH3DObject*              Mists[CREATURE_ROOM_NUM_MISTS];            /* 0x4c8 */

	// BW1W120 007899f0 BW1M119 01093ca0
	static void ProcessScreenShot();
	// BW1W120 00789a70 BW1M119 012869e0
	static void TakeScreenShot(uint8_t index, wchar_t* name);

	// BW1W120 007865e0 BW1M119 0128b530
	CreatureRoom();
	// BW1W120 007866b0 BW1M119 null
	~CreatureRoom();

	// BW1W120 00789c10 BW1M119 01286720
	void Clear();
	// BW1W120 00787340 BW1M119 0128a1b0
	LH3DMesh* GetIconMesh(int index);
	// BW1W120 00788a10 BW1M119 012883b0
	static void MakeCreatureScrollText(int param_1);
	// BW1W120 00788c10 BW1M119 01288210
	static void MakeActionsLearntScrollText(int param_1);
	// BW1W120 00788d20 BW1M119 01287e30
	static void MakePersonalityScrollText(int param_1);
	// BW1W120 00789070 BW1M119 01287a60
	static void MakeMagicScrollText(int param_1);
	// BW1W120 007893c0 BW1M119 01287990
	static bool32_t CreatureScrollCreatureSet(CallbackData& data);
	// BW1W120 00789420 BW1M119 01287730
	static bool32_t CreatureScrollCreatureGet(CallbackData& data);
	// BW1W120 00789540 BW1M119 01287660
	static bool32_t CreatureScrollFightSet(CallbackData& data);
	// BW1W120 007895a0 BW1M119 01287400
	static bool32_t CreatureScrollFightGet(CallbackData& data);
	// BW1W120 007896d0 BW1M119 01287330
	static bool32_t CreatureScrollLikesSet(CallbackData& data);
	// BW1W120 00789730 BW1M119 012870d0
	static bool32_t CreatureScrollLikesGet(CallbackData& data);
	// BW1W120 00789860 BW1M119 01287000
	static bool32_t CreatureScrollMagicSet(CallbackData& data);
	// BW1W120 007898c0 BW1M119 01286da0
	static bool32_t CreatureScrollMagicGet(CallbackData& data);
};
static_assert(sizeof(CreatureRoom) == 0x4d8, "Data type is of wrong size");

// BW1W120 007867b0 BW1M119 0128b2e0
void ApplyCitadelColoring(unsigned long& colour, unsigned long& specular);

#endif /* BW1_DECOMP_CREATURE_ROOM_INCLUDED_H */
