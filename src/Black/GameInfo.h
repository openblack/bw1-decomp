#ifndef BW1_DECOMP_GAME_INFO_INCLUDED_H
#define BW1_DECOMP_GAME_INFO_INCLUDED_H

#include <assert.h>    /* For static_assert */
#include <stdint.h>    /* For uint32_t */
#include <re_common.h> /* For bool32_t */

#include "Base.h" /* For struct Base */

#define GAME_INFO_DEFAULT_TURNS_PER_YEAR 36000.0f
#define GAME_INFO_DEFAULT_TIME_SCALE     1500.0f
#define GAME_INFO_DEFAULT_START_YEAR     1998
#define GAME_INFO_DEFAULT_START_MONTH    5
#define GAME_INFO_DEFAULT_START_DAY      5
#define GAME_INFO_DEFAULT_START_HOUR     18
#define GAME_INFO_DEFAULT_START_MINUTE   5
#define GAME_INFO_DEFAULT_START_SECOND   30

class GGameInfo : public Base
{
public:
	// BW1W120 008df8e4
	static const float DefaultVisualTimeCycle[3];
	// BW1W120 00d019f8
	static GGameInfo Info;
	uint8_t          NewYear : 1;
	uint32_t         TimeScale;
	float            TurnsPerYear;
	float            TurnsPerDay;
	float            SecondsPerTurn;
	uint32_t         CurrentYear;
	double           StartTurn;
	uint32_t         StartYear;
	uint32_t         StartMonth;
	uint32_t         StartDay;
	uint32_t         StartHour;
	uint32_t         StartMinute;
	uint32_t         StartSecond;
	uint32_t         MillisecondsPerGameTurn;
	float            VisualTimeScale;
	float            VisualTimeCycleDuration;
	float            VisualTimeCyclePercentageDusk;
	float            VisualTimeCyclePercentageNight;
	uint32_t         field_0x54;

	// Constructors

	// BW1W120 00557730 BW1M119 01301460
	GGameInfo();

	// Non-virtual methods
	// BW1W120 inlined BW1M119 01001310
	uint32_t NumGameTicksPerSecond() { return 1000 / MillisecondsPerGameTurn; }
	// BW1W120 inlined BW1M119 01103280
	uint32_t ConvertRealWorldSecondsToGameTicks(float seconds) { return (uint32_t)(seconds * NumGameTicksPerSecond()); }
	// BW1W120 005576f0 BW1M119 01301600
	void Reset();
	// BW1W120 005575a0 BW1M119 010695d0
	float GetVisualTime();
	// BW1W120 00557ae0 BW1M119 01069510
	float GetIndexBeforeDusk(float duration, float offset);
	// BW1W120 005575b0 BW1M119 013018c0
	void SetVisualTime(float time, float duration);
	// BW1W120 005575e0 BW1M119 010711e0
	bool32_t IsVisualNight();
	// BW1W120 005575d0 BW1M119 01301870
	void ForceVisualTime(float time);
	// BW1W120 00557610 BW1M119 013017e0
	void SetVisualTimeScale(float scale);

	// BW1W120 00557620 BW1M119 013016a0
	void SetVisualTimeCycle(float duration, float percentage_night, float percentage_dusk);
	// BW1W120 005577d0 BW1M119 013012c0
	void SetStartDate(long year, long month, long day);
	// BW1W120 005577f0 BW1M119 01301120
	void SetStartTime(long hour, long minute, long second);
	// BW1W120 00557810 BW1M119 inlined
	void CalcStartTurn();
	// BW1W120 00557910 BW1M119 inlined
	double GetSecondsFromStart();
	// BW1W120 00557940 BW1M119 0107afc0
	float GetDaysFromStart();
	// BW1W120 00557950 BW1M119 0108e6d0
	float GetYear();
	// BW1W120 00557960 BW1M119 0107b040
	float GetMonth();
	// BW1W120 005579c0 BW1M119 0107eca0
	float GetDay();
	// BW1W120 00557a20 BW1M119 null
	double GetSecond();
	// BW1W120 00557a40 BW1M119 null
	double GetMinute();
	// BW1W120 00557a60 BW1M119 null
	double GetHour();
	// BW1W120 00557a80 BW1M119 0109bc90
	uint32_t GetSeason();
	// BW1W120 00557b60 BW1M119 0108e730
	void Process();
	// BW1W120 00557ba0 BW1M119 01090ca0
	void Debug();
	// BW1W120 00557bb0 BW1M119 01300b40
	void SetVisualTimeCycleFromMapEditor(float duration, float percentage_night, float percentage_dusk);
};

static_assert(sizeof(GGameInfo) == 0x58, "GGameInfo size is incorrect");

#define GAME_INFO_SECONDS_PER_MILLISECOND 0.001f
#define GAME_TICKS_TO_REAL_WORLD_SECONDS(ticks)                                                                        \
	(((float)(ticks)) * GGameInfo::Info.MillisecondsPerGameTurn * GAME_INFO_SECONDS_PER_MILLISECOND)

#endif /* BW1_DECOMP_GAME_INFO_INCLUDED_H */
