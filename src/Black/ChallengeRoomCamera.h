#ifndef BW1_DECOMP_CHALLENGE_ROOM_CAMERA_INCLUDED_H
#define BW1_DECOMP_CHALLENGE_ROOM_CAMERA_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For int32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LH3DLib/development/Zoomer.h>  /* For struct Zoomer */

#include "InnerCamera.h" /* For struct InnerCamera */

#define CHALLENGE_ROOM_CAMERA_DEFAULT_PITCH    0.6f
#define CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE 6.0f
#define CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MIN 9.0f
#define CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MAX 80.0f

struct ChallengeRoomCamera : public InnerCamera
{
	Zoomer  HeadingZoomer;
	Zoomer  PitchZoomer;
	Zoomer  DistanceZoomer;
	float   Heading;
	float   Pitch;
	float   Distance;
	float   ZoomMin;
	float   ZoomMax;
	int32_t ClickedDoor;
	int32_t RoomType;
	LHPoint Points[4];
	uint8_t Flag;
	uint8_t field_0x549[0x3];
	LHPoint EndPosition;
	bool    FocusExited;
	uint8_t field_0x559[0x3];

	// Override methods

	// BW1W120 00785300 BW1M119 011bf8a0
	virtual void Init(char* file_name);
	// BW1W120 00785250 BW1M119 011bfa50
	virtual void Reinit();
	// BW1W120 007854c0 BW1M119 011bf840
	virtual void Close();
	// BW1W120 007854d0 BW1M119 011bf7d0
	virtual void Update(InnerRoom* room, float delta_time, int click, int scroll, const LHCoord& coord, bool dragging);
	// BW1W120 007859d0 BW1M119 011be730
	virtual void UpdateMain(InnerRoom* room, float delta_time, int click, int scroll, const LHCoord& coord,
	                        bool dragging);
	// BW1W120 00785500 BW1M119 011bf700
	virtual void UpdateState(InnerRoom* room, float delta_time, int click, int scroll, const LHCoord& coord,
	                         bool dragging);
};

static_assert(sizeof(ChallengeRoomCamera) == 0x55c, "Data type is of wrong size");

#endif /* BW1_DECOMP_CHALLENGE_ROOM_CAMERA_INCLUDED_H */
