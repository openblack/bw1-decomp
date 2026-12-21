#include "Weather.h"
#include "Landscape.h"
#include "Climate.h"
#include "ClimateInfo.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameTimeConstants.h"
#include "GameOSFile.h"
#include "Global.h"
#include "Interface.h"
#include "Rand.h"
#include "Setup.h"
#include "Utils.h"
#include "WeatherInfo.h"
#include <Lionhead/LH3DLib/development/LH3DAtmos.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DStorm.h>
#include <math.h>
#include <minmax.h>

const double StormShadeScale = 1.0 / 15.0;
const double StormShadeTemperature = 30.0;

bool GWeather::StormCreationActive = true;
bool GWeather::ClimateActive = true;
long GClimate::NextId = 1;

GWeatherInfo GWeatherInfo::Infos[WEATHER_INFO_LAST];

GBaseInfo* GWeatherInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = WEATHER_INFO_LAST;
	return Infos;
}

GWeather::GWeather(StormInfo& info) : LH3DStorm(info)
{
	ControlledByScript = false;
}

GWeather* GWeather::CreateWeather(LHPoint pos, float inner_radius, float outer_radius, float time,
                                  const GWeatherInfo* info)
{
	StormInfo stormInfo(pos, inner_radius, outer_radius);
	stormInfo.Weather.Cloud = info->Cloud;
	stormInfo.Weather.Temperature = info->Temperature;
	stormInfo.Weather.Rain = info->Rain;
	stormInfo.Weather.Snow = info->Snow;
	stormInfo.Weather.WindX = info->WindX;
	stormInfo.Weather.WindZ = info->WindZ;
	stormInfo.Height = WEATHER_HEIGHT;
	stormInfo.Time = time;
	return CreateWeather(stormInfo);
}

GWeather* GWeather::CreateWeather(StormInfo& info)
{
	GWeather* weather = NEW(63) GWeather(info);
	if (weather == NULL)
	{
		return NULL;
	}
	return weather;
}

GClimateInfo GClimateInfo::Infos[CLIMATE_INFO_LAST];

GBaseInfo* GClimateInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = CLIMATE_INFO_LAST;
	return Infos;
}

long     GClimate::LastDay = 0;
uint32_t GClimate::LastSeason = 0;
uint32_t GClimate::Season = 0;

GClimate::GClimate(long id) : Pos(0.0f, 0.0f)
{
	if (GGame::g_game->climate != NULL)
	{
		GGame::g_game->climate->ToBeDeleted(0);
		GGame::g_game->climate = NULL;
	}
	Info = GClimateInfo::GetInfo();
	Rain.Init(Info->TimeRaining[GGameInfo::Info.GetSeason()], Info->RainAmount[GGameInfo::Info.GetSeason()]);
	Temp.Init(Info->MinTemp[GGameInfo::Info.GetSeason()], Info->MaxTemp[GGameInfo::Info.GetSeason()]);
	Wind.Init();
	InnerRadius = 5120.0f;
	OuterRadius = 5120.0f;
	Pos.SetMapX(0x100);
	Pos.SetMapZ(0x100);
	Pos.SetAltitude(0.0f);
	Id = 0;
	Flags |= CLIMATE_FLAG_DISABLED;
	MaxStorms = 10;
	GGame::g_game->climate = this;
	StormForkLightningMax = 60.0f;
	StormForkLightningMin = 5.0f;
	StormSheetLightningMax = 60.0f;
	StormSheetLightningMin = 5.0f;
	field_0x70 = 1.0f;
	StormHeight = 500;
	StormFallSpeed = Info->StormInterval[Season] * CLIMATE_STORM_FALL_SPEED_SCALE + CLIMATE_STORM_MIN_FALL_SPEED;
}

GClimate::GClimate(const MapCoords& coords, const GClimateInfo* info, float inner_radius, float outer_radius,
                   float rotation, long id)
	: Pos(0.0f, 0.0f)
{
	Pos = coords;
	InnerRadius = inner_radius;
	OuterRadius = outer_radius;
	Info = info;
	if (inner_radius > outer_radius)
	{
		InnerRadius = outer_radius;
		OuterRadius = inner_radius;
	}
	Rain.Init(Info->TimeRaining[GGameInfo::Info.GetSeason()], Info->RainAmount[GGameInfo::Info.GetSeason()]);
	Temp.Init(Info->MinTemp[GGameInfo::Info.GetSeason()], Info->MaxTemp[GGameInfo::Info.GetSeason()]);
	Wind.Init();
	Wind.Angle = rotation;
	MaxStorms = (uint32_t)(outer_radius / CLIMATE_STORM_SPACING + 1.0f);
	Flags &= ~CLIMATE_FLAG_DISABLED;
	if (id == NextId)
	{
		Id = NextId++;
	}
	else
	{
		if (NextId < id)
		{
			NextId = id + 1;
		}
		Id = id;
	}
	field_0x70 = 1.0f;
	StormForkLightningMax = 60.0f;
	StormForkLightningMin = 5.0f;
	StormSheetLightningMax = 60.0f;
	StormSheetLightningMin = 5.0f;
	StormHeight = 500;
	StormFallSpeed = Info->StormInterval[Season] * CLIMATE_STORM_FALL_SPEED_SCALE + CLIMATE_STORM_MIN_FALL_SPEED;
	StormShade = 0;
}

GClimate* GClimate::Create(const MapCoords& coords, const GClimateInfo* info, float inner_radius, float outer_radius,
                           float rotation, long id)
{
	GClimate* climate;
	if (id == 0)
	{
		climate = NEW(212) GClimate(id);
		GGame::g_game->GameLists.climates.Add(climate);
	}
	else
	{
		climate = NEW(216) GClimate(coords, info, inner_radius, outer_radius, rotation, id);
		GGame::g_game->GameLists.climates.Add(climate);
	}
	return climate;
}

GClimate::~GClimate() {}

void GClimate::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.climates.Remove(this);
	Storms.DeleteAll();
	GameThing::ToBeDeleted(delete_now);
}

WeatherInfo GClimate::GetWeather(const LHPoint& point, bool recalc)
{
	return ComputeWeather(point, recalc);
}

bool GClimate::IsRaining(const LHPoint& point)
{
	if (GGame::g_game->climate == NULL)
	{
		return false;
	}
	return GetWeather(point, false).Rain > 0;
}

bool GClimate::IsSnowing(const LHPoint& point)
{
	if (GGame::g_game->climate == NULL)
	{
		return false;
	}
	return GetWeather(point, false).Snow > 0;
}

bool GClimate::IsSnowCovered(const LHPoint& point)
{
	if (GGame::g_game->climate == NULL)
	{
		return false;
	}
	return GetWeather(point, false).SnowDepth > 0;
}

float GClimate::GetRain(const LHPoint& point)
{
	if (GGame::g_game->climate == NULL)
	{
		return 0.0f;
	}
	return GetWeather(point, false).Rain;
}

float GClimate::GetSnow(const LHPoint& point)
{
	if (GGame::g_game->climate == NULL)
	{
		return 0.0f;
	}
	return GetWeather(point, false).SnowDepth;
}

float GClimate::GetMaxRainingOrSnowing(const LHPoint& point)
{
	WeatherInfo weather = GetWeather(point, false);
	return max(weather.SnowDepth, weather.Rain);
}

WeatherInfo GClimate::ComputeWeather(const LHPoint& point, bool recalc)
{
	if (GGame::g_game->climate == NULL)
	{
		GGame::g_game->climate = Create(*(MapCoords*)NULL, NULL, 0.0f, 0.0f, 0.0f, 0);
	}
	WeatherInfo base = recalc ? LH3DAtmos::GetWeatherSmooth(point, 1) : LH3DAtmos::GetWeather(point, 1);
	GClimate*   climate = GGame::g_game->climate;
	WeatherInfo adj;
	memset(&adj, 0, sizeof(adj));
	adj.Temperature = climate->Temp.ActualTemp;
	adj.WindX = adj.WindX + (climate->Wind.X);
	adj.WindZ = adj.WindZ + (climate->Wind.Z);
	WeatherInfo local;
	memset(&local, 0, sizeof(local));
	GClimate* other = NULL;
	while ((other = GGame::g_game->GameLists.climates.FindNext(other)) != NULL)
	{
		LHPoint centre;
		GLandscape::ConvertMapCoordToLandscapePoint((const MapCoords&)other->Pos, centre);
		if (point.x < centre.x - other->OuterRadius || point.x > centre.x + other->OuterRadius ||
		    point.z < centre.z - other->OuterRadius || point.z > centre.z + other->OuterRadius)
		{
			continue;
		}
		float dx = point.x - centre.x;
		float dz = point.z - centre.z;
		float distSquared = dx * dx + dz * dz;
		if (distSquared > other->OuterRadius * other->OuterRadius)
		{
			continue;
		}
		float weight =
			distSquared <= other->InnerRadius * other->InnerRadius
				? 1.0f
				: 1.0f - (sqrtf(distSquared) - other->InnerRadius) / (other->OuterRadius - other->InnerRadius);
		local.Temperature = other->Temp.ActualTemp;
		local.WindX = other->Wind.X;
		local.WindZ = other->Wind.Z;
		float clamped = weight > 0.0f ? (weight < 1.0f ? weight : 1.0f) : 0.0f;
		adj.Temperature = local.Temperature * clamped + adj.Temperature;
		adj.WindX = local.WindX * clamped + adj.WindX;
		adj.WindZ = local.WindZ * clamped + adj.WindZ;
	}
	adj.Temperature = WeatherInfo::Clip(adj.Temperature + base.Temperature);
	adj.WindX = WeatherInfo::Clip(adj.WindX + base.WindX);
	adj.WindZ = WeatherInfo::Clip(adj.WindZ + base.WindZ);
	adj.SnowDepth = WeatherInfo::Clip(adj.SnowDepth + base.SnowDepth);
	adj.Snow = WeatherInfo::Clip(adj.Snow + base.Snow);
	adj.Rain = WeatherInfo::Clip(adj.Rain + base.Rain);
	adj.Cloud = WeatherInfo::Clip(adj.Cloud + base.Cloud);
	return adj;
}

float GClimate::GetTemp(const LHPoint* pos)
{
	return ComputeWeather(*pos, false).Temperature;
}

float GClimate::GetWindX(const LHPoint* pos)
{
	return ComputeWeather(*pos, false).WindX;
}

float GClimate::GetWindZ(const LHPoint* pos)
{
	return ComputeWeather(*pos, false).WindZ;
}

void GClimate::MoveStormByWind(LH3DStorm* storm, float time)
{
	WeatherInfo weather = ComputeWeather(storm->Info.Pos, false);
	storm->Info.Pos.x += weather.WindX * time;
	storm->Info.Pos.z += weather.WindZ * time;
}

LHPoint GClimate::GetWindAtPoint(const LHPoint* point, bool recalc)
{
	WeatherInfo weather = GetWeather(*point, recalc);
	return LHPoint(weather.WindX * 0.125f, 0.0f, weather.WindZ * 0.125f);
}

void GClimate::ForceRain()
{
	if (GGame::g_game->climate == NULL)
	{
		GGame::g_game->climate = Create(*(MapCoords*)NULL, NULL, 0.0f, 0.0f, 0.0f, 0);
	}
	GGame::g_game->climate->Rain.Rain = 1.0f;
	GClimate* climate = NULL;
	while ((climate = GGame::g_game->GameLists.climates.FindNext(climate)) != NULL)
	{
		climate->Rain.Rain = 1.0f;
	}
}

void GClimate::ProcessAll()
{
	if (GGame::g_game->climate == NULL)
	{
		GGame::g_game->climate = Create(*(MapCoords*)NULL, NULL, 0.0f, 0.0f, 0.0f, 0);
	}
	if (GGame::g_game->climate == NULL)
	{
		return;
	}
	GGlobal::Global.debug.SetMessage(" ");
	MapCoords& collidePos = GGame::g_game->MyInterface()->GetHandRenderCollidePos();
	MapCoords  handPos;
	handPos.SetWholeX(collidePos.WholeX());
	handPos.SetWholeZ(collidePos.WholeZ());
	handPos.SetAltitude(collidePos.Altitude());
	LHPoint handPoint = handPos.GetLHPoint();
	GGlobal::Global.debug.SetMessage("Temp on hand of: %f", GetTemp(&handPoint));
	GGlobal::Global.debug.SetMessage("WindX on hand of: %f", GetWindX(&handPoint));
	GGlobal::Global.debug.SetMessage("WindZ on hand of: %f", GetWindZ(&handPoint));
	if (GGame::g_game->GameLists.climates.count != 0)
	{
		GClimate* climate = NULL;
		bool      found = false;
		GGlobal::Global.debug.SetMessage("RelativeTime: %f",
		                                 LH3DSky::OldSkoolTime2Time((float)(long)GGameInfo::Info.GetVisualTime()));
		while ((climate = GGame::g_game->GameLists.climates.FindNext(climate)) != NULL)
		{
			LHPoint centre;
			GLandscape::ConvertMapCoordToLandscapePoint((const MapCoords&)climate->Pos, centre);
			if (GUtils::GetDistance(handPoint, centre) <= climate->OuterRadius)
			{
				GGlobal::Global.debug.SetMessage("%s", climate->Info->Name);
				GGlobal::Global.debug.SetMessage("The Desire To Rain is: %f", climate->Rain.Rain);
				LH3DSky::Time2SkyType(GGameInfo::Info.GetVisualTime());
				GGlobal::Global.debug.SetMessage("The temperature is: %f", climate->Temp.GetActualTemp());
				GGlobal::Global.debug.SetMessage("Raining Turns: %d", climate->Rain.TurnsRaining);
				if (climate->Rain.TurnsRaining > 0)
				{
					GGlobal::Global.debug.SetMessage("Overall rain: %f",
					                                 climate->Rain.TurnsRaining * CLIMATE_TO_FRACTION);
				}
				if ((climate->Rain.Raining & RAIN_INFO_FLAG_RAINING) == RAIN_INFO_FLAG_RAINING)
				{
					GGlobal::Global.debug.SetMessage("Look it's Falling (rain or snow)!");
				}
				GGlobal::Global.debug.SetMessage("WindX Speed: %f", climate->Wind.X);
				GGlobal::Global.debug.SetMessage("WindZ Speed: %f", climate->Wind.Z);
				if (IsRaining(handPoint))
				{
					GGlobal::Global.debug.SetMessage("It's Raining on the hand! Wet: %f", GetRain(handPoint));
				}
				if (IsSnowing(handPoint))
				{
					GGlobal::Global.debug.SetMessage("It's Snowing on the hand! Snow: %f", GetSnow(handPoint));
				}
				found = true;
			}
		}
		if (!found)
		{
			GGlobal::Global.debug.SetMessage("%s", GGame::g_game->climate->Info->Name);
			GGlobal::Global.debug.SetMessage("The Desire To Rain is: %f", GGame::g_game->climate->Rain.Rain);
			LH3DSky::Time2SkyType(GGameInfo::Info.GetVisualTime());
			GGlobal::Global.debug.SetMessage("The temperature is: %f", GGame::g_game->climate->Temp.GetActualTemp());
			GGlobal::Global.debug.SetMessage("Raining Turns: %d", GGame::g_game->climate->Rain.TurnsRaining);
			if (GGame::g_game->climate->Rain.TurnsRaining > 0)
			{
				GGlobal::Global.debug.SetMessage("Overall rain: %f",
				                                 GGame::g_game->climate->Rain.TurnsRaining * CLIMATE_TO_FRACTION);
			}
			if ((GGame::g_game->climate->Rain.Raining & RAIN_INFO_FLAG_RAINING) == RAIN_INFO_FLAG_RAINING)
			{
				GGlobal::Global.debug.SetMessage("Look it's Falling (rain or snow)!");
			}
			GGlobal::Global.debug.SetMessage("WindX Speed: %f", GGame::g_game->climate->Wind.X);
			GGlobal::Global.debug.SetMessage("WindZ Speed: %f", GGame::g_game->climate->Wind.Z);
			if (IsRaining(handPoint))
			{
				GGlobal::Global.debug.SetMessage("It's Raining on the hand! Wet: %f", GetRain(handPoint));
			}
			if (IsSnowing(handPoint))
			{
				GGlobal::Global.debug.SetMessage("It's Snowing on the hand! Snow: %f", GetSnow(handPoint));
			}
		}
		DrawCircles(false);
	}
	else
	{
		GGlobal::Global.debug.SetMessage("%s", GGame::g_game->climate->Info->Name);
		GGlobal::Global.debug.SetMessage("The Desire To Rain is: %f", GGame::g_game->climate->Rain.Rain);
		LH3DSky::Time2SkyType(GGameInfo::Info.GetVisualTime());
		GGlobal::Global.debug.SetMessage("The temperature is: %f", GGame::g_game->climate->Temp.GetActualTemp());
		GGlobal::Global.debug.SetMessage("Raining Turns: %d", GGame::g_game->climate->Rain.TurnsRaining);
		if (GGame::g_game->climate->Rain.TurnsRaining > 0)
		{
			GGlobal::Global.debug.SetMessage("Overall rain: %f",
			                                 GGame::g_game->climate->Rain.TurnsRaining * CLIMATE_TO_FRACTION);
		}
		if ((GGame::g_game->climate->Rain.Raining & RAIN_INFO_FLAG_RAINING) == RAIN_INFO_FLAG_RAINING)
		{
			GGlobal::Global.debug.SetMessage("Look it's Falling (rain or snow)!");
		}
		GGlobal::Global.debug.SetMessage("WindX Speed: %f", GGame::g_game->climate->Wind.X);
		GGlobal::Global.debug.SetMessage("WindZ Speed: %f", GGame::g_game->climate->Wind.Z);
		if (IsRaining(handPoint))
		{
			GGlobal::Global.debug.SetMessage("It's Raining on the hand! Wet: %f", GetRain(handPoint));
		}
		if (IsSnowing(handPoint))
		{
			GGlobal::Global.debug.SetMessage("It's Snowing on the hand! Snow: %f", GetSnow(handPoint));
		}
	}
	bool newDay = false;
	if (LastDay != (long)GGameInfo::Info.GetDay())
	{
		newDay = true;
		LastDay = (long)GGameInfo::Info.GetDay();
		if (LastSeason != GGameInfo::Info.GetSeason())
		{
			LastSeason = Season = GGameInfo::Info.GetSeason();
		}
	}
	GClimate* climate = NULL;
	while ((climate = GGame::g_game->GameLists.climates.FindNext(climate)) != NULL)
	{
		climate->Process(newDay);
	}
}

void GClimate::Process(bool update_weather)
{
	if (GGame::g_game->climate == NULL)
	{
		GGame::g_game->climate = Create(*(MapCoords*)NULL, NULL, 0.0f, 0.0f, 0.0f, 0);
	}
	if (GWeather::ClimateActive)
	{
		Temp.Process(Info->MinTemp[Season], Info->MaxTemp[Season]);
	}
	for (LH3DStorm* storm = Storms.FindNext(NULL); storm != NULL; storm = Storms.FindNext(storm))
	{
		if (LH3DStorm::ValidateStormPointer(storm) == NULL)
		{
			Storms.Remove(storm);
			if (Storms.count > 0)
			{
				storm = Storms.GetHead();
			}
			else
			{
				Rain.Raining &= ~RAIN_INFO_FLAG_RAINING;
			}
			continue;
		}
		WeatherInfo weather = LH3DAtmos::GetWeather(storm->Info.Pos, true);
		storm->Info.Pos.x += weather.WindX * CLIMATE_STORM_WIND_DRIFT;
		storm->Info.Pos.z += weather.WindZ * CLIMATE_STORM_WIND_DRIFT;
		if (update_weather)
		{
			if (Flags & CLIMATE_FLAG_DISABLED)
			{
				GClimate* climate = NULL;
				while ((climate = GGame::g_game->GameLists.climates.FindNext(climate)) != NULL)
				{
					if (GUtils::GetDistance(LHPoint((float)(climate->Pos.MapX() * CLIMATE_METRES_PER_CELL), 0.0f,
					                                (float)(climate->Pos.MapZ() * CLIMATE_METRES_PER_CELL)),
					                        storm->Info.Pos) < climate->OuterRadius &&
					    storm->Info.Time - 2.0f * storm->Info.Fade > storm->Lifetime)
					{
						storm->Lifetime = storm->Info.Time - 2.0f * storm->Info.Fade;
						Rain.Rain = 1.0f;
						break;
					}
				}
			}
			else if (GUtils::GetDistance(LHPoint((float)(Pos.MapX() * CLIMATE_METRES_PER_CELL), 0.0f,
			                                     (float)(Pos.MapZ() * CLIMATE_METRES_PER_CELL)),
			                             storm->Info.Pos) > OuterRadius &&
			         storm->Info.Time - 2.0f * storm->Info.Fade > storm->Lifetime)
			{
				storm->Lifetime = storm->Info.Time - 2.0f * storm->Info.Fade;
				Rain.Rain = 1.0f;
			}
			if (Rain.TurnsRaining * CLIMATE_TO_FRACTION > Info->RainAmount[Season] &&
			    storm->Info.Time - 2.0f * storm->Info.Fade > storm->Lifetime)
			{
				storm->Lifetime = storm->Info.Time - 2.0f * storm->Info.Fade;
			}
		}
	}
	if (update_weather && GWeather::ClimateActive)
	{
		Rain.Process(Info->TimeRaining[Season], Info->RainAmount[Season]);
		Wind.Process(Info->CalmWindSpeed[Season], Info->StormInterval[Season], (Rain.Rain));
		if ((Rain.Rain) == 1.0f && GWeather::StormCreationActive)
		{
			CreateStorm();
		}
	}
}

void GClimate::DrawCircles(bool force)
{
	if (!force && !GGlobal::Global.debug.CategoryEnabled[0])
	{
		return;
	}
	GClimate* climate = NULL;
	while ((climate = GGame::g_game->GameLists.climates.FindNext(climate)) != NULL)
	{
		GUtils::Circle::DrawCircleOnMap((const MapCoords&)climate->Pos, climate->OuterRadius, LH3DColor(255, 255, 0),
		                                0.5f, 1);
		GUtils::Circle::DrawCircleOnMap((const MapCoords&)climate->Pos, climate->InnerRadius, LH3DColor(200, 200, 0),
		                                0.5f, 1);
		LHPoint pos;
		GLandscape::ConvertMapCoordToLandscapePoint((const MapCoords&)climate->Pos, pos);
		pos.y = CLIMATE_WIND_ARROW_HEIGHT;
		LHPoint wind(climate->Wind.X, 0.0f, climate->Wind.Z);
		LH3DAtmos::DrawWindArrow(pos, wind);
	}
}

void GClimate::SaveClimate(LHOSFile& file, const MapCoords& origin)
{
	char      text[256];
	char      coordText[200];
	MapCoords coords;
	coords = &origin != NULL ? (const MapCoords&)Pos - origin : (const MapCoords&)Pos;
	long infoType;
	for (long i = 0; i < CLIMATE_INFO_LAST; i++)
	{
		if (&GClimateInfo::Infos[i] == Info)
		{
			infoType = i;
			break;
		}
		infoType = -1;
	}
	sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_WEATHER_CLIMATE), Id, infoType,
	        coords.ConvertToText(coordText), InnerRadius, OuterRadius);
	file.Write(text, strlen(text), NULL);
	sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_WEATHER_CLIMATE_RAIN), Id, Rain.Rain,
	        Rain.TurnsSinceRain, Rain.TurnsRaining, Rain.Raining);
	file.Write(text, strlen(text), NULL);
	sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_WEATHER_CLIMATE_TEMP), Id,
	        Temp.GetActualTemp(), Temp.GetGoalTemp());
	file.Write(text, strlen(text), NULL);
	sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_WEATHER_CLIMATE_WIND), Id, Wind.X, Wind.Z,
	        Wind.Angle);
	file.Write(text, strlen(text), NULL);
	for (LH3DStorm* storm = Storms.FindNext(NULL); storm != NULL; storm = Storms.FindNext(storm))
	{
		char      sizeText[256];
		char      lightningText[256];
		char      weatherText[256];
		char      posText[100];
		char      destinationText[100];
		MapCoords stormPos;
		MapCoords destination;
		stormPos.SetWholeX((long)(storm->Info.Pos.x * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL));
		stormPos.SetWholeZ((long)(storm->Info.Pos.z * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL));
		stormPos.SetAltitude(0.0f);
		destination.SetWholeX((long)(storm->Destination.x * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL));
		destination.SetWholeZ((long)(storm->Destination.z * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL));
		destination.SetAltitude(0.0f);
		sprintf(sizeText, "%.02f,%.02f,%.02f,%.02f,%.02f,%.02f", storm->Info.InnerRadius, storm->Info.OuterRadius,
		        storm->Info.Fade, storm->Info.Time, storm->Info.Intensity, storm->Info.FallSpeed);
		sprintf(lightningText, "%.02f,%.02f,%.02f,%.02f,%.02f,%.02f", storm->Info.Shade, storm->Info.Height,
		        storm->Info.ForkLightningMin, storm->Info.ForkLightningMax, storm->Info.SheetLightningMin,
		        storm->Info.SheetLightningMax);
		sprintf(weatherText, "%d,%d,%d,%d,%d,%d", storm->Info.Weather.Cloud, storm->Info.Weather.Snow,
		        storm->Info.Weather.Temperature, storm->Info.Weather.Rain, storm->Info.Weather.WindX,
		        storm->Info.Weather.WindZ);
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_WEATHER_STORM), Id,
		        stormPos.ConvertToText(posText), storm->Lifetime, storm->Info.Clouds, sizeText, lightningText,
		        weatherText, storm->Speed, destination.ConvertToText(destinationText));
		file.Write(text, strlen(text), NULL);
	}
}

bool32_t GClimate::SaveAllObjectTextFile(LHOSFile& file, const MapCoords& origin)
{
	GClimate* climate = NULL;
	while ((climate = GGame::g_game->GameLists.climates.FindNext(climate)) != NULL)
	{
		climate->SaveClimate(file, origin);
	}
	return true;
}

MapCoords GClimate::FindWhereToCreateStorm()
{
	MapCoords pos;
	uint32_t  tries = 0;
	bool      found;
	do
	{
		if (!(Flags & CLIMATE_FLAG_DISABLED))
		{
			found = true;
			float angle = (GAME_FLOAT_RAND(868, TWO_PI));
			float distance = GAME_FLOAT_RAND(870, 1.0f);
			distance *= distance;
			distance = distance * InnerRadius / CLIMATE_METRES_PER_CELL;
			pos.SetMapX((float)cos(angle) * distance + Pos.MapX());
			pos.SetMapZ((float)sin(angle) * distance + Pos.MapZ());
			pos.SetAltitude(0.0f);
		}
		else
		{
			found = true;
			pos.SetMapX(GAME_RAND(888, 512));
			pos.SetMapZ(GAME_RAND(889, 512));
			pos.SetAltitude(0.0f);
			GClimate* climate = NULL;
			while ((climate = GGame::g_game->GameLists.climates.FindNext(climate)) != NULL)
			{
				LHPoint stormPoint;
				LHPoint climatePoint;
				GLandscape::ConvertMapCoordToLandscapePoint(pos, stormPoint);
				GLandscape::ConvertMapCoordToLandscapePoint((const MapCoords&)climate->Pos, climatePoint);
				GUtils::GetDistance(stormPoint, climatePoint);
				if (GUtils::GetDistance(stormPoint, climatePoint) < OuterRadius)
				{
					found = false;
					break;
				}
			}
		}
		tries++;
	} while (found && tries < 20 && pos.IsWater() == true);
	return pos;
}

void GClimate::CreateStorm()
{
	if (Rain.TurnsRaining * CLIMATE_TO_FRACTION >= Info->RainAmount[Season])
	{
		Rain.Reset();
		return;
	}
	if (Storms.count >= MaxStorms)
	{
		return;
	}
	MapCoords pos = FindWhereToCreateStorm();
	LHPoint   stormPoint;
	LHPoint   climatePoint;
	GLandscape::ConvertMapCoordToLandscapePoint(pos, stormPoint);
	GLandscape::ConvertMapCoordToLandscapePoint((const MapCoords&)Pos, climatePoint);
	uint32_t radius;
	if (!(Flags & CLIMATE_FLAG_DISABLED))
	{
		radius = (uint32_t)GUtils::GetDistance(stormPoint, climatePoint);
	}
	else
	{
		radius = GAME_RAND(969, CLIMATE_STORM_RANDOM_RADIUS);
	}
	if (radius < CLIMATE_STORM_MIN_RADIUS)
	{
		radius = CLIMATE_STORM_MIN_RADIUS;
	}
	else if (radius > CLIMATE_STORM_MAX_RADIUS)
	{
		radius = CLIMATE_STORM_MAX_RADIUS;
	}
	StormInfo info(LHPoint((float)(pos.MapX() * CLIMATE_METRES_PER_CELL), CLIMATE_STORM_HEIGHT,
	                       (float)(pos.MapZ() * CLIMATE_METRES_PER_CELL)),
	               (float)radius, (float)(uint32_t)(radius * CLIMATE_STORM_OUTER_RADIUS_SCALE));
	info.Fade = CLIMATE_STORM_FADE;
	info.Time = (Info->RainAmount[Season] * CLIMATE_STORM_TIME_PER_TURN) * CLIMATE_STORM_TIME_PER_TURN;
	if (Rain.TurnsRaining * CLIMATE_TO_FRACTION <= Info->TimeRaining[Season])
	{
		info.Time = (float)(Info->RainAmount[Season] * (double)CLIMATE_PERCENT - Rain.TurnsRaining) *
		            CLIMATE_STORM_TIME_PER_TURN;
	}
	if (info.Time < CLIMATE_STORM_MIN_TIME)
	{
		info.Time = CLIMATE_STORM_MIN_TIME;
	}
	info.Intensity = 1.0f;
	info.Weather.Temperature = (int8_t)Temp.ActualTemp;
	info.Height = (float)StormHeight;
	info.FallSpeed = StormFallSpeed;
	float temperature = info.Weather.Temperature;
	info.Shade = exp(-((temperature - StormShadeTemperature) * StormShadeScale) *
	                 ((temperature - StormShadeTemperature) * StormShadeScale));
	if (temperature > StormShadeTemperature || StormShade)
	{
		info.Shade = StormShade;
		info.SheetLightningMin = StormSheetLightningMin;
		info.SheetLightningMax = StormSheetLightningMax;
		info.ForkLightningMin = StormForkLightningMin;
		info.ForkLightningMax = StormForkLightningMax;
	}
	info.Weather.Cloud = (int8_t)(info.Shade * (double)CLIMATE_PERCENT);
	if (info.Weather.Temperature < 0)
	{
		info.Weather.Snow = CLIMATE_PERCENT;
		info.Weather.Rain = 0;
	}
	else
	{
		info.Weather.Snow = (int8_t)(exp(-(temperature * CLIMATE_SNOW_TEMPERATURE_SCALE) *
		                                 (temperature * CLIMATE_SNOW_TEMPERATURE_SCALE)) *
		                             (double)CLIMATE_PERCENT);
		info.Weather.Rain = CLIMATE_PERCENT - info.Weather.Snow;
	}
	info.Weather.WindX = (int8_t)Wind.X;
	info.Weather.WindZ = (int8_t)Wind.Z;
	if (info.Time > 0.0f)
	{
		if (info.Time < CLIMATE_STORM_SHORT_TIME)
		{
			info.Time = CLIMATE_STORM_MIN_TIME;
		}
		Storms.Add(LH3DStorm::CreateStorm(info));
		Rain.Raining |= RAIN_INFO_FLAG_RAINING;
	}
	Rain.Reset();
}

GClimate* GClimate::GetClimateWithId(long id)
{
	GClimate* climate = NULL;
	while ((climate = GGame::g_game->GameLists.climates.FindNext(climate)) != NULL)
	{
		if (id == climate->Id)
		{
			return climate;
		}
	}
	return NULL;
}

void GClimate::AttachRainInfo(RainInfo& info, long id)
{
	if (id == 0)
	{
		if (GGame::g_game->climate == NULL)
		{
			GGame::g_game->climate = Create(*(MapCoords*)NULL, NULL, 0.0f, 0.0f, 0.0f, 0);
		}
		GGame::g_game->climate->Rain = info;
	}
	else
	{
		GClimate* climate = GetClimateWithId(id);
		if (climate != NULL)
		{
			climate->Rain = info;
		}
	}
}

void GClimate::AttachTempInfo(TempInfo& info, long id)
{
	if (id == 0)
	{
		GGame::g_game->climate->Temp = info;
	}
	else
	{
		GClimate* climate = GetClimateWithId(id);
		if (climate != NULL)
		{
			climate->Temp = info;
		}
	}
}

void GClimate::AttachWindInfo(WindInfo& info, long id)
{
	if (id == 0)
	{
		GGame::g_game->climate->Wind = info;
	}
	else
	{
		GClimate* climate = GetClimateWithId(id);
		if (climate != NULL)
		{
			climate->Wind = info;
		}
	}
}

bool32_t GClimate::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(Pos);
		file.WriteIt(InnerRadius);
		file.WriteIt(OuterRadius);
		file.WriteIt(Id);
		file.WriteIt(NextId);
		file.WriteInfo(Info);
		file.WriteIt(LastDay);
		file.WriteIt(Season);
		file.WriteIt(LastSeason);
		file.WriteIt(Rain);
		file.WriteIt(Temp);
		file.WriteIt(Wind);
		file.WriteIt(MaxStorms);
		file.WriteIt(Flags);
		uint32_t   count = 0;
		LH3DStorm* storm;
		for (storm = Storms.GetHead(); storm != NULL; storm = Storms.FindNext(storm))
		{
			count++;
		}
		file.WriteIt(count);
		for (storm = Storms.GetHead(); storm != NULL; storm = Storms.FindNext(storm))
		{
			file.WriteIt(storm->Info.Pos);
			file.WriteIt(storm->Info);
			file.WriteIt(storm->Lifetime);
			file.WriteIt(storm->Speed);
			file.WriteIt(storm->Destination);
		}
		file.WriteIt(StormHeight);
		file.WriteIt(StormFallSpeed);
		file.WriteIt(field_0x70);
		file.WriteIt(StormSheetLightningMin);
		file.WriteIt(StormSheetLightningMax);
		file.WriteIt(StormForkLightningMin);
		file.WriteIt(StormForkLightningMax);
		file.WriteIt(StormShade);
		return true;
	}
	return false;
}

bool32_t GClimate::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(Pos);
		file.ReadIt(InnerRadius);
		file.ReadIt(OuterRadius);
		file.ReadIt(Id);
		file.ReadIt(NextId);
		file.ReadInfo((const GBaseInfo**)&Info);
		file.ReadIt(LastDay);
		file.ReadIt(Season);
		file.ReadIt(LastSeason);
		file.ReadIt(Rain);
		file.ReadIt(Temp);
		file.ReadIt(Wind);
		file.ReadIt(MaxStorms);
		file.ReadIt(Flags);
		uint32_t count = 0;
		file.ReadIt(count);
		for (uint32_t i = 0; i < count; i++)
		{
			LHPoint pos;
			file.ReadIt(pos);
			StormInfo info(pos, 0.0f, 0.0f);
			file.ReadIt(info);
			LH3DStorm* storm = LH3DStorm::CreateStorm(info);
			file.ReadIt(storm->Lifetime);
			file.ReadIt(storm->Speed);
			file.ReadIt(storm->Destination);
			Storms.Add(storm);
		}
		file.ReadIt(StormHeight);
		file.ReadIt(StormFallSpeed);
		file.ReadIt(field_0x70);
		file.ReadIt(StormSheetLightningMin);
		file.ReadIt(StormSheetLightningMax);
		file.ReadIt(StormForkLightningMin);
		file.ReadIt(StormForkLightningMax);
		file.ReadIt(StormShade);
		return true;
	}
	return false;
}
