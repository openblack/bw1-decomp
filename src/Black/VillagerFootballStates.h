#ifndef BW1_DECOMP_VILLAGER_FOOTBALL_STATES_INCLUDED_H
#define BW1_DECOMP_VILLAGER_FOOTBALL_STATES_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

#include "Football.h" /* For _FOOTBALL_SUBSTATES_ATTACKER_COUNT, _FOOTBALL_SUBSTATES_DEFENDER_COUNT, _FOOTBALL_SUBSTATES_GOALIE_COUNT */

// Forward Declares

class Football;
class Villager;

#define FOOTBALL_MIN_PRIORITY -0.0001f
#define FOOTBALL_IDLE_TURNS   600

struct VillagerFootballStateEntry
{
	char Name[0x40];
	bool32_t (Villager::*Precondition)(Football* football);
	bool32_t (Villager::*SecondPrecondition)(Football* football);
	float (Villager::*Priority)(Football* football);
	void (Villager::*Process)(Football* football);

	// BW1W120 00c23778 BW1M119 019c1b08
	static VillagerFootballStateEntry AttackerStates[_FOOTBALL_SUBSTATES_ATTACKER_COUNT];
	// BW1W120 00c23b78 BW1M119 019c1fb4
	static VillagerFootballStateEntry DefenderStates[_FOOTBALL_SUBSTATES_DEFENDER_COUNT];
	// BW1W120 00c23f78 BW1M119 019c2454
	static VillagerFootballStateEntry GoalieStates[_FOOTBALL_SUBSTATES_GOALIE_COUNT];
};
static_assert(sizeof(VillagerFootballStateEntry) == 0x80, "Data type is of wrong size");

#endif /* BW1_DECOMP_VILLAGER_FOOTBALL_STATES_INCLUDED_H */
