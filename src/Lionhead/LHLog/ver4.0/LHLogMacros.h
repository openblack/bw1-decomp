#ifndef BW1_DECOMP_LH_LOG_MACROS_INCLUDED_H
#define BW1_DECOMP_LH_LOG_MACROS_INCLUDED_H

#ifdef _GOLD

#define LH_LOG_ERROR(line, code, text)
#define LH_LOG_WIN32_ERROR(line)
#define LH_LOG_ERROR_CODE(line, code)
#define LH_LOG_ERROR_CODE1(line, code, arg)

#define LH_ASSERT(line, expr, text)
#define LH_ASSERT_FORCED(line, expr, text)
#define LH_ASSERT_FAIL(line, text)
#define LH_ASSERT_CORRECTIVE(line, expr, text, action)                                                                 \
	if (!(unsigned long)(expr))                                                                                        \
	{                                                                                                                  \
		action                                                                                                         \
	}

#else

#include <windows.h> /* For DebugBreak */
#include <stddef.h>  /* For NULL */
#include <stdlib.h>  /* For exit */

#include "LHAssert.h"
#include "LHLogger.h"
#include "LHSPrintf.h"

#include "LHLogCode.h"

#ifndef ORIGINAL_LINE
#define ORIGINAL_LINE(line) (line)
#endif

static void LHLogDebugBreak()
{
	DebugBreak();
}

// BW1W120 10002cd0 BW1M119 null
bool32_t PassesFilter(char* filter, bool32_t invert, char* string, ...);

#define LH_LOG_ERROR(line, code, text)                                                                                 \
	{                                                                                                                  \
		LHLogger::SetErrorStateS(code, LH_LOG_LEVEL_ERROR);                                                            \
		if (LHLogger::CreateLogTextS(NULL, LHLogLibraryName, __FILE__, ORIGINAL_LINE(line), text))                     \
		{                                                                                                              \
			LHLogger::RawLogS(NULL);                                                                                   \
		}                                                                                                              \
	}

#define LH_LOG_WIN32_ERROR(line)                                                                                       \
	{                                                                                                                  \
		if (LHLogger::LogWin32ErrorS(LHLogLibraryName, __FILE__, ORIGINAL_LINE(line)))                                 \
		{                                                                                                              \
			LHLogger::RawLogS(NULL);                                                                                   \
		}                                                                                                              \
	}

#define LH_LOG_ERROR_CODE(line, code)                                                                                  \
	{                                                                                                                  \
		if (LHLogger::LogErrorCodeS(LHLogLibraryName, __FILE__, ORIGINAL_LINE(line), LHLogErrorCodes, code))           \
		{                                                                                                              \
			LHLogger::RawLogS(NULL);                                                                                   \
		}                                                                                                              \
	}

#define LH_LOG_ERROR_CODE1(line, code, arg)                                                                            \
	{                                                                                                                  \
		if (LHLogger::LogErrorCodeS(LHLogLibraryName, __FILE__, ORIGINAL_LINE(line), LHLogErrorCodes, code, arg))      \
		{                                                                                                              \
			LHLogger::RawLogS(NULL);                                                                                   \
		}                                                                                                              \
	}

#ifdef TARGET_LHDLL

#define LH_ASSERT_REPORT(line, file, expr, expr_text, text, forced, priority, corrective)                              \
	{                                                                                                                  \
		char* assertText = (text);                                                                                     \
		LHLogger::SetErrorStateS(LH_LOG_CODE_ERROR, LH_LOG_LEVEL_ERROR);                                               \
		if (LHLogger::CreateLogTextS(NULL, LHLogLibraryName, file, line,                                               \
		                             LHSPrintf("***ASSERT FAILED expr:" expr_text " text:%s\n", assertText)))          \
		{                                                                                                              \
			LHLogger::RawLogS(NULL);                                                                                   \
		}                                                                                                              \
		switch (LHAssertStatement(LHLogLibraryName, (unsigned long)(expr), assertText, file, line, expr_text, forced)) \
		{                                                                                                              \
		case LH_ASSERT_RETURN_DEBUG:                                                                                   \
			LHLogDebugBreak();                                                                                         \
			break;                                                                                                     \
		case LH_ASSERT_RETURN_CONTINUE:                                                                                \
		case LH_ASSERT_RETURN_IGNORE:                                                                                  \
			corrective;                                                                                                \
			break;                                                                                                     \
		default:                                                                                                       \
			if (LHAssertAfterExitCallback)                                                                             \
			{                                                                                                          \
				LHAssertAfterExitCallback();                                                                           \
			}                                                                                                          \
			exit(0);                                                                                                   \
		}                                                                                                              \
	}

#else

#define LH_ASSERT_REPORT(line, file, expr, expr_text, text, forced, priority, corrective)                              \
	{                                                                                                                  \
		char* assertText = (text);                                                                                     \
		LHLogger::SetErrorStateS(LH_LOG_CODE_ERROR, LH_LOG_LEVEL_ERROR);                                               \
		if (LHLogger::CreateLogTextS(NULL, LHLogLibraryName, file, line,                                               \
		                             LHSPrintf("***ASSERT FAILED expr:" expr_text " text:%s\n", assertText)))          \
		{                                                                                                              \
			LHLogger::RawLogS(NULL);                                                                                   \
		}                                                                                                              \
		switch (LHAssertStatement(LHLogLibraryName, (unsigned long)(expr), assertText, file, line, expr_text, forced,  \
		                          priority))                                                                           \
		{                                                                                                              \
		case LH_ASSERT_RETURN_DEBUG:                                                                                   \
			LHLogDebugBreak();                                                                                         \
			break;                                                                                                     \
		case LH_ASSERT_RETURN_CONTINUE:                                                                                \
		case LH_ASSERT_RETURN_IGNORE:                                                                                  \
			if (*#corrective != ';')                                                                                   \
			{                                                                                                          \
				LHLogger::LogS(LHLogLibraryName, file, line,                                                           \
				               "**********CORRECTIVE ASSERT APPLIED - REMOVE IF POSSIBLE:(%s)**********\n",            \
				               #corrective);                                                                           \
			}                                                                                                          \
			corrective;                                                                                                \
			break;                                                                                                     \
		default:                                                                                                       \
			if (LHAssertAfterExitCallback)                                                                             \
			{                                                                                                          \
				LHAssertAfterExitCallback();                                                                           \
			}                                                                                                          \
			exit(0);                                                                                                   \
		}                                                                                                              \
	}

#endif

#define LH_ASSERT(line, expr, text)                                                                                    \
	if (!(expr))                                                                                                       \
	LH_ASSERT_REPORT(ORIGINAL_LINE(line), __FILE__, expr, #expr, text, false, LH_ASSERT_PRIORITY_MEDIUM, ;)

#define LH_ASSERT_FORCED(line, expr, text)                                                                             \
	if (!(expr))                                                                                                       \
	LH_ASSERT_REPORT(ORIGINAL_LINE(line), __FILE__, expr, #expr, text, true, LH_ASSERT_PRIORITY_HIGH, ;)

#define LH_ASSERT_CORRECTIVE(line, expr, text, action)                                                                 \
	if (!(expr))                                                                                                       \
	LH_ASSERT_REPORT(ORIGINAL_LINE(line), __FILE__, expr, #expr, text, false, LH_ASSERT_PRIORITY_MEDIUM, action)

#define LH_ASSERT_FAIL(line, text) LH_ASSERT(line, !(1), text)

#endif

#endif /* BW1_DECOMP_LH_LOG_MACROS_INCLUDED_H */
