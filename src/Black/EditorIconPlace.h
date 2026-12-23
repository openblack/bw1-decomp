#ifndef BW1_DECOMP_EDITOR_ICON_PLACE_INCLUDED_H
#define BW1_DECOMP_EDITOR_ICON_PLACE_INCLUDED_H

#include <assert.h> /* For static_assert */

#include <Lionhead/LH3DLib/development/LHRegion.h> /* For struct LHRegion */
#include <re_common.h>                             /* For bool32_t */

#include "EditorIcon.h" /* For class EditorIconSlider */

#define EDITOR_ICON_PLACE_SLIDER_WIDTH 13
#define EDITOR_ICON_PLACE_SLIDER_MAX   100
#define EDITOR_ICON_PLACE_ITEM_INDENT  12

class EditorIconPlace
{
public:
	// BW1W120 00be92f8 BW1M119 null
	static int ItemIndent;

	EditorIconBase*                  Owner; /* 0x0 */
	EditorIconSlider<unsigned long>* Slider;
	unsigned long                    ScrollPosition;
	long                             Top;
	long                             Y;
	long                             X;
	bool32_t                         HasScrollBar;
	unsigned long                    ContentHeight;

	// BW1W120 005229c0 BW1M119 null
	EditorIconPlace();

	// BW1W120 005229e0 BW1M119 null
	~EditorIconPlace();

	// BW1W120 00522a00 BW1M119 null
	void Init(EditorIconBase* owner);
	// BW1W120 00522b60 BW1M119 null
	bool32_t Start(int x, int y, int content_height);
	// BW1W120 00522cb0 BW1M119 null
	bool32_t IsScrollable();
	// BW1W120 00522cc0 BW1M119 null
	LHRegion* GetPDMRegion();
	// BW1W120 00522cd0 BW1M119 012bbc20
	int GetAvailWidth();
};
static_assert(sizeof(EditorIconPlace) == 0x20, "Data type is of wrong size");

#endif /* BW1_DECOMP_EDITOR_ICON_PLACE_INCLUDED_H */
