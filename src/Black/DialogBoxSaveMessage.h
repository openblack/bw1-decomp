#ifndef BW1_DECOMP_DIALOG_BOX_SAVE_MESSAGE_INCLUDED_H
#define BW1_DECOMP_DIALOG_BOX_SAVE_MESSAGE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "DialogBoxBase.h" /* For struct DialogBoxBase */

#define DIALOG_BOX_SAVE_MESSAGE_MAX_NAME_LENGTH      32
#define DIALOG_BOX_SAVE_MESSAGE_MAX_MAP_TITLE_LENGTH 512

enum DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID
{
	DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_OK = 2000,
	DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_CANCEL = 2001,
	DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_NAME = 2002,
	DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_MESSAGE = 2003
};

class DialogBoxSaveMessage : public DialogBoxBase
{
public:
	SetupButton*     OKButton;
	SetupButton*     CancelButton;
	SetupEdit*       NameEdit;
	SetupStaticText* Message;
	bool             EnteringMapTitle;

	// BW1W120 005159d0 BW1M119 012b9670
	virtual void Init(uint32_t background_style, uint32_t tall_background,
	                  void(__stdcall* callback)(int, SetupBox*, SetupControl*, int, int));
	// BW1W120 00515b80 BW1M119 012b9610
	virtual void Destroy();
	// BW1W120 00515b90 BW1M119 012b94c0
	virtual void InitControls();

	// BW1W120 00515990 BW1M119 012b99d0
	DialogBoxSaveMessage();
	// BW1W120 005159c0 BW1M119 012b9930
	~DialogBoxSaveMessage();
	// BW1W120 00515cb0 BW1M119 012b9290
	static void __stdcall ControlCallback(int event, SetupBox* box, SetupControl* control, int x, int y);
};

static_assert(sizeof(DialogBoxSaveMessage) == 0x24, "DialogBoxSaveMessage size is incorrect");

#endif /* BW1_DECOMP_DIALOG_BOX_SAVE_MESSAGE_INCLUDED_H */
