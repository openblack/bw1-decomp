#include <ctype.h> /* For iswspace */

#include "TempleRoom.h"

#include <stdlib.h> /* For _wtoi */
#include <string.h> /* For memset, wcscat, wcscpy, wcslen, wcsncat, wcsncpy, wcsstr */

#include <Lionhead/LH3DLib/development/LH3DText.h> /* For struct GatheringText */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>       /* For UNICODE_sprintf */

#include "BindableAction.h"    /* For struct BindableAction */
#include "ColourConstants.h"   /* For White */
#include "ControlMap.h"        /* For class ControlMap */
#include "Game.h"              /* For class GGame */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "Setup.h"             /* For SCRIPT_TEXT_NON_BREAKING_SPACE */

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 1)
#endif

#define TEMPLE_ROOM_SCROLL_TEXT_WIDTH  230
#define TEMPLE_ROOM_SCROLL_TEXT_ASPECT 1.75f

void TempleRoom::AddRawText(wchar_t* text, wchar_t* raw_text)
{
	if (wcslen(text) + wcslen(raw_text) < TEMPLE_ROOM_MAX_TEXT)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(raw_text, text);
		AddNewLine(text);
	}
}

void TempleRoom::SubstituteInteger(wchar_t* text, wchar_t* source, unsigned long value)
{
#if defined(VERSION_BW1W100)
	wchar_t number[4];
#else
	wchar_t number[128];
#endif
	memset(number, 0, sizeof(number));
	wchar_t* rest = wcsstr(source, L"$I");
	if (rest == NULL)
	{
		rest = source + wcslen(source);
	}
	size_t length = wcslen(source);
	rest += 2;
	size_t restLength = wcslen(rest);
#if defined(VERSION_BW1WCI)
	wchar_t line[128];
#else
	wchar_t line[64];
#endif
	memset(line, 0, sizeof(line));
	wcsncat(line, source, length - restLength - 2);
	UNICODE_sprintf(number, L"%i", value);
	wcscat(line, number);
	wcsncat(line, rest, restLength);
	if (wcslen(text) + wcslen(line) < TEMPLE_ROOM_MAX_TEXT)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(line, text);
	}
}

void TempleRoom::SubstituteText(wchar_t* text, wchar_t* source, wchar_t* replacement)
{
	wchar_t* copy = NEW(733) wchar_t[wcslen(replacement) + 1];
	memset(copy, 0, wcslen(replacement) + 1);
	wchar_t* rest = wcsstr(source, L"$s");
	size_t   length = wcslen(source);
	rest += 2;
	size_t  restLength = wcslen(rest);
	wchar_t line[1024];
	memset(line, 0, sizeof(line));
	wcsncat(line, source, length - restLength - 2);
	UNICODE_sprintf(copy, L"%s", replacement);
	wcscat(line, copy);
	wcsncat(line, rest, restLength);
	delete copy;
	if (wcslen(text) + wcslen(line) < TEMPLE_ROOM_MAX_TEXT)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(line, text);
	}
}

void TempleRoom::SeeIfAnyCuttingUpOfTheTextNeedsDoing(wchar_t* text, wchar_t* new_text)
{
	wchar_t line[1024];
	wcscpy(line, text);
	int gesture = -1;
	int key = -1;
	int length = wcslen(line);
	for (int i = 0; i < length; i++)
	{
		if (line[i] == L'$' || line[i] == L'/' || line[i] == L'\\')
		{
			if (line[i + 1] == L'g' || line[i + 1] == L'G')
			{
				line[i] = L'\0';
				i += 2;
				int start = i;
				while (i < length && !iswspace(line[i]))
				{
					i++;
				}
				wchar_t number[16];
				wcsncpy(number, line + start, i - start);
				number[i - start] = L'\0';
				gesture = _wtoi(number);
			}
			else if (line[i + 1] == L'm' || line[i + 1] == L'M')
			{
				line[i] = L'\0';
				i += 2;
				int start = i;
				while (i < length && !iswspace(line[i]))
				{
					i++;
				}
				wchar_t number[16];
				wcsncpy(number, line + start, i - start);
				number[i - start] = L'\0';
				key = _wtoi(number);
				if (key >= 0 && key < _BINDABLE_ACTION_SIZE)
				{
					wcscat(line, L"(");
					wchar_t keyText[256];
					wchar_t mouseText[256];
					keyText[0] = L'\0';
					mouseText[0] = L'\0';
					GGame::g_game->control_map->BindableActions[key].GetKeyText(keyText);
					GGame::g_game->control_map->BindableActions[key].GetMouseText(mouseText);
					if (keyText[0] != L'\0')
					{
						wcscat(line, keyText);
					}
					if (mouseText[0] != L'\0')
					{
						wchar_t* mouse = mouseText;
						while (iswspace(*mouse) && *mouse != L'\0')
						{
							mouse++;
						}
						if (*mouse == L'(')
						{
							mouse++;
						}
						if (mouse[wcslen(mouse) - 1] == L')')
						{
							mouse[wcslen(mouse) - 1] = L'\0';
						}
						if (*mouse != L'\0')
						{
							if (keyText[0] != L'\0')
							{
								wcscat(line, L" ");
							}
							wcscat(line, mouse);
						}
					}
					wcscat(line, L")");
				}
			}
			else
			{
				while (i < length && !iswspace(line[i]))
				{
					line[i] = SCRIPT_TEXT_NON_BREAKING_SPACE;
					i++;
				}
			}
		}
	}
	uint32_t width = TEMPLE_ROOM_SCROLL_TEXT_WIDTH;
	while (width >= TEMPLE_ROOM_SCROLL_TEXT_WIDTH)
	{
		width = ScrollFont->GetStringWidth(line, wcslen(line), ScrollLineHeight, TEMPLE_ROOM_SCROLL_TEXT_ASPECT);
		if (width >= TEMPLE_ROOM_SCROLL_TEXT_WIDTH)
		{
			float    ratio = (float)TEMPLE_ROOM_SCROLL_TEXT_WIDTH / width;
			uint32_t cut = wcslen(line) * ratio;
			for (uint32_t j = 0; j < wcslen(line); j++)
			{
				if ((line[j] == L' ' || line[j] == SCRIPT_TEXT_NON_BREAKING_SPACE) && (float)j / wcslen(line) < ratio)
				{
					cut = j;
				}
			}
			wcsncat(new_text, line, cut);
			AddNewLine(new_text);
			if (line[cut] == L' ' || line[cut] == SCRIPT_TEXT_NON_BREAKING_SPACE)
			{
				cut++;
			}
			wcscpy(line, line + cut);
		}
		else
		{
			wcscat(new_text, line);
			AddNewLine(new_text);
		}
	}
	if (gesture >= 0)
	{
		wchar_t marker[3];
		marker[0] = TEMPLE_ROOM_LINE_MARK_GESTURE;
		marker[1] = gesture + TEMPLE_ROOM_NUMBER_CHAR_BASE;
		marker[2] = L'\0';
		wcscat(new_text, marker);
		AddNewLine(new_text);
		AddNewLine(new_text);
	}
	if (key >= 0)
	{
		wchar_t marker[3];
		marker[0] = TEMPLE_ROOM_LINE_MARK_KEY;
		marker[1] = key + TEMPLE_ROOM_NUMBER_CHAR_BASE;
		marker[2] = L'\0';
		wcscat(new_text, marker);
		AddNewLine(new_text);
		AddNewLine(new_text);
	}
}
