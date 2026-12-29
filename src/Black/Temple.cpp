#include "Temple.h"

#include <math.h> /* For sin, fabs */

#include "Audio.h"             /* For class GAudio */
#include "ChallengeRoom.h"     /* For class ChallengeRoom, struct SnapShotData */
#include "Citadel.h"           /* For class Citadel */
#include "CitadelPeople.h"     /* For class CPController */
#include "ColourConstants.h"   /* For White */
#include "ControlMap.h"        /* For struct ControlMap */
#include "CreatureRoom.h"      /* For class CreatureRoom */
#include "CreditsRoom.h"       /* For class CreditsRoom */
#include "DialogBoxBase.h"     /* For class DialogBoxBase */
#include "Game.h"              /* For class GGame */
#include "GameOptionsRoom.h"   /* For class GameOptionsRoom */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "Global.h"            /* For struct GGlobal */
#include "HelpSystem.h"        /* For class HelpSystem */
#include "InnerCamera.h"       /* For struct InnerCamera */
#include "Interface.h"         /* For class GInterface */
#include "LandAlignement.h"    /* For struct GLandAlignement */
#include "LoadingScreen.h"     /* For RenderLoadingFrame */
#include "SaveGameRoom.h"      /* For class SaveGameRoom */
#include "Script.h"            /* For class GScript */
#include "UniverseRoom.h"      /* For class UniverseRoom */
#include "WorldRoom.h"         /* For class WorldRoom */
#include "alexmfc.h"           /* For struct SetupBox */

#include <Lionhead/LH3DLib/development/LH3DFade.h>      /* For class LH3DFade */
#include <Lionhead/LH3DLib/development/LH3DMath.h>      /* For PI_F, TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h> /* For struct LH3DPrimitive */
#include <Lionhead/LH3DLib/development/LH3DTech.h>      /* For LH3DTech::g_camera, LH3DTech::g_delta_time */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                /* For NEW */
#include <chlasm/LHSample.h>                            /* For enum LH_SAMPLE */

#ifdef VERSION_BW1W130
#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For LHSystem::GloveActive */
#include <P5/P5dll.h>                       /* For class CP5DLL */
#include <P5/P5Motion.h>                    /* For nXPos, nYPos */
#endif

// BW1W120 00e06014 BW1M119 null
static uint32_t UnusedStatic = 0;

bool      Temple::UseExitCamera = false;
LHPoint   Temple::ExitCameraPos(0.0f, 0.0f, 0.0f);
LHPoint   Temple::ExitCameraFocus(0.0f, 0.0f, 0.0f);
bool32_t  Temple::LeaveCitadel = false;
float     Temple::FadeLevel = 1.0f;
float     Temple::FadeTarget = 0.0f;
uint32_t  Temple::FadeColour = 0;
int       Temple::FadeCount = 0;
int       Temple::RoomDoors[TEMPLE_ROOM_COUNT] = {-1, 5, 7, 13, 3, 9, 11};
LH3DColor Temple::CitadelColour(LH3D_COLOR_WHITE);
LH3DColor Temple::CitadelSpecular(0);
bool      Temple::MultiplayerCitadel;
float     Temple::DoorPosition = 0.0f;
float     Temple::DoorSpeed = 0.0f;

Temple::Temple()
{
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_WORLD] = NEW(52) WorldRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_CREATURE] = NEW(54) CreatureRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_CHALLENGE] = NEW(56) ChallengeRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_UNIVERSE] = NEW(58) UniverseRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_GAME_OPTIONS] = NEW(60) GameOptionsRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_SAVE_GAME] = NEW(62) SaveGameRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_CREDITS] = NEW(64) CreditsRoom;
	RenderLoadingFrame(true);
	ActiveRoom = rooms[TEMPLE_ROOM_WORLD];
	NextRoom = NULL;
	EngineInitialised = false;
	CreatureRoomTime = 0;
}

Temple::~Temple()
{
	CloseEngine();
	for (int i = 0; i < TEMPLE_ROOM_COUNT; i++)
	{
		if (rooms[i] != NULL)
		{
			delete rooms[i];
		}
	}
}

void Temple::InitEngine(TempleRoomsEnum room, bool32_t start_in_room, bool32_t wide_screen)
{
	HelpSuppressed = 0;
	LeaveCitadel = false;
	if (EngineInitialised)
	{
		return;
	}
	EngineInitialised = true;
	fov = LH3DTech::g_camera.fov;
	FadeLevel = TEMPLE_FADE_START_LEVEL;
	FadeTarget = 0.0f;
	TempleRoom::InitCommon();
	if (start_in_room)
	{
		ActiveRoom = rooms[room];
	}
	if (ActiveRoom == NULL)
	{
		ActiveRoom = rooms[TEMPLE_ROOM_WORLD];
	}
	if (NextRoom != NULL)
	{
		NextRoom->InitEngine();
	}
	if (ActiveRoom != NULL)
	{
		ActiveRoom->OnEnterRoom();
		ActiveRoom->InitEngine();
		ActiveRoom->TriggerIntroCamera(false, NULL, NULL);
	}
	rooms[TEMPLE_ROOM_WORLD]->InitEngine();
}

void Temple::CloseEngine()
{
	if (!EngineInitialised)
	{
		return;
	}
	EngineInitialised = false;
	LH3DTech::ChangeFov(fov);
	FadeTarget = 0.0f;
	for (int i = 0; i < TEMPLE_ROOM_COUNT; i++)
	{
		rooms[i]->CloseEngine();
	}
	TempleRoom::DestroyCommon();
	GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_G_FIRE_01, 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
	GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_G_WATERFLOW, 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
	FadeLevel = 1.0f;
	FadeTarget = 0.0f;
	FadeColour = LH3D_COLOR_WHITE;
	FadeCount = 0;
}

bool32_t Temple::GoToRoom(TempleRoomsEnum room)
{
	if (CurrentRoom != TEMPLE_ROOM_COUNT && room != CurrentRoom)
	{
		LeaveCitadel = true;
	}
	if (rooms[room] == ActiveRoom)
	{
		return false;
	}
	if (!rooms[room]->IsAvailable())
	{
		return false;
	}
	DialogBoxBase::HideAll();
	SetupBox::SetCurrentActiveBox(NULL);
	FadeLevel = TEMPLE_FADE_START_LEVEL;
	FadeTarget = 0.0f;
	TempleRoom* previousRoom = ActiveRoom;
	SetSelectedRoom(room);
	ActiveRoom->camera->Reinit();
	ActiveRoom->TriggerIntroCamera(true, &previousRoom->camera->ZoomerPos, &previousRoom->camera->ZoomerFoc);
	ActiveRoom->camera->NextState = INNER_CAMERA_STATE_FREE;
	ActiveRoom->camera->UpdateState(ActiveRoom->inner_room, 1.0f, 0, 0, LHCoord(0, 0), false);
	ActiveRoom->camera->Update(ActiveRoom->inner_room, 1.0f, 0, 0, LHCoord(0, 0), false);
	ActiveRoom->camera->Update(ActiveRoom->inner_room, 1.0f, 0, 0, LHCoord(0, 0), false);
	InnerRoom::FastCloseDoor();
	SetNextRoom(TEMPLE_ROOM_COUNT);
	return true;
}

void Temple::Update()
{
	Citadel* citadel = GGame::g_game->MyPlayer()->GetCitadel();
	if (citadel != NULL && citadel->People != NULL)
	{
		citadel->People->Update(LH3DTech::g_delta_time * TEMPLE_SECONDS_PER_MILLISECOND);
	}

	if (ActiveRoom == rooms[TEMPLE_ROOM_CREATURE])
	{
		CreatureRoomTime += LH3DTech::g_delta_time;
	}
	else
	{
		CreatureRoomTime -= LH3DTech::g_delta_time;
	}
	CreatureRoomTime = CLAMPED(CreatureRoomTime, 0, TEMPLE_CREATURE_ROOM_TIME_MAX);

	if (ActiveRoom != NULL)
	{
		if (ActiveRoom->camera->State == INNER_CAMERA_STATE_THROUGH_DOOR)
		{
			if (CurrentRoom != TEMPLE_ROOM_COUNT)
			{
				FadeLevel = 0.0f;
				FadeTarget = 1.0f;
				FadeColour = LH3D_COLOR_BLACK;
				FadeCount = 0;
				LeaveCitadel = true;
			}
			if (ActiveRoom->camera->DoorPhase == INNER_CAMERA_DOOR_PHASE_OPENING)
			{
				if (ActiveRoom == rooms[TEMPLE_ROOM_WORLD])
				{
					SetNextRoom(ActiveRoom->camera->TargetRoom);
					if (NextRoom != NULL && NextRoom->EngineInitialised)
					{
						NextRoom->camera->Reinit();
					}
					InnerRoom::OpenDoor(RoomDoors[ActiveRoom->camera->TargetRoom], TEMPLE_WORLD_DOOR_START,
					                    TEMPLE_WORLD_DOOR_SPEED);
				}
				else
				{
					SetNextRoom(TEMPLE_ROOM_WORLD);
					for (int i = 0; i < TEMPLE_ROOM_COUNT; i++)
					{
						if (rooms[i] == ActiveRoom)
						{
							InnerRoom::OpenDoor(RoomDoors[i], 0.0f, TEMPLE_RETURN_DOOR_SPEED);
						}
					}
				}
			}
			else if (ActiveRoom->camera->DoorPhase == INNER_CAMERA_DOOR_PHASE_COMPLETE)
			{
				if (ActiveRoom->camera->TargetRoom != TEMPLE_ROOM_COUNT && CurrentRoom == TEMPLE_ROOM_COUNT)
				{
					TempleRoom* previousRoom = ActiveRoom;
					SetSelectedRoom(ActiveRoom->camera->TargetRoom);
					ActiveRoom->TriggerIntroCamera(true, &previousRoom->camera->ZoomerPos,
					                               &previousRoom->camera->ZoomerFoc);
					SetNextRoom(TEMPLE_ROOM_COUNT);
				}
				else
				{
					FadeLevel = 1.0f;
					FadeTarget = 0.0f;
					FadeColour = LH3D_COLOR_WHITE;
					FadeCount = 0;
					LeaveCitadel = true;
				}
			}
			else if (ActiveRoom->camera->DoorPhase == INNER_CAMERA_DOOR_PHASE_SKIPPED)
			{
				if (CurrentRoom != TEMPLE_ROOM_COUNT)
				{
					FadeLevel = 0.0f;
					FadeTarget = 1.0f;
					FadeColour = LH3D_COLOR_BLACK;
					FadeCount = 0;
					LeaveCitadel = true;
				}
				else if (ActiveRoom->camera->TargetRoom == TEMPLE_ROOM_COUNT)
				{
					LeaveCitadel = true;
				}
				else
				{
					FadeLevel = TEMPLE_FADE_START_LEVEL;
					FadeTarget = 0.0f;
					TempleRoom* previousRoom = ActiveRoom;
					SetSelectedRoom(ActiveRoom->camera->TargetRoom);
					ActiveRoom->camera->Reinit();
					ActiveRoom->TriggerIntroCamera(true, &previousRoom->camera->ZoomerPos,
					                               &previousRoom->camera->ZoomerFoc);
					ActiveRoom->camera->NextState = INNER_CAMERA_STATE_FREE;
					ActiveRoom->camera->UpdateState(ActiveRoom->inner_room, 1.0f, 0, 0, LHCoord(0, 0), false);
					ActiveRoom->camera->Update(ActiveRoom->inner_room, 1.0f, 0, 0, LHCoord(0, 0), false);
					ActiveRoom->camera->Update(ActiveRoom->inner_room, 1.0f, 0, 0, LHCoord(0, 0), false);
					InnerRoom::FastCloseDoor();
					SetNextRoom(TEMPLE_ROOM_COUNT);
				}
			}
			else
			{
				InnerRoom::FastCloseDoor();
				SetNextRoom(TEMPLE_ROOM_COUNT);
			}
		}
		else
		{
			SetNextRoom(TEMPLE_ROOM_COUNT);
		}
		if (ActiveRoom->IsAvailable() == true)
		{
			ActiveRoom->Update();
		}
		else
		{
			SetSelectedRoom(TEMPLE_ROOM_COUNT);
		}
	}
	if (ActiveRoom == NULL)
	{
		SetSelectedRoom(TEMPLE_ROOM_WORLD);
	}
	if (NextRoom != NULL && NextRoom->IsAvailable() == true)
	{
		NextRoom->Update();
	}
	InnerRoom::UpdateDoorState(LH3DTech::g_delta_time * TEMPLE_SECONDS_PER_MILLISECOND);
	if (LeaveCitadel)
	{
		GGame::g_game->LeaveInsideCitadel();
		LeaveCitadel = false;
	}
}

void Temple::UpdateFade()
{
	if (FadeLevel >= FadeTarget)
	{
		FadeLevel -= LH3DTech::g_delta_time * TEMPLE_SECONDS_PER_MILLISECOND;
		if (FadeLevel < FadeTarget)
		{
			FadeLevel = FadeTarget;
			FadeCount++;
			if (FadeTarget <= 0.0f)
			{
				FadeColour = 0;
			}
		}
	}
	else
	{
		FadeLevel += LH3DTech::g_delta_time * TEMPLE_SECONDS_PER_MILLISECOND;
		if (FadeLevel > FadeTarget)
		{
			FadeLevel = FadeTarget;
			FadeCount++;
			FadeTarget = 0.0f;
		}
	}
	LH3DFade::SetColor((FadeColour & LH3D_COLOR_RGB_MASK) +
	                   ((FadeLevel > 1.0f ? LH3D_COLOR_OPAQUE : (int)(FadeLevel * LH3D_COLOR_CHANNEL_MAX)) << 24));
}

void Temple::Draw()
{
	LHPoint sun = LH3DTech::GetSun();
	LH3DTech::SetSun(LHPoint(-1000.0f, 1000.0f, -500.0f));

	float alignment = 1.0f - GLandAlignement::TargetAlignement;
	float angle = ((GetTickCount() >> 3) & TEMPLE_PULSE_MASK) * PI_F / TEMPLE_PULSE_HALF_PERIOD;
	CitadelColour = LH3DColor(LH3D_COLOR_WHITE);
	CitadelSpecular = LH3DColor(0);
	if (alignment < 0.0f)
	{
		CitadelColour = LH3DColor(TEMPLE_EVIL_COLOUR);
		CitadelSpecular.r = (sin(angle + TWO_PI * 2.0f / 3.0f) + 1.0) * TEMPLE_PULSE_AMPLITUDE;
		CitadelSpecular.g = 0;
		CitadelSpecular.b = 0;
	}
	else
	{
		CitadelSpecular.r = sin(angle) * TEMPLE_PULSE_AMPLITUDE + TEMPLE_PULSE_LEVEL;
		CitadelSpecular.g = sin(angle + TWO_PI / 3.0f) * TEMPLE_PULSE_AMPLITUDE + TEMPLE_PULSE_LEVEL;
		CitadelSpecular.b = sin(angle + TWO_PI * 2.0f / 3.0f) * TEMPLE_PULSE_AMPLITUDE + TEMPLE_PULSE_LEVEL;
	}
	CitadelColour.a = LH3D_COLOR_OPAQUE;
	CitadelSpecular.a = LH3D_COLOR_OPAQUE;
	int amount = fabs(alignment) * (double)LH3D_COLOR_CHANNEL_MAX;
	CitadelColour = LH3D_BLEND_COLOR(LH3D_COLOR_WHITE, CitadelColour.GetColor(), amount);
	CitadelSpecular = LH3D_SCALE_COLOR(CitadelSpecular.GetColor(), amount);

	FogMin = ActiveRoom != NULL ? ActiveRoom->FogMin : TEMPLE_FOG_MIN;
	FogMax = ActiveRoom != NULL ? ActiveRoom->FogMax : TEMPLE_FOG_MAX;
	FogRed = CitadelColour.GetR() / TEMPLE_FOG_COLOUR_DIVISOR;
	FogGreen = CitadelColour.GetG() / TEMPLE_FOG_COLOUR_DIVISOR;
	FogBlue = CitadelColour.GetB() / TEMPLE_FOG_COLOUR_DIVISOR;
	FogDensity = TEMPLE_FOG_DENSITY;
	LH3DPrimitive::CalcFogTable(FogRed, FogGreen, FogBlue, FogDensity, FogMin, FogMax);

	TempleRoom::DrawHandPending = true;
	bool worldRoomDrawn = false;
	if (ActiveRoom != NULL && ActiveRoom->IsAvailable() == true)
	{
		ActiveRoom->camera->PreDraw();
		if (ActiveRoom == rooms[TEMPLE_ROOM_WORLD])
		{
			worldRoomDrawn = true;
		}
		ActiveRoom->PreToolTipProcess();
		ActiveRoom->PreDraw();
		ActiveRoom->Draw();
		ActiveRoom->PostToolTipProcess();
	}
	if (NextRoom != NULL)
	{
		if (NextRoom->IsAvailable() == true)
		{
			NextRoom->PreDraw();
			NextRoom->Draw();
		}
	}
	else if (ActiveRoom != rooms[TEMPLE_ROOM_WORLD])
	{
		if (!worldRoomDrawn)
		{
			rooms[TEMPLE_ROOM_WORLD]->PreDraw();
		}
		static_cast<WorldRoom*>(rooms[TEMPLE_ROOM_WORLD])->DrawDoors();
	}
	if (ActiveRoom != NULL)
	{
		ActiveRoom->DrawHand();
	}
	LH3DTech::SetSun(sun);
#ifdef VERSION_BW1WCI
	if (ActiveRoom != NULL && ActiveRoom->IsAvailable())
	{
		ActiveRoom->DrawPostDoor();
	}
#endif
}

void Temple::SetSelectedRoom(TempleRoomsEnum room)
{
	if (ActiveRoom != NULL)
	{
		ActiveRoom->MouseState = TEMPLE_ROOM_MOUSE_IDLE;
		TempleRoom::PressedControl = 0;
	}
	if (ActiveRoom != rooms[room])
	{
		TempleRoom::MouseHeld = false;
		TempleRoom::ScrollState = 0;
		TempleRoom::HandPosition.Set(0.0f, 0.0f, 0.0f);
		TempleRoom::HandPos.Set(0.0f, 0.0f, 0.0f);
		TempleRoom::HandUp.Set(0.0f, 1.0f, 0.0f);
		rooms[room]->OnEnterRoom();
	}
	ActiveRoom = rooms[room];
	if (NextRoom == ActiveRoom)
	{
		NextRoom = NULL;
	}
	if (ActiveRoom != NULL)
	{
		ActiveRoom->MouseState = TEMPLE_ROOM_MOUSE_IDLE;
		TempleRoom::PressedControl = 0;
	}
}

void Temple::SetNextRoom(TempleRoomsEnum room)
{
	if (room >= TEMPLE_ROOM_COUNT)
	{
		NextRoom = NULL;
	}
	else
	{
		NextRoom = rooms[room];
	}
	if (NextRoom == ActiveRoom)
	{
		NextRoom = NULL;
	}
}

bool32_t Temple::ProcessMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	if (ActiveRoom != NULL)
	{
		if (GGame::g_game->help_system != NULL)
		{
#ifdef VERSION_BW1W130
			if (LHSystem::GloveActive)
			{
				LHCoord glove(nXPos, nYPos);
				GGame::g_game->help_system->ProcessInterface(&glove,
				                                             message == INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED,
				                                             message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED);
			}
			else
#endif
			{
				GInterface* gameInterface = GGame::g_game->MyInterface();
				GGame::g_game->help_system->ProcessInterface(&gameInterface->LocalScreenCursorXY,
				                                             message == INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED,
				                                             message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED);
			}
		}
		return ActiveRoom->UpdateMouse(coord, message);
	}
	return false;
}

bool32_t Temple::ProcessKey(LH_KEY key, uint16_t modifier)
{
	if (key == KB_ESCAPE && modifier == 0)
	{
		if (ActiveRoom == rooms[TEMPLE_ROOM_SAVE_GAME] && CurrentRoom != TEMPLE_ROOM_COUNT)
		{
			if (GGame::g_game != NULL)
			{
				GGame::g_game->LeaveInsideCitadel();
			}
		}
		else if (ActiveRoom != rooms[TEMPLE_ROOM_WORLD])
		{
			GoToRoom(TEMPLE_ROOM_WORLD);
		}
		else if (GGame::g_game != NULL)
		{
			GGame::g_game->LeaveInsideCitadel();
		}
		return true;
	}
	BINDABLE_ACTIONS action =
		(BINDABLE_ACTIONS)GGame::g_game->control_map->GetActionFromKeys(key, GGame::GetKeyFromModifier(modifier));
	if (action != BINDABLE_ACTION_NONE && DoAction(action))
	{
		return true;
	}
	if (ActiveRoom != NULL)
	{
		return ActiveRoom->UpdateKeyboard(key, modifier);
	}
	return false;
}

bool32_t Temple::DoAction(BINDABLE_ACTIONS action)
{
	if (GGame::g_game->GameOverStarted)
	{
		return false;
	}
	switch (action)
	{
	case BINDABLE_ACTION_ZOOM_TO_INSIDE_TEMPLE:
		if (GoToRoom(TEMPLE_ROOM_WORLD))
		{
			return true;
		}
		break;
	case BINDABLE_ACTION_ZOOM_TO_CREATURE_ROOM:
		if (GoToRoom(TEMPLE_ROOM_CREATURE))
		{
			return true;
		}
		break;
	case BINDABLE_ACTION_ZOOM_TO_CHALLENGE_ROOM:
		if (GoToRoom(TEMPLE_ROOM_CHALLENGE))
		{
			return true;
		}
		break;
	case BINDABLE_ACTION_ZOOM_TO_SAVE_GAME_ROOM:
		if (GoToRoom(TEMPLE_ROOM_SAVE_GAME))
		{
			return true;
		}
		break;
	case BINDABLE_ACTION_ZOOM_TO_OPTIONS_ROOM:
		if (GoToRoom(TEMPLE_ROOM_GAME_OPTIONS))
		{
			return true;
		}
		break;
	case BINDABLE_ACTION_ZOOM_TO_LIBRARY:
		if (GoToRoom(TEMPLE_ROOM_CREDITS))
		{
			return true;
		}
		break;
	}
	return false;
}

void Temple::UpdateChallenge(SnapShotData& data, unsigned long count, void** values, VMType* types, int take_picture)
{
	((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->UpdateChallenge(data, count, values, types, take_picture);
}

unsigned long Temple::GetNumberOfChallenges()
{
	return ((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->GetNumberOfChallenges();
}

unsigned long Temple::GetNumberOfCompletedChallenges()
{
	return ((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->GetNumberOfCompletedChallenges();
}

LHPoint Temple::GetChallengePosition(unsigned long index)
{
	return static_cast<ChallengeRoom*>(rooms[TEMPLE_ROOM_CHALLENGE])->GetChallengePosition(index);
}

void Temple::SetCameraToLookAtSubMesh(unsigned long sub_mesh, float pitch, float yaw, float roll)
{
	ActiveRoom->SetCameraToLookAtSubMesh(sub_mesh, pitch, yaw, roll);
}

void Temple::CalculateTooltipsInsideCitadel(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align)
{
	if (ActiveRoom != NULL)
	{
		ActiveRoom->CalculateTooltipsInsideCitadel(action, text, align);
	}
}

bool32_t Temple::StartScript(unsigned long challenge_id)
{
	return ((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->StartScript(challenge_id);
}

void Temple::ProcessGameTurn()
{
	if (GGame::g_game->GameFlags & GAME_FLAG_PAUSED)
	{
		GGlobal::Global.debug.ClearMessages(-1);
		GScript::g_scriptDLL->LookIn(VMScriptType_RunWhilePaused);
		GGlobal::Global.audio->ProcessAudioGameTurn();
		if (GGame::g_game->help_system)
		{
			GGame::g_game->help_system->Process();
		}
	}
}

void Temple::StartTempleScript(char* script_name)
{
	if (!GGame::g_game->IsMultiplayerGame() && !GGame::g_game->SkirmishGame)
	{
		GGame::g_game->script->StartScript(script_name);
	}
}
