#ifndef BW1_DECOMP_WALLHUG_INCLUDED_H
#define BW1_DECOMP_WALLHUG_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For int8_t, uint16_t */

#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For LHSinTable */
#include <re_common.h>                             /* For bool32_t */

#include "MapCoords.h" /* For enum COLLIDE_TYPE, struct MapCoords */

#define WALLHUG_MAX_STEPS 150

enum WALLHUG_DIRECTION
{
	WALLHUG_DIRECTION_NONE = -1,
	WALLHUG_DIRECTION_EAST = 0,
	WALLHUG_DIRECTION_NORTH = 1,
	WALLHUG_DIRECTION_WEST = 2,
	WALLHUG_DIRECTION_SOUTH = 3,
	WALLHUG_DIRECTION_ALONG_WALL = 5,
};

enum WALLHUG_TURN
{
	WALLHUG_TURN_NONE = -1,
	WALLHUG_TURN_LEFT = 0,
	WALLHUG_TURN_RIGHT = 1,
};

enum WALLHUG_DIRECTION_OFFSET
{
	WALLHUG_DIRECTION_OFFSET_LEFT = 1,
	WALLHUG_DIRECTION_OFFSET_RIGHT = 3,
};

enum WALLHUG_RESULT
{
	WALLHUG_RESULT_FAILED = 0,
	WALLHUG_RESULT_MOVED = 1,
	WALLHUG_RESULT_COLLIDED = 8,
	WALLHUG_RESULT_LEFT_WALL = 9,
};

class Wallhug
{
public:
	int8_t   Turn; /* 0x0 */
	int8_t   Direction;
	uint16_t Distance;

	// BW1W120 007706b0 BW1M119 null
	static bool32_t CanReach(const MapCoords& from, const MapCoords& to, void (*callback)(MapCoords&),
	                         COLLIDE_TYPE type, unsigned long max_distance, unsigned long* distance);
	// BW1W120 00770880 BW1M119 null
	static int MoveBy(MapCoords& pos, long dx, long dz, int& direction, COLLIDE_TYPE type);
	// Inliner IL size: 28
	// BW1W120 inlined BW1M119 null
	static long GetXByAngle(uint16_t angle)
	{
		return ((MAP_COORDS_UNITS_PER_BLOCK >> 4) * LHSinTable[angle + LH_SIN_TABLE_COSINE_OFFSET]) >> 12;
	}
	// Inliner IL size: 26
	// BW1W120 inlined BW1M119 null
	static long GetZByAngle(uint16_t angle) { return ((MAP_COORDS_UNITS_PER_BLOCK >> 4) * LHSinTable[angle]) >> 12; }

	// BW1W120 007700b0 BW1M119 null
	bool32_t Start(const MapCoords& pos, const MapCoords& dest, int direction, COLLIDE_TYPE type);
	// BW1W120 00770140 BW1M119 null
	int FindBestTurn(long x, long z, long dest_x, long dest_z, int direction, COLLIDE_TYPE type);
	// BW1W120 007702b0 BW1M119 null
	int Step(long& x, long& z, long dest_x, long dest_z, COLLIDE_TYPE type);
	// BW1W120 007702e0 BW1M119 null
	bool32_t HasChangedBlock(const MapCoords& from, const MapCoords& to);
	// BW1W120 00770300 BW1M119 null
	void GetBlockCentre(long x, long z, const MapCoords& pos, MapCoords& centre);
	// BW1W120 00770330 BW1M119 null
	int Step(const MapCoords& pos, const MapCoords& dest, MapCoords& next, COLLIDE_TYPE type);
	// BW1W120 007703b0 BW1M119 null
	int Step(long& x, long& z, long dest_x, long dest_z, int8_t& direction, uint16_t& distance, int turn,
	         COLLIDE_TYPE type);
	// BW1W120 00770530 BW1M119 null
	int MoveTowards(MapCoords& pos, const MapCoords& dest, MapCoords& next, long dx, long dz, bool32_t& hugging,
	                int& direction, COLLIDE_TYPE type);
};

static_assert(sizeof(Wallhug) == 0x4, "Wallhug size is incorrect");

#endif /* BW1_DECOMP_WALLHUG_INCLUDED_H */
