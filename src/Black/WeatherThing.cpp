#include "GameTimeConstants.h"
#include "WeatherThing.h"
#include "Game.h"
#include "LHInetWeather.h"

void WeatherThing::ProcessWeatherThings()
{
	bool32_t anyActive = false;
	for (WeatherThing* thing = GGame::g_game->GameLists.WeatherThings.Get(); thing != NULL;)
	{
		WeatherThing* next = thing->next.Get();
		if (thing->IsAvailable())
		{
			anyActive |= thing->Process();
		}
		thing = next;
	}
	if (anyActive != LHInetWeather::Weather.IsPaused())
	{
		LHInetWeather::Weather.SetCommand(anyActive ? LH_INETWEATHER_COMMAND_PAUSE : LH_INETWEATHER_COMMAND_RESUME);
	}
}

void WeatherThing::SetSize(float inner_radius, float outer_radius)
{
	Info.InnerRadius = inner_radius;
	Info.OuterRadius = outer_radius;
	UpdateStats();
}

SCRIPT_OBJECT_TYPE WeatherThing::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_WEATHER_THING;
}

void WeatherThing::SetTimes(float time, float fade)
{
	Info.Time = time;
	Info.Fade = fade;
	UpdateStats();
}

void WeatherThing::SetClouds(float shade, int clouds, float height)
{
	Info.Shade = shade;
	Info.Clouds = clouds;
	Info.Height = height;
	UpdateStats();
}

void WeatherThing::SetLightning(float sheet_min, float sheet_max, float fork_min, float fork_max)
{
	Info.SheetLightningMin = sheet_min;
	Info.SheetLightningMax = sheet_max;
	Info.ForkLightningMin = fork_min;
	Info.ForkLightningMax = fork_max;
	UpdateStats();
}

void WeatherThing::SetMoveTo(const LHPoint& point)
{
	if (Storm != NULL)
	{
		Storm->Destination = point;
	}
}

void WeatherThing::SetSpeedInMetres(float speed_in_metres, bool32_t scale_speed)
{
	if (Storm != NULL)
	{
		Storm->Speed = speed_in_metres;
	}
}

float WeatherThing::GetSpeed()
{
	return Storm != NULL ? Storm->Speed : 0.0f;
}
