#include <windows.h>

#include <string.h> /* For strcpy, strlen */

#include <Lionhead/LH3DLib/development/LH3DDivers.h> /* For BackgroundBox */
#include <Lionhead/LH3DLib/development/LH3DText.h>   /* For GatheringText, CHAR2WCHAR */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>          /* For LHSys::TheSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include "EditorIconBase.h"

#ifdef VERSION_BW1W100
LH3DColor* EditorIconBase::GetTextColor()
{
	return &DefaultTextColor;
}

LH3DColor* EditorIconBase::GetActiveColor()
{
	return &DefaultActiveColor;
}

LH3DColor* EditorIconBase::GetInactiveColor()
{
	return &DefaultInactiveColor;
}
#endif

GatheringText* EditorIconBase::DefaultIconFont;
LH3DColor      EditorIconBase::DefaultTextColor(0x00, 0x00, 0x00, LH3D_COLOR_OPAQUE);
LH3DColor      EditorIconBase::DefaultActiveColor(0xc6, 0xc8, 0xb3, LH3D_COLOR_OPAQUE);
LH3DColor      EditorIconBase::DefaultInactiveColor(0xff, 0xff, 0xff, LH3D_COLOR_OPAQUE);
LH3DColor      EditorIconBase::DefaultHiliteColor(0x64, 0x64, 0x64, LH3D_COLOR_OPAQUE);
LHRegion       EditorIconBase::MouseOverRegion;
char*          EditorIconBase::MouseOverText = NULL;
LH3DColor      EditorIconBase::MouseOverStringTextColor;
LH3DColor      EditorIconBase::MouseOverStringBackColor;
GatheringText* EditorIconBase::MouseOverStringFont;
uint32_t       EditorIconBase::Unused;
float          EditorIconBase::TextHeight = 14.0f;

EditorIconBase::EditorIconBase()
{
	if (DefaultIconFont == NULL)
	{
		DefaultIconFont = GatheringText::GetGameFont(GAME_FONT_DEFAULT);
	}
}

void EditorIconBase::DrawBox(bool32_t keep_z)
{
	if (IsActive())
	{
		DrawBox(GetRegion(), GetActiveColor(), LH3D_COLOR_OPAQUE, keep_z);
	}
	else
	{
		DrawBox(GetRegion(), GetInactiveColor(), LH3D_COLOR_OPAQUE, keep_z);
	}
}

void EditorIconBase::DrawBox(LHRegion* region, LH3DColor* color, uint8_t alpha, bool32_t keep_z)
{
	LH3DColor boxColor = *color;
	boxColor.a = alpha;
	BackgroundBox::Draw(region, &boxColor, keep_z);
}

float EditorIconBase::DrawText(LHRegion& region, const char* text, bool32_t clip_to_region, LH3DColor* color,
                               LH3DColor* background, GatheringText* font)
{
	if (text == NULL || strlen(text) == 0)
	{
		return 0.0f;
	}
	if (color == NULL)
	{
		color = &DefaultTextColor;
	}
	char* buffer = NEW(68) char[strlen(text) + 1];
	float size = TextHeight;
	strcpy(buffer, text);
	float width = font->GetStringWidth(buffer, strlen(buffer), size);
	if (region.CoordInRegion(LHSys::TheSystem.mouse.Pos()))
	{
		LH3DColor inverse;
		if (background != NULL)
		{
			inverse = *background;
		}
		else
		{
			inverse.Set(LH3D_COLOR_OPAQUE, LH3D_COLOR_CHANNEL_MAX - color->GetR(),
			            LH3D_COLOR_CHANNEL_MAX - color->GetG(), LH3D_COLOR_CHANNEL_MAX - color->GetB());
		}
		LHRegion box = region;
		box.end.x = box.start.x + (int)width;
		DrawBox(&box, &inverse, LH3D_COLOR_OPAQUE, false);
		MouseOverRegion = region;
		MouseOverText = NEW(89) char[strlen(text) + 1];
		MouseOverStringTextColor = *color;
		MouseOverStringBackColor = inverse;
		MouseOverStringFont = font;
		strcpy(MouseOverText, text);
	}
	else if (clip_to_region && width > (float)(region.end.x - region.start.x + 1))
	{
		while (buffer[0] != 0)
		{
			width = font->GetStringWidth(buffer, strlen(buffer), size);
			if (width < (float)(region.end.x - region.start.x + 1))
			{
				break;
			}
			buffer[strlen(buffer) - 1] = 0;
		}
		if (buffer[0] == 0)
		{
			delete buffer;
			return 0.0f;
		}
	}
	float y = (float)region.Y1();
	float x = (float)region.X1();
	int   length = strlen(buffer);
	font->DrawTextRaw(CHAR2WCHAR(buffer), length, x, y, EDITOR_ICON_TEXT_Z, size, color, false, NULL, 0.0f,
	                  EDITOR_ICON_TEXT_CLIP_BOTTOM);
	delete buffer;
	return width;
}

void EditorIconBase::DrawMouseOver()
{
	if (MouseOverText != NULL)
	{
		DrawText(MouseOverRegion, MouseOverText, false, &MouseOverStringTextColor, &MouseOverStringBackColor,
		         MouseOverStringFont);
		LHRegion outline;
		outline.start.Set(MouseOverRegion.X1() - 1, MouseOverRegion.Y1() - 1);
		outline.end.Set(MouseOverRegion.X2(), MouseOverRegion.Y2());
		DrawOutlineBox(&outline, &MouseOverStringBackColor);
		delete MouseOverText;
		MouseOverText = NULL;
	}
}

uint32_t EditorIconBase::DrawTextString(LH3DColor* background, LHRegion* region)
{
	return DrawText(*region, GetText(), true, GetTextColor(), background, DefaultIconFont) != 0.0f;
}

void EditorIconBase::DrawBubbleBox()
{
	if (IsActive())
	{
		DrawBubbleBox(GetRegion(), GetActiveColor());
	}
	else
	{
		DrawBubbleBox(GetRegion(), GetInactiveColor());
	}
}

void EditorIconBase::DrawBubbleBox(LHRegion* region, LH3DColor* color)
{
	GatheringText::DrawBubble((float)region->start.x, (float)region->start.y, (float)region->end.x,
	                          (float)region->end.y, EDITOR_ICON_BUBBLE_Z, EDITOR_ICON_BUBBLE_CORNER_SIZE, 0.0f, false,
	                          color->GetColor(), false, LH3D_COLOR_OPAQUE, LH3D_COLOR_OPAQUE);
}

void EditorIconBase::DrawOutlineBox(LHRegion* region, LH3DColor* color)
{
	LHRegion box = *region;
	box.end.x = box.start.x + region->Width();
	box.end.y = box.start.y + EDITOR_ICON_OUTLINE_WIDTH;
	DrawBox(&box, color, LH3D_COLOR_OPAQUE, false);
	box.end.x = box.start.x + EDITOR_ICON_OUTLINE_WIDTH;
	box.end.y = box.start.y + region->Height();
	DrawBox(&box, color, LH3D_COLOR_OPAQUE, false);
	box.Set(region->X2(), region->Y1(), EDITOR_ICON_OUTLINE_WIDTH, region->Height());
	DrawBox(&box, color, LH3D_COLOR_OPAQUE, false);
	box.Set(region->X1(), region->Y2(), region->Width(), EDITOR_ICON_OUTLINE_WIDTH);
	DrawBox(&box, color, LH3D_COLOR_OPAQUE, false);
}
