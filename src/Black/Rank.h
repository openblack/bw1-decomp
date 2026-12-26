#ifndef BW1_DECOMP_RANK_INCLUDED_H
#define BW1_DECOMP_RANK_INCLUDED_H

#include <assert.h>    /* For static_assert */
#include <stdint.h>    /* For uint16_t, uint32_t */
#include <re_common.h> /* For bool32_t */

#include <chlasm/Enum.h> /* For enum LIVING_STATES */

#include "Base.h"      /* For struct Base */
#include "LHPTR.h"     /* For class LHPTR */
#include "MapCoords.h" /* For struct MapCoords */

// Forward Declares

class GRankInfo;
class GSquadInfo;
class MobileWallHug;

class Rank : public Base
{
public:
	LHPTR<MobileWallHug> Mobile;
	LHPTR<Rank>          Leader;
	uint32_t             InfoIndex;
	uint32_t             Distance;
	uint16_t             Angle;
	uint32_t             SquadIndex;

	// Static data

	// BW1W120 00d4f5b0 BW1M119 null
	static bool32_t CreateRanks;
	// BW1W120 00d4f5b4 BW1M119 null
	static uint32_t SquadSize;
	// BW1W120 00d4f5b8 BW1M119 null
	static Rank* SquadLeader;
	// BW1W120 00d4f5bc BW1M119 null
	static GSquadInfo* SquadInfo;

	// Override methods

	// BW1W120 006e0b80 BW1M119 null
	virtual ~Rank() {}

	// Constructors

	// BW1W120 006e0ac0 BW1M119 null
	Rank(uint32_t info_index, MobileWallHug* mobile, uint32_t angle, uint32_t distance, Rank* leader,
	     bool32_t move_to_pos);

	// Static methods

	// BW1W120 006e08b0 BW1M119 null
	static bool32_t StartSquad(uint32_t squad_index, bool32_t create_ranks);
	// BW1W120 006e08e0 BW1M119 null
	static Rank* AddToSquad(MobileWallHug* mobile, Rank* rank);
	// BW1W120 006e0ab0 BW1M119 null
	static bool32_t EndSquad();

	// Non-virtual methods

	// BW1W120 006e0890 BW1M119 null
	GRankInfo* GetInfo();
	// BW1W120 006e0bb0 BW1M119 null
	void Init(uint32_t angle, uint32_t distance, Rank* leader);
	// BW1W120 006e0be0 BW1M119 null
	LIVING_STATES Process();
	// BW1W120 006e0c30 BW1M119 null
	int MoveToPos();
	// BW1W120 006e0c90 BW1M119 null
	bool32_t FaceLeaderDirection();
	// BW1W120 006e0cb0 BW1M119 null
	MapCoords GetPos();
	// BW1W120 006e0d20 BW1M119 null
	bool32_t IsInPos();
};

static_assert(sizeof(Rank) == 0x20, "Data type is of wrong size");

#endif /* BW1_DECOMP_RANK_INCLUDED_H */
