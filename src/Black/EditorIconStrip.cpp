#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For std::string */
#endif
#include "EditorIconStrip.h"

#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/Font.h>     /* For Fonts */
#include <Lionhead/LH3DLib/development/LH3DText.h> /* For GatheringText */
#include <Lionhead/LHLib/ver5.0/LHMouse.h>         /* For LH_MOUSE_BUTTON_LEFT_DOWN */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For operator new(size_t, const char*, uint32_t) */

PDMStrip::PDMStrip(uint8_t flags)
{
	Region = LHRegion(0, 0, PDM_STRIP_DEFAULT_WIDTH, LHSys.screen.height);
	Init(flags);
}

PDMStrip::PDMStrip(LHRegion region, uint8_t flags)
{
	Region = region;
	Init(flags);
}

PDMStrip::~PDMStrip()
{
	PDMs.DeleteAll();
}

void PDMStrip::Init(uint8_t flags)
{
	Flags = flags;
	if (GetRegion()->Y2() > LHSys.screen.Height())
	{
		SetRegionCorners(GetRegion()->X1(), GetRegion()->Y1(), GetRegion()->X2(), LHSys.screen.Height());
	}
	if (GetRegion()->X2() > LHSys.screen.Width())
	{
		SetRegionCorners(GetRegion()->X1(), GetRegion()->Y1(), LHSys.screen.Width(), GetRegion()->Y2());
	}
	Place.Init(this);
	if (flags & PDM_STRIP_FLAG_FIXED)
	{
		Flags |= PDM_STRIP_FLAG_FIXED;
	}
	Style &= ~PDM_STRIP_STYLE_BUBBLE;
	if (flags & PDM_STRIP_FLAG_BUBBLE)
	{
		Style |= PDM_STRIP_STYLE_BUBBLE;
	}
	field_0x1c = 1;
	Dragging = false;
	ActiveColor = LH3DColor(LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_OPAQUE);
	InactiveColor =
		LH3DColor(PDM_STRIP_INACTIVE_GREY, PDM_STRIP_INACTIVE_GREY, PDM_STRIP_INACTIVE_GREY, LH3D_COLOR_OPAQUE);
}

bool32_t PDMStrip::Process()
{
	MouseOver = GetRegion()->CoordInRegion(LHSys.mouse.Pos());
	if (!(Flags & PDM_STRIP_FLAG_FIXED))
	{
		HandleResize();
	}
	MouseOver |= StartPlace();
	EditorIconShow* show = NULL;
	while ((show = Shows.FindNext(show)) != NULL)
	{
		MouseOver |= show->Process();
	}
	for (EditorIconPDM* pdm = GetNextPDM(NULL); pdm != NULL; pdm = GetNextPDM(pdm))
	{
		MouseOver |= pdm->Arrange(Place);
	}
	return MouseOver;
}

bool32_t PDMStrip::StartPlace()
{
	int height = 0;
	for (EditorIconPDM* pdm = GetNextPDM(NULL); pdm != NULL; pdm = GetNextPDM(pdm))
	{
		height += pdm->GetContentHeight();
	}
	return Place.Start(GetRegion()->X1(), GetRegion()->Y1(), Place.Y);
}

void PDMStrip::Draw(bool32_t parent_active)
{
	if (!(Flags & PDM_STRIP_FLAG_FIXED) && !(Style & PDM_STRIP_STYLE_BUBBLE))
	{
		if (MouseOver || parent_active)
		{
			EditorIconBase::DrawBox(GetRegion(), GetActiveColor(), LH3D_COLOR_OPAQUE, false);
		}
		else
		{
			EditorIconBase::DrawBox(GetRegion(), GetInactiveColor(), LH3D_COLOR_OPAQUE, false);
		}
		DrawGrip();
	}
	else if (!(Flags & PDM_STRIP_FLAG_FIXED) && (Style & PDM_STRIP_STYLE_BUBBLE))
	{
		GatheringText::DrawBubble(GetRegion()->X1(), GetRegion()->Y1(), GetRegion()->X2(), GetRegion()->Y2(),
		                          EDITOR_ICON_BUBBLE_Z, EDITOR_ICON_BUBBLE_CORNER_SIZE, 0.0f, false,
		                          PDM_STRIP_BUBBLE_COLOUR, false, LH3D_COLOR_OPAQUE, LH3D_COLOR_OPAQUE);
	}
	if (HasScrollBar())
	{
		Place.Slider->Draw(false);
	}
	EditorIconShow* show = NULL;
	while ((show = Shows.FindNext(show)) != NULL)
	{
		show->Draw(false);
	}
	for (EditorIconPDM* pdm = GetNextPDM(NULL); pdm != NULL; pdm = GetNextPDM(pdm))
	{
		pdm->Draw(false);
	}
}

float PDMStrip::GetStringWidth(char* text)
{
	if (Style & PDM_STRIP_STYLE_BUBBLE)
	{
		return DefaultIconFont->GetStringWidth(text, strlen(text), TextHeight);
	}
	return Fonts[FONT_SIZE_SMALL].Length(text);
}

float PDMStrip::GetTextHeight()
{
	return TextHeight + PDM_STRIP_TEXT_PADDING;
}

LHRegion PDMStrip::GetNextPDMRegion(uint32_t flags)
{
	long           top = GetRegion()->Y1();
	EditorIconPDM* pdm = NULL;
	while ((pdm = PDMs.FindNext(pdm)) != NULL)
	{
		if (pdm->GetRegion()->Y2() > top)
		{
			top = pdm->GetRegion()->Y1();
		}
	}
	LHRegion region(GetRegion()->X1(), top, GetRegion()->Width(), GetTextHeight());
	return region;
}

EditorIconPDM* PDMStrip::GetNextPDM(EditorIconPDM* pdm)
{
	return PDMs.FindNext(pdm);
}

EditorIconPDM* PDMStrip::AddPDM(char* text, int reserved, unsigned long flags)
{
	LHRegion       region = GetNextPDMRegion(Flags);
	EditorIconPDM* pdm = CreatePDM(&region, text, reserved, flags);
	if (pdm != NULL)
	{
		AppendPDM(pdm);
	}
	return pdm;
}

EditorIconPDM* PDMStrip::CreatePDM(LHRegion* region, char* text, int reserved, unsigned long flags)
{
	return NEW(202) EditorIconPDM(region, text, reserved, flags);
}

EditorIconPDM* PDMStrip::AppendPDM(EditorIconPDM* pdm)
{
	PDMs.AddToLast(pdm);
	return pdm;
}

void PDMStrip::RemovePDM(EditorIconPDM* pdm)
{
	PDMs.Remove(pdm);
}

#ifndef VERSION_BW1W100
EditorIconPDM* PDMStrip::FindPDM(char* text)
{
	for (EditorIconPDM* pdm = GetNextPDM(NULL); pdm != NULL; pdm = GetNextPDM(pdm))
	{
		EditorIconPDM* found = pdm->FindPDM(text);
		if (found != NULL)
		{
			return dynamic_cast<EditorIconPDM*>(found);
		}
	}
	return NULL;
}
#endif

bool32_t PDMStrip::HasScrollBar()
{
	return Place.HasScrollBar;
}

void PDMStrip::ClearPDMs()
{
	for (EditorIconPDM* pdm = GetNextPDM(NULL); pdm != NULL; pdm = GetNextPDM(pdm))
	{
		ClearPDM(pdm);
	}
}

void PDMStrip::ClearPDM(EditorIconPDM* pdm)
{
	pdm->Items.DeleteAll();
}

#ifndef VERSION_BW1W100
void PDMStrip::ClearPDMByText(char* text)
{
	EditorIconPDM* pdm = FindPDM(text);
	if (pdm != NULL)
	{
		ClearPDM(pdm);
	}
}
#endif

void PDMStrip::HandleResize()
{
	LHRegion grip(GetRegion()->X2() - PDM_STRIP_GRIP_OFFSET, GetRegion()->Y2() - PDM_STRIP_GRIP_OFFSET,
	              PDM_STRIP_GRIP_SIZE, PDM_STRIP_GRIP_SIZE);
	LHCoord  mouse = LHSys.mouse.Pos();
	if (grip.CoordInRegion(mouse) && (LHSys.mouse.ButtonPressed & LH_MOUSE_BUTTON_LEFT_DOWN))
	{
		Dragging = true;
	}
	if (Dragging)
	{
		if (LHSys.mouse.ButtonPressed & LH_MOUSE_BUTTON_LEFT_UP)
		{
			Dragging = false;
			return;
		}
		if (mouse.X() > GetRegion()->X1() + PDM_STRIP_MIN_SIZE && mouse.Y() > GetRegion()->Y1() + PDM_STRIP_MIN_SIZE)
		{
			SetRegionCorners(GetRegion()->X1(), GetRegion()->Y1(), mouse.X(), mouse.Y());
			LHRegion region(GetRegion()->X2() - EDITOR_ICON_PLACE_SLIDER_WIDTH, GetRegion()->Y1(),
			                EDITOR_ICON_PLACE_SLIDER_WIDTH, GetRegion()->Height());
			Place.Slider->Region = region;
			Place.Slider->SetButtonPosition();
		}
	}
}

void PDMStrip::DrawGrip()
{
	LHRegion  grip(GetRegion()->X2() - PDM_STRIP_GRIP_OFFSET, GetRegion()->Y2() - PDM_STRIP_GRIP_OFFSET,
	               PDM_STRIP_GRIP_SIZE, PDM_STRIP_GRIP_SIZE);
	LH3DColor black(0, 0, 0, LH3D_COLOR_OPAQUE);
	EditorIconBase::DrawBox(&grip, &black, LH3D_COLOR_OPAQUE, false);
}

void PDMStrip::AddShow(EditorIconShow* show)
{
	Shows.Add(show);
}

void PDMStrip::RemoveShow(EditorIconShow* show)
{
	Shows.Remove(show);
}

void PDMStrip::DeleteAllShows(int unused)
{
	Shows.DeleteAll();
}

void PDMStrip::UnreferencedEmptyFunction(int unused_1, int unused_2) {}
