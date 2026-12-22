#ifndef BW1_DECOMP_LAND_ALIGNEMENT_INCLUDED_H
#define BW1_DECOMP_LAND_ALIGNEMENT_INCLUDED_H

#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include <re_common.h> /* For bool32_t */

class LH3DMist;

#define LAND_ALIGNEMENT_COLOUR_COUNT 3
#define LAND_ALIGNEMENT_BLEND_SCALE  256.0f
#define LAND_ALIGNEMENT_GREY_COLOUR  0x808080
#define LAND_ALIGNEMENT_GREY_BLEND   70

#define CLOUD_IN_SKY_MAX_CLOUDS 200

#define CLOUD_IN_SKY_SHADOW_MAP_PATH ".\\Data\\Textures\\sclouds.raw"
#define CLOUD_IN_SKY_SHADOW_MAP_SIZE 40

#define CLOUD_IN_SKY_DEPTH_RANGE        5000.0f
#define CLOUD_IN_SKY_WIND_ANGLE_DEGREES 135.0f
#define CLOUD_IN_SKY_RANGE              8000.0f
#define CLOUD_IN_SKY_FADE_START         6000.0f
#define CLOUD_IN_SKY_FADE_RATE          0.1275f
#define CLOUD_IN_SKY_WIND_SPEED         70.0f
#define CLOUD_IN_SKY_CENTRE             1280.0f
#define CLOUD_IN_SKY_MIN_HEIGHT         300.0f
#define CLOUD_IN_SKY_MAX_HEIGHT         500.0f
#define CLOUD_IN_SKY_HORIZON_ALPHA      0xc0
#define CLOUD_IN_SKY_HORIZON_SCALE      300.0f
#define CLOUD_IN_SKY_HORIZON_RATIO      20.0f

class CloudInSky
{
public:
	LHPoint   Pos;
	uint32_t  field_0xc;
	LH3DMist* Mist;

	// BW1W120 00bf33a8
	static uint32_t NumClouds;
	// BW1W120 00bf33ac
	static float CosWindAngle;
	// BW1W120 00d1a27c
	static float SinWindAngle;
	// BW1W120 00d1a270
	static CloudInSky* Clouds;
	// BW1W120 00d1a274
	static uint32_t NumCloudsAllocated;
	// BW1W120 00d1a278
	static uint32_t NumCloudsToDraw;
	// BW1W120 00d1a25c
	static uint8_t* ShadowMap;

	// BW1W120 005e23f0 BW1M119 0137ed70
	static void Open();
	// BW1W120 005e2550 BW1M119 inlined
	static void Close();
	// BW1W120 005e25c0 BW1M119 01043a80
	static void Draw();
};

class GLandAlignement
{
public:
	// BW1W120 00bf3378
	static float Alignement;
	// BW1W120 00bf337c
	static float TargetAlignement;
	// BW1W120 00bf3380
	static float VisualTime;
	// BW1W120 00bf3384
	static float TargetTime;
	// BW1W120 00bf3388
	static float TimeRate;
	// BW1W120 00bf338c
	static float DaySpeed;
	// BW1W120 00bf3390
	static float NightSpeed;
	// BW1W120 00bf3394
	static float AlignementSpeed;
	// BW1W120 00bf3398
	static uint32_t LightColour;
	// BW1W120 00bf339c
	static uint32_t Colours[LAND_ALIGNEMENT_COLOUR_COUNT];
	// BW1W120 00d1a264
	static bool32_t Opened;
	// BW1W120 00d1a268
	static float TimeSpeed;
	// BW1W120 00d1a26c
	static float Overcast;

	// BW1W120 005e1d10 BW1M119 0137f5a0
	static bool32_t Open(unsigned long seed);
	// BW1W120 005e1db0 BW1M119 0137f490
	static bool32_t Close();
	// BW1W120 005e1de0 BW1M119 01090910
	static void ComputeLight();
	// BW1W120 005e1fe0 BW1M119 01085950
	static void UpdateTime(float time_increment, float delta_time);
	// BW1W120 005e2160 BW1M119 01085eb0
	static void DrawSky();
	// BW1W120 005e2240 BW1M119 0108e880
	static void __stdcall SetAlignement(float alignment);
	// BW1W120 005e22a0 BW1M119 0137f040
	static void __stdcall ForceTime(float time);
	// BW1W120 005e22e0 BW1M119 01085b20
	static void __stdcall SetTime(float time, float speed);
};

#endif /* BW1_DECOMP_LAND_ALIGNEMENT_INCLUDED_H */
