#include "TempleRoom.h"

#include <string.h> /* For wcscat, wcslen */

#include <Lionhead/LH3DLib/development/LH3DText.h> /* For struct GatheringText, enum GAME_FONT */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>       /* For UNICODE_sprintf */

#include "ColourConstants.h" /* For White */
#include "InnerCamera.h"     /* For struct InnerCamera, enum INNER_CAMERA_STATE */

GatheringText* TempleRoom::ScrollFont;
bool32_t       TempleRoom::RotateNameScrolls;
LHPoint        TempleRoom::HandUp(0.0f, 1.0f, 0.0f);
LHPoint        TempleRoom::HandPos;

void TempleRoom::InitEngine() {}

void TempleRoom::PreToolTipProcess() {}

void TempleRoom::PostToolTipProcess()
{
	uint32_t state = camera->State;
	if (state == INNER_CAMERA_STATE_INTRO || state == INNER_CAMERA_STATE_THROUGH_DOOR)
	{
		ToolTipAction = BINDABLE_ACTION_NONE;
		ToolTipText = 0;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
}

void TempleRoom::TriggerIntroCamera(bool snap, Zoomer3d* position, Zoomer3d* focus)
{
	if (!EngineInitialised)
	{
		InitEngine();
	}
	camera->TriggerIntro(snap, position, focus);
}

void TempleRoom::SetCameraToLookAtSubMesh(uint32_t sub_mesh, float pitch, float yaw, float roll)
{
	camera->FocusOnSubMesh(inner_room->Mesh, sub_mesh, pitch, yaw, roll);
}

void TempleRoom::ClearText(wchar_t* text)
{
	UNICODE_sprintf(text, L"%s", "");
}

void TempleRoom::EndText(wchar_t* text)
{
	if (text != NULL)
	{
		wcscat(text, TEMPLE_ROOM_END_TEXT);
	}
}

void TempleRoom::AddNewLine(wchar_t* text)
{
	if (wcslen(text) + wcslen(TEMPLE_ROOM_NEW_LINE) < TEMPLE_ROOM_MAX_TEXT && text != NULL)
	{
		wcscat(text, TEMPLE_ROOM_NEW_LINE);
	}
}

void TempleRoom::InitCommon()
{
	ScrollFont = GatheringText::gamefont[GAME_FONT_DEFAULT];
}
