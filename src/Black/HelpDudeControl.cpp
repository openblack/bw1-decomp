#include "HelpDudeControl.h"

void HelpDudeControl::DontTalk(HELPDUDE_ENUM dude)
{
	Dudes[dude]->StopSentence();
	InterruptCough[dude] = false;
	Talking[dude] = false;
}

void HelpDudeControl::SetPoint(HELPDUDE_ENUM dude, const LHPoint& point, bool32_t fly_to, float side_offset,
                               float height_offset)
{
	PointMode[dude] = HELPDUDE_POINT_MODE_3D;
	PointTarget[dude] = point;
	FlyToPoint[dude] = fly_to == true;
	PointSideOffset[dude] = side_offset;
	PointHeightOffset[dude] = height_offset;
}

void HelpDudeControl::SetPoint(HELPDUDE_ENUM dude, const LHCoord& coord)
{
	PointMode[dude] = HELPDUDE_POINT_MODE_2D;
	PointTarget[dude].x = (float)coord.x;
	PointTarget[dude].y = (float)coord.y;
	FlyToPoint[dude] = false;
}

void HelpDudeControl::ClearPoint(HELPDUDE_ENUM dude)
{
	PointMode[dude] = HELPDUDE_POINT_MODE_NONE;
}

void HelpDudeControl::SetLookPoint(HELPDUDE_ENUM dude, const LHPoint& point)
{
	HasLookPoint[dude] = true;
	LookPoint[dude] = point;
}

void HelpDudeControl::ClearLookPoint(HELPDUDE_ENUM dude)
{
	HasLookPoint[dude] = false;
}
