#ifndef BW1_DECOMP_CHALLENGE_ROOM_CAMERA_INCLUDED_H
#define BW1_DECOMP_CHALLENGE_ROOM_CAMERA_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For int32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "InnerCamera.h" /* For struct InnerCamera */

struct ChallengeRoomCamera : public InnerCamera
{
	uint8_t field_0x46c[0x9c];
	float   ZoomMin;
	float   ZoomMax;
	uint8_t field_0x510[0x4];
	int32_t RoomType;
	LHPoint Points[4];
	uint8_t Flag;
	uint8_t field_0x549[0x13];

	// Override methods

	// BW1W120 00785300 BW1M119 011bf8a0
	virtual void Init(char* param_1);
	// BW1W120 00785250 BW1M119 011bfa50
	virtual void Reinit();
	// BW1W120 007854c0 BW1M119 011bf840
	virtual void Close();
	// BW1W120 007854d0 BW1M119 011bf7d0
	virtual void Update(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
	                    bool param_6);
	// BW1W120 007859d0 BW1M119 011be730
	virtual void UpdateMain(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
	                        bool param_6);
	// BW1W120 00785500 BW1M119 011bf700
	virtual void UpdateState(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
	                         bool param_6);
};

static_assert(sizeof(ChallengeRoomCamera) == 0x55c, "Data type is of wrong size");

#endif /* BW1_DECOMP_CHALLENGE_ROOM_CAMERA_INCLUDED_H */
