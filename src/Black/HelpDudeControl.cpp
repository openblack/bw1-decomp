#include "HelpDudeControl.h"

void __stdcall HelpDudeControl::DrawCallbackStub(void* control)
{
	HelpDudeControl* self = (HelpDudeControl*)control;
	if (self != NULL && self->Updated)
	{
		self->DoDraw();
	}
}

void __stdcall HelpDudeControl::DrawTrailCallbackStub(void* control)
{
	HelpDudeControl* self = (HelpDudeControl*)control;
	if (self != NULL)
	{
		self->DoDrawTrail();
	}
}

bool32_t HelpDudeControl::IsHome(HELPDUDE_ENUM dude)
{
	return State[dude] == HELPDUDE_STATE_HOME || State[dude] == HELPDUDE_STATE_GOING_HOME;
}

void HelpDudeControl::SendHome(HELPDUDE_ENUM dude)
{
	if (State[dude] != HELPDUDE_STATE_HOME && State[dude] != HELPDUDE_STATE_GOING_HOME)
	{
		ClearPoint(dude);
		ClearLookPoint(dude);
		Dudes[dude]->FlyTo2D(GetHomePos(dude), 1.0f, false);
		State[dude] = HELPDUDE_STATE_GOING_HOME;
		StateTime[dude] = 0.0f;
	}
}

#ifndef VERSION_BW1WCI
void HelpDudeControl::SetBank(HELPDUDE_ENUM dude, const LH_AudioBank* bank)
{
	if (AudioSystem != NULL && bank != NULL)
	{
		Dudes[dude]->SetSentenceBank(AudioSystem, const_cast<LH_AudioBank*>(bank));
	}
}
#endif

void HelpDudeControl::DontTalk(HELPDUDE_ENUM dude)
{
	Dudes[dude]->StopSentence();
	InterruptCough[dude] = false;
	Talking[dude] = false;
}

void HelpDudeControl::DoDraw()
{
	Updated = false;
	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		if (State[i] != HELPDUDE_STATE_HOME && Dudes[i]->PointBlend < HELPDUDE_FRONT_POINT_BLEND)
		{
			Dudes[i]->Draw(false);
		}
	}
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
