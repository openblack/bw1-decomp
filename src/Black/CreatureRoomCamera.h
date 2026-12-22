#ifndef BW1_DECOMP_CREATURE_ROOM_CAMERA_INCLUDED_H
#define BW1_DECOMP_CREATURE_ROOM_CAMERA_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

#include <re_common.h> /* For bool32_t */

#include "InnerCamera.h" /* For struct InnerCamera */

enum CREATURE_ROOM_GROUP
{
	CREATURE_ROOM_GROUP_NONE = -1,
	CREATURE_ROOM_GROUP_0 = 0,
	CREATURE_ROOM_GROUP_CREATURE = 1,
	CREATURE_ROOM_GROUP_ATTACK_DUMMIES = 2,
	CREATURE_ROOM_GROUP_MAGIC_PLINTHS = 3,
	CREATURE_ROOM_GROUP_EXIT = 4,
	CREATURE_ROOM_GROUP_EXIT_DOOR = 5,
};

#define CREATURE_ROOM_CAMERA_DISTANCE          20.0f
#define CREATURE_ROOM_CAMERA_DOOR_DISTANCE     78.0f
#define CREATURE_ROOM_CAMERA_EXIT_HEIGHT       2.0f
#define CREATURE_ROOM_CAMERA_EXIT_FOCUS_X      229.0f
#define CREATURE_ROOM_CAMERA_EXIT_FOCUS_Z      -40.0f
#define CREATURE_ROOM_CAMERA_EXIT_POSITION_X   207.0f
#define CREATURE_ROOM_CAMERA_EXIT_POSITION_Z   -11.0f
#define CREATURE_ROOM_CAMERA_FIRST_POSITION    43
#define CREATURE_ROOM_CAMERA_FIRST_FOCUS       48
#define CREATURE_ROOM_CAMERA_LAST_FOCUS        53
#define CREATURE_ROOM_CAMERA_NUM_HIGHLIGHTS    5
#define CREATURE_ROOM_CAMERA_NO_HIGHLIGHT      1000
#define CREATURE_ROOM_CAMERA_CREATURE_OFFSET_Y 10
#define CREATURE_ROOM_CAMERA_HAND_RANGE        79.0f
#define CREATURE_ROOM_CAMERA_CLICK_RANGE       25.0f
#define CREATURE_ROOM_CAMERA_DOOR_POSITION_X   40.0f
#define CREATURE_ROOM_CAMERA_DOOR_POSITION_Y   16.0f
#define CREATURE_ROOM_CAMERA_DOOR_FOCUS_X      20.0f
#define CREATURE_ROOM_CAMERA_DOOR_FOCUS_Y      10.0f
#define CREATURE_ROOM_CAMERA_ZOOM_IN_SPEED     0.75f
#define CREATURE_ROOM_CAMERA_ZOOM_OUT_SPEED    0.7f
#define CREATURE_ROOM_CAMERA_UNFOCUS_SPEED     2.0f
#define CREATURE_ROOM_CAMERA_DRAG_THRESHOLD    3.0f
#define CREATURE_ROOM_CAMERA_TURN_SPEED        0.3f
#define CREATURE_ROOM_CAMERA_DAMPING           10.0f
#define CREATURE_ROOM_CAMERA_MAX_PITCH         (PI_F / 2.1f)
#define CREATURE_ROOM_CAMERA_ZOOM_SCALE        0.1f
#define CREATURE_ROOM_CAMERA_MIN_ZOOM_SCALE    0.15f

// Forward Declares

struct InnerRoom;
struct LHCoord;

struct CreatureRoomCamera : public InnerCamera
{
public:
	// BW1W120 00de19f0 BW1M119 01adaf18
	static LHPoint ExitFocus;
	// BW1W120 00de19e0 BW1M119 01adaf0c
	static LHPoint ExitPosition;

	float               CurrentZoom;
	float               TargetZoom;
	LHPoint             SavedPosition;
	float               Heading;
	float               Pitch;
	float               SavedHeading;
	float               SavedPitch;
	LHPoint             Focus;    /* 0x490 */
	LHPoint             Position; /* 0x49c */
	bool32_t            Dragging;
	CREATURE_ROOM_GROUP FocusedGroup; /* 0x4ac */
	CREATURE_ROOM_GROUP HighlightedGroup;
	float               HighlightedIndex;
	float               HeadingDelta;
	float               PitchDelta;
	int32_t             DoorHit;

	// Override methods

	// BW1W120 00789da0 BW1M119 0128cb40
	virtual void Init(char* file_name);
	// BW1W120 00789e00 BW1M119 0128caf0
	virtual void Close();
	// BW1W120 00789e10 BW1M119 0128ca80
	virtual void Update(InnerRoom* room, float delta_time, int mouse_message, int mouse_y, const LHCoord& coord,
	                    bool mouse_down);
	// BW1W120 0078a3e0 BW1M119 0128b7f0
	virtual void UpdateMain(InnerRoom* room, float delta_time, int mouse_message, int mouse_y, const LHCoord& coord,
	                        bool mouse_down);
	// BW1W120 00789e40 BW1M119 0128c910
	virtual void UpdateState(InnerRoom* room, float delta_time, int mouse_message, int mouse_y, const LHCoord& coord,
	                         bool mouse_down);

	// BW1W120 00789fa0 BW1M119 0128c770
	void FocusOnGroup(InnerRoom* room, int group);
	// BW1W120 0078a0c0 BW1M119 0128c460
	void CalcPosFoc(LHPoint* pos, LHPoint* foc, InnerRoom* room);
};
static_assert(sizeof(CreatureRoomCamera) == 0x4c4, "Data type is of wrong size");

#endif /* BW1_DECOMP_CREATURE_ROOM_CAMERA_INCLUDED_H */
