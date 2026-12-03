#ifndef BW1_DECOMP_CREATURE_LOOK_INCLUDED_H
#define BW1_DECOMP_CREATURE_LOOK_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "MapCoords.h" /* For struct MapCoords */

#define CREATURE_LOOK_PRIORITY_MOVING_OBJECT   0.5f
#define CREATURE_LOOK_AT_HAND_MOVEMENT         30.0f
#define CREATURE_LOOK_MIN_DISTANCE_WHEN_MOVING 10.0f
#define CREATURE_LOOK_HEADING_TOLERANCE        6
#define CREATURE_LOOK_TOWARDS_MIN_DISTANCE     8.0f
#define CREATURE_LOOK_PHASE_SECONDS            2.0f
#define CREATURE_LOOK_AT_FEET_DISTANCE         4.0f
#define CREATURE_LOOK_JUST_WOKEN_EYE_LID_LEVEL (-0.7f)
#define CREATURE_LOOK_MAX_SQUARES_PER_TURN     9
#define CREATURE_LOOK_EXHAUSTION_LEVEL         0.5f
#define CREATURE_LOOK_EXHAUSTION_TURNS         40

// Forward Declares

class CreatureInfo;
class GameThingWithPos;

enum CREATURE_LOOK_FOCUS_TYPE
{
	CREATURE_LOOK_FOCUS_TYPE_OBJECT = 0,
	CREATURE_LOOK_FOCUS_TYPE_POINT = 1,
};

enum CREATURE_LOOK_PHASE
{
	CREATURE_LOOK_PHASE_AT_DESTINATION = 0,
	CREATURE_LOOK_PHASE_EN_ROUTE = 1,
	CREATURE_LOOK_PHASE_SIDE_TO_SIDE = 2,
	CREATURE_LOOK_PHASE_LAST = 3,
};

struct CreatureLookState
{
	CREATURE_LOOK_PHASE      Phase;
	uint32_t                 PhaseTurns;
	struct MapCoords         coords;
	uint32_t                 GameTurn;
	float                    Priority;
	float                    SideToSideAngle;
	float                    SideToSideSpeed;
	float                    Pitch;
	float                    PitchSpeed;
	bool32_t                 RunAwayLooking;
	uint32_t                 RunAwayTurns;
	bool32_t                 ScriptFocus;
	CREATURE_LOOK_FOCUS_TYPE ScriptFocusType;
	GameThingWithPos*        ScriptFocusObject;
	LHPoint                  ScriptFocusPoint;

	// BW1W120 004d0b80 BW1M119 012495d0
	CreatureLookState(const CreatureInfo* info);
};
static_assert(sizeof(CreatureLookState) == 0x4c, "Data type is of wrong size");

#endif /* BW1_DECOMP_CREATURE_LOOK_INCLUDED_H */
