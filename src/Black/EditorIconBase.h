#ifndef BW1_DECOMP_EDITOR_ICON_BASE_INCLUDED_H
#define BW1_DECOMP_EDITOR_ICON_BASE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHRegion.h>  /* For struct LHRegion */
#include <re_common.h>                              /* For bool32_t */

#define EDITOR_ICON_TEXT_Z             15.0f
#define EDITOR_ICON_TEXT_CLIP_BOTTOM   4096.0f
#define EDITOR_ICON_BUBBLE_Z           5.5f
#define EDITOR_ICON_BUBBLE_CORNER_SIZE 15.0f
#define EDITOR_ICON_OUTLINE_WIDTH      2

// Forward Declares

struct GatheringText;

class EditorIconBase
{
public:
	// Static data

	// BW1W120 00cc6368 BW1M119 01b137bc
	static LHRegion MouseOverRegion;
	// BW1W120 00cc6378 BW1M119 01b137d0
	static LH3DColor DefaultInactiveColor;
	// BW1W120 00cc637c BW1M119 01b137d8
	static LH3DColor DefaultTextColor;
	// BW1W120 00cc6388 BW1M119 01b137cc
	static LH3DColor DefaultHiliteColor;
	// BW1W120 00cc6390 BW1M119 01b137dc
	static GatheringText* DefaultIconFont;
	// BW1W120 00cc6398 BW1M119 01b137d4
	static LH3DColor DefaultActiveColor;
	// BW1W120 00cc639c BW1M119 01b137b8
	static char* MouseOverText;
	// BW1W120 00cc6380 BW1M119 01b137ac
	static GatheringText* MouseOverStringFont;
	// BW1W120 00cc6384 BW1M119 null
	static uint32_t Unused;
	// BW1W120 00cc638c BW1M119 01b137b4
	static LH3DColor MouseOverStringTextColor;
	// BW1W120 00cc6394 BW1M119 01b137b0
	static LH3DColor MouseOverStringBackColor;
	// BW1W120 00be9238 BW1M119 019725b0
	static float TextHeight;

	// Constructors

	// BW1W120 00520af0 BW1M119 012bbad0
	EditorIconBase();

	// Virtual methods

	// BW1W120 purecall BW1M119 purecall
	virtual LHRegion* GetRegion() = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual bool32_t Process() = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual void Draw(bool32_t parent_active) = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual bool32_t IsActive() = 0;
	// BW1W120 00520f00 BW1M119 012bb170
	virtual uint32_t DrawTextString(LH3DColor* background, LHRegion* region);
	// BW1W120 00414bb0 BW1M119 010a8050
	virtual LHRegion* GetPDMRegion() { return GetRegion(); }
	// BW1W120 00414bc0 BW1M119 010a80b0
	virtual LHRegion* GetTextRegion() { return GetRegion(); }
	// BW1W120 00414bd0 BW1M119 010a8110
	virtual GatheringText* GetTextHandle() { return DefaultIconFont; }
	// BW1W120 00414be0 BW1M119 010a8150
	virtual float GetTextHeight() { return TextHeight; }
#ifdef VERSION_BW1W100
	// BW1W120 00520300 BW1M119 012ba8f0
	virtual LH3DColor* GetTextColor();
	// BW1W120 00520310 BW1M119 012ba930
	virtual LH3DColor* GetActiveColor();
	// BW1W120 00520320 BW1M119 012b9a60
	virtual LH3DColor* GetInactiveColor();
#else
	// BW1W120 00520300 BW1M119 012ba8f0
	virtual LH3DColor* GetTextColor() { return &DefaultTextColor; }
	// BW1W120 00520310 BW1M119 012ba930
	virtual LH3DColor* GetActiveColor() { return &DefaultActiveColor; }
	// BW1W120 00520320 BW1M119 012b9a60
	virtual LH3DColor* GetInactiveColor() { return &DefaultInactiveColor; }
#endif
	// BW1W120 00414bf0 BW1M119 010a8190
	virtual LH3DColor* GetHiliteColor() { return &DefaultHiliteColor; }
	// BW1W120 005203e0 BW1M119 012bac60
	virtual char* GetText() { return NULL; }
	// BW1W120 00414c00 BW1M119 010a81d0
	virtual bool32_t IsScrollable() { return false; }
	// BW1W120 00520b10 BW1M119 012bb9d0
	virtual void DrawBox(bool32_t keep_z);
	// BW1W120 00520f50 BW1M119 012bb080
	virtual void DrawBubbleBox();

	// Static methods

	// BW1W120 00520b60 BW1M119 012bb950
	static void DrawBox(LHRegion* region, LH3DColor* color, uint8_t alpha, bool32_t keep_z);
	// BW1W120 00520b90 BW1M119 012bb460
	static float DrawText(LHRegion& region, const char* text, bool32_t clip_to_region, LH3DColor* color,
	                      LH3DColor* background, GatheringText* font);
	// BW1W120 00520e70 BW1M119 010153b0
	static void DrawMouseOver();
	// BW1W120 00520f90 BW1M119 012baf40
	static void DrawBubbleBox(LHRegion* region, LH3DColor* color);
	// BW1W120 00520fe0 BW1M119 012bad00
	static void DrawOutlineBox(LHRegion* region, LH3DColor* color);
};

#endif /* BW1_DECOMP_EDITOR_ICON_BASE_INCLUDED_H */
