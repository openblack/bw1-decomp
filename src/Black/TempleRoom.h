#ifndef BW1_DECOMP_TEMPLE_ROOM_INCLUDED_H
#define BW1_DECOMP_TEMPLE_ROOM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For wchar_t */
#include <stdint.h> /* For int32_t, uint16_t, uint32_t, uint8_t */

#include <chlasm/LHKeyBoard.h>                    /* For enum LH_KEY */
#include <Lionhead/LH3DLib/development/LHCoord.h> /* For struct LHCoord */
#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <re_common.h>

#include "BindableAction.h"   /* For enum BINDABLE_ACTIONS */
#include "CameraHelpTypes.h"  /* For enum KEYALIGN */
#include "InterfaceMessage.h" /* For enum INTERFACE_MESSAGE_TYPES */

#define TEMPLE_ROOM_HIGHLIGHT_DURATION    500.0f
#define TEMPLE_ROOM_MAX_NAME_SCROLLS      0x10
#define TEMPLE_ROOM_SCROLL_LINE_LENGTH    0x40
#define TEMPLE_ROOM_SCROLL_TEXT_ASPECT    1.75f
#define TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH  256
#define TEMPLE_ROOM_SCROLL_TEXTURE_PIXELS (TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH * TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH)
#define TEMPLE_ROOM_MAX_TEXT              7000
#define TEMPLE_ROOM_NUMBER_CHAR_BASE      L'\xf8fe'

enum TempleRoomsEnum
{
	TEMPLE_ROOM_WORLD = 0x0,
	TEMPLE_ROOM_CREATURE = 0x1,
	TEMPLE_ROOM_CHALLENGE = 0x2,
	TEMPLE_ROOM_UNIVERSE = 0x3,
	TEMPLE_ROOM_GAME_OPTIONS = 0x4,
	TEMPLE_ROOM_SAVE_GAME = 0x5,
	TEMPLE_ROOM_CREDITS = 0x6,
	TEMPLE_ROOM_COUNT = 0x7
};

enum TEMPLE_ROOM_MOUSE_STATE
{
	TEMPLE_ROOM_MOUSE_IDLE = 0,
	TEMPLE_ROOM_MOUSE_ON_CONTROL = 1,
	TEMPLE_ROOM_MOUSE_OFF_CONTROL = 2,
};

enum TEMPLE_ROOM_LINE_MARK
{
	TEMPLE_ROOM_LINE_MARK_GESTURE = L'\xf8ff',
	TEMPLE_ROOM_LINE_MARK_KEY = L'\xf900',
};

// Forward Declares

class CPController;
class Creature;
struct GatheringText;
class GlowManager;
class VolLightManager;
struct InnerCamera;
struct LH3DMaterial;
struct LH3DMesh;
class LH3DObject;
struct LH3DTexture;
struct SubMeshDrawData;
struct SubmeshNameData;
class SubOptionEntry;
struct SubmeshName;
struct Zoomer3d;

struct CallbackData
{
	bool32_t      Visible;
	unsigned long SubMesh;
	bool32_t      Highlighted;
	union {
		float U0;
		char* Text;
	};
	float         V0;
	float         U1;
	float         V1;
	LH3DMaterial* Material;
	int           ScrollAmount;
};

struct ControlDescriptionData
{
	char Name[0x40];
};
static_assert(sizeof(ControlDescriptionData) == 0x40, "Data type is of wrong size");

struct InnerRoom
{
	LHPoint          Position;
	float            Radius;
	bool             HasFloor;
	LH3DMesh*        Mesh;
	LH3DObject*      Object;
	LH3DMesh*        FloorMesh;
	LH3DObject*      FloorObject;
	GlowManager*     Glow;
	VolLightManager* VolLights;

	// Static members

	// BW1W120 00c2a18c BW1M119 019bb0b0
	static int CurrentDoor;

	// Constructors

	// BW1W120 00795030 BW1M119 01544ee0
	InnerRoom();
	// BW1W120 00795090 BW1M119 01544df0
	~InnerRoom();

	// Non-virtual methods

	// BW1W120 007950b0 BW1M119 01544d10
	void InitLights(char* name);
	// BW1W120 00795140 BW1M119 01544b70
	void CloseLights();
	// BW1W120 00795210 BW1M119 01544980
	void InitMesh(const LHPoint& position, char* mesh_name, char* floor_mesh_name);
	// BW1W120 007952c0 BW1M119 015448b0
	void CloseMesh();
	// BW1W120 007954a0 BW1M119 015442d0
	void DrawGlow(bool reflection);
	// BW1W120 00795430 BW1M119 01544520
	void DrawFloor(int alpha);
	// BW1W120 00795310 BW1M119 01544630
	int Draw(bool reflection, SubMeshDrawData* sub_mesh_data, int num_sub_meshes);
	// BW1W120 00794e30 BW1M119 015450c0
	static void SetDoorMatrices();
	// BW1W120 00794f70 BW1M119 01544f90
	static void FastCloseDoor();
	// BW1W120 00794d30 BW1M119 01545270
	static void UpdateDoorState(float delta_time);
	// BW1W120 00794f30 BW1M119 01545040
	static void OpenDoor(int door, float position, float speed);
};

class TempleRoom
{
public:
	// BW1W120 00c2a1c0 BW1M119 019bb100
	static BINDABLE_ACTIONS ToolTipAction;
	// BW1W120 00c2a1c4 BW1M119 019bb104
	static unsigned long ToolTipText;
	// BW1W120 00e36140 BW1M119 01b53960
	static KEYALIGN ToolTipAlign;
	// BW1W120 00c2a1b4 BW1M119 019bb0f4
	static float ScrollTextAreaWidth;
	// BW1W120 00c2a1b8 BW1M119 019bb0f8
	static float ScrollTextAreaHeight;
	// BW1W120 00c2a1bc BW1M119 019bb0fc
	static unsigned long ScrollVisibleLines;
	// BW1W120 00e06038 BW1M119 01b53984
	static wchar_t ScrollLine[TEMPLE_ROOM_SCROLL_LINE_LENGTH];
	// BW1W120 00e060b8 BW1M119 01b53a0c
	static uint8_t ScrollTexturePixels[TEMPLE_ROOM_SCROLL_TEXTURE_PIXELS][3];
	// BW1W120 00e360d8 BW1M119 01b83a30
	static LHPoint HandPosition;
	// BW1W120 00e360f8 BW1M119 01b5396c
	static LHPoint HitUV;
	// BW1W120 00e36104 BW1M119 01b83a0c
	static unsigned long ScrollLineHeight;
	// BW1W120 00e3610c BW1M119 01b83a48
	static bool32_t MouseHeld;
	// BW1W120 00e36110 BW1M119 01b83a44
	static int ScrollState;
	// BW1W120 00e36118 BW1M119 01b83a3c
	static int PressedControl;
	// BW1W120 00e3611c BW1M119 01b83a14
	static bool DrawHandPending;
	// BW1W120 00e36134 BW1M119 01b53978
	static float HighlightTime;
	// BW1W120 00e36138 BW1M119 01b53968
	static GatheringText* ScrollFont;
	// BW1W120 00e36120 BW1M119 01b83a10
	static bool32_t RotateNameScrolls;
	// BW1W120 00e360b8 BW1M119 01b83a18
	static LHPoint HandUp;
	// BW1W120 00e360c8 BW1M119 01b83a24
	static LHPoint HandPos;

	// Virtual methods

	// First slot is __purecall in the Windows table; derived rooms supply IsAvailable.
	virtual bool32_t IsAvailable() = 0;
	// BW1W120 0079a230 BW1M119 01546280
	virtual void DrawAdditional(bool reflection);
	// BW1W120 00799f80 BW1M119 01546600
	virtual void PreDraw();
	// BW1W120 00799fe0 BW1M119 01546340
	virtual void Draw();
	// BW1W120 00799ed0 BW1M119 015467c0
	virtual void DrawHand();
	// BW1W120 00799e60 BW1M119 015468c0
	virtual void Update();
	// BW1W120 0079a3a0 BW1M119 01545990
	virtual bool32_t UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);
	// BW1W120 0079a5a0 BW1M119 01545900
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
	// BW1W120 0079a290 BW1M119 015461a0
	virtual void TriggerIntroCamera(bool snap, Zoomer3d* position, Zoomer3d* focus);
	// BW1W120 007989e0 BW1M119 01547fe0
	virtual void InitEngine(char* mesh_name, char* floor_mesh_name, char* lights_name, char* camera_name);
	// BW1W120 00798990 BW1M119 01540910
	virtual void InitEngine();
	// BW1W120 00798af0 BW1M119 01547f50
	virtual void CloseEngine();
	// BW1W120 0078d9a0 BW1M119 0136eea0
	virtual void CalculateTooltipsInsideCitadel(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align);
	// BW1W120 00799f40 BW1M119 01546780
	virtual void PreToolTipProcess();
	// BW1W120 00799f50 BW1M119 01546700
	virtual void PostToolTipProcess();
	// BW1W120 0079a800 BW1M119 015453c0
	virtual void OnEnterRoom();
#ifdef VERSION_BW1WCI
	// BW1WCI 0079a1d0 BW1MCI119 01130e90
	virtual void DrawPostDoor() {}
#endif

	char                    name[0x20];
	SubOptionEntry**        Controls;
	SubMeshDrawData*        ControlDrawData;
	uint32_t                NumControls;
	uint32_t                field_0x30;
	int32_t                 SelectedControl;
	int32_t                 field_0x38;
	char                    HelpScriptName[0x40];
	TEMPLE_ROOM_MOUSE_STATE MouseState;
	int                     NameScrollSubMeshes[TEMPLE_ROOM_MAX_NAME_SCROLLS];
	InnerRoom*              inner_room;
	InnerCamera*            camera;
	int32_t                 HitSubMesh;
	int32_t                 CurrentHitSubMesh;
	LHPoint                 HitLocalPoint;
	bool32_t                HandOverControl;
	bool32_t                EngineInitialised;
	float                   FogMin;
	float                   FogMax;

	// Static methods

	// BW1W120 0079a600 BW1M119 01545820
	static void ClearText(wchar_t* text);
	// BW1W120 0079a620 BW1M119 015457c0
	static void EndText(wchar_t* text);
	// BW1W120 0079a640 BW1M119 01545710
	static void AddNewLine(wchar_t* text);
	// BW1W120 0079a680 BW1M119 015456b0
	static void InitCommon();
	// BW1W120 0079a690 BW1M119 01545670
	static void DestroyCommon();
	// BW1W120 0079a720 BW1M119 01545480
	static void OnClearMap();
	// BW1W120 00799df0 BW1M119 inlined
	static wchar_t* GetNextScrollLine(wchar_t* text);
	// BW1W120 0079a8d0 BW1M119 0154adc0
	static void AddRawText(wchar_t* text, wchar_t* raw_text);
	// BW1W120 0079c550 BW1M119 015491e0
	static void SubstituteInteger(wchar_t* text, wchar_t* source, unsigned long value);
	// BW1W120 0079c650 BW1M119 01549050
	static void SubstituteText(wchar_t* text, wchar_t* source, wchar_t* replacement);
	// BW1W120 0079c770 BW1M119 015489f0
	static void SeeIfAnyCuttingUpOfTheTextNeedsDoing(wchar_t* text, wchar_t* new_text);
#ifdef VERSION_BW1WCI
	// BW1WCI 007b3120 BW1MCI119 0157c280
	static void AddText(wchar_t* text, unsigned long help_text, unsigned long creature_index,
	                    Creature* creature = NULL);
#else
	// BW1W120 0079a910 BW1M119 01549350
	static void AddText(wchar_t* text, unsigned long help_text, unsigned long creature_index);
#endif
	// BW1W120 0079a6a0 BW1M119 015455f0
	static long FindProperTextOffset(unsigned long num_lines, long offset);
	// BW1W120 00799190 BW1M119 015475d0
	static void StartFadeToOutsideWorld();
	// BW1W120 007991c0 BW1M119 015469c0
	static unsigned long FormatTextureForScroll(LH3DTexture* texture, GatheringText* font, wchar_t* text,
	                                            unsigned long offset, SubmeshName* sub_mesh);
	// BW1W120 0079a2c0 BW1M119 01545cf0
	static void ResetScrollTexture(LH3DTexture* texture, unsigned long offset);

	// Constructors

	// BW1W120 00798870 BW1M119 01548280
	TempleRoom(const char* name);
	// BW1W120 007989a0 BW1M119 01548160
	~TempleRoom();

	// Non-virtual methods

	// BW1W120 007990c0 BW1M119 inlined
	void DeleteOptionData();
	// BW1W120 00799110 BW1M119 inlined
	uint32_t FindSubMeshByName(SubmeshNameData* sub_mesh_names, char* name);
	// BW1W120 00798350 BW1M119 01548850
	void InitNameScrolls(char** names, int count);
	// BW1W120 00798430 BW1M119 015483d0
	void DrawNameScrolls(int count, int fade, int highlighted, wchar_t** names, unsigned long (*colours)[3],
	                     float size_scale, float width_scale);
	// BW1W120 0079a5d0 BW1M119 01545880
	void SetCameraToLookAtSubMesh(uint32_t sub_mesh, float pitch, float yaw, float roll);
	// BW1W120 00798b30 BW1M119 01547650
	bool32_t LoadOptionData(char* file_name, unsigned long count, int (**set_callbacks)(CallbackData&),
	                        int (**get_callbacks)(CallbackData&), ControlDescriptionData* controls);
};

#endif /* BW1_DECOMP_TEMPLE_ROOM_INCLUDED_H */
