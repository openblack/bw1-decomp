#ifndef BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_DEFENCE_INCLUDED_H
#define BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_DEFENCE_INCLUDED_H

#include <assert.h> /* For static_assert */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For LHLinkedList */
#include <re_common.h>                          /* For bool32_t */

#include "MapCoords.h" /* For struct LH3DMapCoords, struct MapCoords */

// Forward Declares

class Town;

enum RANDOM_BUILDING_PLACEMENT_DEFENCE_STATE
{
	RANDOM_BUILDING_PLACEMENT_DEFENCE_STATE_HIGH_GROUND = 0,
	RANDOM_BUILDING_PLACEMENT_DEFENCE_STATE_LOW_GROUND = 1,
	RANDOM_BUILDING_PLACEMENT_DEFENCE_STATE_CHECK_POSITIONS = 2,
};

class RandomBuildingPlacementDefence
{
public:
	// BW1W120 00d4f5a0
	static LHLinkedList<RandomBuildingPlacementDefence*> Defences;

	RANDOM_BUILDING_PLACEMENT_DEFENCE_STATE State; /* 0x0 */
	MapCoords                               field_0x4;
	float                                   TownAltitude; /* 0x10 */
	float                                   Radius;       /* 0x14 */
	MapCoords                               LowGroundPos; /* 0x18 */
	MapCoords                               TownEdgePos;  /* 0x24 */
	Town*                                   DefendedTown; /* 0x30 */

#ifndef VERSION_BW1W100
	// BW1W120 006e0120 BW1M119 null
	static void ProcessAll();
	// BW1W120 006e0160 BW1M119 null
	static void Create(Town* town, float radius);

	// BW1W120 006e0490 BW1M119 null
	void Process();
	// BW1W120 006e04c0 BW1M119 null
	void FindLevelCirclePoints(bool32_t);
	// BW1W120 006e06a0 BW1M119 null
	void CheckPositions();
#endif
};

static_assert(sizeof(RandomBuildingPlacementDefence) == 0x34, "Data type is of wrong size");

#endif /* BW1_DECOMP_RANDOM_BUILDING_PLACEMENT_DEFENCE_INCLUDED_H */
