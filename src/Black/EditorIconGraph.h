#ifndef BW1_DECOMP_EDITOR_ICON_GRAPH_INCLUDED_H
#define BW1_DECOMP_EDITOR_ICON_GRAPH_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHRegion.h>  /* For struct LHRegion */
#include <Lionhead/LHLib/ver5.0/LHDraw.h>           /* For class LHPixel16 */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>     /* For class LHLinkedList */
#include <re_common.h>                              /* For bool32_t */

#include "EditorIcon.h"                     /* For class EditorIconShow */
#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For LHSystem::GetDraw */

#define EDITOR_ICON_GRAPH_MARGIN       2
#define EDITOR_ICON_GRAPH_TITLE_HEIGHT 18

#define EDITOR_ICON_GRAPH_ABOVE_RANGE_SCALE 1.25f
#define EDITOR_ICON_GRAPH_BELOW_RANGE_SCALE 0.75f

#define EDITOR_ICON_GRAPH_SERIES_SHADE_STEP 32
#define EDITOR_ICON_GRAPH_LINE_STEP         0.2f

#define EDITOR_ICON_GRAPH_TOOLTIP_FORMAT "%0.2f"

enum EDITOR_ICON_GRAPH_COLOR
{
	EDITOR_ICON_GRAPH_COLOR_RED,
	EDITOR_ICON_GRAPH_COLOR_GREEN,
	EDITOR_ICON_GRAPH_COLOR_BLUE,
	EDITOR_ICON_GRAPH_COLOR_MAGENTA,
	EDITOR_ICON_GRAPH_COLOR_MARKER,
	EDITOR_ICON_GRAPH_COLOR_COUNT,
	EDITOR_ICON_GRAPH_SERIES_COLOR_COUNT = EDITOR_ICON_GRAPH_COLOR_MARKER,
};

class EditorIconGraph : public EditorIconShow
{
public:
	bool      Changed; /* 0x148 */
	bool      Toggled;
	LHRegion  GraphRegion; /* 0x14c */
	float     MinValue;    /* 0x15c */
	float     MaxValue;
	uint32_t  Columns;
	int       UsedColumns;
	float*    History;
	uint32_t* SamplesPerColumn;
	uint32_t  SampleCount;
	float*    Accumulator;
	uint32_t  field_0x17c;
	bool32_t  HasMarker; /* 0x180 */
	float     MarkerValue;
	uint32_t  Series;
	LH3DColor Colors[EDITOR_ICON_GRAPH_COLOR_COUNT]; /* 0x18c */

	// BW1W120 00cc63b0 BW1M119 null
	static LHLinkedList<EditorIconGraph*> Graphs;
	// BW1W120 00cc63bc BW1M119 null
	static bool32_t Dirty;

	// BW1W120 00521170 BW1M119 null
	EditorIconGraph(LHRegion* region, const char* text, float min_value, float max_value, uint32_t columns,
	                uint32_t series, uint32_t* samples_per_column);

	// BW1W120 00521370 BW1M119 null
	~EditorIconGraph();

	// BW1W120 00521360 BW1M119 null
	virtual LHRegion* GetRegion();
	// BW1W120 005213f0 BW1M119 null
	virtual bool32_t Process();
	// BW1W120 00521410 BW1M119 null
	virtual void Draw(bool32_t parent_active);
	// BW1W120 00521b10 BW1M119 null
	virtual bool32_t IsActive();

	// BW1W120 00521430 BW1M119 null
	void DrawGraph(bool32_t parent_active);
	// BW1W120 00521af0 BW1M119 null
	void SetMarker(float marker_value);
	// BW1W120 00521b20 BW1M119 null
	int IsMouseOver();
	// BW1W120 00521b50 BW1M119 null
	int IsMouseClicked();
	// BW1W120 00521b70 BW1M119 null
	void AddValues(float* values);
	// BW1W120 00521c80 BW1M119 null
	void Reset();
	// BW1W120 00521c90 BW1M119 null
	float GraphLeft();
	// BW1W120 00521cb0 BW1M119 null
	float GraphTop();
	// BW1W120 00521cd0 BW1M119 null
	float GraphWidth();
	// BW1W120 00521cf0 BW1M119 null
	float GraphHeight();
	// BW1W120 00521d10 BW1M119 null
	float GetY(float value);
	// BW1W120 00521da0 BW1M119 null
	float GetX(uint32_t column);
	// BW1W120 00521df0 BW1M119 null
	LH3DColor GetSeriesColor(uint32_t series, float value);

	// Inliner IL size: 67
	// BW1W120 inlined BW1M119 null
	void DrawBox16(LHRegion region, LHPixel16 color, unsigned long style)
	{
		LHSystem::GetDraw().Box16(region.start.x, region.start.y, region.end.x, region.end.y, color, style);
	}

	// BW1W120 00521f80 BW1M119 null
	void DrawLine(unsigned long x1, unsigned long y1, unsigned long x2, unsigned long y2, LHPixel16& color);
	// BW1W120 inlined BW1M119 null
	void DrawLine(unsigned long x1, unsigned long y1, unsigned long x2, unsigned long y2, LH3DColor& color)
	{
		LHPixel16 pixel;
		pixel.Set(color.GetR(), color.GetG(), color.GetB());
		DrawLine(x1, y1, x2, y2, pixel);
	}

	// BW1W120 00521f50 BW1M119 null
	static void DrawAll();
};
static_assert(sizeof(EditorIconGraph) == 0x1a0, "Data type is of wrong size");

#endif /* BW1_DECOMP_EDITOR_ICON_GRAPH_INCLUDED_H */
