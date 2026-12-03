#ifndef BW1_DECOMP_CREATURE_HELP_INCLUDED_H
#define BW1_DECOMP_CREATURE_HELP_INCLUDED_H

#include <assert.h>    /* For static_assert */
#include <re_common.h> /* For bool32_t, uint32_t, uint8_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For class LHLinkedList */
#include <chlasm/CreatureEnum.h>                /* For enum CREATURE_HELP_TYPE */

#include "MapCoords.h" /* For struct MapCoords */

// Forward Declares

class GameThingWithPos;

struct CreatureHelpState
{
	uint32_t LastProblemHelpTurn;
	uint32_t field_0x4;
	uint32_t field_0x8;
	uint32_t field_0xc;
	bool32_t TutorialShown[CREATURE_TUTORIAL_LAST];
	uint32_t TutorialShownTurn[CREATURE_TUTORIAL_LAST];
	uint32_t field_0x70[0x6];
	uint32_t LastTutorialHelpTurn;
	uint32_t field_0x8c;
	bool32_t CurrentDesireHelpToggle;
	uint32_t HelpLevel;

	// Constructors

	// BW1W120 004c9c30 BW1M119 0123ff90
	CreatureHelpState();
};

// Creature's constructor (00474690) places this at +0x188 and the next member at +0x220.
static_assert(sizeof(CreatureHelpState) == 0x98, "CreatureHelpState size is incorrect");

struct CreatureHelpStackEntry
{
	uint32_t          Help;
	GameThingWithPos* Thing;
	MapCoords         Coords;
	uint32_t          LastDisplayedTurn;
	bool32_t          Pending;

	// Constructors

	// BW1W120 004ca6f0 BW1M119 0123d6f0
	CreatureHelpStackEntry(uint32_t help, GameThingWithPos* thing, const MapCoords& coords);
};

struct CreatureHelpStack
{
	LHLinkedList<CreatureHelpStackEntry*> Entries[CREATURE_HELP_TYPE_LAST];

	// BW1W120 004ca600 BW1M119 0123d930
	~CreatureHelpStack();
};

#endif /* BW1_DECOMP_CREATURE_HELP_INCLUDED_H */
