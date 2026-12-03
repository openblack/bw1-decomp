#ifndef BW1_DECOMP_PLAYER_SUB_STATE_TABLE_ENTRY_INCLUDED_H
#define BW1_DECOMP_PLAYER_SUB_STATE_TABLE_ENTRY_INCLUDED_H

#include <assert.h> /* For static_assert */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For class LHLinkedList */

#include "PlayerSubActionType.h" /* For enum PLAYER_SUB_ACTION */

// Forward Declares

class PlayerActionState;
class PlayerSubActionArgument;

enum PLAYER_SUB_STATE_FUNCTION
{
	PLAYER_SUB_STATE_FUNCTION_INITIATE = 0x0,
	PLAYER_SUB_STATE_FUNCTION_PERFORM = 0x1,
	PLAYER_SUB_STATE_FUNCTION_FINISH = 0x2,
	PLAYER_SUB_STATE_FUNCTION_LAST = 0x3
};

enum PLAYER_SUB_STATE_RESULT
{
	PLAYER_SUB_STATE_RESULT_FINISHED = 0x0,
	PLAYER_SUB_STATE_RESULT_FAILURE = 0x1,
	PLAYER_SUB_STATE_RESULT_CONTINUE = 0x2
};

struct PlayerSubStateTableEntry
{
	char Name[0x40];
	int (PlayerActionState::* Function[PLAYER_SUB_STATE_FUNCTION_LAST])(
		LHLinkedList<PlayerSubActionArgument*>& arguments);
	float (PlayerActionState::*EstimateTime)(LHLinkedList<PlayerSubActionArgument*>& arguments);
	PLAYER_SUB_ACTION PreSubAction;

	// BW1W120 00bff240
	static PlayerSubStateTableEntry SubStateTable[PLAYER_SUB_ACTION_LAST];
};
static_assert(sizeof(PlayerSubStateTableEntry) == 0x90, "Data type is of wrong size");

#endif /* BW1_DECOMP_PLAYER_SUB_STATE_TABLE_ENTRY_INCLUDED_H */
