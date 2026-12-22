#include "PlaceSupport.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/LH3DLine.h> /* For LH3DLine::AddLine */
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::ProjectPoint */
#include <Lionhead/LH3DLib/development/LH3DText.h> /* For struct GatheringText */
#include <Lionhead/LH3DLib/development/LHPoint.h>  /* For struct LHPoint */
#include <Lionhead/LH3DLib/development/LHRegion.h> /* For struct LHRegion */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>        /* For LHSys::TheSystem */

#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include <Lionhead/LH3DLib/development/RPHolder.h>
#include "EditorIconBase.h" /* For EditorIconBase::DrawBox */
#include "Game.h"           /* For GGame::g_game */
#include "MapCoords.h"      /* For struct MapCoords */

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

void ShowLine::TextLine(SHOW_LINE line, const MapCoords& pos, char* text, float height, LH3DColor* color)
{
	if (GetItems()[line].Show && Font != NULL)
	{
		LHPoint point = pos.GetLHPoint();
		point.y += height;
		int   x;
		int   y;
		float depth;
		if (LH3DTech::ProjectPoint(&point, &x, &y, &depth) == 2)
		{
			LHPoint from((float)x, (float)y, depth);
			LHPoint to = from;
			to.y -= height;
			LH3DColor lineColor = color != NULL ? *color : GetColor(line);
			LH3DLine::AddLine(from, to, &lineColor, NULL);
			float    size = LHSys::TheSystem.screen.Height() * 0.02f;
			float    width = Font->GetStringWidth(text, strlen(text), size);
			LHRegion region;
			region.Set(x, y, width, size);
			LH3DColor boxColor(0xff - lineColor.GetR(), 0xff - lineColor.GetG(), 0xff - lineColor.GetB());
			EditorIconBase::DrawBox(&region, &boxColor, 0xff, false);
			Font->DrawTextRaw(CHAR2WCHAR(text), strlen(text), (float)x, (float)y, depth, size, &lineColor, false, NULL,
			                  0.0f, 4096.0f);
		}
	}
}

void ShowLine::Line(SHOW_LINE line, const MapCoords& from, const MapCoords& to, float height)
{
	if (GetItems()[line].Show)
	{
		LHPoint start = from.GetLHPoint();
		LHPoint end = to.GetLHPoint();
		start.y += height;
		end.y += height;
		LH3DLine::AddLine(start, end, &GetColor(line), NULL);
	}
}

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
