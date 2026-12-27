#ifdef VERSION_BW1WCI
class Prss;
class EditorHug;
#else
class EditorHug;
class Prss;
#endif

#include "EditorHug.h"

#include <windows.h>

#include <Lionhead/LH3DLib/development/Font.h>       /* For Fonts */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::RayCastFrom2DPoint */
#include <Lionhead/LH3DLib/development/LH3DLine.h>   /* For LH3DLine */
#include <Lionhead/LH3DLib/development/LH3DMenu.h>   /* For BMan_Check */
#include <Lionhead/LH3DLib/development/LHPoint.h>    /* For struct LHPoint, struct Point2D */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>          /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For operator new(size_t, const char*, uint32_t) */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>         /* For LHSPrintf */

#ifdef VERSION_BW1W100
#include "GameTimeConstants.h"
#include "ColourConstants.h"
#endif
#include "Game.h"
#include "Landscape.h"
#include <Lionhead/LH3DLib/development/RPHolder.h>
#include "MobileWallHug.h"
#include "Villager.h"
#include "VillagerInfo.h"

// BW1W120 0060c180 BW1M119 null
void MapCoordsToPoint2D(Point2D& point, const MapCoords& coords);

std::map<MapCoords, int> EditorHug::DebugCells;

#ifndef VERSION_BW1W100
EditorHug* EditorHug::Create(Prss* parent)
{
	EditorHug* hug = NEW(23) EditorHug;
	hug->FootpathCount = 0;
	hug->MovingCount = 0;
	for (Living* living = GGame::g_game->GameLists.LivingList.Get(); living != NULL; living = living->next.Get())
	{
		Villager* villager = dynamic_cast<Villager*>(living);
		if (villager != NULL)
		{
			uint8_t state = villager->action.GetState(LIVING_ACTION_INDEX_TOP);
			if (state == VILLAGER_STATE_MOVE_TO_POS || state == VILLAGER_STATE_MOVE_ON_PATH)
			{
				hug->MovingCount++;
				if (villager->GetMoveState() == MOVE_TO_STATES_STEP_THROUGH)
				{
					hug->FootpathCount++;
				}
			}
		}
	}
	hug->Parent = parent;
	hug->Sub = NULL;
	hug->Active = true;
	setfocus(hug);
	return hug;
}

Prss* EditorHug::ProcessTurn()
{
	if (!Active)
	{
		delete this;
		return NULL;
	}
	ProcessSubProcess();
	return this;
}

void EditorHug::Display()
{
	if (Sub == NULL)
	{
		LH3DVideo::Col foreground;
		foreground.r = 0xff;
		foreground.g = 0xff;
		foreground.b = 0x00;
		foreground.a = 0x00;
		LH3DVideo::Col background;
		background.r = 0x00;
		background.g = 0x00;
		background.b = 0x00;
		background.a = 0x00;
		Fonts[FONT_SIZE_MEDIUM].Mess(LHSPrintf("Of %d moving, %d footpath", MovingCount, FootpathCount), 0, 0,
		                             &foreground, &background, FONT_NO_CURSOR);
		for (std::map<MapCoords, int>::iterator cell = DebugCells.begin(); cell != DebugCells.end(); cell++)
		{
			Point2D point;
			MapCoordsToPoint2D(point, cell->first);
		}
		Point2D last;
		MapCoordsToPoint2D(last, *Path.begin());
		for (std::list<MapCoords>::const_iterator step = Path.begin(); step != Path.end(); ++step)
		{
			Point2D point;
			MapCoordsToPoint2D(point, *step);
			last = point;
		}
		if (Path.end() != Path.begin())
		{
			LHPoint bottom;
			GLandscape::ConvertMapCoordToLandscapePoint(Path.back(), bottom);
			LHPoint top;
			top = bottom;
			top.y += EDITOR_HUG_PATH_MARKER_HEIGHT;
			LH3DColor white(0xff, 0xff, 0xff, LH3D_COLOR_OPAQUE);
			LH3DLine::AddLine(bottom, top, &white, &white);
		}
	}
	else
	{
		DisplaySubProcess();
	}
}

void EditorHug::PrssMouse(MouseInput* input)
{
	if (input->Button && !BMan_Check(this, input->Pos.x, input->Pos.y, input->Button))
	{
		LHCoord mouse = LHSystem::GetMouse().Pos();
		Point2D hit;
		if (LH3DIsland::RayCastFrom2DPoint(mouse, &hit.x, &hit.y, false, 0.0f))
		{
			if (input->Button == LH_MOUSE_BUTTON_LEFT_DOWN)
			{
				GLandscape::ConvertLandscapePointToMapCoord(LHPoint(hit.x, 0.0f, hit.y), Start);
				return;
			}
			GLandscape::ConvertLandscapePointToMapCoord(LHPoint(hit.x, 0.0f, hit.y), Goal);
			Path.clear();
			Villager* villager = Villager::Create(Start, GVillagerInfo::InfoList, EDITOR_HUG_VILLAGER_AGE, false);
			villager->circle_hug_info.SetObjectPtr(NULL, NULL, false);
			villager->SetupMobileMoveToPos(Goal, MOVE_TO_STATES_LINEAR);
			villager->speed = EDITOR_HUG_VILLAGER_SPEED;
			Path.push_back(villager->Pos);
			int count = EDITOR_HUG_MAX_STEPS;
			while (villager->MoveTo() != MOVE_TO_STATES_REACHED_DESTINATION && count-- > 0)
			{
				Path.push_back(villager->Pos);
				DoWallHuggerLookahead();
			}
			Path.push_back(villager->Pos);
			villager->ToBeDeleted(false);
		}
	}
}

void EditorHug::ClickFunction(int id, int button, int data) {}
#endif
