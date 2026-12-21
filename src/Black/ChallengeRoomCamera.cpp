#include "ChallengeRoomCamera.h"

#include <Lionhead/LH3DLib/development/LH3DCamera.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>

#include "ColourConstants.h" /* For White */

void ChallengeRoomCamera::Reinit()
{
	if (lh3dcamera == NULL)
	{
		ReloadCamera(filename);
	}
	LHPoint position;
	LHPoint focus;
	lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &position, &focus);
	EndPosition = position;
	LHPoint offset = focus - position;
	Heading = atan360(offset.x, offset.z) + HALF_PI_F;
	Pitch = CHALLENGE_ROOM_CAMERA_DEFAULT_PITCH;
	Distance = CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE;
	FocusExited = false;
}

void ChallengeRoomCamera::Init(char* file_name)
{
	FocusExited = false;
	InnerCamera::Init(file_name);
	FocusedSubMesh = -1;
	ZoomProgress = 0.0f;
	LHPoint position;
	LHPoint focus;
	lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &position, &focus);
	EndPosition = position;
	LHPoint offset = focus - position;
	Heading = atan360(offset.x, offset.z) + HALF_PI_F;
	Pitch = CHALLENGE_ROOM_CAMERA_DEFAULT_PITCH;
	Distance = CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE;
	ZoomMin = CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MIN;
	ZoomMax = CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MAX;
	ClickedDoor = -1;
	HeadingZoomer.SetPosition(Heading);
	PitchZoomer.SetPosition(Pitch);
	DistanceZoomer.SetPosition(Distance);
}

void ChallengeRoomCamera::Close()
{
	InnerCamera::Close();
}

void ChallengeRoomCamera::Update(InnerRoom* room, float delta_time, int click, int scroll, const LHCoord& coord,
                                 bool dragging)
{
	InnerCamera::Update(room, delta_time, click, scroll, coord, dragging);
}

void ChallengeRoomCamera::UpdateState(InnerRoom* room, float delta_time, int click, int scroll, const LHCoord& coord,
                                      bool dragging)
{
	if (RequestedState != State)
	{
		switch (RequestedState)
		{
		case INNER_CAMERA_STATE_IDLE:
			IdleTime = 0.0f;
			FocusedSubMesh = -1;
			if (State == INNER_CAMERA_STATE_FOCUSED)
			{
				Distance = CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE;
			}
			State = INNER_CAMERA_STATE_IDLE;
			break;
		case INNER_CAMERA_STATE_FOCUSED:
			State = INNER_CAMERA_STATE_FOCUSED;
			break;
		}
	}
	InnerCamera::UpdateState(room, delta_time, click, scroll, coord, dragging);
}
