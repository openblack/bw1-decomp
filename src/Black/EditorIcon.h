#ifndef BW1_DECOMP_EDITOR_ICON_INCLUDED_H
#define BW1_DECOMP_EDITOR_ICON_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */
#include <stdio.h>  /* For sprintf */
#include <windows.h>

#include <chlasm/AllMeshes.h>                       /* For enum MESH_LIST */
#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHRegion.h>  /* For struct LHRegion */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>         /* For LHSys */
#include <re_common.h>                              /* For bool32_t, CLAMP */

#include "EditorIconBase.h" /* For class EditorIconBase */

#define EDITOR_ICON_TEXT_SIZE 0x100

#define EDITOR_ICON_SLIDER_MAX_BUTTON_SIZE 16.0f
#define EDITOR_ICON_SLIDER_MIN_BUTTON_SIZE 5.0f

enum EDITOR_ICON_FLAGS
{
	EDITOR_ICON_FLAG_CONSTANT_TEXT = 0x2,
};

// Forward Declares

class EditorIconPlace;
class EditorInitialisedMenu;
class Game3DObject;
struct LHCoord;

class EditorIconShow : public EditorIconBase
{
public:
	LHRegion      Region; /* 0x4 */
	unsigned long Flags;
	Game3DObject* Object; /* 0x18 */
	bool32_t      ObjectDirty;
	LH3DColor     ActiveColor; /* 0x20 */
	LH3DColor     InactiveColor;
	LH3DColor     TextColor;
	char*         Text;
	bool32_t      Active; /* 0x30 */
	bool32_t      LeftClicked;
	bool32_t      RightClicked;
	bool32_t      Processed;
	bool32_t      Hidden; /* 0x40 */
	MESH_LIST     Mesh;
	char          TextBuffer[EDITOR_ICON_TEXT_SIZE];

	// BW1W120 00be918c
	static bool32_t ResizeToText;

	// Constructors

	// BW1W120 0051fb80 BW1M119 012baa00
	EditorIconShow(const LHCoord& coord, const char* text, unsigned long flags, LH3DColor* active_color,
	               LH3DColor* inactive_color, LH3DColor* hilite_color, LH3DColor* text_color);
	// BW1W120 0051fb20 BW1M119 012bab40
	EditorIconShow(LHRegion region, const char* text, unsigned long flags, LH3DColor* active_color,
	               LH3DColor* inactive_color, LH3DColor* hilite_color, LH3DColor* text_color);

	// Destructor

	// BW1W120 0051fbe0 BW1M119 012ba970
	~EditorIconShow();

	// Override methods

	// BW1W120 00414c10 BW1M119 010a7f50
	virtual bool32_t IsActive() { return Active; }
	// BW1W120 00414c20 BW1M119 010a5760
	virtual LHRegion* GetRegion() { return &Region; }
	// BW1W120 0051fe30 BW1M119 012ba220
	virtual bool32_t Process();
	// BW1W120 0051fea0 BW1M119 012ba110
	virtual void Draw(bool32_t parent_active);
	// BW1W120 00414c30 BW1M119 010a7f90
	virtual LH3DColor* GetTextColor() { return &TextColor; }
	// BW1W120 00414c40 BW1M119 010a7fd0
	virtual LH3DColor* GetActiveColor() { return &ActiveColor; }
	// BW1W120 00414c50 BW1M119 010a8010
	virtual LH3DColor* GetInactiveColor() { return &InactiveColor; }
	// BW1W120 004cf8f0 BW1M119 01246a00
	virtual char* GetText() { return Text; }

	// Virtual methods

	// BW1W120 0051ff40 BW1M119 012b9f40
	virtual void SetRegion(EditorIconPlace& place);
	// BW1W120 0051ff00 BW1M119 012ba060
	virtual bool32_t MakeActive();

	// Non-virtual methods

	// BW1W120 inlined BW1M119 010a60e0
	void SetRegion(const LHRegion& region) { Region = region; }
	// BW1W120 0051fbf0 BW1M119 012ba7b0
	void Init(const char* text, MESH_LIST mesh, LH3DColor* active_color, LH3DColor* inactive_color,
	          LH3DColor* hilite_color, LH3DColor* text_color);
	// BW1W120 0051fc70 BW1M119 012ba630
	void SetG3DObject(MESH_LIST mesh, bool32_t update_region);
	// BW1W120 0051fd30 BW1M119 012ba550
	void GetG3DObjectRegion(LHRegion& region);
	// BW1W120 0051fd90 BW1M119 012ba330
	void SetText(const char* text);
	// BW1W120 0051fd70 BW1M119 012ba4e0
	void SetTextToConstant(const char* text);
};
static_assert(sizeof(EditorIconShow) == 0x148, "Data type is of wrong size");

class EditorIconBool : public EditorIconShow
{
public:
	char*     FalseText; /* 0x148 */
	bool32_t* Value;

	// BW1W120 0051ffc0 BW1M119 null
	EditorIconBool(const LHRegion& region, bool32_t& value, const char* text, const char* false_text,
	               unsigned long flags);
	// BW1W120 005200b0 BW1M119 012b9de0
	EditorIconBool(const LHCoord& coord, bool32_t& value, const char* text, const char* false_text,
	               unsigned long flags);

	// BW1W120 00520150 BW1M119 012b9d30
	~EditorIconBool();

	// BW1W120 00520200 BW1M119 012b9bc0
	virtual bool32_t Process();
	// BW1W120 00520270 BW1M119 012b9b70
	virtual void Draw(bool32_t parent_active);
	// BW1W120 00520280 BW1M119 012b9aa0
	virtual char* GetText();

	// BW1W120 00520070 BW1M119 012b9b30
	virtual bool32_t GetValue() { return *Value; }
	// BW1W120 00520080 BW1M119 012b9cf0
	virtual void SetValue(bool32_t value) { *Value = value; }
	// BW1W120 00520090 BW1M119 012baca0
	virtual bool32_t IsActive() { return Active || *Value; }

	// BW1W120 00520180 BW1M119 inlined
	void SetFalseText(const char* false_text);
};
static_assert(sizeof(EditorIconBool) == 0x150, "Data type is of wrong size");

class EditorIconTextBox : public EditorIconBase
{
public:
	LHRegion  Region; /* 0x4 */
	LH3DColor Color;  /* 0x14 */
	char*     Text;

	// BW1W120 005202b0 BW1M119 null
	EditorIconTextBox(LHRegion* region, char* text, LH3DColor* color);

	// BW1W120 00520330 BW1M119 null
	virtual bool32_t IsActive() { return false; }
	// BW1W120 00520340 BW1M119 null
	virtual LHRegion* GetRegion() { return &Region; }
	// BW1W120 00520350 BW1M119 null
	virtual bool32_t Process() { return true; }
	// BW1W120 00520360 BW1M119 null
	virtual char* GetText() { return Text; }
	// BW1W120 00520370 BW1M119 null
	virtual void Draw(bool32_t parent_active)
	{
		DrawBox(false);
		DrawTextString(NULL, GetRegion());
	}
};
static_assert(sizeof(EditorIconTextBox) == 0x1c, "Data type is of wrong size");

class EditorIconRequester : public EditorIconBase
{
public:
	LHRegion           Region;     /* 0x4 */
	LHRegion           TextRegion; /* 0x14 */
	bool32_t           Active;     /* 0x24 */
	LH3DColor          ActiveColor;
	LH3DColor          InactiveColor;
	uint32_t           field_0x30;
	EditorIconTextBox* TextBox; /* 0x34 */
	EditorIconShow*    NoButton;
	EditorIconShow*    YesButton;

	// BW1W120 00520390 BW1M119 null
	EditorIconRequester(LHRegion* region, char* text, char* title, char* yes_text, char* no_text);
	// BW1W120 00520420 BW1M119 null
	EditorIconRequester(LHCoord* size, char* text, char* title, char* yes_text, char* no_text);
	// BW1W120 005204a0 BW1M119 null
	EditorIconRequester(char* text, char* title, char* yes_text, char* no_text);

	// BW1W120 00520510 BW1M119 null
	~EditorIconRequester();

	// BW1W120 005203f0 BW1M119 null
	virtual LHRegion* GetRegion() { return &Region; }
	// BW1W120 005206c0 BW1M119 null
	virtual bool32_t Process();
	// BW1W120 00520710 BW1M119 null
	virtual void Draw(bool32_t parent_active);
	// BW1W120 00520400 BW1M119 null
	virtual LHRegion* GetTextRegion() { return &TextRegion; }
	// BW1W120 00520410 BW1M119 null
	virtual bool32_t IsActive() { return Active; }

	// BW1W120 00520560 BW1M119 null
	void Init(char* text, char* title, char* yes_text, char* no_text);

	// BW1W120 inlined BW1M119 null
	static LHRegion RegionFromCorners(long x1, long y1, long x2, long y2)
	{
		LHRegion region;
		region.start.x = x1;
		region.start.y = y1;
		region.end.x = x2;
		region.end.y = y2;
		return region;
	}
};
static_assert(sizeof(EditorIconRequester) == 0x40, "Data type is of wrong size");

class EditorIconEditBox : public EditorIconShow
{
public:
	int           MaxLength; /* 0x148 */
	char*         Buffer;
	unsigned long Width;
	unsigned long Height;

	// BW1W120 00520770 BW1M119 null
	EditorIconEditBox(LHRegion* region, const char* text, char* buffer, int max_length, unsigned long width,
	                  unsigned long height, unsigned long flags);
	// BW1W120 00520810 BW1M119 null
	EditorIconEditBox(const LHCoord& coord, const char* text, char* buffer, int max_length, unsigned long width,
	                  unsigned long height, unsigned long flags);

	// BW1W120 00520890 BW1M119 null
	virtual bool32_t Process();
	// BW1W120 00520920 BW1M119 null
	virtual void Draw(bool32_t parent_active);
};
static_assert(sizeof(EditorIconEditBox) == 0x158, "Data type is of wrong size");

template <typename T> class EditorIconButton : public EditorIconShow
{
public:
	EditorInitialisedMenu* Menu; /* 0x148 */
	T*                     Owner;
	bool32_t               HasParameter;
	void (T::*Callback)(EditorInitialisedMenu* menu);
	void (T::*ParameterCallback)(EditorInitialisedMenu* menu, unsigned long parameter);
	void (*ProcessFunction)(EditorIconButton<T>* button);
	unsigned long Parameter;

	// BW1W120 inlined BW1M119 inlined
	EditorIconButton(const LHCoord& coord, const char* text, T* owner, void (T::*callback)(EditorInitialisedMenu* menu),
	                 LH3DColor* active_color = &DefaultActiveColor, LH3DColor* inactive_color = &DefaultInactiveColor,
	                 LH3DColor* hilite_color = &DefaultHiliteColor, LH3DColor* text_color = &DefaultTextColor)
		: EditorIconShow(coord, text, 0, active_color, inactive_color, hilite_color, text_color)
	{
		Menu = NULL;
		Owner = owner;
		HasParameter = false;
		Callback = callback;
		SetTextToConstant(text);
		ProcessFunction = NULL;
	}
	// BW1W120 inlined BW1M119 inlined
	EditorIconButton(const LHCoord& coord, const char* text, T* owner,
	                 void (T::*callback)(EditorInitialisedMenu* menu, unsigned long parameter), unsigned long parameter,
	                 LH3DColor* active_color = &DefaultActiveColor, LH3DColor* inactive_color = &DefaultInactiveColor,
	                 LH3DColor* hilite_color = &DefaultHiliteColor, LH3DColor* text_color = &DefaultTextColor)
		: EditorIconShow(coord, text, 0, active_color, inactive_color, hilite_color, text_color)
	{
		Menu = NULL;
		Owner = owner;
		HasParameter = true;
		ParameterCallback = callback;
		Parameter = parameter;
		SetTextToConstant(text);
		ProcessFunction = NULL;
	}

	// BW1W120 004d0220 BW1M119 01245cd0
	virtual bool32_t Process()
	{
		LeftClicked = false;
		RightClicked = false;
		Processed = true;
		if (MakeActive())
		{
			if (ProcessFunction != NULL)
			{
				ProcessFunction(this);
			}
			if (LHSys.mouse.ButtonPressed & LH_MOUSE_BUTTON_LEFT_DOWN)
			{
				LeftClicked = true;
				LHSys.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_LEFT_DOWN;
				if (HasParameter)
				{
					(Owner->*ParameterCallback)(Menu, Parameter);
				}
				else
				{
					(Owner->*Callback)(Menu);
				}
			}
			if (LHSys.mouse.ButtonPressed & LH_MOUSE_BUTTON_RIGHT_DOWN)
			{
				RightClicked = true;
				LHSys.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_RIGHT_DOWN;
			}
			return true;
		}
		return false;
	}
};

template <typename T, typename U> class EditorIconNumber : public EditorIconShow
{
public:
	T*       Value; /* 0x148 */
	T        Max;
	T        Min;
	U        Step;
	bool32_t Wrap;
	char     NumberText[EDITOR_ICON_TEXT_SIZE];

	// BW1W120 004169e0 BW1M119 010a68f0
	EditorIconNumber(LHRegion region, T& value, T min, T max, U step, const char* text, unsigned long flags,
	                 bool32_t wrap, int unused, LH3DColor* active_color, LH3DColor* inactive_color,
	                 LH3DColor* hilite_color, LH3DColor* text_color);

	// BW1W120 00416700 BW1M119 010a5e90
	virtual T GetValue() { return *Value; }
	// BW1W120 00416710 BW1M119 010a8210
	virtual char* GetText()
	{
		if (Text != NULL)
		{
			sprintf(NumberText, Text, GetValue());
			return NumberText;
		}
		return NULL;
	}

	// BW1W120 00416a70 BW1M119 010a7ea0
	virtual void SetValue(T value)
	{
		if (value < Min)
		{
			if (Wrap)
			{
				*Value = Max;
			}
			else
			{
				*Value = Min;
			}
		}
		else if (value > Max)
		{
			if (Wrap)
			{
				*Value = Min;
			}
			else
			{
				*Value = Max;
			}
		}
		else
		{
			*Value = value;
		}
	}
	// BW1W120 00416b00 BW1M119 010a82c0
	virtual bool32_t Process()
	{
		LeftClicked = false;
		RightClicked = false;
		Processed = true;
		if (MakeActive())
		{
			if (LHSys.mouse.ButtonPressed & LH_MOUSE_BUTTON_LEFT_DOWN)
			{
				LeftClicked = true;
				LHSys.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_LEFT_DOWN;
				SetValue(GetValue() + Step);
			}
			if (LHSys.mouse.ButtonPressed & LH_MOUSE_BUTTON_RIGHT_DOWN)
			{
				RightClicked = true;
				LHSys.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_RIGHT_DOWN;
				SetValue(GetValue() - Step);
			}
			return true;
		}
		return false;
	}
};

template <typename T, typename U>
EditorIconNumber<T, U>::EditorIconNumber(LHRegion region, T& value, T min, T max, U step, const char* text,
                                         unsigned long flags, bool32_t wrap, int unused, LH3DColor* active_color,
                                         LH3DColor* inactive_color, LH3DColor* hilite_color, LH3DColor* text_color)
	: EditorIconShow(region, text, flags, active_color, inactive_color, hilite_color, text_color)
{
	Value = &value;
	Min = min;
	Max = max;
	Step = step;
	Wrap = wrap;
}

template <typename T> class EditorIconSlider : public EditorIconNumber<T, T>
{
public:
	LHRegion  ButtonRegion; /* 0x25c */
	LH3DColor ButtonColor;
	T         PageStep;
	bool32_t  Dragging;

	// BW1W120 inlined BW1M119 inlined
	EditorIconSlider(LHRegion region, T& value, T min, T max, T step, const char* text, unsigned long flags,
	                 bool32_t wrap, int unused, LH3DColor* active_color, LH3DColor* inactive_color,
	                 LH3DColor* hilite_color, LH3DColor* text_color)
		: EditorIconNumber<T, T>(region, value, min, max, step, text, flags, wrap, unused, active_color, inactive_color,
	                             hilite_color, text_color)
	{
		PageStep = step;
		Dragging = false;
		ButtonColor.Set(0x1f, 0x5d, 0x5e, 0x54);
		ButtonColor.Set(0x7f, 0x5d, 0x5e, 0x54);
		SetButtonPosition();
		SetRegion(region);
	}

	// BW1W120 00416060 BW1M119 010a4cd0
	virtual void Draw(bool32_t parent_active)
	{
		bool32_t mouseOverTextWasEmpty = MouseOverText == NULL;
		EditorIconShow::Draw(false);
		if (MouseOverText != NULL && mouseOverTextWasEmpty)
		{
			MouseOverText = NULL;
		}
		DrawBox(&ButtonRegion, &ButtonColor, ButtonColor.a, false);
	}
	// BW1W120 004160c0 BW1M119 010a4d80
	virtual bool32_t Process()
	{
		bool32_t processed = false;
		Processed = true;
		LeftClicked = false;
		RightClicked = false;
		if (MakeActive())
		{
			if (LHSys.mouse.ButtonPressed & LH_MOUSE_BUTTON_LEFT_DOWN)
			{
				LeftClicked = true;
				Dragging = true;
				if (ButtonRegion.CoordInRegion(LHSys.mouse.Pos()))
				{
					LHSys.mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_LEFT_DOWN;
					Dragging = true;
				}
				else
				{
					SetValue(GetMouseValue());
				}
			}
			processed = true;
		}
		if (Dragging)
		{
			LeftClicked = true;
			SetValue(GetMouseValue());
			if (LHSystem::GetMouse().Buttons & LH_MOUSE_BUTTON_LEFT_DOWN)
			{
				Dragging = true;
			}
			else
			{
				Dragging = false;
			}
			return true;
		}
		SetButtonPosition();
		return processed;
	}
	// BW1W120 00416410 BW1M119 010a57f0
	virtual void SetValue(T value)
	{
		EditorIconNumber<T, T>::SetValue(value);
		SetButtonPosition();
	}

	// BW1W120 inlined BW1M119 010a5690
	float GetBoxX() { return (float)GetRegion()->X1(); }
	// BW1W120 inlined BW1M119 010a5600
	float GetBoxY() { return (float)GetRegion()->Y1(); }
	// BW1W120 inlined BW1M119 010a6660
	float GetBoxWidth() { return (float)GetRegion()->Width(); }
	// BW1W120 inlined BW1M119 010a6720
	float GetBoxHeight() { return (float)GetRegion()->Height(); }
	// BW1W120 00416b80 BW1M119 010a5d10
	float GetBoxStart();
	// BW1W120 00416bc0 BW1M119 010a5bf0
	float GetBoxSize();
	// BW1W120 00416c20 BW1M119 010a5ee0
	bool32_t IsBoxVertical();
	// BW1W120 inlined BW1M119 010a57a0
	float GetValueRange() { return Max - Min; }
	// BW1W120 inlined BW1M119 null
	T GetPageStep() { return PageStep; }
	// BW1W120 inlined BW1M119 010a5fd0
	float GetMousePos()
	{
		if (IsBoxVertical())
		{
			return (float)LHSys.mouse.Pos().y;
		}
		return (float)LHSys.mouse.Pos().x;
	}
	// BW1W120 inlined BW1M119 inlined
	T GetMouseValue()
	{
		float mouse = GetMousePos();
		if (IsBoxVertical())
		{
			if (!Dragging)
			{
				if (mouse < ButtonRegion.Y1())
				{
					return GetValue() - PageStep;
				}
				if (mouse > ButtonRegion.Y2())
				{
					return GetValue() + PageStep;
				}
			}
		}
		else
		{
			if (!Dragging)
			{
				if (mouse < ButtonRegion.X1())
				{
					return GetValue() - PageStep;
				}
				if (mouse > ButtonRegion.X2())
				{
					return GetValue() + PageStep;
				}
			}
		}
		float position = (mouse - GetBoxStart()) / GetBoxSize();
		CLAMP(position, 0.0f, 1.0f);
		float range = Max - Min;
		return position * range + Min;
	}
	// BW1W120 00416750 BW1M119 010a6140
	void SetButtonPosition()
	{
		float size = GetBoxSize();
		float range = Max - Min;
		float position = (GetValue() - Min) / range;
		float x = (float)GetRegion()->X1();
		float y = (float)GetRegion()->Y1();
		float width;
		float height;
		if (IsBoxVertical())
		{
			y = size * position + y;
			width = GetBoxWidth();
			height = size * (GetPageStep() / GetValueRange());
			height = min(EDITOR_ICON_SLIDER_MAX_BUTTON_SIZE, height);
			y -= height * 0.5f;
		}
		else
		{
			x = size * position + x;
			width = size * (GetPageStep() / GetValueRange());
			width = min(EDITOR_ICON_SLIDER_MAX_BUTTON_SIZE, width);
			height = GetBoxHeight();
			x -= width * 0.5f;
		}
		if (width < EDITOR_ICON_SLIDER_MIN_BUTTON_SIZE)
		{
			width = EDITOR_ICON_SLIDER_MIN_BUTTON_SIZE;
		}
		if (GetRegion()->X1() > x)
		{
			x = (float)GetRegion()->X1();
		}
		if (x + width > GetRegion()->X2())
		{
			x = GetRegion()->X2() - width;
		}
		if (GetRegion()->Y1() > y)
		{
			y = (float)GetRegion()->Y1();
		}
		if (y + height > GetRegion()->Y2())
		{
			y = GetRegion()->Y2() - height;
		}
		ButtonRegion.SetXYWH((long)x, (long)y, (long)width, (long)height);
	}
};

template <typename T> float EditorIconSlider<T>::GetBoxStart()
{
	if (IsBoxVertical())
	{
		return (float)GetRegion()->Y1();
	}
	return (float)GetRegion()->X1();
}

template <typename T> float EditorIconSlider<T>::GetBoxSize()
{
	if (IsBoxVertical())
	{
		return GetBoxHeight();
	}
	return GetBoxWidth();
}

template <typename T> bool32_t EditorIconSlider<T>::IsBoxVertical()
{
	return GetRegion()->Height() > GetRegion()->Width();
}

#endif /* BW1_DECOMP_EDITOR_ICON_INCLUDED_H */
