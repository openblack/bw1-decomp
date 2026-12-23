#ifndef BW1_DECOMP_WEATHER_THING_INCLUDED_H
#define BW1_DECOMP_WEATHER_THING_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/ScriptEnums.h>                     /* For enum SCRIPT_OBJECT_TYPE */
#include <Lionhead/LH3DLib/development/LH3DStorm.h> /* For struct LH3DStorm, struct StormInfo */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>       /* For struct LHListNode */

#include "GameThingWithPos.h" /* For struct GameThingWithPos */

// Forward Declares

class Base;
class GWeather;
class GWeatherInfo;
class GameOSFile;
struct LHPoint;
class GameThing;
struct MapCoords;

#define WEATHER_SCRIPT_INNER_RADIUS 100.0f
#define WEATHER_SCRIPT_OUTER_RADIUS 300.0f
#define WEATHER_SCRIPT_TIME         100.0f

#define WEATHER_THING_WIND_TIME  0.01f
#define WEATHER_THING_WIND_SCALE 8.0f

class WeatherThing : public GameThingWithPos
{
public:
	// BW1W120 007741a0 BW1M119 01085420
	static void ProcessWeatherThings();

	StormInfo                Info;
	GWeather*                Storm;
	bool32_t                 AffectedByWind;
	LHListNode<WeatherThing> next;
	uint8_t                  field_0x84[0x4];

	// Override methods

	// BW1W120 00774130 BW1M119 015abd50
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0055df50 BW1M119 015aad40
	virtual char* GetDebugText() { return "WeatherThing:"; }
	// BW1W120 007747e0 BW1M119 015aad80
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 007745c0 BW1M119 015ab0a0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055df40 BW1M119 015aad00
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_WEATHER_THING; }
	// BW1W120 007742e0 BW1M119 015ab980
	virtual void SetPos(const MapCoords& coords);
	// BW1W120 00774580 BW1M119 015ab420
	virtual void SetSpeedInMetres(float speed_in_metres, bool32_t scale_speed);
	// BW1W120 0055df10 BW1M119 015aac40
	virtual bool32_t IsWeather() const { return true; }
	// BW1W120 0055df30 BW1M119 015aacc0
	virtual const char* GetText() { return "Weather Thing"; }
#ifndef VERSION_BW1W100
	// BW1W120 00774360 BW1M119 015ab8e0
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
#endif
	// BW1W120 0055df20 BW1M119 015aac80
	virtual void SetAffectedByWind(bool32_t affected) { AffectedByWind = affected; }

	// BW1W120 inlined BW1M119 inlined
	WeatherThing() {}
	// BW1W120 00774030 BW1M119 015abeb0
	WeatherThing(const MapCoords& coords, float inner_radius, float outer_radius, float time, const GWeatherInfo* info);

	// BW1W120 007741f0 BW1M119 015abb60
	static WeatherThing* Create(const MapCoords& coords, const GWeatherInfo* info, float inner_radius,
	                            float outer_radius, float time);

	// Non-virtual methods

	// BW1W120 00774110 BW1M119 inlined
	void KillStorm();
	// BW1W120 00774230 BW1M119 010215e0
	bool32_t Process();
	// BW1W120 00774400 BW1M119 015ab6e0
	void SetProperties(float temperature, float rainfall, float snowfall, float overcast, float fall_speed);
	// BW1W120 00774460 BW1M119 015ab680
	void SetTimes(float time, float fade);
	// BW1W120 00774500 BW1M119 015ab550
	void SetClouds(float shade, int clouds, float height);
	// BW1W120 00774520 BW1M119 015ab4e0
	void SetLightning(float sheet_min, float sheet_max, float fork_min, float fork_max);
	// BW1W120 00774480 BW1M119 015ab5b0
	void SetMovement(const LHPoint& velocity);
	// BW1W120 00774550 BW1M119 015ab470
	void SetMoveTo(const LHPoint& point);
	// BW1W120 00774340 BW1M119 015ab920
	void SetSize(float inner_radius, float outer_radius);
	// BW1W120 00774370 BW1M119 015ab790
	void UpdateStats();
	// BW1W120 007745a0 BW1M119 015ab3d0
	float GetSpeed();
	// BW1W120 inlined BW1M119 014fd440
	bool32_t IsFinished() const { return Storm == NULL; }
};

#endif /* BW1_DECOMP_WEATHER_THING_INCLUDED_H */
