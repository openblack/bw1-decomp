#include "PlaceSupport.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DLine.h>   /* For LH3DLine::AddLine */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For LH3DTech::ProjectPoint */
#include <Lionhead/LH3DLib/development/LH3DText.h>   /* For struct GatheringText */
#include <Lionhead/LH3DLib/development/LHPoint.h>    /* For struct LHPoint */
#include <Lionhead/LH3DLib/development/LHRegion.h>   /* For struct LHRegion */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>          /* For LHSys */

#include "EditorIconBase.h"  /* For EditorIconBase::DrawBox */
#include "Game.h"            /* For GGame::g_game */
#include "Interface.h"       /* For GInterface::GetStatus */
#include "InterfaceStatus.h" /* For GInterfaceStatus::GetHandPos */
#include "Landscape.h"       /* For GLandscape::ConvertLandscapePointToMapCoord */
#include "MapCoords.h"       /* For struct MapCoords */

// BW1W120 00d47844 BW1M119 null
static LH3DColor PlaceRegionColor(0x7c, 0x2b, 0x40);

#ifndef VERSION_BW1W100
bool PlaceRegion::Process(const MapCoords& pos, bool32_t clicked, bool32_t cancelled)
{
	if (cancelled)
	{
		Dragging = false;
		return false;
	}
	if (Dragging)
	{
		End = pos.GetLHPoint();
		if (clicked)
		{
			Dragging = false;
			return true;
		}
	}
	else if (clicked)
	{
		Start = pos.GetLHPoint();
		Dragging = true;
	}
	return false;
}

void PlaceRegion::Draw()
{
	if (Dragging)
	{
		DrawBox(GetMin(), GetWidth(), GetDepth(), &Color);
	}
}

void PlaceRegion::ForEachPos(bool32_t(__cdecl* callback)(const MapCoords& pos), float step)
{
	LHPoint from = GetMin();
	LHPoint to = GetMax();
	LHPoint point(from);
	point.y = 0.0f;
	for (; point.x < to.x; point.x += step)
	{
		for (point.z = from.z; point.z < to.z; point.z += step)
		{
			MapCoords pos(point);
			if (!callback(pos))
			{
				return;
			}
		}
	}
}

// BW1W120 inlined BW1M119 inlined
inline void MoveToSeaLevel(LHPoint& point)
{
	LH3DIsland::GetAltitude(point);
	point.y = 0.0f;
}

LHPoint PlaceRegion::GetMin()
{
	LHPoint point;
	point.x = min(Start.x, End.x);
	point.z = min(Start.z, End.z);
	MoveToSeaLevel(point);
	return point;
}

LHPoint PlaceRegion::GetMax()
{
	LHPoint point;
	point.x = max(Start.x, End.x);
	point.z = max(Start.z, End.z);
	MoveToSeaLevel(point);
	return point;
}

MapCoords PlaceRegion::GetMinCoords()
{
	MapCoords coords;
	GLandscape::ConvertLandscapePointToMapCoord(GetMin(), coords);
	return coords;
}

MapCoords PlaceRegion::GetMaxCoords()
{
	MapCoords coords;
	GLandscape::ConvertLandscapePointToMapCoord(GetMax(), coords);
	return coords;
}

float PlaceRegion::GetWidth()
{
	return GetMax().x - GetMin().x;
}

float PlaceRegion::GetDepth()
{
	return GetMax().z - GetMin().z;
}

bool PlaceRegion::Contains(const MapCoords& pos)
{
	LHPoint from = GetMin();
	LHPoint to = GetMax();
	LHPoint point = pos.GetLHPoint();
	if (point.x >= from.x && point.x < to.x && point.z >= from.z && point.z < to.z)
	{
		return true;
	}
	return false;
}

void PlaceRegion::DrawBox(const LHPoint& corner, float width, float depth, LH3DColor* color)
{
	float   stepX = width > 0.0f ? PLACE_REGION_LINE_STEP : -PLACE_REGION_LINE_STEP;
	float   stepZ = depth > 0.0f ? PLACE_REGION_LINE_STEP : -PLACE_REGION_LINE_STEP;
	LHPoint base = corner;
	base.Add(0.0f, LH3DIsland::GetAltitude(base), 0.0f);
	LHPoint top = base;
	top.Add(0.0f, PLACE_REGION_POST_HEIGHT, 0.0f);
	LH3DLine::AddLine(base, top, color, NULL);
	base.Set(base.x + width, base.y, base.z + depth);
	top = base;
	top.Add(0.0f, PLACE_REGION_POST_HEIGHT, 0.0f);
	LH3DLine::AddLine(base, top, color, NULL);
	if (width != 0.0f || depth != 0.0f)
	{
		base = corner;
		top = corner;
		top.Set(base.x + width, top.y, base.z + depth);
		for (float height = 0.0f; height < PLACE_REGION_OUTLINE_HEIGHT; height += PLACE_REGION_OUTLINE_SPACING)
		{
			base.y = height;
			top.y = height;
			DrawLine(base, base.x + width, base.z, stepX, 0.0f, height, color);
			DrawLine(base, base.x, base.z + depth, 0.0f, stepZ, height, color);
			DrawLine(top, top.x - width, top.z, -stepX, 0.0f, height, color);
			DrawLine(top, top.x, top.z - depth, 0.0f, -stepZ, height, color);
		}
	}
}

void PlaceRegion::DrawLine(const LHPoint& from, float to_x, float to_z, float step_x, float step_z, float height,
                           LH3DColor* color)
{
	LHPoint previous = from;
	previous.y = LH3DIsland::GetAltitude(previous) + height;
	float x = previous.X();
	float z = previous.Z();
	while ((x != to_x || step_x == 0.0f) && (z != to_z || step_z == 0.0f))
	{
		x = step_x < 0.0 ? max(x + step_x, to_x) : min(x + step_x, to_x);
		z = step_z < 0.0 ? max(z + step_z, to_z) : min(z + step_z, to_z);
		LHPoint next(x, height, z);
		next.y = LH3DIsland::GetAltitude(next) + height;
		LH3DLine::AddLine(previous, next, color, NULL);
		previous = next;
	}
}
#endif

GatheringText* ShowLine::Font;

ShowLine::ShowLineItem ShowLine::Items[SHOW_LINE_LAST] = {
	ShowLineItem(LH3DColor(0xff, 0xff, 0xff), "SHOW START POS:", true, false),                //
	ShowLineItem(LH3DColor(0x80, 0x00, 0x80), "SHOW TOWN:", true, false),                     //
	ShowLineItem(LH3DColor(0xff, 0x00, 0xff), "SHOW SELECTED TOWN:", true, false),            //
	ShowLineItem(LH3DColor(0xff, 0x00, 0x00), "SHOW PAINT LINE:", true, false),               //
	ShowLineItem(LH3DColor(0xff, 0x00, 0x00), "SHOW CLIMATE:", true, false),                  //
	ShowLineItem(LH3DColor(0x00, 0x80, 0x00), "SHOW FOREST:", false, false),                  //
	ShowLineItem(LH3DColor(0x00, 0x80, 0x00), "SHOW TREE:", true, false),                     //
	ShowLineItem(LH3DColor(0x00, 0x00, 0x80), "SHOW INFLULENCE:", true, false),               //
	ShowLineItem(LH3DColor(0x00, 0x00, 0x00), "SHOW ARENA:", true, false),                    //
	ShowLineItem(LH3DColor(0xff, 0xff, 0xff), "SHOW PLANNED:", true, false),                  //
	ShowLineItem(LH3DColor(0x42, 0x37, 0xff), "SHOW ARTIFACT:", true, false),                 //
	ShowLineItem(LH3DColor(0xff, 0xff, 0x37), "SHOW DEBUG:", false, false),                   //
	ShowLineItem(LH3DColor(0xff, 0x00, 0xff), "SHOW FOOTPATHS:", false, false),               //
	ShowLineItem(LH3DColor(0x00, 0xff, 0x00), "SHOW SELECTED FOREST:", true, false),          //
	ShowLineItem(LH3DColor(0x00, 0x00, 0x00), "SHOW FOOTBALL DEBUG:", true, false),           //
	ShowLineItem(LH3DColor(0x19, 0x19, 0x19), "SHOW VILLAGER VISION:", false, false),         //
	ShowLineItem(LH3DColor(0x7d, 0x19, 0x7d), "SHOW SPELL DISPENSER:", true, false),          //
	ShowLineItem(LH3DColor(0xff, 0xff, 0xff), "SHOW WORSHIP SITE POINTS:", false, false),     //
	ShowLineItem(LH3DColor(0x37, 0x37, 0x37), "Town Percent At Worship Site:", false, false), //
};

#ifndef VERSION_BW1W100
ShowLine::ShowLine() {}

void ShowLine::Init()
{
	Font = GatheringText::gamefont[GAME_FONT_DEFAULT];
}

void ShowLine::Line(SHOW_LINE line, const MapCoords& pos, float height)
{
	if (GetItems()[line].Show)
	{
		LHPoint start;
		LHPoint end;
		end = start = pos.GetLHPoint();
		start.Add(0.0f, height, 0.0f);
		LH3DLine::AddLine(start, end, &GetColor(line), NULL);
	}
}
#endif

void ShowLine::Line(SHOW_LINE line, const MapCoords& from, const MapCoords& to, float value, float height)
{
	if (GetItems()[line].Show)
	{
		Line(line, from, to, height);
		char text[100];
		sprintf(text, "%.2f", value);
		TextLine(line, to, text, 10.0f, NULL);
	}
}

void ShowLine::Line(SHOW_LINE line, const MapCoords& from, const MapCoords& to, float height)
{
	if (GetItems()[line].Show)
	{
		LHPoint start = from.GetLHPoint();
		LHPoint end = to.GetLHPoint();
		start.Add(0.0f, height, 0.0f);
		end.Add(0.0f, height, 0.0f);
		LH3DLine::AddLine(start, end, &GetColor(line), NULL);
	}
}

#ifndef VERSION_BW1W100
void ShowLine::Circle(SHOW_LINE line, const MapCoords& pos, float radius)
{
	if (GetItems()[line].Show)
	{
		pos.DrawCircle(radius, (unsigned long)(radius * SHOWN_CIRCLE_SEGMENTS_PER_METRE), &GetColor(line),
		               SHOWN_CIRCLE_HEIGHT);
	}
}
#endif

void ShowLine::TextLine(SHOW_LINE line, const MapCoords& pos, char* text, float height, LH3DColor* color)
{
	if (GetItems()[line].Show && Font != NULL)
	{
		LHPoint point = pos.GetLHPoint();
		point.Add(0.0f, height, 0.0f);
		int   x;
		int   y;
		float depth;
		if (LH3DTech::ProjectPoint(&point, &x, &y, &depth) == 2)
		{
			LHPoint from((float)x, (float)y, depth);
			LHPoint to = from;
			to.Add(0.0f, -height, 0.0f);
			LH3DColor lineColor = color != NULL ? *color : GetColor(line);
			LH3DLine::AddLine(from, to, &lineColor, NULL);
			float    size = LHSys.screen.Height() * 0.02f;
			float    width = Font->GetStringWidth(text, strlen(text), size);
			LHRegion region;
			region.Set(x, y, width, size);
			LH3DColor boxColor(0xff - lineColor.GetR(), 0xff - lineColor.GetG(), 0xff - lineColor.GetB());
			EditorIconBase::DrawBox(&region, &boxColor, 0xff, false);
			float          textY = (float)y;
			float          textX = (float)x;
			int            length = strlen(text);
			GatheringText* font = Font;
			font->DrawTextRaw(CHAR2WCHAR(text), length, textX, textY, depth, size, &lineColor, false, NULL, 0.0f,
			                  4096.0f);
		}
	}
}

#ifndef VERSION_BW1W100
void ShowLine::ShowMapCell(SHOW_LINE line, const MapCoords& pos)
{
	if (GetItems()[line].Show)
	{
		pos.ShowMapCell(&GetColor(line));
	}
}

void ShowLine::LineFromHand(SHOW_LINE line, const MapCoords& pos)
{
	if (GetItems()[line].Show)
	{
		LHPoint start = GGame::g_game->MyInterface()->GetStatus()->GetHandPos();
		LHPoint end = pos.GetLHPoint();
		start.Add(0.0f, HAND_LINE_START_HEIGHT, 0.0f);
		LH3DLine::AddLine(start, end, &GetColor(line), NULL);
	}
}
#endif

LH3DColor ShowLine::GetColor(SHOW_LINE line)
{
	if (GetItems()[line].Flash && GGame::g_game->data.RealGameTurn % 10 > 4)
	{
		LH3DColor color;
		color.Set(0xff, 0xff - GetItems()[line].Color.GetR(), 0xff - GetItems()[line].Color.GetG(),
		          0xff - GetItems()[line].Color.GetB());
		return color;
	}
	return GetItems()[line].Color;
}
