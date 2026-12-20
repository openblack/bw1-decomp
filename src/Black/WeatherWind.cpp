#include "GameTimeConstants.h"
#include "Climate.h"

#include <math.h>   /* For cos, exp, sin */
#include <string.h> /* For memset */

WindInfo::WindInfo()
{
	memset(this, 0, sizeof(WindInfo));
}

void WindInfo::Init() {}

void WindInfo::Process(float calm_speed, float storm_speed, float rain)
{
	float  calm = calm_speed * cos(Angle);
	float  storm = storm_speed * cos(Angle);
	double deviation = (rain - CLIMATE_WIND_RAIN_MIDPOINT) * CLIMATE_WIND_RAIN_SPREAD;
	float  amount = (float)(long)exp(-deviation * deviation);
	X = storm - (storm - calm) * amount + calm;
	calm = calm_speed * sin(Angle);
	storm = storm_speed * sin(Angle);
	Z = storm - (storm - calm) * amount + calm;
}
