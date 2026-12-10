#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "CreatureRoom.h"

#include <math.h>    /* For fabs */
#include <string.h>  /* For strcpy */
#include <wchar.h>   /* For wcscpy */
#include <windows.h> /* For GetTickCount */

#include <chlasm/CreatureSpec.h>  /* For C_STATIC_SIT, C_STATIC_SLEEP */
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT */

#include <Lionhead/LH3DLib/development/LH3DColor.h>         /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For LH3D_MATERIAL_ENV_MAP_ADDITIVE */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For TWO_PI, heading_from_direction_vector */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>     /* For struct LH3DPrimitive */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For LH3D_2ND_TEX_MODE */
#include <Lionhead/LH3DLib/development/LH3DSmoke.h>         /* For struct LH3DSmoke */
#include <Lionhead/LH3DLib/development/LH3DStaticObject.h>  /* For class LH3DStaticObject */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DTechHelpers.h>   /* For SetGameTimeInc */
#include <Lionhead/LH3DLib/development/LHMatrix.h>          /* For struct LHMatrix */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For struct LHSys */

#include "alexmfc.h"                 /* For class SetupThing, struct SetupBox */
#include "CitadelPeople.h"           /* For class CPController */
#include "Creature3D.h"              /* For class LH3DCreature */
#include "CreatureCitadel.h"         /* For class CreatureCitadel */
#include "CreatureRoomCamera.h"      /* For class CreatureRoomCamera */
#include "CreatureRoomScreenShots.h" /* For struct CreatureRoomScreenShots */
#include "DialogBoxBase.h"           /* For class DialogBoxBase */
#include "FrontEnd.h"                /* For class FrontEnd */
#include "Game.h"                    /* For class GGame */
#include "GJUtils.h"                 /* For class GJUtils */
#include "HelpText.h"                /* For struct HelpTextDataBase */
#include "Rand.h"                    /* For class GRand */
#include "SpellSeedGraphic.h"        /* For class SpellSeedGraphic */
#include "TattooEditor.h"            /* For class TattooEditor */
#include "Temple.h"                  /* For struct Temple */

#include "ColourConstants.h"   /* For White */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "HalfLifeConstants.h" /* For OneOverLogHalf */

LHPoint CreatureRoom::CameraPosition;
LHPoint CreatureRoom::CameraFocus;

bool32_t             CreatureRoom::ScrollToolTipSet;
CREATURE_ROOM_SCROLL CreatureRoom::SelectedScroll;
bool32_t             CreatureRoom::ScrollZoomedIn;

wchar_t CreatureRoomScreenShots::Names[CREATURE_ROOM_NUM_SCREEN_SHOTS][250];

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
	if (camera->HighlightedDoor == 0 && People == NULL)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_41;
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
		                             CREATURE_ROOM_SMOKE_Y - GRand::LocalFloatRand(CREATURE_ROOM_SMOKE_Y_SPREAD),
		                             GRand::LocalFloatRand(CREATURE_ROOM_SMOKE_Z_SPREAD) + CREATURE_ROOM_SMOKE_Z -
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
	static bool         turnPending = false;
	static float        heading = 0.0f;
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
		if (!GGame::g_game->IsMultiplayerGame() || !GGame::g_game->GameOver)
		{
			FrontEnd::TattooDialog->Show();
			FrontEnd::TattooDialog->SetC3D(C3D);
			FrontEnd::TattooDialog->UpdateC3D();
			FrontEnd::TattooDialog->DrawC3D();
		}
		LHPoint look;
		LH3DTech::Get3DPointFromScreen(LHSys::TheSystem.mouse.Pos(), look, CREATURE_ROOM_LOOK_DISTANCE);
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
		if (FrontEnd::TattooDialog->setup_box == SetupBox::CurrentActiveBox)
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
	static int   lastScroll = CREATURE_ROOM_SCROLL_NONE;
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
				MakeCreatureScrollText(0);
				break;
			case CREATURE_ROOM_SCROLL_LIKES:
				MakePersonalityScrollText(0);
				break;
			case CREATURE_ROOM_SCROLL_FIGHT:
				MakeActionsLearntScrollText(0);
				break;
			case CREATURE_ROOM_SCROLL_MAGIC:
				MakeMagicScrollText(0);
				break;
			}
		}
		switch (SelectedScroll)
		{
		case CREATURE_ROOM_SCROLL_CREATURE:
			MakeCreatureScrollText(1);
			if (activeCamera->ZoomProgress <= CREATURE_ROOM_SCROLL_ZOOM)
			{
				MakeCreatureScrollText(0);
				SelectedScroll = CREATURE_ROOM_SCROLL_NONE;
				ScrollZoomedIn = false;
			}
			break;
		case CREATURE_ROOM_SCROLL_LIKES:
			MakePersonalityScrollText(1);
			if (activeCamera->ZoomProgress <= CREATURE_ROOM_SCROLL_ZOOM)
			{
				MakePersonalityScrollText(0);
				SelectedScroll = CREATURE_ROOM_SCROLL_NONE;
				ScrollZoomedIn = false;
			}
			break;
		case CREATURE_ROOM_SCROLL_FIGHT:
			MakeActionsLearntScrollText(1);
			if (activeCamera->ZoomProgress <= CREATURE_ROOM_SCROLL_ZOOM)
			{
				MakeActionsLearntScrollText(0);
				SelectedScroll = CREATURE_ROOM_SCROLL_NONE;
				ScrollZoomedIn = false;
			}
			break;
		case CREATURE_ROOM_SCROLL_MAGIC:
			MakeMagicScrollText(1);
			if (activeCamera->ZoomProgress <= CREATURE_ROOM_SCROLL_ZOOM)
			{
				MakeMagicScrollText(0);
				SelectedScroll = CREATURE_ROOM_SCROLL_NONE;
				ScrollZoomedIn = false;
			}
			break;
		}
		lastScroll = SelectedScroll;
	}

	SetGameTimeInc(gameTimeInc);
}
