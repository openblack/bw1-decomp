#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "InterfaceMessageProcess.h"
#include "InterfaceMessageBuffer.h"

#include "ColourConstants.h" /* For White */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include <string.h>                      /* For memcpy */

#include "Arena.h"
#include "ControlHand.h"
#include "Creature.h"
#include "Creature3D.h"
#include "CreaturePhysical.h"
#include "FireEffect.h"
#include "FireFly.h"
#include "Game.h"
#include "VirtualInfluence.h"
#include "WorshipSpellIcon.h"
#include "HelpProfile.h"
#include "InterfaceStatus.h"
#include "Object.h"
#include "ParticleContainer.h"
#include "Player.h"
#include "PlayerName.h"
#include "Reaction.h"
#include "Camera.h"
#include "CameraModeNew3.h"
#include "HelpSystem.h"
#include "LeashStatus.h"
#include "Script.h"
#include "Utils.h"
#include <Lionhead/LH3DLib/development/LH3DDivers.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

#include "Interface.h"

#if defined(VERSION_BW1W130)
#include <P5/P5dll.h>
#include <P5/P5Motion.h>
#endif

#ifdef VERSION_BW1W100
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 3)
#endif

LHReleasedOSFile GInterfaceMessageBuffer::RecordFile;

// clang-format off
GInterfaceMessageProcess GInterfaceMessageProcess::Table[INTERFACE_MESSAGE_TYPES_NO_BUTTON_PRESSED] = {
	{&GInterface::MessageSetScreenCursorXY, INTERFACE_MESSAGE_PROCESS_TYPE_COORD, &GInterface::LocalMessageSetScreenCursorXY, false},
	{(GInterfaceMessageCoordFunc)&GInterface::MessageSetSelect, INTERFACE_MESSAGE_PROCESS_TYPE_NO_ARGUMENT, NULL, true},
	{(GInterfaceMessageCoordFunc)&GInterface::MessageSetSelectLockOff, INTERFACE_MESSAGE_PROCESS_TYPE_NO_ARGUMENT, NULL, true},
	{(GInterfaceMessageCoordFunc)&GInterface::MessageSetApply, INTERFACE_MESSAGE_PROCESS_TYPE_NO_ARGUMENT, NULL, true},
	{(GInterfaceMessageCoordFunc)&GInterface::MessageSetApplyLockOff, INTERFACE_MESSAGE_PROCESS_TYPE_NO_ARGUMENT, NULL, true},
	{(GInterfaceMessageCoordFunc)&GInterface::MessageSetScrollZoomToPos, INTERFACE_MESSAGE_PROCESS_TYPE_NO_ARGUMENT, NULL, true},
	{(GInterfaceMessageCoordFunc)&GInterface::MessageSetDoubleApply, INTERFACE_MESSAGE_PROCESS_TYPE_NO_ARGUMENT, NULL, true},
};
// clang-format on

bool32_t GInterface::MessageSetSelect()
{
	if (!flags.IsLocked() || flags.IsLandscapeLocked())
	{
		flags.Select = 1;
	}
	flags.SelectHeld = 1;
	return true;
}

bool32_t GInterface::MessageSetSelectLockOff()
{
	flags.SelectLockOff = 1;
	flags.SelectHeld = 0;
	return true;
}

bool32_t GInterface::MessageSetApply()
{
	if (!flags.IsLocked() || flags.IsLandscapeLocked())
	{
		flags.SetApply();
	}
	flags.SetZoom();
	return true;
}

bool32_t GInterface::MessageSetDoubleApply()
{
	if (!flags.IsLocked() || flags.IsLandscapeLocked())
	{
		flags.DoubleApply = 1;
		if (!flags.IsLocked() || flags.IsLandscapeLocked())
		{
			flags.Apply = 1;
		}
		flags.SetZoom();
	}
	flags.SetZoom();
	return true;
}

bool32_t GInterface::MessageSetApplyLockOff()
{
	flags.ApplyLockOff = 1;
	flags.Zoom = 0;
	return true;
}

bool32_t GInterface::MessageSetScreenCursorXY(LHCoord* coord)
{
	LHCoord change(coord->X() - ScreenCursorXY.X(), coord->Y() - ScreenCursorXY.Y());
	SetScreenCursorChangeXY(&change);
	ScreenCursorXY = *coord;
	UpdateHelpProfile();
	return true;
}

bool32_t GInterface::MessageSetScrollZoomToPos()
{
	if (IsActive() && ActionState != INTERFACE_ACTION_STATE_GUI)
	{
		flags.DoubleClicked = 1;
	}
	return true;
}

bool32_t GInterface::LocalMessageSetScreenCursorXY(LHCoord* coord)
{
	AddLocalScreenCursorXY(coord);
	SendScreenCursorCollision(coord);
	AddToRSystem(coord);
	return true;
}

void GInterface::PreMessageProcess()
{
	if (!flags.IsLocked())
	{
		flags.Flags = 0;
	}
}

void GInterface::ProcessMessageBuffer()
{
	GInterfaceCollide collide = GetCollide();
	bool32_t          processed = false;

	if (IsPlayBack(0))
	{
		NextPlayBack(0, &processed);
	}
	else
	{
		for (int i = 0; i < MessageBuffers.Count; i++)
		{
			PreMessageProcess();
			GInterfaceMessage* message = &MessageBuffers.Messages[(unsigned short)i];
			MessageBuffers.RecordCheck(message);
			processed |= ProcessMessage(message);
		}
	}

	if (!processed)
	{
		InterfaceActionProcess();
	}
	MessageBuffers.Count = 0;
	if (flags.IsLocked())
	{
		collide.SetObject(Collide.GetObjectA(), FLT_MAX);
	}
	Collide = collide;
}

bool32_t GInterface::ProcessMessage(GInterfaceMessage* message)
{
#ifndef VERSION_BW1W100
	if (!flags.IsLocked())
#endif
		SetCollide(message->GetCollide());

	bool32_t                   result = true;
	GInterfaceMessageCoordFunc process = GInterfaceMessageProcess::Get(message->Message).Process;
	if (process != NULL)
	{
		switch (GInterfaceMessageProcess::Get(message->Message).Type)
		{
		case INTERFACE_MESSAGE_PROCESS_TYPE_COORD:
			result = (this->*GInterfaceMessageProcess::Get(message->Message).Process)(&message->Position);
			break;
		case INTERFACE_MESSAGE_PROCESS_TYPE_NO_ARGUMENT:
			result = (this->*(GInterfaceMessageFunc)GInterfaceMessageProcess::Get(message->Message).Process)();
			break;
		}
	}

	if (result == true)
	{
		process = GInterfaceMessageProcess::Get(message->Message).LocalProcess;
		if (process != NULL)
		{
			switch (GInterfaceMessageProcess::Get(message->Message).Type)
			{
			case INTERFACE_MESSAGE_PROCESS_TYPE_COORD:
				(this->*GInterfaceMessageProcess::Get(message->Message).LocalProcess)(&message->Position);
				break;
			case INTERFACE_MESSAGE_PROCESS_TYPE_NO_ARGUMENT:
				(this->*(GInterfaceMessageFunc)GInterfaceMessageProcess::Get(message->Message).LocalProcess)();
				break;
			}
		}
	}

	if (GInterfaceMessageProcess::Get(message->Message).AlwaysProcess || flags.IsSelect())
	{
		InterfaceActionProcess();
		return true;
	}
	return false;
}

bool32_t GInterface::SendMessageA(INTERFACE_MESSAGE_TYPES message, LHCoord* coord)
{
	if (GInterfaceMessageProcess::Table[message].Process != NULL)
	{
		if (GInterfaceMessageProcess::Table[message].Type != INTERFACE_MESSAGE_PROCESS_TYPE_COORD)
		{
			return false;
		}
		MessageBuffers.Add(message, &Collide, coord);
	}
	return true;
}

bool32_t GInterface::SendMessageA(INTERFACE_MESSAGE_TYPES message)
{
	if (GInterfaceMessageProcess::Table[message].Process != NULL)
	{
		if (GInterfaceMessageProcess::Table[message].Type != INTERFACE_MESSAGE_PROCESS_TYPE_NO_ARGUMENT)
		{
			return false;
		}
		MessageBuffers.Add(message, &Collide);
	}
	return true;
}

GInterfaceMessageBuffer::~GInterfaceMessageBuffer()
{
	if (Messages != NULL)
	{
		delete[] Messages;
		Messages = NULL;
	}
}

bool32_t GInterfaceMessageBuffer::Init(unsigned short size)
{
	if (Messages == NULL)
	{
		Messages = NEW(308) GInterfaceMessage[size];
		Capacity = size;
	}
	Count = 0;
	return Messages != NULL;
}

bool32_t GInterfaceMessageBuffer::Add(INTERFACE_MESSAGE_TYPES message, GInterfaceCollide* collide, LHCoord* position)
{
	if (Count < Capacity)
	{
		GInterfaceMessage* entry = &Messages[Count++];
		entry->SetMessage(message);
		entry->SetCollide(collide);
		entry->Position = *position;
		return true;
	}
	return false;
}

bool32_t GInterfaceMessageBuffer::Add(INTERFACE_MESSAGE_TYPES message, GInterfaceCollide* collide)
{
	if (Count < Capacity)
	{
		GInterfaceMessage* entry = &Messages[Count++];
		entry->SetMessage(message);
		entry->SetCollide(collide);
		return true;
	}
	return false;
}

bool32_t GInterface::RemoveCurrentHandObjectAndPlaceOnMap(const MapCoords& pos, Object* object)
{
	if (RemoveFromCurrentHand() == object)
	{
		object->Pos = pos;
		object->InsertMapObject();
		return true;
	}
	return false;
}

GAME_RETURNS GInterface::ApplyChangesToHand(GAME_RETURNS ret, Object* object, const MapCoords* coords)
{
	if (ret == GAME_RETURNS_TO_BE_DELETED)
		return GAME_RETURNS_NONE;
	if (ret != GAME_RETURNS_RESOURCE_TAKEN)
	{
		if (ret == GAME_RETURNS_KEEP_IN_HAND || object == status->GetFirstObjectInCurrentHand())
		{
			Reaction::SetActiveAllReactionsInitiatedByObject(object, true);
			if (ret == GAME_RETURNS_REMOVE_FROM_HAND)
			{
				if (RemoveFromCurrentHand() != object)
					return GAME_RETURNS_NONE;
			}
			else if (ret == GAME_RETURNS_PLACE_ON_MAP)
			{
				if (coords == NULL)
					return GAME_RETURNS_NONE;
				RemoveCurrentHandObjectAndPlaceOnMap(*coords, object);
			}
			else if (ret == GAME_RETURNS_REMOVE_FROM_STATUS_HAND)
			{
				status->RemoveFromCurrentHand();
			}
		}
	}
	return ret;
}

bool32_t GInterface::ApplyInterfaceObjectToHandObject(Object* object, GestureSystemPacketData* data)
{
	MapCoords pos;
	InterfaceActionApplyRecievedPacket();
	if (object == NULL || !object->IsInteractable() || !status->ObjectHeldInHand())
	{
		InterfaceActionForceToNormal();
		return true;
	}
	Object* held = status->GetFirstObjectInCurrentHand();
	if (held == NULL)
		return false;
	if (held->IsInteractable() && held->ValidToApplyThisToObject(GetStatus(), object) == true)
	{
		pos = object->Pos;
		GAME_RETURNS ret = (GAME_RETURNS)held->ApplyThisToObject(GetStatus(), object, data);
		if (this == GGame::g_game->MyInterface())
		{
			if (object->IsSacrificeAltar())
				GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_7);
			else
				GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_6);
		}
		return ApplyChangesToHand(ret, held, &pos);
	}
	return false;
}

bool32_t GInterface::GiveHandObjectToInterfaceObject(Object* object, bool32_t hand_orientation)
{
	InterfaceActionApplyRecievedPacket();
	Object* held = status->GetFirstObjectInCurrentHand();
	if (object == NULL || !object->IsInteractable() || held == NULL || !held->IsInteractable())
	{
		InterfaceActionForceToNormal();
		return true;
	}
	if (object->InterfaceValidToGiveObject(GetStatus(), held) != true)
		return true;
	if (GGame::g_game->MyInterface() == this)
		GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_5);
	Creature* creature = dynamic_cast<Creature*>(object);
	if (creature != NULL && !creature->IsInHandInteract())
	{
		if (GGame::g_game->MyInterface() == this)
			GetRenderHand()->GiveToCreature(creature);
		creature->GetCreature3D()->HandOrientation = hand_orientation;
		creature->TakeFromPlayersHand(GetStatus());
		return true;
	}
	GAME_RETURNS ret = object->InterfaceGiveObject(GetStatus(), held);
	return ApplyChangesToHand(ret, held, NULL);
}

bool32_t GInterface::ApplyCoordToHandObject(GestureSystemPacketData* data)
{
	LHPoint   position = data->Position;
	MapCoords coords(position);
	InterfaceActionApplyRecievedPacket();
	if (!status->ObjectHeldInHand())
	{
		InterfaceActionForceToNormal();
		return false;
	}
	Object* held = status->GetFirstObjectInCurrentHand();
	status->influence->Process();
	if (held->IsAvailable() && held->ValidToApplyThisToMapCoord(GetStatus(), coords) == true)
	{
		GAME_RETURNS ret = (GAME_RETURNS)held->ApplyThisToMapCoord(GetStatus(), coords, data);
		return ApplyChangesToHand(ret, held, &coords);
	}
	return false;
}

bool32_t GInterface::SelectMapCoordToFight(const MapCoords& coords)
{
	Object* fighter = GetFightingObject();
	GArena* arena = dynamic_cast<GArena*>(fighter);
	if (arena != NULL)
	{
		if (arena->LinkedThing != NULL && arena->LinkedThing != GGame::g_game->MyInterfaceStatus())
			return true;
		if (arena->LinkedThing == NULL)
			arena->LinkedThing = status;
	}
	InterfaceActionApplyRecievedPacket();
	if (fighter != NULL && fighter->IsAvailable() &&
	    fighter->ValidToSelectFightThisToMapCoord(GetStatus(), coords) == true)
		return fighter->SelectFightThisToMapCoord(GetStatus(), coords) == true;
	GParticleContainer::CreateSpotVisual(coords, SPOT_VISUAL_COMMAND_FAIL, 1.0f, fighter);
	return true;
}

bool32_t GInterface::ApplyMapCoordToFight(const MapCoords& coords)
{
	Object* fighter = GetFightingObject();
	GArena* arena = dynamic_cast<GArena*>(fighter);
	if (arena != NULL)
	{
		if (arena->LinkedThing != NULL && arena->LinkedThing != GGame::g_game->MyInterfaceStatus())
			return true;
		if (arena->LinkedThing == NULL)
			arena->LinkedThing = status;
	}
	InterfaceActionApplyRecievedPacket();
	if (fighter != NULL && fighter->IsAvailable() &&
	    fighter->ValidToApplyFightThisToMapCoord(GetStatus(), coords) == true)
		return fighter->ApplyFightThisToMapCoord(GetStatus(), coords) == true;
	GParticleContainer::CreateSpotVisual(coords, SPOT_VISUAL_COMMAND_FAIL, 1.0f, fighter);
	return true;
}

bool32_t GInterface::TapInterfaceObject(Object* object)
{
	if (object != NULL && object->IsInteractable() && object->InterfaceValidToTap(GetStatus()) == true)
	{
		if (this == GGame::g_game->MyInterface())
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_8);
		if (object->IsRock())
			GetPlayer()->ConsiderMakingCreatureMimicPlayer(GetStatus(), DETECTED_PLAYER_ACTION_BREAK_ROCKS, object,
			                                               MAGIC_TYPE_NONE);
		return object->InterfaceTap(GetStatus());
	}
	return false;
}

bool32_t GInterface::PlaceObjectInMagicHand(Object* object)
{
	if (object != NULL && object->IsInteractable() && status->IsSpaceInHands() && !object->IsInMagicHand() &&
	    object->ValidForPlaceInHand(GetStatus()) == true && !object->IsCannotBePickedUp() &&
	    !(object->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_LOCKED_SELECT) &&
	    !(object->GameThing::Flags & GAME_THING_FLAG_PSYS_FLYING))
	{
		uint32_t placed = object->InterfaceSetInMagicHand(GetStatus());
		if (object->GetFireEffect() != NULL)
			object->GetFireEffect()->StartedMoving(!object->IsVillager(NULL));
		if (placed == true)
		{
			FireFly::CheckForFireFly(object->Pos);
			if (status->AddToCurrentHandArray(object) == true)
			{
				Reaction::CreateReaction(GetStatus(), REACTION_REACT_TO_HAND_PICK_UP, GetPlayer(), true);
				if (this == GGame::g_game->MyInterface())
				{
					if (object->InPhysics && object->Pos.Altitude() >= 0.0f)
						GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_3);
					else
						GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_2);
				}
			}
			else
			{
				InterfaceActionForceToNormal();
				if (object->IsAvailable())
					object->InsertMapObject();
				return false;
			}
		}
		else
		{
			InterfaceActionForceToNormal();
		}
		if (this == GGame::g_game->MyInterface())
		{
			Object* first = GetStatus()->GetFirstObjectInCurrentHand();
			GetRenderHand()->SetHeldObject(first);
		}
		return true;
	}
	InterfaceActionForceToNormal();
	return false;
}

bool32_t GInterface::ApplyUnlockProcess(Object* object, unsigned long unlock_value)
{
	status->UnlockValue = unlock_value;
	if (object != NULL && object->IsInteractable())
		return object->ApplyUnlockProcess(GetStatus());
	InterfaceActionForceToNormal();
	return false;
}

bool32_t GInterface::EmptyHand()
{
	if (status->ObjectHeldInHand())
	{
		Object* held = status->GetFirstObjectInCurrentHand();
		if (held->IsAvailable())
		{
			GAME_RETURNS ret = (GAME_RETURNS)held->ThrowObjectFromHand(GetStatus(), true);
			if (ret != GAME_RETURNS_RESOURCE_TAKEN)
				return ApplyChangesToHand(ret, held, NULL);
		}
	}
	return true;
}

bool32_t GInterface::StartLockedSelect(Object* object)
{
	if (object != NULL && object->IsInteractable() && !object->IsInHandInteract())
	{
		object->NetworkFriendlyStartLockedSelect(GetStatus());
		status->SetObjectInteract(object);
		object->Flags |= GAME_THING_WITH_POS_FLAG_INTERACTING;
		Creature* creature = dynamic_cast<Creature*>(object);
		if (creature != NULL)
		{
			LH3DCreature* creature3d = creature->GetCreature3D();
			memcpy(creature3d->SafeBuffer1, creature3d->SafeBuffer0, creature3d->NumBoneMatrices * sizeof(LHMatrix));
			creature->DestroySpell();
		}
		return true;
	}
	InterfaceActionForceToNormal();
	return false;
}

bool32_t GInterface::EndLockedSelect(Object* object)
{
	if (object == NULL || !object->IsInteractable())
	{
		InterfaceActionForceToNormal();
		if (object == NULL)
			return false;
	}
	object->NetworkFriendlyEndLockedSelect(GetStatus());
	status->SetObjectInteract(NULL);
	object->Flags &= ~GAME_THING_WITH_POS_FLAG_INTERACTING;
	return true;
}

bool32_t GInterface::InteractWithMapCoordObject(Object* object)
{
	if (object != NULL && object->IsInteractable() && object->InterfaceValidToInteractAsMapCoordsObject(GetStatus()))
		return object->InterfaceInteractAsMapCoordsObject(GetStatus());
	InterfaceActionForceToNormal();
	return false;
}

bool32_t GInterface::FightApplyToObject(Object* object, unsigned long action)
{
	Creature* creature;
	if (object != NULL && object->IsInteractable() && (creature = GetPlayer()->creature.Get()) != NULL)
	{
		creature->physical->Creature3d->AddToFightQueue(action, false);
		return true;
	}
	return false;
}

bool32_t GInterface::EndFightToObject(unsigned long time)
{
	GetPlayer()->creature->physical->Creature3d->ValidateFightEvent(time);
	return true;
}

bool32_t GInterface::FightSelectToObject(Object* object, unsigned long action)
{
	Creature* creature;
	if (object != NULL && object->IsInteractable() && (creature = GetPlayer()->creature.Get()) != NULL)
	{
		creature->physical->Creature3d->AddToFightQueue(action, true);
		return true;
	}
	return false;
}

bool32_t GInterface::InterfaceRequestSpell(SPELL_SEED_TYPE type)
{
	GPlayer* player = GetPlayer();
	if (player->ValidForRequestSpell(GetStatus(), type) == true)
		return player->RequestSpell(GetStatus(), type);
	return false;
}

bool32_t GInterface::InterfaceRequestSpellPrevious()
{
	GPlayer* player = GetPlayer();
	if (player->ValidForRequestSpellPrevious(GetStatus()) == true)
		return player->RequestSpellPrevious(GetStatus());
	return false;
}

bool32_t GInterface::RequestPowerUp(WorshipSpellIcon* icon, POWER_UP_TYPE type)
{
	if (icon != NULL && icon->ValidForRequestSpellPowerUp(GetStatus(), type) == true)
		return icon->RequestSpellPowerUp(GetStatus(), type);
	return false;
}

// BW1W120 0054a770 BW1M119 0107d6c0
void SetTurnOffMouseMove(bool turn_off);

// BW1W120 00d18854 BW1M119 01b1de08
static uint32_t PlayBackPosition;
// BW1W120 00d18858 BW1M119 01b1de04
static uint32_t PlayBackSize;

inline void GInterfaceCollide::ClearPos()
{
	pos.Clear();
	PosDistance = FLT_MAX;
}

inline float GInterfaceCollide::GetObjectDistance() const
{
	return ObjectDistance;
}

inline void GInterfaceCollide::ClearBubble()
{
	bubble = NULL;
	BubbleDistance = FLT_MAX;
}

void GInterface::StartRecording()
{
	GGame::g_game->SetSpeed(1.0f);
	if (!GGame::g_game->help_system->WideScreen)
		GGame::g_game->help_system->SetWideScreen(true, 0);
	GGame::g_game->help_system->SetWideScreenTrasitionOff();
	MessageBuffers.StartRecording();
	ignore_special_mouse_moves = true;
}

void GInterface::EndRecording()
{
	MessageBuffers.EndRecording();
	ignore_special_mouse_moves = false;
}

bool32_t GInterface::IsRecording()
{
	return MessageBuffers.Recording;
}

void GInterface::StartPlayBack(char* path, uint32_t task, bool32_t without_hand_modify)
{
	if (!without_hand_modify)
	{
		if (GetStatus()->HandHoldingSomething)
			InterfaceActionSetEmptyHandPacket();
		GetPlayer()->CancelAllSpellsCharging(GetStatus());
		if (GetStatus()->LeashStatus->IsActivated() && GetStatus()->LeashStatus->ObjectAttachedTo == NULL)
			GetStatus()->LeashStatus->SetOn(GetPlayer()->GetCreature(), false);
	}
	if (PlayBack)
		EndPlayBack();
	GGame::g_game->SetSpeed(1.0f);
	PlayBackTask = task;
	if (!GGame::g_game->help_system->WideScreen)
		GGame::g_game->help_system->SetWideScreen(true, 0);
	GGame::g_game->help_system->SetWideScreenTrasitionOff();
	GGame::g_game->MyInterface()->SetActive(true);
	LH_FILE_RESULT result;
	if (path != NULL)
		result = file.Open(path, LH_FILE_READ_ONLY);
	else
		result = file.Open(INTERFACE_RECORD_FILE_PATH, LH_FILE_READ_ONLY);
	file.Seek(0, LH_SEEK_END, &PlayBackSize);
	file.Seek(0, LH_SEEK_BEGIN, NULL);
	PlayBackPosition = 0;
	if (result == LH_FILE_RESULT_OK)
	{
		PlayBackStartTime = NextPlayBack(true, NULL);
		PlayBackStartRenderTime = GGame::g_game->RenderTime;
		PlayBack = true;
		SetTurnOffMouseMove(true);
	}
	else
	{
		PlayBack = false;
	}
}

int GInterface::NextPlayBack(bool32_t single_record, bool32_t* processed)
{
	GInterfaceMessageRecord record;
	LHCoord                 coord;
	GInterfaceMessage       message;
	bool32_t                result = false;
	GInterfaceCollide       collide;
	size_t                  read;
	uint32_t                time = GGame::g_game->RenderTime;

	file.Read(&record, sizeof(record), &read);
	PlayBackPosition += read;
	GGame::g_game->SetSpeed(1.0f);
	uint32_t index = PlayBackPosition / sizeof(record);
	uint32_t count = PlayBackSize / sizeof(record);
	while (read == sizeof(record))
	{
		if (single_record || record.RenderTime - PlayBackStartTime <= time - PlayBackStartRenderTime)
		{
			if (!GGame::g_game->script->HandDemoWithPause || !GGame::g_game->script->HandDemoTrigger)
			{
				if (record.Message == INTERFACE_MESSAGE_TYPES_0)
				{
					LH3DWideScreen::GetScreenPos(record.ScreenPercentX, record.ScreenPercentY, &coord);
					LHSys.mouse.SetPosition(&coord);
#if defined(VERSION_BW1W130)
					if (LHSystem::GloveActive)
					{
						nXPos = coord.X();
						nSavedCursorX = coord.X();
						nYPos = coord.Y();
						nSavedCursorY = coord.Y();
					}
#endif
				}
				else
				{
					GGame::g_game->MyPlayer()->GetRenderHand()->ThrowInfo = record.ThrowInfo;
				}
				CameraModeNew3::ActiveTricons = record.ActiveTricons;
				CameraModeNew3::RotateTriconAngle = record.RotateTriconAngle;
				if (index < INTERFACE_PLAYBACK_NO_TRICONS_RECORDS ||
				    count - index < INTERFACE_PLAYBACK_NO_TRICONS_RECORDS)
					CameraModeNew3::ActiveTricons = 0;
				GGame::g_game->GetCamera()->SetPositionAndFocus(record.CameraPos, record.CameraFocus);
				LH3DTech::UpdateCamera(record.CameraPos, record.CameraFocus);
				if (record.KeyPressed)
					GGame::g_game->script->HandDemoTrigger = true;
				collide = GetCollide();
				if (record.IsApplyMessage())
				{
					if (record.ObjectType == SCRIPT_OBJECT_TYPE_NONE)
					{
						collide.ClearObject();
					}
					else
					{
						Object* object = collide.GetObjectA();
						if (object == NULL || record.ObjectType != object->GetScriptObjectType() ||
						    record.ObjectSubType != GScript::GetSubType(object) ||
						    GUtils::GetDistanceInMetres(object->Pos, record.ObjectPos) >=
						        INTERFACE_PLAYBACK_OBJECT_RADIUS)
						{
							Object* found = (Object*)GScript::FindNearPos(
								record.ObjectPos, GScript::FindNearGeneralCheck, record.ObjectType,
								record.ObjectSubType, INTERFACE_PLAYBACK_OBJECT_RADIUS);
							if (found != NULL && found->IsObject())
							{
								collide.Clear();
								collide.SetObject(found, record.ObjectDistance);
							}
						}
					}
				}
				message.SetMessage(record.Message);
				message.SetCollide(&collide);
				message.Position = coord;
				result |= ProcessMessage(&message);
				if (single_record)
				{
					if (processed != NULL)
						*processed = result;
					return record.RenderTime;
				}
			}
			else
			{
				PlayBackStartRenderTime = PlayBackStartTime - record.RenderTime + time;
				file.Seek(-(long)sizeof(record), LH_SEEK_CURRENT, NULL);
				PlayBackPosition -= sizeof(record);
				if (processed != NULL)
					*processed = result;
				return record.RenderTime;
			}
		}
		else
		{
			file.Seek(-(long)sizeof(record), LH_SEEK_CURRENT, NULL);
			PlayBackPosition -= sizeof(record);
			if (processed != NULL)
				*processed = result;
			return record.RenderTime;
		}
		file.Read(&record, sizeof(record), &read);
		PlayBackPosition += read;
	}
	EndPlayBack();
	if (processed != NULL)
		*processed = result;
	return record.RenderTime;
}

void GInterface::EndPlayBack()
{
	if (PlayBack)
	{
		if (GGame::g_game->help_system->WideScreenControl)
			GGame::g_game->MyInterface()->SetActive(false);
		file.Close();
		PlayBackSize = 0;
		PlayBackPosition = 0;
		PlayBack = false;
		PlayBackTask = 0;
		SetTurnOffMouseMove(false);
		GGame::g_game->script->HandDemoWithPause = false;
	}
}

void GInterfaceMessageBuffer::StartRecording()
{
	if (RecordFile.Open(INTERFACE_RECORD_FILE_PATH, LH_FILE_NEW) == LH_FILE_RESULT_OK)
		Recording = true;
	else
		Recording = false;
}

void GInterfaceMessageBuffer::EndRecording()
{
	Recording = false;
	RecordFile.Close();
}

bool32_t GInterfaceMessageRecord::IsApplyMessage()
{
	return Message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED ||
	       Message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED ||
	       Message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_DOUBLE_CLICK;
}

void GInterfaceMessageBuffer::RecordCheck(GInterfaceMessage* message)
{
	GInterfaceMessageRecord record;
	if (Recording)
	{
		EnterCriticalSection(&MouseControl);
		// BW1W120 00d1885c BW1M119 016d4a60
		static uint32_t lastKey = 0;
		uint32_t        key = LHSystem::GetKeyboard().IsKeyDown(KB_SPACE);
		if (key != lastKey)
			lastKey = key;
		else
			key = 0;
		record.RenderTime = GGame::g_game->RenderTime;
		record.Message = message->Message;
		LH3DWideScreen::GetPercentage(message->Position, &record.ScreenPercentX, &record.ScreenPercentY);
		record.CameraPos = GGame::g_game->GetCamera()->CameraOriginZoomer.GetCurrentValue();
		record.CameraFocus = GGame::g_game->GetCamera()->CameraHeadingZoomer.GetCurrentValue();
		record.ActiveTricons = CameraModeNew3::ActiveTricons;
		record.RotateTriconAngle = CameraModeNew3::RotateTriconAngle;
		record.KeyPressed = key;
		record.ThrowInfo = GGame::g_game->MyPlayer()->GetRenderHand()->ThrowInfo;
		Object* object = message->GetCollide().GetObjectA();
		if (object != NULL && record.IsApplyMessage())
		{
			record.ObjectDistance = message->GetCollide().GetObjectDistance();
			record.ObjectPos = object->Pos;
			record.ObjectType = object->GetScriptObjectType();
			record.ObjectSubType = GScript::GetSubType(object);
		}
		else
		{
			record.ObjectDistance = 0.0f;
			record.ObjectPos.SetWholeX(0);
			record.ObjectPos.SetWholeZ(0);
			record.ObjectPos.SetAltitude(0.0f);
			record.ObjectType = SCRIPT_OBJECT_TYPE_NONE;
			record.ObjectSubType = INTERFACE_RECORD_NO_OBJECT_SUB_TYPE;
		}
		RecordFile.Write(&record, sizeof(record), NULL);
		LeaveCriticalSection(&MouseControl);
	}
}

bool32_t GInterface::IsPlayBack(unsigned long task) const
{
	if (task == 0 || task == PlayBackTask)
		return PlayBack;
	return false;
}
