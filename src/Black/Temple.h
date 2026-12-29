#ifndef BW1_DECOMP_TEMPLE_INCLUDED_H
#define BW1_DECOMP_TEMPLE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint16_t, uint8_t */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHCoord.h>   /* For struct LHCoord */
#include <Lionhead/LH3DLib/development/LHPoint.h>   /* For struct LHPoint */
#include <chlasm/LHKeyBoard.h>                      /* For enum LH_KEY */

#include "InterfaceMessage.h" /* For enum INTERFACE_MESSAGE_TYPES */
#include "ScriptDLL.h"        /* For enum VMType */
#include "TempleRoom.h"       /* For class TempleRoom, enum TempleRoomsEnum */

#define TEMPLE_SECONDS_PER_MILLISECOND 0.001f
#define TEMPLE_FADE_START_LEVEL        1.2f
#define TEMPLE_CREATURE_ROOM_TIME_MAX  2032
#define TEMPLE_WORLD_DOOR_START        -0.5f
#define TEMPLE_WORLD_DOOR_SPEED        0.4f
#define TEMPLE_RETURN_DOOR_SPEED       2.0f

#define TEMPLE_EVIL_COLOUR        0xffffafa0
#define TEMPLE_PULSE_MASK         0x1ff
#define TEMPLE_PULSE_HALF_PERIOD  256.0f
#define TEMPLE_PULSE_AMPLITUDE    11.0
#define TEMPLE_PULSE_LEVEL        22.0
#define TEMPLE_FOG_MIN            30.0f
#define TEMPLE_FOG_MAX            80.0f
#define TEMPLE_FOG_DENSITY        100.0f
#define TEMPLE_FOG_COLOUR_DIVISOR 2.5f

// Forward Declares

enum BINDABLE_ACTIONS;
enum KEYALIGN;
struct SnapShotData;

struct Temple
{
	// BW1W120 00794a00 BW1M119 0153f060
	void CalculateTooltipsInsideCitadel(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align);
	// BW1W120 00794280 BW1M119 0153fcd0
	static void UpdateFade();
	// BW1W120 00c2a150 BW1M119 019bb090
	static float FadeLevel;
	// BW1W120 00e06020 BW1M119 01b5392c
	static float FadeTarget;
	// BW1W120 00e05fe0 BW1M119 01b53921
	static bool MultiplayerCitadel;
	// BW1W120 00e05fe4 BW1M119 01b53934
	static LH3DColor CitadelSpecular;
	// BW1W120 00e05fe8 BW1M119 01b53938
	static LH3DColor CitadelColour;
	// BW1W120 00e0601c BW1M119 01b53930
	static bool32_t LeaveCitadel;
	// BW1W120 00e06024 BW1M119 01b53928
	static uint32_t FadeColour;
	// BW1W120 00e06028 BW1M119 01b53924
	static int FadeCount;
	// BW1W120 00e0602c BW1M119 01b5395c
	static float DoorPosition;
	// BW1W120 00e06030 BW1M119 01b53958
	static float DoorSpeed;
	// BW1W120 00e06000 BW1M119 01b53948
	static LHPoint ExitCameraPos;
	// BW1W120 00e05ff0 BW1M119 01b5393c
	static LHPoint ExitCameraFocus;
	// BW1W120 00e06018 BW1M119 01b53954
	static bool UseExitCamera;
	// BW1W120 00c2a154 BW1M119 019bb094
	static int RoomDoors[TEMPLE_ROOM_COUNT];

	TempleRoom* rooms[TEMPLE_ROOM_COUNT];
	TempleRoom* ActiveRoom;
	TempleRoom* NextRoom;
	bool32_t    EngineInitialised;
	float       fov;
	float       FogMin;
	float       FogMax;
	float       FogRed;
	float       FogGreen;
	float       FogBlue;
	float       FogDensity;
	uint32_t    HelpSuppressed;
	uint8_t     field_0x48;
	uint8_t     field_0x49;
	uint8_t     field_0x4a;
	uint8_t     field_0x4b;
	uint8_t     field_0x4c;
	uint8_t     field_0x4d;
	uint8_t     field_0x4e;
	uint8_t     field_0x4f;
	int         CreatureRoomTime;

	// Static methods

	// BW1W120 00794a30 BW1M119 0153ef60
	void ProcessGameTurn();
	// BW1W120 00794a80 BW1M119 0153eec0
	static void StartTempleScript(char* script_name);

	// Constructors

	// BW1W120 00793ac0 BW1M119 01540a00
	Temple();
	// BW1W120 00793c30 BW1M119 01540950
	~Temple();

	// Non-virtual methods

	// BW1W120 00793ee0 BW1M119 0153fe70
	void Update();
	// BW1W120 00793d90 BW1M119 01540450
	bool32_t GoToRoom(TempleRoomsEnum room);
	// BW1W120 007946d0 BW1M119 0153f670
	void SetSelectedRoom(TempleRoomsEnum room);
	// BW1W120 00794370 BW1M119 0153f7c0
	void Draw();
	// BW1W120 00794790 BW1M119 inlined
	void SetNextRoom(TempleRoomsEnum room);
	// BW1W120 007947c0 BW1M119 0153f560
	bool32_t ProcessMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);
	// BW1W120 00794830 BW1M119 0153f3f0
	bool32_t ProcessKey(LH_KEY key, uint16_t modifier);
	// BW1W120 00794900 BW1M119 0153f2a0
	bool32_t DoAction(BINDABLE_ACTIONS action);
	// BW1W120 00794a20 BW1M119 0153f010
	bool32_t StartScript(unsigned long challenge_id);
	// BW1W120 007949a0 BW1M119 0153f1d0
	unsigned long GetNumberOfChallenges();
	// BW1W120 007949b0 BW1M119 0153f170
	unsigned long GetNumberOfCompletedChallenges();
	// BW1W120 007949c0 BW1M119 null
	LHPoint GetChallengePosition(unsigned long index);
	// BW1W120 00794970 BW1M119 0153f230
	void UpdateChallenge(SnapShotData& data, unsigned long count, void** values, VMType* types, int take_picture);
	// BW1W120 007949e0 BW1M119 0153f110
	void SetCameraToLookAtSubMesh(unsigned long sub_mesh, float pitch, float yaw, float roll);
	// BW1W120 inlined BW1M119 015aef90
	TempleRoom*& GetRoom(TempleRoomsEnum room) { return rooms[room]; }
	// BW1W120 00793c60 BW1M119 01540790
	void InitEngine(TempleRoomsEnum room, bool32_t start_in_room, bool32_t wide_screen);
	// BW1W120 00793d00 BW1M119 01540680
	void CloseEngine();
};

#endif /* BW1_DECOMP_TEMPLE_INCLUDED_H */
