#ifndef BW1_DECOMP_MEETING_INCLUDED_H
#define BW1_DECOMP_MEETING_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>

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
	enum MEETING_STATE
	{
		MEETING_STATE_ACTIVE,
		MEETING_STATE_FINISHED
	};
	enum PROCESS_RESULT
	{
		PROCESS_RESULT_CONTINUE = 1,
		PROCESS_RESULT_DELETED = 3
	};

	uint8_t             State;
	uint32_t            StartTurn;
	uint32_t            Duration;
	LHPTR<Town>         HomeTown;
	LHPTR<Dance>        CurrentDance;
	LHListNode<Meeting> next;

	// BW1W120 00606050 BW1M119 null
	Meeting(bool32_t create_dance, uint8_t dance_type, const MapCoords& pos, Town* town, uint32_t duration);
	// BW1W120 006061f0 BW1M119 null
	uint32_t Process();
	void     SetToZero();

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
