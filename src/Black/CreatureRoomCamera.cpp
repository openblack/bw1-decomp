#include "CreatureRoomCamera.h"

#include <math.h>    /* For cos, exp, fabs, tan */
#include <stdlib.h>  /* For abs */
#include <windows.h> /* For HINSTANCE */

#include <Lionhead/LH3DLib/development/LH3DCamera.h> /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For PI_F, SquareRoot */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>   /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LHMatrix.h>   /* For struct LHMatrix */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>          /* For LHSys */

#include "Camera.h"            /* For class GCamera */
#include "ColourConstants.h"   /* For White */
#include "ControlMap.h"        /* For class ControlMap */
#include "CreatureRoom.h"      /* For class CreatureRoom */
#include "FrontEnd.h"          /* For class FrontEnd */
#include "Game.h"              /* For class GGame */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "Player.h"            /* For class GPlayer */
#include "Script.h"            /* For class GScript */
#include "TattooEditor.h"      /* For class TattooEditor */
#include "Temple.h"            /* For struct Temple */

#if defined(VERSION_BW1W130)
#include <P5/P5dll.h>
#include <P5/P5Motion.h> /* For nXPos, nYPos */
#endif

// BW1W120 0099ec04 BW1M119 0161cea0
static const int HighlightSizes[CREATURE_ROOM_CAMERA_NUM_HIGHLIGHTS][2] = {
	{0, 0},   //
	{45, 60}, //
	{65, 35}, //
	{65, 35}, //
	{40, 50}, //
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

LHPoint CreatureRoomCamera::ExitFocus(CREATURE_ROOM_CAMERA_EXIT_FOCUS_X, CREATURE_ROOM_CAMERA_EXIT_HEIGHT,
                                      CREATURE_ROOM_CAMERA_EXIT_FOCUS_Z);
LHPoint CreatureRoomCamera::ExitPosition(CREATURE_ROOM_CAMERA_EXIT_POSITION_X, CREATURE_ROOM_CAMERA_EXIT_HEIGHT,
                                         CREATURE_ROOM_CAMERA_EXIT_POSITION_Z);

void CreatureRoomCamera::FocusOnGroup(InnerRoom* room, int group)
{
	if (group == CREATURE_ROOM_GROUP_EXIT)
	{
		return;
	}
	if (group == CREATURE_ROOM_GROUP_EXIT_DOOR)
	{
		Focus = ExitFocus;
		Position = ExitPosition;
		Temple::FadeLevel = 0.0f;
		Temple::FadeTarget = 1.0f;
		Temple::FadeColour = LH3DColor(LH3D_COLOR_WHITE).GetColor();
		Temple::FadeCount = 0;
	}
	else
	{
		LH3DMeshExtraMetrics* metrics = (LH3DMeshExtraMetrics*)room->Mesh->GetEMetricsData();
		LHPoint&              focus = metrics->Matrices[group + CREATURE_ROOM_CAMERA_FIRST_FOCUS].GetPos();
		room->Object->GetExtraPos(group + CREATURE_ROOM_CAMERA_FIRST_POSITION, &Position);
		room->Object->GetExtraPos(group + CREATURE_ROOM_CAMERA_FIRST_FOCUS, &Focus);
	}
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		if (group == CREATURE_ROOM_GROUP_ATTACK_DUMMIES)
		{
			Temple::StartTempleScript("CitadelCreatureRoomAttackDummies");
		}
		else if (group == CREATURE_ROOM_GROUP_MAGIC_PLINTHS)
		{
			Temple::StartTempleScript("CitadelCreatureRoomMagicPlinths");
		}
	}
	TargetZoom = 1.0f;
	FocusedGroup = (CREATURE_ROOM_GROUP)group;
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
		CLAMP(ZoomProgress, 0.0f, 1.0f);
		float scale = (1.0 - cos(ZoomProgress * PI_F)) * 0.5;
		positionPoint += (ZoomPosition - positionPoint) * scale;
		focusPoint += (ZoomFocus - focusPoint) * scale;
	}
	else
	{
		ZoomProgress = 0.0f;
	}
	*pos = positionPoint;
	*foc = focusPoint;
}

void CreatureRoomCamera::UpdateMain(InnerRoom* room, float delta_time, int mouse_message, int mouse_y,
                                    const LHCoord& coord, bool mouse_down)
{
	int doorHit = CalcDoorHit(room, coord, CREATURE_ROOM_CAMERA_DOOR_DISTANCE, false);
	HighlightedDoor = doorHit == 0 ? doorHit : -1;
	CameraCaptured = true;
	lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &CameraPosition, &CameraFocus);
	if (State != INNER_CAMERA_STATE_FOCUSED)
	{
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		ZoomProgress -= delta_time * CREATURE_ROOM_CAMERA_ZOOM_OUT_SPEED;
		if (ZoomProgress <= 0.0f)
		{
			ZoomProgress = 0.0f;
		}
	}
	// BW1W120 00de19d0 BW1M119 01adaf04
	static LHCoord lastCoord;
	if (FocusedGroup != CREATURE_ROOM_GROUP_EXIT_DOOR && Temple::FadeCount == 0 && Temple::FadeTarget == 1.0f)
	{
		Temple::FadeTarget = 0.0f;
	}
	switch (State)
	{
	case INNER_CAMERA_STATE_FOCUSED:
		if (ClickedDoor < 0)
		{
			NextState = INNER_CAMERA_STATE_FREE;
		}
		CalcPosFoc(&current_pos, &CurrentFoc, room);
		if ((ZoomProgress += delta_time * CREATURE_ROOM_CAMERA_ZOOM_IN_SPEED) > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		if (mouse_message != 0 || GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT) ||
		    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT) ||
		    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS) ||
		    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
		{
			GGame::g_game->script->StopScript(CREATURE_ROOM_CREATURE_SCROLL_HELP_SCRIPT);
			GGame::g_game->script->StopScript(CREATURE_ROOM_LIKES_SCROLL_HELP_SCRIPT);
			GGame::g_game->script->StopScript(CREATURE_ROOM_MAGIC_SCROLL_HELP_SCRIPT);
			GGame::g_game->script->StopScript(CREATURE_ROOM_FIGHT_SCROLL_HELP_SCRIPT);
			NextState = INNER_CAMERA_STATE_FREE;
		}
		break;
	case INNER_CAMERA_STATE_FREE: {
		if (ClickedDoor >= 0)
		{
			NextState = INNER_CAMERA_STATE_FOCUSED;
		}
		LHPoint hand = TempleRoom::HandPos;
		LHPoint camera = *LH3DTech::GetCameraPosition();
		float   cameraDistance = hand.GetRange(camera);
		if (hand.GetNorme() < CREATURE_ROOM_CAMERA_HAND_RANGE)
		{
			if ((PrevMouseMessage == 0 && mouse_message != 0 && doorHit == 0) ||
			    (mouse_message != 0 && doorHit == DoorHit && cameraDistance < CREATURE_ROOM_CAMERA_CLICK_RANGE))
			{
				DoorHit = doorHit;
				DoorOffsets[0] =
					LHPoint(CREATURE_ROOM_CAMERA_DOOR_POSITION_X, CREATURE_ROOM_CAMERA_DOOR_POSITION_Y, 0.0f);
				DoorOffsets[1] = LHPoint(CREATURE_ROOM_CAMERA_DOOR_FOCUS_X, CREATURE_ROOM_CAMERA_DOOR_FOCUS_Y, 0.0f);
				LHMatrix rotation;
				rotation.SetRotationY(PI_F * DoorHit * 0.25f);
				rotation.TransformPoint(DoorOffsets[0]);
				rotation.TransformPoint(DoorOffsets[1]);
				DoorPosition = (DoorOffsets[0] + current_pos) * 0.5f;
				DoorFocus = (DoorOffsets[1] + CurrentFoc) * 0.5f;
				DoorPosition.y = DoorOffsets[0].y;
				NextState = INNER_CAMERA_STATE_THROUGH_DOOR;
				TargetRoom = TEMPLE_ROOM_WORLD;
				TargetZoom = 0.0f;
				FocusedGroup = CREATURE_ROOM_GROUP_NONE;
			}
		}

		int highlighted = 0;
		for (int i = CREATURE_ROOM_CAMERA_FOCUS + (GGame::g_game->MyPlayer()->GetCreature() == NULL);
		     i <= CREATURE_ROOM_CAMERA_LAST_FOCUS; i++)
		{
			LHPoint point;
			if (i == CREATURE_ROOM_CAMERA_LAST_FOCUS)
			{
				point = ExitFocus;
			}
			else
			{
				room->Object->GetExtraPos(i, &point);
			}
			if (i == CREATURE_ROOM_CAMERA_FOCUS && CreatureRoom::HandOnCreature)
			{
				highlighted = i;
				break;
			}
#if defined(VERSION_BW1W130)
			int mouseX;
			int mouseY;
			if (LHSys.GloveActive)
			{
				mouseX = nXPos;
				mouseY = nYPos;
			}
			else
			{
				mouseX = LHSys.mouse.Pos().X();
				mouseY = LHSys.mouse.Pos().Y();
			}
#else
			int mouseX = LHSys.mouse.Pos().X();
			int mouseY = LHSys.mouse.Pos().Y();
#endif
			int   x;
			int   y;
			float depth;
			if (LH3DTech::ProjectPoint(&point, &x, &y, &depth))
			{
				if (i == CREATURE_ROOM_CAMERA_FOCUS)
				{
					y += CREATURE_ROOM_CAMERA_CREATURE_OFFSET_Y;
				}
				int halfWidth = HighlightSizes[i - CREATURE_ROOM_CAMERA_FOCUS][0];
				int halfHeight = HighlightSizes[i - CREATURE_ROOM_CAMERA_FOCUS][1];
				if (mouseX >= x - halfWidth && mouseX <= x + halfWidth && mouseY >= y - halfHeight &&
				    mouseY <= y + halfHeight)
				{
					highlighted = i;
					int distanceX = abs(x - mouseX);
					int distanceY = abs(y - mouseY);
				}
			}
		}
		HighlightedGroup = (CREATURE_ROOM_GROUP)(highlighted != 0 ? highlighted - CREATURE_ROOM_CAMERA_FOCUS
		                                                          : CREATURE_ROOM_GROUP_NONE);
		HighlightedIndex =
			(float)(highlighted != 0 ? highlighted - CREATURE_ROOM_CAMERA_FOCUS : CREATURE_ROOM_CAMERA_NO_HIGHLIGHT);

		if (mouse_message != 0 && PrevMouseMessage == 0)
		{
			TargetZoom = 0.0f;
			if (FocusedGroup != CREATURE_ROOM_GROUP_CREATURE)
			{
				FocusedGroup = CREATURE_ROOM_GROUP_NONE;
			}
			SavedPitch = Pitch;
			SavedHeading = Heading;
			Dragging = false;
		}
		if (FocusedGroup == CREATURE_ROOM_GROUP_CREATURE && !FrontEnd::TattooDialog->IsVisible())
		{
			FocusedGroup = CREATURE_ROOM_GROUP_NONE;
		}
		if ((mouse_message == 0 && PrevMouseMessage != 0) || mouse_message == 2)
		{
			SavedPitch = Pitch;
			SavedHeading = Heading;
			if (!Dragging && CurrentZoom == 0.0f && highlighted != 0)
			{
				FocusOnGroup(room, highlighted - CREATURE_ROOM_CAMERA_FIRST_FOCUS);
			}
		}
		int width = LHSys.screen.width;
		if (mouse_message != 0)
		{
			float deltaX = (float)(LastCoordX - coord.x) / (float)width;
			float deltaY = (float)(LastCoordY - coord.y) / (float)width;
			if (fabs(deltaX) > CREATURE_ROOM_CAMERA_DRAG_THRESHOLD / (float)width ||
			    fabs(deltaY) > CREATURE_ROOM_CAMERA_DRAG_THRESHOLD / (float)width)
			{
				Dragging = true;
			}
			float fov = LH3DTech::g_camera.fov;
			float scale = 2.0f * (float)tan(fov * 0.5f);
			deltaX *= scale;
			deltaY *= scale;
			Heading = SavedHeading + deltaX;
			Pitch = SavedPitch + deltaY;
		}

		CREATURE_ROOM_GROUP group = FocusedGroup;
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT))
		{
			HeadingDelta -= delta_time * CREATURE_ROOM_CAMERA_TURN_SPEED;
			TargetZoom = 0.0f;
			group = CREATURE_ROOM_GROUP_NONE;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT))
		{
			HeadingDelta += delta_time * CREATURE_ROOM_CAMERA_TURN_SPEED;
			TargetZoom = 0.0f;
			group = CREATURE_ROOM_GROUP_NONE;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS))
		{
			PitchDelta -= delta_time * CREATURE_ROOM_CAMERA_TURN_SPEED;
			TargetZoom = 0.0f;
			group = CREATURE_ROOM_GROUP_NONE;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
		{
			PitchDelta += delta_time * CREATURE_ROOM_CAMERA_TURN_SPEED;
			TargetZoom = 0.0f;
			group = CREATURE_ROOM_GROUP_NONE;
		}
		FocusedGroup = group;
		Heading += HeadingDelta;
		Pitch += PitchDelta;
		SavedHeading += HeadingDelta;
		SavedPitch += PitchDelta;
		SavedPitch = CLAMPED(SavedPitch, -CREATURE_ROOM_CAMERA_MAX_PITCH, CREATURE_ROOM_CAMERA_MAX_PITCH);
		while (SavedHeading < 0.0f)
		{
			SavedHeading += TWO_PI;
		}
		while (SavedHeading > TWO_PI)
		{
			SavedHeading -= TWO_PI;
		}
		Pitch = CLAMPED(Pitch, -CREATURE_ROOM_CAMERA_MAX_PITCH, CREATURE_ROOM_CAMERA_MAX_PITCH);
		while (Heading < 0.0f)
		{
			Heading += TWO_PI;
		}
		while (Heading > TWO_PI)
		{
			Heading -= TWO_PI;
		}
		ZoomScale.x = ZoomScale.y = CurrentZoom * CREATURE_ROOM_CAMERA_ZOOM_SCALE + CREATURE_ROOM_CAMERA_MIN_ZOOM_SCALE;
		float damping = exp(delta_time * -CREATURE_ROOM_CAMERA_DAMPING);
		HeadingDelta *= damping;
		PitchDelta *= damping;
		if (CurrentZoom < TargetZoom)
		{
			CurrentZoom += delta_time;
			if (CurrentZoom > TargetZoom)
			{
				CurrentZoom = TargetZoom;
			}
			if (CurrentZoom == 1.0f && FocusedGroup == CREATURE_ROOM_GROUP_EXIT_DOOR)
			{
				Temple::FadeLevel = 1.0f;
				Temple::FadeTarget = 0.0f;
				Temple::FadeColour = LH3DColor(LH3D_COLOR_WHITE).GetColor();
				Temple::FadeCount = 0;
				Temple::LeaveCitadel = true;
			}
		}
		else if (CurrentZoom > TargetZoom)
		{
			CurrentZoom -= delta_time * CREATURE_ROOM_CAMERA_UNFOCUS_SPEED;
			if (CurrentZoom < TargetZoom)
			{
				CurrentZoom = TargetZoom;
			}
		}
		CalcPosFoc(&current_pos, &CurrentFoc, room);
		break;
	}
	default:
		InnerCamera::UpdateMain(room, delta_time, mouse_message, mouse_y, coord, mouse_down);
		break;
	}
	lastCoord = coord;
}
