#ifndef BW1_DECOMP_IP_SPECIAL_DIALOG_INCLUDED_H
#define BW1_DECOMP_IP_SPECIAL_DIALOG_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "DialogBoxBase.h" /* For struct DialogBoxBase */

#define IP_SPECIAL_DIALOG_CONNECTION_PORT 2613
#define IP_SPECIAL_DIALOG_MAX_TEXT_LENGTH 100
#define IP_SPECIAL_DIALOG_HOST_NAME_LIMIT 128

struct SetupButton;
struct SetupEdit;
struct SetupStaticText;

enum IP_SPECIAL_DIALOG_MODE
{
	IP_SPECIAL_DIALOG_MODE_TEXT_REPLY = -2,
	IP_SPECIAL_DIALOG_MODE_YES_NO = -1,
	IP_SPECIAL_DIALOG_MODE_IP_ADDRESS = 0,
};

enum IP_SPECIAL_DIALOG_CONTROL_ID
{
	IP_SPECIAL_DIALOG_CONTROL_ID_YES = 2000,
	IP_SPECIAL_DIALOG_CONTROL_ID_NO = 2001,
	IP_SPECIAL_DIALOG_CONTROL_ID_TEXT = 2002,
	IP_SPECIAL_DIALOG_CONTROL_ID_MESSAGE = 2003,
};

class IPSpecialDialog : public DialogBoxBase
{
public:
	// BW1W120 00d189c8
	static IPSpecialDialog* Instance;
	IP_SPECIAL_DIALOG_MODE  Mode;
	SetupButton*            YesButton;
	SetupButton*            NoButton;
	SetupEdit*              TextEdit;
	SetupStaticText*        Message;
	bool                    JoinedRoom;

	// BW1W120 005dd460 BW1M119 01107f20
	IPSpecialDialog();
	// BW1W120 005dd490 BW1M119 01107e90
	~IPSpecialDialog();
	// BW1W120 005dd670 BW1M119 01107380
	static void __stdcall ControlCallback(int event, SetupBox* box, SetupControl* control, int x, int y);

	// BW1W120 005dd4a0 BW1M119 01107cc0
	virtual void Init(uint32_t background_style, uint32_t tall_background,
	                  void(__stdcall* callback)(int, SetupBox*, SetupControl*, int, int));
	// BW1W120 005dd620 BW1M119 01107c70
	virtual void Destroy();
	// BW1W120 005dd630 BW1M119 01107bd0
	virtual void InitControls();
};

static_assert(sizeof(IPSpecialDialog) == 0x28, "IPSpecialDialog size is incorrect");

// BW1W120 005dd370 BW1M119 01107fa0
void TimIPSpecial(wchar_t* text, void* data);

#endif /* BW1_DECOMP_IP_SPECIAL_DIALOG_INCLUDED_H */
