#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "CreatureRoom.h"

#include <math.h>    /* For fabs */
#include <stdio.h>   /* For sprintf */
#include <string.h>  /* For _stricmp, memset, strcpy */
#include <wchar.h>   /* For wcscpy */
#include <windows.h> /* For GetTickCount */

#include <chlasm/LHSample.h>
#include <chlasm/CreatureSpec.h>  /* For C_STATIC_SIT, C_STATIC_SLEEP */
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT */
#include <chlasm/AudioSFX.h>

#include <Lionhead/LHAudio/ver7.0/LH_AudioSystem.h>          /* For class LH_AudioSystem */
#include <Lionhead/LH3DLib/development/LH3DColor.h>          /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>  /* For class LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>  /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>       /* For LH3D_MATERIAL_ENV_MAP_ADDITIVE */
#include <Lionhead/LH3DLib/development/LH3DMath.h>           /* For TWO_PI, heading_from_direction_vector */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>           /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>      /* For struct LH3DPrimitive */
#include <Lionhead/LH3DLib/development/LH3DRender.h>         /* For LH3D_2ND_TEX_MODE */
#include <Lionhead/LH3DLib/development/LH3DSmoke.h>          /* For struct LH3DSmoke */
#include <Lionhead/LH3DLib/development/LH3DStaticObject.h>   /* For class LH3DStaticObject */
#include <Lionhead/LH3DLib/development/LH3DTech.h>           /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DTechHelpers.h>    /* For SetGameTimeInc */
#include <Lionhead/LH3DLib/development/LHMatrix.h>           /* For struct LHMatrix */
#include <Lionhead/LH3DLib/development/LHRandom.h>           /* For Random */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>         /* For struct LH3DSprite */
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>        /* For struct LH3DSubMesh */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>        /* For struct LH3DTexture */
#include <Lionhead/LH3DLib/development/ScriptedScreenShot.h> /* For struct ScriptedScreenShot */
#include <Lionhead/LHLib/ver5.0/LHJpeg.h>                    /* For class LHJpeg */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>                 /* For UNICODE_sprintf */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                  /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                     /* For NEW */

#include "alexmfc.h"                    /* For class SetupThing, struct SetupBox */
#include "CitadelPeople.h"              /* For class CPController */
#include "Creature3D.h"                 /* For class LH3DCreature */
#include "CreatureCitadel.h"            /* For class CreatureCitadel */
#include "CreatureRoomCamera.h"         /* For struct CreatureRoomCamera */
#include "CreatureRoomScreenShots.h"    /* For struct CreatureRoomScreenShots */
#include "DialogBoxBase.h"              /* For class DialogBoxBase */
#include "FrontEnd.h"                   /* For class FrontEnd */
#include "Audio.h"                      /* For class GAudio */
#include "Creature.h"                   /* For class Creature */
#include "CreatureAttitudeToCreature.h" /* For class CreatureAttitudeToCreature */
#include "CreatureMental.h"             /* For struct CreatureMental */
#include "CreaturePhysical.h"           /* For class CreaturePhysical */
#include "Game.h"                       /* For class GGame */
#include "Global.h"                     /* For struct GGlobal */
#include "Player.h"                     /* For class GPlayer */
#include "GJUtils.h"                    /* For class GJUtils */
#include "HelpText.h"                   /* For struct HelpTextDataBase */
#include "MagicEffectInfo.h"            /* For class GMagicEffectInfo */
#include "MagicInfo.h"                  /* For class GMagicInfo */
#include "Rand.h"                       /* For class GRand */
#include "SpellSeedGraphic.h"           /* For class SpellSeedGraphic */
#include "TattooEditor.h"               /* For class TattooEditor */
#include "Temple.h"                     /* For struct Temple */
#include "WorldRoom.h"                  /* For class WorldRoom */

#if defined(VERSION_BW1W130)
#include <P5/P5dll.h>    /* For CP5DLL */
#include <P5/P5Motion.h> /* For nXPos, nYPos */

#include "ControlHand.h" /* For class CHand */
#endif

#include "ColourConstants.h"   /* For White */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "HalfLifeConstants.h" /* For OneOverLogHalf */

#if defined(VERSION_BW1W130)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - ((line) < 1837 ? 21 : 10))
#elif defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 1054 ? 3 : (line) < 1837 ? 25 : 135))
#elif defined(VERSION_BW1W100) || defined(VERSION_BW1W110)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 4)
#endif

char* CreatureRoom::IconNames[CREATURE_ROOM_NUM_ICON_MESHES] = {
	"I_BELT_WHITE_01.l3d",  //
	"I_BELT_WHITE_02.l3d",  //
	"I_BELT_WHITE_03.l3d",  //
	"I_BELT_WHITE_04.l3d",  //
	"I_BELT_YELLOW_01.l3d", //
	"I_BELT_YELLOW_02.l3d", //
	"I_BELT_YELLOW_03.l3d", //
	"I_BELT_YELLOW_04.l3d", //
	"I_BELT_BLUE_01.l3d",   //
	"I_BELT_BLUE_02.l3d",   //
	"I_BELT_BLUE_03.l3d",   //
	"I_BELT_BLUE_04.l3d",   //
	"I_BELT_GREEN_01.l3d",  //
	"I_BELT_GREEN_02.l3d",  //
	"I_BELT_GREEN_03.l3d",  //
	"I_BELT_GREEN_04.l3d",  //
	"I_BELT_RED_01.l3d",    //
	"I_BELT_RED_02.l3d",    //
	"I_BELT_RED_03.l3d",    //
	"I_BELT_RED_04.l3d",    //
	"I_BELT_PURPLE_01.l3d", //
	"I_BELT_PURPLE_02.l3d", //
	"I_BELT_PURPLE_03.l3d", //
	"I_BELT_PURPLE_04.l3d", //
	"I_BELT_BLACK_01.l3d",  //
	"I_BELT_BLACK_02.l3d",  //
	"I_BELT_BLACK_03.l3d",  //
	"I_BELT_BLACK_04.l3d",  //
	"I_MEDAL_WOOD01.l3d",   //
	"I_MEDAL_WOOD02.l3d",   //
	"I_MEDAL_WOOD03.l3d",   //
	"I_MEDAL_WOOD04.l3d",   //
	"I_MEDAL_WOOD05.l3d",   //
	"I_MEDAL_BRONZE01.l3d", //
	"I_MEDAL_BRONZE02.l3d", //
	"I_MEDAL_BRONZE03.l3d", //
	"I_MEDAL_BRONZE04.l3d", //
	"I_MEDAL_BRONZE05.l3d", //
	"I_MEDAL_SILVER01.l3d", //
	"I_MEDAL_SILVER02.l3d", //
	"I_MEDAL_SILVER03.l3d", //
	"I_MEDAL_SILVER04.l3d", //
	"I_MEDAL_SILVER05.l3d", //
	"I_MEDAL_GOLD01.l3d",   //
	"I_MEDAL_GOLD02.l3d",   //
	"I_MEDAL_GOLD03.l3d",   //
	"I_MEDAL_GOLD04.l3d",   //
	"I_MEDAL_GOLD05.l3d",   //
	"I_MEDAL_GEM01.l3d",    //
	"I_MEDAL_GEM02.l3d",    //
	"I_MEDAL_GEM03.l3d",    //
	"I_MEDAL_GEM04.l3d",    //
	"I_MEDAL_GEM05.l3d",    //
};

// BW1W120 00c2700c BW1M119 01966f38
static char* SignNames[] = {
	"SIGN ATTRIBUTES", //
	"SIGN LEARNING",   //
	"SIGN MIND",       //
	"SIGN MIRACLES",   //
};

LHPoint CreatureRoom::CameraPosition;
LHPoint CreatureRoom::CameraFocus;

// BW1W120 00789bb0 BW1M119 inlined
void SetScrollToolTip(bool32_t highlighted, bool32_t zoomed_in, bool32_t selected);

float CreatureCitadel::GetAltitude(const LHPoint& pos)
{
	return CPController::MovementMatrices[0].GetPos().y;
}

CreatureRoom::CreatureRoom() : TempleRoom("Creature Room")
{
	Clear();
	LoadOptionData(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREATURE_ROOM_ENGINE_PATH "creaturelo.l3d"
	                                                          : CREATURE_ROOM_ENGINE_PATH "creature.l3d",
	               CREATURE_ROOM_CONTROL_COUNT, ControlSetCallbacks, ControlGetCallbacks, Controls);
	for (int i = 0; i < CREATURE_ROOM_NUM_SCREEN_SHOTS; i++)
	{
		wcscpy(CreatureRoomScreenShots::Names[i],
		       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_PAUSE_STATS_01));
	}
	strcpy(HelpScriptName, "CitadelCreatureRoomHelp");
	field_0x46c = 0;
}

CreatureRoom::~CreatureRoom() {}

void CreatureRoom::PreToolTipProcess()
{
	ToolTipAction = BINDABLE_ACTION_MOVE;
	ToolTipText = HELP_TEXT_TOOLTIP_MOVE;
	ScrollToolTipSet = false;
#ifdef VERSION_BW1W130
	CHand::GloveHelpCue = CHAND_GLOVE_HELP_CUE_DEFAULT;
#endif
	if (camera->HighlightedDoor == 0 && People == NULL)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_41;
#ifdef VERSION_BW1W130
		CHand::GloveHelpCue = CHAND_GLOVE_HELP_CUE_INTERACT;
#endif
	}
	CreatureRoomCamera* creatureCamera = static_cast<CreatureRoomCamera*>(camera);
	if (creatureCamera->TargetZoom == 1.0)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
	}
	if (creatureCamera->HighlightedGroup == CREATURE_ROOM_GROUP_NONE)
	{
		return;
	}
	if (creatureCamera->HighlightedGroup == CREATURE_ROOM_GROUP_MAGIC_PLINTHS)
	{
		if (creatureCamera->TargetZoom == 1.0)
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
		}
		else
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_IN;
		}
	}
	else if (creatureCamera->HighlightedGroup == CREATURE_ROOM_GROUP_ATTACK_DUMMIES)
	{
		if (creatureCamera->TargetZoom == 1.0)
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
		}
		else
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_IN;
		}
	}
	else if (creatureCamera->HighlightedGroup == CREATURE_ROOM_GROUP_CREATURE)
	{
		if (creatureCamera->TargetZoom == 1.0)
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
		}
		else
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_IN;
		}
	}
	else if (creatureCamera->HighlightedGroup == CREATURE_ROOM_GROUP_EXIT)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_EXIT_TEMPLE;
	}
	else if (creatureCamera->HighlightedGroup == CREATURE_ROOM_GROUP_0)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_109;
#ifdef VERSION_BW1W130
		CHand::GloveHelpCue = CHAND_GLOVE_HELP_CUE_INTERACT;
#endif
	}
}

void ApplyCitadelColoring(unsigned long& colour, unsigned long& specular)
{
	specular = Temple::CitadelSpecular.GetColor();
	colour = GJUtils::ModulateColor(colour, Temple::CitadelColour.GetColor());
}

void CreatureRoom::Draw()
{
	FogMin = CREATURE_ROOM_FOG_MIN;
	FogMax = CREATURE_ROOM_FOG_MAX;

	uint32_t gameTimeInc = LH3DTech::g_game_time_inc;
	SetGameTimeInc(LH3DTech::g_delta_time);

	TempleRoom::Draw();

	WaterObject->SetNeedClipping(true);
	// BW1W120 00de0f70 BW1M119 016d486c
	static float waterOffset = 0.0f;
	waterOffset += LH3DTech::g_delta_time * CREATURE_ROOM_WATER_SPEED;
	waterOffset -= (int)waterOffset;
	WaterObject->SetAnimatedUV(0.0f, waterOffset * -CREATURE_ROOM_WATER_V_SPEED);
	static_cast<LH3DStaticObject*>(WaterObject)
		->DrawLightMap(
			NULL, 0, LH3DLevelOfDetail::g_citadellod.Lightmaps ? LH3D_2ND_TEX_MODE_MODULATE_2X : LH3D_2ND_TEX_MODE_OFF,
			LH3D_2ND_TEX_MODE_OFF, false, false);

	for (int smoke = 0; smoke < CREATURE_ROOM_NUM_SMOKES; smoke++)
	{
		Smokes[smoke]->pos = LHPoint(CREATURE_ROOM_SMOKE_X + (GRand::LocalFloatRand(CREATURE_ROOM_SMOKE_X_SPREAD)) -
		                                 CREATURE_ROOM_SMOKE_X_SPREAD / 2,
		                             CREATURE_ROOM_SMOKE_Y - (GRand::LocalFloatRand(CREATURE_ROOM_SMOKE_Y_SPREAD)),
		                             (GRand::LocalFloatRand(CREATURE_ROOM_SMOKE_Z_SPREAD)) + CREATURE_ROOM_SMOKE_Z -
		                                 CREATURE_ROOM_SMOKE_Z_SPREAD / 2);
		Smokes[smoke]->Draw();
	}
	for (int fireSmoke = 0; fireSmoke < CREATURE_ROOM_NUM_FIRE_SMOKES; fireSmoke++)
	{
		FireSmokes[fireSmoke]->Draw();
	}
	for (int mist = 0; mist < CREATURE_ROOM_NUM_MISTS; mist++)
	{
		Mists[mist]->Draw();
	}

	// BW1W120 00de0f74 BW1M119 016d4864
	static float angle = 0.0f;
	angle += LH3DTech::g_delta_time * CREATURE_ROOM_SPIN_SPEED;
	if (angle > TWO_PI)
	{
		angle -= TWO_PI;
	}
	for (int spin = CREATURE_ROOM_FIRST_SPIN_OBJECT; spin <= CREATURE_ROOM_LAST_SPIN_OBJECT; spin++)
	{
		if (Objects[spin] != NULL && Objects[spin]->GetMesh() != NULL)
		{
			LHPoint pos = Objects[spin]->matrix.GetPos();
			float   size = max(Objects[spin]->GetMesh()->GetBoundingBox().DiagonalLength,
			                   Objects[spin]->GetMesh()->GetBoundingBox().size.y * 2.0f);
			Objects[spin]->SetPosition(pos, angle, size != 0.0f ? CREATURE_ROOM_SPIN_OBJECT_SIZE / size : 1.0f);
		}
	}

	for (int object = 0; object < CREATURE_ROOM_NUM_OBJECTS; object++)
	{
		if (Objects[object] != NULL && Objects[object]->GetMesh() != NULL)
		{
			Objects[object]->SetNeedClipping(true);
			if (EnvMaps[object] >= LH3DObject::ENV_MAP_TYPE_DEFAULT)
			{
				Objects[object]->EnvMap = EnvMaps[object];
				LH3DObject::g_env_map_mode = LH3D_MATERIAL_ENV_MAP_ADDITIVE;
			}
			else
			{
				Objects[object]->EnvMap = LH3DObject::ENV_MAP_TYPE_NONE;
				LH3DObject::g_env_map_mode = LH3D_MATERIAL_ENV_MAP_NONE;
			}
			Objects[object]->SetDynamicLighting(true);
			unsigned long colour = Colours[object];
			unsigned long specular = 0;
			ApplyCitadelColoring(colour, specular);
			LH3DTech::g_current_matrix = &LH3DTech::g_world_to_clipping;
			specular = LH3DPrimitive::ApplyFog(Objects[object]->matrix.GetPos(), (LH3DColor*)&colour);
			Objects[object]->SetColorSpecular(colour, specular);
			Objects[object]->Draw();
			LH3DObject::g_env_map_mode = LH3D_MATERIAL_ENV_MAP_NONE;
		}
	}

	for (int seed = 0; seed < CREATURE_ROOM_NUM_SPELL_SEEDS; seed++)
	{
		if (SpellSeeds[seed] != NULL)
		{
			SpellSeeds[seed]->UpdateOnly(LH3DTech::g_delta_time);
			SpellSeeds[seed]->DrawSpellGraphic(NULL, true, false, LH3D_COLOR_CHANNEL_MAX);
		}
	}

	if (C3D != NULL)
	{
		LH3DMeshExtraMetrics* metrics = (LH3DMeshExtraMetrics*)inner_room->Mesh->GetEMetricsData();
		metrics->Matrices[CREATURE_ROOM_CAMERA_FOCUS].SetTranslateOnly(CameraFocus);
		metrics->Matrices[CREATURE_ROOM_CAMERA_POSITION].SetTranslateOnly(CameraPosition);
	}

	CreatureRoomCamera* creatureCamera = static_cast<CreatureRoomCamera*>(camera);
	// BW1W120 00de0f78 BW1M119 016d4861
	static bool turnPending = false;
	// BW1W120 00de0f7c BW1M119 016d485c
	static float heading = 0.0f;
	if (creatureCamera->FocusedGroup == CREATURE_ROOM_GROUP_CREATURE && C3D != NULL)
	{
		if (FrontEnd::TattooDialog->C3D == NULL)
		{
			C3D->EndStaticAction();
			turnPending = true;
			heading = heading_from_direction_vector(CameraPosition - CameraFocus);
		}
		creatureCamera->Position = CameraPosition;
		creatureCamera->Focus = CameraFocus;
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
		if (!GGame::g_game->IsMultiplayerGame() || !GGame::g_game->GameOver)
#endif
		{
			FrontEnd::TattooDialog->Show();
			FrontEnd::TattooDialog->SetC3D(C3D);
			FrontEnd::TattooDialog->UpdateC3D();
			FrontEnd::TattooDialog->DrawC3D();
		}
		LHPoint look;
#if defined(VERSION_BW1W130)
		if (LHSystem::GloveActive)
		{
			LH3DTech::Get3DPointFromScreen(LHCoord(nXPos, nYPos), look, CREATURE_ROOM_LOOK_DISTANCE);
		}
		else
#endif
			LH3DTech::Get3DPointFromScreen(LHSys.mouse.Pos(), look, CREATURE_ROOM_LOOK_DISTANCE);
		// BW1W120 00de0f80 BW1M119 016d4854
		static unsigned long lookStartTime = 0;
		if (!SetupThing::MouseCaptured && !SetupThing::RightClicked)
		{
			lookStartTime = 0;
			C3D->LookPoint.SetNull();
		}
		else
		{
			if (lookStartTime == 0)
			{
				lookStartTime = GetTickCount();
			}
			if (GetTickCount() - lookStartTime < TATTOO_EDITOR_LOOK_TIME)
			{
				C3D->SetLookPoint(&look);
			}
			else
			{
				C3D->LookPoint.SetNull();
			}
		}
	}
	else
	{
		if (C3D != NULL)
		{
			heading = heading_from_direction_vector(CPController::MovementMatrices[1].GetPos() - CreaturePos);
			if (fabs(heading - C3D->Heading) < CREATURE_ROOM_HEADING_TOLERANCE)
			{
				if (CreatureAsleep)
				{
					C3D->StartStaticAction(C_STATIC_SLEEP, GRand::LocalRand(2) != 0);
				}
				else
				{
					C3D->StartStaticAction(C_STATIC_SIT, GRand::LocalRand(2) != 0);
					C3D->SetLookPoint(&CPController::MovementMatrices[1].GetPos());
				}
			}
			else
			{
				C3D->EndStaticAction();
				turnPending = true;
			}
			C3D->TattooOverride = NULL;
		}
		if (FrontEnd::TattooDialog->C3D != NULL)
		{
			C3D->MorphTexture();
			creatureCamera->TargetZoom = 0.0f;
			creatureCamera->FocusedGroup = CREATURE_ROOM_GROUP_NONE;
		}
		FrontEnd::TattooDialog->SetC3D(NULL);
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
		if (FrontEnd::TattooDialog->setup_box == SetupBox::CurrentActiveBox)
#endif
		{
			DialogBoxBase::Hide();
		}
	}

	if (C3D != NULL && turnPending && !C3D->IsPerformingBodyAction())
	{
		C3D->StartTurningAction(heading);
		turnPending = false;
	}

	InnerRoom::SetDoorMatrices();

	InnerCamera* activeCamera = GGame::g_game->temple->ActiveRoom->camera;
	// BW1W120 00de0f84 BW1M119 016d484c
	static int lastScroll = CREATURE_ROOM_SCROLL_NONE;
	if (!ScrollZoomedIn)
	{
		if (activeCamera->ZoomProgress > CREATURE_ROOM_SCROLL_ZOOM)
		{
			ScrollZoomedIn = true;
		}
	}
	else
	{
		if (lastScroll != SelectedScroll && lastScroll != CREATURE_ROOM_SCROLL_NONE)
		{
			switch (lastScroll)
			{
			case CREATURE_ROOM_SCROLL_CREATURE:
				MakeCreatureScrollText(false);
				break;
			case CREATURE_ROOM_SCROLL_LIKES:
				MakePersonalityScrollText(false);
				break;
			case CREATURE_ROOM_SCROLL_FIGHT:
				MakeActionsLearntScrollText(false);
				break;
			case CREATURE_ROOM_SCROLL_MAGIC:
				MakeMagicScrollText(false);
				break;
			}
		}
		switch (SelectedScroll)
		{
		case CREATURE_ROOM_SCROLL_CREATURE:
			MakeCreatureScrollText(true);
			if (activeCamera->ZoomProgress <= CREATURE_ROOM_SCROLL_ZOOM)
			{
				MakeCreatureScrollText(false);
				SelectedScroll = CREATURE_ROOM_SCROLL_NONE;
				ScrollZoomedIn = false;
			}
			break;
		case CREATURE_ROOM_SCROLL_LIKES:
			MakePersonalityScrollText(true);
			if (activeCamera->ZoomProgress <= CREATURE_ROOM_SCROLL_ZOOM)
			{
				MakePersonalityScrollText(false);
				SelectedScroll = CREATURE_ROOM_SCROLL_NONE;
				ScrollZoomedIn = false;
			}
			break;
		case CREATURE_ROOM_SCROLL_FIGHT:
			MakeActionsLearntScrollText(true);
			if (activeCamera->ZoomProgress <= CREATURE_ROOM_SCROLL_ZOOM)
			{
				MakeActionsLearntScrollText(false);
				SelectedScroll = CREATURE_ROOM_SCROLL_NONE;
				ScrollZoomedIn = false;
			}
			break;
		case CREATURE_ROOM_SCROLL_MAGIC:
			MakeMagicScrollText(true);
			if (activeCamera->ZoomProgress <= CREATURE_ROOM_SCROLL_ZOOM)
			{
				MakeMagicScrollText(false);
				SelectedScroll = CREATURE_ROOM_SCROLL_NONE;
				ScrollZoomedIn = false;
			}
			break;
		}
		lastScroll = SelectedScroll;
	}

	SetGameTimeInc(gameTimeInc);
}

void CreatureRoom::Update()
{
	TempleRoom::Update();
	if (Temple::LeaveCitadel)
	{
		GGame::g_game->LeaveInsideCitadel();
		Temple::LeaveCitadel = false;
	}
	else
	{
		UpdateBeltsAndMedals();
	}
}

bool32_t CreatureRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	return TempleRoom::UpdateMouse(coord, message);
}

bool32_t CreatureRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return TempleRoom::UpdateKeyboard(key, modifiers);
}

void CreatureRoom::CloseEngine()
{
	if (EngineInitialised)
	{
		TempleRoom::CloseEngine();
		GGlobal::Global.audio->AudioSystem->LHSampleStop(GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME), 0,
		                                                 LH_SAMPLE_G_FIRECREATURECAVE_01);
		GGlobal::Global.audio->AudioSystem->LHSampleStop(GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME), 0,
		                                                 LH_SAMPLE_G_WATERCREATURECAVE_01);
		if (C3D != NULL)
		{
			delete C3D;
			C3D = NULL;
		}
#ifdef VERSION_BW1WCI
		if (TykeC3D != NULL)
		{
			delete TykeC3D;
			TykeC3D = NULL;
		}
#endif
		WaterMesh->Release();
		WaterObject->Release();
		Sparkles->Release();
		SparkleMaterial->texture = NULL;
		int i;
		for (i = 0; i < CREATURE_ROOM_NUM_SPELL_SEEDS; i++)
		{
			if (SpellSeeds[i] != NULL)
			{
				SpellSeeds[i]->ToBeDeleted(false);
			}
			SpellSeeds[i] = NULL;
		}
		for (i = 0; i < CREATURE_ROOM_NUM_ICON_MESHES; i++)
		{
			if (IconMeshes[i] != NULL)
			{
				IconMeshes[i]->Release();
			}
			IconMeshes[i] = NULL;
		}
		for (i = 0; i < CREATURE_ROOM_NUM_OBJECTS; i++)
		{
			if (Objects[i] != NULL)
			{
				Objects[i]->SetMesh(NULL, NULL, NULL);
				Objects[i]->Release();
				Objects[i] = NULL;
			}
		}
		for (i = 0; i < CREATURE_ROOM_NUM_SMOKES; i++)
		{
			Smokes[i]->Release();
		}
		for (i = 0; i < CREATURE_ROOM_NUM_FIRE_SMOKES; i++)
		{
			FireSmokes[i]->Release();
		}
		for (i = 0; i < CREATURE_ROOM_NUM_MISTS; i++)
		{
			Mists[i]->Release();
		}
		CreatureScrollTexture->Release();
		CreatureScrollMaterial->texture = NULL;
		FightScrollTexture->Release();
		FightScrollMaterial->texture = NULL;
		LikesScrollTexture->Release();
		LikesScrollMaterial->texture = NULL;
		MagicScrollTexture->Release();
		MagicScrollMaterial->texture = NULL;
	}
}

LH3DMesh* CreatureRoom::GetIconMesh(int index)
{
	// BW1W120 00de0f88 BW1M119 016d4844
	static LH3DTexture* texture = NULL;
	// BW1W120 00de0d48 BW1M119 01adacec
	static char path[0x200];

	if (texture == NULL)
	{
		texture = LH3DTexture::Create(CREATURE_ROOM_ICONS_TEXTURE, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA,
		                              (unsigned long)-1, NULL);
	}
	if (index < 0 || index >= CREATURE_ROOM_NUM_ICON_MESHES)
	{
		return NULL;
	}
	if (IconMeshes[index] == NULL)
	{
		sprintf(path, CREATURE_ROOM_ICONS_PATH "%s", IconNames[index]);
		IconMeshes[index] = LH3DMesh::CreateFromHD(path, true);
		if (IconMeshes[index] != NULL)
		{
			for (int i = 0; i < IconMeshes[index]->GetSubmeshCount(); i++)
			{
				LH3DSubMesh* subMesh = IconMeshes[index]->GetListPtrSubmesh()[i];
				for (int j = 0; j < subMesh->GetPrimitiveCount(); j++)
				{
					subMesh->GetListPtrPrimitive()[j]->Material.texture = texture;
				}
			}
		}
	}
	return IconMeshes[index];
}

void CreatureRoom::UpdateBeltsAndMedals()
{
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	for (int belt = CREATURE_ROOM_FIRST_BELT_OBJECT; belt <= CREATURE_ROOM_LAST_BELT_OBJECT; belt++)
	{
		int column = (belt - CREATURE_ROOM_FIRST_BELT_OBJECT) % CREATURE_ROOM_BELTS_PER_ROW;
		int level = CREATURE_ROOM_BELT_DEFAULT_LEVEL;
		switch ((belt - CREATURE_ROOM_FIRST_BELT_OBJECT) / CREATURE_ROOM_BELTS_PER_ROW)
		{
		case 0:
			level = (int)(CREATURE_ROOM_BELT_LEVELS * ((creature->mind->learning.FightStyle + 1.0f) * 0.5f));
			break;
		case 1:
			level = (int)(CREATURE_ROOM_BELT_LEVELS * (1.0 - (creature->mind->learning.FightStyle + 1.0f) * 0.5f));
			break;
		case 2:
			level = level;
			break;
		case 3:
			level = (int)(float)(CREATURE_ROOM_BELT_LEVELS *
			                     GGame::g_game->MyPlayer()->GetCreature()->physical->GetStrength());
			break;
		}
		int icon = level - column * CREATURE_ROOM_LEVELS_PER_BELT;
		icon = icon <= 0 ? 0 : min(icon, CREATURE_ROOM_ICONS_PER_BELT);
		if (icon == 0)
		{
			Objects[belt]->SetMesh(NULL, NULL, NULL);
		}
		else
		{
			Objects[belt]->SetMesh(GetIconMesh(icon + column * CREATURE_ROOM_ICONS_PER_BELT - 1), NULL, NULL);
		}
		Colours[belt] = CREATURE_ROOM_BELT_COLOUR;
	}

	for (int medal = CREATURE_ROOM_FIRST_MEDAL_OBJECT; medal <= CREATURE_ROOM_LAST_MEDAL_OBJECT; medal += 2)
	{
		int spell = (medal - CREATURE_ROOM_FIRST_MEDAL_OBJECT) / 2;
#ifdef VERSION_BW1WCI
		int icon = spell == 0 ? 0 : (int)(MagicSpellStrengths[spell - 1] / 100.0f * CREATURE_ROOM_MEDAL_LEVELS);
#else
		float strength = spell == 0 ? MagicTotal : MagicSpellStrengths[spell - 1];
		int   icon = (int)(strength / 100.0f * CREATURE_ROOM_MEDAL_LEVELS);
#endif
		if (icon > 0)
		{
			icon = min(icon, CREATURE_ROOM_NUM_MEDAL_ICONS);
			Objects[medal]->SetMesh(GetIconMesh(icon + CREATURE_ROOM_NUM_BELT_ICONS - 1), NULL, NULL);
			EnvMaps[medal] = icon > CREATURE_ROOM_MEDAL_ENV_MAP_LEVEL ? LH3DObject::ENV_MAP_TYPE_DEFAULT
			                                                          : LH3DObject::ENV_MAP_TYPE_NONE;
		}
		else
		{
			Objects[medal]->SetMesh(NULL, NULL, NULL);
		}
		Colours[medal] = CREATURE_ROOM_MEDAL_COLOUR;
	}

	int meshes[CREATURE_ROOM_LAST_SPIN_OBJECT] = {0, 0, 0, 0};
	for (int spin = 0; spin < CREATURE_ROOM_LAST_SPIN_OBJECT; spin++)
	{
		if (meshes[spin] > 0)
		{
			LH3DMesh* mesh = LH3DMesh::GetPackedMesh(meshes[spin]);
			if (mesh->flags & LH3D_MESH_FLAGS_BONE_COUNT_MASK)
			{
				if (!Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT]->IsAnimated())
				{
					Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT]->Release();
					Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT] = LH3DObject::Create(LH3DObject::ANIMATED);
					Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT]->SetCurrentAnim(NULL);
				}
			}
			else if (Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT]->IsAnimated())
			{
				Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT]->Release();
				Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT] = LH3DObject::Create(LH3DObject::STATIC);
			}
			Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT]->SetMesh(mesh, NULL, NULL);
		}
		else
		{
			Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT]->SetMesh(NULL, NULL, NULL);
		}
		inner_room->Object->GetExtraPos(spin + CREATURE_ROOM_FIRST_SPIN_OBJECT,
		                                &Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT]->matrix);
		Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT]->matrix.NormaliseMatrixOnly();
		Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT]->matrix.RotateX(-HALF_PI_F);
		Objects[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT]->matrix._42 += CREATURE_ROOM_SPIN_OBJECT_HEIGHT;
		Colours[spin + CREATURE_ROOM_FIRST_SPIN_OBJECT] = CREATURE_ROOM_BELT_COLOUR;
	}

	for (int seed = 0; seed < CREATURE_ROOM_NUM_SPELL_SEEDS; seed++)
	{
		MapCoords coords;
		LHPoint   pos;
		inner_room->Object->GetExtraPos(CREATURE_ROOM_FIRST_SPELL_SEED_POSITION + seed * 2, &pos);
		coords.SetWholeX((long)(MAP_COORDS_UNITS_PER_CELL * pos.x / MAP_COORDS_METRES_PER_CELL));
		coords.SetWholeZ((long)(MAP_COORDS_UNITS_PER_CELL * pos.z / MAP_COORDS_METRES_PER_CELL));
		coords.SetAltitude(0.0f);
		coords.altitude = pos.y - LH3DIsland::GetAltitude(pos);
		SPELL_SEED_TYPE spell = MagicSpells[seed];
		if (SpellSeeds[seed] == NULL && spell != SPELL_SEED_TYPE_NONE)
		{
			SpellSeeds[seed] =
				SpellSeedGraphic::Create(coords, spell, GGame::g_game->MyPlayer(), 1.0f, POWER_UP_TYPE_NONE);
			SpellSeeds[seed]->SetAutoUpdate(false);
		}
	}
}

void CreatureRoom::InitEngine()
{
	if (EngineInitialised)
	{
		return;
	}
	TempleRoom::InitEngine(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREATURE_ROOM_INIT_PATH "creaturelo.l3d"
	                                                                  : CREATURE_ROOM_INIT_PATH "creature.l3d",
	                       NULL, CREATURE_ROOM_INIT_PATH "creature.glw", CREATURE_ROOM_INIT_PATH "creature.cam");
	inner_room->Position = LHPoint(CREATURE_ROOM_INNER_ROOM_X, 0.0f, CREATURE_ROOM_INNER_ROOM_Z);
	inner_room->Radius = CREATURE_ROOM_INNER_ROOM_RADIUS;

	Sparkles = LH3DSprite::Create(CREATURE_ROOM_NUM_SPARKLES, true);
	SparkleMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
	                               GJUtils::CreateSharedTexture(CREATURE_ROOM_SPARKLE_TEXTURE_PATH));
	for (int sparkle = 0; sparkle < CREATURE_ROOM_NUM_SPARKLES; sparkle++)
	{
		Sparkles[sparkle].SetMaterial(SparkleMaterial);
		Sparkles[sparkle].colour = LH3DColor(CREATURE_ROOM_SPARKLE_COLOUR);
		Sparkles[sparkle].pos = CPController::MovementMatrices[1].GetPos() +
		                        LHPoint(Random(-CREATURE_ROOM_SPARKLE_SPREAD, CREATURE_ROOM_SPARKLE_SPREAD),
		                                Random(CREATURE_ROOM_SPARKLE_MIN_HEIGHT, CREATURE_ROOM_SPARKLE_MAX_HEIGHT),
		                                Random(-CREATURE_ROOM_SPARKLE_SPREAD, CREATURE_ROOM_SPARKLE_SPREAD));
		Sparkles[sparkle].SetSize(Random(CREATURE_ROOM_SPARKLE_MIN_SIZE, CREATURE_ROOM_SPARKLE_MAX_SIZE) +
		                          sparkle * CREATURE_ROOM_SPARKLE_SIZE_STEP + CREATURE_ROOM_SPARKLE_BASE_SIZE);
		Sparkles[sparkle].FramesPerRow = LH3D_SPRITE_DEFAULT_FRAMES_PER_ROW;
	}

	WaterMesh = LH3DMesh::CreateFromHD(!LH3DLevelOfDetail::g_citadellod.Lightmaps
	                                       ? CREATURE_ROOM_INIT_PATH "creaturewaterlo.l3d"
	                                       : CREATURE_ROOM_INIT_PATH "creaturewater.l3d",
	                                   false);
	WaterObject = LH3DObject::Create(LH3DObject::STATIC);
	WaterObject->SetMesh(WaterMesh, NULL, NULL);
	WaterObject->SetDynamicLighting(true);
	WaterObject->SetPosition(LHPoint(0.0f, 0.0f, 0.0f), 0.0f, 1.0f);

#ifdef VERSION_BW1WCI
	TykeC3D = NULL;
#endif
	if (GGame::g_game->MyPlayer()->GetCreature() != NULL &&
	    GGame::g_game->MyPlayer()->GetCreature()->GetCreature3D() != NULL && CreatureInTemple)
	{
		CreaturePos = CPController::MovementMatrices[0].GetPos();
		C3D = NEW(941) CreatureCitadel(*GGame::g_game->MyPlayer()->GetCreature()->GetCreature3D(), CreaturePos, NULL);
		C3D->SetSize(GGame::g_game->MyPlayer()->GetCreature()->physical->Size);
		CreatureAsleep = GRand::LocalRand(2);
		if (C3D->GetSize() >= CREATURE_ROOM_MAX_SLEEPING_SIZE)
		{
			CreatureAsleep = false;
		}
		LHPoint target = CPController::MovementMatrices[2].GetPos();
		float   amount = (CREATURE_ROOM_MAX_CREATURE_SIZE - C3D->GetSize()) * 0.5f;
		if (CreatureAsleep)
		{
			amount = (amount - 0.5f) * 2.0f;
		}
		CreaturePos += (target - CreaturePos) * CLAMPED(amount, 0.0f, 1.0f);
		CreaturePos.y = C3D->GetAltitude(CreaturePos);
		C3D->position = CreaturePos;
		C3D->UpdateTime(1);
		if (CreatureAsleep)
		{
			C3D->StartStaticAction(C_STATIC_SLEEP, GRand::LocalRand(2) != 0);
		}
		else
		{
			C3D->StartStaticAction(C_STATIC_SIT, GRand::LocalRand(2) != 0);
			C3D->SetLookPoint(&CPController::MovementMatrices[1].GetPos());
		}
		float         heading = heading_from_direction_vector(CPController::MovementMatrices[1].GetPos() - CreaturePos);
		LH3DCreature* creature = C3D;
		creature->Heading = angle_correct(heading);
		C3D->UpdateTime(1);
		C3D->MorphTexture();
		C3D->PrepareForDrawing();
		CameraFocus = C3D->position + LHPoint(0.0f, CREATURE_ROOM_CAMERA_FOCUS_Y, 0.0f) *
		                                  CLAMPED(C3D->GetStandingHeight(), CREATURE_ROOM_MIN_CAMERA_SCALE,
		                                          CREATURE_ROOM_MAX_CAMERA_SCALE);
		CameraPosition =
			C3D->position +
			LHPoint(CREATURE_ROOM_CAMERA_POSITION_X, CREATURE_ROOM_CAMERA_POSITION_Y, 0.0f) *
				CLAMPED(C3D->GetStandingHeight(), CREATURE_ROOM_MIN_CAMERA_SCALE, CREATURE_ROOM_MAX_CAMERA_SCALE);
#ifdef VERSION_BW1WCI
		if (GGame::g_game->MyPlayer()->GetCreature()->ConfinedCreatures.count > 0 &&
		    GGame::g_game->MyPlayer()->GetCreature()->ConfinedCreatures.GetHead() != NULL &&
		    GGame::g_game->MyPlayer()->GetCreature()->ConfinedCreatures.GetHead()->GetCreature3D() != NULL)
		{
			target = CPController::MovementMatrices[2].GetPos();
			LHPoint tykePos = CPController::MovementMatrices[0].GetPos();
			tykePos += (target - tykePos) *
			           (CREATURE_ROOM_TYKE_DISTANCE -
			            GGame::g_game->MyPlayer()->GetCreature()->ConfinedCreatures.GetHead()->physical->Size *
			                CREATURE_ROOM_TYKE_DISTANCE_PER_SIZE);
			TykeC3D = NEW(975) CreatureCitadel(
				*GGame::g_game->MyPlayer()->GetCreature()->ConfinedCreatures.GetHead()->GetCreature3D(), tykePos, NULL);
			TykeC3D->SetSize(GGame::g_game->MyPlayer()->GetCreature()->ConfinedCreatures.GetHead()->physical->Size);
			tykePos.y = TykeC3D->GetAltitude(tykePos);
			TykeC3D->position = tykePos;
			TykeC3D->UpdateTime(1);
			TykeC3D->StartStaticAction(C_STATIC_SIT, GRand::LocalRand(2) != 0);
			TykeC3D->SetLookPoint(&CPController::MovementMatrices[1].GetPos());
			float tykeHeading = heading_from_direction_vector(CPController::MovementMatrices[1].GetPos() - CreaturePos);
			creature = TykeC3D;
			creature->Heading = angle_correct(tykeHeading);
			TykeC3D->UpdateTime(1);
			TykeC3D->TattooOverride = LH3D_CREATURE_NO_TATTOOS;
			TykeC3D->MorphTexture();
			TykeC3D->PrepareForDrawing();
		}
		else
		{
			TykeC3D = NULL;
		}
#endif
	}
	else
	{
		C3D = NULL;
#ifdef VERSION_BW1WCI
		TykeC3D = NULL;
#endif
	}

	for (int smoke = 0; smoke < CREATURE_ROOM_NUM_SMOKES; smoke++)
	{
		Smokes[smoke] = LH3DSmoke::Create(NULL);
		Smokes[smoke]->color =
			LH3DColor(LH3D_BLEND_COLOR(CREATURE_ROOM_SMOKE_START_COLOUR, CREATURE_ROOM_SMOKE_END_COLOUR,
		                               smoke * LH3D_COLOR_CHANNEL_MAX / CREATURE_ROOM_NUM_SMOKES));
		Smokes[smoke]->pos =
			LHPoint(CREATURE_ROOM_SMOKE_START_X + (GRand::LocalFloatRand(CREATURE_ROOM_SMOKE_START_SPREAD)) -
		                CREATURE_ROOM_SMOKE_START_SPREAD / 2,
		            CREATURE_ROOM_SMOKE_START_Y - (GRand::LocalFloatRand(CREATURE_ROOM_SMOKE_START_Y_SPREAD)),
		            CREATURE_ROOM_SMOKE_START_Z + (GRand::LocalFloatRand(CREATURE_ROOM_SMOKE_START_SPREAD)) -
		                CREATURE_ROOM_SMOKE_START_SPREAD / 2);
		Smokes[smoke]->SetOffset(
			LHPoint((GRand::LocalFloatRand(CREATURE_ROOM_SMOKE_DRIFT)) - CREATURE_ROOM_SMOKE_DRIFT / 2,
		            (GRand::LocalFloatRand(CREATURE_ROOM_SMOKE_DRIFT)),
		            (GRand::LocalFloatRand(CREATURE_ROOM_SMOKE_DRIFT)) - CREATURE_ROOM_SMOKE_DRIFT / 2));
		Smokes[smoke]->IgnoreWind = true;
		Smokes[smoke]->Turbulent = true;
		Smokes[smoke]->Scale = CREATURE_ROOM_SMOKE_SCALE;
		Smokes[smoke]->SetMaterial(g_smoke_mat);
	}
	for (int fireSmoke = 0; fireSmoke < CREATURE_ROOM_NUM_FIRE_SMOKES; fireSmoke++)
	{
		FireSmokes[fireSmoke] = LH3DSmoke::Create(NULL);
		FireSmokes[fireSmoke]->color = LH3DColor(CREATURE_ROOM_FIRE_SMOKE_COLOUR);
		LHPoint pos = CPController::MovementMatrices[1].GetPos();
		FireSmokes[fireSmoke]->pos =
			pos +
			LHPoint(Random(-CREATURE_ROOM_FIRE_SMOKE_SPREAD, CREATURE_ROOM_FIRE_SMOKE_SPREAD),
		            Random(-CREATURE_ROOM_FIRE_SMOKE_SPREAD, CREATURE_ROOM_FIRE_SMOKE_SPREAD),
		            Random(-CREATURE_ROOM_FIRE_SMOKE_SPREAD, CREATURE_ROOM_FIRE_SMOKE_SPREAD)) +
			LHPoint(0.0f, CREATURE_ROOM_FIRE_SMOKE_HEIGHT, 0.0f);
		FireSmokes[fireSmoke]->IgnoreWind = true;
		FireSmokes[fireSmoke]->Turbulent = false;
		FireSmokes[fireSmoke]->Scale = CREATURE_ROOM_FIRE_SMOKE_SCALE;
		FireSmokes[fireSmoke]->SetMaterial(g_smoke_mat);
	}
	for (int mist = 0; mist < CREATURE_ROOM_NUM_MISTS; mist++)
	{
		Mists[mist] = LH3DObject::Create(LH3DObject::MIST);
		Mists[mist]->SetPosition(LHPoint(CREATURE_ROOM_MIST_X + (GRand::LocalFloatRand(CREATURE_ROOM_MIST_SPREAD)) -
		                                     CREATURE_ROOM_MIST_SPREAD / 2,
		                                 CREATURE_ROOM_MIST_Y - (GRand::LocalFloatRand(CREATURE_ROOM_MIST_Y_SPREAD)),
		                                 CREATURE_ROOM_MIST_Z + (GRand::LocalFloatRand(CREATURE_ROOM_MIST_SPREAD)) -
		                                     CREATURE_ROOM_MIST_SPREAD / 2),
		                         0.0f, 1.0f);
		Mists[mist]->scale = (mist + CREATURE_ROOM_MIST_FIRST_SIZE) * CREATURE_ROOM_MIST_SIZE_STEP;
		unsigned long colour = CREATURE_ROOM_MIST_COLOUR;
		unsigned long specular = 0;
		ApplyCitadelColoring(colour, specular);
		Mists[mist]->SetColorSpecular(colour, specular);
	}

	for (int icon = 0; icon < CREATURE_ROOM_NUM_ICON_MESHES; icon++)
	{
		IconMeshes[icon] = NULL;
	}
	for (int object = 0; object < CREATURE_ROOM_NUM_OBJECTS; object++)
	{
		Colours[object] = CREATURE_ROOM_OBJECT_COLOUR;
		EnvMaps[object] = LH3DObject::ENV_MAP_TYPE_DEFAULT;
		Objects[object] = LH3DObject::Create(LH3DObject::STATIC);
		inner_room->Object->GetExtraPos(object, &Objects[object]->matrix);
		Objects[object]->matrix.NormaliseMatrixOnly();
		Objects[object]->matrix.RotateX(-HALF_PI_F);
		Objects[object]->SetMesh(NULL, NULL, NULL);
		Objects[object]->SetDynamicLighting(false);
	}

	camera->Close();
	delete camera;
	camera = NEW(1054) CreatureRoomCamera;
	camera->Init(CREATURE_ROOM_INIT_PATH "creature.cam");
	inner_room->HasFloor = false;

	CreatureScrollTexture = LH3DTexture::Create(CREATURE_ROOM_SCROLL_TEXTURE_PATH,
	                                            LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	CreatureScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, CreatureScrollTexture);
	FightScrollTexture = LH3DTexture::Create(CREATURE_ROOM_SCROLL_TEXTURE_PATH,
	                                         LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	FightScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, FightScrollTexture);
	LikesScrollTexture = LH3DTexture::Create(CREATURE_ROOM_SCROLL_TEXTURE_PATH,
	                                         LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	LikesScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, LikesScrollTexture);
	MagicScrollTexture = LH3DTexture::Create(CREATURE_ROOM_SCROLL_TEXTURE_PATH,
	                                         LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	MagicScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, MagicScrollTexture);

	for (int spell = 0; spell < CREATURE_ROOM_NUM_MAGIC_SPELLS; spell++)
	{
		MagicSpells[spell] = SPELL_SEED_TYPE_NONE;
		SpellSeeds[spell] = NULL;
	}

	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	for (int submeshIndex = 0; submeshIndex < (int)submeshNames->Count; submeshIndex++)
	{
		if (!_stricmp("LH_SCROLL_CREATURE", submeshNames->Names[submeshIndex].Name))
		{
			CreatureScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_FIGHT", submeshNames->Names[submeshIndex].Name))
		{
			FightScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_LIKES", submeshNames->Names[submeshIndex].Name))
		{
			LikesScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
		if (!_stricmp("LH_SCROLL_MAGIC", submeshNames->Names[submeshIndex].Name))
		{
			MagicScrollSubMesh = &submeshNames->Names[submeshIndex];
		}
	}
	MakeCreatureScrollText(false);
	MakeActionsLearntScrollText(false);
	MakePersonalityScrollText(false);
	MakeMagicScrollText(false);
	UpdateBeltsAndMedals();
	InitNameScrolls(SignNames, ARRAY_SIZE(SignNames));
}

bool CreatureRoom::HandOnCreature = false;

void CreatureRoom::DrawAdditional(bool reflection)
{
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = LH_SAMPLE_G_FIRECREATURECAVE_01;
	options.Follow = false;
	LHPoint pos = CPController::MovementMatrices[1].GetPos();
	options.XPos = pos.x;
	options.YPos = pos.y;
	options.ZPos = pos.z;
	options.AttachedObject = NULL;
	options.Positional = true;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = LH_SAMPLE_G_WATERCREATURECAVE_01;
	options.Follow = false;
	pos = LHPoint(CREATURE_ROOM_WATER_SOUND_X, CREATURE_ROOM_WATER_SOUND_Y, CREATURE_ROOM_WATER_SOUND_Z);
	options.XPos = pos.x;
	options.YPos = pos.y;
	options.ZPos = pos.z;
	options.AttachedObject = NULL;
	options.Positional = true;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	if (!reflection)
	{
		// BW1W120 00de0f90 BW1M119 01966f48
		static wchar_t* signTexts[] = {
			HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_11),
			HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_08),
			HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_10),
			HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TEMPLE_SCROLLS_09),
		};
		RotateNameScrolls = true;
		DrawNameScrolls(CREATURE_ROOM_NUM_NAME_SCROLLS, CREATURE_ROOM_NAME_SCROLL_FADE, -1, signTexts, NULL,
		                CREATURE_ROOM_NAME_SCROLL_SIZE, 1.0f);
		RotateNameScrolls = false;
#ifdef VERSION_BW1WCI
		bool          asleep = CreatureAsleep != false;
		LH3DCreature* creature = C3D;
		LHPoint       sun = LH3DTech::GetSun();
		LH3DTech::SetSun(CPController::MovementMatrices[1].GetPos());
		while (creature != NULL)
		{
			if (!asleep && GRand::LocalRand(CREATURE_ROOM_YAWN_CHANCE) == CREATURE_ROOM_YAWN_ROLL)
			{
				creature->StartConcurrentAction(C_CONCURRENT_YAWN);
			}
			creature->UpdateTime(min(CREATURE_ROOM_MAX_DELTA_TIME, LH3DTech::g_delta_time));
			creature->PrepareForDrawing();
			creature->DynamicShadow->SetNeedClipping(true);
			unsigned long specular = 0;
			unsigned long colour = CREATURE_ROOM_CREATURE_COLOUR;
			if (reflection)
			{
				colour = CREATURE_ROOM_REFLECTED_CREATURE_COLOUR;
			}
			ApplyCitadelColoring(colour, specular);
			creature->DynamicShadow->SetColorSpecular(colour, specular);
			special_jc_x = LHSys.mouse.Pos().x;
			special_jc_y = LHSys.mouse.Pos().y;
			creature->DrawNow();
			LH3DObject::g_last_selected_box = 0;
			int selectedX = LH3DObject::g_selected_px;
			int selectedY = LH3DObject::g_selected_py;
			LH3DObject::g_selected_px = special_jc_x;
			LH3DObject::g_selected_py = special_jc_y;
			creature->GetMesh()->BoundingBox.CheckRegionOnScreen(creature->DynamicShadow);
			LH3DObject::g_selected_px = selectedX;
			LH3DObject::g_selected_py = selectedY;
			bool32_t selected = LH3DObject::g_last_selected_box;
			if (creature != TykeC3D)
			{
				HandOnCreature = false;
				if (LH3DObject::g_b_last_on_screen && selected && creature->DynamicShadow->CheckTriangleCollide())
				{
					LHPoint pos;
					LH3DTech::Get3DPointFromScreen(LHSys.mouse.Pos(), pos, LH3DObject::g_last_distance);
					HandOnCreature = true;
					TempleRoom::HandPos = pos;
				}
			}
			if (creature == TykeC3D)
			{
				break;
			}
			creature = TykeC3D;
			asleep = false;
		}
		LH3DTech::SetSun(sun);
#else
		if (C3D != NULL)
		{
			if (!CreatureAsleep && GRand::LocalRand(CREATURE_ROOM_YAWN_CHANCE) == CREATURE_ROOM_YAWN_ROLL)
			{
				C3D->StartConcurrentAction(C_CONCURRENT_YAWN);
			}
			C3D->UpdateTime(min(CREATURE_ROOM_MAX_DELTA_TIME, LH3DTech::g_delta_time));
			C3D->PrepareForDrawing();
			C3D->DynamicShadow->SetNeedClipping(true);
			unsigned long specular = 0;
			unsigned long colour = CREATURE_ROOM_CREATURE_COLOUR;
			if (reflection)
			{
				colour = CREATURE_ROOM_REFLECTED_CREATURE_COLOUR;
			}
			ApplyCitadelColoring(colour, specular);
			LH3DPrimitive::ApplyFog(C3D->position, (LH3DColor*)&colour);
			specular = 0;
			C3D->DynamicShadow->SetColorSpecular(colour, specular);
			LHPoint sun = LH3DTech::GetSun();
			LH3DTech::SetSun(CPController::MovementMatrices[1].GetPos());
#if defined(VERSION_BW1W130)
			if (LHSystem::GloveActive)
			{
				special_jc_x = nXPos;
				special_jc_y = nYPos;
			}
			else
#endif
			{
				special_jc_x = LHSys.mouse.Pos().x;
				special_jc_y = LHSys.mouse.Pos().y;
			}
			C3D->DrawNow();
			int selectedX = LH3DObject::g_selected_px;
			int selectedY = LH3DObject::g_selected_py;
			LH3DObject::g_last_selected_box = 0;
			LH3DObject::g_selected_px = special_jc_x;
			LH3DObject::g_selected_py = special_jc_y;
			C3D->GetMesh()->BoundingBox.CheckRegionOnScreen(C3D->DynamicShadow);
			LH3DObject::g_selected_px = selectedX;
			LH3DObject::g_selected_py = selectedY;
			bool32_t selected = LH3DObject::g_last_selected_box;
			LH3DTech::SetSun(sun);
			HandOnCreature = false;
			if (LH3DObject::g_b_last_on_screen && selected && C3D->DynamicShadow->CheckTriangleCollide())
			{
				LHPoint pos;
#if defined(VERSION_BW1W130)
				if (LHSystem::GloveActive)
				{
					LH3DTech::Get3DPointFromScreen(LHCoord(nXPos, nYPos), pos, LH3DObject::g_last_distance);
				}
				else
#endif
					LH3DTech::Get3DPointFromScreen(LHSys.mouse.Pos(), pos, LH3DObject::g_last_distance);
				HandOnCreature = true;
				TempleRoom::HandPos = pos;
			}
		}
#endif
		for (int i = 0; i < CREATURE_ROOM_NUM_SPARKLES; i++)
		{
			Sparkles[i].SetOffset(CREATURE_ROOM_SPARKLE_FRAMES - 1 -
			                      (GetTickCount() / CREATURE_ROOM_SPARKLE_FRAME_TIME +
			                       i * (CREATURE_ROOM_SPARKLE_FRAMES / CREATURE_ROOM_NUM_SPARKLES)) %
			                          CREATURE_ROOM_SPARKLE_FRAMES);
			Sparkles[i].Draw();
		}
	}
	TempleRoom::DrawAdditional(reflection);
}

void CreatureRoom::MakeCreatureScrollText(bool32_t use_scroll_submesh)
{
	ClearText(CreatureScrollText);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_TITLE, 0);
	AddNewLine(CreatureScrollText);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NAME, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_AGE, 0);
	AddNewLine(CreatureScrollText);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_HEALTH, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_ALIGNMENT, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_ENERGY, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_STRENGTH, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_FATNESS, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_EXHAUSTION, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_DEHYDRATION, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_WARMTH, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_ILLNESS, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_SPELLS_RECEIVED, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_AMOUNTOFPOO, 0);
	AddNewLine(CreatureScrollText);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPEOPLEKILLED, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFANIMALSKILLED, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFCREATURESKILLED, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESFOUGHT, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESWON, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPOOS, 0);
	AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFMUSHROOMSEATEN, 0);
#ifdef VERSION_BW1WCI
	Creature* tyke = NULL;
	if (GGame::g_game->MyPlayer()->GetCreature() != NULL &&
	    GGame::g_game->MyPlayer()->GetCreature()->ConfinedCreatures.count != 0)
	{
		tyke = GGame::g_game->MyPlayer()->GetCreature()->ConfinedCreatures.GetHead();
	}
	if (tyke != NULL)
	{
		AddNewLine(CreatureScrollText);
		AddRawText(CreatureScrollText, CREATURE_ROOM_TYKE_TEXT_COLOUR);
		AddNewLine(CreatureScrollText);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NAME, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_AGE, 0, tyke);
		AddNewLine(CreatureScrollText);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_HEALTH, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_ALIGNMENT, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_ENERGY, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_STRENGTH, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_FATNESS, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_EXHAUSTION, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_DEHYDRATION, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_WARMTH, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_ILLNESS, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_SPELLS_RECEIVED, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_AMOUNTOFPOO, 0, tyke);
		AddNewLine(CreatureScrollText);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPEOPLEKILLED, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFANIMALSKILLED, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFCREATURESKILLED, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESFOUGHT, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESWON, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPOOS, 0, tyke);
		AddText(CreatureScrollText, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFMUSHROOMSEATEN, 0, tyke);
	}
#endif
	EndText(CreatureScrollText);
	if (use_scroll_submesh)
	{
		CreatureScrollNumLines = FormatTextureForScroll(CreatureScrollTexture, ScrollFont, CreatureScrollText,
		                                                CreatureScrollOffset, CreatureScrollSubMesh);
	}
	else
	{
		CreatureScrollNumLines =
			FormatTextureForScroll(CreatureScrollTexture, ScrollFont, CreatureScrollText, CreatureScrollOffset, NULL);
	}
	LH3DTexture* texture = CreatureScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreatureRoom::MakeActionsLearntScrollText(bool32_t use_scroll_submesh)
{
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	if (creature != NULL)
	{
		ClearText(FightScrollText);
		AddText(FightScrollText, HELP_TEXT_ROOM_ACTIONS_LEARNT_SCROLL_TITLE, 0);
		AddNewLine(FightScrollText);
#ifdef VERSION_BW1WCI
		for (unsigned long action = CREATURE_ACTION_KNOWN_ABOUT_BUILD; action < CREATURE_ACTION_KNOWN_ABOUT_LAST;
		     action++)
#else
		for (unsigned long action = CREATURE_ACTION_KNOWN_ABOUT_USE_FIELD; action < CREATURE_ACTION_KNOWN_ABOUT_LAST;
		     action++)
#endif
		{
			CreatureMental* mind = creature->mind;
			AddText(FightScrollText,
			        mind->ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_NORMAL, action)
			            ? HELP_TEXT_CREATURE_LESSON_LEARN_NORMAL_ACTION_01 + action
			            : HELP_TEXT_CREATURE_LESSON_HASNT_LEARN_NORMAL_ACTION_01 + action,
			        0);
			AddNewLine(FightScrollText);
		}
#ifdef VERSION_BW1WCI
		Creature* tyke = NULL;
		if (creature != NULL && creature->ConfinedCreatures.count != 0)
		{
			tyke = creature->ConfinedCreatures.GetHead();
		}
		if (tyke != NULL)
		{
			AddRawText(FightScrollText, CREATURE_ROOM_TYKE_TEXT_COLOUR);
			for (unsigned long action = CREATURE_ACTION_KNOWN_ABOUT_BUILD; action < CREATURE_ACTION_KNOWN_ABOUT_LAST;
			     action++)
			{
				CreatureMental* mind = tyke->mind;
				AddText(FightScrollText,
				        mind->ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_NORMAL, action)
				            ? HELP_TEXT_TYKE_LESSON_LEARN_NORMAL_ACTION_01 + action
				            : HELP_TEXT_TYKE_LESSON_HASNT_LEARN_NORMAL_ACTION_01 + action,
				        0);
				AddNewLine(FightScrollText);
			}
		}
#endif
		EndText(FightScrollText);
		if (use_scroll_submesh)
		{
			FightScrollNumLines = FormatTextureForScroll(FightScrollTexture, ScrollFont, FightScrollText,
			                                             FightScrollOffset, FightScrollSubMesh);
		}
		else
		{
			FightScrollNumLines =
				FormatTextureForScroll(FightScrollTexture, ScrollFont, FightScrollText, FightScrollOffset, NULL);
		}
		LH3DTexture* texture = FightScrollMaterial->texture;
		uint32_t     textureType = texture->GetType();
		if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
		{
			texture->ReloadPending = true;
		}
	}
}

void CreatureRoom::MakePersonalityScrollText(bool32_t use_scroll_submesh)
{
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	if (creature != NULL)
	{
		ClearText(LikesScrollText);
		AddText(LikesScrollText, HELP_TEXT_ROOM_LIKES_SCROLL_TITLE, 0);
		AddNewLine(LikesScrollText);
		if (creature->mind->desires.IsActivated(CREATURE_DESIRE_HUNGER))
		{
			AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_GREEDY, 0);
		}
		if (creature->mind->desires.IsActivated(CREATURE_DESIRE_TIREDNESS))
		{
			AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_LETHARGIC, 0);
		}
		if (creature->mind->desires.IsActivated(CREATURE_DESIRE_ANGER) &&
		    creature->mind->desires.GetDesire(CREATURE_DESIRE_ANGER) >
		        creature->mind->desires.GetDesire(CREATURE_DESIRE_COMPASSION))
		{
			AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_ANGRY, 0);
		}
		if (creature->mind->desires.IsActivated(CREATURE_DESIRE_COMPASSION) &&
		    creature->mind->desires.GetDesire(CREATURE_DESIRE_COMPASSION) >
		        creature->mind->desires.GetDesire(CREATURE_DESIRE_ANGER))
		{
			AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_COMPASSIONATE, 0);
		}
		if (creature->mind->desires.IsActivated(CREATURE_DESIRE_FEAR))
		{
			AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_TERRIFIED, 0);
		}
		if (creature->mind->desires.IsActivated(CREATURE_DESIRE_TO_PLAY))
		{
			AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_PLAYFUL, 0);
		}
		AddNewLine(LikesScrollText);
		float attention = creature->physical->NumGameTicksAlive != 0
		                      ? (float)creature->mind->AttitudeToPlayer.TotalNumGameTicksPlayerHasBeenWatchingMe /
		                            (float)creature->physical->NumGameTicksAlive
		                      : 0.0f;
		if (attention > 0.0f)
		{
			AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_PLAYER, 0);
		}
		AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_HOW_MUCH_ATTENTION_PLAYER_HAS_GIVEN_ME, 0);
		if (creature->mind->AttitudeToPlayer.PerceivedPlayerDesires.GetDominantDesire(creature) < NUM_CREATURE_DESIRES)
		{
			AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_PERCEIVED_PLAYER_DESIRE, 0);
		}
		AddNewLine(LikesScrollText);
#ifndef VERSION_BW1WCI
		int index = 0;
		for (LHLinkedNode<CreatureAttitudeToCreature*>* node = creature->mind->AttitudesToCreatures.GetStart();
		     node != NULL; node = node->next.Get())
		{
			CreatureAttitudeToCreature* attitude = node->payload;
			AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_START, index);
			AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_END, index);
			if (attitude->HowMuchAttentionPaidToMe > 0.0f)
			{
				AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_HOW_WELL_I_KNOW_HIM, index);
			}
			index++;
		}
		AddNewLine(LikesScrollText);
#endif
		AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CREATURES, 0);
		AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CITADELS, 0);
		AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FLOCKS, 0);
		AddText(LikesScrollText, HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FORESTS, 0);
		if (use_scroll_submesh)
		{
			LikesScrollNumLines = FormatTextureForScroll(LikesScrollTexture, ScrollFont, LikesScrollText,
			                                             LikesScrollOffset, LikesScrollSubMesh);
		}
		else
		{
			LikesScrollNumLines =
				FormatTextureForScroll(LikesScrollTexture, ScrollFont, LikesScrollText, LikesScrollOffset, NULL);
		}
		LH3DTexture* texture = LikesScrollMaterial->texture;
		uint32_t     textureType = texture->GetType();
		if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
		{
			texture->ReloadPending = true;
		}
	}
}

int CreatureRoom::SortIndex = 0;

void CreatureRoom::MakeMagicScrollText(bool32_t use_scroll_submesh)
{
	wchar_t text[10];
	char    debugText[0x800];

	MagicTotal = 0.0f;
	ClearText(MagicScrollText);
	AddText(MagicScrollText, HELP_TEXT_ROOM_MAGIC_SCROLL_TITLE, 0);
	AddNewLine(MagicScrollText);
	memset(MagicSpellStrengths, 0, sizeof(MagicSpellStrengths));
	memset(MagicSpells, SPELL_SEED_TYPE_NONE, sizeof(MagicSpells));
	if (GGame::g_game->MyPlayer()->GetCreature() != NULL)
	{
		for (int magic = MAGIC_TYPE_NONE + 1; magic < MAGIC_TYPE_LAST; magic++)
		{
			CreatureMental* mind = GGame::g_game->MyPlayer()->GetCreature()->mind;
			if (mind->ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_MAGIC, magic))
			{
				Creature::GetCreatureActionFromMagicType((MAGIC_TYPE)magic);
				float strength =
					min(1.0f,
				        (float)GGame::g_game->MyPlayer()->GetCreature()->mind->learning.NumTimesMagicActionSeen[magic] /
				            GGame::g_game->MyPlayer()->GetCreature()->NumTimesMagicActionMustBeSeenBeforeItIsLearnt(
								magic)) *
					100.0f;
				UNICODE_sprintf(text, L"%i%%", (int)strength);
				if (GMagicEffectInfo::GetInfo()[magic].LearntHelpText != 0)
				{
					AddText(MagicScrollText, GMagicEffectInfo::GetInfo()[magic].LearntHelpText, 0);
					AddRawText(MagicScrollText, text);
					AddNewLine(MagicScrollText);
					MagicTotal += strength;
					if (strength > MagicSpellStrengths[CREATURE_ROOM_NUM_MAGIC_SPELLS - 1])
					{
						MagicSpellStrengths[CREATURE_ROOM_NUM_MAGIC_SPELLS - 1] = strength;
						MagicSpells[CREATURE_ROOM_NUM_MAGIC_SPELLS - 1] = GMagicInfo::Infos[magic]->SpellSeedType;
						for (SortIndex = CREATURE_ROOM_NUM_MAGIC_SPELLS - 1; SortIndex != 0; SortIndex--)
						{
							sprintf(debugText, "Sorting %i\n", SortIndex);
							OutputDebugStringA(debugText);
							if (MagicSpellStrengths[SortIndex] > MagicSpellStrengths[SortIndex - 1])
							{
								float           swapStrength = MagicSpellStrengths[SortIndex];
								SPELL_SEED_TYPE swapSpell = MagicSpells[SortIndex];
								MagicSpellStrengths[SortIndex] = MagicSpellStrengths[SortIndex - 1];
								MagicSpells[SortIndex] = MagicSpells[SortIndex - 1];
								MagicSpellStrengths[SortIndex - 1] = swapStrength;
								MagicSpells[SortIndex - 1] = swapSpell;
							}
						}
					}
				}
			}
		}
#ifdef VERSION_BW1WCI
		if (GGame::g_game->MyPlayer()->GetCreature()->ConfinedCreatures.count > 0)
		{
			AddNewLine(MagicScrollText);
			AddRawText(MagicScrollText, CREATURE_ROOM_TYKE_TEXT_COLOUR);
			Creature* tyke = GGame::g_game->MyPlayer()->GetCreature()->ConfinedCreatures.GetStart()->payload;
			for (magic = MAGIC_TYPE_NONE + 1; magic < MAGIC_TYPE_LAST; magic++)
			{
				CreatureMental* mind = tyke->mind;
				if (mind->ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_MAGIC, magic))
				{
					Creature::GetCreatureActionFromMagicType((MAGIC_TYPE)magic);
					float strength = min(1.0f, (float)tyke->mind->learning.NumTimesMagicActionSeen[magic] /
					                               tyke->NumTimesMagicActionMustBeSeenBeforeItIsLearnt(magic)) *
					                 100.0f;
					UNICODE_sprintf(text, L"%i%%", (int)strength);
					if (GMagicEffectInfo::GetInfo()[magic].TykeLearntHelpText != 0)
					{
						AddText(MagicScrollText, GMagicEffectInfo::GetInfo()[magic].TykeLearntHelpText, 0);
						AddRawText(MagicScrollText, text);
						AddNewLine(MagicScrollText);
					}
				}
			}
		}
#endif
	}
	EndText(MagicScrollText);
	if (use_scroll_submesh)
	{
		MagicScrollNumLines = FormatTextureForScroll(MagicScrollTexture, ScrollFont, MagicScrollText, MagicScrollOffset,
		                                             MagicScrollSubMesh);
	}
	else
	{
		MagicScrollNumLines =
			FormatTextureForScroll(MagicScrollTexture, ScrollFont, MagicScrollText, MagicScrollOffset, NULL);
	}
	LH3DTexture* texture = MagicScrollMaterial->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
	MagicTotal /= MAGIC_TYPE_LAST;
}

bool32_t CreatureRoom::CreatureScrollCreatureSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREATURE_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREATURE_ROOM_SCROLL_CREATURE;
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript(CREATURE_ROOM_CREATURE_SCROLL_HELP_SCRIPT);
	}
	return true;
}

bool32_t CreatureRoom::CreatureScrollCreatureGet(CallbackData& data)
{
	// BW1W120 00de0fa4 BW1M119 016d483c
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	InnerCamera* camera = GGame::g_game->temple->ActiveRoom->camera;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = CreatureScrollOffset;
		CreatureScrollOffset -= data.ScrollAmount;
		CreatureScrollOffset = FindProperTextOffset(CreatureScrollNumLines, CreatureScrollOffset);
		if (!ScrollZoomedIn)
		{
			MakeCreatureScrollText(false);
		}
		if (CreatureScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % 6,
				                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
				                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	data.Material = CreatureScrollMaterial;
	if (data.Highlighted)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_ROOM_CREATURE_SCROLL_TITLE;
		ScrollToolTipSet = true;
	}
	SetScrollToolTip(data.Highlighted, camera->ZoomProgress == 1.0, SelectedScroll == CREATURE_ROOM_SCROLL_CREATURE);
	return true;
}

bool32_t CreatureRoom::CreatureScrollFightSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREATURE_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREATURE_ROOM_SCROLL_FIGHT;
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript(CREATURE_ROOM_FIGHT_SCROLL_HELP_SCRIPT);
	}
	return true;
}

bool32_t CreatureRoom::CreatureScrollFightGet(CallbackData& data)
{
	// BW1W120 00de0fa8 BW1M119 016d4834
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	InnerCamera* camera = GGame::g_game->temple->ActiveRoom->camera;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = FightScrollOffset;
		FightScrollOffset -= data.ScrollAmount;
		FightScrollOffset = FindProperTextOffset(FightScrollNumLines, FightScrollOffset);
		if (!ScrollZoomedIn)
		{
			MakeActionsLearntScrollText(false);
		}
		if (FightScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % 6,
				                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
				                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	data.Material = FightScrollMaterial;
	if (data.Highlighted)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_ROOM_ACTIONS_LEARNT_SCROLL_TITLE;
		ScrollToolTipSet = true;
	}
	SetScrollToolTip(data.Highlighted, camera->ZoomProgress == 1.0, SelectedScroll == CREATURE_ROOM_SCROLL_FIGHT);
	return true;
}

bool32_t CreatureRoom::CreatureScrollLikesSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREATURE_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREATURE_ROOM_SCROLL_LIKES;
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript(CREATURE_ROOM_LIKES_SCROLL_HELP_SCRIPT);
	}
	return true;
}

bool32_t CreatureRoom::CreatureScrollLikesGet(CallbackData& data)
{
	// BW1W120 00de0fac BW1M119 016d482c
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	InnerCamera* camera = GGame::g_game->temple->ActiveRoom->camera;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = LikesScrollOffset;
		LikesScrollOffset -= data.ScrollAmount;
		LikesScrollOffset = FindProperTextOffset(LikesScrollNumLines, LikesScrollOffset);
		if (!ScrollZoomedIn)
		{
			MakePersonalityScrollText(false);
		}
		if (LikesScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % 6,
				                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
				                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	data.Material = LikesScrollMaterial;
	if (data.Highlighted)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_ROOM_LIKES_SCROLL_TITLE;
		ScrollToolTipSet = true;
	}
	SetScrollToolTip(data.Highlighted, camera->ZoomProgress == 1.0, SelectedScroll == CREATURE_ROOM_SCROLL_LIKES);
	return true;
}

bool32_t CreatureRoom::CreatureScrollMagicSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREATURE_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREATURE_ROOM_SCROLL_MAGIC;
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript(CREATURE_ROOM_MAGIC_SCROLL_HELP_SCRIPT);
	}
	return true;
}

bool32_t CreatureRoom::CreatureScrollMagicGet(CallbackData& data)
{
	// BW1W120 00de0fb0 BW1M119 016d4824
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	InnerCamera* camera = GGame::g_game->temple->ActiveRoom->camera;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = MagicScrollOffset;
		MagicScrollOffset -= data.ScrollAmount;
		MagicScrollOffset = FindProperTextOffset(MagicScrollNumLines, MagicScrollOffset);
		if (!ScrollZoomedIn)
		{
			MakeMagicScrollText(false);
		}
		if (MagicScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % 6,
				                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
				                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	data.Material = MagicScrollMaterial;
	if (data.Highlighted)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_ROOM_MAGIC_SCROLL_TITLE;
		ScrollToolTipSet = true;
	}
	SetScrollToolTip(data.Highlighted, camera->ZoomProgress == 1.0, SelectedScroll == CREATURE_ROOM_SCROLL_MAGIC);
	return true;
}

void CreatureRoom::ProcessScreenShot()
{
	if (ScriptedScreenShot::g_b_fullscreen_ready == true)
	{
		LHJpeg jpeg;
		jpeg.SetFilename(ScreenShotFilename);
		jpeg.SetImageHeader(CREATURE_ROOM_SCREEN_SHOT_WIDTH, CREATURE_ROOM_SCREEN_SHOT_HEIGHT);
		jpeg.SetSourceBuffer(ScreenShotBuffer);
		jpeg.Compress();
		delete ScreenShotBuffer;
		ScreenShotBuffer = NULL;
		ScriptedScreenShot::g_b_fullscreen_ready = false;
	}
}

void CreatureRoom::TakeScreenShot(uint8_t index, wchar_t* name)
{
	ScreenShotBuffer = NEW(1837) char[CREATURE_ROOM_SCREEN_SHOT_SIZE];
	ScriptedScreenShot::Shot shot;
	shot.FullScreen = (uint8_t*)ScreenShotBuffer;
	GGame::g_game->path_creator.GetCurrentUserPath(ScreenShotFilename);
	sprintf(ScreenShotFilename, CREATURE_ROOM_SCREEN_SHOT_PATH, ScreenShotFilename, index);
	ScriptedScreenShot::Request(&shot, true, NULL, NULL);
	wcscpy(CreatureRoomScreenShots::Names[index], name);
}

bool32_t CreatureRoom::IsAvailable()
{
	if ((GGame::g_game->IsMultiplayerGame() || GGame::g_game->SkirmishGame) &&
	    GGame::g_game->MyPlayer()->GetCreature() != NULL)
	{
		return true;
	}
	if (GGame::g_game->MyPlayer()->GetCreature() != NULL && WorldRoom::RoomsAvailable)
	{
		return true;
	}
	return false;
}

void SetScrollToolTip(bool32_t highlighted, bool32_t zoomed_in, bool32_t selected)
{
	if (highlighted)
	{
		if (zoomed_in && selected)
		{
			TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
			TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_SCROLL;
			TempleRoom::ToolTipAlign = static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN);
			CreatureRoom::ScrollToolTipSet = true;
		}
	}
	else if (zoomed_in && !CreatureRoom::ScrollToolTipSet)
	{
		TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
		TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
	}
}

void CreatureRoom::Clear()
{
	memset(CreatureScrollText, 0, sizeof(CreatureScrollText));
	memset(FightScrollText, 0, sizeof(FightScrollText));
	memset(LikesScrollText, 0, sizeof(LikesScrollText));
	memset(MagicScrollText, 0, sizeof(MagicScrollText));
	CreatureScrollOffset = 0;
	FightScrollOffset = 0;
	LikesScrollOffset = 0;
	MagicScrollOffset = 0;
	ScreenShotBuffer = NULL;
	memset(ScreenShotFilename, 0, sizeof(ScreenShotFilename));
	CreatureScrollTexture = NULL;
	CreatureScrollMaterial = NULL;
	FightScrollTexture = NULL;
	FightScrollMaterial = NULL;
	LikesScrollTexture = NULL;
	LikesScrollMaterial = NULL;
	MagicScrollTexture = NULL;
	MagicScrollMaterial = NULL;
	CreatureScrollNumLines = 0;
	LikesScrollNumLines = 0;
	FightScrollNumLines = 0;
	MagicScrollNumLines = 0;
	memset(MagicSpells, 0, sizeof(MagicSpells));
	memset(MagicSpellStrengths, 0, sizeof(MagicSpellStrengths));
	MagicTotal = 0.0f;
	ScrollToolTipSet = false;
	FightScrollSubMesh = NULL;
	LikesScrollSubMesh = NULL;
	MagicScrollSubMesh = NULL;
	CreatureScrollSubMesh = NULL;
	SelectedScroll = CREATURE_ROOM_SCROLL_NONE;
	ScrollZoomedIn = false;
}

wchar_t       CreatureRoom::CreatureScrollText[CREATURE_ROOM_SCROLL_TEXT_SIZE];
unsigned long CreatureRoom::CreatureScrollNumLines;
wchar_t       CreatureRoom::FightScrollText[CREATURE_ROOM_SCROLL_TEXT_SIZE];
unsigned long CreatureRoom::FightScrollNumLines;
wchar_t       CreatureRoom::LikesScrollText[CREATURE_ROOM_SCROLL_TEXT_SIZE];
unsigned long CreatureRoom::LikesScrollNumLines;
wchar_t       CreatureRoom::MagicScrollText[CREATURE_ROOM_SCROLL_TEXT_SIZE];
unsigned long CreatureRoom::MagicScrollNumLines;
long          CreatureRoom::CreatureScrollOffset = 0;
long          CreatureRoom::FightScrollOffset = 0;
long          CreatureRoom::LikesScrollOffset = 0;
long          CreatureRoom::MagicScrollOffset = 0;
char          CreatureRoom::ScreenShotFilename[MAX_PATH];
char*         CreatureRoom::ScreenShotBuffer = NULL;
LH3DTexture*  CreatureRoom::CreatureScrollTexture = NULL;
LH3DMaterial* CreatureRoom::CreatureScrollMaterial = NULL;
LH3DTexture*  CreatureRoom::FightScrollTexture = NULL;
LH3DMaterial* CreatureRoom::FightScrollMaterial = NULL;
LH3DTexture*  CreatureRoom::LikesScrollTexture = NULL;
LH3DMaterial* CreatureRoom::LikesScrollMaterial = NULL;
LH3DTexture*  CreatureRoom::MagicScrollTexture = NULL;
LH3DMaterial* CreatureRoom::MagicScrollMaterial = NULL;

SPELL_SEED_TYPE CreatureRoom::MagicSpells[CREATURE_ROOM_NUM_MAGIC_SPELLS];
float           CreatureRoom::MagicSpellStrengths[CREATURE_ROOM_NUM_MAGIC_SPELLS];
float           CreatureRoom::MagicTotal = 0.0f;

bool32_t CreatureRoom::ScrollToolTipSet = false;

SubmeshName* CreatureRoom::FightScrollSubMesh = NULL;
SubmeshName* CreatureRoom::LikesScrollSubMesh = NULL;
SubmeshName* CreatureRoom::MagicScrollSubMesh = NULL;
SubmeshName* CreatureRoom::CreatureScrollSubMesh = NULL;

CREATURE_ROOM_SCROLL CreatureRoom::SelectedScroll = CREATURE_ROOM_SCROLL_NONE;
bool32_t             CreatureRoom::ScrollZoomedIn = false;

wchar_t CreatureRoomScreenShots::Names[CREATURE_ROOM_NUM_SCREEN_SHOTS][250] = {0};
