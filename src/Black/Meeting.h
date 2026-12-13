#ifndef BW1_DECOMP_MEETING_INCLUDED_H
#define BW1_DECOMP_MEETING_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "GameThingWithPos.h" /* For struct GameThingWithPos */
#include "LHPTR.h"            /* For LHPTR */

// Forward Declares

class Base;
class Dance;
class GPlayer;
class GameThing;
class Town;

class Meeting : public GameThingWithPos
{
public:
	uint8_t      field_0x28[0xc];
	Town*        town;  /* 0x34 */
	LHPTR<Dance> dance; /* 0x38 */
	Meeting*     next;

	// Override methods

	// BW1W120 00606160 BW1M119 inlined
	virtual ~Meeting();
	// BW1W120 00606180 BW1M119 inlined
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00606230 BW1M119 inlined
	virtual GPlayer* GetPlayer();
	// BW1W120 00606150 BW1M119 inlined
	virtual void RemoveDance();
	// BW1W120 00606140 BW1M119 inlined
	virtual Town* GetTown();
};

#endif /* BW1_DECOMP_MEETING_INCLUDED_H */
