#include <stdint.h>

static uint32_t UnusedStatic[2] = {0};

#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h"

#include "InterfaceActionState.h"
#include "InterfaceHandState.h"

class GInterface;

struct ActionToHandState
{
	HAND_STATE (GInterface::*Calculate)();
	HAND_STATE  State;
	bool32_t    NoCross;
	const char* Name;
};
static_assert(sizeof(ActionToHandState) == 0x20, "ActionToHandState size is incorrect");

#include "Game.h"
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#if defined(VERSION_BW1W130)
#include <P5/P5dll.h>
#include <P5/P5Bend.h>
#endif

#include <LHALL/Released/Headers/LH3DDivers.h>
#include "Abode.h"
#include "Bubble.h"
#include "BuildingSite.h"
#include "Camera.h"
#include "camerahelp.h"
#include "CameraModeNew3.h"
#include "CitadelEntrance.h"
#include "CitadelHeart.h"
#include "Creature.h"
#include "CreatureMental.h"
#include "Game3DObject.h"
#include "HelpProfile.h"
#include "HelpSystem.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"
#include "Object.h"
#include "ObjectInfo.h"
#include "OneOffSpellSeed.h"
#include "ScriptHighlight.h"
#include "ShowNeedsInfo.h"
#include "ShowNeedsVisuals.h"
#include "SpellIcon.h"
#include "SpellSeed.h"
#include "SpellSeedInfo.h"
#include "Temple.h"
#include "ToolTips.h"
#include "Utils.h"
#include <Lionhead/LH3DLib/development/LH3DFragMesh.h>
#include "Workshop.h"

const float ZoomTipDistance = 15.0f;
const float ZoomTipPitch = 0.55f;

inline bool InterfaceLimitFlags::IsOnlyInteractWithHighlights() const
{
	return OnlyInteractWithHighlights;
}

inline void InterfaceHandState::SetState(HAND_STATE state)
{
	hand_state = state;
}

void GInterface::CalculateInCitadel(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                    HELP_EVENT_TYPE* event)
{
	GGame::g_game->temple->CalculateTooltipsInsideCitadel(action, text, align);
}

bool32_t GInterface::CalculateLeashToolTip(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                           HELP_EVENT_TYPE* event)
{
	GLeashStatus* leash = GGame::g_game->MyInterface()->GetStatus()->LeashStatus;
	Object*       object = GGame::g_game->MyInterface()->GetCollide().GetObjectA();
	if (leash->Activated)
	{
		if (leash->GetObjectAttachedTo())
		{
			if (leash->GetObjectAttachedTo() == GGame::g_game->MyInterface()->GetCollide().GetObjectA())
			{
				*action = BINDABLE_ACTION_ACTION;
				*text = HELP_TEXT_TOOLTIP_49;
				*event = HELP_EVENT_TYPE_41;
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			}
		}
		else if (object)
		{
			Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
			if (creature && creature->DevelopmentPhase >= DEVELOPMENT_PHASE_LEASH_ATTACH_TO_HOUSE &&
			    object != creature && object->ValidAsInterfaceTarget() == true)
			{
				OneOffSpellSeed* seed = dynamic_cast<OneOffSpellSeed*>(object);
				SpellIcon*       icon = dynamic_cast<SpellIcon*>(object);
				if (!icon && !seed)
				{
					*action = BINDABLE_ACTION_ACTION;
					*text = HELP_TEXT_TOOLTIP_50;
					*event = HELP_EVENT_TYPE_40;
					ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				}
			}
		}
		else
		{
			*action = BINDABLE_ACTION_ACTION;
			*text = HELP_TEXT_TOOLTIP_FOCUS_CREATURE;
			*event = HELP_EVENT_TYPE_47;
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_47);
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		}
	}
	return false;
}

void GInterface::CalculateMoveToolTip(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                      HELP_EVENT_TYPE* event)
{
	if (CalculateLeashToolTip(action, text, align, event))
		return;
	*action = BINDABLE_ACTION_MOVE;
	CameraModeNew3* mode = dynamic_cast<CameraModeNew3*>(GGame::g_game->GetCamera()->GetCurrentMode());
	uint32_t        tricons = mode ? mode->MouseTriconFlags : 0;
	bool rotate = (tricons & CAMERA_TRICON_INPUT_ROTATE) && (CameraHelp::EnabledFeatures & CAMERA_FEATURE_ROTATE);
	if ((tricons & CAMERA_TRICON_INPUT_PITCH) && (CameraHelp::EnabledFeatures & CAMERA_FEATURE_PITCH))
	{
		*text = HELP_TEXT_TOOLTIP_04;
		*align = (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN);
		*event = HELP_EVENT_TYPE_PITCH;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (rotate)
	{
		*text = HELP_TEXT_TOOLTIP_05;
		*align = (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);
		*event = HELP_EVENT_TYPE_ROTATE;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (GGame::g_game->MyInterface()->GetHandRenderCollidePos().IsWater())
	{
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(GGame::g_game->MyInterface()->GetHandRenderCollidePos(), point);
		if (GGame::g_game->MyInterface()->IsInInfluence() && FishRush::CollideWithFish(&point))
		{
			*action = BINDABLE_ACTION_ACTION;
			*text = HELP_TEXT_TOOLTIP_PICK_UP;
			*event = HELP_EVENT_TYPE_0;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
	}
	mode = dynamic_cast<CameraModeNew3*>(GGame::g_game->GetCamera()->GetCurrentMode());
	if (mode && mode->ScreenCentreHit)
	{
		GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_44);
		if (mode->HeadingDistance < ZoomTipDistance && GGame::g_game->GetCamera()->CalculatePitch() > ZoomTipPitch &&
		    (CameraHelp::EnabledFeatures & CAMERA_FEATURE_ZOOM))
		{
			*action = BINDABLE_ACTION_ZOOM_IN;
			*text = HELP_TEXT_TOOLTIP_ZOOM_OUT;
			*event = HELP_EVENT_TYPE_ZOOM;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
	}
	*text = HELP_TEXT_TOOLTIP_MOVE;
	*align = (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);
	*event = HELP_EVENT_TYPE_DRAG;
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
}

void GInterface::CalculateMagicCast(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                    HELP_EVENT_TYPE* event)
{
	GInterface* playerInterface = GGame::g_game->MyInterface();
	if (!playerInterface->IsInInfluence())
	{
		CalculateMoveToolTip(action, text, align, event);
		return;
	}
	Object*    object = playerInterface->GetCollide().GetObjectA();
	Object*    held = playerInterface->status->GetFirstObjectInCurrentHand();
	SpellSeed* seed = held->IsSpellSeed();
	if (!seed || !seed->info)
		return;
	MAGIC_TYPE magic = seed->GetSpellSeedInfo()->GetMagicType(playerInterface->Gesture);
	if (object)
	{
		if (held->ValidToApplyThisToObject(playerInterface->status, object))
		{
			*action = BINDABLE_ACTION_ACTION;
			*text = HELP_TEXT_TOOLTIP_15;
			*event = HELP_EVENT_TYPE_9;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
	}
	else if (held->ValidToApplyThisToMapCoord(playerInterface->status, playerInterface->GetCollide().GetPos()))
	{
		*action = BINDABLE_ACTION_ACTION;
		*text = HELP_TEXT_TOOLTIP_15;
		*event = HELP_EVENT_TYPE_9;
		if (magic == MAGIC_TYPE_STORM_WIND_RAIN || magic == MAGIC_TYPE_STORM_WIND_RAIN_LIGHTNING ||
		    magic == MAGIC_TYPE_TORNADO || magic == MAGIC_TYPE_SHIELD || magic == MAGIC_TYPE_PHYSICAL_SHIELD)
			*text = HELP_TEXT_TOOLTIP_127;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	CalculateMoveToolTip(action, text, align, event);
}

void GInterface::CalculatePickUpOrCatch(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                        HELP_EVENT_TYPE* event)
{
	Object* object = GGame::g_game->MyInterface()->GetCollide().GetObjectA();
	if (!GGame::g_game->MyInterface()->Limits.IsOnlyInteractWithHighlights())
	{
		if (object && object->IsFlying() && object->Pos.Altitude() >= 0.0f)
		{
			*action = BINDABLE_ACTION_ACTION;
			*text = HELP_TEXT_TOOLTIP_14;
			*event = HELP_EVENT_TYPE_3;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
		if (object->IsCannotBePickedUp() || CalculateLeashToolTip(action, text, align, event))
			return;
		OneOffSpellSeed* seed = dynamic_cast<OneOffSpellSeed*>(object);
		if (seed)
		{
			*text = seed->GetOverwritePickUpToolTip();
			*event = HELP_EVENT_TYPE_0;
			ToolTips::SubmitToolTips(*text, *action, *align, true, event);
			return;
		}
		*action = BINDABLE_ACTION_ACTION;
		*event = HELP_EVENT_TYPE_2;
		uint32_t tip = object->GetOverwritePickUpToolTip();
		if (!tip)
			*text = HELP_TEXT_TOOLTIP_PICK_UP;
		else
			*text = tip;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		if (object->InterfaceValidToTap(GGame::g_game->MyInterface()->GetStatus()))
		{
			tip = object->GetOverwriteTapToolTip();
			if (!tip)
				*text = HELP_TEXT_TOOLTIP_08;
			else
				*text = tip;
			*action = BINDABLE_ACTION_ACTION;
			*event = HELP_EVENT_TYPE_8;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		}
	}
	else
		CalculateMoveToolTip(action, text, align, event);
}

void GInterface::CalculateObjectInHand(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                       HELP_EVENT_TYPE* event)
{
	Object* held = GGame::g_game->MyInterface()->GetStatus()->GetFirstObjectInCurrentHand();
	if (held && held->IsQueryIcon())
	{
		*action = BINDABLE_ACTION_ACTION;
		*text = HELP_TEXT_TOOLTIP_10;
		*event = HELP_EVENT_TYPE_HELP_QUERY;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (!GGame::g_game->MyInterface()->IsInInfluence())
	{
		CalculateMoveToolTip(action, text, align, event);
		return;
	}
	Object* object = GGame::g_game->MyInterface()->GetCollide().GetObjectA();
	*action = BINDABLE_ACTION_ACTION;
	if (object && held)
	{
		if (object->IsScaffold() && held->IsScaffold())
		{
			if (held->ValidToApplyThisToObject(GGame::g_game->MyInterface()->GetStatus(), object))
			{
				*action = BINDABLE_ACTION_ACTION;
				*text = HELP_TEXT_TOOLTIP_51;
				*event = HELP_EVENT_TYPE_0;
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				return;
			}
		}
		else if (object->InterfaceValidToGiveObject(GGame::g_game->MyInterface()->GetStatus(), held) == true)
		{
			*text = HELP_TEXT_TOOLTIP_21;
			*event = HELP_EVENT_TYPE_5;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
		else if (held->ValidToApplyThisToObject(GGame::g_game->MyInterface()->GetStatus(), object))
		{
			if (object->IsSacrificeAltar())
			{
				*text = HELP_TEXT_TOOLTIP_27;
				*event = HELP_EVENT_TYPE_7;
			}
			else
			{
				*text = HELP_TEXT_TOOLTIP_28;
				*event = HELP_EVENT_TYPE_6;
			}
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
	}
	*text = HELP_TEXT_TOOLTIP_124;
	if (held)
	{
		uint32_t tip = held->GetOverwriteDropToolTip();
		if (tip)
			*text = tip;
	}
	*align = KEYALIGN_ANCHOR_LEFT;
	*event = HELP_EVENT_TYPE_0;
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
	*text = HELP_TEXT_TOOLTIP_02;
	*align = (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);
	*event = HELP_EVENT_TYPE_4;
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
}

void GInterface::CalculateOverObject(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                     HELP_EVENT_TYPE* event)
{
	if (CalculateLeashToolTip(action, text, align, event))
		return;
	Object* object = GGame::g_game->MyInterface()->GetCollide().GetObjectA();
	dynamic_cast<BuildingSite*>(object);
	SpellIcon* spell = object->CastSpellIcon();
	if (!spell || !spell->GetWorshipSpellIcon())
	{
		MultiMapFixed* building = dynamic_cast<MultiMapFixed*>(object);
		if (building && (!building->IsBuilt() || !building->IsRepaired()) && !building->IsFeature() &&
		    (!building->GetPlayer() || building->GetPlayer() == GGame::g_game->MyPlayer()))
		{
			*action = BINDABLE_ACTION_NONE;
			if (CameraHelp::EnabledFeatures & CAMERA_FEATURE_PITCH)
			{
				*text = HELP_TEXT_TOOLTIP_WOOD_REQUIRED;
				*event = HELP_EVENT_TYPE_0;
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				*text = HELP_TEXT_TOOLTIP_BUILDING_COMPLETED;
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				return;
			}
		}
	}
	ShowNeedsVisuals* needs = dynamic_cast<ShowNeedsVisuals*>(object);
	if (needs)
	{
		*text = HELP_TEXT_TOOLTIP_PICK_UP;
		if (needs->info == &GShowNeedsInfo::Infos[SHOW_NEEDS_INFO_WORKSHOP_WOOD])
			*text = HELP_TEXT_TOOLTIP_WOOD_REQUIRED;
		else if (needs->info == &GShowNeedsInfo::Infos[SHOW_NEEDS_INFO_HUNGER])
			*text = HELP_TEXT_TOOLTIP_FOOD_DESIRE;
		else if (needs->info == &GShowNeedsInfo::Infos[SHOW_NEEDS_INFO_LIFE])
			*text = HELP_TEXT_TOOLTIP_REST_DESIRE;
		*event = HELP_EVENT_TYPE_0;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (object)
	{
		if (object->IsCitadelHeart())
		{
			*text = HELP_TEXT_TOOLTIP_TEMPLE_HEALTH;
			*event = HELP_EVENT_TYPE_0;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
		bool32_t isTown = object->IsTownCentre() || object->IsTotemStatue();
		if (isTown)
		{
			*text = HELP_TEXT_TOOLTIP_BELIEF_LEFT;
			*event = HELP_EVENT_TYPE_0;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			*text = HELP_TEXT_TOOLTIP_POPULATION;
			*event = HELP_EVENT_TYPE_0;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
		if (object->IsCreature())
		{
			if (!object->IsControlledByScript() && object->GetPlayer() &&
			    (GGame::g_game->MyPlayer() == object->GetPlayer() || GGame::g_game->MyInterface()->IsInInfluence()))
			{
				*text = HELP_TEXT_TOOLTIP_19;
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				return;
			}
		}
		else if (GGame::g_game->MyInterface()->IsInInfluence() || !object->InterfaceMustBeInInfluenceForInteraction())
		{
			CitadelEntrance* entrance = dynamic_cast<CitadelEntrance*>(object);
			Workshop*        workshop = dynamic_cast<Workshop*>(object);
			SpellIcon*       icon = object->CastSpellIcon();
			if (icon)
			{
				*text = icon->GetOverwriteTapToolTip();
				*event = HELP_EVENT_TYPE_0;
				ToolTips::SubmitToolTips(*text, *action, *align, true, event);
				return;
			}
			else if (workshop && workshop->IsBuilt())
			{
				*text = HELP_TEXT_TOOLTIP_129;
				*event = HELP_EVENT_TYPE_0;
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				return;
			}
			else if (entrance && entrance->Heart && entrance->Heart->IsBuilt())
			{
				if (entrance->Heart->GetPlayer() == GGame::g_game->MyPlayer())
				{
					*action = BINDABLE_ACTION_ACTION;
					*text = HELP_TEXT_TOOLTIP_89;
					*event = HELP_EVENT_TYPE_0;
					ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				}
				return;
			}
			else if (object->IsStoragePit(NULL))
			{
				*action = BINDABLE_ACTION_NONE;
				*text = HELP_TEXT_TOOLTIP_STORED;
				*event = HELP_EVENT_TYPE_0;
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				return;
			}
			else if (object->IsSacrificeAltar())
			{
				*text = HELP_TEXT_TOOLTIP_PRAYER_ENERGY;
				*event = HELP_EVENT_TYPE_0;
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				return;
			}
			else if (object->IsTownDesireFlag())
			{
				*action = BINDABLE_ACTION_NONE;
				*text = HELP_TEXT_TOOLTIP_NEED;
				*event = HELP_EVENT_TYPE_0;
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				return;
			}
			else if (object->IsScriptHighlight())
			{
				*action = BINDABLE_ACTION_ACTION;
				if (((ScriptHighlight*)object)->Active)
				{
					*text = HELP_TEXT_TOOLTIP_46;
					*event = HELP_EVENT_TYPE_34;
				}
				else
				{
#ifdef VERSION_BW1WCI
					*text = object->GetOverwriteTapToolTip();
#else
					*text = HELP_TEXT_TOOLTIP_17;
#endif
					*event = HELP_EVENT_TYPE_35;
				}
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				return;
			}
			else if (object->InterfaceValidToTap(GGame::g_game->MyInterface()->GetStatus()) &&
			         !object->IsCannotBePickedUp())
			{
				uint32_t tip = object->GetOverwriteTapToolTip();
				if (!tip)
					*text = HELP_TEXT_TOOLTIP_08;
				else
					*text = tip;
				*action = BINDABLE_ACTION_ACTION;
				*event = HELP_EVENT_TYPE_8;
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				return;
			}
		}
	}
	CalculateMoveToolTip(action, text, align, event);
}

void GInterface::CalculateDuringFight(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                      HELP_EVENT_TYPE* event)
{
	Object* object = GGame::g_game->MyInterface()->GetCollide().GetObjectA();
	if (object && object->IsCreature())
	{
		if (object->GetPlayer() == GGame::g_game->MyPlayer())
		{
			*action = BINDABLE_ACTION_ACTION;
			*text = HELP_TEXT_TOOLTIP_23;
			*event = HELP_EVENT_TYPE_36;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
		if (object == GGame::g_game->MyPlayer()->GetCreature()->mind->agenda.SubActionAgenda.Partner)
		{
			*action = BINDABLE_ACTION_ACTION;
			*text = HELP_TEXT_TOOLTIP_24;
			*event = HELP_EVENT_TYPE_37;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
	}
	*action = BINDABLE_ACTION_ACTION;
	*text = HELP_TEXT_TOOLTIP_47;
	*event = HELP_EVENT_TYPE_39;
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
}

void GInterface::CalculateCanSelectLock(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                        HELP_EVENT_TYPE* event)
{
	if (CalculateLeashToolTip(action, text, align, event))
		return;
	Object* object = GGame::g_game->MyInterface()->GetCollide().GetObjectA();
	if (object)
	{
		bool32_t isTown = object->IsTownCentre() || object->IsTotemStatue();
		if (isTown)
		{
			*text = HELP_TEXT_TOOLTIP_BELIEF_LEFT;
			*event = HELP_EVENT_TYPE_0;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			*text = HELP_TEXT_TOOLTIP_POPULATION;
			*event = HELP_EVENT_TYPE_0;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
		else if (!object->IsInHandInteract())
		{
			*action = BINDABLE_ACTION_ACTION;
			*event = HELP_EVENT_TYPE_0;
			uint32_t tip = object->GetOverwriteInteractableToolTip();
			if (!tip)
				*text = HELP_TEXT_TOOLTIP_19;
			else
				*text = tip;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
	}
	CalculateMoveToolTip(action, text, align, event);
}

struct HandToolTip
{
	void (*Calculate)(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align, HELP_EVENT_TYPE* event);
	BINDABLE_ACTIONS Action;
	unsigned long    Text;
	KEYALIGN         Align;
	const char*      Name;
	HELP_EVENT_TYPE  Event;
};

static HandToolTip HandToolTips[] = {
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "HAND_STATE_NONE", HELP_EVENT_TYPE_0}, //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Pointer Normal", HELP_EVENT_TYPE_0},  //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Pointer Select", HELP_EVENT_TYPE_0},  //
	{GInterface::CalculateMoveToolTip, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Normal",
     HELP_EVENT_TYPE_0},                                                                                         //
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_19, KEYALIGN_ANCHOR_LEFT, "Can Select", HELP_EVENT_TYPE_0}, //
	{GInterface::CalculateMagicCast, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Has Magic",
     HELP_EVENT_TYPE_0},                                                                                        //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Has Magic Control", HELP_EVENT_TYPE_0}, //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Getting Info", HELP_EVENT_TYPE_0},      //
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_21, KEYALIGN_ANCHOR_LEFT, "Can Apply", HELP_EVENT_TYPE_0}, //
	{GInterface::CalculatePickUpOrCatch, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Can Pick up",
     HELP_EVENT_TYPE_0},                                                                                      //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Applying", HELP_EVENT_TYPE_0},        //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Dropping Object", HELP_EVENT_TYPE_0}, //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Over game panel", HELP_EVENT_TYPE_0}, //
	{GInterface::CalculateCanSelectLock, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Can Select Lock",
     HELP_EVENT_TYPE_0}, //
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_19, (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN),
     "Select Lock", HELP_EVENT_TYPE_0},                                                                              //
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_19, KEYALIGN_ANCHOR_LEFT, "Can Apply Lock", HELP_EVENT_TYPE_0}, //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_TOOLTIP_19, (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN),
     "Apply Lock", HELP_EVENT_TYPE_0}, //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_TOOLTIP_15,
     (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT), "Using Gesture",
     HELP_EVENT_TYPE_0}, //
	{GInterface::CalculateOverObject, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Over Object",
     HELP_EVENT_TYPE_0}, //
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_19,
     (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT),
     "Creature Interaction", HELP_EVENT_TYPE_0}, //
	{GInterface::CalculateMoveToolTip, BINDABLE_ACTION_NONE, HELP_TEXT_NONE,
     (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT), "Grip Landscape",
     HELP_EVENT_TYPE_0}, //
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_05,
     (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT),
     "Rotate Landscape", HELP_EVENT_TYPE_0}, //
	{NULL, BINDABLE_ACTION_ZOOM_ON, HELP_TEXT_TOOLTIP_136, (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN),
     "Zoom Landscape", HELP_EVENT_TYPE_0},                                                             //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "In Throw", HELP_EVENT_TYPE_0}, //
	{GInterface::CalculateObjectInHand, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Object In Hand",
     HELP_EVENT_TYPE_0},                                                                                    //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Off", HELP_EVENT_TYPE_0},           //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Wait for Give", HELP_EVENT_TYPE_0}, //
	{GInterface::CalculateDuringFight, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Fight",
     HELP_EVENT_TYPE_0}, //
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_18, (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN),
     "Over Bubble", HELP_EVENT_TYPE_0}, //
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_18, (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN),
     "Bubble Grip", HELP_EVENT_TYPE_0}, //
	{GInterface::CalculateInCitadel, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Inside Citadel",
     HELP_EVENT_TYPE_0},                                                                                       //
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Leash Interact", HELP_EVENT_TYPE_0}, //
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Over leash", HELP_EVENT_TYPE_0},     //
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_NONE, KEYALIGN_ANCHOR_LEFT, "Unknown", HELP_EVENT_TYPE_0},          //
};

void GInterface::CalculateToolTip(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                  HELP_EVENT_TYPE* event)
{
	HAND_STATE state = GGame::g_game->MyInterface()->GetHandState();
	if (HandToolTips[state].Calculate)
		HandToolTips[state].Calculate(action, text, align, event);
	else
	{
		*action = HandToolTips[state].Action;
		*text = HandToolTips[state].Text;
		*align = HandToolTips[state].Align;
		*event = HandToolTips[state].Event;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
	}
}

ActionToHandState HandStates[INTERFACE_ACTION_STATE_LAST] = {
	{&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false, "NORMAL"},                                    //
	{0, HAND_STATE_OVER_GAME_PANEL, true, "PROCESS GUI"},                                                         //
	{&GInterface::CalculateHandLandscapeState, HAND_STATE_NONE, false, "LANDSCAPE LOCK"},                         //
	{0, HAND_STATE_OVER_OBJECT, true, "WAIT LOCKED SELECT"},                                                      //
	{&GInterface::CalculateLockedSelectState, HAND_STATE_NONE, false, "IN LOCKED SELECT"},                        //
	{0, HAND_STATE_OVER_OBJECT, true, "WAITING FOR LOCK OFF"},                                                    //
	{0, HAND_STATE_OVER_OBJECT, true, "WAITING FOR LOCK OFF COMPLETION"},                                         //
	{0, HAND_STATE_OVER_OBJECT, true, "WAIT FOR PLACE IN HAND"},                                                  //
	{&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false, "RECSYSTEM FOR HAND OBJECT APPLY TO POS"},    //
	{&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false, "RECSYSTEM FOR HAND OBJECT APPLY TO OBJECT"}, //
	{&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false, "HAND OBJECT LOCKED APPLY TO POS"},           //
	{&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false, "HAND OBJECT LOCKED APPLY TO OBJECT"},        //
	{0, HAND_STATE_IN_THROW, false, "IN THROW"},                                                                  //
	{&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false, "WAIT FOR PLUCK"},                            //
	{&GInterface::CalculateHandStateIntOff, HAND_STATE_NONE, false, "OFF"},                                       //
	{0, HAND_STATE_WAIT_FOR_GIVE, true, "WAIT FOR GIVE"},                                                         //
	{0, HAND_STATE_FIGHT, false, "CREATURE FIGHT"},                                                               //
	{0, HAND_STATE_BUBBLE_GRIP, true, "BUBBLE GRIP"},                                                             //
	{&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false, "WAIT FOR APPLY RELEASE NO ACTION"},          //
	{&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false, "WAIT FOR START LOCKED SELECT"},              //
	{&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false, "WAIT FOR DELAY ON LEASH APPLY"},             //
	{0, HAND_STATE_LEASH_INTERACT, true, "LEASH INTERACT"},                                                       //
	{&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false, "FIGHT_APPLY"},                               //
	{&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false, "FIGHT_SELECT"},                              //
};

void GInterface::CalculateHandState()
{
	if (!IsActive())
	{
		HandState.SetState(HAND_STATE_OFF);
		return;
	}
	if (GGame::g_game->IsInCitadel())
	{
		HandState.SetState(HAND_STATE_INSIDE_CITADEL);
		return;
	}
	if (HandStates[GetActionState()].Calculate)
	{
		HAND_STATE state = (this->*HandStates[GetActionState()].Calculate)();
#ifdef VERSION_BW1W130
		if (LHSystem::GloveActive && GGame::g_game->LandNumber == GAME_LAND_NUMBER_PLAYGROUND &&
		    !bP5ClickLevel[P5_THUMB] && !bP5ClickLevel[P5_INDEX] && bP5ClickLevel[P5_MIDDLE] &&
		    bP5ClickLevel[P5_RING] && bP5ClickLevel[P5_PINKY])
			state = HAND_STATE_ZOOM_LANDSCAPE;
#endif
		if (state)
			HandState.SetState(state);
		else
			HandState.SetState(CalculateHandStateNormal());
	}
	else
	{
		HandState.SetState(HandStates[GetActionState()].State);
		if (HandStates[GetActionState()].NoCross)
			CameraModeNew3::SetNoCross(INTERFACE_NO_CROSS_TIME);
	}
}

HAND_STATE GInterface::CalculateHandStateNormal()
{
	Object* object = Collide.GetObjectA();
	if (status->ObjectHeldInHand())
	{
		Object* held = status->GetFirstObjectInCurrentHand();
		if (held)
			return held->IsSpellSeed() ? HAND_STATE_HAS_MAGIC : HAND_STATE_OBJECT_IN_HAND;
		return HAND_STATE_NORMAL;
	}
	else if (Collide.LeashHit)
	{
		CameraModeNew3::SetNoCross(INTERFACE_NO_CROSS_TIME);
		return HAND_STATE_OVER_LEASH;
	}
	else if (object)
	{
		if (!object->IsInteractable())
			return HAND_STATE_NORMAL;
		if (IsInInfluence() || !object->InterfaceMustBeInInfluenceForInteraction())
		{
			CameraModeNew3::SetNoCross(INTERFACE_NO_CROSS_TIME);
			if (object->ValidForLockedSelectProcess(GetStatus()) == true)
			{
				if (flags.IsLocked() && flags.IsSelect())
					return HAND_STATE_NORMAL;
				return HAND_STATE_CAN_SELECT_LOCK;
			}
			if (object->ValidForLockedApplyProcess(GetStatus()) == true)
			{
				if (flags.IsLocked() && flags.IsApply())
					return HAND_STATE_APPLY_LOCK;
				return HAND_STATE_CAN_APPLY_LOCK;
			}
			if (object->ValidForPlaceInHand(GetStatus()) == true && !object->IsCannotBePickedUp())
				return HAND_STATE_CAN_PICK_UP;
		}
	}
	else if (Collide.bubble)
	{
		CameraModeNew3::SetNoCross(INTERFACE_NO_CROSS_TIME);
		return HAND_STATE_OVER_BUBBLE;
	}
	if (object && object->IsInteractable())
		return HAND_STATE_OVER_OBJECT;
	return HAND_STATE_NORMAL;
}

HAND_STATE GInterface::CalculateHandLandscapeState()
{
	if (flags.LandscapeLocked && flags.IsSelect())
	{
		if (flags.Zoom && (CameraHelp::EnabledFeatures & CAMERA_FEATURE_ZOOM))
			return HAND_STATE_ZOOM_LANDSCAPE;
		return HAND_STATE_GRIP_LANDSCAPE;
	}
	return HAND_STATE_NONE;
}

HAND_STATE GInterface::CalculateLockedSelectState()
{
	Object* object = Collide.GetObjectA();
	if (!object)
		return HAND_STATE_NORMAL;
	if (object->info->type == OBJECT_TYPE_CREATURE)
		return object->CastCreature()->FightStarted ? HAND_STATE_SELECT_LOCK : HAND_STATE_CREATURE_INTERACTION;
	return HAND_STATE_SELECT_LOCK;
}

HAND_STATE GInterface::CalculateHandStateIntOff()
{
	if (InGameEditor())
		return CalculateHandStateNormal();
	return HAND_STATE_OFF;
}
