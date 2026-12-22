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

#define CREATURE_ROOM_CAMERA_DISTANCE 20.0f

// Forward Declares

struct InnerRoom;
struct LHCoord;

struct CreatureRoomCamera : public InnerCamera
{
public:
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
	float               field_0x4b4;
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
