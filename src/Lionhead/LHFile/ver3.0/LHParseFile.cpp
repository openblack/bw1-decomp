#include <Lionhead/LHFile/ver3.0/LHParseFile.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Lionhead/LHLog/ver4.0/LHLogger.h>

// clang-format off
static LHErrorCode LHParseFileErrors[LH_PARSE_FILE_ERROR_SIZE] = {
	{LH_PARSE_FILE_ERROR_NONE, ""},
	{LH_PARSE_FILE_ERROR_UNTERMINATED_COMMENT, "File %s: Expecting End Comment marker */ before EOF"},
	{LH_PARSE_FILE_ERROR_NO_ENUM_LIST, "File %s: No enum list found in file"},
	{LH_PARSE_FILE_ERROR_INCOMPLETE_ENUM, "File %s: enum statement was incomplete and EOF was encountered"},
	{LH_PARSE_FILE_ERROR_EXPECTING_OPEN_BRACE, "File %s: Expecting '{' found something different: Line %d"},
	{LH_PARSE_FILE_ERROR_EXPECTING_MEMBER, "File %s: Expecting enum member - found something different: Line %d"},
	{LH_PARSE_FILE_ERROR_EXPECTING_VALUE, "File %s: Expecting an integer or const value - found something different: Line %d"},
	{LH_PARSE_FILE_ERROR_EMPTY_ENUM_LIST, "File %s: The enum list was empty: Line %d"},
	{LH_PARSE_FILE_ERROR_INVALID_ENUM_LIST, "File %s: The enum list was invalid: Line %d"},
	{LH_PARSE_FILE_ERROR_EXPECTING_COMMA, "File %s: Expecting comma found '%s': Line %d"},
	{LH_PARSE_FILE_ERROR_LINE_TOO_LONG, "File %s: The input line exceeded the maximum allowed length: Line %d"},
	{LH_PARSE_FILE_ERROR_OPEN_FAILED, "File %s: Input file could not be opened"},
	{LH_PARSE_FILE_ERROR_DUPLICATE_ENUM, "File %s: Duplicate enum %s in the enum list"},
	{LH_PARSE_FILE_ERROR_UNKNOWN_ENUM_VALUE, "File %s: Line %d An unknown enum value %s was specified"},
};
// clang-format on
static LHErrorCode* LHLogErrorCodes = LHParseFileErrors;

int LHEnumPairCompare(const void* a, const void* b)
{
	return strcmp(((LHEnumPair*)a)->name, ((LHEnumPair*)b)->name);
}

int LHEnumPairCompareWithString(const void* name, const void* pair)
{
	return strcmp((const char*)name, ((LHEnumPair*)pair)->name);
}

bool32_t LHParseFile::Open()
{
	Close();
	File = fopen(FileName, "r");
	return File != NULL;
}

bool32_t LHParseFile::Close()
{
	bool32_t result;

	if (File != NULL)
		result = fclose(File) == 0;
	File = NULL;
	LineLength = 0;
	WordLength = 0;
	Unused = 0;
	LineNumber = 0;
	FreeEnumList();
	return result;
}

bool32_t LHParseFile::GetNextTokenIgnoreComments(LHToken* token)
{
	bool32_t result;

	do
		result = GetNextToken(token);
	while (result && token->Type == LH_TOKEN_TYPE_COMMENT);
	return result;
}

bool32_t LHParseFile::FindEnumVal(char* name, long* value)
{
	LHEnumPair* pair =
		(LHEnumPair*)bsearch(name, EnumSorted, EnumCount, sizeof(LHEnumPair), LHEnumPairCompareWithString);
	if (pair != NULL)
		*value = pair->value;
	return pair != NULL;
}

bool32_t LHParseFile::FindEnumValLinear(char* name, long* value)
{
	for (int i = 0; i < EnumCount; i++)
	{
		if (strcmp(EnumPairs[i].name, name) == 0)
		{
			*value = EnumPairs[i].value;
			return true;
		}
	}
	return false;
}

void LHParseFile::FreeEnumList()
{
	for (unsigned int i = 0; i < EnumCount; i++)
		free(EnumPairs[i].name);
	if (EnumPairs != NULL)
		free(EnumPairs);
	if (EnumSorted != NULL)
		free(EnumSorted);
	EnumName[0] = '\0';
	EnumSorted = NULL;
	EnumPairs = NULL;
	EnumCount = 0;
}

bool32_t LHParseFile::ParseEnumList()
{
	LHSyslog.ClearError();
	bool32_t result = _ParseEnumList();
	if (!result && LHLogger::GetCode() != LH_PARSE_FILE_ERROR_NO_ENUM_LIST)
		return false;
	return result;
}

bool32_t LHParseFile::_ParseEnumList()
{
	LHToken token;
	int     count = 0;

	FreeEnumList();
	for (;;)
	{
		if (!GetNextTokenIgnoreComments(&token))
			return false;
		if (token.Type == LH_TOKEN_TYPE_ENUM)
		{
			if (!GetNextTokenIgnoreComments(&token))
				return false;
			if (token.Type == LH_TOKEN_TYPE_NAME)
			{
				strcpy(EnumName, token.Text);
				if (!GetNextTokenIgnoreComments(&token))
					return false;
				if (token.Type == LH_TOKEN_TYPE_SEMICOLON)
					continue;
			}
			if (token.Type != LH_TOKEN_TYPE_OPEN_BRACE)
				return false;
			break;
		}
	}

	long value = -1;
	for (;;)
	{
		if (count % LH_PARSE_FILE_ENUM_BLOCK_SIZE == 0)
		{
			EnumPairs = (LHEnumPair*)realloc(EnumPairs, (count / LH_PARSE_FILE_ENUM_BLOCK_SIZE + 1) *
			                                                LH_PARSE_FILE_ENUM_BLOCK_SIZE * sizeof(LHEnumPair));
		}
		if (!GetNextTokenIgnoreComments(&token))
			return false;
		if (token.Type != LH_TOKEN_TYPE_NAME)
			return false;
		EnumPairs[count].name = (char*)malloc(strlen(token.Text) + 1);
		EnumPairs[count].value = ++value;
		strcpy(EnumPairs[count].name, token.Text);
		if (!GetNextTokenIgnoreComments(&token))
			return false;
		switch (token.Type)
		{
		case LH_TOKEN_TYPE_EQUALS:
			EnumPairs[count].value = 0;
			do
			{
				if (!GetNextTokenIgnoreComments(&token))
					return false;
				if (token.Type != LH_TOKEN_TYPE_NUMBER && token.Type != LH_TOKEN_TYPE_NAME)
					return false;
				if (token.Type == LH_TOKEN_TYPE_NUMBER)
				{
					EnumPairs[count].value += token.Value;
					value = EnumPairs[count].value;
				}
				if (token.Type == LH_TOKEN_TYPE_NAME)
				{
					long found;
					if (!FindEnumValLinear(token.Text, &found))
						return false;
					EnumPairs[count].value += found;
					value = EnumPairs[count].value;
				}
				if (!GetNextTokenIgnoreComments(&token))
					return false;
			} while (token.Type == LH_TOKEN_TYPE_PLUS);
			Pushback = token;
			if (!GetNextTokenIgnoreComments(&token))
				return false;
			if (token.Type == LH_TOKEN_TYPE_CLOSE_BRACE)
				break;
			if (token.Type != LH_TOKEN_TYPE_COMMA)
				return false;
		case LH_TOKEN_TYPE_COMMA:
			if (!GetNextTokenIgnoreComments(&token))
				return false;
			if (token.Type != LH_TOKEN_TYPE_CLOSE_BRACE)
				Pushback = token;
			break;
		case LH_TOKEN_TYPE_CLOSE_BRACE:
			if (count == 0)
				return false;
			break;
		default:
			return false;
		}
		EnumCount++;
		if (token.Type == LH_TOKEN_TYPE_CLOSE_BRACE)
			break;
		count++;
	}

	EnumSorted = (LHEnumPair*)malloc(EnumCount * sizeof(LHEnumPair));
	memcpy(EnumSorted, EnumPairs, EnumCount * sizeof(LHEnumPair));
	qsort(EnumSorted, EnumCount, sizeof(LHEnumPair), LHEnumPairCompare);
	for (int i = 0; i < EnumCount - 1; i++)
	{
		if (strcmp(EnumSorted[i].name, EnumSorted[i + 1].name) == 0)
			return false;
	}
	return true;
}

LHParseFile::~LHParseFile()
{
	Close();
}

static inline bool IsNameStart(char c)
{
	return isalpha(c) || c == '_';
}

static inline bool IsNameChar(char c)
{
	return isalnum(c) || c == '_';
}

static inline bool IsNumberStart(char c)
{
	return isdigit(c) || c == '-';
}

bool32_t LHParseFile::GetNextToken(LHToken* token)
{
	char*    start = ScanPtr;
	uint16_t length;
	uint16_t i;

	if (Pushback.Type != LH_TOKEN_TYPE_NONE)
	{
		*token = Pushback;
		Pushback.Set(LH_TOKEN_TYPE_NONE, 0, NULL);
		return true;
	}
	if (WordLength == 0 || start - Word >= WordLength)
	{
		if (!GetNextWord())
			return false;
		WordLength = strlen(Word);
		start = Word;
		ScanPtr = start;
	}

	char c = *ScanPtr;
	if (IsNameStart(c))
	{
		do
			c = *++ScanPtr;
		while (IsNameChar(c));
		length = ScanPtr - start;
		for (i = 0; i < length; i++)
			TokenText[i] = start[i];
		TokenText[i] = '\0';
		if (strcmp("enum", TokenText) == 0)
		{
			token->Set(LH_TOKEN_TYPE_ENUM, 0, TokenText);
		}
		else
		{
			token->Set(LH_TOKEN_TYPE_NAME, 0, TokenText);
		}
		return true;
	}

	c = *ScanPtr;
	if (IsNumberStart(c))
	{
		char hex = false;
		if (ScanPtr[0] == '0' && (ScanPtr[1] == 'x' || ScanPtr[1] == 'X') &&
		    (isdigit(ScanPtr[2]) || ScanPtr[2] == 'a' || ScanPtr[2] == 'b' || ScanPtr[2] == 'c' || ScanPtr[2] == 'd' ||
		     ScanPtr[2] == 'e' || ScanPtr[2] == 'f' || ScanPtr[2] == 'A' || ScanPtr[2] == 'B' || ScanPtr[2] == 'C' ||
		     ScanPtr[2] == 'D' || ScanPtr[2] == 'E' || ScanPtr[2] == 'F'))
		{
			hex = true;
			ScanPtr += 2;
		}
		if (hex)
		{
			do
				ScanPtr++;
			while (isdigit(*ScanPtr) || *ScanPtr == 'a' || *ScanPtr == 'b' || *ScanPtr == 'c' || *ScanPtr == 'd' ||
			       *ScanPtr == 'e' || *ScanPtr == 'f' || *ScanPtr == 'A' || *ScanPtr == 'B' || *ScanPtr == 'C' ||
			       *ScanPtr == 'D' || *ScanPtr == 'E' || *ScanPtr == 'F');
		}
		else
		{
			while (isdigit(*++ScanPtr))
				;
		}
		length = ScanPtr - start;
		for (i = 0; i < length; i++)
			TokenText[i] = start[i];
		TokenText[i] = '\0';
		char* end;
		token->Set(LH_TOKEN_TYPE_NUMBER, strtol(TokenText, &end, hex ? 16 : 10), TokenText);
		return true;
	}

	if (ScanPtr[0] == '/' && ScanPtr[1] == '/')
	{
		token->Set(LH_TOKEN_TYPE_COMMENT, 0, NULL);
		ParsePtr = &Line[LineLength];
		ScanPtr = &Word[WordLength];
		return true;
	}
	if (ScanPtr[0] == '/' && ScanPtr[1] == '*')
	{
		token->Set(LH_TOKEN_TYPE_COMMENT, 0, NULL);
		ScanPtr += 2;
		while ((ScanPtr = strstr(ScanPtr, "*/")) == NULL)
		{
			if (!GetNextWord())
				return false;
			WordLength = strlen(Word);
			ScanPtr = Word;
		}
		ScanPtr += 2;
		token->Set(LH_TOKEN_TYPE_COMMENT, 0, NULL);
		return true;
	}

	switch (*ScanPtr++)
	{
	case ',':
		token->Set(LH_TOKEN_TYPE_COMMA, 0, NULL);
		break;
	case '=':
		token->Set(LH_TOKEN_TYPE_EQUALS, 0, NULL);
		break;
	case '{':
		token->Set(LH_TOKEN_TYPE_OPEN_BRACE, 0, NULL);
		break;
	case '}':
		token->Set(LH_TOKEN_TYPE_CLOSE_BRACE, 0, NULL);
		break;
	case ';':
		token->Set(LH_TOKEN_TYPE_SEMICOLON, 0, NULL);
		break;
	case '+':
		token->Set(LH_TOKEN_TYPE_PLUS, 0, NULL);
		break;
	default:
		TokenText[0] = *start;
		TokenText[1] = '\0';
		token->Set(LH_TOKEN_TYPE_NAME, 0, TokenText);
		break;
	}
	return true;
}

bool32_t LHParseFile::GetNextLine()
{
	LineLength = 0;
	while (true)
	{
		LineNumber++;
		if (fgets(Line, sizeof(Line), File) == NULL || strlen(Line) >= sizeof(Line) - 1)
			break;
		if (Line[strlen(Line) - 1] == '\n')
			Line[strlen(Line) - 1] = '\0';
		uint32_t length = strlen(Line);
		ParsePtr = Line;
		LineLength = length;
		if (LineLength != 0)
			return true;
	}
	return false;
}

bool32_t LHParseFile::GetNextWord()
{
	if (File == NULL)
		return false;
	if ((LineLength == 0 || ParsePtr - Line >= LineLength) && !GetNextLine())
		return false;
	char* start = ParsePtr = strtok(ParsePtr, Delimiters);
	while (start == NULL)
	{
		if (!GetNextLine())
			return false;
		start = ParsePtr = strtok(ParsePtr, Delimiters);
	}
	ParsePtr += strlen(ParsePtr) + 1;
	uint16_t length = ParsePtr - start;
	uint16_t i;
	for (i = 0; i < length; i++)
		Word[i] = start[i];
	Word[i] = '\0';
	return true;
}
