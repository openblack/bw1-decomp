#include "GameTimeConstants.h"
#include "Interface.h"

#include "ColourConstants.h" /* For White */
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "ZeroPointConstants.h" /* For ZeroPoint */
#include "GestureConstants.h"   /* For GS_HALF_SECTOR_ANGLE */
#include "HalfLifeConstants.h"  /* For OneOverLogHalf */

#include <math.h> /* For fabs */

#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For angle_correct */
#include <Lionhead/LH3DLib/development/LH3DSprite.h> /* For struct LH3DSprite */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For LH3DTech::g_game_time_inc */
#include <Lionhead/LH3DLib/development/Leash.h>      /* For class Leash */
#include <Lionhead/LH3DLib/development/LH3DCameraChecker.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHPlayer.h>

#include "alexmfc.h"
#include "Camera.h"     /* For class GCamera */
#include "CameraMode.h" /* For class CameraMode */
#include "Citadel.h"    /* For class Citadel */
#include "ControlMap.h"
#include "ControlHand.h"
#include "Creature.h" /* For class Creature */ /* For class CHand */
#include "Game.h"                              /* For class GGame */
#include "GameOSFile.h"
#include "GestureSystemData.h"                                           /* For class GestureSystemData */
#include "GestureSystemDataList.h" /* For class GestureSystemDataList */ /* For class GameOSFile */
#include "GestureSystem.h"                                               /* For class GestureSystem */
#include "GJUtils.h"                                                     /* For GlobalTextures2 */
#include "HelpProfile.h"                                                 /* For class HelpProfile */
#include "HelpSystem.h"                                                  /* For class HelpSystem */
#include "InterfaceStatus.h"                                             /* For class GInterfaceStatus */
#include "LeashStatus.h"
#include <Lionhead/LH3DLib/development/LiquidParticle.h> /* For struct LiquidParticleGroup */
#include "MagicInfo.h"                                   /* For class GMagicInfo */
#include "Player.h"                                      /* For class GPlayer */
#include "Packet.h"
#include "PSysGesture.h"
#include "PSysHandFX.h"
#include "PlayerComputer.h"
#include "Script.h"        /* For class GComputerPlayer */
#include "PSysModifiers.h" /* For the rule base classes */
#include "PSysRules.h"     /* For UR_GesturingRecognised */
#include "SpellSeed.h"     /* For class SpellSeed */
#include "SpellSeedInfo.h" /* For class GSpellSeedInfo */
#include "SpellSystemInfo.h"
#include "Utils.h"
#include "Villager.h"
#include "WorshipSite.h" /* For class WorshipSite */ /* For class Villager */
#include "WorshipSpellIcon.h"                        /* For class WorshipSpellIcon */

// BW1W120 0054a770 BW1M119 0107d6c0
void SetTurnOffMouseMove(bool turn_off);

inline void GInterfaceCollide::ClearPos()
{
	pos.SetToZero();
	PosDistance = FLT_MAX;
}

inline void GInterfaceCollide::ClearBubble()
{
	bubble = NULL;
	BubbleDistance = FLT_MAX;
}

void __stdcall sparklecbstub(LiquidParticleGroup* group, unsigned long data)
{
	if (GGame::g_game->MyInterface()->ActionState == INTERFACE_ACTION_STATE_FIGHTING)
	{
		return;
	}
	GInterface* iface = (GInterface*)data;
	if (iface == GGame::g_game->MyInterface())
	{
		return;
	}
	if (iface != NULL)
	{
		GPlayer* player = iface->GetPlayer();
		if (player->type == PLAYER_TYPE_COMPUTER && !player->ComputerPlayer->Active)
		{
			return;
		}
		if (player->type == PLAYER_TYPE_HUMAN && iface->player == NULL)
		{
			return;
		}
	}
	static float angle;
	angle += LH3DTech::g_game_time_inc * INTERFACE_SPARKLE_ROTATION_SPEED;
	angle = angle_correct(angle);
	static LH3DSprite* sprite;
	if (sprite == NULL)
	{
		sprite = LH3DSprite::Create(1, true);
	}
	sprite->SetRotation(angle);
	sprite->FramesPerRow = INTERFACE_SPARKLE_FRAMES_PER_ROW;
	sprite->SetOffset((uint8_t)iface->status->GetPlayer()->GetPlayerNumber());
	sprite->SetMaterial(GlobalTextures2::GetPlayerSymbolMaterialMultiplicative());
	sprite->pos = group->Position;
	sprite->colour = LH3DColor(INTERFACE_SPARKLE_COLOUR);
	sprite->SetSize(INTERFACE_SPARKLE_SIZE);
	sprite->Draw();
}

GInterface::GInterface() : PowerUpVisualActive(false), PowerUpVisualTime(0.0f)
{
	status = NEW(100) GInterfaceStatus;
	SetToZero();
}

GPlayer* GInterface::GetPlayer()
{
	return status->GetPlayer();
}

const char* GInterface::GetText()
{
	return "Interface";
}

bool32_t GInterface::IsActive() const
{
	return !Limits.Inactive;
}

uint32_t GInterface::GetSaveType()
{
	return GAME_THING_TYPE_GPLAYER_INTERFACE;
}

char* GInterface::GetDebugText()
{
	return "Interface:";
}

GInterface::~GInterface() {}

void GInterface::SetupStatics()
{
	IMouse = NULL;
	IMouseProject = NULL;
	ICompoundEffect = NULL;
	InitImmersionData();
}

void GInterface::ReleaseStatics()
{
	ReleaseImmersionData();
}

void GInterface::DoGestureVisual(bool start_immersion)
{
	if (start_immersion)
	{
		UR_GesturingRecognised::CopyRecSystemDataToPSys();
		StartImmersion(IMMERSION_EFFECT_TYPE_GESTURE_SUCCESS, IMM_EFFECT_DONT_CHANGE);
	}
	GGame::g_game->gesture_system->Reset();
	static float delay = INTERFACE_GESTURE_RECOGNISE_DELAY;
	GestureRecogniseDelay = delay;
}

void GInterface::ToBeDeleted(int delete_now)
{
	UnInitLeash();
	if (hand.Get() != NULL)
	{
		delete hand.Get();
		hand = NULL;
	}
	UnInit();
	GameThingWithPos::ToBeDeleted(delete_now);
}

void GInterface::SetToZero()
{
	flags.Flags = 0;
	flags.ClickFlags = 0;
	status->SetToZero(this);
	SetHandState(HAND_STATE_NORMAL);
	HandRenderCollide.Clear();
	ClearInterfaceCollide();
	HandRenderCollide.Clear();
	flags.ClearDoubleClicked();
	Limits.Clear();
	memset(OtherCreatureSelected, 0, sizeof(OtherCreatureSelected));
	LastRClickedObject.Clear();
	LastRClickedPos.SetWholeX(0);
	LastRClickedPos.SetWholeZ(0);
	LastRClickedPos.SetAltitude(0.0f);
	LastCollideObject = NULL;
	MessageBuffers.Count = 0;
	Collide.ClearPos();
	Collide.ClearObject();
	Collide.ClearBubble();
	Collide.ClearLeash();
	ActionState = INTERFACE_ACTION_STATE_NORMAL;
	InterfaceActionForceToNormal();
	field_0x4c = 0;
	SpellSelectionActive = false;
	SpellSelectionStep = 0;
	SpellSelectionGesture = GESTURE_TYPE_NONE;
	LeashSelectionActive = false;
	SelectingLeashType = false;
	GestureRecogniseDelay = 0.0f;
	LocalLeash = CreatureInteractLeash = ObjectInteractLeash = NULL;
	liquid_particle_group = NULL;
	player = NULL;
	ResetImmersion();
}

void GInterface::Init(uint8_t player_number)
{
	SetToZero();
	status->Init(player_number, this);
	SetupHand();
	InitLeash();
	if (liquid_particle_group == NULL)
	{
		liquid_particle_group = NEW(196) LiquidParticleGroup;
		liquid_particle_group->SparkleData = (unsigned long)this;
		liquid_particle_group->SparkleCallback = sparklecbstub;
	}
}

void GInterface::UnInit()
{
	if (status != NULL)
	{
		status->UnInit();
		status->ToBeDeleted(false);
		status = NULL;
	}
	if (liquid_particle_group != NULL)
	{
		delete liquid_particle_group;
		liquid_particle_group = NULL;
	}
}

void GInterface::InitLeash()
{
	LocalLeash = NEW(225) Leash;
	CreatureInteractLeash = NEW(227) Leash;
	ObjectInteractLeash = NEW(229) Leash;
}

void GInterface::UnInitLeash()
{
	if (LocalLeash != NULL)
	{
		delete LocalLeash;
		LocalLeash = NULL;
	}
	if (CreatureInteractLeash != NULL)
	{
		delete CreatureInteractLeash;
		CreatureInteractLeash = NULL;
	}
	if (ObjectInteractLeash != NULL)
	{
		delete ObjectInteractLeash;
		ObjectInteractLeash = NULL;
	}
}

void GInterface::Cheat() {}

void GInterface::SetupHand()
{
	if (hand.Get() != NULL)
	{
		delete hand.Get();
		hand = NULL;
	}
	if (GGame::g_game->MyInterface() == this)
	{
		CHand* newHand = NEW(273) CHand(LHPoint(INTERFACE_HAND_SIZE, INTERFACE_HAND_SIZE, INTERFACE_HAND_SIZE),
		                                GGame::g_game->MyInterfaceStatus());
		if (newHand != NULL)
		{
			hand = newHand;
			hand.Get()->LoadBinary(INTERFACE_HAND_PATH, false);
			hand.Get()->SetActive();
			hand.Get()->UpdateLeftRightFromPlayer(player);
		}
	}
}

void GInterface::PreDrawProcess()
{
	UpdateHandRenderCollide();
	Object* object = status->GetFirstObjectInCurrentHand();
	if (object != NULL && object->IsVillager(NULL) && ((Villager*)object)->IsDisciple())
	{
	}
	else
	{
		object = Collide.GetObjectA();
		if (object == NULL || !object->IsVillager(NULL) || !((Villager*)object)->IsDisciple())
		{
			goto done;
		}
	}
	((Villager*)object)->ShowDiscipleIcon((VILLAGER_DISCIPLE)((Villager*)object)->DiscipleType);
done:
	if (!flags.IsLocked())
	{
		ClearInterfaceCollide();
	}
	SendScreenCursorCollision(&LocalScreenCursorXY);
}

void GInterface::PostDrawProcess()
{
	UpdateAllLeashes();
	UpdateInterfaceCollide();
	UpdateCollideImmersion();
}

void GInterface::AddToRSystem(LHCoord* coord)
{
	if (GGame::g_game->GameFlags & GAME_FLAG_PAUSED)
	{
		return;
	}
	if (GestureRecogniseDelay > 0.0f)
	{
		return;
	}
	LHPoint point;
	if (GGame::g_game->landscape.GetLHPointFromScreenCoord(coord, &point, NULL) &&
	    (fabs(point.x) > GESTURE_POSITION_EPSILON || fabs(point.y) > GESTURE_POSITION_EPSILON ||
	     fabs(point.z) > GESTURE_POSITION_EPSILON))
	{
		GGame::g_game->gesture_system->AddPoint(&point, coord);
	}
	else if (GGame::g_game->gesture_system->PointCount != 0)
	{
		GGame::g_game->gesture_system->RepeatPoint(coord);
	}
}

bool32_t GInterface::LoadFiles()
{
	return true;
}

void GInterface::ValidateAllInterfaceStatus() const
{
	for (GPlayer* p = GGame::g_game->GetNextPlayer(NULL); p != NULL; p = GGame::g_game->GetNextPlayer(p))
	{
		for (uint32_t i = 0; i < MAX_PLAYER_INTERFACES; i++)
		{
			if (p->GetRealInterface(i) != NULL)
			{
				p->GetRealInterface(i)->status->Process();
			}
		}
	}
}

void GInterface::Process()
{
	InterfaceActionUpdateAllInterfaceStatus();
	UpdateLocalLeashesFromInterfaceStatus();
	ProcessMessageBuffer();
	HandRenderCollide.Validate();
	SetTurnOffMouseMove(IsPlayBack(0) != false);
}

int GInterface::Get3DSoundPos(LHPoint* pos)
{
	GestureSystem* gestures = GGame::g_game->gesture_system;
	if (gestures->GetPointCount() != 0)
	{
		LHPoint* point = gestures->GetWorldPoint(gestures->PointCount - 1);
		if (point != NULL)
		{
			*pos = *point;
		}
	}
	return true;
}

void GInterface::UpdateHelpProfile()
{
	if (ScreenCursorChangeXY.x != 0 || ScreenCursorChangeXY.y != 0)
	{
		GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_1);
	}
}

void GInterface::AddLocalScreenCursorXY(LHCoord* coord)
{
	LocalScreenCursorXY = *coord;
}

Object* GInterface::GetInteractObject()
{
	Object* object = Collide.GetObjectA();
	if (object != NULL && (object->Flags & GAME_THING_WITH_POS_FLAG_INTERACTING) && object->ValidAsInterfaceTarget())
	{
		return Collide.GetObjectA();
	}
	return NULL;
}

Object* GInterface::RemoveFromCurrentHand()
{
	Object* object = status->RemoveFromCurrentHand();
	if (object != NULL && GGame::g_game->MyInterface() == this && !status->ObjectHeldInHand())
	{
		GGame::g_game->MyInterface()->GetRenderHand()->ThrowObject();
	}
	return object;
}

void GInterface::ProcessFrameUpdates()
{
	ProcessMessageBuffer();
}

void GInterface::SetActive(bool32_t active)
{
	if (GGame::g_game->help_system != NULL)
	{
		GGame::g_game->help_system->SkipNextClick = flags.IsSelect();
	}
	Limits.Inactive = !active;
	flags.ClearDoubleClicked();
	InterfaceActionForceToNormal();
	ResetActionState();
	ResetImmersion();
}

bool32_t GInterface::InGameEditor() const
{
	return false;
}

void GInterface::StartPowerUpSystem()
{
	InitPowerUpSystem();
	flags.ContinuousRecognition = 1;
	StartUsingRSystem();
	SpellSeed* seed = status->GetSpellSeedInMagicHand();
	if (seed != NULL)
	{
		Gesture = seed->GetSpellSeedInfo()->GetMagicInfoFromPULevel(seed->PowerUp)->GestureType;
	}
}

bool32_t GInterface::InitPowerUpSystem()
{
	PowerUpVisualActive = false;
	PowerUpVisualTime = 0.0f;
	SpellSeed* seed = status->GetSpellSeedInMagicHand();
	if (seed == NULL)
	{
		return false;
	}
	GSpellSeedInfo* info = seed->GetSpellSeedInfo();
	bool32_t        result = false;
	Gesture = GESTURE_TYPE_NONE;
	GPlayer* myPlayer = GetPlayer();
	for (int i = POWER_UP_TYPE_ONE; i < POWER_UP_TYPE_LAST; i++)
	{
		PowerUpGestures[i] = GESTURE_TYPE_NONE;
		if (info->MagicTypes[i + 1] != MAGIC_TYPE_NONE)
		{
			GESTURE_TYPE gesture = info->PowerUpGestures[i];
			if (myPlayer->IsMagicTypeEnabled(info->MagicTypes[i + 1]) && seed->Icon.Get() != NULL &&
			    seed->Icon.Get()->ValidForRequestSpellPowerUp(GetStatus(), (POWER_UP_TYPE)i))
			{
				PowerUpGestures[i] = gesture;
				result = true;
			}
		}
	}
	return result;
}

bool32_t GInterface::IsPowerUpSystem()
{
	SpellSeed* seed = GetSpellSeedInHand();
	return seed != NULL && seed->DrawnInHand && seed->CastMagicType == MAGIC_TYPE_NONE && seed->Icon.Get() != NULL;
}

bool32_t GInterface::StartLeashSelectionSystem()
{
	LeashSelectionTime = 0.0f;
	LeashSelectionActive = true;
	SpellSelectionActive = false;
	return true;
}

bool32_t GInterface::IsLeashSelectionSystem()
{
	if (GGame::g_game->MyPlayer()->GetCreature() == NULL ||
	    (!SelectingLeashType && GGame::g_game->MyPlayer()->GetCreature()->GetInterfaceStatusLeashOn() != GetStatus()))
	{
		LeashSelectionActive = false;
	}
	return LeashSelectionActive;
}

bool32_t GInterface::StartSpellSelectionSystem(GESTURE_TYPE gesture)
{
	if (InitSpellSelectionSystem(gesture))
	{
		flags.ContinuousRecognition = 1;
		return true;
	}
	return false;
}

bool32_t GInterface::InitSpellSelectionSystem(GESTURE_TYPE gesture)
{
	bool32_t found = false;
	for (int expected = 0; expected < GESTURE_TYPE_LAST; expected++)
	{
		SpellSelectionExpected[expected] = false;
	}
	for (int type = 0; type < SPELL_SEED_TYPE_LAST; type++)
	{
		SpellSelectionCandidates[type] = false;
		SpellSelectionGestures[type][0] = GESTURE_TYPE_NONE;
		SpellSelectionGestures[type][1] = GESTURE_TYPE_NONE;
		SpellSelectionGestures[type][2] = GESTURE_TYPE_NONE;
	}
	Citadel* citadel = GGame::g_game->MyPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		for (int i = 0; i < MAX_WORSHIP_SITES; i++)
		{
			WorshipSite* site = citadel->WorshipSites[i];
			if (site != NULL)
			{
				for (WorshipSpellIcon* icon = site->IconList.head; icon != NULL; icon = icon->next)
				{
					const GSpellSeedInfo* info = icon->seed_info.Get();
					SPELL_SEED_TYPE       seedType = icon->GetSpellSeedType();
					if (info->Gesture != GESTURE_TYPE_NONE && info->Gesture == gesture &&
					    icon->ValidForRequestSpell(status, POWER_UP_TYPE_NONE, true))
					{
						SpellSelectionGestures[seedType][0] = info->Gesture;
						SpellSelectionGestures[seedType][1] = info->SecondGesture;
						SpellSelectionGestures[seedType][2] = info->ThirdGesture;
						SpellSelectionCandidates[seedType] = true;
						found = true;
						SpellSelectionExpected[info->SecondGesture] = true;
					}
				}
			}
		}
	}
	SpellSelectionStep = 1;
	SpellSelectionActive = found == true;
	SpellSelectionTime = 0.0f;
	SpellSelectionGesture = gesture;
	Gesture = GESTURE_TYPE_NONE;
	if (SpellSelectionActive)
	{
		LeashSelectionActive = false;
	}
	return found;
}

bool32_t GInterface::IsSpellSelectionSystem()
{
	bool active = SpellSelectionActive && status->IsHandReadyForObject();
	SpellSelectionActive = active;
	return active;
}

bool32_t GInterface::IsContRecSystem()
{
	if (GetSpellSeedInHand() != NULL && flags.ContinuousRecognition == 1)
	{
		return true;
	}
	return false;
}

bool32_t GInterface::IsGestureMatched(GESTURE_TYPE gesture)
{
	GGame::g_game->gesture_system_data->CalculateContent(GGame::g_game->gesture_system);
	return GGame::g_game->gesture_system_data_list->MatchGestureForResult(
			   gesture, GGame::g_game->gesture_system_data, GGame::g_game->gesture_system_result) != false;
}

GESTURE_TYPE GInterface::GetPowerUpResult()
{
	if (IsPowerUpSystem())
	{
		return Gesture;
	}
	return GESTURE_TYPE_NONE;
}

bool32_t GInterface::CanPlayerGestureWhenCameraMoving()
{
	CameraMode* mode = GGame::g_game->GetCamera()->GetCurrentMode();
	if (mode != NULL && mode->CanPlayerGestureWhenCameraMoving())
	{
		return true;
	}
	return false;
}

void GInterface::ProcessPowerUpSystem()
{
	if (GGame::g_game->ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL ||
	    (status->Flags & GAME_THING_WITH_POS_FLAG_LOCKED_SELECT) || !IsActive() || status->ObjectInteract != NULL ||
	    SetupBox::Showing)
	{
		GGame::g_game->gesture_system->Reset();
		return;
	}
	Object* handObject = status->GetFirstObjectInCurrentHand();
	Object* collideObject = Collide.GetObjectA();
	if (handObject != NULL && collideObject != NULL)
	{
		SpellSeed*     handSeed = handObject->IsSpellSeed();
		MagicFireBall* fireBall = collideObject->IsMagicFireBall();
		if (handSeed != NULL && GSpellSeedInfo::GetTypeFromInfo(handSeed->GetSpellSeedInfo()) == SPELL_SEED_TYPE_FIRE &&
		    fireBall)
		{
			InterfaceActionHandObjectApplyToObject();
		}
	}
	if (GGame::g_game->GetCamera()->IsMoving() &&
	    (LH3DCameraChecker::g_first == NULL || !LH3DCameraChecker::g_activated) && !CanPlayerGestureWhenCameraMoving())
	{
		GGame::g_game->gesture_system->Reset();
	}
	if (!GGame::g_game->InGameTurn && GestureRecogniseDelay > 0.0f)
	{
		GestureRecogniseDelay -= LH3DTech::GetGameTimeInc() * INTERFACE_SECONDS_PER_MILLISECOND;
	}
	GestureSystemPacketData* packet = &GesturePacketData;
	LookingForArray          lookingFor;
	if (PowerUpVisualActive)
	{
		if (!GGame::g_game->InGameTurn)
		{
			PowerUpVisualTime += LH3DTech::GetGameTimeInc() * INTERFACE_SECONDS_PER_MILLISECOND;
		}
		if (PowerUpVisualTime > INTERFACE_POWER_UP_VISUAL_DURATION)
		{
			PowerUpVisualActive = false;
		}
	}
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	if (flags.IsApply())
	{
		SpellSeed* seed = GetSpellSeedInHand();
		if (seed != NULL)
		{
			GESTURE_TYPE castGesture = seed->GetCastGesture();
			if (castGesture != GESTURE_TYPE_NONE && !PowerUpVisualActive)
			{
				lookingFor.Gestures[castGesture].Order = GESTURE_DISPLAY_ORDER_CAST_SPELL;
				if (IsGestureMatched(castGesture))
				{
					GGame::g_game->gesture_system_data_list->CalculateGesturePacket(
						GGame::g_game->gesture_system, GGame::g_game->gesture_system_data,
						GGame::g_game->gesture_system_result, packet);
					PowerUpVisualPos = packet->Position;
					PowerUpVisualScale = packet->Size;
					PowerUpVisualLevel = castGesture;
					packet->Gesture = castGesture;
					PowerUpVisualActive = true;
					PowerUpVisualTime = 0.0f;
					DoGestureVisual(true);
				}
			}
		}
	}
	bool creatureFighting;
	if (creature != NULL && creature->IsFighting())
	{
		creatureFighting = true;
	}
	else
	{
		creatureFighting = false;
	}
	if (creatureFighting && ActionState == INTERFACE_ACTION_STATE_FIGHTING)
	{
		if (!GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE))
		{
			LeashSelectionActive = false;
			SpellSelectionActive = false;
			if (DoCreatureFightSelectionSystem(lookingFor))
			{
				return;
			}
		}
		else
		{
			GGame::g_game->gesture_system->Reset();
			return;
		}
	}
	else if (IsPowerUpSystem())
	{
		LeashSelectionActive = false;
		SpellSelectionActive = false;
		if (DoPowerUpSystem(lookingFor))
		{
			return;
		}
	}
	else if (IsSpellSelectionSystem())
	{
		LeashSelectionActive = false;
		if (DoSpellSelectionSystem(lookingFor))
		{
			return;
		}
	}
	else if (IsLeashSelectionSystem())
	{
		if (DoLeashSelectionSystem(lookingFor))
		{
			return;
		}
	}
	if (!IsPowerUpSystem())
	{
		if (status->ObjectHeldInHand())
		{
			Object* object = status->GetFirstObjectInCurrentHand();
			if (InInfluence && object != NULL && object->ValidToShakeFromHand() == true)
			{
				lookingFor.Gestures[GESTURE_TYPE_SCRIBBLE].Order = GESTURE_DISPLAY_ORDER_NONE;
				if (IsGestureMatched(GESTURE_TYPE_SCRIBBLE))
				{
					((PHandFX*)hand.Get()->HandFx)->DoRemoveFromHandVisual();
					DoGestureVisual(false);
					InterfaceActionSetEmptyHandPacket();
					return;
				}
			}
		}
		else if (status->LeashStatus->IsActivated() && status->LeashStatus->GetObjectAttachedTo() == NULL)
		{
			lookingFor.Gestures[GESTURE_TYPE_SCRIBBLE].Order = GESTURE_DISPLAY_ORDER_NONE;
			if (IsGestureMatched(GESTURE_TYPE_SCRIBBLE))
			{
				((PHandFX*)hand.Get()->HandFx)->DoRemoveFromHandVisual();
				DoGestureVisual(false);
				GGame::g_game->SetPacket(PACKET_TYPE_TOGGLE_LEASH);
				return;
			}
		}
		else if (GetPlayer()->GetHasSpellCharging(status))
		{
			lookingFor.Gestures[GESTURE_TYPE_SCRIBBLE].Order = GESTURE_DISPLAY_ORDER_NONE;
			if (IsGestureMatched(GESTURE_TYPE_SCRIBBLE))
			{
				((PHandFX*)hand.Get()->HandFx)->DoRemoveFromHandVisual();
				DoGestureVisual(false);
				GGame::g_game->SetPacket(PACKET_TYPE_CANCEL_SPELL_CHARGING);
				return;
			}
		}
	}
	GESTURE_TYPE firstGesture = GSpellSystemInfo::GetInfo()->FirstSpellSelectionGesture;
	GESTURE_TYPE secondGesture = GSpellSystemInfo::GetInfo()->SecondSpellSelectionGesture;
	if (!creatureFighting && status->IsHandReadyForObject())
	{
		GESTURE_TYPE matched = GESTURE_TYPE_NONE;
		if (GetPlayer()->ValidForRequestSpell(GetStatus(), firstGesture) == true &&
		    (!SpellSelectionActive || SpellSelectionGesture != firstGesture))
		{
			lookingFor.Gestures[firstGesture].Order = GESTURE_DISPLAY_ORDER_FIRST_SPELL_SELECTION;
			if (IsGestureMatched(firstGesture))
			{
				matched = firstGesture;
			}
		}
		if (matched == GESTURE_TYPE_NONE && GetPlayer()->ValidForRequestSpell(GetStatus(), secondGesture) == true &&
		    (!SpellSelectionActive || SpellSelectionGesture != secondGesture))
		{
			lookingFor.Gestures[secondGesture].Order = GESTURE_DISPLAY_ORDER_SECOND_SPELL_SELECTION;
			if (IsGestureMatched(secondGesture))
			{
				matched = secondGesture;
			}
		}
		if (matched != GESTURE_TYPE_NONE)
		{
			if (StartSpellSelectionSystem(matched))
			{
				DoGestureVisual(true);
				GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_15);
				packet->Gesture = GESTURE_TYPE_NONE;
			}
			return;
		}
	}
	GESTURE_TYPE repeatGesture = GSpellSystemInfo::GetInfo()->RepeatSpellGesture;
	if (!creatureFighting && repeatGesture != GESTURE_TYPE_NONE && !IsSpellSelectionSystem() &&
	    status->IsHandReadyForObject() && GetPlayer()->ValidForRequestSpellPrevious(GetStatus()))
	{
		LookingFor* repeat = &lookingFor.Gestures[repeatGesture];
		repeat->Order = GESTURE_DISPLAY_ORDER_REPEAT_SPELL;
		repeat->SpellSeedType = status->GetLastSpellGained();
		if (IsGestureMatched(repeatGesture))
		{
			DoGestureVisual(true);
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_14);
			packet->Gesture = GESTURE_TYPE_NONE;
			GGame::g_game->SetPacket(PACKET_TYPE_REQUEST_SPELL_PREVIOUS, 0L, 0L);
			return;
		}
	}
	if (creature != NULL && !creatureFighting && !IsLeashSelectionSystem() && !IsSpellSelectionSystem() &&
	    ((creature->GetInterfaceStatusLeashOn() == GetStatus() && creature->GetNumLeashesKnowsAbout() > 1) ||
	     (creature->GetInterfaceStatusLeashOn() == NULL && creature->GetNumLeashesKnowsAbout() >= 1)))
	{
		GESTURE_TYPE leashGesture = GSpellSystemInfo::GetInfo()->LeashGesture;
		if (leashGesture != GESTURE_TYPE_NONE)
		{
			LookingFor* leash = &lookingFor.Gestures[leashGesture];
			leash->Order = GESTURE_DISPLAY_ORDER_LEASH;
			leash->LeashType = status->LeashStatus->LeashType;
			if (IsGestureMatched(leashGesture))
			{
				DoGestureVisual(true);
				packet->Gesture = GESTURE_TYPE_NONE;
				if (creature->GetInterfaceStatusLeashOn() == NULL)
				{
					GGame::g_game->SetPacket(PACKET_TYPE_TOGGLE_LEASH);
					if (creature->GetNumLeashesKnowsAbout() > 1)
					{
						SelectingLeashType = true;
						StartLeashSelectionSystem();
					}
				}
				else if (creature->GetNumLeashesKnowsAbout() > 1)
				{
					SelectingLeashType = false;
					StartLeashSelectionSystem();
				}
			}
		}
	}
	DisplayGestures::SetLookingFor(lookingFor);
}

bool GInterface::DoSpellSelectionSystem(LookingForArray& looking_for)
{
	if (!GGame::g_game->InGameTurn)
	{
		SpellSelectionTime += LH3DTech::GetGameTimeInc() * INTERFACE_SECONDS_PER_MILLISECOND;
	}
	if (SpellSelectionTime > GSpellSystemInfo::GetInfo()->SpellSelectionTimeOut)
	{
		SpellSelectionActive = false;
	}
	looking_for.Gestures[GESTURE_TYPE_SCRIBBLE].Order = GESTURE_DISPLAY_ORDER_NONE;
	if (IsGestureMatched(GESTURE_TYPE_SCRIBBLE))
	{
		((PHandFX*)hand.Get()->HandFx)->DoRemoveFromHandVisual();
		DoGestureVisual(false);
		GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_21);
		SpellSelectionActive = false;
		GesturePacketData.Gesture = GESTURE_TYPE_NONE;
		return true;
	}
	for (int expected = GESTURE_TYPE_NONE; expected < GESTURE_TYPE_LAST; expected++)
	{
		if (expected != GESTURE_TYPE_NONE && SpellSelectionExpected[expected])
		{
			looking_for.Gestures[expected].Order = GESTURE_DISPLAY_ORDER_SPELL;
		}
	}
	bool         anyExpected = false;
	GESTURE_TYPE matched = GESTURE_TYPE_NONE;
	for (int gesture = GESTURE_TYPE_NONE; gesture < GESTURE_TYPE_LAST; gesture++)
	{
		if (gesture != GESTURE_TYPE_NONE && SpellSelectionExpected[gesture])
		{
			anyExpected = true;
			if (IsGestureMatched((GESTURE_TYPE)gesture))
			{
				matched = (GESTURE_TYPE)gesture;
				break;
			}
		}
	}
	if (!anyExpected)
	{
		SpellSelectionActive = false;
		return false;
	}
	if (matched != GESTURE_TYPE_NONE)
	{
		bool accepted = false;
		for (int type = SPELL_SEED_TYPE_FIRST; type < SPELL_SEED_TYPE_LAST; type++)
		{
			if (SpellSelectionCandidates[type])
			{
				if (matched == SpellSelectionGestures[type][SpellSelectionStep] &&
				    GGame::g_game->MyPlayer()->ValidForRequestSpell(GetStatus(), (SPELL_SEED_TYPE)type))
				{
					if (!accepted)
					{
						accepted = true;
						DoGestureVisual(true);
						GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_16);
						GesturePacketData.Gesture = GESTURE_TYPE_NONE;
						SpellSelectionTime = 0.0f;
					}
					SpellSelectionCandidates[type] = true;
					if (SpellSelectionStep + 1 == INTERFACE_SPELL_GESTURE_COUNT ||
					    SpellSelectionGestures[type][SpellSelectionStep + 1] == GESTURE_TYPE_NONE)
					{
						SpellSelectionActive = false;
						GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_17);
						GGame::g_game->SetPacket(PACKET_TYPE_REQUEST_SPELL, (long)type, 0L);
						return true;
					}
				}
				else
				{
					SpellSelectionCandidates[type] = false;
				}
			}
		}
		SpellSelectionStep++;
		memset(SpellSelectionExpected, false, sizeof(SpellSelectionExpected));
		bool anyValid = false;
		for (int candidate = SPELL_SEED_TYPE_FIRST; candidate < SPELL_SEED_TYPE_LAST; candidate++)
		{
			if (SpellSelectionCandidates[candidate])
			{
				if (GGame::g_game->MyPlayer()->ValidForRequestSpell(GetStatus(), (SPELL_SEED_TYPE)candidate))
				{
					SpellSelectionExpected[SpellSelectionGestures[candidate][SpellSelectionStep]] = true;
					anyValid = true;
				}
				else
				{
					SpellSelectionCandidates[candidate] = false;
				}
			}
		}
		if (!anyValid)
		{
			SpellSelectionActive = false;
		}
	}
	for (int seedType = SPELL_SEED_TYPE_FIRST; seedType < SPELL_SEED_TYPE_LAST; seedType++)
	{
		if (SpellSelectionCandidates[seedType])
		{
			looking_for.Gestures[SpellSelectionGestures[seedType][SpellSelectionStep]].SpellSeedType =
				(SPELL_SEED_TYPE)seedType;
		}
	}
	return false;
}

bool GInterface::DoPowerUpSystem(LookingForArray& looking_for)
{
	SpellSeed*      seed = GetSpellSeedInHand();
	SPELL_SEED_TYPE seedType = (SPELL_SEED_TYPE)(seed->GetSpellSeedInfo() - GSpellSeedInfo::GetInfo());
	if (Gesture != GESTURE_TYPE_NONE)
	{
		looking_for.Gestures[GESTURE_TYPE_SCRIBBLE].Order = GESTURE_DISPLAY_ORDER_CANCEL_POWER_UP;
		looking_for.Gestures[GESTURE_TYPE_SCRIBBLE].PowerUpType = POWER_UP_TYPE_NONE;
		looking_for.Gestures[GESTURE_TYPE_SCRIBBLE].SpellSeedType = seedType;
		if (IsGestureMatched(GESTURE_TYPE_SCRIBBLE))
		{
			((PHandFX*)hand.Get()->HandFx)->DoRemoveFromHandVisual();
			DoGestureVisual(false);
			GesturePacketData.Gesture = GESTURE_TYPE_NONE;
			InitPowerUpSystem();
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_20);
			GGame::g_game->SetPacket(PACKET_TYPE_REQUEST_POWER_UP, (unsigned long)seed->Icon.Get()->GetIndexOffset(),
			                         (unsigned long)POWER_UP_TYPE_NONE);
			return true;
		}
	}
	else
	{
		looking_for.Gestures[GESTURE_TYPE_SCRIBBLE].Order = GESTURE_DISPLAY_ORDER_NONE;
		if (IsGestureMatched(GESTURE_TYPE_SCRIBBLE))
		{
			((PHandFX*)hand.Get()->HandFx)->DoRemoveFromHandVisual();
			DoGestureVisual(false);
			GesturePacketData.Gesture = GESTURE_TYPE_NONE;
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_22);
			InterfaceActionSetEmptyHandPacket();
			return true;
		}
	}
	for (int type = POWER_UP_TYPE_ONE; type < POWER_UP_TYPE_LAST; type++)
	{
		GESTURE_TYPE gesture = PowerUpGestures[type];
		if (gesture != GESTURE_TYPE_NONE && gesture != Gesture)
		{
			LookingFor* lookingFor = &looking_for.Gestures[gesture];
			lookingFor->Order = (GESTURE_DISPLAY_ORDER)(GESTURE_DISPLAY_ORDER_POWER_UP + type);
			lookingFor->PowerUpType = (POWER_UP_TYPE)type;
			lookingFor->SpellSeedType = seedType;
			if (IsGestureMatched(gesture) && seed->Icon.Get() != NULL)
			{
				DoGestureVisual(true);
				InitPowerUpSystem();
				GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_18);
				Gesture = gesture;
				GGame::g_game->SetPacket(PACKET_TYPE_REQUEST_POWER_UP,
				                         (unsigned long)seed->Icon.Get()->GetIndexOffset(), (unsigned long)type);
				GesturePacketData.Gesture = gesture;
				return true;
			}
		}
	}
	return false;
}

bool GInterface::DoLeashSelectionSystem(LookingForArray& looking_for)
{
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	if (creature == NULL)
	{
		LeashSelectionActive = false;
		return true;
	}
	if (!GGame::g_game->InGameTurn)
	{
		LeashSelectionTime += LH3DTech::GetGameTimeInc() * INTERFACE_SECONDS_PER_MILLISECOND;
	}
	if (LeashSelectionTime > GSpellSystemInfo::GetInfo()->LeashSelectionTimeOut)
	{
		LeashSelectionActive = false;
	}
	if (creature->GetInterfaceStatusLeashOn() != GetStatus())
	{
		return false;
	}
	looking_for.Gestures[GESTURE_TYPE_SCRIBBLE].Order = GESTURE_DISPLAY_ORDER_NONE;
	if (IsGestureMatched(GESTURE_TYPE_SCRIBBLE))
	{
		((PHandFX*)hand.Get()->HandFx)->DoRemoveFromHandVisual();
		DoGestureVisual(false);
		LeashSelectionActive = false;
		GesturePacketData.Gesture = GESTURE_TYPE_NONE;
		return true;
	}
	if (GGame::g_game->LandNumber == INTERFACE_HIDDEN_SCRIPT_LAND && !GGame::g_game->IsMultiplayerGame() &&
	    !GGame::g_game->SkirmishGame && IsGestureMatched(GESTURE_TYPE_SQUARE_WAVE))
	{
		GGame::g_game->gesture_system->Reset();
		GGame::g_game->script->StartScript(INTERFACE_HIDDEN_SCRIPT_NAME);
	}
	for (int type = LEASH_TYPE_EVIL; type <= LEASH_TYPE_LAST; type++)
	{
		bool32_t enabled = creature->LeashEnabled[type];
		if (status->LeashStatus->LeashType == type)
		{
			enabled = false;
		}
		if (!enabled)
		{
			continue;
		}
		GESTURE_TYPE gesture = GSpellSystemInfo::GetInfo()->LeashTypeGestures[type];
		if (gesture != GESTURE_TYPE_NONE)
		{
			looking_for.Gestures[gesture].Order = (GESTURE_DISPLAY_ORDER)(GESTURE_DISPLAY_ORDER_LEASH_TYPE + type);
			looking_for.Gestures[gesture].LeashType = (LEASH_TYPE)type;
			if (IsGestureMatched(gesture))
			{
				DoGestureVisual(true);
				GesturePacketData.Gesture = GESTURE_TYPE_NONE;
				GGame::g_game->SetPacket(PACKET_TYPE_TEMPLE_LEASH, (unsigned short)type, (unsigned short)0);
				LeashSelectionActive = false;
				return true;
			}
		}
	}
	return false;
}

bool32_t GInterface::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadPtr((GameThing**)&status);
		return true;
	}
	return false;
}

bool32_t GInterface::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WritePtr(status);
		return true;
	}
	return false;
}

void GInterface::ResolveLoad()
{
	HandRenderCollide.ClearPos();
	HandRenderCollide.ClearObject();
	HandRenderCollide.ClearBubble();
	HandRenderCollide.ClearLeash();
	field_0x4c = 0;
}

void GInterface::ResolveLoadForCreature()
{
	InterfaceActionForceToNormal();
	status->LeashStatus->ResolveLoadForCreature();
	GetStatus()->Flags &= ~GAME_THING_WITH_POS_FLAG_LOCKED_SELECT;
}

void GInterface::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

bool32_t GInterface::KeyBoardStartSpellSelectionSystem()
{
	if (!IsSpellSelectionSystem() && status->IsHandReadyForObject() &&
	    StartSpellSelectionSystem(GSpellSystemInfo::GetInfo()->FirstSpellSelectionGesture))
	{
		return true;
	}
	return false;
}

bool32_t GInterface::KeyBoardRepeatSpell()
{
	if (!IsSpellSelectionSystem() && status->IsHandReadyForObject() &&
	    GetPlayer()->ValidForRequestSpellPrevious(GetStatus()))
	{
		GGame::g_game->SetPacket(PACKET_TYPE_REQUEST_SPELL_PREVIOUS, 0L, 0L);
		return true;
	}
	return false;
}

bool32_t GInterface::IsLastRClickedPosNear(const MapCoords& pos, float distance) const
{
	return GUtils::GetDistanceInMetres(LastRClickedPos, pos) <= distance;
}

void GInterface::Validate()
{
	InterfaceActionValidateObjectsForStates();
	ValidateAllInterfaceStatus();
}

void GInterface::UpdateHandRenderCollide()
{
	HandRenderCollide = Collide;
	HandRenderCollide.Validate();
}

bool32_t GInterface::IsLeaderInterface()
{
	if (player == NULL && GetPlayer()->GetHumanNumberInPlayer() == 0)
	{
		return true;
	}
	if (player == NULL)
	{
		return false;
	}
	return player->TeamMemberNumber == INTERFACE_LEADER_TEAM_MEMBER_NUMBER;
}

void GInterface::ToggleLeash()
{
	Creature* creature = GetPlayer()->GetCreature();
	if (creature != NULL && creature->IsAvailable())
	{
		GInterfaceStatus* leashOn = creature->GetInterfaceStatusLeashOn();
		if (creature->LeashEnabled[LEASH_TYPE_ROPE] && (leashOn == NULL || leashOn == status))
		{
			status->LeashStatus->Toggle(creature);
		}
	}
}

Object* GInterface::GetLastRClickedObject()
{
	return (Object*)LastRClickedObject.GetBase();
}
