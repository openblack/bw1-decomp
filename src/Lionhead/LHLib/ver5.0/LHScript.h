#ifndef BW1_DECOMP_LH_SCRIPT_INCLUDED_H
#define BW1_DECOMP_LH_SCRIPT_INCLUDED_H

#include <stdint.h> /* For uint8_t */

#include "LHReturn.h"

// Forward Declares

class LHReleasedOSFile;

enum LH_SCRIPT_COMMAND
{
	LH_SCRIPT_COMMAND_NONE,
	LH_SCRIPT_COMMAND_OPEN_SCREEN,
	LH_SCRIPT_COMMAND_BUILD_ALL_MNT_TEXTURE,
	LH_SCRIPT_COMMAND_D3D_SETUP,
	LH_SCRIPT_COMMAND_SWAP_TEXTURE_AGP_VS_LOCAL,
	LH_SCRIPT_COMMAND_MNT_NAME,
	LH_SCRIPT_COMMAND_USE_LOW_TEXTURE,
	LH_SCRIPT_COMMAND_SHOW_DEBUG_INFO,
	LH_SCRIPT_COMMAND_SET_AGP_MEM,
	LH_SCRIPT_COMMAND_SET_VRAM_MEM,
	LH_SCRIPT_COMMAND_USE_SMALL_BUMP,
	LH_SCRIPT_COMMAND_USE_WIREFRAME,
	LH_SCRIPT_COMMAND_SET_VANISH_OBJECT_DIST,
	LH_SCRIPT_COMMAND_ALLOC_MOUSE_SURFACE,
	LH_SCRIPT_COMMAND_OPEN_KEYBOARD,
	LH_SCRIPT_COMMAND_OPEN_MOUSE,
	LH_SCRIPT_COMMAND_OPEN_SOUND,
	LH_SCRIPT_COMMAND_LOAD_BMP,
	LH_SCRIPT_COMMAND_LOAD_SPRITES_DEPTH,
	LH_SCRIPT_COMMAND_LOAD_SPRITES,
	LH_SCRIPT_COMMAND_LOAD_DATA,
	LH_SCRIPT_COMMAND_LOAD_FONT_DEPTH,
	LH_SCRIPT_COMMAND_LOAD_FONT,
	LH_SCRIPT_COMMAND_SET_TRANSPARENCY,
	LH_SCRIPT_COMMAND_SLONG,
	LH_SCRIPT_COMMAND_FLOAT,
	LH_SCRIPT_COMMAND_CBYTE,
	LH_SCRIPT_COMMAND_IF,
	LH_SCRIPT_COMMAND_ENDIF,
	LH_SCRIPT_COMMAND_REM,
	LH_SCRIPT_COMMAND_VAR,
	LH_SCRIPT_COMMAND_LAST
};

#define LH_SCRIPT_MAX_PARAMS 12

template <class T> struct LHScriptCommandX
{
	T*   name;
	char params[LH_SCRIPT_MAX_PARAMS];

	// BW1W120 007e7fb0 BW1M119 01152920 (LHCombined Release)
	T* GetCommandAsText(T* text);
};

template <class T> struct LHScriptPramX
{
	T     text[LH_SCRIPT_MAX_PARAMS][2048];
	long  number[LH_SCRIPT_MAX_PARAMS];
	float flt[LH_SCRIPT_MAX_PARAMS];
};

enum LH_SCRIPT_RESOURCE_TYPE
{
	LH_SCRIPT_RESOURCE_TYPE_NONE,
	LH_SCRIPT_RESOURCE_TYPE_DATA,
	LH_SCRIPT_RESOURCE_TYPE_SPRITE,
	LH_SCRIPT_RESOURCE_TYPE_SPRITE_LIST,
};

struct LHScriptResource
{
	uint8_t type;
	void*   data;
	char    name[256];
};

enum LH_SCRIPT_VARIABLE_TYPE
{
	LH_SCRIPT_VARIABLE_TYPE_NUMBER,
	LH_SCRIPT_VARIABLE_TYPE_STRING,
	LH_SCRIPT_VARIABLE_TYPE_FLOAT,
};

template <class T> struct LHScriptVariable
{
	LH_SCRIPT_VARIABLE_TYPE type;  /* 0x0 */
	T*                      name;  /* 0x4 */
	long                    value; /* 0x8 long / T* / float depending on type */
	LHScriptVariable<T>*    next;  /* 0xc */
};

template <class T> class LHScriptX
{
public:
	long                 ifLevel;
	long                 lineNumber;
	char                 ifConditionStack[20];
	LHScriptVariable<T>* variables;
	LHScriptCommandX<T>* commands;
	LH_RETURN(__cdecl* commandCallback)(long command, LHScriptPramX<T>* pram);
	T** conditionNames;
	LH_RETURN(__cdecl* conditionCallback)(long condition, long* value);

	// BW1W120 00c343c0 BW1M119 011dbaa4 (LHCombined Release)
	// BW1W120 00c345b0 BW1M119 011dbc94 (LHCombined Release)
	static LHScriptCommandX<T> Commands[];
	// BW1W120 00c347a0 BW1M119 011dbe84 (LHCombined Release)
	// BW1W120 00c347b8 BW1M119 011dbe9c (LHCombined Release)
	static T* Conditions[];
	// BW1W120 00c347d0 BW1M119 011dbeb4 (LHCombined Release)
	// BW1W120 00c347f4 BW1M119 011dbed8 (LHCombined Release)
	static T* NamesToCondition[];
	// BW1W120 00fb9d40 BW1M119 0136d664 (LHCombined Release)
	// BW1W120 00fadce0 BW1M119 013736c4 (LHCombined Release)
	static LHScriptPramX<T> Pram;

	// Non-virtual methods

	// BW1W120 007e7380 BW1M119 011531f0 (LHCombined Release)
	LH_RETURN Load(char* file_name, long* param_2);
	// BW1W120 007e7320 BW1M119 01153030 (LHCombined Release)
	LH_RETURN Load(char* file_name, LHScriptCommandX<T>*                              new_commands,
	               LH_RETURN(__cdecl* command_callback)(long, LHScriptPramX<T>*), T** condition_names,
	               LH_RETURN(__cdecl* condition_callback)(long, long*), long*         param_6);
	// BW1W120 007e72c0 BW1M119 01152e90 (LHCombined Release)
	LH_RETURN Load(char* file_name, LHScriptCommandX<T>*                                new_commands,
	               LH_RETURN(__cdecl* command_callback)(long, LHScriptPramX<T>*), long* param_4);
	// BW1W120 007e7260 BW1M119 01152d10 (LHCombined Release)
	LH_RETURN Load(char* file_name, T** condition_names, LH_RETURN(__cdecl* condition_callback)(long, long*),
	               long* param_4);
	// BW1W120 007e73d0 BW1M119 01152c40 (LHCombined Release)
	LH_RETURN SetVariables(LHScriptCommandX<T>* new_commands,
	                       LH_RETURN(__cdecl* command_callback)(long, LHScriptPramX<T>*), long* param_3);
	// BW1W120 007e7400 BW1M119 01152ac0 (LHCombined Release)
	bool LoadOneLine(LHReleasedOSFile& file, T* line);
	// BW1W120 007e74c0 BW1M119 01151360 (LHCombined Release)
	bool DontProcessNumLines(LHReleasedOSFile& file, T* line, unsigned long num_lines);
	// BW1W120 007e7530 BW1M119 01151460 (LHCombined Release)
	void InitIfLevel();
	// BW1W120 007e7540 BW1M119 011514a0 (LHCombined Release)
	LH_RETURN ScanLine(T* line);
	// BW1W120 007e8170 BW1M119 01154080 (LHCombined Release)
	LH_RETURN LoadFile(char* file_name, long* param_2);
	// BW1W120 007e8240 BW1M119 01151940 (LHCombined Release)
	LH_RETURN ProcessCommand(long command, LHScriptPramX<T>* pram);
	// BW1W120 007e8a90 BW1M119 01151f20 (LHCombined Release)
	long GetNextWord(T** cursor, T* word, unsigned char* end_of_line);
	// BW1W120 007e8cb0 BW1M119 011543d0 (LHCombined Release)
	void DestroyVariables();
	// BW1W120 007e8d10 BW1M119 011526d0 (LHCombined Release)
	LHScriptVariable<T>* FindVariable(T* name);
	// BW1W120 007e9910 BW1M119 01152310 (LHCombined Release)
	LH_RETURN CommandIf(T* value1, T* condition, T* value2);
	// BW1W120 007e9a10 BW1M119 01152570 (LHCombined Release)
	LH_RETURN CreateVariable(long command, LHScriptPramX<T>* pram);
	// BW1W120 007e9ad0 BW1M119 011544b0 (LHCombined Release)
	void PostFileOpenStuff(LHReleasedOSFile& file);
	// BW1W120 007e9ca0 BW1M119 01154220 (LHCombined Release)
	LH_RETURN GetConditionValue(T* name, long* value);
	// BW1W120 007e9e00 BW1M119 01152450 (LHCombined Release)
	char GetConditionState(long value1, unsigned char condition, long value2);
};

// BW1W120 007e6b70 BW1M119 null
void bodge_to_force_compilation_of_versions();

#endif /* BW1_DECOMP_LH_SCRIPT_INCLUDED_H */
