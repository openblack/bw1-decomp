#include "ValueSpinner.h"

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
