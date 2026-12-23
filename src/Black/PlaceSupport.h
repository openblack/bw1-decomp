#ifndef BW1_DECOMP_PLACE_SUPPORT_INCLUDED_H
#define BW1_DECOMP_PLACE_SUPPORT_INCLUDED_H

#include <assert.h> /* For static_assert */

#include <re_common.h>                              /* For bool32_t */
#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */

// Forward Declares

struct GatheringText;
struct MapCoords;

class ShowLine
{
public:
	enum SHOW_LINE
	{
		SHOW_LINE_START_POS = 0x0,
		SHOW_LINE_TOWN = 0x1,
		SHOW_LINE_SELECTED_TOWN = 0x2,
		SHOW_LINE_PAINT_LINE = 0x3,
		SHOW_LINE_CLIMATE = 0x4,
		SHOW_LINE_FOREST = 0x5,
		SHOW_LINE_TREE = 0x6,
		SHOW_LINE_INFLUENCE = 0x7,
		SHOW_LINE_ARENA = 0x8,
		SHOW_LINE_PLANNED = 0x9,
		SHOW_LINE_ARTIFACT = 0xa,
		SHOW_LINE_DEBUG = 0xb,
		SHOW_LINE_FOOTPATHS = 0xc,
		SHOW_LINE_SELECTED_FOREST = 0xd,
		SHOW_LINE_FOOTBALL_DEBUG = 0xe,
		SHOW_LINE_VILLAGER_VISION = 0xf,
		SHOW_LINE_SPELL_DISPENSER = 0x10,
		SHOW_LINE_WORSHIP_SITE_POINTS = 0x11,
		SHOW_LINE_TOWN_PERCENT_AT_WORSHIP_SITE = 0x12,
		SHOW_LINE_LAST = 0x13,
	};

	struct ShowLineItem
	{
		LH3DColor Color; /* 0x0 */
		char*     Name;  /* 0x4 */
		bool32_t  Show;  /* 0x8 */
		bool32_t  Flash; /* 0xc */

		// BW1W120 006481b0 BW1M119 01496e20
		ShowLineItem(const LH3DColor& color, char* name, bool32_t show, bool32_t flash)
			: Color(color), Name(name), Show(show)
		{
		}
	};
	static_assert(sizeof(ShowLineItem) == 0x10, "Data type is of wrong size");

	// BW1W120 00d47840 BW1M119 01b42ce8
	static GatheringText* Font;
	// BW1W120 00d47848 BW1M119 null
	static ShowLineItem Items[SHOW_LINE_LAST];

	// BW1W120 00648670 BW1M119 014960c0
	static LH3DColor GetColor(SHOW_LINE line);
	// BW1W120 006483d0 BW1M119 014961f0
	static void TextLine(SHOW_LINE line, const MapCoords& pos, char* text, float height, LH3DColor* color);
	// BW1W120 00648300 BW1M119 01496560
	static void Line(SHOW_LINE line, const MapCoords& from, const MapCoords& to, float height);
	// BW1W120 00648290 BW1M119 014966a0
	static void Line(SHOW_LINE line, const MapCoords& from, const MapCoords& to, float value, float height);
	// Inliner IL size: <= 40
	// BW1W120 inlined BW1M119 014967b0
	static ShowLineItem* GetItems() { return Items; }
};

#endif /* BW1_DECOMP_PLACE_SUPPORT_INCLUDED_H */
