#ifndef BW1_DECOMP_DEBUG_LINE_INCLUDED_H
#define BW1_DECOMP_DEBUG_LINE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHPoint.h>   /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>     /* For LHLinkedList */

#include "MapCoords.h" /* For struct MapCoords */

// Height in metres of a line marking a map position.
#define DEBUG_LINE_HEIGHT 20.0f
// Step between the colours of successive markers.
#define DEBUG_LINE_COLOUR_STEP 0x10
// Fewest segments a circle is drawn with.
#define DEBUG_LINE_MIN_CIRCLE_SEGMENTS 60.0f
// Height in metres above the ground a circle is drawn at.
#define DEBUG_LINE_CIRCLE_HEIGHT 2.0f

enum DEBUG_LINE_TYPE
{
	DEBUG_LINE_TYPE_LINE = 0,
	DEBUG_LINE_TYPE_CIRCLE = 1,
};

class DebugLine
{
public:
	MapCoords Pos;    /* 0x0 */
	float     Radius; /* 0xc */
	LHPoint   Start;  /* 0x10 */
	LHPoint   End;    /* 0x1c */
	LH3DColor Colour; /* 0x28 */
	uint8_t   Type;   /* 0x2c */

	static LHLinkedList<DebugLine*> Lines;
	static uint8_t                  NextColour;

	// BW1W120 00512300 BW1M119 null
	static void DrawAll();

	// BW1W120 00512360 BW1M119 null
	DebugLine(const MapCoords& pos);
	// BW1W120 005124b0 BW1M119 null
	DebugLine(const MapCoords& pos, const LH3DColor& colour);
	// BW1W120 00512600 BW1M119 null
	DebugLine(const MapCoords& centre, float radius);

	// BW1W120 005126f0 BW1M119 null
	void DrawLine();
	// BW1W120 00512700 BW1M119 null
	void DrawCircle();
};
static_assert(sizeof(DebugLine) == 0x30, "Data type is of wrong size");

#endif /* BW1_DECOMP_DEBUG_LINE_INCLUDED_H */
