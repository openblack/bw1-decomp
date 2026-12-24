#include <stdint.h> /* For uint8_t */

#include <Lionhead/LHLib/ver5.0/LHScript.h>

#include <ctype.h>
#include <string.h>

#pragma intrinsic(strcpy)

#include <Lionhead/LH3DLib/development/LHColor.h>
#include <Lionhead/LH3DLib/development/LHIlib.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include <LHALL/Released/Headers/LHReleasedOSFile.h>
#include <Lionhead/LHLib/ver5.0/LHConvert.h>
#include <Lionhead/LHLib/ver5.0/LHDraw.h>
#include <Lionhead/LHLib/ver5.0/LHText.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSprite.h>
#include <Lionhead/LHLib/ver5.0/LHString.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLib/ver5.0/LHPixel16Inline.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#define LH_STRING_CONVERT_BUFFER_SIZE 1024

enum LH_SCRIPT_CONDITION_VALUE
{
	LH_SCRIPT_CONDITION_VALUE_MAX_DEPTH,
	LH_SCRIPT_CONDITION_VALUE_OK,
	LH_SCRIPT_CONDITION_VALUE_FAIL,
	LH_SCRIPT_CONDITION_VALUE_ERROR,
	LH_SCRIPT_CONDITION_VALUE_NO_MEMORY,
};

enum LH_SCRIPT_CONDITION
{
	LH_SCRIPT_CONDITION_ASSIGN,
	LH_SCRIPT_CONDITION_EQUAL,
	LH_SCRIPT_CONDITION_LESS_GREATER,
	LH_SCRIPT_CONDITION_NOT_EQUAL,
	LH_SCRIPT_CONDITION_LESS,
	LH_SCRIPT_CONDITION_GREATER,
	LH_SCRIPT_CONDITION_LESS_EQUAL,
	LH_SCRIPT_CONDITION_GREATER_EQUAL,
};

char* LHWCHAR2CHAR(wchar_t* string)
{
	// BW1W120 00e91adc BW1M119 01380b24 (LHCombined Release)
	static char buffer[LH_STRING_CONVERT_BUFFER_SIZE];
	buffer[WideCharToMultiByte(CP_ACP, 0, string, -1, buffer, sizeof(buffer) - 1, NULL, NULL)] = '\0';
	return buffer;
}

char* LHWCHAR2CHAR(const wchar_t* string)
{
	// BW1W120 00e916dc BW1M119 01380724 (LHCombined Release)
	static char buffer[LH_STRING_CONVERT_BUFFER_SIZE];
	buffer[WideCharToMultiByte(CP_ACP, 0, string, -1, buffer, sizeof(buffer) - 1, NULL, NULL)] = '\0';
	return buffer;
}

wchar_t* LHCHAR2WCHAR(char* string)
{
	// BW1W120 00e90edc BW1M119 0137ff24 (LHCombined Release)
	static wchar_t wbuffer[LH_STRING_CONVERT_BUFFER_SIZE];
	wbuffer[MultiByteToWideChar(CP_ACP, 0, string, -1, wbuffer, ARRAY_SIZE(wbuffer) - 1)] = L'\0';
	return wbuffer;
}

wchar_t* LHCHAR2WCHAR(const char* string)
{
	// BW1W120 00e906dc BW1M119 0137f724 (LHCombined Release)
	static wchar_t wbuffer[LH_STRING_CONVERT_BUFFER_SIZE];
	wbuffer[MultiByteToWideChar(CP_ACP, 0, string, -1, wbuffer, ARRAY_SIZE(wbuffer) - 1)] = L'\0';
	return wbuffer;
}

// BW1W120 00c341c0 BW1M119 011db8a4 (LHCombined Release)
static char LastParsedLine[512] = "no line parsed yet";

LHScriptCommandX<char> LHScriptX<char>::Commands[] = {
	{"OPEN_SCREEN", "NNNN    "},
	{"BUILD_ALL_MNT_TEXTURE", "N       "},
	{"D3D_SETUP", "N       "},
	{"SWAP_TEXTURE_AGP_VS_LOCAL", "N       "},
	{"MNT_NAME", "A       "},
	{"USE_LOW_TEXTURE", "N       "},
	{"SHOW_DEBUG_INFO", "N       "},
	{"SET_AGP_MEM", "N       "},
	{"SET_VRAM_MEM", "N       "},
	{"USE_SMALL_BUMP", "N       "},
	{"USE_WIREFRAME", "N       "},
	{"SET_VANISH_OBJECT_DIST", "N       "},
	{"ALLOC_MOUSE_SURFACE", "N       "},
	{"OPEN_KEYBOARD", "A       "},
	{"OPEN_MOUSE", "A       "},
	{"OPEN_SOUND", "A       "},
	{"LOAD_BMP", "AN      "},
	{"LOAD_SPRITES_DEPTH", "ANN     "},
	{"LOAD_SPRITES", "AN      "},
	{"LOAD_DATA", "AN      "},
	{"LOAD_FONT_DEPTH", "AN      "},
	{"LOAD_FONT", "AN      "},
	{"SET_TRANSPARENCY", "NNN     "},
	{"SLONG", "A       "},
	{"FLOAT", "A       "},
	{"CBYTE", "A       "},
	{"IF", "AAA     "},
	{"ENDIF", "        "},
	{"REM", "        "},
	{"***VAR", "        "},
	{NULL, ""},
};

LHScriptCommandX<wchar_t> LHScriptX<wchar_t>::Commands[] = {
	{L"OPEN_SCREEN", "NNNN    "},
	{L"BUILD_ALL_MNT_TEXTURE", "N       "},
	{L"D3D_SETUP", "N       "},
	{L"SWAP_TEXTURE_AGP_VS_LOCAL", "N       "},
	{L"MNT_NAME", "A       "},
	{L"USE_LOW_TEXTURE", "N       "},
	{L"SHOW_DEBUG_INFO", "N       "},
	{L"SET_AGP_MEM", "N       "},
	{L"SET_VRAM_MEM", "N       "},
	{L"USE_SMALL_BUMP", "N       "},
	{L"USE_WIREFRAME", "N       "},
	{L"SET_VANISH_OBJECT_DIST", "N       "},
	{L"ALLOC_MOUSE_SURFACE", "N       "},
	{L"OPEN_KEYBOARD", "A       "},
	{L"OPEN_MOUSE", "A       "},
	{L"OPEN_SOUND", "A       "},
	{L"LOAD_BMP", "AN      "},
	{L"LOAD_SPRITES_DEPTH", "ANN     "},
	{L"LOAD_SPRITES", "AN      "},
	{L"LOAD_DATA", "AN      "},
	{L"LOAD_FONT_DEPTH", "AN      "},
	{L"LOAD_FONT", "AN      "},
	{L"SET_TRANSPARENCY", "NNN     "},
	{L"SLONG", "A       "},
	{L"FLOAT", "A       "},
	{L"CBYTE", "A       "},
	{L"IF", "AAA     "},
	{L"ENDIF", "        "},
	{L"REM", "        "},
	{L"***VAR", "        "},
	{NULL, ""},
};

char* LHScriptX<char>::Conditions[] = {"MAX_DEPTH", "LH_OK", "LH_FAIL", "LH_ERROR", "LH_NO_MEMORY", NULL};

wchar_t* LHScriptX<wchar_t>::Conditions[] = {L"MAX_DEPTH", L"LH_OK", L"LH_FAIL", L"LH_ERROR", L"LH_NO_MEMORY", NULL};

char* LHScriptX<char>::NamesToCondition[] = {"=", "==", "<>", "!=", "<", ">", "<=", ">=", NULL};

wchar_t* LHScriptX<wchar_t>::NamesToCondition[] = {L"=", L"==", L"<>", L"!=", L"<", L">", L"<=", L">=", NULL};

template <class T> LHScriptPramX<T> LHScriptX<T>::Pram;

template <class T> LH_RETURN LHScriptX<T>::Load(char* file_name, long* param_2)
{
	DestroyVariables();
	LHScriptX<T> saved = *this;
	commands = NULL;
	conditionNames = NULL;
	LH_RETURN result = LoadFile(file_name, param_2);
	*this = saved;
	return result;
}

template <class T>
LH_RETURN LHScriptX<T>::Load(char* file_name, LHScriptCommandX<T>*                                new_commands,
                             LH_RETURN(__cdecl* command_callback)(long, LHScriptPramX<T>*), long* param_4)
{
	DestroyVariables();
	LHScriptX<T> saved = *this;
	commands = new_commands;
	commandCallback = command_callback;
	conditionNames = NULL;
	LH_RETURN result = LoadFile(file_name, param_4);
	*this = saved;
	return result;
}

template <class T>
LH_RETURN LHScriptX<T>::Load(char* file_name, T** condition_names, LH_RETURN(__cdecl* condition_callback)(long, long*),
                             long* param_4)
{
	DestroyVariables();
	LHScriptX<T> saved = *this;
	conditionNames = condition_names;
	conditionCallback = condition_callback;
	commands = NULL;
	LH_RETURN result = LoadFile(file_name, param_4);
	*this = saved;
	return result;
}

template <class T>
LH_RETURN LHScriptX<T>::Load(char* file_name, LHScriptCommandX<T>*                              new_commands,
                             LH_RETURN(__cdecl* command_callback)(long, LHScriptPramX<T>*), T** condition_names,
                             LH_RETURN(__cdecl* condition_callback)(long, long*), long*         param_6)
{
	DestroyVariables();
	LHScriptX<T> saved = *this;
	commands = new_commands;
	commandCallback = command_callback;
	conditionNames = condition_names;
	conditionCallback = condition_callback;
	LH_RETURN result = LoadFile(file_name, param_6);
	*this = saved;
	return result;
}

template <class T>
LH_RETURN LHScriptX<T>::SetVariables(LHScriptCommandX<T>* new_commands,
                                     LH_RETURN(__cdecl* command_callback)(long, LHScriptPramX<T>*), long* param_3)
{
	DestroyVariables();
	commands = new_commands;
	commandCallback = command_callback;
	conditionNames = NULL;
	ifLevel = -1;
	lineNumber = 0;
	return LH_OK;
}

template <class T> LH_RETURN LHScriptX<T>::ProcessCommand(long command, LHScriptPramX<T>* pram)
{
	if (command > 0)
	{
		switch (command)
		{
		case LH_SCRIPT_COMMAND_OPEN_SCREEN:
			if (pram->number[3] == 1)
				LHSys.screen.SetFullscreenMode(1);
			return (LH_RETURN)LHSys.screen.Open(pram->number[0], pram->number[1], pram->number[2]);
		case LH_SCRIPT_COMMAND_BUILD_ALL_MNT_TEXTURE:
			LHIlib::LH3DIslandSetBuildAllMaterial(pram->number[0]);
			return LH_OK;
		case LH_SCRIPT_COMMAND_D3D_SETUP:
			LHSys.screen.SetDriver(pram->number[0]);
			LHIlib::LH3DRenderSetNeedInit(true);
			return LH_OK;
		case LH_SCRIPT_COMMAND_SWAP_TEXTURE_AGP_VS_LOCAL:
			LHIlib::LH3DRenderSetSwapTexture(pram->number[0]);
			return LH_OK;
		case LH_SCRIPT_COMMAND_MNT_NAME:
			LHIlib::LH3DIslandSetFileToLoad(LHStringOps<T>::makechar(pram->text[0]));
			return LH_OK;
		case LH_SCRIPT_COMMAND_USE_LOW_TEXTURE:
			LHIlib::LH3DIslandUseLowResTexture(pram->number[0]);
			return LH_OK;
		case LH_SCRIPT_COMMAND_SHOW_DEBUG_INFO:
			LHIlib::LH3DRenderSetShowDebugInfo(pram->number[0]);
			return LH_OK;
		case LH_SCRIPT_COMMAND_SET_AGP_MEM:
			LHIlib::LH3DRenderSetMaxAmountAgpMem(pram->number[0] << 20);
			return LH_OK;
		case LH_SCRIPT_COMMAND_SET_VRAM_MEM:
			LHIlib::LH3DRenderSetMaxAmountVramMem(pram->number[0] << 20);
			return LH_OK;
		case LH_SCRIPT_COMMAND_USE_SMALL_BUMP:
			LHIlib::LH3DIslandSetSmallBump(pram->number[0]);
			return LH_OK;
		case LH_SCRIPT_COMMAND_USE_WIREFRAME:
			LHIlib::LH3DRenderSetUseWireFrame(pram->number[0]);
			return LH_OK;
		case LH_SCRIPT_COMMAND_SET_VANISH_OBJECT_DIST:
			LHIlib::LH3DIslandSetVanishDistance((float)pram->number[0] * (float)pram->number[0]);
			return LH_OK;
		case LH_SCRIPT_COMMAND_ALLOC_MOUSE_SURFACE:
			LHIlib::LH3DRenderSetAllocMouseSurface(pram->number[0]);
			return LH_OK;
		case LH_SCRIPT_COMMAND_LOAD_DATA: {
			if (pram->number[1] >= ARRAY_SIZE(LHSys.mem.Banks))
				return LH_ERROR;
			LH_RETURN result = (LH_RETURN)LHLoadDataToMemory(LHStringOps<T>::makechar(pram->text[0]),
			                                                 &LHSys.mem.Banks[pram->number[1]].data, NULL);
			if (result == LH_OK)
			{
				LHSys.mem.Banks[pram->number[1]].type = LH_SCRIPT_RESOURCE_TYPE_DATA;
				strcpy(LHSys.mem.Banks[pram->number[1]].name, LHStringOps<T>::makechar(pram->text[0]));
			}
			return result;
		}
		case LH_SCRIPT_COMMAND_LOAD_BMP: {
			if (pram->number[1] >= ARRAY_SIZE(LHSys.mem.Banks))
				return LH_ERROR;
			LHSprite* sprite = NEW(312) LHSprite;
			LH_RETURN result = LH_ERROR;
			LHSys.mem.Banks[pram->number[1]].data = sprite;
			if (sprite != NULL)
			{
				result = LHLoadABMP(LHStringOps<T>::makechar(pram->text[0]), sprite, 0);
				if (result == LH_OK)
				{
					LHSys.mem.Banks[pram->number[1]].type = LH_SCRIPT_RESOURCE_TYPE_SPRITE;
					strcpy(LHSys.mem.Banks[pram->number[1]].name, LHStringOps<T>::makechar(pram->text[0]));
				}
				else
				{
					delete sprite;
				}
			}
			return result;
		}
		case LH_SCRIPT_COMMAND_LOAD_SPRITES_DEPTH: {
			if (pram->number[1] >= ARRAY_SIZE(LHSys.mem.Banks))
				return LH_ERROR;
			LHSpriteList* spriteList = NEW(333) LHSpriteList;
			LH_RETURN     result = LH_ERROR;
			LHSys.mem.Banks[pram->number[1]].data = spriteList;
			if (spriteList != NULL)
			{
				if ((pram->number[2] == 16 || pram->number[2] == 24) &&
				    (result = LHSys.convert.ToSprites(LHStringOps<T>::makechar(pram->text[0]), spriteList, NULL,
				                                      pram->number[2] == 16 ? LH_CONVERT_FLAGS_MARKER_TRANSPARENT |
				                                                                  LH_CONVERT_FLAGS_PIXEL16
				                                                            : LH_CONVERT_FLAGS_MARKER_TRANSPARENT,
				                                      NULL, NULL, NULL)) == LH_OK)
				{
					LHSys.mem.Banks[pram->number[1]].type = LH_SCRIPT_RESOURCE_TYPE_SPRITE_LIST;
					strcpy(LHSys.mem.Banks[pram->number[1]].name, LHStringOps<T>::makechar(pram->text[0]));
				}
				else
				{
					delete spriteList;
				}
			}
			return result;
		}
		case LH_SCRIPT_COMMAND_LOAD_SPRITES: {
			if (pram->number[1] >= ARRAY_SIZE(LHSys.mem.Banks))
				return LH_ERROR;
			LHSpriteList* spriteList = NEW(355) LHSpriteList;
			LH_RETURN     result = LH_ERROR;
			LHSys.mem.Banks[pram->number[1]].data = spriteList;
			if (spriteList != NULL)
			{
				result = LHSys.convert.ToSprites(LHStringOps<T>::makechar(pram->text[0]), spriteList, NULL,
				                                 LHSys.screen.Depth() == 16
				                                     ? LH_CONVERT_FLAGS_MARKER_TRANSPARENT | LH_CONVERT_FLAGS_PIXEL16
				                                     : LH_CONVERT_FLAGS_MARKER_TRANSPARENT,
				                                 NULL, NULL, NULL);
				if (result == LH_OK)
				{
					LHSys.mem.Banks[pram->number[1]].type = LH_SCRIPT_RESOURCE_TYPE_SPRITE_LIST;
					strcpy(LHSys.mem.Banks[pram->number[1]].name, LHStringOps<T>::makechar(pram->text[0]));
				}
				else
				{
					delete spriteList;
				}
			}
			return result;
		}
		case LH_SCRIPT_COMMAND_SET_TRANSPARENCY:
			LHSprite::TransparentColor16.Set(pram->number[0], pram->number[1], pram->number[2]);
			LHSprite::TransparentColor24.Set(pram->number[0], pram->number[1], pram->number[2]);
			return LH_OK;
		case LH_SCRIPT_COMMAND_LOAD_FONT_DEPTH:
			return LHSys.text.LoadFont(LHStringOps<T>::makechar(pram->text[0]),
			                           pram->number[1] == 16
			                               ? LH_CONVERT_FLAGS_MARKER_TRANSPARENT | LH_CONVERT_FLAGS_PIXEL16
			                               : LH_CONVERT_FLAGS_MARKER_TRANSPARENT);
		case LH_SCRIPT_COMMAND_LOAD_FONT:
			return LHSys.text.LoadFont(LHStringOps<T>::makechar(pram->text[0]),
			                           LHSys.screen.Depth() == 16
			                               ? LH_CONVERT_FLAGS_MARKER_TRANSPARENT | LH_CONVERT_FLAGS_PIXEL16
			                               : LH_CONVERT_FLAGS_MARKER_TRANSPARENT);
		case LH_SCRIPT_COMMAND_SLONG:
		case LH_SCRIPT_COMMAND_FLOAT:
		case LH_SCRIPT_COMMAND_CBYTE:
			return CreateVariable(command - 1, pram);
		case LH_SCRIPT_COMMAND_IF:
			return CommandIf(pram->text[0], pram->text[1], pram->text[2]);
		default:
			return LH_ERROR;
		}
	}
	return commandCallback(-1 - command, pram);
}

template <class T> T* LHScriptCommandX<T>::GetCommandAsText(T* text)
{
	LHStringOps<T>::strcpy(text, name);
	LHStringOps<T>::strcat(text, LHStringOps<T>::fromchar("("));
	unsigned int length = LHStringOps<T>::strlen(text);
	for (unsigned int i = 0; i < ARRAY_SIZE(params); i++)
	{
		switch (params[i])
		{
		case 'L':
			LHStringOps<T>::strcat(text, LHStringOps<T>::fromchar("\"%s\", "));
			break;
		case 'A':
			LHStringOps<T>::strcat(text, LHStringOps<T>::fromchar("%s, "));
			break;
		case 'N':
			LHStringOps<T>::strcat(text, LHStringOps<T>::fromchar("%d, "));
			break;
		case 'F':
			LHStringOps<T>::strcat(text, LHStringOps<T>::fromchar("%f, "));
			break;
		}
	}
	if (length != LHStringOps<T>::strlen(text))
		text[LHStringOps<T>::strlen(text) - 2] = 0;
	LHStringOps<T>::strcat(text, LHStringOps<T>::fromchar(")\n"));
	return text;
}

template <class T> void LHScriptX<T>::PostFileOpenStuff(LHReleasedOSFile& file) {}

template <class T> LH_RETURN LHScriptX<T>::LoadFile(char* file_name, long* param_2)
{
	LHReleasedOSFile file;
	T                line[2048];

	lineNumber = 0;
	ifLevel = -1;
	if (!file.Open(file_name, LH_FILE_READ_ONLY))
	{
		PostFileOpenStuff(file);
		while (LoadOneLine(file, line))
			;
		file.Close();
	}
	return LH_OK;
}

template <class T> bool LHScriptX<T>::LoadOneLine(LHReleasedOSFile& file, T* line)
{
	LH_RETURN result = LH_OK;
	long      charsRead = 0;
	for (;; charsRead++)
	{
		size_t bytesRead = 0;
		if (file.Read(&line[charsRead], sizeof(T), &bytesRead) == LH_FILE_RESULT_ERROR || bytesRead == 0)
		{
			result = LH_FAIL;
			break;
		}
		if (line[charsRead] == '\n')
			break;
	}
	if (charsRead != 0)
	{
		line[charsRead] = 0;
		lineNumber++;
		strncpy(LastParsedLine, (char*)line, sizeof(LastParsedLine) - 1);
		if (ScanLine(line) == LH_ERROR)
			result = LH_FAIL;
	}
	return result == LH_OK;
}

template <class T> bool LHScriptX<T>::DontProcessNumLines(LHReleasedOSFile& file, T* line, unsigned long num_lines)
{
	LH_RETURN result = LH_OK;

	for (unsigned long i = 0; i < num_lines && result == LH_OK; i++)
	{
		for (T* curChar = line;; curChar++)
		{
			size_t bytesRead = 0;
			if (file.Read(curChar, sizeof(T), &bytesRead) == LH_FILE_RESULT_ERROR || bytesRead == 0)
				result = LH_FAIL;
			if (*curChar == '\n')
				break;
		}
	}
	return result == LH_OK;
}

template <class T> void LHScriptX<T>::InitIfLevel()
{
	ifLevel = -1;
}

template <class T> LH_RETURN LHScriptX<T>::ScanLine(T* line)
{
	unsigned char endOfLine = false;
	T             word[1000];

	while (!endOfLine)
	{
		long                 count = 1;
		unsigned long        firstPram = 0;
		LHScriptCommandX<T>* currentCommand;
		long                 command = GetNextWord(&line, word, &endOfLine);

		switch (command)
		{
		case LH_SCRIPT_COMMAND_NONE:
			break;
		case LH_SCRIPT_COMMAND_ENDIF:
			if (ifLevel-- <= -1)
				return LH_ERROR;
			break;
		case LH_SCRIPT_COMMAND_REM:
			return LH_OK;
		case LH_SCRIPT_COMMAND_VAR: {
			LHScriptVariable<T>* variable = FindVariable(word);
			if (variable == NULL)
				return LH_ERROR;
			GetNextWord(&line, word, &endOfLine);
			if (endOfLine || word[0] != '=')
				return LH_ERROR;
			GetNextWord(&line, word, &endOfLine);
			switch (variable->type)
			{
			case LH_SCRIPT_VARIABLE_TYPE_NUMBER:
				variable->value = LHStringOps<T>::atoi(word);
				break;
			case LH_SCRIPT_VARIABLE_TYPE_FLOAT:
				*(float*)&variable->value = LHStringOps<T>::atof(word);
				break;
			case LH_SCRIPT_VARIABLE_TYPE_STRING:
				if (variable->value != 0)
					delete (T*)variable->value;
				size_t length = LHStringOps<T>::strlen(word);
				variable->value = (long)NEW(737) T[length + 1];
				if (variable->value == 0)
					return LH_ERROR;
				LHStringOps<T>::strcpy((T*)variable->value, word);
				break;
			}
			break;
		}
		case LH_SCRIPT_COMMAND_IF:
			if (ifLevel != -1 && !ifConditionStack[ifLevel])
				return LH_OK;
			command = GetNextWord(&line, word, &endOfLine);
			if (command != LH_SCRIPT_COMMAND_NONE)
				count = 2;
			else
				firstPram = 1;
		default:
			if (ifLevel != -1 && !ifConditionStack[ifLevel])
				return LH_OK;
			if (command > 0)
				currentCommand = &Commands[command - 1];
			else
				currentCommand = &commands[-1 - command];
			for (; count >= 1; count--)
			{
				unsigned long i;
				for (i = firstPram; i < ARRAY_SIZE(Pram.text) && currentCommand->params[i] != ' ' && !endOfLine; i++)
				{
					if (GetNextWord(&line, Pram.text[i], &endOfLine) == LH_SCRIPT_COMMAND_VAR)
					{
						LHScriptVariable<T>* variable = FindVariable(Pram.text[i]);
						if (variable == NULL)
							return LH_ERROR;
						switch (variable->type)
						{
						case LH_SCRIPT_VARIABLE_TYPE_NUMBER:
							if (currentCommand->params[i] != 'N')
								return LH_ERROR;
							Pram.number[i] = variable->value;
							break;
						case LH_SCRIPT_VARIABLE_TYPE_FLOAT:
							if (currentCommand->params[i] != 'F')
								return LH_ERROR;
							Pram.flt[i] = *(float*)&variable->value;
							break;
						case LH_SCRIPT_VARIABLE_TYPE_STRING:
							if (variable->value == 0)
								return LH_ERROR;
							LHStringOps<T>::strcpy(Pram.text[i], (T*)variable->value);
							break;
						}
					}
					else if (currentCommand->params[i] == 'N')
						Pram.number[i] = LHStringOps<T>::atol(Pram.text[i]);
					else if (currentCommand->params[i] == 'F')
						Pram.flt[i] = LHStringOps<T>::atof(Pram.text[i]);
				}
				char* params = currentCommand->params;
				if (i != ARRAY_SIZE(Pram.text) &&
				    (params[i] == 'L' || params[i] == 'A' || params[i] == 'N' || params[i] == 'F'))
					return LH_ERROR;
				if (count == 2)
				{
					if (endOfLine == true)
						return LH_ERROR;
					LHStringOps<T>::itoa(ProcessCommand(command, &Pram), Pram.text[0], 10);
					currentCommand = &Commands[LH_SCRIPT_COMMAND_IF - 1];
					command = LH_SCRIPT_COMMAND_IF;
					firstPram = 1;
				}
				else
				{
					ProcessCommand(command, &Pram);
				}
			}
			break;
		}
	}
	return LH_OK;
}

template <class T> long LHScriptX<T>::GetNextWord(T** cursor, T* word, unsigned char* end_of_line)
{
	T* out = word;

	*out = 0;
	while (LHStringOps<T>::isspace(**cursor) && **cursor != 0)
		(*cursor)++;
	if (**cursor == '\n' || **cursor == 0)
		*end_of_line = true;
	if (**cursor == '"')
	{
		(*cursor)++;
		while (**cursor != '"' && **cursor != 0 && **cursor != '\n')
			*out++ = *(*cursor)++;
		*out = 0;
		if (**cursor == '"')
		{
			(*cursor)++;
			while (LHStringOps<T>::isspace(**cursor) && **cursor != 0)
				(*cursor)++;
			if (**cursor == ',' || **cursor == '(' || **cursor == ')' || **cursor == ':')
				(*cursor)++;
		}
		if (**cursor == '\n' || **cursor == 0)
			*end_of_line = true;
	}
	else
	{
		if (**cursor == '=' || **cursor == '!' || **cursor == '>' || **cursor == '<')
		{
			*out++ = *(*cursor)++;
			if (**cursor == '=' || **cursor == '>')
				*out++ = *(*cursor)++;
		}
		else
		{
			while (!LHStringOps<T>::isspace(**cursor) && **cursor != 0)
			{
				if (**cursor == ',' || **cursor == '(' || **cursor == ')' || **cursor == ':')
				{
					(*cursor)++;
					break;
				}
				if (**cursor == '=' || **cursor == '!' || **cursor == '>' || **cursor == '<')
					break;
				*out++ = toupper(*(*cursor)++);
			}
		}
		*out = 0;
		if (**cursor == '\n' || **cursor == 0)
			*end_of_line = true;

		short index;
		for (index = 0; Commands[index].name != NULL; index++)
		{
			if (!LHStringOps<T>::strcmp(word, Commands[index].name))
				return index + 1;
		}
		if (commands != NULL)
		{
			for (index = 0; commands[index].name != NULL; index++)
			{
				if (!LHStringOps<T>::strcmp(word, commands[index].name))
					return -1 - index;
			}
		}
		if (FindVariable(word) != NULL)
			return LH_SCRIPT_COMMAND_VAR;
	}
	return LH_SCRIPT_COMMAND_NONE;
}

template <class T> void LHScriptX<T>::DestroyVariables()
{
	LHScriptVariable<T>* variable = variables;
	while (variable != NULL)
	{
		if (variable->name != NULL)
			delete variable->name;
		switch (variable->type)
		{
		case LH_SCRIPT_VARIABLE_TYPE_STRING:
			if (variable->value != 0)
				delete (T*)variable->value;
			break;
		}
		LHScriptVariable<T>* next = variable->next;
		delete variable;
		variable = next;
	}
	variables = NULL;
}

template <class T> LHScriptVariable<T>* LHScriptX<T>::FindVariable(T* name)
{
	if (*name != 0)
	{
		for (LHScriptVariable<T>* variable = variables; variable != NULL; variable = variable->next)
		{
			if (!LHStringOps<T>::strcmp(name, variable->name))
				return variable;
		}
	}
	return NULL;
}

template <class T> LH_RETURN LHScriptX<T>::CommandIf(T* value1, T* condition, T* value2)
{
	unsigned char index;
	long          conditionValue1;
	long          conditionValue2;

	for (index = 0; NamesToCondition[index] != NULL; index++)
	{
		if (!LHStringOps<T>::strcmp(NamesToCondition[index], condition))
			break;
	}
	if (NamesToCondition[index] == NULL)
		return LH_ERROR;
	if (GetConditionValue(value1, &conditionValue1) != LH_OK)
		return LH_ERROR;
	if (GetConditionValue(value2, &conditionValue2) != LH_OK)
		return LH_ERROR;
	ifLevel++;
	if (ifLevel >= ARRAY_SIZE(ifConditionStack))
		return LH_ERROR;
	ifConditionStack[ifLevel] = GetConditionState(conditionValue1, index, conditionValue2);
	return LH_OK;
}

template <class T> LH_RETURN LHScriptX<T>::CreateVariable(long command, LHScriptPramX<T>* pram)
{
	LHScriptVariable<T>* variable = NEW(1032) LHScriptVariable<T>;
	if (variable != NULL)
	{
		memset(variable, 0, sizeof(*variable));
		variable->name = NEW(1035) T[LHStringOps<T>::strlen(pram->text[0]) + 1];
		if (variable->name != NULL)
		{
			LHStringOps<T>::strcpy(variable->name, pram->text[0]);
			switch (command)
			{
			case LH_SCRIPT_COMMAND_SLONG - 1:
				variable->type = LH_SCRIPT_VARIABLE_TYPE_NUMBER;
				break;
			case LH_SCRIPT_COMMAND_FLOAT - 1:
				variable->type = LH_SCRIPT_VARIABLE_TYPE_FLOAT;
				break;
			case LH_SCRIPT_COMMAND_CBYTE - 1:
				variable->type = LH_SCRIPT_VARIABLE_TYPE_STRING;
				break;
			}
			if (variables != NULL)
				variable->next = variables;
			variables = variable;
			return LH_OK;
		}
		delete variable;
	}
	return LH_ERROR;
}

template <class T> LH_RETURN LHScriptX<T>::GetConditionValue(T* name, long* value)
{
	if (LHStringOps<T>::isdigit(*name) || *name == '-')
	{
		*value = LHStringOps<T>::atoi(name);
		return LH_OK;
	}
	long index;
	for (index = 0; Conditions[index] != NULL; index++)
	{
		if (!LHStringOps<T>::strcmp(Conditions[index], name))
		{
			switch (index)
			{
			case LH_SCRIPT_CONDITION_VALUE_MAX_DEPTH:
				*value = LHSys.screen.MaxDepth();
				break;
			case LH_SCRIPT_CONDITION_VALUE_OK:
				*value = LH_OK;
				break;
			case LH_SCRIPT_CONDITION_VALUE_FAIL:
				*value = LH_FAIL;
				break;
			case LH_SCRIPT_CONDITION_VALUE_ERROR:
				*value = LH_ERROR;
				break;
			case LH_SCRIPT_CONDITION_VALUE_NO_MEMORY:
				*value = LH_NO_MEMORY;
				break;
			}
			return LH_OK;
		}
	}
	if (conditionNames != NULL)
	{
		for (index = 0; conditionNames[index] != NULL; index++)
		{
			if (!LHStringOps<T>::strcmp(conditionNames[index], name))
				return conditionCallback(index, value);
		}
	}
	return LH_ERROR;
}

template <class T> char LHScriptX<T>::GetConditionState(long value1, unsigned char condition, long value2)
{
	switch (condition)
	{
	case LH_SCRIPT_CONDITION_ASSIGN:
	case LH_SCRIPT_CONDITION_EQUAL:
		return value1 == value2;
	case LH_SCRIPT_CONDITION_LESS_GREATER:
	case LH_SCRIPT_CONDITION_NOT_EQUAL:
		return value1 != value2;
	case LH_SCRIPT_CONDITION_LESS:
		return value1 < value2;
	case LH_SCRIPT_CONDITION_GREATER:
		return value1 > value2;
	case LH_SCRIPT_CONDITION_LESS_EQUAL:
		return value1 <= value2;
	case LH_SCRIPT_CONDITION_GREATER_EQUAL:
		return value1 >= value2;
	default:
		return false;
	}
}

void LHScriptX<wchar_t>::PostFileOpenStuff(LHReleasedOSFile& file)
{
	size_t  bytesRead = 0;
	wchar_t byteOrderMark;
	file.Read(&byteOrderMark, sizeof(byteOrderMark), &bytesRead);
}

void bodge_to_force_compilation_of_versions()
{
	LHScriptX<char>           scriptC;
	LHScriptX<wchar_t>        scriptW;
	LHScriptCommandX<char>    commandC;
	LHScriptCommandX<wchar_t> commandW;

	scriptC.Load(NULL, (long*)NULL);
	scriptC.Load(NULL, (LHScriptCommandX<char>*)NULL, NULL, (char**)NULL, NULL, NULL);
	scriptC.Load(NULL, (LHScriptCommandX<char>*)NULL, NULL, (long*)NULL);
	scriptC.Load(NULL, (char**)NULL, NULL, (long*)NULL);
	scriptC.SetVariables(NULL, NULL, NULL);
	LHReleasedOSFile file;
	scriptC.LoadOneLine(file, NULL);
	scriptC.DontProcessNumLines(file, NULL, 0);
	scriptC.InitIfLevel();
	scriptC.ScanLine(NULL);
	scriptW.Load(NULL, (long*)NULL);
	scriptW.Load(NULL, (LHScriptCommandX<wchar_t>*)NULL, NULL, (wchar_t**)NULL, NULL, NULL);
	scriptW.Load(NULL, (LHScriptCommandX<wchar_t>*)NULL, NULL, (long*)NULL);
	scriptW.Load(NULL, (wchar_t**)NULL, NULL, (long*)NULL);
	scriptW.SetVariables(NULL, NULL, NULL);
	scriptW.LoadOneLine(file, NULL);
	scriptW.DontProcessNumLines(file, NULL, 0);
	scriptW.InitIfLevel();
	scriptW.ScanLine(NULL);
	commandC.GetCommandAsText(NULL);
	commandW.GetCommandAsText(NULL);
}

char* LHStringOps<char>::strcat(char* dst, const char* src)
{
	return ::strcat(dst, src);
}

char* LHStringOps<char>::strcpy(char* dst, const char* src)
{
	return ::strcpy(dst, src);
}

size_t LHStringOps<char>::strlen(const char* str)
{
	return ::strlen(str);
}

int LHStringOps<char>::strcmp(const char* string1, const char* string2)
{
	return ::strcmp(string1, string2);
}

const char* LHStringOps<char>::strchr(const char* str, int c)
{
	return ::strchr(str, c);
}

char* LHStringOps<char>::strchr(char* str, int c)
{
	return ::strchr(str, c);
}

const char* LHStringOps<char>::strrchr(const char* str, int c)
{
	return ::strrchr(str, c);
}

char* LHStringOps<char>::strrchr(char* str, int c)
{
	return ::strrchr(str, c);
}

const char* LHStringOps<char>::strstr(const char* str, const char* sub)
{
	return ::strstr(str, sub);
}

char* LHStringOps<char>::strstr(char* str, const char* sub)
{
	return ::strstr(str, sub);
}

const char* LHStringOps<char>::strpbrk(const char* str, const char* set)
{
	return ::strpbrk(str, set);
}

char* LHStringOps<char>::strpbrk(char* str, const char* set)
{
	return ::strpbrk(str, set);
}

size_t LHStringOps<char>::strspn(const char* str, const char* set)
{
	return ::strspn(str, set);
}

int LHStringOps<char>::isalpha(char c)
{
	return ::isalpha(c);
}

int LHStringOps<char>::isupper(char c)
{
	return ::isupper(c);
}

int LHStringOps<char>::islower(char c)
{
	return ::islower(c);
}

int LHStringOps<char>::isdigit(char c)
{
	return ::isdigit(c);
}

int LHStringOps<char>::isspace(char c)
{
	return ::isspace(c);
}

float LHStringOps<char>::atof(const char* str)
{
	return (float)::atof(str);
}

int LHStringOps<char>::atoi(const char* str)
{
	return ::atoi(str);
}

long LHStringOps<char>::atol(const char* str)
{
	return ::atol(str);
}

wchar_t* LHStringOps<wchar_t>::strcat(wchar_t* dst, const wchar_t* src)
{
	return ::wcscat(dst, src);
}

wchar_t* LHStringOps<wchar_t>::strcpy(wchar_t* dst, const wchar_t* src)
{
	return ::wcscpy(dst, src);
}

size_t LHStringOps<wchar_t>::strlen(const wchar_t* str)
{
	return ::wcslen(str);
}

int LHStringOps<wchar_t>::strcmp(const wchar_t* string1, const wchar_t* string2)
{
	return ::wcscmp(string1, string2);
}

const wchar_t* LHStringOps<wchar_t>::strchr(const wchar_t* str, wchar_t c)
{
	return ::wcschr(str, c);
}

wchar_t* LHStringOps<wchar_t>::strchr(wchar_t* str, wchar_t c)
{
	return (wchar_t*)::wcschr((const wchar_t*)str, c);
}

const wchar_t* LHStringOps<wchar_t>::strrchr(const wchar_t* str, wchar_t c)
{
	return ::wcsrchr(str, c);
}

wchar_t* LHStringOps<wchar_t>::strrchr(wchar_t* str, wchar_t c)
{
	return (wchar_t*)::wcsrchr((const wchar_t*)str, c);
}

const wchar_t* LHStringOps<wchar_t>::strstr(const wchar_t* str, const wchar_t* sub)
{
	return ::wcsstr(str, sub);
}

wchar_t* LHStringOps<wchar_t>::strstr(wchar_t* str, const wchar_t* sub)
{
	return (wchar_t*)::wcsstr((const wchar_t*)str, sub);
}

const wchar_t* LHStringOps<wchar_t>::strpbrk(const wchar_t* str, const wchar_t* set)
{
	return ::wcspbrk(str, set);
}

wchar_t* LHStringOps<wchar_t>::strpbrk(wchar_t* str, const wchar_t* set)
{
	return (wchar_t*)::wcspbrk((const wchar_t*)str, set);
}

size_t LHStringOps<wchar_t>::strspn(const wchar_t* str, const wchar_t* set)
{
	return ::wcsspn(str, set);
}

int LHStringOps<wchar_t>::isalpha(wchar_t c)
{
	return ::iswalpha(c);
}

int LHStringOps<wchar_t>::isupper(wchar_t c)
{
	return ::iswupper(c);
}

int LHStringOps<wchar_t>::islower(wchar_t c)
{
	return ::iswlower(c);
}

int LHStringOps<wchar_t>::isdigit(wchar_t c)
{
	return ::iswdigit(c);
}

int LHStringOps<wchar_t>::isspace(wchar_t c)
{
	return ::iswspace(c);
}

float LHStringOps<wchar_t>::atof(const wchar_t* str)
{
	return (float)::atof(LHWCHAR2CHAR(str));
}

int LHStringOps<wchar_t>::atoi(const wchar_t* str)
{
	return ::atoi(LHWCHAR2CHAR(str));
}

long LHStringOps<wchar_t>::atol(const wchar_t* str)
{
	return ::atol(LHWCHAR2CHAR(str));
}

char* LHStringOps<wchar_t>::makechar(wchar_t* string)
{
	return LHWCHAR2CHAR(string);
}

char* LHStringOps<char>::makechar(char* string)
{
	return string;
}

wchar_t* LHStringOps<wchar_t>::fromchar(char* string)
{
	return LHCHAR2WCHAR(string);
}

char* LHStringOps<char>::fromchar(char* string)
{
	return string;
}

char* LHStringOps<char>::itoa(int value, char* string, int radix)
{
	return ::_itoa(value, string, radix);
}

wchar_t* LHStringOps<wchar_t>::itoa(int value, wchar_t* string, int radix)
{
	return ::_itow(value, string, radix);
}
