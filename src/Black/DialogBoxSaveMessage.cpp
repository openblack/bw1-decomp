#include "DialogBoxSaveMessage.h"

#include <wchar.h> /* For wcscpy */

#include <chlasm/HelpTextEnums.h>        /* For HELP_TEXT_* */
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "FrontEnd.h"           /* For WCHAR2CHAR */
#include "Game.h"               /* For GGame */
#include "HelpText.h"           /* For HelpTextDataBase */
#include "SaveGameRoom.h"       /* For SaveGameRoom */
#include "ServerLandscapeMap.h" /* For ServerLandscapeMap::SaveServerThumbnail */
#include "alexmfc.h"            /* For SetupBox */

DialogBoxSaveMessage::DialogBoxSaveMessage()
{
	OKButton = NULL;
	CancelButton = NULL;
	NameEdit = NULL;
	Message = NULL;
	EnteringMapTitle = false;
}

DialogBoxSaveMessage::~DialogBoxSaveMessage() {}

void DialogBoxSaveMessage::Init(uint32_t background_style, uint32_t tall_background,
                                void(__stdcall* callback)(int, SetupBox*, SetupControl*, int, int))
{
	DialogBoxBase::Init(background_style, tall_background, callback);
	Message = NEW(33) SetupStaticText(
		DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_MESSAGE, 175, 200, 450, 50,
		HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_SAVEMESSAGE),
		TEXTJUSTIFY_CENTRE_BREAK);
	OKButton = NEW(34) SetupButton(DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_OK, 250, 350, 100, 50,
	                               HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_REQUESTER_BOXES_04), 0);
	CancelButton = NEW(35) SetupButton(DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_CANCEL, 450, 350, 100, 50,
	                                   HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_REQUESTER_BOXES_03), 0);
	NameEdit = NEW(39) SetupEdit(DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_NAME, 175, 275, 450, 50, L" ", 1);
	NameEdit->MaxLength = DIALOG_BOX_SAVE_MESSAGE_MAX_NAME_LENGTH;
}

void DialogBoxSaveMessage::Destroy()
{
	DialogBoxBase::Destroy();
}

void DialogBoxSaveMessage::InitControls()
{
	if (SaveGameRoom::CurrentSaveGameExists)
	{
		wchar_t name[0x40];
		wcscpy(name, SaveGameRoom::CurrentSaveGame->Name);
		NameEdit->SetText(name);
	}
	else
		NameEdit->SetText(L"");
	if (EnteringMapTitle)
	{
		wcscpy(Message->label, L"Please enter multiplayer map title");
		CancelButton->Hide(true);
		NameEdit->MaxLength = DIALOG_BOX_SAVE_MESSAGE_MAX_MAP_TITLE_LENGTH;
	}
	else
	{
		wcscpy(Message->label,
		       HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_SAVEGAME_ROOM_SAVEMESSAGE));
		CancelButton->Hide(false);
		NameEdit->MaxLength = DIALOG_BOX_SAVE_MESSAGE_MAX_NAME_LENGTH;
	}
	setup_box->SetFocusControl(NameEdit);
}

void __stdcall DialogBoxSaveMessage::ControlCallback(int event, SetupBox* box, SetupControl* control, int x, int y)
{
	switch (event)
	{
	case SETUP_MESSAGE_UPDATE:
		if (box->FocusedWidget == NULL && !SetupThing::MouseCaptured && !SetupThing::RightClicked)
			box->SetFocusControl(GGame::g_game->dialog_box_save_message->NameEdit);
		return;
	case SETUP_MESSAGE_ACTIVATE:
		GGame::g_game->dialog_box_save_message->InitControls();
		return;
	case SETUP_MESSAGE_DEACTIVATE:
		GGame::g_game->dialog_box_save_message->EnteringMapTitle = false;
		return;
	case SETUP_MESSAGE_CHAR:
		if (x == VK_RETURN)
		{
			if (y != 0)
				return;
			DialogBoxSaveMessage* saveMessage = GGame::g_game->dialog_box_save_message;
			if (box->FocusedWidget == saveMessage->NameEdit)
			{
				box->SetFocusControl(saveMessage->OKButton);
				return;
			}
			control = saveMessage->OKButton;
		}
		else if (x == VK_ESCAPE)
		{
			if (y != 0)
				return;
			control = GGame::g_game->dialog_box_save_message->CancelButton;
		}
		else
			return;
		break;
	case SETUP_MESSAGE_CLICK:
		break;
	default:
		return;
	}
	if (control == NULL)
		return;
	switch (control->id)
	{
	case DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_OK: {
		SetupControl* name = box->FindControl(DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_NAME);
		if (GGame::g_game->dialog_box_save_message->EnteringMapTitle)
		{
			DialogBoxBase::Hide();
			ServerLandscapeMap::SaveServerThumbnail(WCHAR2CHAR(name->label));
		}
		else
		{
			DialogBoxBase::Hide();
			wchar_t saveName[0x40];
			wcsncpy(saveName, name->label, ARRAY_SIZE(saveName));
			wcscpy(SaveGameRoom::SaveGameName, saveName);
			SaveGameRoom::SaveGame();
		}
		break;
	}
	case DIALOG_BOX_SAVE_MESSAGE_CONTROL_ID_CANCEL:
		DialogBoxBase::Hide();
		break;
	}
}
