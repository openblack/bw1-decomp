#ifndef BW1_DECOMP_GS_FUNCTIONS_INCLUDED_H
#define BW1_DECOMP_GS_FUNCTIONS_INCLUDED_H

#include <re_common.h> /* For bool32_t */
#include <wchar.h>     /* For wchar_t */

#define GS_TRIPLET_LENGTH        3
#define GS_QUARTET_LENGTH        4
#define GS_SEXTET_UPPER_LAST     25
#define GS_SEXTET_LOWER_FIRST    26
#define GS_SEXTET_LOWER_LAST     51
#define GS_SEXTET_DIGIT_FIRST    52
#define GS_SEXTET_DIGIT_LAST     61
#define GS_SEXTET_BRACKET_OPEN   62
#define GS_SEXTET_BRACKET_CLOSE  63
#define GS_ENCODED_PREFIX_LENGTH 3
#define GS_UNICODE_LENGTH        0x200
#define GS_UNICODE_BYTES         (GS_UNICODE_LENGTH * sizeof(wchar_t))

class GSFunctions
{
public:
	// Static methods

	// BW1W120 00599170 BW1M119 012fff30
	static char* EncodeUnicode(wchar_t* text);
	// BW1W120 005990f0 BW1M119 01300010
	static wchar_t* DecodeUnicode(const char* text);
	// BW1W120 005990c0 BW1M119 013000d0
	static bool32_t NeedsEncoding(wchar_t* text);
	// BW1W120 005990a0 BW1M119 01300140
	static bool32_t IsEncodedString(const char* text);
	// BW1W120 00598fe0 BW1M119 013001b0
	static void Encode(const char* in, char* out, int length);
	// BW1W120 00598f00 BW1M119 013003c0
	static void Decode(char* in, char* out, int* out_length);
};

#define ENCODE_NAME(name) (GSFunctions::NeedsEncoding(name) ? GSFunctions::EncodeUnicode(name) : WCHAR2CHAR(name))
#define DECODE_NAME(name) (GSFunctions::IsEncodedString(name) ? GSFunctions::DecodeUnicode(name) : CHAR2WCHAR(name))

#endif /* BW1_DECOMP_GS_FUNCTIONS_INCLUDED_H */
