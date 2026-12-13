#include "GameInfo.h"

static const float DefaultTurnsPerYear = GAME_INFO_DEFAULT_TURNS_PER_YEAR;
static const float DefaultTimeScale = GAME_INFO_DEFAULT_TIME_SCALE;

#include "GameTimeConstants.h"

#include <math.h> /* For fmod */

#include <Lionhead/LH3DLib/development/LH3DSky.h> /* For class LH3DSky */

#include "Game.h"           /* For class GGame */
#include "LandAlignement.h" /* For class GLandAlignement */

static uint16_t MonthEndDay[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 30, 30, 31};
static uint16_t SeasonStartDay[SEASON_LAST] = {79, 171, 263, 354};

const float GGameInfo::DefaultVisualTimeCycle[3] = {1700.0f, 0.083f, 0.07f};

GGameInfo GGameInfo::Info;

float GGameInfo::GetVisualTime()
{
	return GLandAlignement::VisualTime;
}

void GGameInfo::SetVisualTime(float time, float duration)
{
	GLandAlignement::SetTime(time, duration);
}

void GGameInfo::ForceVisualTime(float time)
{
	GLandAlignement::ForceTime(time);
}

bool32_t GGameInfo::IsVisualNight()
{
	return LH3DSky::Time2SkyType(Info.GetVisualTime()) > 1.2;
}

void GGameInfo::SetVisualTimeScale(float scale)
{
	VisualTimeScale = scale;
}

void GGameInfo::SetVisualTimeCycle(float duration, float percentage_night, float percentage_dusk)
{
	VisualTimeCycleDuration = duration;
	VisualTimeCyclePercentageNight = percentage_night;
	VisualTimeCyclePercentageDusk = percentage_dusk;
	int nightTicks = (int)(duration * 10.0f / 24.0f);
	int dayTicks = (int)(duration * 10.0f / 24.0f);
	GLandAlignement::DaySpeed = dayTicks ? 10.0f / dayTicks : 0;
	GLandAlignement::NightSpeed = nightTicks ? 10.0f / nightTicks : 0;
	float nightEnd = percentage_night * LH3D_SKY_HOURS_PER_HALF_DAY;
	float duskEnd = nightEnd + percentage_dusk * LH3D_SKY_HOURS_PER_HALF_DAY;
	float blend = (duskEnd - nightEnd) * 0.25f;
	if (blend > nightEnd)
		blend = nightEnd;
	LH3DSky::SetDayNightTimes(nightEnd - blend, nightEnd + blend, duskEnd - blend, duskEnd + blend);
}

void GGameInfo::Reset()
{
	ForceVisualTime(LH3DSky::OldSkoolTime2Time(LH3D_SKY_HOURS_PER_HALF_DAY));
	SetVisualTimeScale(1.0f);
	SetVisualTimeCycle(DefaultVisualTimeCycle[0], DefaultVisualTimeCycle[1], DefaultVisualTimeCycle[2]);
}

GGameInfo::GGameInfo()
{
	TurnsPerYear = (uint32_t)DefaultTurnsPerYear;
	TimeScale = (uint32_t)DefaultTimeScale;
	for (int i = 1; i < 12; i++)
	{
		MonthEndDay[i] += MonthEndDay[i - 1];
	}
	SetStartDate(GAME_INFO_DEFAULT_START_YEAR, GAME_INFO_DEFAULT_START_MONTH, GAME_INFO_DEFAULT_START_DAY);
	SetStartTime(GAME_INFO_DEFAULT_START_HOUR, GAME_INFO_DEFAULT_START_MINUTE, GAME_INFO_DEFAULT_START_SECOND);
	MillisecondsPerGameTurn = GAME_MILLISECONDS_PER_TURN;
}

void GGameInfo::SetStartDate(long year, long month, long day)
{
	StartYear = year;
	StartMonth = month;
	StartDay = day;
	CalcStartTurn();
}

void GGameInfo::SetStartTime(long hour, long minute, long second)
{
	StartHour = hour;
	StartMinute = minute;
	StartSecond = second;
	CalcStartTurn();
}

void GGameInfo::CalcStartTurn()
{
	TurnsPerDay = TurnsPerYear / NumDaysInYear;
	SecondsPerTurn = SecondsInDay / TurnsPerDay;
	StartTurn = StartYear * SecondsPerYear / SecondsPerTurn;
	if (StartMonth > 1)
	{
		StartTurn += MonthEndDay[StartMonth - 2] * SecondsInDay / SecondsPerTurn;
	}
	StartTurn += StartDay * SecondsInDay / SecondsPerTurn;
	StartTurn += StartHour * (SecondsInDay / 24.0f) / SecondsPerTurn;
	StartTurn += StartMinute * (SecondsInDay / 1440.0f) / SecondsPerTurn;
	StartTurn += StartSecond * (SecondsInDay / 86400.0f) / SecondsPerTurn;
}

double GGameInfo::GetSecondsFromStart()
{
	return (GGame::g_game->data.GameTurn + StartTurn) * SecondsPerTurn;
}

float GGameInfo::GetDaysFromStart()
{
	return GetSecondsFromStart() / SecondsInDay;
}

float GGameInfo::GetYear()
{
	return GetDaysFromStart() / NumDaysInYear;
}

float GGameInfo::GetMonth()
{
	float days = (float)fmod(GetDaysFromStart(), NumDaysInYear);
	int   month;
	for (month = 0; month < 12; month++)
	{
		if (MonthEndDay[month] > days)
		{
			break;
		}
	}
	if (month < 12)
	{
		return month + 1;
	}
	return 12;
}

float GGameInfo::GetDay()
{
	float    days = (float)fmod(GetDaysFromStart(), NumDaysInYear);
	uint32_t month;
	for (month = 0; month < 12; month++)
	{
		if (days < MonthEndDay[month])
		{
			break;
		}
	}
	if (month != 0)
	{
		days -= MonthEndDay[month - 1];
	}
	return days;
}

double GGameInfo::GetSecond()
{
	double seconds = fmod(GetSecondsFromStart(), 60.0);
	return seconds;
}

double GGameInfo::GetMinute()
{
	return fmod(GetSecondsFromStart(), 3600.0) / 60.0;
}

double GGameInfo::GetHour()
{
	return fmod(GetSecondsFromStart(), 86400.0f) / 3600.0;
}

uint32_t GGameInfo::GetSeason()
{
	float days = (float)fmod(GetDaysFromStart(), NumDaysInYear);
	int   season;
	for (season = 0; season <= SEASON_WINTER; season++)
	{
		if (SeasonStartDay[season] > days)
		{
			break;
		}
	}
	season = season ? season - 1 : SEASON_WINTER;
	return season;
}

float GGameInfo::GetIndexBeforeDusk(float duration, float offset)
{
	float time = LH3D_SKY_HOURS_PER_DAY - GetVisualTime();
	float start = LH3DSky::DAY_FULL_TIME + offset;
	if (time < start)
	{
		return 1.0f;
	}
	if (LH3DSky::DAY_FULL_TIME + duration + offset > time)
	{
		return 1.0f - (time - start) / duration;
	}
	return 0.0f;
}

void GGameInfo::Process()
{
	NewYear = false;
	if (CurrentYear != (int)GetYear())
	{
		if (CurrentYear < (int)GetYear())
		{
			NewYear = true;
		}
		CurrentYear = (int)GetYear();
	}
}

void GGameInfo::Debug() {}

void GGameInfo::SetVisualTimeCycleFromMapEditor(float duration, float percentage_night, float percentage_dusk)
{
	if (percentage_night >= 1.0f)
	{
		percentage_night = 1.0f;
	}
	if (percentage_dusk >= 1.0f - percentage_night)
	{
		percentage_dusk = 1.0f - percentage_night;
	}
	SetVisualTimeCycle(duration, percentage_night, percentage_dusk);
}
