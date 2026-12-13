#include "ValueSpinner.h"

#include <stdlib.h>
#include <wchar.h>

#include "LH3DText.h"

ValueSpinner* ValueSpinner::first;

void ValueSpinner::Init(const LHPoint& position, wchar_t* message, const LH3DColor& colour)
{
	point = position;
	TimeRemaining = VALUE_SPINNER_LIFETIME;
	Font = GatheringText::gamefont[GAME_FONT_DEFAULT];
	color = colour;
	wcscpy(text, message);
}

void ValueSpinner::Init(const LHPoint& position, int value, TEXTTYPE_ENUM type)
{
	wchar_t prefix;
	switch (type)
	{
	case TEXTTYPE_BELIEF:
		color = value >= 0 ? VALUE_SPINNER_BELIEF_GAIN : VALUE_SPINNER_BELIEF_LOSS;
		prefix = L'B';
		break;
	case TEXTTYPE_ALIGNMENT:
		color = value >= 0 ? LH3D_COLOR_WHITE : LH3D_COLOR_BLACK;
		prefix = L'A';
		break;
	}
	text[0] = prefix;
	text[1] = L' ';
	text[2] = 0;
	_itow(value, text + 2, VALUE_SPINNER_DECIMAL_BASE);
	Init(position, text, color);
}

void ValueSpinner::Init(const LHPoint& position, float value, TEXTTYPE_ENUM type)
{
	wchar_t prefix;
	switch (type)
	{
	case TEXTTYPE_BELIEF:
		color = value >= 0 ? VALUE_SPINNER_BELIEF_GAIN : VALUE_SPINNER_BELIEF_LOSS;
		prefix = L'B';
		break;
	case TEXTTYPE_ALIGNMENT:
		color = value >= 0 ? LH3D_COLOR_WHITE : LH3D_COLOR_BLACK;
		prefix = L'A';
		break;
	}
	text[0] = prefix;
	text[1] = L' ';
	text[2] = 0;
	_itow((int)value, text + 2, VALUE_SPINNER_DECIMAL_BASE);
	Init(position, text, color);
}
