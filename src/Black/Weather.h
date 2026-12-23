#ifndef BW1_DECOMP_WEATHER_INCLUDED_H
#define BW1_DECOMP_WEATHER_INCLUDED_H

#include <assert.h> /* For static_assert */

#include <Lionhead/LH3DLib/development/LH3DStorm.h> /* For struct LH3DStorm */

class GWeatherInfo;

#define WEATHER_HEIGHT 500.0f

class GWeather : public LH3DStorm
{
public:
	// BW1W120 00c24758 BW1M119 019c32f8
	static bool StormCreationActive;
	// BW1W120 00c24759 BW1M119 019c32f9
	static bool ClimateActive;

	bool32_t ControlledByScript;
	uint32_t field_0x3c4;

	// BW1W120 inlined BW1M119 inlined
	GWeather() {}
	// BW1W120 00770e50 BW1M119 inlined
	GWeather(StormInfo& info);
	// BW1W120 00770f10 BW1M119 015a9f90
	static GWeather* CreateWeather(StormInfo& info);
	// BW1W120 00770ea0 BW1M119 015aa040
	static GWeather* CreateWeather(LHPoint pos, float inner_radius, float outer_radius, float time,
	                               const GWeatherInfo* info);
};

#endif /* BW1_DECOMP_WEATHER_INCLUDED_H */
