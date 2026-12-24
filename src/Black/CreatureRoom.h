#ifndef BW1_DECOMP_CREATURE_ROOM_INCLUDED_H
#define BW1_DECOMP_CREATURE_ROOM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For wchar_t */
#include <stdint.h> /* For uint16_t, uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LHPoint.h>    /* For struct LHPoint */
#include <re_common.h>                               /* For bool32_t */

#include "TempleRoom.h" /* For class TempleRoom */

#define CREATURE_ROOM_ENGINE_PATH          "Data\\Citadel\\engine\\"
#define CREATURE_ROOM_INIT_PATH            "data\\citadel\\engine\\"
#define CREATURE_ROOM_SPARKLE_TEXTURE_PATH ".\\data\\textures\\S_Fire.raw"
#define CREATURE_ROOM_SCROLL_TEXTURE_PATH  "Data\\Textures\\ChallengeScroll.raw"

#define CREATURE_ROOM_CONTROL_COUNT               4
#define CREATURE_ROOM_NUM_SPELL_SEEDS             4
#define CREATURE_ROOM_NUM_ICON_MESHES             53
#define CREATURE_ROOM_NUM_OBJECTS                 54
#define CREATURE_ROOM_NUM_SMOKES                  16
#define CREATURE_ROOM_NUM_FIRE_SMOKES             2
#define CREATURE_ROOM_NUM_MISTS                   4
#define CREATURE_ROOM_FOG_MIN                     40.0f
#define CREATURE_ROOM_FOG_MAX                     150.0f
#define CREATURE_ROOM_WATER_SPEED                 2.1e-05f
#define CREATURE_ROOM_WATER_V_SPEED               10.0f
#define CREATURE_ROOM_SMOKE_X                     160.0f
#define CREATURE_ROOM_SMOKE_X_SPREAD              5.0f
#define CREATURE_ROOM_SMOKE_Y                     -30.0f
#define CREATURE_ROOM_SMOKE_Y_SPREAD              23.0f
#define CREATURE_ROOM_SMOKE_Z                     -16.0f
#define CREATURE_ROOM_SMOKE_Z_SPREAD              1.0f
#define CREATURE_ROOM_SPIN_SPEED                  0.001f
#define CREATURE_ROOM_FIRST_SPIN_OBJECT           1
#define CREATURE_ROOM_LAST_SPIN_OBJECT            4
#define CREATURE_ROOM_SPIN_OBJECT_SIZE            5.0f
#define CREATURE_ROOM_LOOK_DISTANCE               3.0f
#define CREATURE_ROOM_HEADING_TOLERANCE           0.01f
#define CREATURE_ROOM_SCROLL_ZOOM                 0.5
#define CREATURE_ROOM_CAMERA_FOCUS                49
#define CREATURE_ROOM_CAMERA_POSITION             44
#define CREATURE_ROOM_SCROLL_TEXT_SIZE            0x2000
#define CREATURE_ROOM_SCROLL_PITCH                -30.0f
#define CREATURE_ROOM_CREATURE_SCROLL_HELP_SCRIPT "CitadelCreatureRoomAttributesScroll"
#define CREATURE_ROOM_FIGHT_SCROLL_HELP_SCRIPT    "CitadelCreatureRoomActionsLearntScroll"
#define CREATURE_ROOM_LIKES_SCROLL_HELP_SCRIPT    "CitadelCreatureRoomLikesScroll"
#define CREATURE_ROOM_MAGIC_SCROLL_HELP_SCRIPT    "CitadelCreatureRoomMagicScroll"
#define CREATURE_ROOM_SCREEN_SHOT_PATH            "%s\\creatureshot_%i.jpg"
#define CREATURE_ROOM_NUM_MAGIC_SPELLS            4
#define CREATURE_ROOM_ICONS_TEXTURE               ".\\data\\Textures\\icons.raw"
#define CREATURE_ROOM_ICONS_PATH                  "data\\citadel\\icons\\"
#define CREATURE_ROOM_SCREEN_SHOT_WIDTH           400
#define CREATURE_ROOM_SCREEN_SHOT_HEIGHT          300
#define CREATURE_ROOM_SCREEN_SHOT_SIZE          (CREATURE_ROOM_SCREEN_SHOT_WIDTH * CREATURE_ROOM_SCREEN_SHOT_HEIGHT * 3)
#define CREATURE_ROOM_FIRST_BELT_OBJECT         16
#define CREATURE_ROOM_LAST_BELT_OBJECT          29
#define CREATURE_ROOM_BELTS_PER_ROW             7
#define CREATURE_ROOM_BELT_DEFAULT_LEVEL        24
#define CREATURE_ROOM_LEVELS_PER_BELT           5
#define CREATURE_ROOM_BELT_LEVELS               34.0
#define CREATURE_ROOM_ICONS_PER_BELT            4
#define CREATURE_ROOM_NUM_BELT_ICONS            (CREATURE_ROOM_BELTS_PER_ROW * CREATURE_ROOM_ICONS_PER_BELT)
#define CREATURE_ROOM_BELT_COLOUR               0xffa0a0a0
#define CREATURE_ROOM_FIRST_MEDAL_OBJECT        6
#define CREATURE_ROOM_LAST_MEDAL_OBJECT         14
#define CREATURE_ROOM_NUM_MEDAL_ICONS           25
#define CREATURE_ROOM_MEDAL_LEVELS              25.0
#define CREATURE_ROOM_MEDAL_ENV_MAP_LEVEL       5
#define CREATURE_ROOM_MEDAL_COLOUR              0xff808080
#define CREATURE_ROOM_SPIN_OBJECT_HEIGHT        1.5f
#define CREATURE_ROOM_FIRST_SPELL_SEED_POSITION 7
#define CREATURE_ROOM_NUM_NAME_SCROLLS          4
#define CREATURE_ROOM_NAME_SCROLL_FADE          (0xff * 4)
#define CREATURE_ROOM_NAME_SCROLL_SIZE          1.3f
#define CREATURE_ROOM_WATER_SOUND_X             160.0f
#define CREATURE_ROOM_WATER_SOUND_Y             -45.0f
#define CREATURE_ROOM_WATER_SOUND_Z             -30.0f
#define CREATURE_ROOM_YAWN_CHANCE               1000
#define CREATURE_ROOM_YAWN_ROLL                 23
#define CREATURE_ROOM_MAX_DELTA_TIME            200
#define CREATURE_ROOM_CREATURE_COLOUR           0xffe0e0e0
#define CREATURE_ROOM_REFLECTED_CREATURE_COLOUR 0xff606060
#define CREATURE_ROOM_NUM_SPARKLES              4
#define CREATURE_ROOM_SPARKLE_FRAMES            32
#define CREATURE_ROOM_SPARKLE_FRAME_TIME        32
#define CREATURE_ROOM_INNER_ROOM_X              120.0f
#define CREATURE_ROOM_INNER_ROOM_Z              -120.0f
#define CREATURE_ROOM_INNER_ROOM_RADIUS         45.0f
#define CREATURE_ROOM_SPARKLE_COLOUR            0x80ff8040
#define CREATURE_ROOM_SPARKLE_SPREAD            1.0f
#define CREATURE_ROOM_SPARKLE_MIN_HEIGHT        1.0f
#define CREATURE_ROOM_SPARKLE_MAX_HEIGHT        2.0f
#define CREATURE_ROOM_SPARKLE_MIN_SIZE          0.8f
#define CREATURE_ROOM_SPARKLE_MAX_SIZE          1.2f
#define CREATURE_ROOM_SPARKLE_SIZE_STEP         0.5f
#define CREATURE_ROOM_SPARKLE_BASE_SIZE         2.0f
#define CREATURE_ROOM_MAX_SLEEPING_SIZE         1.25f
#define CREATURE_ROOM_MAX_CREATURE_SIZE         2.0f
#define CREATURE_ROOM_MIN_CAMERA_SCALE          1.0f
#define CREATURE_ROOM_MAX_CAMERA_SCALE          20.0f
#define CREATURE_ROOM_CAMERA_FOCUS_Y            0.5f
#define CREATURE_ROOM_CAMERA_POSITION_X         -1.5f
#define CREATURE_ROOM_CAMERA_POSITION_Y         0.75f
#define CREATURE_ROOM_SMOKE_START_COLOUR        0xd0efff
#define CREATURE_ROOM_SMOKE_END_COLOUR          0xffffff
#define CREATURE_ROOM_SMOKE_START_X             115.0f
#define CREATURE_ROOM_SMOKE_START_Y             -25.0f
#define CREATURE_ROOM_SMOKE_START_Y_SPREAD      18.0f
#define CREATURE_ROOM_SMOKE_START_Z             -123.0f
#define CREATURE_ROOM_SMOKE_START_SPREAD        1.0f
#define CREATURE_ROOM_SMOKE_DRIFT               1.0f
#define CREATURE_ROOM_SMOKE_SCALE               4.0f
#define CREATURE_ROOM_FIRE_SMOKE_COLOUR         0x404040
#define CREATURE_ROOM_FIRE_SMOKE_SPREAD         1.0f
#define CREATURE_ROOM_FIRE_SMOKE_HEIGHT         2.0f
#define CREATURE_ROOM_FIRE_SMOKE_SCALE          2.0f
#define CREATURE_ROOM_MIST_X                    160.0f
#define CREATURE_ROOM_MIST_Y                    -45.0f
#define CREATURE_ROOM_MIST_Y_SPREAD             8.0f
#define CREATURE_ROOM_MIST_Z                    -30.0f
#define CREATURE_ROOM_MIST_SPREAD               1.0f
#define CREATURE_ROOM_MIST_FIRST_SIZE           10
#define CREATURE_ROOM_MIST_SIZE_STEP            0.5f
#define CREATURE_ROOM_MIST_COLOUR               0x204080c0
#define CREATURE_ROOM_OBJECT_COLOUR             0xff808080
#ifdef VERSION_BW1WCI
#define CREATURE_ROOM_TYKE_TEXT_COLOUR       L"<TYKETEXTCOLOUR>"
#define CREATURE_ROOM_TYKE_DISTANCE          -1.5f
#define CREATURE_ROOM_TYKE_DISTANCE_PER_SIZE 0.4f
#endif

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
struct LH3DMaterial;
struct LH3DMesh;
struct LH3DSmoke;
struct LH3DSprite;
struct LH3DTexture;
struct SubmeshName;
class SpellSeedGraphic;

class CreatureRoom : public TempleRoom
{
public:
	// BW1W120 00d96270 BW1M119 01b4b3e8
	static bool32_t CreatureInTemple;
	// BW1W120 00de0f48 BW1M119 01adaeec
	static LHPoint CameraFocus;
	// BW1W120 00de0f58 BW1M119 01adaef8
	static LHPoint CameraPosition;
	// BW1W120 00de0fec BW1M119 01acab74
	static bool32_t ScrollToolTipSet;
	// BW1W120 00de1000 BW1M119 01acab60
	static CREATURE_ROOM_SCROLL SelectedScroll;
	// BW1W120 00de1004 BW1M119 01acab5c
	static bool32_t ScrollZoomedIn;
	// BW1W120 00dd0c10 BW1M119 01acabcc
	static char ScreenShotFilename[0x104];
	// BW1W120 00de0fc4 BW1M119 01acacd0
	static char* ScreenShotBuffer;
	// BW1W120 00de0f8c BW1M119 01adace8
	static bool HandOnCreature;

	// BW1W120 00ddcd24 BW1M119 01ad6ce4
	static wchar_t CreatureScrollText[CREATURE_ROOM_SCROLL_TEXT_SIZE];
	// BW1W120 00ddcd20 BW1M119 01acaba8
	static unsigned long CreatureScrollNumLines;
	// BW1W120 00de0fb4 BW1M119 01ad6ce0
	static long CreatureScrollOffset;
	// BW1W120 00de0fc8 BW1M119 01acabc8
	static LH3DTexture* CreatureScrollTexture;
	// BW1W120 00de0fcc BW1M119 01acabc4
	static LH3DMaterial* CreatureScrollMaterial;
	// BW1W120 00de0ffc BW1M119 01acab64
	static SubmeshName* CreatureScrollSubMesh;
	// BW1W120 00dd8d20 BW1M119 01ad2ce0
	static wchar_t FightScrollText[CREATURE_ROOM_SCROLL_TEXT_SIZE];
	// BW1W120 00dd8d1c BW1M119 01acaba0
	static unsigned long FightScrollNumLines;
	// BW1W120 00de0fb8 BW1M119 01ad2cdc
	static long FightScrollOffset;
	// BW1W120 00de0fd0 BW1M119 01acabc0
	static LH3DTexture* FightScrollTexture;
	// BW1W120 00de0fd4 BW1M119 01acabbc
	static LH3DMaterial* FightScrollMaterial;
	// BW1W120 00de0ff0 BW1M119 01acab70
	static SubmeshName* FightScrollSubMesh;
	// BW1W120 00dd4d1c BW1M119 01acecdc
	static wchar_t LikesScrollText[CREATURE_ROOM_SCROLL_TEXT_SIZE];
	// BW1W120 00dd4d18 BW1M119 01acaba4
	static unsigned long LikesScrollNumLines;
	// BW1W120 00de0fbc BW1M119 01acecd8
	static long LikesScrollOffset;
	// BW1W120 00de0fd8 BW1M119 01acabb8
	static LH3DTexture* LikesScrollTexture;
	// BW1W120 00de0fdc BW1M119 01acabb4
	static LH3DMaterial* LikesScrollMaterial;
	// BW1W120 00de0ff4 BW1M119 01acab6c
	static SubmeshName* LikesScrollSubMesh;
	// BW1W120 00dd0d18 BW1M119 01acacd8
	static wchar_t MagicScrollText[CREATURE_ROOM_SCROLL_TEXT_SIZE];
	// BW1W120 00dd0d14 BW1M119 01acab9c
	static unsigned long MagicScrollNumLines;
	// BW1W120 00de0fc0 BW1M119 01acacd4
	static long MagicScrollOffset;
	// BW1W120 00de0fe0 BW1M119 01acabb0
	static LH3DTexture* MagicScrollTexture;
	// BW1W120 00de0fe4 BW1M119 01acabac
	static LH3DMaterial* MagicScrollMaterial;
	// BW1W120 00de0ff8 BW1M119 01acab68
	static SubmeshName* MagicScrollSubMesh;

	// BW1W120 00de0d28 BW1M119 01acab8c
	static SPELL_SEED_TYPE MagicSpells[CREATURE_ROOM_NUM_MAGIC_SPELLS];
	// BW1W120 00de0d38 BW1M119 01acab7c
	static float MagicSpellStrengths[CREATURE_ROOM_NUM_MAGIC_SPELLS];
	// BW1W120 00de0fe8 BW1M119 01acab78
	static float MagicTotal;
	// BW1W120 00de0fa0 BW1M119 01adace4
	static int SortIndex;

	// BW1W120 00c26f38 BW1M119 01966e64
	static char* IconNames[CREATURE_ROOM_NUM_ICON_MESHES];

	// BW1W120 00c27838 BW1M119 01967a6c
	static bool32_t (*ControlSetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c27848 BW1M119 01967a7c
	static bool32_t (*ControlGetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c27858 BW1M119 01967a8c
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
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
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

	SpellSeedGraphic* SpellSeeds[CREATURE_ROOM_NUM_SPELL_SEEDS]; /* 0xec */
	LH3DCreature*     C3D;                                       /* 0xfc */
#ifdef VERSION_BW1WCI
	LH3DCreature* TykeC3D;
#endif
	bool32_t                 CreatureAsleep;                            /* 0x100 */
	LHPoint                  CreaturePos;                               /* 0x104 */
	LH3DMesh*                IconMeshes[CREATURE_ROOM_NUM_ICON_MESHES]; /* 0x110 */
	LH3DObject*              Objects[CREATURE_ROOM_NUM_OBJECTS];        /* 0x1e4 */
	LH3DObject::ENV_MAP_TYPE EnvMaps[CREATURE_ROOM_NUM_OBJECTS];        /* 0x2bc */
	unsigned long            Colours[CREATURE_ROOM_NUM_OBJECTS];        /* 0x394 */
	uint32_t                 field_0x46c;
	LH3DMesh*                WaterMesh;                                 /* 0x470 */
	LH3DObject*              WaterObject;                               /* 0x474 */
	LH3DSprite*              Sparkles;                                  /* 0x478 */
	LH3DMaterial*            SparkleMaterial;                           /* 0x47c */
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
	static void MakeCreatureScrollText(bool32_t use_scroll_submesh);
	// BW1W120 00788c10 BW1M119 01288210
	static void MakeActionsLearntScrollText(bool32_t use_scroll_submesh);
	// BW1W120 00788d20 BW1M119 01287e30
	static void MakePersonalityScrollText(bool32_t use_scroll_submesh);
	// BW1W120 00789070 BW1M119 01287a60
	static void MakeMagicScrollText(bool32_t use_scroll_submesh);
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
#ifdef VERSION_BW1WCI
static_assert(sizeof(CreatureRoom) == 0x4dc, "Data type is of wrong size");
#else
static_assert(sizeof(CreatureRoom) == 0x4d8, "Data type is of wrong size");
#endif

// BW1W120 007867b0 BW1M119 0128b2e0
void ApplyCitadelColoring(unsigned long& colour, unsigned long& specular);

#endif /* BW1_DECOMP_CREATURE_ROOM_INCLUDED_H */
