#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DMesh.h>        /* For LH3DMesh::GetPackedMesh */
#include <Lionhead/LHDialogLib/version_1.0/LHDialogLib.h> /* For LHEditBox */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                  /* For operator new(size_t, const char*, uint32_t) */

#include "EditorIcon.h"
#include "EditorIconPlace.h"
#include "Game3DObject.h"
#include "Object.h"

#define EDITOR_ICON_REQUESTER_MARGIN        10
#define EDITOR_ICON_REQUESTER_WIDTH         180
#define EDITOR_ICON_REQUESTER_HEIGHT        100
#define EDITOR_ICON_REQUESTER_BUTTON_Y      18
#define EDITOR_ICON_REQUESTER_BUTTON_HEIGHT 16
#define EDITOR_ICON_REQUESTER_YES_WIDTH     50
#define EDITOR_ICON_REQUESTER_NO_WIDTH      70
#define EDITOR_ICON_REQUESTER_NO_X          80

#define EDITOR_ICON_TEXT_HEIGHT   14
#define EDITOR_ICON_TEXT_PADDING  4
#define EDITOR_ICON_OBJECT_SIZE   96
#define EDITOR_ICON_OBJECT_MARGIN 4

bool32_t EditorIconShow::ResizeToText = true;

EditorIconShow::EditorIconShow(LHRegion region, const char* text, unsigned long flags, LH3DColor* active_color,
                               LH3DColor* inactive_color, LH3DColor* hilite_color, LH3DColor* text_color)
{
	Flags = flags;
	Region = region;
	Init(text, MSH_INVALID, active_color, inactive_color, hilite_color, text_color);
}

EditorIconShow::EditorIconShow(const LHCoord& coord, const char* text, unsigned long flags, LH3DColor* active_color,
                               LH3DColor* inactive_color, LH3DColor* hilite_color, LH3DColor* text_color)
{
	Flags = flags;
	Region = LHRegion(coord.X(), coord.Y(), 0, EDITOR_ICON_TEXT_HEIGHT);
	Init(text, MSH_INVALID, active_color, inactive_color, hilite_color, text_color);
}

EditorIconShow::~EditorIconShow()
{
	SetG3DObject(MSH_INVALID, false);
}

void EditorIconShow::Init(const char* text, MESH_LIST mesh, LH3DColor* active_color, LH3DColor* inactive_color,
                          LH3DColor* hilite_color, LH3DColor* text_color)
{
	Object = NULL;
	ObjectDirty = false;
	Processed = false;
	TextBuffer[0] = '\0';
	Active = false;
	if (active_color == NULL)
	{
		active_color = &DefaultActiveColor;
	}
	ActiveColor = *active_color;
	if (inactive_color == NULL)
	{
		inactive_color = &DefaultInactiveColor;
	}
	InactiveColor = *inactive_color;
	if (text_color == NULL)
	{
		text_color = &DefaultTextColor;
	}
	TextColor = *text_color;
	RightClicked = false;
	LeftClicked = false;
	SetG3DObject(mesh, false);
	SetText(text);
	Hidden = false;
}

void EditorIconShow::SetG3DObject(MESH_LIST mesh, bool32_t update_region)
{
	if (mesh == MSH_DUMMY)
	{
		mesh = MSH_INVALID;
	}
	if (mesh != MSH_INVALID)
	{
		if (Object == NULL)
		{
			Object = Game3DObject::Create(::Object::Get3DType(mesh));
		}
		if (Object != NULL)
		{
			Object->SetMesh(LH3DMesh::GetPackedMesh(mesh), NULL, NULL);
			LHRegion region = *GetRegion();
			if (update_region)
			{
				GetG3DObjectRegion(region);
			}
			ObjectDirty = false;
		}
	}
	Mesh = mesh;
}

void EditorIconShow::GetG3DObjectRegion(LHRegion& region)
{
	int x = region.X2() - EDITOR_ICON_OBJECT_MARGIN;
	int y = region.Y1() + region.Height() / 2 - EDITOR_ICON_OBJECT_SIZE / 3;
	region.start.Set(x, y);
	region.end.Set(x + EDITOR_ICON_OBJECT_SIZE - 1, y + EDITOR_ICON_OBJECT_SIZE - 1);
}

void EditorIconShow::SetTextToConstant(const char* text)
{
	Flags |= EDITOR_ICON_FLAG_CONSTANT_TEXT;
	SetText(text);
}

void EditorIconShow::SetText(const char* text)
{
	if (Flags & EDITOR_ICON_FLAG_CONSTANT_TEXT)
	{
		if (text != TextBuffer && text != NULL)
		{
			strcpy(TextBuffer, text);
		}
		Text = TextBuffer;
	}
	else
	{
		Text = (char*)text;
	}
	if (Text != NULL && *Text != '\0' && ResizeToText)
	{
		int width = LHSys::TheSystem.text.StringWidth(Text, NULL) + EDITOR_ICON_TEXT_PADDING;
		Region = LHRegion(Region.X1(), Region.Y1(), width, Region.Height());
	}
}

bool32_t EditorIconShow::Process()
{
	bool32_t wasActive = Active;
	RightClicked = false;
	LeftClicked = false;
	Processed = true;
	if (MakeActive())
	{
		if (ObjectDirty && !wasActive)
		{
			SetG3DObject(Mesh, true);
		}
		if (LHSys::TheSystem.mouse.ButtonPressed & LH_MOUSE_BUTTON_LEFT_DOWN)
		{
			LeftClicked = true;
			LHSys::TheSystem.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_LEFT_DOWN;
		}
		if (LHSys::TheSystem.mouse.ButtonPressed & LH_MOUSE_BUTTON_RIGHT_DOWN)
		{
			RightClicked = true;
			LHSys::TheSystem.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_RIGHT_DOWN;
		}
		return true;
	}
	return false;
}

void EditorIconShow::Draw(bool32_t parent_active)
{
	LH3DColor* color = IsActive() ? &ActiveColor : &InactiveColor;
	DrawBox(false);
	DrawTextString(color, GetRegion());
	if (Mesh != MSH_INVALID && IsActive() && Mesh != MSH_SINGING_STONE_CENTER)
	{
		SetG3DObject(Mesh, true);
	}
}

bool32_t EditorIconShow::MakeActive()
{
	LHCoord mousePos = LHSys::TheSystem.mouse.DefaultPos;
	Active = GetRegion()->CoordInRegion(mousePos);
	return Active;
}

void EditorIconShow::SetRegion(EditorIconPlace& place)
{
	GetRegion()->Set(place.X, place.Y, place.GetAvailWidth(), GetRegion()->Height());
	place.Y += GetRegion()->Height();
}

EditorIconBool::EditorIconBool(const LHRegion& region, bool32_t& value, const char* text, const char* false_text,
                               unsigned long flags)
	: EditorIconShow(region, text, flags, NULL, NULL, NULL, NULL), Value(&value)
{
	FalseText = NULL;
	SetFalseText(false_text);
	if (false_text != NULL && LHSys::TheSystem.text.StringWidth((char*)false_text, NULL) >
	                              LHSys::TheSystem.text.StringWidth((char*)text, NULL))
	{
		SetText(false_text);
		Text = (char*)text;
		return;
	}
	SetText(text);
}

EditorIconBool::EditorIconBool(const LHCoord& coord, bool32_t& value, const char* text, const char* false_text,
                               unsigned long flags)
	: EditorIconShow(coord, text, flags, NULL, NULL, NULL, NULL), Value(&value)
{
	FalseText = NULL;
	SetFalseText(false_text);
	if (false_text != NULL && LHSys::TheSystem.text.StringWidth((char*)false_text, NULL) >
	                              LHSys::TheSystem.text.StringWidth((char*)text, NULL))
	{
		SetText(false_text);
		Text = (char*)text;
		return;
	}
	SetText(text);
}

EditorIconBool::~EditorIconBool()
{
	if (FalseText != NULL)
	{
		SetFalseText(NULL);
	}
}

void EditorIconBool::SetFalseText(const char* false_text)
{
	if (FalseText != NULL)
	{
		delete FalseText;
	}
	FalseText = NULL;
	if (false_text != NULL)
	{
		FalseText = NEW(270) char[strlen(false_text) + 1];
		strcpy(FalseText, false_text);
	}
}

bool32_t EditorIconBool::Process()
{
	RightClicked = false;
	LeftClicked = false;
	Processed = true;
	if (MakeActive())
	{
		if (LHSys::TheSystem.mouse.ButtonPressed & LH_MOUSE_BUTTON_LEFT_DOWN)
		{
			LHSys::TheSystem.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_LEFT_DOWN;
			LeftClicked = true;
			SetValue(!GetValue());
		}
		else if (LHSys::TheSystem.mouse.ButtonPressed & LH_MOUSE_BUTTON_RIGHT_DOWN)
		{
			LHSys::TheSystem.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_RIGHT_DOWN;
			RightClicked = true;
			SetValue(!GetValue());
		}
		return true;
	}
	return false;
}

void EditorIconBool::Draw(bool32_t parent_active)
{
	EditorIconShow::Draw(parent_active);
}

char* EditorIconBool::GetText()
{
	if (FalseText != NULL && !GetValue())
	{
		return FalseText;
	}
	return Text;
}

#ifndef VERSION_BW1W100
EditorIconTextBox::EditorIconTextBox(LHRegion* region, char* text, LH3DColor* color) : Region(*region)
{
	Color = *color;
	Text = text;
}

EditorIconRequester::EditorIconRequester(LHRegion* region, char* text, char* title, char* yes_text, char* no_text)
{
	Region = *region;
	Init(text, title, yes_text, no_text);
}

EditorIconRequester::EditorIconRequester(LHCoord* size, char* text, char* title, char* yes_text, char* no_text)
{
	Region = LHRegion(LHSys::GetScreen().Width() / 2 - size->X() / 2, LHSys::GetScreen().Height() / 2 - size->Y() / 2,
	                  size->X(), size->Y());
	Init(text, title, yes_text, no_text);
}

EditorIconRequester::EditorIconRequester(char* text, char* title, char* yes_text, char* no_text)
{
	Region = LHRegion(LHSys::GetScreen().Width() / 2 - EDITOR_ICON_REQUESTER_WIDTH / 2,
	                  LHSys::GetScreen().Height() / 2 - EDITOR_ICON_REQUESTER_HEIGHT / 2, EDITOR_ICON_REQUESTER_WIDTH,
	                  EDITOR_ICON_REQUESTER_HEIGHT);
	Init(text, title, yes_text, no_text);
}

EditorIconRequester::~EditorIconRequester()
{
	if (YesButton != NULL)
	{
		delete YesButton;
	}
	if (NoButton != NULL)
	{
		delete NoButton;
	}
	if (TextBox != NULL)
	{
		delete TextBox;
	}
}

void EditorIconRequester::Init(char* text, char* title, char* yes_text, char* no_text)
{
	int top = Region.start.y + EDITOR_ICON_REQUESTER_MARGIN;
	YesButton = NEW(391) EditorIconShow(LHRegion(Region.start.x + EDITOR_ICON_REQUESTER_MARGIN,
	                                             Region.end.y - EDITOR_ICON_REQUESTER_BUTTON_Y,
	                                             EDITOR_ICON_REQUESTER_YES_WIDTH, EDITOR_ICON_REQUESTER_BUTTON_HEIGHT),
	                                    yes_text, 0, NULL, NULL, NULL, NULL);
	NoButton = NEW(396) EditorIconShow(LHRegion(Region.end.x - EDITOR_ICON_REQUESTER_NO_X,
	                                            Region.end.y - EDITOR_ICON_REQUESTER_BUTTON_Y,
	                                            EDITOR_ICON_REQUESTER_NO_WIDTH, EDITOR_ICON_REQUESTER_BUTTON_HEIGHT),
	                                   no_text, 0, NULL, NULL, NULL, NULL);
	TextRegion = RegionFromCorners(GetRegion()->X1() + EDITOR_ICON_REQUESTER_MARGIN, top,
	                               GetRegion()->X2() - EDITOR_ICON_REQUESTER_MARGIN,
	                               YesButton->GetRegion()->Y1() - EDITOR_ICON_REQUESTER_MARGIN);
	TextBox = NEW(406) EditorIconTextBox(&TextRegion, text, &DefaultInactiveColor);
	ActiveColor = *YesButton->GetActiveColor();
	InactiveColor = *YesButton->GetInactiveColor();
}

bool32_t EditorIconRequester::Process()
{
	LHCoord mousePos = LHSys::TheSystem.mouse.DefaultPos;
	Active = Region.CoordInRegion(mousePos);
	if (YesButton != NULL)
	{
		Active |= YesButton->Process();
	}
	if (NoButton != NULL)
	{
		Active |= NoButton->Process();
	}
	return Active;
}

void EditorIconRequester::Draw(bool32_t parent_active)
{
	DrawBox(&Region, &InactiveColor, LH3D_COLOR_OPAQUE, false);
	DrawBubbleBox(GetRegion(), GetInactiveColor());
	if (TextBox != NULL)
	{
		TextBox->Draw(false);
	}
	if (YesButton != NULL)
	{
		YesButton->Draw(false);
	}
	if (NoButton != NULL)
	{
		NoButton->Draw(false);
	}
}

EditorIconEditBox::EditorIconEditBox(LHRegion* region, const char* text, char* buffer, int max_length,
                                     unsigned long width, unsigned long height, unsigned long flags)
	: EditorIconShow(*region, text, flags, NULL, NULL, NULL, NULL)
{
	Width = width;
	if (width == 0)
	{
		Width = Region.Width();
	}
	Height = height;
	if (height == 0)
	{
		Height = Region.Height();
	}
	Buffer = buffer;
	MaxLength = max_length;
	SetText(buffer);
}

EditorIconEditBox::EditorIconEditBox(const LHCoord& coord, const char* text, char* buffer, int max_length,
                                     unsigned long width, unsigned long height, unsigned long flags)
	: EditorIconShow(coord, text, flags, NULL, NULL, NULL, NULL)
{
	Width = width;
	if (width == 0)
	{
		Width = Region.Width();
	}
	Height = height;
	if (height == 0)
	{
		Height = Region.Height();
	}
	Buffer = buffer;
	MaxLength = max_length;
	SetText(buffer);
}

bool32_t EditorIconEditBox::Process()
{
	RightClicked = false;
	LeftClicked = false;
	Processed = true;
	if (MakeActive())
	{
		if (LHSys::TheSystem.mouse.ButtonPressed & LH_MOUSE_BUTTON_LEFT_DOWN)
		{
			LHSys::TheSystem.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_LEFT_DOWN;
			LHEditBox(Text, GetRegion()->X1(), GetRegion()->Y1(), Width, Height, Buffer, MaxLength, Buffer);
			LeftClicked = true;
		}
		if (LHSys::TheSystem.mouse.ButtonPressed & LH_MOUSE_BUTTON_RIGHT_DOWN)
		{
			LHSys::TheSystem.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_RIGHT_DOWN;
			RightClicked = true;
		}
		return true;
	}
	return false;
}

void EditorIconEditBox::Draw(bool32_t parent_active)
{
	if (IsActive())
	{
		DrawBox(GetRegion(), GetActiveColor(), LH3D_COLOR_OPAQUE, false);
		DrawTextString(GetActiveColor(), GetRegion());
	}
	else
	{
		DrawBox(GetRegion(), GetInactiveColor(), LH3D_COLOR_OPAQUE, false);
		DrawTextString(GetInactiveColor(), GetRegion());
	}
}
#endif
