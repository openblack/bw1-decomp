#include "WorldRoomCamera.h"

#include <math.h>    /* For atan2, cos, fabs, sin, sqrt */
#include <windows.h> /* For HINSTANCE */

#include <chlasm/Enum.h> /* For enum IMMERSION_EFFECT_TYPE */

#include <Lionhead/LH3DLib/development/LH3DCamera.h> /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For struct LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For PI_F */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LHMatrix.h>   /* For struct LHMatrix */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>          /* For struct LHSystem */

#include "BindableAction.h"  /* For enum BINDABLE_ACTIONS */
#include "ColourConstants.h" /* For White */
#include "ControlMap.h"      /* For struct ControlMap */
#include "GJUtils.h"         /* For GJUtils::Max2, GJUtils::Min2 */
#include "Game.h"            /* For class GGame */
#include "Interface.h"       /* For class GInterface */
#include "MiniMap.h"         /* For class MiniMap */
#include "Script.h"          /* For class GScript */
#include "Temple.h"          /* For struct Temple */
#include "WorldRoom.h"       /* For class WorldRoom */

// BW1W120 inlined BW1M119 inlined
static inline void WrapAngle(float& angle)
{
	if (angle < -PI_F)
	{
		angle += 2.0f * PI_F;
	}
	if (angle > PI_F)
	{
		angle -= 2.0f * PI_F;
	}
}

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

void WorldRoomCamera::UpdateMain(InnerRoom* room, float delta_time, int button_state, int right_button,
                                 const LHCoord& coord, bool pressed_outside_control)
{
	// BW1W120 00e3a1e8 BW1M119 01bb04a8
	static LHPoint nearPos(0.0f, 14.400001f, 14.400001f);
	// BW1W120 00e3a1d8 BW1M119 01bb049c
	static LHPoint nearFoc(0.0f, 0.0f, 4.0f);
	// BW1W120 00e3a1c8 BW1M119 01bb0490
	static LHPoint farPos(0.0f, 8.0f, 20.0f);
	// BW1W120 00e3a1b8 BW1M119 01bb0484
	static LHPoint farFoc(0.0f, 12.0f, 0.0f);

	int door = CalcDoorHit(room, coord, 45.0f, true);
	HighlightedDoor = door;
	BlendToCameraPosition = true;
	CameraPosition = nearPos + (farPos - nearPos) * 0.7f;
	CameraFocus = nearFoc + (farFoc - nearFoc) * 0.7f;

	if (State != INNER_CAMERA_STATE_FOCUSED)
	{
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		ZoomProgress -= delta_time * 0.7f;
		if (ZoomProgress <= 0.0f)
		{
			ZoomProgress = 0.0f;
		}
	}

	switch (State)
	{
	case INNER_CAMERA_STATE_FOCUSED: {
		if (ClickedDoor < 0)
		{
			NextState = INNER_CAMERA_STATE_FREE;
		}
		current_pos = nearPos + (farPos - nearPos) * DistanceZoomer.GetCurrentValue();
		CurrentFoc = nearFoc + (farFoc - nearFoc) * DistanceZoomer.GetCurrentValue();
		LHMatrix rotation;
		rotation.SetRotationY(RotationZoomer.GetCurrentValue());
		rotation.TransformPoint(current_pos);
		rotation.TransformPoint(CurrentFoc);
		ZoomScale.y = 0.0f;
		ZoomScale.x = 0.0f;
		ZoomProgress += delta_time * 0.75f;
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		if (button_state != 0 || GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT) ||
		    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT) ||
		    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS) ||
		    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
		{
			GGame::g_game->script->StopScript("CitadelWorldRoomScrollHelp");
			NextState = INNER_CAMERA_STATE_FREE;
			TargetDistance = 1.0f;
		}
		if (ZoomProgress > 0.0f)
		{
			if (ZoomProgress > 1.0f)
			{
				ZoomProgress = 1.0f;
			}
			float blend = (1.0 - cos(ZoomProgress * PI_F)) * 0.5;
			current_pos += (ZoomPosition - current_pos) * blend;
			CurrentFoc += (ZoomFocus - CurrentFoc) * blend;
		}
		else
		{
			ZoomProgress = 0.0f;
		}
		break;
	}
	case INNER_CAMERA_STATE_FREE: {
		if (ClickedDoor >= 0)
		{
			NextState = INNER_CAMERA_STATE_FOCUSED;
		}
		if (button_state != 0)
		{
			if (ClickHitType != INNER_CAMERA_HIT_FLOOR && ClickHitType != INNER_CAMERA_HIT_WALL)
			{
				if (ClickHitType == INNER_CAMERA_HIT_NEAR)
				{
					if (PrevMouseMessage == 0)
					{
						ClickHitPos = MouseHitPos;
						LastCoordX = coord.x;
						LastCoordY = coord.y;
						ZoomFocus = ClickHitPos;
						LHPoint direction = current_pos - ZoomFocus;
						direction.FastNormalizeInline();
						ClickYaw = atan2(direction.z, direction.x);
						ClickPitch = atan2(direction.y, sqrt(direction.x * direction.x + direction.z * direction.z));
					}
					float yaw = ClickYaw - (float)(coord.x - LastCoordX) / (float)LHSystem::GetScreen().Width() * 6.0f;
					float pitch =
						(float)(coord.y - LastCoordY) / (float)LHSystem::GetScreen().Height() * 2.0f + ClickPitch;
					if (pitch > WORLD_ROOM_CAMERA_MAX_PITCH)
					{
						pitch = WORLD_ROOM_CAMERA_MAX_PITCH;
					}
					else if (pitch < WORLD_ROOM_CAMERA_MIN_PITCH)
					{
						pitch = WORLD_ROOM_CAMERA_MIN_PITCH;
					}
					ZoomPosition = ZoomFocus + LHPoint(cos(yaw) * cos(pitch), sin(pitch), sin(yaw) * cos(pitch)) *
					                               WORLD_ROOM_CAMERA_CLICK_RADIUS;
					ZoomProgress += delta_time * 2.0f;
					if (ZoomProgress > 1.0f)
					{
						ZoomProgress = 1.0f;
					}
					if (button_state == 2 && !LeavingCitadel)
					{
						Point2D mapPos;
						mapPos.x = ClickHitPos.x;
						mapPos.y = ClickHitPos.z;
						static_cast<WorldRoom*>(GGame::g_game->temple->rooms[TEMPLE_ROOM_WORLD])
							->Map->CalcPoint(ClickHitPos, &Temple::ExitCameraFocus.x, &Temple::ExitCameraFocus.z);
						Temple::ExitCameraFocus.y = LH3DIsland::GetAltitude(
							LH3DMapCoords(Temple::ExitCameraFocus.x, Temple::ExitCameraFocus.z));
						if ((float)sqrt(mapPos.x * mapPos.x + mapPos.y * mapPos.y) < 10.0f ||
						    Temple::ExitCameraFocus.y > 1.0f)
						{
							Temple::UseExitCamera = true;
							Temple::ExitCameraPos = Temple::ExitCameraFocus + LHPoint(0.0f, 50.0f, 70.0f);
							Temple::FadeLevel = 0.0f;
							Temple::FadeTarget = 1.0f;
							Temple::FadeColour = LH3DColor(0xffffffff);
							Temple::FadeCount = 0;
							if (GGame::g_game->MyInterface() != NULL)
							{
								GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS);
							}
							LeavingCitadel = true;
						}
					}
				}
			}
			else
			{
				float angle = ClickHitAngle - MouseHitAngle;
				WrapAngle(angle);
				if (PrevMouseMessage != 0)
				{
					TargetRotation = RotationZoomer.GetCurrentValue() + angle;
					TargetDistance += (float)(coord.y - LastCoordY) * delta_time * 0.06f * (1.0 - fabs(MouseOffsetX));
				}
				LastCoordX = coord.x;
				LastCoordY = coord.y;
			}
		}
		if (Temple::FadeCount != 0 && LeavingCitadel)
		{
			LeavingCitadel = false;
			Temple::LeaveCitadel = true;
		}

		// BW1W120 00e3a1fc BW1M119 016d4f4c
		static float distanceRamp = 0.0f;
		// BW1W120 00e3a200 BW1M119 016d4f44
		static float rotationRamp = 0.0f;
		float        rotationSpeed = 0.0f;
		float        distanceSpeed = 0.0f;
		if (button_state == 0)
		{
			if (MouseOffsetY > WORLD_ROOM_CAMERA_EDGE_THRESHOLD)
			{
				distanceSpeed -= (MouseOffsetY - WORLD_ROOM_CAMERA_EDGE_THRESHOLD) * 0.8f;
				distanceRamp += delta_time * 0.2f;
			}
			else if (MouseOffsetY < -WORLD_ROOM_CAMERA_EDGE_THRESHOLD)
			{
				distanceSpeed += (-MouseOffsetY - WORLD_ROOM_CAMERA_EDGE_THRESHOLD) * 0.8f;
				distanceRamp += delta_time * 0.2f;
			}
			else if (MouseHitType == INNER_CAMERA_HIT_NEAR)
			{
				distanceSpeed = -0.1f;
				distanceRamp += delta_time * 0.1f;
				if (TargetDistance < 0.333f)
				{
					distanceSpeed = distanceSpeed * 3.0f * TargetDistance;
				}
			}
			else
			{
				distanceRamp = 0.0f;
			}
		}
		distanceRamp = GJUtils::Min2(distanceRamp, 1.0f);
		rotationRamp = GJUtils::Min2(rotationRamp, 1.0f);
		if (distanceRamp < 0.0f)
		{
			distanceRamp = 0.0f;
		}
		if (rotationRamp < 0.0f)
		{
			rotationRamp = 0.0f;
		}
		TargetDistance += delta_time * 1.5f * (1.0 - cos(distanceRamp * PI_F)) * distanceSpeed;
		TargetRotation += delta_time * 1.5f * (1.0 - cos(rotationRamp * PI_F)) * rotationSpeed;

		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT))
		{
			TargetRotation += delta_time * 2.0f;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT))
		{
			TargetRotation -= delta_time * 2.0f;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS))
		{
			TargetDistance += delta_time * WORLD_ROOM_CAMERA_KEY_ZOOM_SPEED;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
		{
			TargetDistance -= delta_time * WORLD_ROOM_CAMERA_KEY_ZOOM_SPEED;
		}
		if (TargetDistance < 0.0f)
		{
			TargetDistance = 0.0f;
		}
		if (TargetDistance > 1.5)
		{
			TargetDistance = 1.5f;
		}
		RotationZoomer.SetDestination(TargetRotation, WORLD_ROOM_CAMERA_ZOOM_TIME);
		DistanceZoomer.SetDestination(TargetDistance, WORLD_ROOM_CAMERA_ZOOM_TIME);
		RotationZoomer.Update(delta_time);
		DistanceZoomer.Update(delta_time);

		current_pos = nearPos + (farPos - nearPos) * DistanceZoomer.GetCurrentValue();
		CurrentFoc = nearFoc + (farFoc - nearFoc) * DistanceZoomer.GetCurrentValue();
		LHMatrix rotation;
		rotation.SetRotationY(RotationZoomer.GetCurrentValue());
		rotation.TransformPoint(current_pos);
		rotation.TransformPoint(CurrentFoc);
		ZoomScale.y = 0.0f;
		ZoomScale.x = 0.0f;
		if (ZoomProgress > 0.0f)
		{
			if (ZoomProgress > 1.0f)
			{
				ZoomProgress = 1.0f;
			}
			float blend = (1.0 - cos(ZoomProgress * PI_F)) * 0.5;
			current_pos += (ZoomPosition - current_pos) * blend;
			CurrentFoc += (ZoomFocus - CurrentFoc) * blend;
			ZoomScale.x += ZoomProgress * 0.2f;
			ZoomScale.y += ZoomProgress * 0.2f;
		}
		else
		{
			ZoomProgress = 0.0f;
		}

		if (PrevMouseMessage == 0 && button_state != 0 && door >= 0 && door != WORLD_ROOM_DOOR_NO_ROOM)
		{
			SelectedDoor = door;
			DoorOffsets[0] = LHPoint(100.0f, 8.0f, 0.0f);
			DoorOffsets[1] = LHPoint(120.0f, 10.0f, 0.0f);
			DoorCameraPosition = LHPoint(0.0f, 25.0f, 0.0f);
			DoorCameraFocus = LHPoint(15.0f, 20.0f, 0.0f);
			LHMatrix doorRotation;
			doorRotation.SetRotationY(SelectedDoor * PI_F * 0.25f);
			doorRotation.TransformPoint(DoorCameraPosition);
			doorRotation.TransformPoint(DoorCameraFocus);
			doorRotation.TransformPoint(DoorOffsets[0]);
			doorRotation.TransformPoint(DoorOffsets[1]);
			NextState = INNER_CAMERA_STATE_THROUGH_DOOR;
			switch (SelectedDoor)
			{
			case WORLD_ROOM_DOOR_CREATURE:
				TargetRoom = TEMPLE_ROOM_CREATURE;
				break;
			case WORLD_ROOM_DOOR_GAME_OPTIONS:
				TargetRoom = TEMPLE_ROOM_GAME_OPTIONS;
				break;
			case WORLD_ROOM_DOOR_CHALLENGE:
				TargetRoom = TEMPLE_ROOM_CHALLENGE;
				break;
			case WORLD_ROOM_DOOR_UNIVERSE:
				TargetRoom = TEMPLE_ROOM_UNIVERSE;
				break;
			case WORLD_ROOM_DOOR_CREDITS:
				TargetRoom = TEMPLE_ROOM_CREDITS;
				break;
			case WORLD_ROOM_DOOR_SAVE_GAME:
				TargetRoom = TEMPLE_ROOM_SAVE_GAME;
				break;
			default:
				TargetRoom = TEMPLE_ROOM_COUNT;
				break;
			}
			if (TargetRoom != TEMPLE_ROOM_COUNT && GGame::g_game->temple->rooms[TargetRoom] != NULL)
			{
				TempleRoom* targetRoom = GGame::g_game->temple->rooms[TargetRoom];
				if (!targetRoom->IsAvailable())
				{
					NextState = State;
					if (GGame::g_game->temple->HelpSuppressed == 0)
					{
						GScript::StopHelpScripts();
						Temple::StartTempleScript("CitadelWorldRoomNotAvailable");
					}
				}
			}
		}
		break;
	}
	default:
		InnerCamera::UpdateMain(room, delta_time, button_state, right_button, coord, pressed_outside_control);
		break;
	}
}
