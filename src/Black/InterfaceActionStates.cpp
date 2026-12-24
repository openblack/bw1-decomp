#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "GestureConstants.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>

#include "Camera.h"
#include "CameraModeNew3.h"
#include "ControlHand.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GestureSystem.h"
#include "HandStateHolding.h"
#include "HelpSystem.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"
#include "Object.h"
#include "Packet.h"
#include "PhysicsObject.h"
#include "PSysGlobal.h"

// BW1W120 00d18250 BW1M119 null
static uint32_t UnusedStatic[2] = {0};

// BW1W120 inlined BW1M119 inlined
inline bool IsLockOff(const GInterfaceFlags& flags)
{
	return flags.SelectLockOff || flags.ApplyLockOff;
}

bool32_t GInterface::InterfaceActionStateLockedSelect()
{
	if (flags.ApplyLockOff)
	{
		Object* object = Collide.GetObjectA();
		if (!object)
		{
			InterfaceActionForceToNormal();
		}
		flags.Flags = 0;
		flags.Locked = 1;
		object->GetReadyForNetworkUnfriendlyEndLockedSelect();
		return InterfaceActionStateWaitForSelectLockOff();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateCleanLockedSelect()
{
	Object* object = Collide.GetObjectA();
	if (object && !(object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
#ifndef VERSION_BW1W100
		object->GetReadyForNetworkUnfriendlyEndLockedSelect();
		object->NetworkUnfriendlyEndLockedSelect();
#endif
		GGame::g_game->SetPacket(PACKET_TYPE_END_LOCKED_SELECT, (unsigned long)object->GetIndexOffset());
	}
	PSysGlobal::StopMultiPickup(status);
	return true;
}

bool32_t GInterface::InterfaceActionStateUsingRecSystem()
{
	bool32_t result = true;
	if (IsLockOff(flags))
	{
		flags.Flags = 0;
		StopUsingRSystem();
		switch (ActionState)
		{
		case INTERFACE_ACTION_STATE_USING_REC_SYSTEM:
			result = InterfaceActionHandObjectApplyToPos();
			break;
		case INTERFACE_ACTION_STATE_USING_CONT_REC_SYSTEM:
			result = InterfaceActionHandObjectApplyToObject();
			break;
		default:
			result = InterfaceActionStateNormal();
			break;
		}
		ResetActionState();
	}
	return result;
}

bool32_t GInterface::InterfaceActionStateCleanRSystem()
{
	flags.Flags = 0;
	StopUsingRSystem();
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForSelectLocked()
{
	Object* object = Collide.GetObjectA();
	if (!object)
	{
		return false;
	}
	if (object->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_INTERACTING)
	{
		SetActionState(INTERFACE_ACTION_STATE_LOCKED_SELECT);
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForGive()
{
	if (!flags.WaitForGive)
	{
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateCleanGive()
{
	flags.ClearWaitForGive();
	ResetActionState();
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForSelectLockOff()
{
	Object* object = Collide.GetObjectA();
	if (!object)
	{
		return false;
	}
	if ((object->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_INTERACTING) &&
	    object->IsReadyForNetworkUnfriendlyEndLockedSelect() == true)
	{
		InterfaceActionEndLockedSelect(object);
		SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_SELECT_LOCK_OFF_COMPLETION);
		return true;
	}
	SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_SELECT_LOCK_OFF);
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForSelectLockOffCompletion()
{
	Object* object = Collide.GetObjectA();
	if (!object)
	{
		return false;
	}
	if (!(object->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_INTERACTING))
	{
		flags.Flags = 0;
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateLandscape()
{
	if (flags.SelectLockOff)
	{
		flags.Select = flags.SelectLockOff = 0;
	}
	if (flags.ApplyLockOff)
	{
		flags.Apply = flags.ApplyLockOff = 0;
	}
	if (flags.IsSelect() || flags.IsApply())
	{
		return HELP_INTERFACE_RESULT_RESET;
	}
	flags.Flags = 0;
	ResetActionState();
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForPlaceInHand()
{
	Object* object = Collide.GetObjectA();
	if (!object)
	{
		return false;
	}
	if (object->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE)
	{
		flags.Flags = 0;
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateFighting()
{
	Object*         object = Collide.GetObjectA();
	CameraModeNew3* mode = dynamic_cast<CameraModeNew3*>(GGame::g_game->GetCamera()->GetCurrentMode());
	if (IsMyCreatureFighting() && mode && mode->HasFight)
	{
		if (flags.IsSelect())
		{
			GGame::g_game->gesture_system->Reset();
			if (object && object->ValidAsInterfaceTarget())
			{
				return InterfaceActionFightToObject(object, PACKET_TYPE_FIGHT_SELECT_TO_OBJECT, false);
			}
			return InterfaceActionSelectInterfacePosToFight(Collide.GetPos());
		}
		if (flags.IsApply())
		{
			GGame::g_game->gesture_system->Reset();
			if (object && object->ValidAsInterfaceTarget())
			{
				return InterfaceActionFightToObject(object, PACKET_TYPE_FIGHT_APPLY_TO_OBJECT, true);
			}
			return InterfaceActionApplyInterfacePosToFight(Collide.GetPos());
		}
	}
	else
	{
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateHandObjectLockedApplyToPos()
{
	Object* object = status->GetFirstObjectInCurrentHand();
	if (!object)
	{
		return false;
	}
	if (flags.ApplyLockOff)
	{
		unsigned long lockGameTurn = flags.LockGameTurn;
		GGame::g_game->SetPacket(PACKET_TYPE_APPLY_UNLOCK_PROCESS, (unsigned long)object->GetIndexOffset(),
		                         (unsigned long)(GGame::g_game->data.GameTurn - lockGameTurn));
		flags.Flags = 0;
		ResetActionState();
		return true;
	}
	GesturePacketData.SetCastPosition(Collide.GetPos());
	if (Collide.GetPos().InBounds() && object->ValidToApplyThisToMapCoord(GetStatus(), Collide.GetPos()) == true)
	{
		return InterfaceActionHandObjectApplyToPos();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateCleanLockedApply()
{
	Object* object = status->GetFirstObjectInCurrentHand();
	if (object && !(object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		unsigned long lockGameTurn = flags.LockGameTurn;
		GGame::g_game->SetPacket(PACKET_TYPE_APPLY_UNLOCK_PROCESS, (unsigned long)object->GetIndexOffset(),
		                         (unsigned long)(GGame::g_game->data.GameTurn - lockGameTurn));
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateHandObjectLockedApplyToObject()
{
	if (flags.ApplyLockOff)
	{
		Object* object = status->GetFirstObjectInCurrentHand();
		if (!object)
		{
			return false;
		}
		unsigned long lockGameTurn = flags.LockGameTurn;
		GGame::g_game->SetPacket(PACKET_TYPE_APPLY_UNLOCK_PROCESS, (unsigned long)object->GetIndexOffset(),
		                         (unsigned long)(GGame::g_game->data.GameTurn - lockGameTurn));
		flags.Flags = 0;
		ResetActionState();
		return true;
	}
	return InterfaceActionHandObjectApplyToObject();
}

bool32_t GInterface::InterfaceActionStateCleanApplyRelease()
{
	CHand* renderHand = GetRenderHand();
	if (renderHand && renderHand->CurrentState == HAND_STATES_HOLDING)
	{
		renderHand->HandStates.named.holding->InThrow = false;
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForApplyReleaseNoAction()
{
	if (flags.ApplyLockOff)
	{
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForApplyRelease()
{
	if (flags.ApplyLockOff)
	{
		const MapCoords& collidePos = Collide.GetPos();
		MapCoords        pos;
		pos.SetWholeX(collidePos.WholeX());
		pos.SetWholeZ(collidePos.WholeZ());
		pos.SetAltitude(collidePos.Altitude());
		Object* object = GetStatus()->GetFirstObjectInCurrentHand();
		if (pos.InBounds() && object && object->ValidToApplyThisToMapCoord(GetStatus(), pos) && IsInInfluence())
		{
			CHand*            renderHand = GGame::g_game->MyInterface()->GetRenderHand();
			InitialThrowInfo& throwInfo = renderHand->ThrowInfo;
			Object*           held = GGame::g_game->MyInterface()->GetRenderHand()->HeldObject;
			if (held)
			{
				if (PhysicsObject::PredictionActive)
					PhysicsObject::PredictionPhysOb.DeInitialise();
				PhysicsObject::PredictionActive = true;
				PhysicsObject::PredictionObject = held;
				PhysicsObject::PredictionPhysOb.Initialise(held->Game3dObject, held->GetScale());
				held->SetUpPhysOb(&PhysicsObject::PredictionPhysOb);
				PhysicsObject::PredictionPhysOb.InertiaTensor.TransformPoint(
					PhysicsObject::PredictionPhysOb.AngularVelocity, throwInfo.ThrowAngularVelocity);
				PhysicsObject::PredictionPhysOb.Velocity = throwInfo.ThrowVelocity;
				float speedSq = PhysicsObject::PredictionPhysOb.Velocity.GetNormeSq();
				if (speedSq > PhysOb::MaximumVelocity * PhysOb::MaximumVelocity)
					PhysicsObject::PredictionPhysOb.Velocity.SetLength(PhysOb::MaximumVelocity);
				bool moving = speedSq > 1.0f;
				bool onlyDown = !held->IsAnyKindOfTree() && !moving;
				PhysicsObject::PredictionPhysOb.AdjustToGroundLevel(true, onlyDown);
				PhysicsObject::UpdateFakeObject(min((long)(PacketLatency / 100), 5));
				HandPhysicsInfo info;
				LHMatrix        matrix;
				PhysicsObject::PredictionPhysOb.FillPositionMatrixGameFriendly(matrix);
				info.HandPos = matrix.GetPos();
				info.ThrowVelocity = PhysicsObject::PredictionPhysOb.Velocity;
				info.ThrowAngularVelocity = PhysicsObject::PredictionPhysOb.AngularVelocity;
				PhysicsObject::PredictionPhysOb.Matrix.GetYXZ(&info.HandAngleY, &info.HandAngleX, &info.HandAngleZ);
				GGame::g_game->SetPacket(PACKET_TYPE_SET_HAND_PHYSICS, info);
			}
		}
		else
		{
			CHand* hand = GetRenderHand();
			if (hand && hand->CurrentState == HAND_STATES_HOLDING)
				hand->HandStates.named.holding->InThrow = false;
		}
		return InterfaceActionApplyHandObjectToMapCoord();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateNormal()
{
	ResetActionState();
	if (flags.Flags)
	{
		if (IsLockOff(flags))
		{
			flags.Flags = 0;
			return true;
		}
		if (!(GGame::g_game->GameFlags & GAME_FLAG_PAUSED))
		{
			if (flags.RSystemInProgress == 1)
			{
				return true;
			}
			if (flags.DoubleApply == 1)
			{
				InterfaceActionDoubleApply();
				return true;
			}
			if (flags.Select == 1)
			{
				return InterfaceActionSelect();
			}
			if (flags.Apply == 1)
			{
				InterfaceActionApply();
				return true;
			}
			if (flags.Drop == 1)
			{
				InterfaceActionDrop();
				return true;
			}
		}
		else if (!flags.IsLocked() && flags.IsSelect())
		{
			InterfaceActionSetLandscapeMovement();
		}
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForHandPluck()
{
	Object*  object = Collide.GetObjectA();
	uint32_t time = LH3DTech::g_current_time - ActionStartTime;
	uint32_t turnTime = (GGame::g_game->data.GetGameTurn() - ActionStartGameTurn + 1) * GAME_MILLISECONDS_PER_TURN;
	time = min(time, turnTime);
	if (!object)
	{
		return false;
	}
	bool32_t canPluck = (object->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) &&
	                    !(object->GameThing::Flags & GAME_THING_FLAG_PSYS_FLYING);
	if (TugStarted && time >= INTERFACE_HAND_PLUCK_TIME && !GetRenderHand()->HeldObject)
	{
		GetRenderHand()->Tugging = false;
	}
	if ((canPluck && time >= INTERFACE_HAND_PLUCK_TIME) || (!canPluck && GetRenderHand()->HasPluckedObject()))
	{
		if (InterfaceActionPlaceInHand(object) == true)
		{
			StopImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE);
			if (!object->IsLiving())
			{
				StartImmersion(IMMERSION_EFFECT_TYPE_UPROOT, IMM_EFFECT_DONT_CHANGE);
			}
			return true;
		}
		flags.Flags = 0;
		ResetActionState();
		GetRenderHand()->ThrowObject();
		StopImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE);
		return true;
	}
	if (flags.ApplyLockOff)
	{
		StopImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE);
		if (GetRenderHand()->HeldObject)
		{
			GetRenderHand()->ThrowObject();
		}
		if (time <= INTERFACE_HAND_PLUCK_TIME)
		{
			InterfaceActionTappedObject(object);
		}
		flags.Flags = 0;
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateBubbleGrip()
{
	if (flags.ApplyLockOff)
	{
		flags.Flags = 0;
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForStartLockedSelect()
{
	Object*  object = Collide.GetObjectA();
	uint32_t time = LH3DTech::g_current_time - ActionStartTime;
	uint32_t turnTime = (GGame::g_game->data.GetGameTurn() - ActionStartGameTurn + 1) * GAME_MILLISECONDS_PER_TURN;
	time = min(time, turnTime);
	if (!object)
	{
		return false;
	}
	if (flags.ApplyLockOff)
	{
		InterfaceActionTappedObject(object);
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
		return true;
	}
	if (time > INTERFACE_HAND_PLUCK_TIME)
	{
		InterfaceActionStartLockedSelect(object);
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateWaitForDelayOnLeashSupply()
{
	uint32_t time = LH3DTech::g_current_time - ActionStartTime;
	uint32_t turnTime = (GGame::g_game->data.GetGameTurn() - ActionStartGameTurn + 1) * GAME_MILLISECONDS_PER_TURN;
	time = min(time, turnTime);
	if (time > INTERFACE_HAND_PLUCK_TIME)
	{
		if (!flags.IsLocked() || flags.LandscapeLocked)
		{
			flags.Apply = 1;
		}
		flags.SetZoom();
		if (status->ObjectHeldInHand())
		{
			return InterfaceActionApplyObjectInHand();
		}
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
	}
	if (flags.ApplyLockOff)
	{
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateLeashInteract()
{
	GameThingWithPos* leashObject = status->LeashStatus->ObjectAttachedTo;
	if (leashObject)
	{
		if (flags.ApplyLockOff)
		{
			LHPoint          handPos = GetRenderHand()->GetPos();
			const MapCoords& collidePos = Collide.GetPos();
			const MapCoords& leashPos = leashObject->Pos;
			float            y = leashPos.Altitude() + LH3DIsland::GetAltitude(leashPos);
			LHPoint          objectPos(leashPos.WholeX() * MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL, y,
			                           leashPos.WholeZ() * MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
			float            dx = handPos.x - objectPos.x;
			float            dy = handPos.y - objectPos.y;
			float            dz = handPos.z - objectPos.z;
			float            distance = sqrt(dx * dx + dy * dy + dz * dz);
			distance = max(distance, leashObject->Get2DRadius() * 2);
			GGame::g_game->SetPacket(PACKET_TYPE_SET_LEASH_LENGTH, distance);
#ifdef VERSION_BW1WCI
			if (!collidePos.IsZero() && collidePos.InBounds())
#else
			if (!collidePos.IsZero())
#endif
			{
				GGame::g_game->SetPacket(PACKET_TYPE_LEASH_ACT_ON_MAP_COORD, collidePos);
			}
			ResetActionState();
			flags.Flags = 0;
			flags.ClickFlags = 0;
		}
	}
	else
	{
		ResetActionState();
		flags.Flags = 0;
		flags.ClickFlags = 0;
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateFightSelect()
{
	if (flags.SelectLockOff)
	{
		return InterfaceActionEndFightAction();
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateFightApply()
{
	if (flags.ApplyLockOff)
	{
		return InterfaceActionEndFightAction();
	}
	return true;
}
