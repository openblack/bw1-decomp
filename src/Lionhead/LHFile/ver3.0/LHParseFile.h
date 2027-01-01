#ifndef BW1_DECOMP_LH_PARSE_FILE_INCLUDED_H
#define BW1_DECOMP_LH_PARSE_FILE_INCLUDED_H

#include <re_common.h> /* For bool32_t */
#include <stddef.h>    /* For NULL */
#include <stdint.h>    /* For uint16_t, uint32_t */
#include <stdio.h>     /* For FILE */

#define LH_PARSE_FILE_ENUM_BLOCK_SIZE 200

enum LH_PARSE_FILE_ERROR
{
	LH_PARSE_FILE_ERROR_NONE = 0,
	LH_PARSE_FILE_ERROR_UNTERMINATED_COMMENT = 1,
	LH_PARSE_FILE_ERROR_NO_ENUM_LIST = 2,
	LH_PARSE_FILE_ERROR_INCOMPLETE_ENUM = 3,
	LH_PARSE_FILE_ERROR_EXPECTING_OPEN_BRACE = 4,
	LH_PARSE_FILE_ERROR_EXPECTING_MEMBER = 5,
	LH_PARSE_FILE_ERROR_EXPECTING_VALUE = 6,
	LH_PARSE_FILE_ERROR_EMPTY_ENUM_LIST = 7,
	LH_PARSE_FILE_ERROR_INVALID_ENUM_LIST = 8,
	LH_PARSE_FILE_ERROR_EXPECTING_COMMA = 9,
	LH_PARSE_FILE_ERROR_LINE_TOO_LONG = 10,
	LH_PARSE_FILE_ERROR_OPEN_FAILED = 11,
	LH_PARSE_FILE_ERROR_DUPLICATE_ENUM = 12,
	LH_PARSE_FILE_ERROR_UNKNOWN_ENUM_VALUE = 13,
	LH_PARSE_FILE_ERROR_SIZE,
};

enum LH_TOKEN_TYPE
{
	LH_TOKEN_TYPE_NONE = 0,
	LH_TOKEN_TYPE_COMMENT = 1,
	LH_TOKEN_TYPE_COMMA = 2,
	LH_TOKEN_TYPE_OPEN_BRACE = 3,
	LH_TOKEN_TYPE_CLOSE_BRACE = 4,
	LH_TOKEN_TYPE_EQUALS = 5,
	LH_TOKEN_TYPE_ENUM = 6,
	LH_TOKEN_TYPE_SEMICOLON = 7,
	LH_TOKEN_TYPE_NUMBER = 8,
	LH_TOKEN_TYPE_NAME = 9,
	LH_TOKEN_TYPE_PLUS = 10,
};

struct LHEnumPair
{
	char* name;
	long  value;
};

struct LHToken
{
	// BW1W120 inlined BW1M119 012de860
	LHToken()
	{
		Type = LH_TOKEN_TYPE_NONE;
		Value = 0;
		Text = NULL;
	}

	// BW1W120 inlined BW1M119 inlined
	void Set(LH_TOKEN_TYPE type, long value, char* text)
	{
		Type = type;
		Value = value;
		Text = text;
	}

	LH_TOKEN_TYPE Type;
	long          Value;
	char*         Text;
};

class LHParseFile
{
public:
	char        Line[0x100];
	char        Word[0x80];
	char        TokenText[0x80];
	char        EnumName[0x80];
	LHToken     Pushback;
	LHEnumPair* EnumPairs;
	LHEnumPair* EnumSorted;
	uint16_t    EnumCount;
	uint16_t    field_0x296;
	uint32_t    field_0x298;
	uint32_t    LineNumber;
	char*       ParsePtr;
	char*       ScanPtr;
	char*       FileName;
	FILE*       File;
	const char* Delimiters;
	uint16_t    LineLength;
	uint16_t    WordLength;
	uint32_t    Unused;

	// BW1W120 inlined BW1M119 inlined
	LHParseFile(char* path, const char* delimiters)
	{
		FileName = path;
		File = NULL;
		LineLength = 0;
		WordLength = 0;
		Delimiters = delimiters;
		Unused = 0;
		LineNumber = 0;
		EnumName[0] = '\0';
		EnumPairs = NULL;
		EnumSorted = NULL;
		EnumCount = 0;
	}
	// BW1W120 007bea60 BW1M119 01166cc0 (LHCombined Release)
	~LHParseFile();

	// BW1W120 007be480 BW1M119 01167750 (LHCombined Release)
	bool32_t Open();
	// BW1W120 007be4b0 BW1M119 01167640 (LHCombined Release)
	bool32_t Close();
	// BW1W120 007be510 BW1M119 011675a0 (LHCombined Release)
	bool32_t GetNextTokenIgnoreComments(LHToken* token);
	// BW1W120 007be530 BW1M119 01167500 (LHCombined Release)
	bool32_t FindEnumVal(char* name, long* value);
	// BW1W120 007be570 BW1M119 01167430 (LHCombined Release)
	bool32_t FindEnumValLinear(char* name, long* value);
	// BW1W120 007be5f0 BW1M119 01167350 (LHCombined Release)
	void FreeEnumList();
	// BW1W120 007be670 BW1M119 011672b0 (LHCombined Release)
	bool32_t ParseEnumList();
	// BW1W120 007be6a0 BW1M119 01166d40 (LHCombined Release)
	bool32_t _ParseEnumList();
	// BW1W120 007bea70 BW1M119 011664a0 (LHCombined Release)
	bool32_t GetNextToken(LHToken* token);
	// BW1W120 007bf030 BW1M119 01166340 (LHCombined Release)
	bool32_t GetNextLine();
	// BW1W120 007bf0d0 BW1M119 01166130 (LHCombined Release)
	bool32_t GetNextWord();
};

// BW1W120 007be400 BW1M119 01167850 (LHCombined Release)
int LHEnumPairCompare(const void* a, const void* b);
// BW1W120 007be440 BW1M119 011677f0 (LHCombined Release)
int LHEnumPairCompareWithString(const void* name, const void* pair);

#endif /* BW1_DECOMP_LH_PARSE_FILE_INCLUDED_H */
