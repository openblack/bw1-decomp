#ifndef BW1_DECOMP_TEMPLE_INCLUDED_H
#define BW1_DECOMP_TEMPLE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t, uintptr_t */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHCoord.h>   /* For struct LHCoord */
#include <Lionhead/LH3DLib/development/LHPoint.h>   /* For struct LHPoint */
#include <chlasm/LHKeyBoard.h>                      /* For enum LH_KEY */

#include "InterfaceMessage.h" /* For enum INTERFACE_MESSAGE_TYPES */
#include "ScriptDLL.h"        /* For enum VMType */
#include "TempleRoom.h"       /* For class TempleRoom, enum TempleRoomsEnum */

#define TEMPLE_FADE_START_LEVEL 1.2f

// Forward Declares

enum BINDABLE_ACTIONS;
enum KEYALIGN;
struct SnapShotData;

struct Temple
{
	// BW1W120 00794a00 BW1M119 0153f060
	void        CalculateTooltipsInsideCitadel(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align);
	static void UpdateFade(); // 00794280
	// BW1W120 00c2a150
	static float FadeLevel;
	// BW1W120 00e06020
	static float FadeTarget;
	// BW1W120 00e05fe0
	static bool MultiplayerCitadel;
	// BW1W120 00e05fe4
	static LH3DColor CitadelSpecular;
	// BW1W120 00e05fe8
	static LH3DColor CitadelColour;
	// BW1W120 00e0601c
	static int LeaveCitadel;
	// BW1W120 00e06024
	static LH3DColor FadeColour;
	// BW1W120 00e06028
	static int FadeCount;
	// BW1W120 00e0602c BW1M119 01b5395c
	static float DoorPosition;
	// BW1W120 00e06030 BW1M119 01b53958
	static float DoorSpeed;
	// BW1W120 00e06000
	static LHPoint ExitCameraPos;
	// BW1W120 00e05ff0
	static LHPoint ExitCameraFocus;
	// BW1W120 00e06018
	static bool UseExitCamera;

	TempleRoom* rooms[0x7];
	TempleRoom* ActiveRoom;
	TempleRoom* NextRoom;
	bool32_t    EngineInitialised;
	float       fov;
	float       field_0x2c;
	float       field_0x30;
	float       field_0x34;
	float       field_0x38;
	float       field_0x3c;
	float       field_0x40;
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
	void GoToRoom(TempleRoomsEnum room);
	// BW1W120 007946d0 BW1M119 0153f670
	void SetSelectedRoom(TempleRoomsEnum room);
	// BW1W120 00794370 BW1M119 0153f7c0
	void Draw();
	// BW1W120 007947c0 BW1M119 0153f560
	void ProcessMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);
	// BW1W120 00794830 BW1M119 0153f3f0
	void ProcessKey(LH_KEY key, unsigned short modifier);
	// BW1W120 00794900 BW1M119 0153f2a0
	bool32_t DoAction(BINDABLE_ACTIONS action);
	// BW1W120 00794a20 BW1M119 0153f010
	bool32_t StartScript(unsigned long challenge_id);
	// BW1W120 007949a0 BW1M119 0153f1d0
	unsigned long GetNumberOfChallenges();
	// BW1W120 007949b0 BW1M119 0153f170
	unsigned long GetNumberOfCompletedChallenges();
	// BW1W120 00794970 BW1M119 0153f230
	void UpdateChallenge(SnapShotData& data, unsigned long count, void** values, VMType* types, int take_picture);
	// BW1W120 007949e0 BW1M119 0153f110
	void SetCameraToLookAtSubMesh(unsigned long sub_mesh, float pitch, float yaw, float roll);
	// BW1W120 inlined BW1M119 inlined
	TempleRoom* GetActiveRoom() { return ActiveRoom; }
	// BW1W120 inlined BW1M119 015aef90
	TempleRoom*& GetRoom(TempleRoomsEnum room) { return rooms[room]; }
	// BW1W120 00793c60 BW1M119 01540790
	void InitEngine(TempleRoomsEnum room, bool32_t start_in_room, bool32_t wide_screen);
	// BW1W120 00793d00 BW1M119 01540680
	void CloseEngine();
};

#endif /* BW1_DECOMP_TEMPLE_INCLUDED_H */
