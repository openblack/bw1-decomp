#ifndef BW1_DECOMP_LH3DSTORM_INCLUDED_H
#define BW1_DECOMP_LH3DSTORM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "LH3DLightningSheet.h" /* For class LH3DLightningSheet */
#include "LHPoint.h"            /* For struct LHPoint */
#include "WeatherInfo.h"        /* For struct WeatherInfo */

#define LH3D_STORM_SHADOW_SIZE     40
#define LH3D_STORM_MAX_CLOUDS      16
#define LH3D_STORM_CLOUD_STEPS     400
#define LH3D_STORM_DEBUG_SEGMENTS  32
#define LH3D_STORM_KILL_FRAMES     2
#define LH3D_STORM_CLOUD_MIN_ALPHA 5
#define LH3D_STORM_SNOW_PERCENT    3

class LH3DMist;

struct StormInfo
{
	LHPoint     Pos;
	float       InnerRadius;
	float       OuterRadius;
	float       Fade;
	float       Time;
	float       Intensity;
	int         Clouds;
	float       Shade;
	float       Height;
	float       FallSpeed;
	float       SheetLightningMin;
	float       SheetLightningMax;
	float       ForkLightningMin;
	float       ForkLightningMax;
	float       SnowRate;
	uint32_t    field_0x44;
	WeatherInfo Weather;

	// BW1W120 0083f490 BW1M119 010bac70 (LHCombined Release)
	StormInfo();
	// BW1W120 0083f4a0 BW1M119 010babd0 (LHCombined Release)
	StormInfo(const LHPoint& pos, float inner_radius, float outer_radius);

	// BW1W120 0083f3f0 BW1M119 010bacd0 (LHCombined Release)
	void InitDefault();
};
static_assert(sizeof(StormInfo) == 0x50, "Data type is of wrong size");

enum LH3D_STORM_PADDING
{
	LH3D_STORM_PADDING_0,
	LH3D_STORM_PADDING_1,
	LH3D_STORM_PADDING_2,
	LH3D_STORM_PADDING_3,
	LH3D_STORM_PADDING_4,
	LH3D_STORM_PADDING_5,
	LH3D_STORM_PADDING_6,
	LH3D_STORM_PADDING_7,
	LH3D_STORM_PADDING_8,
	LH3D_STORM_PADDING_9,
	LH3D_STORM_PADDING_10,
	LH3D_STORM_PADDING_11,
	LH3D_STORM_PADDING_12,
	LH3D_STORM_PADDING_13,
	LH3D_STORM_PADDING_14,
	LH3D_STORM_PADDING_15,
	LH3D_STORM_PADDING_16,
	LH3D_STORM_PADDING_17,
	LH3D_STORM_PADDING_18,
	LH3D_STORM_PADDING_19,
	LH3D_STORM_PADDING_20,
	LH3D_STORM_PADDING_21,
};

struct LH3DStormCloud
{
	LH3DMist* Mist;
	LHPoint   Pos;
	LHPoint   Target;
	LHPoint   Step;
	int       StepsLeft;
	float     Scale;
};
static_assert(sizeof(LH3DStormCloud) == 0x30, "Data type is of wrong size");

// win1.41 00c24780 mac inlined LH3DStorm::`RTTI Type Descriptor'
// win1.41 009ba028 mac inlined LH3DStorm::`RTTI Base Class Descriptor'
// win1.41 009a3b00 mac 101cd534 LH3DStorm::`vftable'
class LH3DStorm
{
public:
	typedef void(__stdcall* LightningCallback)(LH3DStorm* storm, LHPoint& pos, float radius);
	typedef float(__stdcall* RandomCallback)(float min, float max);

	uint32_t           field_0x4;
	StormInfo          Info;
	float              Lifetime;
	LHPoint            Destination;
	float              Speed;
	bool               Arrived;
	LH3DLightningSheet Sheet;
	int                Killed;
	float              SheetTimer;
	float              ForkTimer;
	LHPoint            Pos;
	float              InnerRadius;
	float              OuterRadius;
	float              Intensity;
	int                NumClouds;
	LH3DStormCloud     Clouds[LH3D_STORM_MAX_CLOUDS];
	LH3DStorm*         Next;

	// BW1W120 00eea388 BW1M119 012d37c8 (LHCombined Release)
	static LightningCallback g_sheetcallback;
	// BW1W120 00eea384 BW1M119 012d37cc (LHCombined Release)
	static LightningCallback g_forkcallback;
	// BW1W120 00eea380 BW1M119 012d37d0 (LHCombined Release)
	static RandomCallback g_randcallback;
	// BW1W120 00eea37c BW1M119 012d37d4 (LHCombined Release)
	static LH3DStorm* first;
	// BW1W120 00ee9d3c BW1M119 012d37d8 (LHCombined Release)
	static uint8_t shadowtex[LH3D_STORM_SHADOW_SIZE * LH3D_STORM_SHADOW_SIZE];

	// BW1W120 0083f4e0 BW1M119 010baad0 (LHCombined Release)
	LH3DStorm();
	// BW1W120 0083f590 BW1M119 010ba900 (LHCombined Release)
	LH3DStorm(StormInfo& info);

	// BW1W120 0083f6f0 BW1M119 010ba760 (LHCombined Release)
	static LH3DStorm* CreateStorm(StormInfo& info);
	// BW1W120 0083f750 BW1M119 010ba660 (LHCombined Release)
	static void KillAllStormsInArea(LHPoint pos, float radius);
	// BW1W120 0083f7b0 BW1M119 010ba600 (LHCombined Release)
	static void KillStorm(LH3DStorm* storm);
	// BW1W120 0083f7d0 BW1M119 010ba580 (LHCombined Release)
	static void ReallyKillStorm(LH3DStorm* storm);
	// BW1W120 0083f7e0 BW1M119 010ba510 (LHCombined Release)
	static void KillAll();
	// BW1W120 0083f810 BW1M119 010ba480 (LHCombined Release)
	static void ReallyKillAll();
	// BW1W120 0083f840 BW1M119 0103a860 (LHCombined Release)
	static void UpdateAll(float time);
	// BW1W120 0083f890 BW1M119 010ba300 (LHCombined Release)
	static void DebugDrawAll();
	// BW1W120 0083f8b0 BW1M119 0103a940 (LHCombined Release)
	static void DrawCloudsAll();
	// BW1W120 0083f8d0 BW1M119 01005df0 (LHCombined Release)
	static LH3DStorm* ValidateStormPointer(LH3DStorm* storm);

	// BW1W120 0083f900 BW1M119 0100e1a0 (LHCombined Release)
	virtual LH3DStorm* Update(float time);
	// BW1W120 0083fc90 BW1M119 0101df60 (LHCombined Release)
	virtual void DrawClouds();
	// BW1W120 008402e0 BW1M119 010b8ef0 (LHCombined Release)
	virtual void DebugDraw();
	// BW1W120 008400e0 BW1M119 010200d0 (LHCombined Release)
	virtual void CalcAtmos(LHPoint& point, WeatherInfo& info);
	// BW1W120 0083f630 BW1M119 010ba7f0 (LHCombined Release)
	virtual ~LH3DStorm();
};
static_assert(sizeof(LH3DStorm) == 0x3c0, "Data type is of wrong size");

#endif /* BW1_DECOMP_LH3DSTORM_INCLUDED_H */
