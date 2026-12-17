#include "GameTimeConstants.h"
#include "Climate.h"
#include "ClimateRainInfo.h"
#include "GameInfo.h"
#include "Rand.h"

#include <string.h> /* For memset */

#include <Lionhead/LH3DLib/development/LH3DSky.h> /* For LH3DSky::OldSkoolTime2Time */

namespace
{
const uint8_t RAIN_FLAG_RAINING = 1;
}

GClimateRainInfo GClimateRainInfo::Info;

RainInfo::RainInfo()
{
	memset(this, 0, sizeof(RainInfo));
}

void RainInfo::Init(float time_raining, float rain)
{
	TurnsRaining = (long)(time_raining * 100.0f);
	Rain = time_raining;
}

void RainInfo::Reset()
{
	TurnsSinceRain = 0;
	Rain = 0.0f;
}

void RainInfo::Process(float time_raining, float rain)
{
	if ((Raining & RAIN_FLAG_RAINING) == RAIN_FLAG_RAINING)
	{
		TurnsRaining++;
		return;
	}
	TurnsSinceRain++;
	TurnsRaining--;
	if (TurnsRaining < 0)
	{
		TurnsRaining = 0;
	}
	float month_adjustment = GClimateRainInfo::Info.RainMonthAdjustment[(int)GGameInfo::Info.GetMonth() - 1];
	float hour_adjustment =
		GClimateRainInfo::Info
			.RainHourAdjustment[(int)LH3DSky::OldSkoolTime2Time((float)(int)GGameInfo::Info.GetVisualTime())];
	Rain = (GClimateRainInfo::Info.RainGain + 1.0f) * Rain +
	       ((GAME_FLOAT_RAND(61, (float)(time_raining * 0.02))) + GAME_FLOAT_RAND(61, (float)(rain * 0.02))) +
	       hour_adjustment + month_adjustment;
	if (Rain > 1.0)
	{
		Rain = 1.0f;
	}
}
