#include "TextConversion.h"

#include <string.h>
#include <windows.h>

TextConversion::TextConversion(wchar_t* text)
{
	int size = (int)wcslen(text) + 2;
	Wide = new wchar_t[size];
	wcscpy(Wide, text);
	Narrow = new char[size];
	int length = WideCharToMultiByte(CP_ACP, 0, text, -1, Narrow, size, NULL, NULL);
	Narrow[length] = 0;
}

TextConversion::TextConversion(char* text)
{
	Narrow = new char[strlen(text) + 2];
	strcpy(Narrow, text);
	int size = MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, text, -1, Wide, 0);
	Wide = new wchar_t[size + 1];
	int length = MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, text, (int)strlen(text), Wide, size);
	Wide[length] = 0;
}

TextConversion::~TextConversion()
{
	if (Narrow != NULL)
	{
		delete Narrow;
	}
	if (Wide != NULL)
	{
		delete Wide;
	}
}
