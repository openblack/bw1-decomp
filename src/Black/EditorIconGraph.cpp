#include "CellSize.h" /* For CellSize */
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "EditorIconGraph.h"

#include <math.h>  /* For sqrt */
#include <stdio.h> /* For sprintf */

#include <Lionhead/LHLib/ver5.0/LHPixel16Inline.h> /* For LHPixel16::Set */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>        /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */

LHLinkedList<EditorIconGraph*> EditorIconGraph::Graphs;
bool32_t                       EditorIconGraph::Dirty;

EditorIconGraph::EditorIconGraph(LHRegion* region, const char* text, float min_value, float max_value, uint32_t columns,
                                 uint32_t series, uint32_t* samples_per_column)
	: EditorIconShow(*region, NULL, 0, NULL, NULL, NULL, NULL)
{
	SamplesPerColumn = samples_per_column;
	HasMarker = false;
	GraphRegion = *region;
	Series = series;
	Flags |= EDITOR_ICON_FLAG_CONSTANT_TEXT;
	SetText(text);
	MinValue = min_value;
	MaxValue = max_value;
	Columns = columns;
	UsedColumns = 0;
	History = NEW(27) float[Series * Columns];
	Accumulator = NEW(28) float[Series];
	SampleCount = 0;
	Changed = false;
	Toggled = false;
	Graphs.Add(this);
	ActiveColor.Set(LH3D_COLOR_OPAQUE, 0x19, 0x19, 0x19);
	Colors[EDITOR_ICON_GRAPH_COLOR_RED].Set(LH3D_COLOR_OPAQUE, 0xff, 0x00, 0x00);
	Colors[EDITOR_ICON_GRAPH_COLOR_GREEN].Set(LH3D_COLOR_OPAQUE, 0x00, 0xff, 0x00);
	Colors[EDITOR_ICON_GRAPH_COLOR_BLUE].Set(LH3D_COLOR_OPAQUE, 0x00, 0x00, 0xff);
	Colors[EDITOR_ICON_GRAPH_COLOR_MAGENTA].Set(LH3D_COLOR_OPAQUE, 0xff, 0x00, 0xff);
	Colors[EDITOR_ICON_GRAPH_COLOR_MARKER].Set(LH3D_COLOR_OPAQUE, 0x80, 0x80, 0x80);
	for (uint32_t i = 0; i < Series; i++)
	{
		History[i * Columns] = 0;
		Accumulator[i] = 0;
	}
}

LHRegion* EditorIconGraph::GetRegion()
{
	return &GraphRegion;
}

EditorIconGraph::~EditorIconGraph()
{
	delete History;
	delete Accumulator;
	Graphs.Remove(this);
}

bool32_t EditorIconGraph::Process()
{
	Changed = true;
	Dirty = true;
	return false;
}

void EditorIconGraph::Draw(bool32_t parent_active)
{
	Changed = true;
	Dirty = true;
}

static inline void DrawMarkerLine(EditorIconGraph* graph, LHPixel16& pixel, int x0, int y, int x1)
{
	pixel.Set(graph->Colors[EDITOR_ICON_GRAPH_COLOR_MARKER].GetR(),
	          graph->Colors[EDITOR_ICON_GRAPH_COLOR_MARKER].GetG(),
	          graph->Colors[EDITOR_ICON_GRAPH_COLOR_MARKER].GetB());
	graph->DrawLine(x0, y, x1, y, pixel);
}

void EditorIconGraph::DrawGraph(bool32_t parent_active)
{
	if (!Changed && !Toggled)
	{
		return;
	}
	Changed = false;
	if (IsMouseClicked())
	{
		Toggled = !Toggled;
	}
	LHPixel16 pixel;
	pixel.Set(GetInactiveColor()->GetR(), GetInactiveColor()->GetG(), GetInactiveColor()->GetB());
	LHRegion region = *GetRegion();
	LHSystem::GetDraw().Box16(region.X1(), region.Y1(), region.X2(), region.Y2(), pixel,
	                          LH_DRAW_STYLE_SOLID | LH_DRAW_STYLE_FILL);
	pixel.Set(GetActiveColor()->GetR(), GetActiveColor()->GetG(), GetActiveColor()->GetB());
	region.Set((int)GraphLeft(), (int)GraphTop(), (int)GraphWidth(), (int)GraphHeight());
	LHSystem::GetDraw().Box16(region.X1(), region.Y1(), region.X2(), region.Y2(), pixel,
	                          LH_DRAW_STYLE_SOLID | LH_DRAW_STYLE_FILL);
	if (HasMarker && MarkerValue >= MinValue && MarkerValue < MaxValue)
	{
		int x0 = (int)GetX(0);
		int x1 = (int)GetX(Columns - 1);
		int y = (int)GetY(MarkerValue);
		DrawMarkerLine(this, pixel, x0, y, x1);
	}
	int prevX;
	int prevY;
	for (uint32_t series = 0; series < Series; series++)
	{
		for (int column = 0; column < UsedColumns; column++)
		{
			int       x = (int)GetX(column);
			int       y = (int)GetY(History[series * Columns + column]);
			LH3DColor color = GetSeriesColor(series, History[series * Columns + column]);
			int       fromX = column ? prevX : x;
			int       fromY = column ? prevY : y;
			pixel.Set(color.GetR(), color.GetG(), color.GetB());
			DrawLine(fromX, fromY, x, y, pixel);
			prevX = x;
			prevY = y;
		}
	}
	if (Text && *Text)
	{
		char buffer[256];
		region.end.XSet(region.end.X() + 1);
		region.end.YSet(region.start.Y() + EDITOR_ICON_GRAPH_TITLE_HEIGHT);
		sprintf(buffer, Text,
		        SampleCount != 0   ? Accumulator[0] / SampleCount
		        : UsedColumns != 0 ? History[UsedColumns - 1]
		                           : History[0]);
		LHSystem::GetText().Draw(region.start.X() + EDITOR_ICON_GRAPH_MARGIN,
		                         region.start.Y() + EDITOR_ICON_GRAPH_MARGIN, buffer, 1);
		DrawText(region, buffer, true, NULL, GetInactiveColor(), DefaultIconFont);
	}
	if (IsMouseOver())
	{
		LHCoord mouse = LHSystem::GetMouse().Pos();
		float   mouseX = (float)mouse.X();
		int     column = (int)((mouseX - GetX(0)) / (GraphWidth() / Columns));
		if (column <= 0)
		{
			column = 0;
		}
		else
		{
			if (column > UsedColumns)
			{
				column = UsedColumns;
			}
			column--;
		}
		float value = SampleCount != 0 && column + 1 == UsedColumns ? Accumulator[0] / SampleCount : History[column];
		LH3DColor color = GetSeriesColor(0, value);
		char      buffer[256];
		sprintf(buffer, Text && *Text ? Text : EDITOR_ICON_GRAPH_TOOLTIP_FORMAT, value);
		mouse = LHSystem::GetMouse().Pos();
		region.Set(mouse.X(), mouse.Y(), region.Width(), region.Height());
		LHSystem::GetText().Draw(mouse.X() + EDITOR_ICON_GRAPH_MARGIN, mouse.Y() + EDITOR_ICON_GRAPH_MARGIN, buffer, 1);
		DrawText(region, buffer, true, NULL, &color, DefaultIconFont);
	}
}

void EditorIconGraph::SetMarker(float marker_value)
{
	MarkerValue = marker_value;
	HasMarker = true;
}

bool32_t EditorIconGraph::IsActive()
{
	return false;
}

int EditorIconGraph::IsMouseOver()
{
	return GetRegion()->CoordInRegion(LHSystem::GetMouse().Pos());
}

int EditorIconGraph::IsMouseClicked()
{
	return IsMouseOver() && (LHSystem::GetMouse().ButtonPressed & LH_MOUSE_BUTTON_LEFT_DOWN);
}

void EditorIconGraph::AddValues(float* values)
{
	SampleCount++;
	for (uint32_t i = 0; i < Series; i++)
	{
		Accumulator[i] += values[i];
	}
	if (SampleCount >= *SamplesPerColumn)
	{
		for (uint32_t j = 0; j < Series; j++)
		{
			float average = Accumulator[j] / SampleCount;
			Accumulator[j] = 0;
			uint32_t column = UsedColumns;
			if (column == Columns)
			{
				uint32_t k;
				for (k = 0; k < Columns - 1; k++)
				{
					History[j * Columns + k] = History[j * Columns + k + 1];
				}
				History[j * Columns + k] = average;
			}
			else
			{
				History[j * Columns + column] = average;
			}
		}
		SampleCount = 0;
		if (UsedColumns < Columns)
		{
			UsedColumns++;
		}
	}
}

void EditorIconGraph::Reset()
{
	UsedColumns = 0;
}

float EditorIconGraph::GraphLeft()
{
	return GetRegion()->X1() + EDITOR_ICON_GRAPH_MARGIN;
}

float EditorIconGraph::GraphTop()
{
	return GetRegion()->Y1() + EDITOR_ICON_GRAPH_MARGIN;
}

float EditorIconGraph::GraphWidth()
{
	return GetRegion()->Width() - 2 * EDITOR_ICON_GRAPH_MARGIN;
}

float EditorIconGraph::GraphHeight()
{
	return GetRegion()->Height() - 2 * EDITOR_ICON_GRAPH_MARGIN;
}

float EditorIconGraph::GetY(float value)
{
	float range = MaxValue - MinValue;
	float scale = GraphHeight() / range;
	if (value > MaxValue)
	{
		value = MaxValue;
	}
	else if (value < MinValue)
	{
		value = MinValue;
	}
	return GetRegion()->Y2() - EDITOR_ICON_GRAPH_MARGIN - (value - MinValue) * scale;
}

float EditorIconGraph::GetX(uint32_t column)
{
	float columnWidth = GraphWidth() / Columns;
	return GraphLeft() + column * columnWidth;
}

LH3DColor EditorIconGraph::GetSeriesColor(uint32_t series, float value)
{
	LH3DColor color;
	if (series < EDITOR_ICON_GRAPH_SERIES_COLOR_COUNT)
	{
		color = Colors[series];
	}
	else
	{
		color = Colors[series % EDITOR_ICON_GRAPH_SERIES_COLOR_COUNT];
		color.a = LH3D_COLOR_OPAQUE;
		uint8_t shade = series / EDITOR_ICON_GRAPH_SERIES_COLOR_COUNT * EDITOR_ICON_GRAPH_SERIES_SHADE_STEP;
		color.r -= shade;
		color.g -= shade;
		color.b -= shade;
	}
	if (value > MaxValue)
	{
		color.a = LH3D_COLOR_OPAQUE;
		color.r = color.r * EDITOR_ICON_GRAPH_ABOVE_RANGE_SCALE;
		color.g = color.g * EDITOR_ICON_GRAPH_ABOVE_RANGE_SCALE;
		color.b = color.b * EDITOR_ICON_GRAPH_ABOVE_RANGE_SCALE;
	}
	else if (value < MinValue)
	{
		color.a = LH3D_COLOR_OPAQUE;
		color.r = color.r * EDITOR_ICON_GRAPH_BELOW_RANGE_SCALE;
		color.g = color.g * EDITOR_ICON_GRAPH_BELOW_RANGE_SCALE;
		color.b = color.b * EDITOR_ICON_GRAPH_BELOW_RANGE_SCALE;
	}
	return color;
}

void EditorIconGraph::DrawAll()
{
	if (Dirty)
	{
		for (LHLinkedNode<EditorIconGraph*>* node = Graphs.GetStart(); node != NULL; node = node->next.Get())
		{
			node->payload->DrawGraph(false);
		}
		Dirty = false;
	}
}

void EditorIconGraph::DrawLine(unsigned long x1, unsigned long y1, unsigned long x2, unsigned long y2, LHPixel16& color)
{
	float dx = (int)(x2 - x1);
	float dy = (int)(y2 - y1);
	float length = sqrt(dx * dx + dy * dy);
	for (float t = 0.0f; t < length; t += EDITOR_ICON_GRAPH_LINE_STEP)
	{
		LHPixel16 pixel = color;
		((LHPixel16*)LHSystem::GetDraw()
		     .drawAddress)[(int)(y1 + t * dy / length) * LHSystem::GetDraw().pixelPitch + (int)(x1 + t * dx / length)] =
			pixel;
	}
}

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For the std::ctype<unsigned short>::id guard */
#endif
