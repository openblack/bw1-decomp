#include "PowerSpin.h"

#include <math.h>    /* For cos, fabs, sin */
#include <stdint.h>  /* For uint32_t */
#include <wchar.h>   /* For wcscpy, wcslen */
#include <windows.h> /* For max, min */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For LH3D_COLOR_OPAQUE */
#include <Lionhead/LH3DLib/development/LH3DMath.h>  /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DTech.h>  /* For class LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DText.h>  /* For struct GatheringText */
#include <Lionhead/LH3DLib/development/LHMatrixHelpers.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

// BW1W120 00d4de6c BW1M119 null
static uint32_t UnusedStatic[2] = {0};

PowerSpinRunner* PowerSpinRunner::First = NULL;

PowerSpinRunner* PowerSpinRunner::Create(wchar_t* text, const LHPoint& position, const LH3DColor& colour, bool held)
{
	PowerSpinRunner* runner = NEW(20) PowerSpinRunner();
	runner->Init(text, position);
	runner->Colour = colour;
	runner->Held = held;
	return held ? runner : NULL;
}

void PowerSpinRunner::Init(wchar_t* text, const LHPoint& position)
{
	Target = position;
	PowerSpin::Init(text, position, LHPoint(0.0f, -1.0f, 0.0f), 0.0f, 0.0f, 0);
	Time = 0.0f;
}

PowerSpinRunner::PowerSpinRunner()
{
	Next = First;
	First = this;
}

PowerSpinRunner::~PowerSpinRunner()
{
	if (First == this)
	{
		First = Next;
		return;
	}
	for (PowerSpinRunner* runner = First; runner != NULL && runner->Next != NULL; runner = runner->Next)
	{
		if (runner->Next == this)
		{
			runner->Next = Next;
			return;
		}
	}
}

PowerSpinRunner* PowerSpinRunner::Update(LHMatrix matrix, float time)
{
	Time += time;
	if (Held)
	{
		LHPoint position = matrix.GetPos();
		LHPoint direction = matrix.GetVectorZ();
		position -= direction * 0.5f;
		if (Time < 1.0f)
		{
			LHPoint cameraPosition = *LH3DTech::GetCameraPosition();
			LHPoint cameraDirection = *LH3DTech::GetCameraTarget();
			cameraDirection = cameraDirection - cameraPosition;
			cameraDirection.Normalize();
			position += (cameraPosition - position) * (1.0f - Time * Time);
			direction += (cameraDirection - direction) * (1.0f - Time * Time);
		}
		Spacing = 1.0f - Time * 0.5f;
		if (Spacing < 0.0f)
		{
			Spacing = 0.0f;
		}
		TextAxisX = 0;
		TextAxisY = 2;
		PowerSpin::Update(position, direction, sin(Time * 0.1f) * 0.5f + 1.3f, Time, LH3D_COLOR_OPAQUE, time * 20.0f);
	}
	else
	{
		TextAxisX = 0;
		TextAxisY = 1;
		Spacing = 0.8f;
		int alpha = LH3D_COLOR_OPAQUE;
		if (Time > 3.0f)
		{
			alpha = LH3D_COLOR_OPAQUE - (Time - 3.0f) * 256.0f;
			if (alpha < 0)
			{
				alpha = 0;
			}
		}
		PowerSpin::Update(Target + LHPoint(0.0f, Time * Time * Time, 0.0f), LHPoint(0.0f, -1.0f, 0.0f),
		                  (sin(Time * 0.1f) * 0.5f + 1.3f) * Time, Time * Time * 1.4f, alpha, time * 20.0f);
		if (Time > 4.8f)
		{
			delete this;
			return NULL;
		}
	}
	return this;
}

void PowerSpin::Init(wchar_t* text, const LHPoint& position, const LHPoint& direction, float radius, float angle,
                     int alpha)
{
	wcscpy(Text, text);
	Length = wcslen(Text);
	NextPos = 1;
	NumPos = 1;
	PosTime = 0.0f;
	TextAxisX = 0;
	TextAxisY = 2;
	Spacing = 0.2f;
	Colour = LH3DColor(LH3D_COLOR_WHITE);
	Pos[0].Set(Position = position, direction, radius, angle, alpha);
}

PowerSpin* PowerSpin::Update(const LHPoint& position, const LHPoint& direction, float radius, float angle, int alpha,
                             float time)
{
	PosTime += time;
	while (PosTime >= 1.0f)
	{
		PosTime -= 1.0f;
		Pos[NextPos].Set(Position = position, direction, radius, angle, alpha);
		NextPos = (NextPos + 1) & (POWER_SPIN_POS_COUNT - 1);
		if (NumPos < POWER_SPIN_POS_COUNT)
		{
			NumPos++;
		}
	}
	return this;
}

void PowerSpin::Draw()
{
	float angleStep = TWO_PI / Length;
	for (int i = 0; i < Length; i++)
	{
		if (Text[i] != L' ')
		{
			float posIndex = (NextPos - 2) + PosTime - i * Spacing;
			if (posIndex > NextPos - NumPos)
			{
				while (posIndex < 0.0f)
				{
					posIndex += POWER_SPIN_POS_COUNT;
				}
				int          index = posIndex;
				float        fraction = posIndex - index;
				PowerSpinPos pos;
				pos.SetBlend(Pos[index], Pos[(index + 1) & (POWER_SPIN_POS_COUNT - 1)], fraction);
				pos.Angle -= i * angleStep;
				LHPoint side(1.0f, 0.0f, 0.0f);
				pos.Direction.Normalize();
				if (fabs(pos.Direction.y) < 0.01f && fabs(pos.Direction.z) < 0.01f)
				{
					side = LHPoint(0.0f, 0.0f, 1.0f);
				}
				LHPoint up = side ^ pos.Direction;
				up.Normalize();
				if (TextAxisY == 2)
				{
					side = pos.Direction ^ up;
				}
				else
				{
					side = up ^ pos.Direction;
				}
				LHPoint outward = side * sin(pos.Angle) + up * cos(pos.Angle);
				LHPoint along = side * cos(pos.Angle) - up * sin(pos.Angle);
				pos.Position -= outward * pos.Radius;
				static GatheringText* font = NULL;
				if (font == NULL)
				{
					font = GatheringText::GetGameFont(GAME_FONT_DEFAULT);
				}
				int   x;
				int   y;
				float depth;
				if (LH3DTech::ProjectPoint(&pos.Position, &x, &y, &depth))
				{
					LHMatrix matrix;
					LHMATRIX_SET_VECTORS(matrix, along, pos.Direction, outward, pos.Position);
					Colour.a = pos.Alpha > 0 ? min(pos.Alpha, LH3D_COLOR_OPAQUE) : 0;
					font->DrawTextRawOriented(matrix, TextAxisX, TextAxisY, &Text[i], 1, 0.0f, 0.0f, 0.0f,
					                          pos.Radius * 0.6f, 1.0f, &Colour, true, NULL);
				}
			}
		}
	}
}
