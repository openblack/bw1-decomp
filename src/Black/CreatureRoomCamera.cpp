#include "CreatureRoomCamera.h"

#include <math.h> /* For cos */

#include <Lionhead/LH3DLib/development/LH3DCamera.h> /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For PI_F */

#include "Camera.h"            /* For class GCamera */
#include "ColourConstants.h"   /* For White */
#include "CreatureRoom.h"      /* For class CreatureRoom */
#include "GameTimeConstants.h" /* For SecondsPerYear */

// BW1W120 00c27838
bool32_t (*CreatureRoom::ControlSetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreatureRoom::CreatureScrollCreatureSet, //
	CreatureRoom::CreatureScrollFightSet,    //
	CreatureRoom::CreatureScrollLikesSet,    //
	CreatureRoom::CreatureScrollMagicSet,    //
};

// BW1W120 00c27848
bool32_t (*CreatureRoom::ControlGetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreatureRoom::CreatureScrollCreatureGet, //
	CreatureRoom::CreatureScrollFightGet,    //
	CreatureRoom::CreatureScrollLikesGet,    //
	CreatureRoom::CreatureScrollMagicGet,    //
};

// BW1W120 00c27858
ControlDescriptionData CreatureRoom::Controls[CREATURE_ROOM_CONTROL_COUNT] = {
	{"LH_SCROLL_CREATURE"}, //
	{"LH_SCROLL_FIGHT"},    //
	{"LH_SCROLL_LIKES"},    //
	{"LH_SCROLL_MAGIC"},    //
};

void CreatureRoomCamera::Init(char* file_name)
{
	InnerCamera::Init(file_name);
	DoorHit = INNER_CAMERA_HIT_NONE;
	ClickedDoor = -1;
	ZoomProgress = 0.0f;
	CurrentZoom = 0.0f;
	TargetZoom = 0.0f;
	FocusedGroup = CREATURE_ROOM_GROUP_NONE;
	Pitch = 0.0f;
	Heading = 0.0f;
	SavedPitch = 0.0f;
	SavedHeading = 0.0f;
}

void CreatureRoomCamera::Close()
{
	InnerCamera::Close();
}

void CreatureRoomCamera::Update(InnerRoom* room, float delta_time, int mouse_message, int mouse_y, const LHCoord& coord,
                                bool mouse_down)
{
	InnerCamera::Update(room, delta_time, mouse_message, mouse_y, coord, mouse_down);
}

void CreatureRoomCamera::UpdateState(InnerRoom* room, float delta_time, int mouse_message, int mouse_y,
                                     const LHCoord& coord, bool mouse_down)
{
	if (NextState != State)
	{
		switch (NextState)
		{
		case INNER_CAMERA_STATE_FREE:
			ClickedDoor = -1;
			lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &CameraPosition, &CameraFocus);
			SavedPosition = CameraPosition;
			GCamera::GetHeadingAndPitchFromPoints(CameraPosition, CameraFocus, &Heading, &Pitch);
			SavedHeading = Heading;
			SavedPitch = Pitch;
			State = NextState;
			PitchDelta = 0.0f;
			HeadingDelta = 0.0f;
			CurrentZoom = 0.0f;
			TargetZoom = 0.0f;
			FocusedGroup = CREATURE_ROOM_GROUP_NONE;
			break;
		case INNER_CAMERA_STATE_FOCUSED:
			State = INNER_CAMERA_STATE_FOCUSED;
			break;
		}
	}
	InnerCamera::UpdateState(room, delta_time, mouse_message, mouse_y, coord, mouse_down);
}

void CreatureRoomCamera::CalcPosFoc(LHPoint* pos, LHPoint* foc, InnerRoom* room)
{
	LHPoint positionPoint;
	LHPoint focusPoint;
	focusPoint = SavedPosition;
	GCamera::SetPointFromPointDistanceHeadingAndPitch(&positionPoint, focusPoint, CREATURE_ROOM_CAMERA_DISTANCE,
	                                                  Heading, Pitch);
	focusPoint += (focusPoint - positionPoint);
	positionPoint = SavedPosition;
	if (CurrentZoom != 0.0f)
	{
		positionPoint += (Position - positionPoint) * CurrentZoom;
		focusPoint += (Focus - focusPoint) * CurrentZoom;
		if (CurrentZoom == 1.0f)
		{
			GCamera::GetHeadingAndPitchFromPoints(SavedPosition, focusPoint, &Heading, &Pitch);
		}
	}
	if (ZoomProgress > 0.0f)
	{
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		float scale = (1.0 - cos(ZoomProgress * PI_F)) * 0.5;
		positionPoint.Add((ZoomPosition - positionPoint) * scale);
		focusPoint.Add((ZoomFocus - focusPoint) * scale);
	}
	else
	{
		ZoomProgress = 0.0f;
	}
	*pos = positionPoint;
	*foc = focusPoint;
}
