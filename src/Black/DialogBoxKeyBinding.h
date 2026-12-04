#ifndef BW1_DECOMP_DIALOG_BOX_KEY_BINDING_INCLUDED_H
#define BW1_DECOMP_DIALOG_BOX_KEY_BINDING_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "BindableAction.h" /* For struct ControlKey, struct ControlMouse */
#include "DialogBoxBase.h"  /* For struct DialogBoxBase */

#define DIALOG_BOX_KEY_BINDING_MOUSE_TEXT_INDENT 6

enum DIALOG_BOX_KEY_BINDING_CONTROL_ID
{
	DIALOG_BOX_KEY_BINDING_CONTROL_ID_ACTION_LIST = 300,
	DIALOG_BOX_KEY_BINDING_CONTROL_ID_LOAD_DEFAULTS = 301,
	DIALOG_BOX_KEY_BINDING_CONTROL_ID_BACK = 302,
	DIALOG_BOX_KEY_BINDING_CONTROL_ID_BIND_CONFIRM = 303,
	DIALOG_BOX_KEY_BINDING_CONTROL_ID_LOAD_DEFAULTS_CONFIRM = 304,
	DIALOG_BOX_KEY_BINDING_CONTROL_ID_TITLE = 999,
};

class DialogBoxKeyBinding : public DialogBoxBase
{
public:
	SetupButton*    LoadDefaultsButton;
	SetupBigButton* BackButton;
	SetupList*      ActionList;

	static ControlKey                         NewKey;
	static ControlMouse                       NewMouse;
	static ControlMouse::MOUSE_CONTROL_BUTTON NewMouseButton;

	// BW1W120 005129d0 BW1M119 012b49d0
	virtual void Init(uint32_t background_style, uint32_t tall_background,
	                  void(__stdcall* callback)(int, SetupBox*, SetupControl*, int, int));
	// BW1W120 00512bc0 BW1M119 012b4970
	virtual void Destroy();
	// BW1W120 00512bd0 BW1M119 012b4830
	virtual void InitControls();

	// BW1W120 00512830 BW1M119 012b4c00
	static uint32_t __stdcall ListBoxDraw(SetupList* list, int index, int x_min, int y_min, int x_max, int y_max,
	                                      int clip_min, int clip_max);

	// BW1W120 005127b0 BW1M119 012b4f70
	DialogBoxKeyBinding();
	// BW1W120 00512820 BW1M119 012b4ee0
	~DialogBoxKeyBinding();
	// BW1W120 00512cc0 BW1M119 012b40d0
	static void __stdcall ControlCallback(int event, SetupBox* box, SetupControl* control, int x, int y);
};

static_assert(sizeof(DialogBoxKeyBinding) == 0x1c, "DialogBoxKeyBinding size is incorrect");

#endif /* BW1_DECOMP_DIALOG_BOX_KEY_BINDING_INCLUDED_H */
