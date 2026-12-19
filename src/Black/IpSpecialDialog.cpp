#include <winsock2.h> /* First, as <ddraw.h> in LH3DText.h includes <windows.h> */

#include "IpSpecialDialog.h"

#include <string.h> /* For strcpy */
#include <wchar.h>  /* For wcscpy */

#include <chlasm/HelpTextEnums.h>        /* For HELP_TEXT_* */
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <Lionhead/LH3DLib/development/LH3DText.h>         /* For WCHAR2CHAR, CHAR2WCHAR */
#include <Lionhead/LHLog/ver4.0/LHVersion.h>               /* For LHVersion::GetModuleChecksum */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetTypes.h>      /* For LHLocalLobbyInfo */
#include <Lionhead/LHMultiplayer/ver4.0/LHTransportInfo.h> /* For LHTransportInfo */

#include "ColourConstants.h"      /* For White */
#include "FrontEnd.h"             /* For CHAR2WCHAR */
#include "GameTimeConstants.h"    /* For SecondsPerYear */
#include "HelpText.h"             /* For HelpTextDataBase */
#include "LHNetBase.h"            /* For LHNetBase */
#include "LayerCommunication.h"   /* For LayerCommunication */
#include "MPFEChannelDetails.h"   /* For MPFEChannelDetails */
#include "MPFEConnectionStatus.h" /* For MPFEConnectionStatus */
#include "MPFEConnectionType.h"   /* For MPFEConnectionType */
#include "MPFEData.h"             /* For MPFEData */
#include "Network.h"              /* For SpecialMessageCallback */
#include "alexmfc.h"              /* For SetupBox */

IPSpecialDialog* IPSpecialDialog::Instance;

void TimIPSpecial(wchar_t* text, void* data)
{
	wcscpy(IPSpecialDialog::Instance->Message->label, text);
	IPSpecialDialog::Instance->Show();
	IP_SPECIAL_DIALOG_MODE mode = (IP_SPECIAL_DIALOG_MODE)(int)data;
	IPSpecialDialog::Instance->Mode = mode;
	if (mode == IP_SPECIAL_DIALOG_MODE_TEXT_REPLY)
	{
		IPSpecialDialog::Instance->TextEdit->Hide(false);
		IPSpecialDialog::Instance->NoButton->Hide(true);
		wcscpy(IPSpecialDialog::Instance->YesButton->label,
		       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_REQUESTER_BOXES_04));
	}
	else if (mode == IP_SPECIAL_DIALOG_MODE_YES_NO)
	{
		IPSpecialDialog::Instance->TextEdit->Hide(true);
		IPSpecialDialog::Instance->NoButton->Hide(false);
		wcscpy(IPSpecialDialog::Instance->YesButton->label,
		       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_REQUESTER_BOXES_01));
	}
	else
	{
		IPSpecialDialog::Instance->TextEdit->Hide(false);
		IPSpecialDialog::Instance->NoButton->Hide(false);
		wcscpy(IPSpecialDialog::Instance->YesButton->label,
		       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_REQUESTER_BOXES_01));
	}
}

IPSpecialDialog::IPSpecialDialog()
{
	YesButton = NULL;
	NoButton = NULL;
	TextEdit = NULL;
	Message = NULL;
	JoinedRoom = false;
}

IPSpecialDialog::~IPSpecialDialog() {}

void IPSpecialDialog::Init(uint32_t background_style, uint32_t tall_background,
                           void(__stdcall* callback)(int, SetupBox*, SetupControl*, int, int))
{
	DialogBoxBase::Init(background_style, tall_background, callback);
	Message =
		NEW(56) SetupStaticText(IP_SPECIAL_DIALOG_CONTROL_ID_MESSAGE, 50, 190, 650, 100, L"", TEXTJUSTIFY_CENTRE_BREAK);
	YesButton = NEW(57) SetupButton(IP_SPECIAL_DIALOG_CONTROL_ID_YES, 580, 350, 100, 50, CHAR2WCHAR("YES"), 0);
	NoButton = NEW(58) SetupButton(IP_SPECIAL_DIALOG_CONTROL_ID_NO, 120, 350, 100, 50, CHAR2WCHAR("NO"), 0);
	TextEdit = NEW(59) SetupEdit(IP_SPECIAL_DIALOG_CONTROL_ID_TEXT, 100, 285, 580, 50, CHAR2WCHAR(" "), true);
	TextEdit->MaxLength = IP_SPECIAL_DIALOG_MAX_TEXT_LENGTH;
	Message->text_size = SETUP_TEXT_SIZE_LARGE;
}

void IPSpecialDialog::Destroy()
{
	DialogBoxBase::Destroy();
}

void IPSpecialDialog::InitControls()
{
	NoButton->Hide(false);
	TextEdit->MaxLength = IP_SPECIAL_DIALOG_MAX_TEXT_LENGTH;
	TextEdit->label[0] = 0;
	TextEdit->label[1] = 0;
	setup_box->SetFocusControl(TextEdit);
}

static inline wchar_t* GetEditText()
{
	return IPSpecialDialog::Instance->TextEdit->label;
}

void __stdcall IPSpecialDialog::ControlCallback(int event, SetupBox* box, SetupControl* control, int x, int y)
{
	switch (event)
	{
	case SETUP_MESSAGE_UPDATE:
		if (box->FocusedWidget == NULL && !SetupThing::MouseCaptured && !SetupThing::RightClicked)
			box->SetFocusControl(Instance->TextEdit);
		return;
	case SETUP_MESSAGE_ACTIVATE:
		Instance->InitControls();
		return;
	case SETUP_MESSAGE_CHAR:
		if (x == VK_RETURN)
		{
			if (y != 0)
				return;
			if (box->FocusedWidget == Instance->TextEdit)
			{
				box->SetFocusControl(Instance->YesButton);
				return;
			}
			control = Instance->YesButton;
		}
		else if (x == VK_ESCAPE)
		{
			if (y != 0)
				return;
			control = Instance->NoButton;
		}
		else
			return;
		break;
	case SETUP_MESSAGE_CLICK:
		break;
	default:
		return;
	}
	if (Instance->Mode == IP_SPECIAL_DIALOG_MODE_YES_NO)
	{
		if (control->id == IP_SPECIAL_DIALOG_CONTROL_ID_YES)
			SpecialMessageCallback(CHAR2WCHAR("YES"));
		if (control->id == IP_SPECIAL_DIALOG_CONTROL_ID_NO)
			SpecialMessageCallback(CHAR2WCHAR("NO"));
		DialogBoxBase::Hide();
		return;
	}
	if (Instance->Mode == IP_SPECIAL_DIALOG_MODE_TEXT_REPLY)
	{
		SpecialMessageCallback(GetEditText());
		DialogBoxBase::Hide();
		return;
	}
	switch (control->id)
	{
	case IP_SPECIAL_DIALOG_CONTROL_ID_YES: {
		char name[256];
		gethostname(name, IP_SPECIAL_DIALOG_HOST_NAME_LIMIT);
		LHNetBase::Instance.User->Login(name, NULL);
		MPFEConnectionStatus::Status.SetConnection(MPFEConnectionType::GetLANConnection());
		MPFEData::Data.Reset();
		wcsncpy(MPFEData::Data.LocalPlayerName, CHAR2WCHAR(name), MPFEData::PLAYER_NAME_SIZE - 1);
		DialogBoxBase::Hide();
		DialogBoxBase::HideAll();
		static LHLocalLobbyInfo lobbyInfo;
		strcpy(name, WCHAR2CHAR(GetEditText()));
		LHTransportInfo broadcastListener(LH_TRANSPORT_TYPE_UNSPECIFIED);
		LHTransportInfo connectionAcceptor(WCHAR2CHAR(GetEditText()), IP_SPECIAL_DIALOG_CONNECTION_PORT);
		lobbyInfo.Initialise(name, &connectionAcceptor, &broadcastListener, NULL, LH_USER_ID::CATEGORY_LOBBY_SERVER,
		                     false);
		static MPFEChannelDetails* channel = NULL;
		if (channel != NULL)
			delete channel;
#if defined(VERSION_BW1W100)
		channel = NEW(173)
			MPFEChannelDetails(GetEditText(), false, 0, false, NULL, LHVersion::GetModuleChecksum(), &lobbyInfo);
#else
		channel = NEW(173) MPFEChannelDetails(GetEditText(), false, 0, false, NULL, LHVersion::GetModuleChecksum(),
		                                      &lobbyInfo, MPFE_MAX_PLAYERS_UNKNOWN);
#endif
		MPFEData::Data.CurrentChannel = channel;
		Instance->JoinedRoom = false;
		LayerCommunication::Connected = true;
		MPFEData::Data.GetLayer()->CreateOrJoinRoom(GetEditText(), L"", channel);
		if (!Instance->JoinedRoom)
		{
			DialogBoxBase::HideAll();
			Instance->Show();
		}
		return;
	}
	case IP_SPECIAL_DIALOG_CONTROL_ID_NO:
		DialogBoxBase::Hide();
		return;
	}
}
