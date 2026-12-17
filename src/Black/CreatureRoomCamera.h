#ifndef BW1_DECOMP_CREATURE_ROOM_CAMERA_INCLUDED_H
#define BW1_DECOMP_CREATURE_ROOM_CAMERA_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

#include "InnerCamera.h" /* For struct InnerCamera */

enum CREATURE_ROOM_GROUP
{
	CREATURE_ROOM_GROUP_NONE = -1,
	CREATURE_ROOM_GROUP_0 = 0,
	CREATURE_ROOM_GROUP_CREATURE = 1,
	CREATURE_ROOM_GROUP_ATTACK_DUMMIES = 2,
	CREATURE_ROOM_GROUP_MAGIC_PLINTHS = 3,
	CREATURE_ROOM_GROUP_EXIT = 4,
};

// Forward Declares

struct InnerRoom;
struct LHCoord;

struct CreatureRoomCamera : public InnerCamera
{
public:
	float               field_0x46c;
	float               TargetZoom;
	uint8_t             field_0x474[0x1c];
	LHPoint             Focus;    /* 0x490 */
	LHPoint             Position; /* 0x49c */
	uint32_t            field_0x4a8;
	CREATURE_ROOM_GROUP FocusedGroup; /* 0x4ac */
	CREATURE_ROOM_GROUP HighlightedGroup;
	uint8_t             field_0x4b4[0x10];

	// Override methods

	// BW1W120 00789da0 BW1M119 0128cb40
	virtual void Init(char* param_1);
	// BW1W120 00789e00 BW1M119 0128caf0
	virtual void Close();
	// BW1W120 00789e10 BW1M119 0128ca80
	virtual void Update(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
	                    bool param_6);
	// BW1W120 0078a3e0 BW1M119 0128b7f0
	virtual void UpdateMain(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
	                        bool param_6);
	// BW1W120 00789e40 BW1M119 0128c910
	virtual void UpdateState(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
	                         bool param_6);
};
static_assert(sizeof(CreatureRoomCamera) == 0x4c4, "Data type is of wrong size");

#endif /* BW1_DECOMP_CREATURE_ROOM_CAMERA_INCLUDED_H */
