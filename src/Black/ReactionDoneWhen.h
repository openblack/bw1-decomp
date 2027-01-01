#ifndef BW1_DECOMP_REACTION_DONE_WHEN_INCLUDED_H
#define BW1_DECOMP_REACTION_DONE_WHEN_INCLUDED_H

#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum REACTION */

struct ReactionDoneWhen
{
	REACTION ReactionType;
	uint32_t GameTurn;

	// BW1W120 inlined BW1M119 inlined
	ReactionDoneWhen() {}
	// BW1W120 inlined BW1M119 inlined
	ReactionDoneWhen(REACTION reaction, uint32_t game_turn) : ReactionType(reaction), GameTurn(game_turn) {}
};

#endif /* BW1_DECOMP_REACTION_DONE_WHEN_INCLUDED_H */
