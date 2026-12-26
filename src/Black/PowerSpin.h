#ifndef BW1_DECOMP_POWER_SPIN_INCLUDED_H
#define BW1_DECOMP_POWER_SPIN_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <wchar.h>  /* For wchar_t */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHMatrix.h>  /* For struct LHMatrix */

#include "DrawingObject.h" /* For struct DrawingObject */

#define POWER_SPIN_POS_COUNT 64

struct PowerSpinPos
{
	LHPoint Position;  /* 0x0 */
	LHPoint Direction; /* 0xc */
	float   Radius;    /* 0x18 */
	float   Angle;     /* 0x1c */
	int     Alpha;     /* 0x20 */

	// BW1W120 inlined BW1M119 inlined
	void Set(const LHPoint& position, const LHPoint& direction, float radius, float angle, int alpha)
	{
		Angle = angle;
		Radius = radius;
		Position = position;
		Direction = direction;
		Alpha = alpha;
	}
	// BW1W120 inlined BW1M119 inlined
	void SetBlend(const PowerSpinPos& from, const PowerSpinPos& to, float fraction)
	{
		Angle = from.Angle + (to.Angle - from.Angle) * fraction;
		Radius = from.Radius + (to.Radius - from.Radius) * fraction;
		Position = from.Position + (to.Position - from.Position) * fraction;
		Direction = from.Direction + (to.Direction - from.Direction) * fraction;
		Alpha = from.Alpha + (to.Alpha - from.Alpha) * fraction;
	}
};
static_assert(sizeof(PowerSpinPos) == 0x24, "Data type is of wrong size");

class PowerSpin : public DrawingObject
{
public:
	wchar_t      Text[66];                  /* 0x4 */
	int          Length;                    /* 0x88 */
	int          TextAxisX;                 /* 0x8c */
	int          TextAxisY;                 /* 0x90 */
	float        Spacing;                   /* 0x94 */
	int          NextPos;                   /* 0x98 */
	int          NumPos;                    /* 0x9c */
	float        PosTime;                   /* 0xa0 */
	PowerSpinPos Pos[POWER_SPIN_POS_COUNT]; /* 0xa4 */
	LH3DColor    Colour;                    /* 0x9a4 */
	LHPoint      Position;                  /* 0x9a8 */
	// BW1W120 0066fcb0 BW1M119 01127140
	virtual void Init(wchar_t* text, const LHPoint& position, const LHPoint& direction, float radius, float angle,
	                  int alpha);
	// BW1W120 0066fd80 BW1M119 01127000
	virtual PowerSpin* Update(const LHPoint& position, const LHPoint& direction, float radius, float angle, int alpha,
	                          float time);
	// BW1W120 0066fe80 BW1M119 011268e0
	virtual void Draw();
};
static_assert(sizeof(PowerSpin) == 0x9b4, "Data type is of wrong size");

class PowerSpinRunner : public PowerSpin
{
public:
	PowerSpinRunner* Next;   /* 0x9b4 */
	float            Time;   /* 0x9b8 */
	bool             Held;   /* 0x9bc */
	LHPoint          Target; /* 0x9c0 */
	// BW1W120 0066f800 BW1M119 011277f0
	PowerSpinRunner();
	// BW1W120 0066f730 BW1M119 01127980
	static PowerSpinRunner* Create(wchar_t* text, const LHPoint& position, const LH3DColor& colour, bool held);
	// BW1W120 00d4de74
	static PowerSpinRunner* First;
	// BW1W120 0066f890 BW1M119 01127260
	virtual PowerSpinRunner* Update(LHMatrix matrix, float time);
	// BW1W120 0066f840 BW1M119 01127720
	virtual ~PowerSpinRunner();
	// BW1W120 0066f790 BW1M119 011278d0
	virtual void Init(wchar_t* text, const LHPoint& position);
};
static_assert(sizeof(PowerSpinRunner) == 0x9cc, "Data type is of wrong size");

#endif /* BW1_DECOMP_POWER_SPIN_INCLUDED_H */
