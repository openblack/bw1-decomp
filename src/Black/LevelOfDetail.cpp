#include "LevelOfDetail.h"

#include <windows.h> /* For LHSystem.h */

#include <Lionhead/LH3DLib/development/Font.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMenu.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLog/ver4.0/LHRegistry.h>

#include "ControlHand.h"
#include "Game.h"
#include "Interface.h"

#define BWSETUP_REGISTRY_KEY "Software\\Lionhead Studios Ltd\\Black & White\\BWSetup"

LevelOfDetail* LevelOfDetail::Create(Prss* parent)
{
	LevelOfDetail* lod = NEW(36) LevelOfDetail;
	lod->Parent = parent;
	lod->Sub = NULL;
	lod->Active = true;
	setfocus(lod);
	GGame::g_game->MyInterface()->GetRenderHand()->SetEditorControl(true);
	return lod;
}

Prss* LevelOfDetail::ProcessTurn()
{
	if (!Active)
	{
		RegistrySetULong(BWSETUP_REGISTRY_KEY, "LevelOfDetail",
		                 FloatToInt(LH3DTech::g_level_of_detail * LEVEL_OF_DETAIL_REGISTRY_UNITS));
		GGame::g_game->MyInterface()->GetRenderHand()->Show(true);
		delete this;
		return NULL;
	}
	return this;
}

void LevelOfDetail::Display()
{
	if (LHSystem::GetScreen().Lock(0))
	{
		return;
	}
	int   centreX = LHSystem::GetScreen().Width() / 2;
	int   y = LHSystem::GetScreen().Height() / 2 - LEVEL_OF_DETAIL_TITLE_OFFSET_Y;
	char* title = "level of detail";
	centred_box((int)(LHSystem::GetScreen().Width() * LEVEL_OF_DETAIL_BOX_WIDTH_SCALE), LEVEL_OF_DETAIL_BOX_HEIGHT);
	int titleWidth = Fonts[FONT_SIZE_MEDIUM].Length(title);
	Fonts[FONT_SIZE_MEDIUM].Mess(title, centreX - (titleWidth >> 1), y, &blue, &grey, FONT_NO_CURSOR);
	y += LEVEL_OF_DETAIL_TITLE_HEIGHT;
	int halfWidth = (int)(LHSystem::GetScreen().Width() * LEVEL_OF_DETAIL_SLIDER_WIDTH_SCALE) / 2;
	int bottom = y + LEVEL_OF_DETAIL_SLIDER_HEIGHT;
	draw_box(centreX - halfWidth, y, centreX + halfWidth, bottom, &grey);
	halfWidth -= LEVEL_OF_DETAIL_SLIDER_MARGIN;
	float sliderTravelHalfWidth;
	int   x =
		FloatToInt((sliderTravelHalfWidth = (float)halfWidth) * LH3DTech::g_level_of_detail * 2) - halfWidth + centreX;
	draw_box(x - LEVEL_OF_DETAIL_SLIDER_HANDLE_HALF_WIDTH, y + 1, x + LEVEL_OF_DETAIL_SLIDER_HANDLE_HALF_WIDTH,
	         bottom - 1, &blue);
	LHSystem::GetScreen().Unlock();
	if (LHSystem::GetMouse().Buttons & LH_MOUSE_BUTTON_LEFT_DOWN)
	{
		if (Dragging)
		{
			float detail =
				(float)(LHSystem::GetMouse().Pos().x - DragStartX) / (sliderTravelHalfWidth * 2) + DragStartDetail;
			if (detail > 0.0f)
			{
				if (detail < 1.0f)
				{
					LH3DTech::g_level_of_detail = detail;
				}
				else
				{
					LH3DTech::g_level_of_detail = 1.0f;
				}
			}
			else
			{
				LH3DTech::g_level_of_detail = 0.0f;
			}
		}
		else
		{
			Dragging = true;
			DragStartDetail = LH3DTech::g_level_of_detail;
			DragStartX = LHSystem::GetMouse().Pos().x;
		}
	}
	else
	{
		Dragging = false;
	}
}

void LevelOfDetail::PrssKey(LH_KEY key, uint16_t modifier)
{
	Terminate();
}

void LevelOfDetail::ClickFunction(int id, int button, int data) {}
