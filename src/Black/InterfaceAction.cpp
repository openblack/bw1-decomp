#include "MapCellConstants.h"
#include "GestureConstants.h"
#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "InterfaceActionStateTable.h"
#include "InterfaceAction.h"

#include "ColourConstants.h" /* For White */

#include <float.h>   /* For FLT_MAX */
#include <math.h>    /* For fabs */
#include <stdlib.h>  /* For abs */
#include <windows.h> /* For HINSTANCE in LHSystem.h */

#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For LH_SAMPLE_LOOP_FOREVER, LH_SAMPLE_PLAY_TYPE_ONCE */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include <Lionhead/LH3DLib/development/Leash.h>
#include <Lionhead/LH3DLib/development/LHRandom.h> /* For Random */
#include <Lionhead/LH3DLib/development/Water.h>    /* For GWater::g_circle */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>        /* For LHSys::TheSystem */
#include <Lionhead/LHLib/ver5.0/LHScreen.h>        /* For LHScreen::CriticalSection */
#include <chlasm/LHSample.h>                       /* For LH_SAMPLE_G_HANDGESTURE_02 */

#include "alexmfc.h"
#include "Arena.h"
#include "Audio.h"
#include "Camera.h"
#include "CameraModeNew3.h"
#include "ControlHand.h"
#include "Creature.h"
#include "CreatureMental.h"
#include "CreatureMentalEditor.h"
#include "CreaturePhysical.h"
#include "Creature3D.h"
#include "DialogBoxBase.h"
#include "FishFarm.h" /* For FishFarm */
#include "Fragment.h" /* For Fragment */
#include "FrontEnd.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameInfo.h"
#include "GestureSystem.h"
#include "Global.h"
#include "HelpProfile.h"
#include "HelpSystem.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Influence.h"
#include "LeashStatus.h"
#include "Landscape.h"
#include "MapCoordsMeters.h" /* For MapCoords::MetersX */
#include "OneOffSpellSeed.h"
#include "Player.h"
#include "PSysEditor.h"
#include "PuzzleGame.h"
#include "SoundTag.h"
#include "SpellSeed.h"
#include "Villager.h"

// BW1W120 00bf3578 BW1M119 01979af4
extern float HandRadius;
// BW1W120 00d1a3a0 BW1M119 01b24308
extern LHPoint HandPosOnLand;
// BW1W120 00d2017c BW1M119 01b24304
extern bool32_t HandIsOverLand;

// clang-format off
InterfaceActionStateTableEntry InterfaceActionStateTableEntry::StateTable[INTERFACE_ACTION_STATE_LAST] = {
	{&GInterface::InterfaceActionStateNormal, 0, 0, false, false, false},
	{&GInterface::InterfaceActionStateNormal, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateLandscape, 0, 0, false, false, false},
	{&GInterface::InterfaceActionStateWaitForSelectLocked, &GInterface::InterfaceActionStateCleanLockedSelect, 2, false, false, true},
	{&GInterface::InterfaceActionStateLockedSelect, &GInterface::InterfaceActionStateCleanLockedSelect, 2, false, false, true},
	{&GInterface::InterfaceActionStateWaitForSelectLockOff, &GInterface::InterfaceActionStateCleanLockedSelect, 2, false, false, true},
	{&GInterface::InterfaceActionStateWaitForSelectLockOffCompletion, &GInterface::InterfaceActionStateCleanLockedSelect, 2, false, false, true},
	{&GInterface::InterfaceActionStateWaitForPlaceInHand, 0, 0, false, true, true},
	{&GInterface::InterfaceActionStateUsingRecSystem, &GInterface::InterfaceActionStateCleanRSystem, 0, true, false, true},
	{&GInterface::InterfaceActionStateUsingRecSystem, &GInterface::InterfaceActionStateCleanRSystem, 0, true, false, true},
	{&GInterface::InterfaceActionStateHandObjectLockedApplyToPos, &GInterface::InterfaceActionStateCleanLockedApply, 0, true, false, true},
	{&GInterface::InterfaceActionStateHandObjectLockedApplyToObject, &GInterface::InterfaceActionStateCleanLockedApply, 0, true, false, true},
	{&GInterface::InterfaceActionStateWaitForApplyRelease, &GInterface::InterfaceActionStateCleanApplyRelease, 0, true, false, true},
	{&GInterface::InterfaceActionStateWaitForHandPluck, &GInterface::InterfaceActionStateCleanHandPluck, 0, false, true, true},
	{&GInterface::InterfaceActionStateInterfaceOff, 0, 0, false, false, false},
	{&GInterface::InterfaceActionStateWaitForGive, &GInterface::InterfaceActionStateCleanGive, 0, true, false, true},
	{&GInterface::InterfaceActionStateFighting, 0, 0, false, false, false},
	{&GInterface::InterfaceActionStateBubbleGrip, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateWaitForApplyReleaseNoAction, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateWaitForStartLockedSelect, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateWaitForDelayOnLeashSupply, 0, 0, true, false, true},
	{&GInterface::InterfaceActionStateLeashInteract, 0, 0, false, false, true},
	{&GInterface::InterfaceActionStateFightApply, &GInterface::InterfaceActionEndFightAction, 0, false, false, false},
	{&GInterface::InterfaceActionStateFightSelect, &GInterface::InterfaceActionEndFightAction, 0, false, false, false},
};
// clang-format on

void GInterface::InterfaceActionValidateObjectsForStates()
{
	if (IsActive() && GGame::g_game->help_system->WideScreen && GGame::g_game->help_system->GetWideScreenControl() &&
	    !IsPlayBack(0))
	{
		SetActive(false);
	}
	if (!IsActive() && ActionState != INTERFACE_ACTION_STATE_INTERFACE_OFF)
	{
		InterfaceActionForceToNormal();
	}
	Object* object = Collide.object;
	if (object)
	{
		if (!dynamic_cast<Object*>(object))
		{
			InterfaceActionForceToNormal();
			return;
		}
		if (!object->IsInteractable() || (object->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE))
		{
			InterfaceActionForceToNormal();
		}
	}
	else if (InterfaceStateIsCollideObjectRelated())
	{
		InterfaceActionForceToNormal();
	}
	if (status->ObjectHeldInHand())
	{
		Object* held = status->GetFirstObjectInCurrentHand();
		if (held && held->IsInteractable())
		{
			return;
		}
	}
	if (InterfaceStateIsHandObjectRelated())
	{
		InterfaceActionForceToNormal();
	}
}

bool32_t GInterface::InterfaceStateIsHandObjectRelated()
{
	return InterfaceActionStateTableEntry::StateTable[ActionState].HandObjectRelated;
}

bool32_t GInterface::InterfaceStateIsCollideObjectRelated()
{
	return InterfaceActionStateTableEntry::StateTable[ActionState].CollideObjectRelated;
}

void GInterface::InterfaceActionProcess()
{
	InterfaceActionValidateObjectsForStates();
	ProcessScriptConditions();
	GPlayer* player = GetPlayer();
	InInfluence = Influence::CalculatePlayerInfluence(Collide.GetPos(), player, 0, INFL_CALC_TYPE_ALWAYS_INCLUDE_HAND,
	                                                  true) > 0.0f;
	if (InterfaceActionProcessFirstGUIFeatures() == HELP_INTERFACE_RESULT_RESET)
	{
		InterfaceActionForceToNormal();
		SetActionState(INTERFACE_ACTION_STATE_GUI);
		flags.Flags = 0;
	}
	else if (GGame::g_game->help_system->ProcessInterface(&ScreenCursorXY, flags.SelectLockOff, flags.ApplyLockOff) ==
	         HELP_INTERFACE_RESULT_RESET)
	{
		InterfaceActionForceToNormal();
		ResetActionState();
		flags.Flags = 0;
	}
	else
	{
		if (InterfaceActionStateTableEntry::StateTable[ActionState].AllowsLandscapeMovement && flags.Zoom &&
		    flags.SelectHeld)
		{
			InterfaceActionForceToNormal();
			flags.Zoom = flags.SelectHeld = 1;
			InterfaceActionSetLandscapeMovement();
		}
		if (InterfaceActionStateTableEntry::StateTable[ActionState].State &&
		    !(this->*InterfaceActionStateTableEntry::StateTable[ActionState].State)())
		{
			InterfaceActionForceToNormal();
		}
	}
	ProcessPowerUpSystem();
	CalculateHandState();
}

void GInterface::InterfaceActionForceToNormal()
{
	if (InterfaceActionStateTableEntry::StateTable[ActionState].CleanState)
	{
		(this->*InterfaceActionStateTableEntry::StateTable[ActionState].CleanState)();
	}
	Collide.ClearObject();
	interface_collide.ClearObject();
	ResetActionState();
	if (status->IsSpaceInHands() && GGame::g_game && GetPlayer() == GGame::g_game->MyPlayer() && hand.Get() &&
	    hand.Get()->HeldObject)
	{
		hand.Get()->ThrowObject();
	}
	MessageBuffers.Count = 0;
	AppliedTurn = 0;
	ApplyRecievedPacketTurn = 0;
	flags.Flags = 0;
	flags.ClickFlags = 0;
}

bool32_t GInterface::InterfaceActionSelect()
{
	return InterfaceActionSetLandscapeMovement();
}

bool32_t GInterface::InterfaceActionApply()
{
	if (status->ObjectHeldInHand())
	{
		return InterfaceActionApplyObjectInHand();
	}
	Object* object = NULL;
	if (!Limits.NoEmptyHandApply || Collide.bubble)
	{
		if (Collide.bubble)
		{
			return InterfaceActionSetBubbleGrip();
		}
		if (Collide.LeashHit)
		{
			return InterfaceActionStartLeashInteract();
		}
		object = Collide.object;
		if (!object)
		{
			object = InterfaceActionCheckPosForApplyObject(Collide.GetPos());
		}
		if (object)
		{
			if (object->ValidForLockedSelectProcess(GetStatus()) == true && !object->IsCannotBePickedUp() &&
			    !object->IsInHandInteract() &&
			    (((InInfluence || !object->InterfaceMustBeInInfluenceForInteraction()) &&
			      (!object->IsCreature() || object->GetPlayer() == GetPlayer() ||
			       (object->GetPlayer() && object->GetPlayer()->IsAllied(GetPlayer())))) ||
			     (object->IsCreature() && (object->GetPlayer() == GetPlayer() ||
			                               (object->GetPlayer() && object->GetPlayer()->IsAllied(GetPlayer()))))))
			{
				return InterfaceActionBeginStartLockedSelect(object);
			}
		}
	}
	if (!object)
	{
		object = Collide.object;
		if (!object)
		{
			object = InterfaceActionCheckPosForApplyObject(Collide.GetPos());
		}
	}
	if (status->IsSpaceInHands())
	{
		if (Limits.OnlyInteractWithHighlights && (!object || !object->IsScriptHighlight()))
		{
			return true;
		}
		if (object)
		{
			if ((object->ValidForPlaceInHand(GetStatus()) == true && !object->IsCannotBePickedUp()) ||
			    object->InterfaceValidToTap(GetStatus()) ||
			    (GetStatus()->LeashStatus->IsActivated() && !GetStatus()->LeashStatus->GetObjectAttachedTo()))
			{
				return InterfaceActionWaitHandPluck(object);
			}
		}
		return InterfaceActionApplyMapPos(Collide.GetPos());
	}
	return true;
}

bool32_t GInterface::InterfaceActionApplyObjectInHand()
{
	Object* target = hand.Get()->GetCreatureToGiveTo();
	Object* object = status->GetFirstObjectInCurrentHand();
	if (!target)
	{
		target = Collide.object;
	}
	if (target && target->ValidAsInterfaceTarget())
	{
		if (target->InterfaceValidToGiveObject(GetStatus(), object) == true && !target->IsControlledByScript() &&
		    !(target->Flags & GAME_THING_WITH_POS_FLAG_LOCKED_SELECT))
		{
			return InterfaceActionGiveHandObjectToObject(object, target);
		}
		if (InInfluence || !target->InterfaceMustBeInInfluenceForInteraction())
		{
			SpellSeed* seed = object->IsSpellSeed();
			if (object->ValidToApplyThisToObject(GetStatus(), target) == true)
			{
				if (object->ApplyOnlyAfterRecSystem() == true &&
				    ((object->info->type != OBJECT_TYPE_MAGIC && object->info->type != OBJECT_TYPE_MAGIC_LIVING &&
				      !object->IsSpellSeed()) ||
				     !target->IsSpellSeedReturnPoint()))
				{
					return InterfaceActionStartUsingRSystem(INTERFACE_ACTION_STATE_USING_CONT_REC_SYSTEM);
				}
				if (object->ValidForLockedApplyProcess(GetStatus()) == true)
				{
					flags.SetApplyLock();
					SetActionState(INTERFACE_ACTION_STATE_HAND_OBJECT_LOCKED_APPLY_TO_OBJECT);
				}
				return InterfaceActionHandObjectApplyToObject();
			}
			if (!seed)
			{
				if (object->ApplyOnlyAfterReleased() == true)
				{
					return InterfaceActionStartApplyOnRelease();
				}
				return InterfaceActionFailed(object, target->Pos);
			}
		}
	}
	if (InInfluence)
	{
		const MapCoords& pos = Collide.GetPos();
		if (object->ApplyOnlyAfterRecSystem() == true)
		{
			if (pos.InBounds() && object->ValidToApplyThisToMapCoord(GetStatus(), pos) == true)
			{
				return InterfaceActionStartUsingRSystem(INTERFACE_ACTION_STATE_USING_REC_SYSTEM);
			}
			return InterfaceActionFailed(object, pos);
		}
		if (object->ApplyOnlyAfterReleased() == true)
		{
			return InterfaceActionStartApplyOnRelease();
		}
		InterfaceActionApplyHandObjectToMapCoord();
	}
	return true;
}

bool32_t GInterface::InterfaceActionWaitHandPluck(Object* object)
{
	TugStarted = false;
	ActionStartTime = LH3DTech::g_current_time;
	ActionStartGameTurn = GGame::g_game->data.GetGameTurn();
	if (!(object->Flags & GAME_THING_WITH_POS_FLAG_LOCKED_SELECT) && object->ValidForPlaceInHand(GetStatus()) == true &&
	    !object->IsCannotBePickedUp() && (InInfluence || !object->InterfaceMustBeInInfluenceForInteraction()))
	{
		Collide.SetObject(object, 0.0f);
		flags.SetLocked();
		SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_HAND_PLUCK);
		if (!object->IsTuggable() && object->Game3dObject)
		{
			hand.Get()->Tugging = true;
			TugStarted = true;
		}
		else
		{
			hand.Get()->PickUpObject(object, true);
		}
		StartImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE, IMM_EFFECT_DONT_CHANGE);
		return true;
	}
	return InterfaceActionTappedObject(object);
}

bool32_t GInterface::InterfaceActionApplyHandObjectToMapCoord()
{
	Object*          object = status->GetFirstObjectInCurrentHand();
	const MapCoords& pos = Collide.GetPos();
	if (!object)
	{
		return false;
	}
	if (object->ValidToApplyThisToMapCoord(GetStatus(), pos) == true)
	{
		if (object->ValidForLockedApplyProcess(GetStatus()) == true)
		{
			flags.SetApplyLock();
			SetActionState(INTERFACE_ACTION_STATE_HAND_OBJECT_LOCKED_APPLY_TO_POS);
		}
		else
		{
			ResetActionState();
		}
		GesturePacketData.SetCastPosition(pos);
		return InterfaceActionHandObjectApplyToPos();
	}
	bool32_t result = InterfaceActionFailed(object, pos);
	ResetActionState();
	return result;
}

bool32_t GInterface::InterfaceActionFailed(Object* object, const MapCoords& pos)
{
	bool magic = object->info->type == OBJECT_TYPE_MAGIC || object->info->type == OBJECT_TYPE_MAGIC_LIVING ||
	             object->IsSpellSeed() != NULL;
	if (magic)
	{
		GGame::g_game->SetPacket(PACKET_TYPE_CREATE_SPOT_VISUAL, pos, SPOT_VISUAL_SPELL_FAIL_CAST);
		GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SPELLCASTFAILURE, LH_SAMPLE_PLAY_TYPE_RESTART, 0, 0, 0,
		                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
	}
	else
	{
		GGame::g_game->SetPacket(PACKET_TYPE_CREATE_SPOT_VISUAL, pos, SPOT_VISUAL_SPELL_FAIL_CAST);
		GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SPELLCASTFAILURE, LH_SAMPLE_PLAY_TYPE_RESTART, 0, 0, 0,
		                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
	}
	return true;
}

bool32_t GInterface::InterfaceActionStartLockedSelect(Object* object)
{
	if (!object)
	{
		return false;
	}
	flags.SetApplyLock();
	object->NetworkUnfriendlyStartLockedSelect();
	GGame::g_game->SetPacket(PACKET_TYPE_START_LOCKED_SELECT, (unsigned long)object->GetIndexOffset());
	SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_SELECT_LOCKED);
	if (object->info->type == OBJECT_TYPE_CREATURE && object->GetPlayer() != GetPlayer() && object->GetPlayer())
	{
		bool32_t& selected = OtherCreatureSelected[(uint16_t)object->GetPlayer()->GetPlayerNumber()];
		selected = !selected;
	}
	return true;
}

bool32_t GInterface::InterfaceActionBeginStartLockedSelect(Object* object)
{
	if (flags.ApplyLock == 1)
	{
		return false;
	}
	if (!object)
	{
		return false;
	}
	ActionStartTime = LH3DTech::g_current_time;
	ActionStartGameTurn = GGame::g_game->data.GetGameTurn();
	if (!(object->Flags & GAME_THING_WITH_POS_FLAG_INTERACTING))
	{
		if (!object->InterfaceValidToTap(GetStatus()) &&
		    !(GetStatus()->LeashStatus->IsActivated() && !GetStatus()->LeashStatus->GetObjectAttachedTo()) &&
		    GetStatus()->LeashStatus->GetObjectAttachedTo() != object)
		{
			InterfaceActionStartLockedSelect(object);
		}
		else
		{
			SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_START_LOCKED_SELECT);
			flags.SetApplyLock();
		}
	}
	return true;
}

bool32_t GInterface::InterfaceActionSetLandscapeMovement()
{
	MapCoords& coords = Collide.pos;
	LHPoint    cameraPos;
	GGame::g_game->GetCamera()->GetPosition(cameraPos);
	LHPoint pos;
	pos.y = coords.Altitude() + LH3DIsland::GetAltitude(coords);
	pos.x = coords.WholeX() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	pos.z = coords.WholeZ() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	float distance = (pos - cameraPos).GetNormSq();
	float x;
	float z;
	if (GGame::g_game->MyInterface()->GetRenderHand()->GetMaxDistanceFromUser() <
	        CHAND_DEFAULT_MAX_DISTANCE_FROM_USER - 1.0f &&
	    GGame::g_game->MyInterface()->GetRenderHand()->GetMaxDistanceFromUser() < distance &&
	    LH3DIsland::RayCastFrom2DPoint(LHSys::TheSystem.mouse.Pos(), &x, &z, true, 0.0f))
	{
		float   maxDistance = GGame::g_game->MyInterface()->GetRenderHand()->GetMaxDistanceFromUser() - 1.0f;
		LHPoint handPos = GGame::g_game->MyInterface()->GetRenderHand()->GetPos();
		handPos.y = LH3DIsland::GetAltitude(LH3DMapCoords(handPos.x, handPos.z));
		LHPoint rayOrigin = *LH3DTech::GetCameraPosition();
		handPos -= rayOrigin;
		LHPoint direction = handPos;
		direction.Normalise();
		for (float length = handPos.GetNormSq(); length > INTERFACE_LANDSCAPE_MIN_HAND_DISTANCE; length -= 1.0f)
		{
			LHPoint point = direction * length + rayOrigin;
			point.y = LH3DIsland::GetAltitude(LH3DMapCoords(point.x, point.z));
			point -= rayOrigin;
			if (point.GetNormSq() <= maxDistance)
			{
				handPos = point;
				break;
			}
		}
		handPos += rayOrigin;
		int screenX;
		int screenY;
		if (LH3DTech::ProjectPoint(&handPos, &screenX, &screenY) == 2)
		{
			LHCoord screenPos(screenX, screenY);
			LHSys::TheSystem.mouse.SetPosition(&screenPos);
			GGame::g_game->MyInterface()->GetRenderHand()->SetPos(handPos);
			GGame::g_game->MyInterface()->GetRenderHand()->BlendToNewPosition();
			Collide.pos = MapCoords(handPos);
			Collide.PosDistance = FLT_MAX;
			pos.y = coords.Altitude() + LH3DIsland::GetAltitude(coords);
			pos.x = coords.WholeX() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
			pos.z = coords.WholeZ() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
			distance = (pos - cameraPos).GetNormSq();
		}
	}
	if (GGame::g_game->MyInterface()->GetRenderHand()->GetMaxDistanceFromUser() <
	        CHAND_DEFAULT_MAX_DISTANCE_FROM_USER - 1.0f &&
	    GGame::g_game->MyInterface()->GetRenderHand()->GetMaxDistanceFromUser() < distance &&
	    LH3DIsland::RayCastFrom2DPoint(LHSys::TheSystem.mouse.Pos(), &x, &z, true, 0.0f))
	{
		return true;
	}
	flags.LandscapeLocked = 1;
	CameraMoved = false;
	SetActionState(INTERFACE_ACTION_STATE_LANDSCAPE);
	bool32_t splash = false;
	if (coords.InBounds() && coords.IsLand() == 1)
	{
		if (!GGame::g_game->help_system->IsInScriptWideScreen())
		{
			GGame::g_game->SetPacket(PACKET_TYPE_CREATE_SPOT_VISUAL, coords, SPOT_VISUAL_GRIP_LANDSCAPE);
			SoundTag::Create(coords,
			                 SoundTag::GetRandomSample(LH_SAMPLE_G_HANDGRABLAND_01,
			                                           LH_SAMPLE_G_HANDGRABLAND_06 - LH_SAMPLE_G_HANDGRABLAND_01 + 1),
			                 false, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
		}
	}
	else
	{
		splash = true;
	}
	if (splash && !GGame::g_game->Paused &&
	    GGame::g_game->MyInterface()->GetRenderHand()->DynamicShadow->CarriedObject == NULL)
	{
		LHPoint splashPos = pos;
		splashPos.y = INTERFACE_SPLASH_HEIGHT;
		unsigned long colour =
			(LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS] & 0xffffff) | INTERFACE_SPLASH_CIRCLE_ALPHA;
		float angle = Random(0.0f, TWO_PI);
		for (unsigned long i = 0; i < GWATER_MAX_CIRCLES; i++)
		{
			if (!GWater::g_circle[i].IsValid())
			{
				GWater::g_circle[i].SetValid(true);
				GWater::g_circle[i].Pos.Set(splashPos);
				GWater::g_circle[i].Growth = INTERFACE_SPLASH_CIRCLE_GROWTH;
				GWater::g_circle[i].Age = 0;
				GWater::g_circle[i].Size = 1.0f;
				GWater::g_circle[i].Aspect = 1.0f;
				GWater::g_circle[i].Frame = GWATER_PLOUF_FRAME;
				GWater::g_circle[i].Angle = angle;
				GWater::g_circle[i].Colour = colour;
				GWater::g_circle[i].AgeSpeed = 1.0f;
				GWater::g_count_activated_circle++;
				break;
			}
		}
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		static int splashSample = 0;
		options.SampleNumber = LH_SAMPLE_G_HANDINWATER_01 + splashSample;
		if (++splashSample == LH_SAMPLE_G_HANDINWATER_10 - LH_SAMPLE_G_HANDINWATER_01 + 1)
		{
			splashSample = 0;
		}
		options.AttachedObject = NULL;
		options.Positional = true;
		options.XPos = splashPos.x;
		options.YPos = splashPos.y;
		options.ZPos = splashPos.z;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
		FishRush::g_emergency = splashPos;
		FishRush::g_b_er_valid = true;
	}
	return true;
}

bool32_t GInterface::InterfaceActionStateCleanHandPluck()
{
	StopImmersion(IMMERSION_EFFECT_TYPE_GRIP_FORCE);
	return true;
}

bool32_t GInterface::InterfaceActionDrop()
{
	if (status->ObjectHeldInHand())
	{
		Object* object = status->GetFirstObjectInCurrentHand();
		if (Collide.GetPos().InBounds() && object->ValidToRemoveFromHand(GetStatus(), Collide.GetPos()))
		{
			GGame::g_game->SetPacket(PACKET_TYPE_DROP, Collide.GetPos());
			return true;
		}
	}
	return false;
}

bool32_t GInterface::InterfaceActionEndLockedSelect(Object* object)
{
	if (object == NULL)
	{
		return false;
	}
	object->NetworkUnfriendlyEndLockedSelect();
	GGame::g_game->SetPacket(PACKET_TYPE_END_LOCKED_SELECT, (unsigned long)object->GetIndexOffset());
	return true;
}

// BW1W120 00d1822c
static int HandPositionSequence;

void GInterface::InterfaceActionUpdateAllInterfaceStatus()
{
	static LHPoint   lastCameraPos;
	static LHPoint   lastHandPos;
	static LHPoint   lastCameraFocus;
	static MapCoords lastPos;
	static uint8_t   updateCount = 0;
	Collide.Validate();
	LHPoint cameraPos;
	GGame::g_game->GetCamera()->GetPosition(cameraPos);
	LHPoint cameraFocus;
	GGame::g_game->GetCamera()->GetFocus(cameraFocus);
	LHPoint    handPos = GetRenderHand()->GetPos();
	MapCoords& pos = Collide.GetPos();
	if (updateCount && !status->NeedsContinualPackets())
	{
		updateCount--;
	}
	else if ((CheckEpsilon(lastPos, pos) || CheckEpsilon(lastHandPos, handPos)) &&
	         (CheckEpsilon(lastCameraFocus, cameraFocus) || CheckEpsilon(lastCameraPos, cameraPos)))
	{
		int sequence = HandPositionSequence;
		PacketSendTimes[HandPositionSequence] = GetTickCount();
		HandPositionSequence = (HandPositionSequence + 1) % PACKET_SEND_TIMES_COUNT;
		GGame::g_game->SetPacket(PACKET_TYPE_UPDATE_HAND_STATUS, pos, &handPos, &cameraPos, &cameraFocus, sequence);
		lastPos = pos;
		lastHandPos = handPos;
		lastCameraFocus = cameraFocus;
		lastCameraPos = cameraPos;
		updateCount = GGame::g_game->GetInterfaceUpdateCount();
	}
	else if (CheckEpsilon(lastPos, pos) || CheckEpsilon(lastHandPos, handPos))
	{
		int sequence = HandPositionSequence;
		PacketSendTimes[HandPositionSequence] = GetTickCount();
		HandPositionSequence = (HandPositionSequence + 1) % PACKET_SEND_TIMES_COUNT;
		GGame::g_game->SetPacket(PACKET_TYPE_UPDATE_HAND_POSITION, pos, &handPos, sequence);
		lastPos = pos;
		lastHandPos = handPos;
		updateCount = GGame::g_game->GetInterfaceUpdateCount();
	}
	else if (CheckEpsilon(cameraFocus, lastCameraFocus) || CheckEpsilon(cameraPos, lastCameraPos))
	{
		int sequence = HandPositionSequence;
		PacketSendTimes[HandPositionSequence] = GetTickCount();
		HandPositionSequence = (HandPositionSequence + 1) % PACKET_SEND_TIMES_COUNT;
		GGame::g_game->SetPacket(PACKET_TYPE_UPDATE_CAMERA, &cameraPos, &cameraFocus, sequence);
		lastCameraFocus = cameraFocus;
		lastCameraPos = cameraPos;
		updateCount = GGame::g_game->GetInterfaceUpdateCount();
	}
	ValidateAllInterfaceStatus();
	if (AppliedTurn <= ApplyRecievedPacketTurn)
	{
		AppliedTurn = 0;
		ApplyRecievedPacketTurn = 0;
	}
}

bool CheckEpsilon(const LHPoint& a, const LHPoint& b)
{
	return fabs(a.x - b.x) > INTERFACE_UPDATE_EPSILON || fabs(a.y - b.y) > INTERFACE_UPDATE_EPSILON ||
	       fabs(a.z - b.z) > INTERFACE_UPDATE_EPSILON;
}

bool CheckEpsilon(const MapCoords& a, const MapCoords& b)
{
	return abs(a.MapX() - b.MapX()) != 0 || abs(a.MapZ() - b.MapZ()) != 0;
}

bool32_t GInterface::InterfaceActionStartUsingRSystem(INTERFACE_ACTION_STATE state)
{
	StartUsingRSystem();
	flags.Locked = 1;
	SetActionState(state);
	SoundTag::Create(this, LH_SAMPLE_G_HANDGESTURE_02, false, LH_SAMPLE_PLAY_TYPE_ONCE, LH_SAMPLE_LOOP_FOREVER, false,
	                 true, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
	return true;
}

void GInterface::StartUsingRSystem()
{
	GGame::g_game->gesture_system->Reset();
	AddToRSystem(&LocalScreenCursorXY);
}

void GInterface::StopUsingRSystem()
{
	GetSpellSeedInHand();
	EnterCriticalSection(&LHScreen::CriticalSection);
	SoundTag::Remove(this, LH_SAMPLE_G_HANDGESTURE_02, AUDIO_SFX_BANK_TYPE_IN_GAME);
	flags.RSystemInProgress = 0;
	flags.RSystemStopped = 1;
	LeaveCriticalSection(&LHScreen::CriticalSection);
}

bool32_t GInterface::InterfaceActionStartApplyOnRelease()
{
	SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_APPLY_RELEASE);
	return true;
}

bool32_t GInterface::InterfaceActionPlaceInHand(Object* object)
{
	object->GetIndexOffset();
	if (object->ValidForPlaceInHand(GetStatus()) == true && !object->IsCannotBePickedUp() &&
	    (InInfluence || !object->InterfaceMustBeInInfluenceForInteraction()))
	{
		GGame::g_game->SetPacket(PACKET_TYPE_PLACE_OBJECT_IN_HAND, (unsigned long)object->GetIndexOffset());
		SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_PLACE_IN_HAND);
		flags.Flags = 0;
		flags.SetLocked();
		if (!(object->IsTree() || object->IsForest()) || (object->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS))
		{
			SoundTag::Create(object->Pos, LH_SAMPLE_G_PICKUPOBJECT, false, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false, true,
			                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
			if (object->IsVillager(NULL))
			{
				Villager* villager = dynamic_cast<Villager*>(object);
				if (villager->IsChild() && villager->IsAlive())
				{
					LH_SAMPLE sample =
						SoundTag::GetRandomSample(LH_SAMPLE_G_PICKUPCHILD_01, INTERFACE_PICKUP_SAMPLE_COUNT);
					SoundTag::Create(object->Pos, sample, false, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false, true,
					                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
				}
				else if (villager->IsWoman() && villager->IsAlive())
				{
					LH_SAMPLE sample =
						SoundTag::GetRandomSample(LH_SAMPLE_G_PICKUPWOMAN_01, INTERFACE_PICKUP_SAMPLE_COUNT);
					SoundTag::Create(object->Pos, sample, false, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false, true,
					                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
				}
				else if (villager->IsAlive())
				{
					LH_SAMPLE sample =
						SoundTag::GetRandomSample(LH_SAMPLE_G_PICKUPMAN_01, INTERFACE_PICKUP_SAMPLE_COUNT);
					SoundTag::Create(object->Pos, sample, false, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false, true,
					                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
				}
			}
		}
		return true;
	}
	return false;
}

void GInterface::SetActionState(INTERFACE_ACTION_STATE state)
{
	if (state != ActionState)
	{
		ActionState = state;
	}
}

bool32_t GInterface::IsMyCreatureFighting()
{
	if (GGame::g_game->Initialised)
	{
		Creature* creature = GetPlayer()->GetCreature();
		if (creature && creature->IsFighting())
		{
			return true;
		}
	}
	return false;
}

void GInterface::ResetActionState()
{
	if (GGame::g_game)
	{
		if (!IsActive())
		{
			SetActionState(INTERFACE_ACTION_STATE_INTERFACE_OFF);
			return;
		}
		if (GGame::g_game->GetCamera())
		{
			CameraModeNew3* mode = dynamic_cast<CameraModeNew3*>(GGame::g_game->GetCamera()->GetCurrentMode());
			if (IsMyCreatureFighting() && mode && mode->HasFight)
			{
				if (!status->GetFirstObjectInCurrentHand())
				{
					SetActionState(INTERFACE_ACTION_STATE_FIGHTING);
					return;
				}
			}
		}
	}
	SetActionState(INTERFACE_ACTION_STATE_NORMAL);
}

HELP_INTERFACE_RESULT GInterface::InterfaceActionProcessFirstGUIFeatures()
{
	if (CreatureMentalEditor::Instance)
	{
		if (CreatureMentalEditor::Instance->ProcessHand(Collide.GetPos(), flags.SelectLockOff, flags.ApplyLockOff) ==
		    HELP_INTERFACE_RESULT_RESET)
		{
			return HELP_INTERFACE_RESULT_RESET;
		}
	}
	else if (PSysEditorInterface::ProcessHand(Collide.GetPos(), flags.SelectLockOff, flags.ApplyLockOff) ==
	         HELP_INTERFACE_RESULT_RESET)
	{
		return HELP_INTERFACE_RESULT_RESET;
	}
	SetupBox::Showing = false;
	static bool lastActive = true;
	bool        active = true;
	if (SetupBox::GetCurrentActiveBox())
	{
		if (DialogBoxBase::LastShown && DialogBoxBase::LastShown->setup_box == SetupBox::GetCurrentActiveBox())
		{
			active = DialogBoxBase::LastShown->WantsMouseControl();
		}
		if (active)
		{
			SetupThing::MouseCaptured = (LHSys::GetMouse().Buttons & LH_MOUSE_BUTTON_LEFT_DOWN) ||
			                            (LHSys::GetMouse().Buttons & LH_MOUSE_BUTTON_RIGHT_DOWN) ||
			                            (LHSys::GetMouse().Buttons & LH_MOUSE_BUTTON_MIDDLE_DOWN);
			if (!FrontEnd::CursorOn)
			{
				FrontEnd::SetCursorOn();
			}
			lastActive = active;
			SetupBox::Showing = true;
			return HELP_INTERFACE_RESULT_RESET;
		}
		if (FrontEnd::CursorOn)
		{
			FrontEnd::SetCursorOff();
		}
		SetupBox::Showing = false;
	}
	else
	{
		active = false;
	}
	if (active)
	{
		SetupThing::MouseCaptured = LHSys::GetMouse().Buttons & LH_MOUSE_BUTTON_LEFT_DOWN;
		if (!FrontEnd::CursorOn)
		{
			FrontEnd::SetCursorOn();
		}
		lastActive = active;
		SetupBox::Showing = true;
		return HELP_INTERFACE_RESULT_RESET;
	}
	if (FrontEnd::CursorOn)
	{
		if (!GGame::g_game->Initialised || !GGame::g_game->MyInterface() ||
		    !GGame::g_game->MyInterface()->GetRenderHand() || GGame::g_game->MyInterface()->GetRenderHand()->HandOff ||
		    GGame::g_game->MyInterface()->GetRenderHand()->CursorOn != true)
		{
			FrontEnd::SetCursorOff();
			LHSys::GetMouse().SetCursor(NULL, LH_MOUSE_IMAGE_TYPE_HIDDEN, false);
		}
	}
	SetupBox::Showing = false;
	lastActive = active;
	return HELP_INTERFACE_RESULT_CONTINUE;
}

Creature* GInterface::GetFightingObject()
{
	Creature* creature = GetPlayer()->GetCreature();
	return creature->IsFighting() ? creature : NULL;
}

bool32_t GInterface::InterfaceActionSelectInterfacePosToFight(const MapCoords& coords)
{
	Object* fighting = GetFightingObject();
	GArena* arena = dynamic_cast<GArena*>(fighting);
	if (arena && arena->LinkedThing && arena->LinkedThing != GGame::g_game->MyInterfaceStatus())
	{
		return true;
	}
	if (!AppliedTurn && fighting)
	{
		if (coords.InBounds() && fighting->ValidToSelectFightThisToMapCoord(GetStatus(), coords))
		{
			Creature* creature = dynamic_cast<Creature*>(fighting);
			if (!creature)
			{
				return true;
			}
			LH3DCreature* creature3d = creature->GetCreature3D();
			LHPoint       point;
			GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
			if (point.GetDistance2D(creature3d->ArenaCentre) < creature3d->ArenaRadius &&
			    creature3d->NumFightIntersections < LH3D_CREATURE_MAX_FIGHT_INTERSECTIONS)
			{
				LHPoint  direction = point - creature3d->position;
				LHMatrix matrix;
				matrix.SetRotationY(-creature3d->Heading);
				matrix.TransformVector(direction);
				if (creature == GGame::g_game->MyPlayer()->GetCreature())
				{
					creature3d->AddFightIntersection(point, direction);
				}
				GGame::g_game->SetPacket(PACKET_TYPE_SELECT_MAP_COORD_TO_FIGHT, coords);
				InterfaceActionAppliedTurn();
				SoundTag::Create(coords, LH_SAMPLE_G_ACKNOWLEDGECOMMAND, false, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false,
				                 false, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
			}
		}
		else
		{
			InterfaceActionFailed(fighting, coords);
		}
	}
	return true;
}

bool32_t GInterface::InterfaceActionApplyInterfacePosToFight(const MapCoords& coords)
{
	Object* fighting = GetFightingObject();
	GArena* arena = dynamic_cast<GArena*>(fighting);
	if (arena && arena->LinkedThing && arena->LinkedThing != GGame::g_game->MyInterfaceStatus())
	{
		return true;
	}
	if (!AppliedTurn)
	{
		if (coords.InBounds() && fighting->ValidToApplyFightThisToMapCoord(GetStatus(), coords))
		{
			Creature* creature = dynamic_cast<Creature*>(fighting);
			if (!creature)
			{
				return true;
			}
			LH3DCreature* creature3d = creature->GetCreature3D();
			LHPoint       point;
			GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
			if (point.GetDistance2D(creature3d->ArenaCentre) < creature3d->ArenaRadius &&
			    creature3d->NumFightIntersections < LH3D_CREATURE_MAX_FIGHT_INTERSECTIONS)
			{
				LHPoint  direction = point - creature3d->position;
				LHMatrix matrix;
				matrix.SetRotationY(-creature3d->Heading);
				matrix.TransformVector(direction);
				if (creature == GGame::g_game->MyPlayer()->GetCreature())
				{
					creature3d->AddFightIntersection(point, direction);
				}
				GGame::g_game->SetPacket(PACKET_TYPE_APPLY_MAP_COORD_TO_FIGHT, coords);
				InterfaceActionAppliedTurn();
				SoundTag::Create(coords, LH_SAMPLE_G_ACKNOWLEDGECOMMAND, false, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false,
				                 false, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
			}
		}
		else
		{
			InterfaceActionFailed(fighting, coords);
		}
	}
	return true;
}

void GInterface::InterfaceActionApplyRecievedPacket()
{
	ApplyRecievedPacketTurn = GGame::g_game->data.GetGameTurn();
}

void GInterface::InterfaceActionAppliedTurn()
{
	AppliedTurn = GGame::g_game->data.GetGameTurn();
}

bool32_t GInterface::InterfaceActionStateInterfaceOff()
{
	return true;
}

void GInterface::SetRClickedObject(Object* object)
{
	LastRClickedObject.Set(object);
	LastRClickedTurn = GGame::g_game->data.GetGameTurn();
}

bool32_t GInterface::ProcessScriptConditions()
{
	if (flags.ApplyLockOff && ActionState == INTERFACE_ACTION_STATE_NORMAL && !status->GetFirstObjectInCurrentHand() &&
	    !(GGame::g_game->GameFlags & GAME_FLAG_PAUSED))
	{
		Object* object = Collide.object;
		if (object && (!GetStatus()->LeashStatus->IsActivated() || GetStatus()->LeashStatus->GetObjectAttachedTo() ||
		               !object->IsReward()))
		{
			SetRClickedObject(object);
		}
		else
		{
			LastRClickedObject.Clear();
			LastRClickedPos = Collide.GetPos();
			LastRClickedPosTurn = GGame::g_game->data.GetGameTurn();
		}
		return true;
	}
	if ((float)(int)(GGame::g_game->data.GetGameTurn() - LastRClickedPosTurn) *
	        GGameInfo::Info.MillisecondsPerGameTurn * INTERFACE_SECONDS_PER_MILLISECOND >
	    INTERFACE_LAST_RCLICKED_FORGET_TIME)
	{
		LastRClickedPos.Clear();
	}
	if ((float)(int)(GGame::g_game->data.GetGameTurn() - LastRClickedTurn) * GGameInfo::Info.MillisecondsPerGameTurn *
	        INTERFACE_SECONDS_PER_MILLISECOND >
	    INTERFACE_LAST_RCLICKED_FORGET_TIME)
	{
		LastRClickedObject.Clear();
	}
	return true;
}

SpellSeed* GInterface::GetSpellSeedInHand()
{
	Object* object = status->GetFirstObjectInCurrentHand();
	if (object)
	{
		return object->IsSpellSeed();
	}
	return NULL;
}

bool32_t GInterface::InterfaceActionSetBubbleGrip()
{
	SetActionState(INTERFACE_ACTION_STATE_BUBBLE_GRIP);
	flags.Locked = 1;
	return true;
}

bool32_t GInterface::InterfaceActionGiveHandObjectToObject(Object* object, Object* target)
{
	if (!AppliedTurn)
	{
		GGame::g_game->SetPacket(PACKET_TYPE_GIVE_HAND_OBJECT, (unsigned long)target->GetIndexOffset(),
		                         (unsigned long)hand.Get()->HandOrientation);
		InterfaceActionAppliedTurn();
		SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_GIVE);
		flags.WaitForGive = 1;
	}
	return true;
}

bool32_t GInterface::InterfaceActionHandObjectApplyToObject()
{
	Object* held = GetStatus()->GetFirstObjectInCurrentHand();
	Object* target = Collide.object;
	if (target && GetStatus()->ObjectHeldInHand() && target->ValidAsInterfaceTarget() &&
	    held->ValidToApplyThisToObject(GetStatus(), target) == 1)
	{
		if (!AppliedTurn)
		{
			SpellSeed* seed = held->IsSpellSeed();
			if (seed)
			{
				if (seed->GestureWillCast(GesturePacketData.Gesture))
				{
					GGame::g_game->gesture_system->Reset();
					if (seed->IsInterfacePowerUpWhenInHand())
					{
						GESTURE_TYPE result = GetPowerUpResult();
						if (result)
						{
							InitPowerUpSystem();
							GetGesturePacketData()->Gesture = result;
							GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_23);
						}
					}
				}
				else if (!target->IsSpellSeedReturnPoint())
				{
					return InterfaceActionFailed(held, target->Pos);
				}
				HandPhysicsInfo  info;
				HandPhysicsInfo& handPhysics = GGame::g_game->MyInterface()->GetRenderHand()->HandPhysics;
				info.ThrowVelocity = handPhysics.ThrowVelocity;
				info.HandPos = handPhysics.HandPos;
				info.ThrowAngularVelocity = handPhysics.ThrowAngularVelocity;
				info.HandAngles.x = handPhysics.HandAngles.x;
				info.HandAngles.y = handPhysics.HandAngles.y;
				info.HandAngles.z = handPhysics.HandAngles.z;
				GGame::g_game->SetPacket(PACKET_TYPE_SET_HAND_PHYSICS, info);
			}
			GGame::g_game->SetPacket(PACKET_TYPE_APPLY_OBJECT_TO_HAND_OBJECT, target->GetIndexOffset(),
			                         &GesturePacketData);
			InterfaceActionAppliedTurn();
			SetActionState(INTERFACE_ACTION_STATE_WAIT_FOR_APPLY_RELEASE_NO_ACTION);
		}
		return true;
	}
	return false;
}

// BW1W120 00d17d38
static LHPoint LastThrowVelocity;
// BW1W120 00d17d28
static LHPoint LastThrowHandPos;
// BW1W120 00d17d24
static float LastThrowSpinZ;
// BW1W120 00d17d20
static float LastThrowSpinX;

bool32_t GInterface::InterfaceActionHandObjectApplyToPos()
{
	Object*          held = GetStatus()->GetFirstObjectInCurrentHand();
	const MapCoords& collidePos = Collide.GetPos();
	MapCoords        coords;
	coords.SetWholeX(collidePos.WholeX());
	coords.SetWholeZ(collidePos.WholeZ());
	coords.SetAltitude(collidePos.Altitude());
	if (!AppliedTurn)
	{
		SpellSeed* seed = held->IsSpellSeed();
		if (seed)
		{
			if (PowerUpVisualActive)
			{
				LHPoint& visualPos = PowerUpVisualPos;
				GesturePacketData.Position = visualPos;
				GesturePacketData.Size = PowerUpVisualScale;
				GesturePacketData.Gesture = PowerUpVisualLevel;
				if (seed->GetCastGesture())
				{
					coords.SetX(visualPos.x);
					coords.SetZ(visualPos.z);
					coords.SetAltitude(0.0f);
				}
			}
			else
			{
				GesturePacketData.Gesture = 0;
			}
		}
		if (coords.InBounds() && held->ValidToApplyThisToMapCoord(GetStatus(), coords) && InInfluence)
		{
			if (seed)
			{
				if (seed->GestureWillCast(GesturePacketData.Gesture))
				{
					GGame::g_game->gesture_system->Reset();
					PowerUpVisualActive = false;
					if (seed->IsInterfacePowerUpWhenInHand())
					{
						GESTURE_TYPE result = GetPowerUpResult();
						if (result)
						{
							InitPowerUpSystem();
							GetGesturePacketData()->Gesture = result;
							GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_23);
						}
					}
				}
				else
				{
					return InterfaceActionFailed(held, coords);
				}
				HandPhysicsInfo  info;
				HandPhysicsInfo& handPhysics = GGame::g_game->MyInterface()->GetRenderHand()->HandPhysics;
				info.ThrowVelocity = handPhysics.ThrowVelocity;
				info.HandPos = handPhysics.HandPos;
				info.ThrowAngularVelocity = handPhysics.ThrowAngularVelocity;
				info.HandAngles.x = handPhysics.HandAngles.x;
				info.HandAngles.y = handPhysics.HandAngles.y;
				info.HandAngles.z = handPhysics.HandAngles.z;
				LastThrowVelocity = info.ThrowVelocity;
				LastThrowHandPos = info.HandPos;
				LastThrowSpinZ = info.ThrowAngularVelocity.y;
				LastThrowSpinX = info.ThrowAngularVelocity.x;
				GGame::g_game->SetPacket(PACKET_TYPE_SET_HAND_PHYSICS, info);
				int sequence = HandPositionSequence;
				PacketSendTimes[HandPositionSequence] = GetTickCount();
				HandPositionSequence = (HandPositionSequence + 1) % PACKET_SEND_TIMES_COUNT;
				GGame::g_game->SetPacket(PACKET_TYPE_UPDATE_HAND_POSITION, coords, &info.HandPos, sequence);
			}
			GesturePacketData.SetCastPosition(coords);
			GGame::g_game->SetPacket(PACKET_TYPE_APPLY_COORD_TO_HAND_OBJECT, &GesturePacketData);
			InterfaceActionAppliedTurn();
		}
		else
		{
			InterfaceActionFailed(held, coords);
		}
	}
	return true;
}

bool32_t GInterface::InterfaceActionActualTap(Object* object)
{
	if (GetStatus()->LeashStatus->GetObjectAttachedTo() != object)
	{
		if ((InInfluence || !object->InterfaceMustBeInInfluenceForInteraction()) &&
		    object->InterfaceValidToTap(GetStatus()) == true && !object->IsCannotBePickedUp())
		{
			GGame::g_game->SetPacket(PACKET_TYPE_TAP_OBJECT, (unsigned long)object->GetIndexOffset());
		}
		flags.Flags = 0;
		ResetActionState();
	}
	return true;
}

bool32_t GInterface::InterfaceActionTappedObject(Object* object)
{
	if (object && (!(GetStatus()->LeashStatus->IsActivated() && !GetStatus()->LeashStatus->GetObjectAttachedTo()) ||
	               !object->IsReward()))
	{
		SetRClickedObject(object);
	}
	if (GetStatus()->LeashStatus->IsActivated() && !GetStatus()->LeashStatus->GetObjectAttachedTo() &&
	    object->ValidAsInterfaceTarget() == true && object->ValidAsInterfaceLeashTarget() &&
	    InterfaceActionApplyLeash(object) == true)
	{
		flags.Flags = 0;
		ResetActionState();
		return true;
	}
	return InterfaceActionActualTap(object);
}

Object* GInterface::InterfaceActionCheckPosForApplyObject(const MapCoords& pos)
{
	if (!HandIsOverLand)
	{
		return NULL;
	}
	MapCoords handCoords(HandPosOnLand);
	if (handCoords.IsZero())
	{
		return NULL;
	}
	if (handCoords.IsWater())
	{
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(Collide.GetPos(), point);
		FishRush* fish = FishRush::CollideWithFish(&point);
		if (fish != NULL)
		{
			FishFarm* farm = NULL;
			while ((farm = GGame::g_game->GameLists.FishFarms.GetNext(farm)) != NULL)
			{
				if (farm->Rush == fish)
				{
					break;
				}
			}
			if (farm != NULL)
			{
				Collide.SetObject(farm, FLT_MAX);
				return farm;
			}
		}
	}
	MapCoords minCoords = handCoords;
	MapCoords maxCoords = handCoords;
	MapCoords current;
	float     bestDistance = INTERFACE_APPLY_OBJECT_SEARCH_RADIUS;
	Object*   best = NULL;
	minCoords.SetMetersX(minCoords.MetersX() - INTERFACE_APPLY_OBJECT_SEARCH_RADIUS);
	minCoords.SetMetersZ(minCoords.MetersZ() - INTERFACE_APPLY_OBJECT_SEARCH_RADIUS);
	maxCoords.SetMetersX(maxCoords.MetersX() + INTERFACE_APPLY_OBJECT_SEARCH_RADIUS);
	maxCoords.SetMetersZ(maxCoords.MetersZ() + INTERFACE_APPLY_OBJECT_SEARCH_RADIUS);
	for (short x = minCoords.MapX(); x <= (short)maxCoords.MapX(); x++)
	{
		for (short z = minCoords.MapZ(); z <= (short)maxCoords.MapZ(); z++)
		{
			current.SetupMapXZ(x, z);
			if (current.InBounds())
			{
				for (MapCellIterator it = current.GetFirstIterator(); it.object != NULL;
				     it.object = it.object->GetMapChild(*it.cell), it.MoveToMobileObsIfNeededAndPoss())
				{
					if (dynamic_cast<Fragment*>(it.object) == NULL)
					{
						float distance = handCoords.GetDistance(it.object->Pos);
						if (distance < bestDistance)
						{
							bestDistance = distance;
							best = it.object;
						}
					}
				}
			}
		}
	}
	HandRadius = pos.GetDistance(handCoords);
	if (best != NULL && bestDistance <= HandRadius)
	{
		Collide.SetObject(best, FLT_MAX);
		return best;
	}
	return NULL;
}

bool32_t GInterface::InterfaceActionApplyMapPos(const MapCoords& pos)
{
	if (pos.IsZero())
	{
		return true;
	}
	if (GetStatus()->LeashStatus->IsActivated() && !GetStatus()->LeashStatus->GetObjectAttachedTo())
	{
		Creature* creature = GetPlayer()->GetCreature();
		if (creature)
		{
			if (creature->mind->agenda.SubActionAgenda
			        .SubActions[creature->mind->agenda.SubActionAgenda.CurrentSubAction]
			        .Action != CREATURE_SUB_STATE_ACTIONS_TRANSPORTED_BY_TELEPORT)
			{
				GGame::g_game->SetPacket(PACKET_TYPE_LEASH_ACT_ON_MAP_COORD, pos);
				flags.Flags = 0;
				return true;
			}
		}
	}
	PuzzleGame::InterfaceClickForChess(pos);
	PuzzleGame::AppliedMapPos = pos;
	return true;
}

bool32_t GInterface::InterfaceActionApplyLeash(Object* object)
{
	if (!object)
	{
		return false;
	}
	Creature* creature = GetPlayer()->GetCreature();
	if (!creature || creature->GetInterfaceStatusLeashOn() != GetStatus())
	{
		return false;
	}
	CREATURE_SUB_STATE_ACTIONS action = CREATURE_SUB_STATE_ACTIONS_LAST;
	if (creature->mind->agenda.SubActionAgenda.NumSubActions > 0)
	{
		action = creature->mind->agenda.SubActionAgenda.GetCurrentSubAction()->Action;
	}
	if (creature && action != CREATURE_SUB_STATE_ACTIONS_TRANSPORTED_BY_TELEPORT)
	{
		GGame::g_game->SetPacket(PACKET_TYPE_LEASH_ACT_ON_OBJECT, (unsigned long)object->GetIndexOffset());
		return true;
	}
	return false;
}

bool32_t GInterface::InterfaceActionFightToObject(Object* object, PACKET_TYPE packet_type, bool32_t apply)
{
	Creature* creature = dynamic_cast<Creature*>(object);
	if (!creature)
	{
		return true;
	}
	Creature* myCreature = GGame::g_game->MyPlayer()->GetCreature();
	Creature* opponent = myCreature->mind->agenda.SubActionAgenda.Partner;
	if (creature != myCreature && creature != opponent)
	{
		return true;
	}
	LH3DCreature* myCreature3d = myCreature->physical->Creature3d;
	if (myCreature3d->NumFightIntersections >= LH3D_CREATURE_MAX_FIGHT_INTERSECTIONS)
	{
		return true;
	}
	LH3DCreature* creature3d = creature->physical->Creature3d;
	LHCoord       cursor = GetScreenCursorXY();
	LHPoint       point;
	LHPoint       cameraPos;
	LHPoint       direction;
	GUtils::SetPointFromScreenPointAndDistance(&cursor, 1.0f, &point);
	GGame::g_game->GetCamera();
	cameraPos = *LH3DTech::GetCameraPosition();
	direction = point - cameraPos;
	MeshIntersect intersect;
	if (!intersect.GetNearestIntersection(creature3d->GetMesh(), creature3d->GetMatrixBuffer(), &cameraPos, &direction,
	                                      false, NULL, NULL, false))
	{
		return true;
	}
	FIGHT_MOVE move;
	long       target;
	if (creature == myCreature)
	{
		move = CTR_HIT_BLOCK;
		target = 1;
	}
	else if (creature == opponent)
	{
		LH3DCreature* opponent3d = opponent->physical->Creature3d;
		LHPoint       pos;
		LHPoint       normal;
		move = CTR_HIT_MIDDLE;
		intersect.GetWorldPositionAndInwardNormal(creature3d->GetMesh(), creature3d->GetMatrixBuffer(), &pos, &normal);
		float height = (pos.y - opponent3d->position.y) / opponent3d->GetHeadHeight();
		if (height < INTERFACE_FIGHT_LOW_HIT_HEIGHT)
		{
			move = CTR_HIT_LOW;
		}
		if (height > INTERFACE_FIGHT_HIGH_HIT_HEIGHT)
		{
			move = CTR_HIT_HIGH;
		}
		target = 0;
	}
	if (!AppliedTurn)
	{
		myCreature3d->AddFightIntersection(target, intersect);
		GGame::g_game->SetPacket(packet_type, (unsigned long)object->GetIndexOffset(), (unsigned long)move);
		ActionStartTime = GGame::g_game->RenderTime;
		ActionStartGameTurn = GGame::g_game->data.GetGameTurn();
		if (apply)
		{
			SetActionState(INTERFACE_ACTION_STATE_FIGHT_APPLY);
		}
		else
		{
			SetActionState(INTERFACE_ACTION_STATE_FIGHT_SELECT);
		}
		SoundTag::Create(object->Pos, LH_SAMPLE_G_ACKNOWLEDGECOMMAND, false, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false,
		                 false, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
	}
	return true;
}

bool32_t GInterface::InterfaceActionDoubleApply()
{
	Object* object = Collide.object;
	if (!object)
	{
		object = InterfaceActionCheckPosForApplyObject(Collide.GetPos());
	}
	if (object)
	{
		Creature* creature = GetPlayer()->GetCreature();
		if (creature && creature->GetPlayer() == GetPlayer())
		{
			GameThingWithPos* attached = NULL;
			for (GInterfaceStatus* leashStatus = GetPlayer()->GetNextInterfaceStatus(NULL); leashStatus;
			     leashStatus = GetPlayer()->GetNextInterfaceStatus(leashStatus))
			{
				attached = leashStatus->LeashStatus->GetObjectAttachedTo();
				if (attached)
				{
					break;
				}
			}
			if (attached)
			{
				if (attached == object || object == creature)
				{
					GGame::g_game->SetPacket(PACKET_TYPE_LEASH_TO_OBJECT, 0UL);
				}
			}
			else if (object != creature && object->ValidAsInterfaceTarget() == true &&
			         creature->GetInterfaceStatusLeashOn() == GetStatus())
			{
				if (dynamic_cast<OneOffSpellSeed*>(object))
				{
					InterfaceActionActualTap(object);
				}
				else if (object->ValidAsInterfaceLeashTarget())
				{
					GGame::g_game->SetPacket(PACKET_TYPE_LEASH_TO_OBJECT, (unsigned long)object->GetIndexOffset());
				}
			}
		}
	}
	flags.Flags = 0;
	ResetActionState();
	return true;
}

bool32_t GInterface::InterfaceActionSetEmptyHandPacket()
{
	Object*         held = hand.Get()->HeldObject;
	HandPhysicsInfo info;
	if (held && held->Game3dObject)
	{
		LHMatrix& matrix = held->Game3dObject->matrix;
		info.HandPos = matrix.GetPos();
		matrix.GetYXZ(&info.HandAngles.y, &info.HandAngles.x, &info.HandAngles.z);
	}
	else
	{
		info = GetStatus()->GetHandPhysics();
	}
	info.ThrowVelocity.SetNull();
	info.ThrowAngularVelocity.SetNull();
	GGame::g_game->SetPacket(PACKET_TYPE_SET_HAND_PHYSICS, info);
	GGame::g_game->SetPacket(PACKET_TYPE_EMPTY_HAND);
	return true;
}

bool32_t GInterface::InterfaceActionStartLeashInteract()
{
	LHPoint           handPos = GGame::g_game->MyInterface()->GetRenderHand()->GetPos();
	LH3DCreature*     creature3d = GGame::g_game->MyPlayer()->GetCreature()->GetCreature3D();
	GameThingWithPos* attached = GetStatus()->LeashStatus->GetObjectAttachedTo();
	if (attached)
	{
		CreatureInteractLeash->Init(&creature3d->SafeBuffer0[creature3d->HeadGrowBone].GetPos(), &handPos);
		CreatureInteractLeash->CopyStyle(LocalLeash);
		CreatureInteractLeash->RestLength = 1.5f * LocalLeash->RestLength;
		CreatureInteractLeash->TautLength = 1.5f * LocalLeash->TautLength;
		CreatureInteractLeash->MaxLength = 1.5f * LocalLeash->MaxLength;
		LHPoint objectPos;
		GLandscape::ConvertMapCoordToLandscapePoint(attached->Pos, objectPos);
		ObjectInteractLeash->Init(&objectPos, &handPos);
		ObjectInteractLeash->CopyStyle(LocalLeash);
		ObjectInteractLeash->RestLength = 5.0f;
		ObjectInteractLeash->TautLength = 2.0f;
		ObjectInteractLeash->MaxLength = 100.0f;
		SetActionState(INTERFACE_ACTION_STATE_LEASH_INTERACT);
	}
	return true;
}

bool32_t GInterface::InterfaceActionEndFightAction()
{
	long time = GGame::g_game->RenderTime - ActionStartTime;
	long turnTime = (GGame::g_game->GetGameTurn() - ActionStartGameTurn + 1) * GAME_MILLISECONDS_PER_TURN;
	if (time >= turnTime)
		time = turnTime;
	GGame::g_game->SetPacket(PACKET_TYPE_END_FIGHT_TO_OBJECT, time, 0L);
	GGame::g_game->MyPlayer()->GetCreature()->physical->Creature3d->ValidateLastFightIntersection(time);
	ResetActionState();
	flags.Flags = 0;
	return true;
}
