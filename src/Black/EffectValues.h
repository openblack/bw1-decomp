#ifndef BW1_DECOMP_EFFECT_VALUES_INCLUDED_H
#define BW1_DECOMP_EFFECT_VALUES_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h>                         /* For enum EFFECT_TYPE, enum MAGIC_TYPE */
#include <Lionhead/LHLib/ver5.0/LHFastPointer.h> /* For class LHFastPointer */

#include "Base.h"          /* For struct Base */
#include "EffectNumbers.h" /* For struct EffectNumbers */
#include "MapCoords.h"     /* For struct MapCoords */

// Forward Declares

class GEffectInfo;
class GPlayer;
struct LHPoint;
class GameThing;

class EffectValues : public Base
{
public:
	EffectNumbers                    numbers; /* 0x8 */
	float                            Radius;
	GameThing*                       AppliedBy;
	MapCoords                        coords;
	LHFastPointer<const GEffectInfo> Info;
	GPlayer*                         player;

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	EffectValues() : AppliedBy(NULL) { SetToZero(); }
	// BW1W120 00524ef0 BW1M119 010d0a60
	EffectValues(const GEffectInfo* info, GameThing* source, GPlayer* player);
	// BW1W120 00524f60 BW1M119 null
	EffectValues(const EffectValues& rhs);
	// BW1W120 00524fe0 BW1M119 010d07b0
	EffectValues(EFFECT_INFO info, GameThing* source, GPlayer* player);
	// BW1W120 00525040 BW1M119 010d0680
	EffectValues(EFFECT_TYPE type, float value, GameThing* source, float radius, GPlayer* player);

	// Non-virtual methods

	// BW1W120 inlined BW1M119 011dea40
	MapCoords& GetPos();

	// BW1W120 005250a0 BW1M119 010d05e0
	void Setup(const GEffectInfo* info, GameThing* source, GPlayer* player);
	// BW1W120 005250d0 BW1M119 010d0550
	void SetupValues(const GEffectInfo* info);
	// BW1W120 005256c0 BW1M119 010cfe80
	void SetAppliedBy(GameThing* source);
	// BW1W120 00525670 BW1M119 010cff40
	void ModifyWithMultiplier(float multiplier);
	// BW1W120 00525490 BW1M119 010d0120
	int ApplyEffectToPoint(const LHPoint& point);
	// BW1W120 005254c0 BW1M119 010d0070
	GPlayer* GetPlayer() const;
	// BW1W120 00525910 BW1M119 010cfbf0
	GPlayer* GetCausedPlayer() const;
	// BW1W120 00525500 BW1M119 010cfff0
	void SetToZero();
	// BW1W120 00525930 BW1M119 null
	void operator*=(const EffectNumbers& rhs);
	// BW1W120 00525950 BW1M119 010cfb40
	void operator/=(const EffectNumbers& rhs);
	// BW1W120 00525100 BW1M119 010d01a0
	int ApplyEffectToMapPos(const MapCoords& coords);
	// BW1W120 00525430 BW1M119 null
	int GetDestructiveType() const;
	// BW1W120 00525530 BW1M119 null
	float CancelWith(const EffectValues& other, float* other_fraction);
	// BW1W120 005256a0 BW1M119 null
	void AddAll(const EffectValues& rhs);
	// BW1W120 00525820 BW1M119 null
	void operator+=(const EffectValues& rhs);
	// BW1W120 00525890 BW1M119 null
	void operator+=(const GEffectInfo& rhs);
};

// BW1W120 00525740 BW1M119 null
EffectNumbers operator+(const EffectNumbers& lhs, const EffectNumbers& rhs);
// BW1W120 00525780 BW1M119 null
EffectNumbers operator+(const EffectNumbers& lhs, const GEffectInfo& rhs);
// BW1W120 005257e0 BW1M119 null
EffectValues operator+(const EffectValues& lhs, const EffectValues& rhs);
// BW1W120 00525850 BW1M119 null
EffectValues operator+(const EffectValues& lhs, const GEffectInfo& rhs);

// BW1W120 00524ed0 BW1M119 010d0b60
void operator++(MAGIC_TYPE& type, int);

#endif /* BW1_DECOMP_EFFECT_VALUES_INCLUDED_H */
