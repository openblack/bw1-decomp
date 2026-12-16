#ifndef BW1_DECOMP_TOWN_CREATURE_INFO_INCLUDED_H
#define BW1_DECOMP_TOWN_CREATURE_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "BaseInfo.h"         /* For struct GBaseInfo */
#include "GameThingWithPos.h" /* For enum TOWN_ATTITUDE_TO_CREATURE */

#define TOWN_ATTITUDE_SEARCH_RADIUS 10.0f

class Creature;

class TownCreatureInfo : public GBaseInfo
{
public:
	Creature*                 AboutCreature; /* 0x10 */
	TOWN_ATTITUDE_TO_CREATURE Attitude;      /* 0x14 */
	uint32_t                  AttitudeTurn;
	uint32_t                  LastResetTurn;

	// BW1W120 inlined BW1M119 inlined
	TownCreatureInfo(Creature* creature, uint32_t turn);

	// BW1W120 007437c0 BW1M119 015623e0
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count);
};
static_assert(sizeof(TownCreatureInfo) == 0x20, "Data type is of wrong size");

#endif /* BW1_DECOMP_TOWN_CREATURE_INFO_INCLUDED_H */
