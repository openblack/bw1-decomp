#include "GestureSystemResult.h"

#include <math.h>    /* For fabs */
#include <windows.h> /* For max */

#include <chlasm/Enum.h> /* For enum GESTURE_TYPE */

#include <Lionhead/LH3DLib/development/LHColor.h>   /* For struct LHColor */
#include <Lionhead/LH3DLib/development/LHRegion.h>  /* For struct LHRegion */
#include <Lionhead/LH3DLib/development/LHRegionF.h> /* For struct LHRegionF */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>         /* For LHSys */

#include "Game.h"
#include "Global.h"
#include "GestureSystem.h"
#include "GestureSystemData.h"
#include "GestureSystemDataList.h"

#include "GestureConstants.h"
#include "PSysModifiers.h" /* For the rule base classes */
#include "PSysRules.h"     /* For UR_GesturingRecognised::TransformedRegion */

// BW1W120 00bef308 BW1M119 null
static char* GestureNames[GESTURE_TYPE_LAST] = {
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

// BW1W120 00d064f0 BW1M119 null
static uint32_t UnusedStatic = 0;

#ifndef VERSION_BW1W100
void GestureSystem::DrawSamples(LHRegion* rect, long start, long end)
{
	LHDraw&   draw = LHSystem::GetDraw();
	LHRegionF region;
	CalculateTransformedRegion(&region, start, end);
	float width = region.end.X() - region.start.X() + 1.0f;
	float height = region.end.Y() - region.start.Y() + 1.0f;
	float size = max(width, height);
	float offsetX = (size - width) * 0.5f;
	float offsetY = (size - height) * 0.5f;
	draw.Box(*rect, LHColor(0xff, 0xf4, 0xff));
	LHRegion transformedRegion;
	transformedRegion.start.x = (long)UR_GesturingRecognised::TransformedRegion.start.x;
	transformedRegion.start.y = (long)UR_GesturingRecognised::TransformedRegion.start.y;
	transformedRegion.end.x = (long)UR_GesturingRecognised::TransformedRegion.end.x;
	transformedRegion.end.y = (long)UR_GesturingRecognised::TransformedRegion.end.y;
	draw.Box(transformedRegion, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
	float lastY = (float)start;
	float lastX = lastY;
	for (long i = (long)lastY; i < GetPointCount() && i <= end; i++)
	{
		LHPoint* position = &GetSampleAt(i)->Position;
		bool32_t valid = fabs(position->x) > GESTURE_POSITION_EPSILON || fabs(position->y) > GESTURE_POSITION_EPSILON ||
		                 fabs(position->z) > GESTURE_POSITION_EPSILON;
		if (valid)
		{
			float x = position->x - region.start.X();
			CLAMP(x, 0.0f, size);
			float screenX = (x + offsetX) * rect->Width() / size + rect->X1();
			float y = position->z - region.start.Y();
			CLAMP(y, 0.0f, size);
			float screenY = (y + offsetY) * rect->Height() / size + rect->Y1();
			float dx = lastX - screenX;
			float dy = lastY - screenY;
			if (i != start && (fabsf(dx) > GESTURE_DRAW_MIN_DISTANCE || fabsf(dy) > GESTURE_DRAW_MIN_DISTANCE))
			{
				int      backPixelPitch = LHSystem::GetScreen().backPixelPitch;
				uint32_t backAddress = LHSystem::GetScreen().backAddress;
				draw.Line((long)lastX, (long)lastY, (long)screenX, (long)screenY, LHColor(0x9b, 0x9b, 0x9b),
				          LH_DRAW_STYLE_SOLID, backAddress, backPixelPitch);
				draw.Box16((long)lastX - 1, (long)lastY - 1, (long)lastX + 1, (long)lastY + 1,
				           LHColor(0x00, 0x00, 0x00), LH_DRAW_STYLE_SOLID);
				LHSystem::GetDraw().Pixel((long)lastX, (long)lastY, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
			}
			if (i == end)
			{
				draw.Box16((long)screenX - 1, (long)screenY - 1, (long)screenX + 1, (long)screenY + 1,
				           LHColor(0x00, 0x00, 0x00), LH_DRAW_STYLE_SOLID);
				LHSystem::GetDraw().Pixel((long)screenX, (long)screenY, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
			}
			if (fabsf(dx) > GESTURE_DRAW_MIN_DISTANCE || fabsf(dy) > GESTURE_DRAW_MIN_DISTANCE)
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

void GestureSystem::DrawGestureData(LHRegion* rect, GestureSystemData* data)
{
	LHSystem::GetDraw().Box(*rect, LHColor(0xff, 0xf4, 0xff));
	if (data == NULL)
	{
		return;
	}
	float lastX;
	float lastY;
	for (int i = 0; i < data->GetSampleCount(); i++)
	{
		GestureSampleBase* sample = &data->Samples[i];
		float              x = rect->Width() * sample->Position.x + rect->X1();
		float              y = rect->Height() * sample->Position.z + rect->Y1();
		if (i != 0)
		{
			int      backPixelPitch = LHSystem::GetScreen().backPixelPitch;
			uint32_t backAddress = LHSystem::GetScreen().backAddress;
			LHSystem::GetDraw().Line((long)lastX, (long)lastY, (long)x, (long)y, LHColor(0x9b, 0x9b, 0x9b),
			                         LH_DRAW_STYLE_SOLID, backAddress, backPixelPitch);
			LHSystem::GetDraw().Box((long)lastX - 1, (long)lastY - 1, (long)lastX + 1, (long)lastY + 1,
			                        LHColor(0x00, 0x00, 0x00), LH_DRAW_STYLE_SOLID);
			LHSystem::GetDraw().Pixel((long)lastX, (long)lastY, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
		}
		if (i >= data->GetSampleCount() - 1)
		{
			LHSystem::GetDraw().Box((long)x - 1, (long)y - 1, (long)x + 1, (long)y + 1, LHColor(0x00, 0x00, 0x00),
			                        LH_DRAW_STYLE_SOLID);
			LHSystem::GetDraw().Pixel((long)x, (long)y, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
		}
		lastX = x;
		lastY = y;
	}
}

void GestureSystem::DrawResult(LHRegion* rect)
{
	GestureSystemData* data = NULL;
	if (GGame::g_game->gesture_system_result->GetResult() != GESTURE_TYPE_NONE)
	{
		uint8_t gesture = GGame::g_game->gesture_system_result->GetResult();
		data = GGame::g_game->gesture_system_data_list->GetGestureFromResult(gesture);
	}
	DrawGestureData(rect, data);
}

void GestureSystem::DrawScreenSamples(LHRegion* rect)
{
	LHRegionF region;
	region.start.Set(0.0f, 0.0f);
	region.end.Set(LHSystem::GetScreen().Width() - 1, LHSystem::GetScreen().Height() - 1);
	float screenWidth = region.end.X() - region.start.X() + 1.0f;
	float screenHeight = region.end.Y() - region.start.Y() + 1.0f;
	LHSystem::GetDraw().Box(*rect, LHColor(0xff, 0xf4, 0xff));
	LHRegion transformedRegion;
	transformedRegion.start.x = (long)UR_GesturingRecognised::TransformedRegion.start.x;
	transformedRegion.start.y = (long)UR_GesturingRecognised::TransformedRegion.start.y;
	transformedRegion.end.x = (long)UR_GesturingRecognised::TransformedRegion.end.x;
	transformedRegion.end.y = (long)UR_GesturingRecognised::TransformedRegion.end.y;
	LHSystem::GetDraw().Box(transformedRegion, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
	float lastY = 0.0f;
	float lastX = lastY;
	long  first = 0;
	for (long i = 0; i < GetPointCount(); i++)
	{
		LHPoint* position = &GetSampleAt(i)->Position;
		bool32_t valid = fabs(position->x) > GESTURE_POSITION_EPSILON || fabs(position->y) > GESTURE_POSITION_EPSILON ||
		                 fabs(position->z) > GESTURE_POSITION_EPSILON;
		if (valid)
		{
			float screenX = rect->Width() * position->x / screenWidth + rect->X1();
			float screenY = rect->Height() * position->z / screenHeight + rect->Y1();
			float dx = lastX - screenX;
			float dy = lastY - screenY;
			if (i != first && (fabsf(dx) > GESTURE_DRAW_MIN_DISTANCE || fabsf(dy) > GESTURE_DRAW_MIN_DISTANCE))
			{
				int      backPixelPitch = LHSystem::GetScreen().backPixelPitch;
				uint32_t backAddress = LHSystem::GetScreen().backAddress;
				LHSystem::GetDraw().Line((long)lastX, (long)lastY, (long)screenX, (long)screenY,
				                         LHColor(0x9b, 0x9b, 0x9b), LH_DRAW_STYLE_SOLID, backAddress, backPixelPitch);
				LHSystem::GetDraw().Box16((long)lastX - 1, (long)lastY - 1, (long)lastX + 1, (long)lastY + 1,
				                          LHColor(0x00, 0x00, 0x00), LH_DRAW_STYLE_SOLID);
				LHSystem::GetDraw().Pixel((long)lastX, (long)lastY, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
			}
			if (i == GetPointCount() - 1)
			{
				LHSystem::GetDraw().Box16((long)screenX - 1, (long)screenY - 1, (long)screenX + 1, (long)screenY + 1,
				                          LHColor(0x00, 0x00, 0x00), LH_DRAW_STYLE_SOLID);
				LHSystem::GetDraw().Pixel((long)screenX, (long)screenY, LHColor(0xff, 0xf4, 0xff), LH_DRAW_STYLE_SOLID);
			}
			if (fabsf(dx) > GESTURE_DRAW_MIN_DISTANCE || fabsf(dy) > GESTURE_DRAW_MIN_DISTANCE)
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

void ShowMatchingGestures()
{
	GestureSystemData   data;
	GestureSystemResult result;
	data.CalculateContent(GGame::g_game->gesture_system);
	for (int i = 0; i < GGame::g_game->gesture_system_data_list->Count; i++)
	{
		if (GGame::g_game->gesture_system_data_list->MatchGestureAt(i, &data, &result))
		{
			GGlobal::Global.debug.SetMessage(GESTURE_DEBUG_CATEGORY, "Match: %s", GestureNames[result.GetResult()]);
		}
	}
}
#endif
