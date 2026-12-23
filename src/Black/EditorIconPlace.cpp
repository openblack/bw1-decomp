#include "CellSize.h" /* For CellSize, ahead of PI in .rdata */
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For std::string */
#endif
#include "EditorIconPlace.h"

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char*, uint32_t) */

int EditorIconPlace::ItemIndent = EDITOR_ICON_PLACE_ITEM_INDENT;

EditorIconPlace::EditorIconPlace()
{
	Slider = NULL;
	ScrollPosition = 0;
	X = 0;
	Y = 0;
	Top = 0;
	HasScrollBar = false;
}

EditorIconPlace::~EditorIconPlace()
{
	if (Slider != NULL)
	{
		delete Slider;
	}
}

void EditorIconPlace::Init(EditorIconBase* owner)
{
	Owner = owner;
	if (owner->IsScrollable())
	{
		LHRegion region(GetPDMRegion()->X2() - EDITOR_ICON_PLACE_SLIDER_WIDTH, GetPDMRegion()->Y1(),
		                EDITOR_ICON_PLACE_SLIDER_WIDTH, GetPDMRegion()->Height());
		Slider = NEW(47) EditorIconSlider<unsigned long>(
			region, ScrollPosition, 0, EDITOR_ICON_PLACE_SLIDER_MAX, 1, NULL, EDITOR_ICON_FLAG_CONSTANT_TEXT, true, 0,
			&EditorIconBase::DefaultActiveColor, &EditorIconBase::DefaultActiveColor,
			&EditorIconBase::DefaultHiliteColor, &EditorIconBase::DefaultTextColor);
	}
}

bool32_t EditorIconPlace::Start(int x, int y, int content_height)
{
	ContentHeight = Y - Top;
	Y = y;
	X = x;
	if (IsScrollable())
	{
		if (ContentHeight > GetPDMRegion()->Height())
		{
			if (!HasScrollBar)
			{
				GetPDMRegion()->end.x -= Slider->GetRegion()->Width();
				HasScrollBar = true;
			}
			int visible = (int)(GetPDMRegion()->Height() / Owner->GetTextHeight());
			Slider->Max = ContentHeight / (int)Owner->GetTextHeight() - visible + 1;
			Slider->Process();
			Top = Y = -((int)Owner->GetTextHeight() * *Slider->Value);
		}
		else if (HasScrollBar)
		{
			GetPDMRegion()->end.x += Slider->GetRegion()->Width();
			HasScrollBar = false;
			*Slider->Value = 0;
			Top = 0;
		}
		return Slider->Active;
	}
	return false;
}

bool32_t EditorIconPlace::IsScrollable()
{
	return Owner->IsScrollable();
}

LHRegion* EditorIconPlace::GetPDMRegion()
{
	return Owner->GetPDMRegion();
}

int EditorIconPlace::GetAvailWidth()
{
	return GetPDMRegion()->X2() - X + 1;
}
