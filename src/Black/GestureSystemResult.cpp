#include "GestureSystemResult.h"

#include <math.h>    /* For fabs */
#include <windows.h> /* For max */

#include <Lionhead/LH3DLib/development/LHColor.h>   /* For struct LHColor */
#include <Lionhead/LH3DLib/development/LHRegion.h>  /* For struct LHRegion */
#include <Lionhead/LH3DLib/development/LHRegionF.h> /* For struct LHRegionF */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>         /* For LHSys::TheSystem */

#include "Game.h"
#include "Global.h"
#include "GestureSystem.h"
#include "GestureSystemData.h"
#include "GestureSystemDataList.h"

#include "GestureConstants.h"
#include "PSysModifiers.h" /* For the rule base classes */
#include "PSysRules.h"     /* For UR_GesturingRecognised::TransformedRegion */

static char* GestureNames[] = {
	"None",
	"Spiral",
	"Inverse Spiral",
	"S Shape",
	"Circle",
	"Scribble",
	"Three",
	"Vertical",
	"Star",
	"Fork Right",
	"Fork Up",
	"Fork Left",
	"Fork Down",
	"Heart",
	"R Shape",
	"Square spiral",
	"Cyrillic L",
	"E Shape",
	"Reverse S",
	"Infinity",
	"W Shape",
	"House",
	"Inverse Square spiral",
	"Square Wave",
};

#ifndef VERSION_BW1W100
void GestureSystem::fn_0057A9C0(LHRegion* rect, long start, long end)
{
	LHRegionF region;
	CalculateTransformedRegion(&region, start, end);
	float width = region.end.x - region.start.x + 1.0f;
	float height = region.end.y - region.start.y + 1.0f;
	float size = max(width, height);
	float offsetX = (size - width) * 0.5f;
	float offsetY = (size - height) * 0.5f;
	LHSys::GetDraw().Box(*rect, LHColor(0xff, 0xf4, 0xff));
	LHRegion transformedRegion;
	transformedRegion.start.x = (long)UR_GesturingRecognised::TransformedRegion.start.x;
	transformedRegion.start.y = (long)UR_GesturingRecognised::TransformedRegion.start.y;
	transformedRegion.end.x = (long)UR_GesturingRecognised::TransformedRegion.end.x;
	transformedRegion.end.y = (long)UR_GesturingRecognised::TransformedRegion.end.y;
	LHSys::GetDraw().Box(transformedRegion, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
	float lastY = (float)start;
	float lastX = lastY;
	for (long i = (long)lastY; i < PointCount && i <= end; i++)
	{
		LHPoint* position = &GetSampleAt(i)->Position;
		if (fabs(position->x) > GESTURE_POSITION_EPSILON || fabs(position->y) > GESTURE_POSITION_EPSILON ||
		    fabs(position->z) > GESTURE_POSITION_EPSILON)
		{
			float x = position->x - region.start.X();
			if (x < 0.0f)
			{
				x = 0.0f;
			}
			else if (x > size)
			{
				x = size;
			}
			float screenX = (x + offsetX) * rect->Width() / size + rect->X1();
			float y = position->z - region.start.Y();
			if (y < 0.0f)
			{
				y = 0.0f;
			}
			else if (y > size)
			{
				y = size;
			}
			float screenY = (y + offsetY) * rect->Height() / size + rect->Y1();
			float dx = lastX - screenX;
			float dy = lastY - screenY;
			if (i != start && (fabsf(dx) > 2.0f || fabsf(dy) > 2.0f))
			{
				LHSys::GetDraw().Line((long)lastX, (long)lastY, (long)screenX, (long)screenY, LHColor(0x9b, 0x9b, 0x9b),
				                      LH_DRAW_STYLE_SOLID, LHSys::GetScreen().backAddress,
				                      LHSys::GetScreen().backPixelPitch);
				LHSys::TheSystem.draw.Box16((long)lastX - 1, (long)lastY - 1, (long)lastX + 1, (long)lastY + 1,
				                            LHColor(0x00, 0x00, 0x00), LH_DRAW_STYLE_SOLID);
				LHSys::GetDraw().Pixel((long)lastX, (long)lastY, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
			}
			if (i == end)
			{
				LHSys::TheSystem.draw.Box16((long)screenX - 1, (long)screenY - 1, (long)screenX + 1, (long)screenY + 1,
				                            LHColor(0x00, 0x00, 0x00), LH_DRAW_STYLE_SOLID);
				LHSys::GetDraw().Pixel((long)screenX, (long)screenY, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
			}
			if (fabsf(dx) > 2.0f || fabsf(dy) > 2.0f)
			{
				lastX = screenX;
				lastY = screenY;
			}
		}
		else
		{
			start++;
		}
	}
}

void GestureSystem::fn_0057B0E0(LHRegion* rect, GestureSystemData* data)
{
	LHSys::GetDraw().Box(*rect, LHColor(0xff, 0xf4, 0xff));
	if (data == NULL)
	{
		return;
	}
	float lastX;
	float lastY;
	for (int i = 0; i < data->SampleCount; i++)
	{
		GestureSampleBase* sample = &data->Samples[i];
		float              x = rect->Width() * sample->Position.x + rect->X1();
		float              y = rect->Height() * sample->Position.z + rect->Y1();
		if (i != 0)
		{
			LHSys::GetDraw().Line((long)lastX, (long)lastY, (long)x, (long)y, LHColor(0x9b, 0x9b, 0x9b),
			                      LH_DRAW_STYLE_SOLID, LHSys::GetScreen().backAddress,
			                      LHSys::GetScreen().backPixelPitch);
			LHSys::GetDraw().Box((long)lastX - 1, (long)lastY - 1, (long)lastX + 1, (long)lastY + 1,
			                     LHColor(0x00, 0x00, 0x00), LH_DRAW_STYLE_SOLID);
			LHSys::GetDraw().Pixel((long)lastX, (long)lastY, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
		}
		if (i >= data->SampleCount - 1)
		{
			LHSys::GetDraw().Box((long)x - 1, (long)y - 1, (long)x + 1, (long)y + 1, LHColor(0x00, 0x00, 0x00),
			                     LH_DRAW_STYLE_SOLID);
			LHSys::GetDraw().Pixel((long)x, (long)y, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
		}
		lastX = x;
		lastY = y;
	}
}

void GestureSystem::fn_0057B460(LHRegion* rect)
{
	GestureSystemData* data = NULL;
	if (GGame::g_game->gesture_system_result->Gesture != 0)
	{
		uint8_t gesture = GGame::g_game->gesture_system_result->Gesture;
		data = GGame::g_game->gesture_system_data_list->GetGestureFromResult(gesture);
	}
	fn_0057B0E0(rect, data);
}

void GestureSystem::fn_0057B4B0(LHRegion* rect)
{
	float screenWidth = LHSys::GetScreen().width - 1 + 1.0f;
	float screenHeight = LHSys::GetScreen().height - 1 + 1.0f;
	LHSys::GetDraw().Box(*rect, LHColor(0xff, 0xf4, 0xff));
	LHRegion transformedRegion;
	transformedRegion.start.x = (long)UR_GesturingRecognised::TransformedRegion.start.x;
	transformedRegion.start.y = (long)UR_GesturingRecognised::TransformedRegion.start.y;
	transformedRegion.end.x = (long)UR_GesturingRecognised::TransformedRegion.end.x;
	transformedRegion.end.y = (long)UR_GesturingRecognised::TransformedRegion.end.y;
	LHSys::GetDraw().Box(transformedRegion, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
	float lastX = 0.0f;
	float lastY = 0.0f;
	long  first = 0;
	for (long i = 0; i < PointCount; i++)
	{
		LHPoint* position = &GetSampleAt(i)->Position;
		if (fabs(position->x) > GESTURE_POSITION_EPSILON || fabs(position->y) > GESTURE_POSITION_EPSILON ||
		    fabs(position->z) > GESTURE_POSITION_EPSILON)
		{
			float screenX = rect->Width() * position->x / screenWidth + rect->X1();
			float screenY = rect->Height() * position->z / screenHeight + rect->Y1();
			float dx = lastX - screenX;
			float dy = lastY - screenY;
			if (i != first && (fabsf(dx) > 2.0f || fabsf(dy) > 2.0f))
			{
				LHSys::GetDraw().Line((long)lastX, (long)lastY, (long)screenX, (long)screenY, LHColor(0x9b, 0x9b, 0x9b),
				                      LH_DRAW_STYLE_SOLID, LHSys::GetScreen().backAddress,
				                      LHSys::GetScreen().backPixelPitch);
				LHSys::TheSystem.draw.Box16((long)lastX - 1, (long)lastY - 1, (long)lastX + 1, (long)lastY + 1,
				                            LHColor(0x00, 0x00, 0x00), LH_DRAW_STYLE_SOLID);
				LHSys::GetDraw().Pixel((long)lastX, (long)lastY, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
			}
			if (i == PointCount - 1)
			{
				LHSys::TheSystem.draw.Box16((long)screenX - 1, (long)screenY - 1, (long)screenX + 1, (long)screenY + 1,
				                            LHColor(0x00, 0x00, 0x00), LH_DRAW_STYLE_SOLID);
				LHSys::GetDraw().Pixel((long)screenX, (long)screenY, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
			}
			if (fabsf(dx) > 2.0f || fabsf(dy) > 2.0f)
			{
				lastX = screenX;
				lastY = screenY;
			}
		}
		else
		{
			first++;
		}
	}
}

void fn_0057B980()
{
	GestureSystemData   data;
	GestureSystemResult result;
	data.CalculateContent(GGame::g_game->gesture_system);
	for (int i = 0; i < GGame::g_game->gesture_system_data_list->Count; i++)
	{
		if (GGame::g_game->gesture_system_data_list->MatchGestureAt(i, &data, &result))
		{
			GGlobal::Global.debug.SetMessage(GESTURE_DEBUG_CATEGORY, "Match: %s", GestureNames[result.Gesture]);
		}
	}
}
#endif
