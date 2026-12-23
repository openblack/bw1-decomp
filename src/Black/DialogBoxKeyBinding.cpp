#include "DialogBoxKeyBinding.h"

#include <wchar.h>
#include <windows.h> /* For HINSTANCE */

#include <chlasm/HelpTextEnums.h>        /* For HELP_TEXT_* */
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <Lionhead/LHLib/ver5.0/LHKey.h>     /* For LH_MOD_ALT, LH_MOD_CTRL, LH_MOD_SHIFT */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>  /* For LHSys */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h> /* For UNICODE_sprintf */

#include "ControlMap.h"
#include "camerahelp.h"
#include <Lionhead/LH3DLib/development/LH3DText.h> /* For struct GatheringText */

#include "FrontEnd.h" /* For AddOptionsTabs */
#include "Game.h"
#include "HelpProfile.h"
#include "Interface.h" /* For GInterface */
#include "HelpText.h"
#include "alexmfc.h"

#ifdef VERSION_BW1W130
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 31)
#endif

// BW1W120 00cc6254
static bool ListeningForInput;
// BW1W120 00cc6250
static bool32_t HasPendingBinding;
// BW1W120 00be8bdc
static BINDABLE_ACTIONS SelectedAction = BINDABLE_ACTION_NONE;

// BW1W120 00512c90 BW1M119 null
void RefreshKeyBindingList(SetupBox* box);

DialogBoxKeyBinding::DialogBoxKeyBinding() {}

DialogBoxKeyBinding::~DialogBoxKeyBinding() {}

uint32_t __stdcall DialogBoxKeyBinding::ListBoxDraw(SetupList* list, int index, int x_min, int y_min, int x_max,
                                                    int y_max, int clip_min, int clip_max)
{
	if (GGame::g_game->control_map->IsMouseButtonAssignedToAction((BINDABLE_ACTIONS)index))
	{
		if (clip_min < y_min || clip_max > y_max)
			return true;
		SetupThing::adjust(x_min, y_min);
		SetupThing::adjust(x_max, y_max);
		if (list->text_size != 0 && clip_max - clip_min > list->text_size)
			clip_max = clip_min + list->text_size;
		clip_min = SetupThing::adjusty(clip_min);
		clip_max = SetupThing::adjusty(clip_max);
		wchar_t* label = list->item_labels[index];
		int      nameLength = 0;
		wchar_t* paren;
		for (paren = label; *paren != L'\0'; paren++)
		{
			if (*paren == L'(')
			{
				nameLength -= DIALOG_BOX_KEY_BINDING_MOUSE_TEXT_INDENT;
				break;
			}
			nameLength++;
		}
		int labelWidth = (int)SetupThing::Font->GetStringWidth(label, wcslen(label), list->text_size, 1.0f);
		if (labelWidth > x_max - x_min)
			labelWidth = x_max - x_min;
		int x;
		if (*paren != L'\0')
		{
			int nameWidth = (int)SetupThing::Font->GetStringWidth(label, nameLength, list->text_size, 1.0f);
			if (nameWidth > x_max - x_min)
				nameWidth = x_max - x_min;
			x = (x_min - labelWidth + x_max) / 2 + nameWidth;
		}
		else
		{
			x = (x_min - labelWidth + x_max) / 2 + labelWidth;
		}
		CameraHelp::DrawMouse((CH_CLICKTYPE)GGame::g_game->control_map->GetClickTypeForAction((BINDABLE_ACTIONS)index),
		                      (CH_MOUSETYPE)HelpProfile::GetMouseType(), CH_ANIMTYPE_NONE, x, clip_min,
		                      clip_max - clip_min, (SetupThing::DrawAlpha << 24) + 0xffffff);
	}
#ifdef VERSION_BW1W130
	else if (LHSystem::GloveActive &&
	         (index == BINDABLE_ACTION_ZOOM_TO_TEMPLE || index == BINDABLE_ACTION_ZOOM_TO_CREATURE ||
	          index == BINDABLE_ACTION_LEASH_UNLEASH_CREATURE))
	{
		if (clip_min < y_min || clip_max > y_max)
			return true;
		SetupThing::adjust(x_min, y_min);
		SetupThing::adjust(x_max, y_max);
		if (list->text_size != 0 && clip_max - clip_min > list->text_size)
			clip_max = clip_min + list->text_size;
		clip_min = SetupThing::adjusty(clip_min);
		clip_max = SetupThing::adjusty(clip_max);
		wchar_t* label = list->item_labels[index];
		int      nameLength = 0;
		wchar_t* paren;
		for (paren = label; *paren != L'\0'; paren++)
		{
			if (*paren == L'(')
			{
				nameLength -= DIALOG_BOX_KEY_BINDING_MOUSE_TEXT_INDENT;
				break;
			}
			nameLength++;
		}
		int labelWidth = (int)SetupThing::Font->GetStringWidth(label, wcslen(label), list->text_size, 1.0f);
		if (labelWidth > x_max - x_min)
			labelWidth = x_max - x_min;
		int x;
		if (*paren != L'\0')
		{
			int nameWidth = (int)SetupThing::Font->GetStringWidth(label, nameLength, list->text_size, 1.0f);
			if (nameWidth > x_max - x_min)
				nameWidth = x_max - x_min;
			x = (x_min - labelWidth + x_max) / 2 + nameWidth;
		}
		else
		{
			x = (x_min - labelWidth + x_max) / 2 + labelWidth;
		}
		CameraHelp::DrawMouse((CH_CLICKTYPE)index, (CH_MOUSETYPE)HelpProfile::GetMouseType(), CH_ANIMTYPE_NONE, x,
		                      clip_min, clip_max - clip_min, (SetupThing::DrawAlpha << 24) + 0xffffff);
	}
#endif
	return true;
}

void DialogBoxKeyBinding::Init(uint32_t background_style, uint32_t tall_background,
                               void(__stdcall* callback)(int, SetupBox*, SetupControl*, int, int))
{
	DialogBoxBase::Init(background_style, tall_background, callback);
	SetupStaticText* title = NEW(64) SetupStaticText(
		DIALOG_BOX_KEY_BINDING_CONTROL_ID_TITLE, 100, 60, 600, 100,
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_CONTROLTITLE), TEXTJUSTIFY_CENTRE_BREAK);
	title->text_size = GetBigTextSize();
	ActionList = NEW(65) SetupList(DIALOG_BOX_KEY_BINDING_CONTROL_ID_ACTION_LIST, 100, 120, 600, 320);
	ActionList->text_size = (GetBigTextSize() + GetMidTextSize()) / 2;
	LoadDefaultsButton =
		NEW(67) SetupButton(DIALOG_BOX_KEY_BINDING_CONTROL_ID_LOAD_DEFAULTS, 260, 530, 280, 40,
	                        HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_LOADDEFAULTS), 0);
	BackButton = NEW(68) SetupBigButton(DIALOG_BOX_KEY_BINDING_CONTROL_ID_BACK, 30, 530,
	                                    HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_BACK), 40, 0,
	                                    BBSTYLE_LEFT_ARROW);
	BackButton->text_size = GetMidTextSize();
	ActionList->CentredText = true;
	ActionList->IgnoreKeys = true;
	HasPendingBinding = false;
	LoadDefaultsButton->text_size = GetMidTextSize();
	ActionList->ListBoxDrawAfterText = true;
	AddOptionsTabs(OPTIONS_TAB_KEY_BINDING);
}

void DialogBoxKeyBinding::Destroy()
{
	DialogBoxBase::Destroy();
}

void DialogBoxKeyBinding::InitControls()
{
	wchar_t    text[0x100];
	SetupList* list = ActionList;
	int        scrollPosition = list->ScrollPosition;
	int        selectedIndex = list->SelectedIndex;
	while (list->NumItems > 0)
		list->DeleteString(list->NumItems - 1);
	for (uint32_t i = 0; i < _BINDABLE_ACTION_SIZE; i++)
	{
		GGame::g_game->control_map->GetText(i, text);
		ActionList->InsertString(i, text);
		ActionList->SetListBoxDraw(i, ListBoxDraw);
		GGame::g_game->control_map->GetClickTypeForAction((BINDABLE_ACTIONS)i);
	}
	ActionList->ScrollPosition = scrollPosition;
	ActionList->SelectedIndex = selectedIndex;
	HasPendingBinding = false;
}

void RefreshKeyBindingList(SetupBox* box)
{
	if (ListeningForInput && box->FindControl(DIALOG_BOX_KEY_BINDING_CONTROL_ID_ACTION_LIST))
		GGame::g_game->dialog_box_key_binding->InitControls();
}

void __stdcall DialogBoxKeyBinding::ControlCallback(int event, SetupBox* box, SetupControl* control, int x, int y)
{
	wchar_t displayText[0x40];
	wchar_t actionName[0x100];
	wchar_t message[0x100];
	ProcessOptionsTabs(event, box, control, x, y);
	switch (event)
	{
	case SETUP_MESSAGE_DOUBLE_CLICK:
		if (control->id != DIALOG_BOX_KEY_BINDING_CONTROL_ID_ACTION_LIST)
			return;
#ifdef VERSION_BW1W130
		if (LHSystem::GloveActive &&
		    (SelectedAction == BINDABLE_ACTION_MOVE || SelectedAction == BINDABLE_ACTION_ACTION ||
		     SelectedAction == BINDABLE_ACTION_ZOOM_ON || SelectedAction == BINDABLE_ACTION_ZOOM_OUT ||
		     SelectedAction == BINDABLE_ACTION_ZOOM_IN || SelectedAction == BINDABLE_ACTION_ROTATE_AROUND_MOUSE_ON ||
		     SelectedAction == BINDABLE_ACTION_ZOOM_TO_TEMPLE || SelectedAction == BINDABLE_ACTION_ZOOM_TO_CREATURE ||
		     SelectedAction == BINDABLE_ACTION_LEASH_UNLEASH_CREATURE))
			return;
#endif
		if (((SetupList*)control)->SelectedIndex == SelectedAction)
		{
			ListeningForInput = true;
			NewKey.SetKey(KB_NONE, KB_NONE);
			NewMouse.SetMouseButton(ControlMouse::MOUSE_CONTROL_BUTTON_NONE);
			GGame::g_game->control_map->GetNameForAction(SelectedAction, message);
			swprintf(actionName, L"%s %s:",
			         HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_KEYREMINDER), message);
			box->MessageBoxA(actionName, MSGBOXSTYLE_OK_CANCEL, DIALOG_BOX_KEY_BINDING_CONTROL_ID_BIND_CONFIRM);
			box->ActiveWhileOnHold = true;
			box->SetFocusControl(control);
		}
		return;
	case SETUP_MESSAGE_MESSAGE_BOX_RESULT:
		if (y == DIALOG_BOX_KEY_BINDING_CONTROL_ID_BIND_CONFIRM)
		{
			if (x == SETUP_MESSAGE_BOX_ID_OK)
			{
				SetupList* list = (SetupList*)box->FindControl(DIALOG_BOX_KEY_BINDING_CONTROL_ID_ACTION_LIST);
				if (HasPendingBinding)
					GGame::g_game->control_map->SetMouseButton(list->SelectedIndex, NewMouse.code);
				else
					GGame::g_game->control_map->SetKey(list->SelectedIndex, NewKey.key, NewKey.keymod);
				GGame::g_game->dialog_box_key_binding->InitControls();
			}
			ListeningForInput = false;
		}
		else if (y == DIALOG_BOX_KEY_BINDING_CONTROL_ID_LOAD_DEFAULTS_CONFIRM)
		{
			if (x == SETUP_MESSAGE_BOX_ID_OK)
			{
				GGame::g_game->control_map->LoadDefaults();
				GGame::g_game->dialog_box_key_binding->InitControls();
			}
		}
		return;
	case SETUP_MESSAGE_UPDATE: {
		if (!ListeningForInput)
			return;
		SetupControl* okButton = box->FindControl(SETUP_MESSAGE_BOX_ID_OK);
		SetupControl* cancelButton = box->FindControl(SETUP_MESSAGE_BOX_ID_CANCEL);
		if (okButton == NULL || cancelButton == NULL)
			return;
		if (okButton->HitTest(x, y) || cancelButton->HitTest(x, y))
			return;
		if (LHSystem::GetMouse().Buttons & LH_MOUSE_BUTTON_LEFT_DOWN)
		{
			NewMouseButton = ControlMouse::MOUSE_CONTROL_BUTTON_LEFT;
			HasPendingBinding = true;
		}
		else if (LHSystem::GetMouse().Buttons & LH_MOUSE_BUTTON_RIGHT_DOWN)
		{
			NewMouseButton = ControlMouse::MOUSE_CONTROL_BUTTON_RIGHT;
			HasPendingBinding = true;
		}
		else if (LHSystem::GetMouse().Buttons & LH_MOUSE_BUTTON_MIDDLE_DOWN)
		{
			NewMouseButton = ControlMouse::MOUSE_CONTROL_BUTTON_MIDDLE;
			HasPendingBinding = true;
		}
		else if (LHSystem::GetMouse().MouseWheelAccum != 0)
		{
			NewMouseButton = LHSystem::GetMouse().MouseWheelAccum < 0 ? ControlMouse::MOUSE_CONTROL_BUTTON_WHEEL_DOWN
			                                                          : ControlMouse::MOUSE_CONTROL_BUTTON_WHEEL_UP;
			LHSystem::GetMouse().MouseWheelAccum = 0;
			HasPendingBinding = true;
		}
		else if (!HasPendingBinding)
			return;
		NewMouse.SetMouseButton(NewMouseButton);
		NewMouse.GetDisplayText(displayText);
		GGame::g_game->control_map->GetNameForAction(SelectedAction, actionName);
		UNICODE_sprintf(box->FindControl(SETUP_MESSAGE_BOX_ID_TEXT)->label, L"%s %s:\n%s",
		                HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_KEYREMINDER), actionName,
		                displayText);
		return;
	}
	case SETUP_MESSAGE_ACTIVATE:
		ListeningForInput = false;
		GGame::g_game->dialog_box_key_binding->InitControls();
		SelectedAction = BINDABLE_ACTION_HELP;
		GGame::g_game->dialog_box_key_binding->InterfaceActive = GGame::g_game->MyInterface()->IsActive();
		box->ActiveWhileOnHold = true;
		return;
	case SETUP_MESSAGE_DEACTIVATE:
		GGame::g_game->control_map->SaveCurrentProfileKeys();
		return;
	case SETUP_MESSAGE_CLICK:
		if (control == NULL)
			return;
		switch (control->id)
		{
		case DIALOG_BOX_KEY_BINDING_CONTROL_ID_ACTION_LIST:
			SelectedAction = (BINDABLE_ACTIONS)((SetupList*)control)->SelectedIndex;
			return;
		case DIALOG_BOX_KEY_BINDING_CONTROL_ID_LOAD_DEFAULTS:
			if (box == NULL)
				return;
			box->MessageBoxA(HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_LOADDEFAULTS),
			                 MSGBOXSTYLE_OK_CANCEL, DIALOG_BOX_KEY_BINDING_CONTROL_ID_LOAD_DEFAULTS_CONFIRM);
			box->SetFocusControl(control);
			return;
		case DIALOG_BOX_KEY_BINDING_CONTROL_ID_BACK:
			GGame::g_game->control_map->SaveCurrentProfileKeys();
			DialogBoxBase::Hide();
			return;
		}
		return;
	case SETUP_MESSAGE_KEY: {
		if (control == NULL)
			return;
		box->FindControl(DIALOG_BOX_KEY_BINDING_CONTROL_ID_ACTION_LIST);
		if (!ListeningForInput)
			return;
#ifdef VERSION_BW1WCI
		if (ControlMap::CanThisKeyBeAssigned((LH_KEY)x) != true &&
		    (x != KB_F1 || SelectedAction != BINDABLE_ACTION_HELP))
			return;
#else
		if (ControlMap::CanThisKeyBeAssigned((LH_KEY)x) != true)
			return;
#endif
		if (y & LH_MOD_SHIFT)
		{
			if (x == KB_LSHIFT || x == KB_RSHIFT)
				NewKey.SetKey((LH_KEY)x, KB_NONE);
			else
				NewKey.SetKey((LH_KEY)x, KB_LSHIFT);
		}
		else if (y & LH_MOD_CTRL)
		{
			if (x == KB_LCTRL || x == KB_RCTRL)
				NewKey.SetKey((LH_KEY)x, KB_NONE);
			else
				NewKey.SetKey((LH_KEY)x, KB_LCTRL);
		}
		else if (y & LH_MOD_ALT)
		{
			if (x == KB_LALT || x == KB_RALT)
				NewKey.SetKey((LH_KEY)x, KB_NONE);
			else
				NewKey.SetKey((LH_KEY)x, KB_LALT);
		}
		else
			NewKey.SetKey((LH_KEY)x, KB_NONE);
		NewKey.GetDisplayText(displayText);
		GGame::g_game->control_map->GetNameForAction(SelectedAction, actionName);
		UNICODE_sprintf(box->FindControl(SETUP_MESSAGE_BOX_ID_TEXT)->label, L"%s %s:\n%s",
		                HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_KEYREMINDER), actionName,
		                displayText);
		HasPendingBinding = false;
		return;
	}
	}
}

ControlKey                         DialogBoxKeyBinding::NewKey;
ControlMouse                       DialogBoxKeyBinding::NewMouse;
ControlMouse::MOUSE_CONTROL_BUTTON DialogBoxKeyBinding::NewMouseButton;
