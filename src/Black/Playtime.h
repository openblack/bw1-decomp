#ifndef BW1_DECOMP_PLAYTIME_INCLUDED_H
#define BW1_DECOMP_PLAYTIME_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h>                               /* For PLAYTIME_INFO_LAST */
#include <Lionhead/LHLib/ver5.0/LHOrderedLinkedList.h> /* For LHOrderedLinkedList */

#include "GameThing.h"     /* For struct GameThing */
#include "PlaytimeDance.h" /* For class PlaytimeElement */

// Forward Declares

class Base;
class MultiMapFixed;
class Town;
class Villager;

class Playtime : public GameThing
{
public:
	PlaytimeElement                      Elements[PLAYTIME_INFO_LAST];
	LHOrderedLinkedList<PlaytimeElement> FunctionalElements;

	// Constructors

	// BW1W120 0066c350 BW1M119 inlined
	Playtime(Town* town);

	// Non-virtual methods

	// BW1W120 0066c4b0 BW1M119 inlined
	void Process();
	// BW1W120 0066c5c0 BW1M119 null
	void OnConvertUnstartedAbodesToPlanned();
	// BW1W120 0066c5e0 BW1M119 0111f6f0
	void AddStructure(MultiMapFixed* structure);
	// BW1W120 0066c610 BW1M119 0111f650
	void RemoveStructure(MultiMapFixed* structure);
	// BW1W120 0066c640 BW1M119 null
	bool32_t AddPlaytimeVillager(Villager* villager);
};

#endif /* BW1_DECOMP_PLAYTIME_INCLUDED_H */
