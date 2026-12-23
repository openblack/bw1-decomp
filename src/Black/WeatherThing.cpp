#include "WeatherThing.h"

#include <limits.h> /* For SCHAR_MAX */

#include "Climate.h"
#include "Game.h"
#include "GameOSFile.h"
#include "Landscape.h"
#include "LHInetWeather.h"
#include "Rand.h"
#include "Weather.h"

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

WeatherThing::WeatherThing(const MapCoords& coords, float inner_radius, float outer_radius, float time,
                           const GWeatherInfo* info)
{
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, pos);
	GGame::g_game->GameLists.WeatherThings.AddToFirst(this);
	Storm = GWeather::CreateWeather(pos, inner_radius, outer_radius, time, info);
	if (Storm != NULL)
	{
		Info = Storm->Info;
	}
}

void WeatherThing::KillStorm()
{
	if (Storm != NULL)
	{
		LH3DStorm::KillStorm(Storm);
		Storm = NULL;
	}
}

void WeatherThing::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.WeatherThings.Remove(this);
	KillStorm();
	GameThingWithPos::ToBeDeleted(delete_now);
}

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

WeatherThing* WeatherThing::Create(const MapCoords& coords, const GWeatherInfo* info, float inner_radius,
                                   float outer_radius, float time)
{
	return NEW(71) WeatherThing(coords, inner_radius, outer_radius, time, info);
}

bool32_t WeatherThing::Process()
{
	if (Storm != NULL)
	{
		if (LH3DStorm::ValidateStormPointer(Storm) == NULL)
		{
			Storm = NULL;
		}
		else
		{
			if (AffectedByWind)
			{
				GClimate::MoveStormByWind(Storm, WEATHER_THING_WIND_TIME);
			}
			GLandscape::ConvertLandscapePointToMapCoord(Storm->Info.Pos, Pos);
			Storm->ControlledByScript = IsControlledByScript();
			Info = Storm->Info;
			return true;
		}
	}
	if (!IsInScript())
	{
		ToBeDeleted(false);
	}
	return false;
}

void WeatherThing::SetPos(const MapCoords& coords)
{
	if (Storm != NULL)
	{
		GLandscape::ConvertMapCoordToLandscapePoint(coords, Storm->Info.Pos);
	}
	Pos = coords;
}

void WeatherThing::SetSize(float inner_radius, float outer_radius)
{
	Info.InnerRadius = inner_radius;
	Info.OuterRadius = outer_radius;
	UpdateStats();
}

#ifndef VERSION_BW1W100
SCRIPT_OBJECT_TYPE WeatherThing::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_WEATHER_THING;
}
#endif

void WeatherThing::UpdateStats()
{
	if (Storm != NULL)
	{
		Storm->Info = Info;
	}
	else
	{
		Storm = GWeather::CreateWeather(Info);
	}
	Storm->ForkTimer = Storm->Info.ForkLightningMin +
	                   (GAME_FLOAT_RAND(153, Storm->Info.ForkLightningMax - Storm->Info.ForkLightningMin));
	Storm->SheetTimer = Storm->Info.SheetLightningMin +
	                    (GAME_FLOAT_RAND(154, Storm->Info.SheetLightningMax - Storm->Info.SheetLightningMin));
}

void WeatherThing::SetProperties(float temperature, float rainfall, float snowfall, float overcast, float fall_speed)
{
	Info.Weather.Temperature = (int8_t)temperature;
	Info.Weather.Rain = (int8_t)(rainfall * CLIMATE_PERCENT);
	Info.Weather.Snow = (int8_t)(snowfall * CLIMATE_PERCENT);
	Info.Weather.Cloud = (int8_t)(overcast * CLIMATE_PERCENT);
	Info.FallSpeed = fall_speed;
	UpdateStats();
}

void WeatherThing::SetTimes(float time, float fade)
{
	Info.Time = time;
	Info.Fade = fade;
	UpdateStats();
}

void WeatherThing::SetMovement(const LHPoint& velocity)
{
	int windX = (int)(velocity.x * WEATHER_THING_WIND_SCALE);
	int windZ = (int)(velocity.z * WEATHER_THING_WIND_SCALE);
	CLAMP(windX, -SCHAR_MAX, SCHAR_MAX);
	CLAMP(windZ, -SCHAR_MAX, SCHAR_MAX);
	Info.Weather.WindX = windX;
	Info.Weather.WindZ = windZ;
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

bool32_t WeatherThing::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(Info);
		bool32_t hasStorm = false;
		if (Storm != NULL)
		{
			hasStorm = true;
		}
		file.WriteIt(hasStorm);
		if (Storm != NULL)
		{
			file.WriteIt(Storm->Info.Pos);
			file.WriteIt(Storm->Info);
			file.WriteIt(Storm->Lifetime);
			file.WriteIt(Storm->Speed);
			file.WriteIt(Storm->Destination);
		}
		file.WriteIt(AffectedByWind);
		return true;
	}
	return false;
}

bool32_t WeatherThing::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(Info);
		bool32_t hasStorm = false;
		file.ReadIt(hasStorm);
		if (hasStorm)
		{
			GWeather* storm = NEW(280) GWeather();
			file.ReadIt(storm->Info.Pos);
			file.ReadIt(storm->Info);
			file.ReadIt(storm->Lifetime);
			file.ReadIt(storm->Speed);
			file.ReadIt(storm->Destination);
			Storm = storm;
		}
		file.ReadIt(AffectedByWind);
		return true;
	}
	return false;
}
