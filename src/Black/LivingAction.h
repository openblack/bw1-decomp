#ifndef BW1_DECOMP_LIVING_ACTION_INCLUDED_H
#define BW1_DECOMP_LIVING_ACTION_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For int32_t, uint16_t, uint32_t, uint8_t */

#include <chlasm/GStates.h> /* For enum VILLAGER_STATES */

enum LIVING_ACTION_INDEX
{
	LIVING_ACTION_INDEX_TOP = 0x0,
	LIVING_ACTION_INDEX_FINAL = 0x1,
	LIVING_ACTION_INDEX_PREVIOUS = 0x2,
	_LIVING_ACTION_INDEX_COUNT = 0x3
};

enum STATE_TYPE
{
	STATE_TYPE_TOP = 0x0,
	STATE_TYPE_FINAL = 0x1,
};

// Forward Declares

class Living;

struct LivingAction
{
	uint8_t  states[_LIVING_ACTION_INDEX_COUNT]; /* 0x0 */
	uint8_t  FootballSubState;
	uint16_t TurnsSinceStateChange;

	// BW1W120 00d30480 BW1M119 01b34254
	static uint32_t StateDebugCount;
	// BW1W120 00d30484 BW1M119 null
	static uint8_t DebugStates[1000];
	// BW1W120 00d3047c BW1M119 01b34250
	static uint32_t StateCheckSum;
	// BW1W120 00d30884 BW1M119 01b3424c
	static uint32_t PosCheckSum;
	// BW1W120 00d30880 BW1M119 01b34248
	static uint32_t DestPosCheckSum;
	// BW1W120 00d3087c BW1M119 01b34244
	static uint32_t DataCheckSum;
	// BW1W120 00d30878 BW1M119 01b34240
	static uint32_t ReactionCheckSum;

#ifndef VERSION_BW1W100
	// BW1W120 005f2aa0 BW1M119 null
	static void AddDebugState(uint8_t state);
#endif

	// Constructors

	// BW1W120 005ecc70 BW1M119 01389490
	LivingAction();

	// Non-virtual methods

	// BW1W120 005ecc90 BW1M119 010749a0
	void SetState(unsigned long index, uint8_t state);
	// BW1W120 inlined BW1M119 0104edb0
	uint8_t GetState(unsigned long index) const { return states[index]; }
};

#endif /* BW1_DECOMP_LIVING_ACTION_INCLUDED_H */
