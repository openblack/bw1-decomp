#include "WorldRoomCamera.h"

#include <math.h>    /* For atan2, cos, fabs, sin, sqrt */
#include <windows.h> /* For HINSTANCE */

#include <chlasm/Enum.h> /* For enum IMMERSION_EFFECT_TYPE */

#include <Lionhead/LH3DLib/development/LH3DCamera.h> /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For struct LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For PI_F */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LHMatrix.h>   /* For struct LHMatrix */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>          /* For LHSys::TheSystem */

#include "BindableAction.h"  /* For enum BINDABLE_ACTIONS */
#include "ColourConstants.h" /* For White */
#include "ControlMap.h"      /* For struct ControlMap */
#include "Game.h"            /* For class GGame */
#include "Interface.h"       /* For class GInterface */
#include "MiniMap.h"         /* For class MiniMap */
#include "Script.h"          /* For class GScript */
#include "Temple.h"          /* For struct Temple */
#include "WorldRoom.h"       /* For class WorldRoom */

void WorldRoomCamera::Init(char* file_name)
{
	InnerCamera::Init(file_name);
	SelectedDoor = -1;
	ZoomProgress = 0.0f;
	TargetRotation = 0.0f;
	TargetDistance = 0.5f;
	LeavingCitadel = false;
	RotationZoomer.SetPosition(TargetRotation);
	DistanceZoomer.SetPosition(TargetDistance);
}

void WorldRoomCamera::Close()
{
	InnerCamera::Close();
}

void WorldRoomCamera::TriggerIntro(bool snap, Zoomer3d* position, Zoomer3d* focus)
{
	LeavingCitadel = false;
	InnerCamera::TriggerIntro(snap, position, focus);
	if (snap)
	{
		float         closestTime = 0.0f;
		float         closestDistance = 1e20f;
		const LHPoint start = position != NULL ? position->GetCurrentValue() : LHPoint(LH3DTech::GetCameraPosition());
		for (float time = 0.0f; time < 3.0f; time += 0.1f)
		{
			LHPoint cameraPos;
			LHPoint cameraFoc;
			InnerCamera::ReloadCamera(NULL);
			lh3dcamera->GetCamera(NULL, (int)(time * 1000.0f), &cameraPos, &cameraFoc);
			LHPoint offset = cameraPos - start;
			float   distance = offset.GetNormeSq();
			if (distance < closestDistance)
			{
				closestTime = time;
				closestDistance = distance;
			}
		}
		StateTime = closestTime;
	}
}

void WorldRoomCamera::Update(InnerRoom* room, float delta_time, int button_state, int right_button,
                             const LHCoord& coord, bool pressed_outside_control)
{
	InnerCamera::Update(room, delta_time, button_state, right_button, coord, pressed_outside_control);
}

void WorldRoomCamera::UpdateState(InnerRoom* room, float delta_time, int button_state, int right_button,
                                  const LHCoord& coord, bool pressed_outside_control)
{
	if (NextState != State)
	{
		switch (NextState)
		{
		case INNER_CAMERA_STATE_FREE:
			ClickedDoor = -1;
			if (ZoomProgress == 1.0f || State != INNER_CAMERA_STATE_FOCUSED)
			{
				TargetDistance = 0.7f;
				TargetRotation = 0.0f;
				RotationZoomer.SetPosition(TargetRotation);
				DistanceZoomer.SetPosition(TargetDistance);
			}
			State = NextState;
			break;
		case INNER_CAMERA_STATE_FOCUSED:
			State = INNER_CAMERA_STATE_FOCUSED;
			break;
		}
	}
	InnerCamera::UpdateState(room, delta_time, button_state, right_button, coord, pressed_outside_control);
}
