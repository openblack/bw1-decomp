#ifndef BW1_DECOMP_P_BALL_INCLUDED_H
#define BW1_DECOMP_P_BALL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "BallInfo.h"     /* For class GPBallInfo */
#include "MobileObject.h" /* For struct MobileObject */

// Forward Declares

class Base;
class Object;

enum PBALL_STATE
{
	PBALL_STATE_FREE = 0x0,
	PBALL_STATE_HIDDEN = 0x2,
};

class PBall : public MobileObject
{
public:
	uint32_t          field_0x68;
	PBALL_STATE       State;
	LHListNode<PBall> next;

	// BW1W120 0063e8f0 BW1M119 null
	PBall(const MapCoords& coords, const GPBallInfo* info);

	// Override methods

	// BW1W120 0063e950 BW1M119 null
	virtual ~PBall();
	// BW1W120 0063e990 BW1M119 null
	virtual uint32_t Process();
	// BW1W120 0063e980 BW1M119 null
	virtual void Draw();

	// Static methods

	// BW1W120 0063e9a0 BW1M119 null
	static PBall* Create(const MapCoords& coords, const GPBallInfo* info);
	// BW1W120 0063ea00 BW1M119 null
	static void ProcessBalls();

	// Non-virtual methods

	// BW1W120 0063ea20 BW1M119 null
	bool32_t KickBallAtAngle(int angle, float speed, float lift);
	// BW1W120 0063eac0 BW1M119 null
	bool32_t KickBall(const MapCoords& destination, float speed, float lift);
};
static_assert(sizeof(PBall) == 0x74, "Data type is of wrong size");

inline GBaseInfo* GPBallInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = ARRAY_SIZE(Infos);
	return Infos;
}

#endif /* BW1_DECOMP_P_BALL_INCLUDED_H */
