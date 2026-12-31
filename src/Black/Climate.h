#ifndef BW1_DECOMP_CLIMATE_INCLUDED_H
#define BW1_DECOMP_CLIMATE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LH3DMapCoords.h> /* For struct LH3DMapCoords */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>         /* For class LHLinkedList */

#include "GameThing.h" /* For struct GameThing */

// Forward Declares

class Base;
class GClimateInfo;
class GameOSFile;
class LHOSFile;
struct MapCoords;
struct LH3DStorm;
struct LHPoint;
struct WeatherInfo;

enum RAIN_INFO_FLAGS
{
	RAIN_INFO_FLAG_RAINING = 1 << 0,
};

struct RainInfo
{
	float   Rain;
	long    TurnsSinceRain;
	long    TurnsRaining;
	uint8_t Raining;

	// BW1W120 00773d10 BW1M119 015aa600
	RainInfo();

	// BW1W120 00773d30 BW1M119 015aa5b0
	void Init(float time_raining, float rain);
	// BW1W120 00773d50 BW1M119 015aa570
	void Reset();
	// BW1W120 00773d60 BW1M119 010115a0
	void Process(float time_raining, float rain);
	// BW1W120 inlined BW1M119 inlined
	float GetRain() { return Rain; }
	// BW1W120 inlined BW1M119 inlined
	long GetTurnsSinceRain() { return TurnsSinceRain; }
	// BW1W120 inlined BW1M119 inlined
	long GetTurnsRaining() { return TurnsRaining; }
	// BW1W120 inlined BW1M119 inlined
	uint8_t GetRaining() { return Raining; }
};

struct TempInfo
{
	float ActualTemp;
	float GoalTemp;

	// BW1W120 00773ec0 BW1M119 015aab40
	TempInfo();

	// BW1W120 00773ed0 BW1M119 015aaa30
	void Init(float min_temp, float max_temp);
	// BW1W120 00773f40 BW1M119 0107a8d0
	void Process(float min_temp, float max_temp);
	// BW1W120 inlined BW1M119 0107b1c0
	float GetActualTemp() { return ActualTemp; }
	// BW1W120 inlined BW1M119 0107af80
	float GetGoalTemp() { return GoalTemp; }
};

#define CLIMATE_WIND_RAIN_MIDPOINT 0.5
#define CLIMATE_WIND_RAIN_SPREAD   5.0

struct WindInfo
{
	float X;
	float Z;
	float Angle;

	// BW1W120 00774a80 BW1M119 015ac240
	WindInfo();

	// BW1W120 00774a90 BW1M119 015ac210
	void Init();
	// BW1W120 00774aa0 BW1M119 01011750
	void Process(float calm_speed, float storm_speed, float rain);
	// BW1W120 inlined BW1M119 inlined
	float GetX() { return X; }
	// BW1W120 inlined BW1M119 inlined
	float GetZ() { return Z; }
	// BW1W120 inlined BW1M119 inlined
	float GetAngle() { return Angle; }
};

#define CLIMATE_METRES_PER_CELL   10
#define CLIMATE_WIND_ARROW_HEIGHT 300.0f

#define CLIMATE_PERCENT                  100
#define CLIMATE_TO_FRACTION              0.01
#define CLIMATE_STORM_SPACING            1000.0f
#define CLIMATE_STORM_FALL_SPEED_SCALE   (1.0 / 30.0)
#define CLIMATE_STORM_MIN_FALL_SPEED     0.5
#define CLIMATE_STORM_MIN_RADIUS         160
#define CLIMATE_STORM_MAX_RADIUS         900
#define CLIMATE_STORM_RANDOM_RADIUS      1000
#define CLIMATE_STORM_OUTER_RADIUS_SCALE 1.1
#define CLIMATE_STORM_HEIGHT             300.0f
#define CLIMATE_STORM_FADE               10.0f
#define CLIMATE_STORM_TIME_PER_TURN      10.0f
#define CLIMATE_STORM_MIN_TIME           20.0f
#define CLIMATE_STORM_SHORT_TIME         8.0f
#define CLIMATE_STORM_WIND_DRIFT         0.01f
#define CLIMATE_STORM_SHADE_SCALE        (1.0 / 15.0)
#define CLIMATE_STORM_SHADE_TEMPERATURE  30.0
#define CLIMATE_SNOW_TEMPERATURE_SCALE   0.2

enum CLIMATE_FLAGS
{
	CLIMATE_FLAG_DISABLED = 1 << 0,
};

class GClimate : public GameThing
{
public:
	// BW1W120 00c2475c BW1M119 019c32fc
	static long NextId;
	// BW1W120 00dcb8b8
	static long LastDay;
	// BW1W120 00dcb8bc
	static uint32_t LastSeason;
	// BW1W120 00dcb8c0
	static uint32_t Season;

	// BW1W120 00771be0 BW1M119 01053390
	static void ProcessAll();
	// BW1W120 007714b0 BW1M119 01026110
	static bool IsRaining(const LHPoint& point);
	// BW1W120 00771600 BW1M119 015a9070
	static float GetMaxRainingOrSnowing(const LHPoint& point);
	// BW1W120 00771b10 BW1M119 015a8970
	static LHPoint GetWindAtPoint(const LHPoint* point, bool recalc);

	LH3DMapCoords            Pos;
	float                    InnerRadius;
	float                    OuterRadius;
	long                     Id;
	const GClimateInfo*      Info;
	uint32_t                 field_0x30;
	RainInfo                 Rain;
	TempInfo                 Temp;
	WindInfo                 Wind;
	uint32_t                 MaxStorms;
	LHLinkedList<LH3DStorm*> Storms;
	uint8_t                  Flags;
	uint32_t                 StormHeight;
	float                    StormFallSpeed;
	float                    field_0x70;
	float                    StormSheetLightningMin;
	float                    StormSheetLightningMax;
	float                    StormForkLightningMin;
	float                    StormForkLightningMax;
	bool                     StormShade;

	// Override methods

	// BW1W120 007713d0 BW1M119 015a9660
	virtual ~GClimate();
	// BW1W120 007713e0 BW1M119 015a9410
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0055ded0 BW1M119 015a5f10
	virtual char* GetDebugText() { return "Climate:"; }
	// BW1W120 007736e0 BW1M119 015a5f50
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00773320 BW1M119 015a6820
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055dec0 BW1M119 015a5ed0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_GCLIMATE; }

	// BW1W120 0055de80 BW1M119 inlined
	GClimate() {}
	// BW1W120 00771020 BW1M119 015a9c90
	GClimate(long id);
	// BW1W120 00771170 BW1M119 015a9970
	GClimate(const MapCoords& coords, const GClimateInfo* info, float inner_radius, float outer_radius, float rotation,
	         long id);
	// BW1W120 007715b0 BW1M119 010675f0
	static float GetSnow(const LHPoint& pos);
	// BW1W120 007714f0 BW1M119 010843b0
	static bool IsSnowing(const LHPoint& pos);
	// BW1W120 00771a80 BW1M119 01084450
	static float GetTemp(const LHPoint* pos);
	// BW1W120 00771ab0 BW1M119 010844f0
	static float GetWindX(const LHPoint* pos);
	// BW1W120 00771ae0 BW1M119 01084590
	static float GetWindZ(const LHPoint* pos);
	// BW1W120 00771a30 BW1M119 015a8e80
	static void MoveStormByWind(LH3DStorm* storm, float time);
	// BW1W120 00772670 BW1M119 0108ee70
	static void DrawCircles(bool force);
	// BW1W120 00771530 BW1M119 inlined
	static bool IsSnowCovered(const LHPoint& point);
	// BW1W120 00771b60 BW1M119 null
	static void ForceRain();
	// BW1W120 00771570 BW1M119 0108e620
	static float GetRain(const LHPoint& pos);
	// BW1W120 00772e00 BW1M119 015a7540
	void CreateStorm();
	// BW1W120 00772330 BW1M119 0107aa40
	void Process(bool update_weather);
	// BW1W120 007727a0 BW1M119 015a7fe0
	void SaveClimate(LHOSFile& file, const MapCoords& origin);

	// BW1W120 00771300 BW1M119 015a96f0
	static GClimate* Create(const MapCoords& coords, const GClimateInfo* info, float inner_radius, float outer_radius,
	                        float rotation, long id);
	// BW1W120 00773200 BW1M119 015a7350
	static void AttachRainInfo(RainInfo& info, long id);
	// BW1W120 00773290 BW1M119 015a72a0
	static void AttachTempInfo(TempInfo& info, long id);
	// BW1W120 007732d0 BW1M119 015a71e0
	static void AttachWindInfo(WindInfo& info, long id);
	// BW1W120 007731b0 BW1M119 015a7480
	static GClimate* GetClimateWithId(long id);
	// BW1W120 00772b80 BW1M119 015a7f00
	static bool32_t SaveAllObjectTextFile(LHOSFile& file, const MapCoords& origin);
	// BW1W120 00771490 BW1M119 01033540
	static WeatherInfo GetWeather(const LHPoint& point, bool recalc);
	// BW1W120 00771640 BW1M119 010496b0
	static WeatherInfo ComputeWeather(const LHPoint& point, bool recalc);
	// BW1W120 00772be0 BW1M119 015a7b90
	MapCoords FindWhereToCreateStorm();
};

#endif /* BW1_DECOMP_CLIMATE_INCLUDED_H */
