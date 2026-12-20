#include "GameTimeConstants.h"
#include "Climate.h"
#include "GameInfo.h"

#include <stdlib.h> /* For abs */
#include <string.h> /* For memset */

#include <Lionhead/LH3DLib/development/LH3DSky.h> /* For LH3DSky::OldSkoolTime2Time */

static float TempMonthAdjustment[12] = {
	0.1f, 0.0f, 0.3f, 0.4f, 0.5f, 0.6f, 0.8f, 1.0f, 0.7f, 0.4f, 0.3f, 0.2f,
};

static float TempHourAdjustment[24] = {
	0.5f, 0.4f, 0.3f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f,
	1.0f, 1.1f, 1.2f, 1.3f, 1.5f, 1.2f, 1.1f, 1.0f, 0.9f, 0.8f, 0.7f, 0.6f,
};

TempInfo::TempInfo()
{
	memset(this, 0, sizeof(TempInfo));
}

void TempInfo::Init(float min_temp, float max_temp)
{
	float scale = TempHourAdjustment[(int)LH3DSky::OldSkoolTime2Time((float)(int)GGameInfo::Info.GetVisualTime())];
	scale *= TempMonthAdjustment[(int)GGameInfo::Info.GetMonth() - 1];
	GoalTemp = ActualTemp = (max_temp - min_temp) * scale + min_temp;
}

void TempInfo::Process(float min_temp, float max_temp)
{
	float scale = TempHourAdjustment[(int)LH3DSky::OldSkoolTime2Time((float)(int)GGameInfo::Info.GetVisualTime())];
	scale *= TempMonthAdjustment[(int)GGameInfo::Info.GetMonth() - 1];
	GoalTemp = (max_temp - min_temp) * scale + min_temp;
	if (GetGoalTemp() > GetActualTemp())
	{
		ActualTemp += abs((int)GoalTemp) * 0.1;
	}
	else
	{
		ActualTemp -= abs((int)GoalTemp) * 0.1;
	}
}
