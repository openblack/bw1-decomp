#include "PBall.h"
#include "BallInfo.h"
#include "Utils.h" /* For struct GUtils */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHListHead.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char*, uint32_t) */
#include <math.h>                        /* For sin, cos */

// BW1W120 00d454e8 BW1M119 01a1fcc8
static LHListHead<PBall> UnusedList;

GPBallInfo GPBallInfo::Infos[1];

#ifndef VERSION_BW1W100
PBall::PBall(const MapCoords& coords, const GPBallInfo* info) : MobileObject(coords, info, NULL, 0.0f, 1.0f)
{
	SetLife(1.0f);
	State = PBALL_STATE_FREE;
	UnusedList.AddToFirst(this);
}

PBall::~PBall() {}

void PBall::Draw()
{
	if (State != PBALL_STATE_HIDDEN)
	{
		MobileObject::Draw();
	}
}

uint32_t PBall::Process()
{
	return 1;
}

PBall* PBall::Create(const MapCoords& coords, const GPBallInfo* info)
{
	PBall* ball = NEW(57) PBall(coords, info);
	if (ball != NULL)
	{
		ball->SetScale(1.0f);
		ball->CallVirtualFunctionsForCreation(coords);
	}
	return ball;
}

void PBall::ProcessBalls()
{
	FOREACH_LH_LIST_HEAD_SAFE(PBall, ball, UnusedList)
	{
		ball->Process();
	}
}

bool32_t PBall::KickBallAtAngle(int angle, float speed, float lift)
{
	if (!IsMoving())
	{
		if (IsObjectInMap())
		{
			float   scawen_angle = GUtils::ConvertGameAngleToScawenAngle(angle);
			LHPoint velocity((float)sin(scawen_angle) * speed, lift, -(float)cos(scawen_angle) * speed);
			InitialisePhysics(velocity, LHPoint(0.0f, 0.0f, 0.0f), NULL, true, NULL);
			return true;
		}
	}
	return false;
}

bool32_t PBall::KickBall(const MapCoords& destination, float speed, float lift)
{
	short angle = (short)(GUtils::GetAngleFromXZ(Pos, destination) & 0x7FF);
	return KickBallAtAngle(angle, speed, lift);
}
#endif
