#include "ValueSpinner.h"

#include <stdlib.h>
#include <wchar.h>

#include "LH3DTech.h"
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

void ValueSpinner::Draw()
{
	int   x, y;
	float depth;
	if (LH3DTech::ProjectPoint(&point, &x, &y, &depth) == LH3D_PROJECT_ON_SCREEN)
	{
		float width = Font->GetStringWidth(text, wcslen(text), VALUE_SPINNER_TEXT_SIZE);
		int   alpha = (int)(TimeRemaining * LH3D_COLOR_OPAQUE);
		if (alpha > LH3D_COLOR_OPAQUE)
			alpha = LH3D_COLOR_OPAQUE;
		else if (alpha <= 0)
			return;
		color.a = alpha;
		LH3DColor shadow(0, 0, 0, alpha);
		Font->DrawTextRaw(text, wcslen(text), x - width - 1.0f, y + 1.0f, depth + VALUE_SPINNER_SHADOW_DEPTH,
		                  VALUE_SPINNER_TEXT_SIZE, &shadow, true, NULL, 0.0f, VALUE_SPINNER_CLIP_BOTTOM);
		Font->DrawTextRaw(text, wcslen(text), x - width, (float)y, depth, VALUE_SPINNER_TEXT_SIZE, &color, true, NULL,
		                  0.0f, VALUE_SPINNER_CLIP_BOTTOM);
	}
}

ValueSpinner* ValueSpinner::Update(float time)
{
	UpdatePosition(time);
	TimeRemaining -= time;
	if (TimeRemaining < 0.0f)
	{
		delete this;
		return NULL;
	}
	return this;
}
