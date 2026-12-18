#include "TempleRoom.h"

#include <string.h> /* For wcslen */

void TempleRoom::AddRawText(wchar_t* text, wchar_t* raw_text)
{
	if (wcslen(text) + wcslen(raw_text) < TEMPLE_ROOM_MAX_TEXT)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(raw_text, text);
		AddNewLine(text);
	}
}
