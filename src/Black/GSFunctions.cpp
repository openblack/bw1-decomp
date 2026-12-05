#include "GSFunctions.h"

// BW1W120 00598e20 BW1M119 inlined
void QuartToTrip(const char* in, char* out, int count);
// BW1W120 00598e70 BW1M119 inlined
void TripToQuart(const char* in, char* out, int count);

void QuartToTrip(const char* in, char* out, int count)
{
	out[0] = (in[0] << 2) | (in[1] >> 4);
	if (count > 1)
	{
		out[1] = (in[1] << 4) | (in[2] >> 2);
	}
	if (count > 2)
	{
		out[2] = (in[2] << 6) | in[3];
	}
}

void TripToQuart(const char* in, char* out, int count)
{
	unsigned char block[GS_TRIPLET_LENGTH];
	int           i;
	for (i = 0; i < count; i++)
	{
		block[i] = in[i];
	}
	while (i < GS_TRIPLET_LENGTH)
	{
		block[i] = 0;
		i++;
	}
	out[0] = block[0] >> 2;
	out[1] = ((block[0] & 3) << 4) | (block[1] >> 4);
	out[2] = ((block[1] & 0xf) << 2) | (block[2] >> 6);
	out[3] = block[2] & 0x3f;
}

void GSFunctions::Decode(char* in, char* out, int* out_length)
{
	int   decoded = -1;
	int   length = strlen(in);
	char* start = in;
	for (; *in != '\0'; in++)
	{
		if (*in == '_')
		{
			*in = '\0';
			if (decoded == -1)
			{
				decoded = (in - start) / GS_QUARTET_LENGTH * GS_TRIPLET_LENGTH + (in - start - 1) % GS_QUARTET_LENGTH;
			}
		}
		else if (*in >= '0' && *in <= '9')
		{
			*in += GS_SEXTET_DIGIT_FIRST - '0';
		}
		else if (*in >= 'a' && *in <= 'z')
		{
			*in -= 'a' - GS_SEXTET_LOWER_FIRST;
		}
		else if (*in >= 'A' && *in <= 'Z')
		{
			*in -= 'A';
		}
		else if (*in == '[')
		{
			*in = GS_SEXTET_BRACKET_OPEN;
		}
		else if (*in == ']')
		{
			*in = GS_SEXTET_BRACKET_CLOSE;
		}
	}
	if (decoded == -1)
	{
		decoded = (in - start) / GS_QUARTET_LENGTH * GS_TRIPLET_LENGTH;
	}
	in = start;
	while (length - (in - start) > 0)
	{
		QuartToTrip(in, out, length - (in - start));
		in += GS_QUARTET_LENGTH;
		out += GS_TRIPLET_LENGTH;
	}
	if (out_length != NULL)
	{
		*out_length = decoded;
	}
}

void GSFunctions::Encode(const char* in, char* out, int length)
{
	char* start = out;
	for (int i = 0; i < length; i += GS_TRIPLET_LENGTH)
	{
		TripToQuart(in, out, length >= GS_TRIPLET_LENGTH ? GS_TRIPLET_LENGTH : length);
		out += GS_QUARTET_LENGTH;
		in += GS_TRIPLET_LENGTH;
	}
	char* padding = out;
	if (length % GS_TRIPLET_LENGTH == 1)
	{
		padding = out - 2;
	}
	else if (length % GS_TRIPLET_LENGTH == 2)
	{
		padding = out - 1;
	}
	*out = '\0';
	while (out > start)
	{
		out--;
		if (out >= padding)
		{
			*out = '_';
		}
		else if (*out <= GS_SEXTET_UPPER_LAST)
		{
			*out += 'A';
		}
		else if (*out <= GS_SEXTET_LOWER_LAST)
		{
			*out += 'a' - GS_SEXTET_LOWER_FIRST;
		}
		else if (*out <= GS_SEXTET_DIGIT_LAST)
		{
			*out -= GS_SEXTET_DIGIT_FIRST - '0';
		}
		else if (*out == GS_SEXTET_BRACKET_OPEN)
		{
			*out = '[';
		}
		else if (*out == GS_SEXTET_BRACKET_CLOSE)
		{
			*out = ']';
		}
	}
}

bool32_t GSFunctions::IsEncodedString(const char* text)
{
	return text[0] == '[' && text[1] == '^' && text[2] == ']';
}

bool32_t GSFunctions::NeedsEncoding(wchar_t* text)
{
	for (; *text != L'\0'; text++)
	{
		if (((char*)text)[1] != '\0')
		{
			return true;
		}
	}
	return false;
}

wchar_t* GSFunctions::DecodeUnicode(const char* text)
{
	static int     current;
	static wchar_t decoded[2][GS_UNICODE_LENGTH];
	int            length;
	char           buffer[0x55a];
	current ^= 1;
	strncpy(buffer, text, sizeof(buffer) - 1);
	Decode(buffer + GS_ENCODED_PREFIX_LENGTH, (char*)decoded[current], &length);
	decoded[current][length / 2] = L'\0';
	return decoded[current];
}

char* GSFunctions::EncodeUnicode(wchar_t* text)
{
	static int  current;
	static char encoded[2][0x559];
	current ^= 1;
	if (wcslen(text) * sizeof(wchar_t) > GS_UNICODE_BYTES)
	{
		text[GS_UNICODE_LENGTH] = L'\0';
	}
	strcpy(encoded[current], "[^]");
	Encode((char*)text, encoded[current] + GS_ENCODED_PREFIX_LENGTH, wcslen(text) * sizeof(wchar_t));
	return encoded[current];
}
