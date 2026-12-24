#include "Wallhug.h"

#include <stdlib.h> /* For abs */

#include "Game.h"
#include "Rand.h"
#include "Utils.h"

bool32_t Wallhug::Start(const MapCoords& pos, const MapCoords& dest, int direction, COLLIDE_TYPE type)
{
	long x = (uint32_t)pos.WholeX() / MAP_COORDS_UNITS_PER_BLOCK;
	long z = (uint32_t)pos.WholeZ() / MAP_COORDS_UNITS_PER_BLOCK;
	long destX = (uint32_t)dest.WholeX() / MAP_COORDS_UNITS_PER_BLOCK;
	long destZ = (uint32_t)dest.WholeZ() / MAP_COORDS_UNITS_PER_BLOCK;
	int  turn = FindBestTurn(x, z, destX, destZ, direction, type);
	if (turn == WALLHUG_TURN_NONE)
	{
		return false;
	}
	Turn = turn;
	Distance =
		GUtils::XZWholeMapDistance(x + MapXZDirections[direction].x, z + MapXZDirections[direction].z, destX, destZ);
	Direction = direction;
	return true;
}

int Wallhug::FindBestTurn(long x, long z, long dest_x, long dest_z, int direction, COLLIDE_TYPE type)
{
	int8_t   leftDirection = direction;
	long     leftX = x;
	long     leftZ = z;
	uint16_t leftDistance =
		GUtils::XZWholeMapDistance(x + MapXZDirections[direction].x, z + MapXZDirections[direction].z, dest_x, dest_z);
	long     rightX = x;
	long     rightZ = z;
	int8_t   rightDirection = direction;
	uint16_t rightDistance = leftDistance;
	for (int i = 0; i < WALLHUG_MAX_STEPS; i++)
	{
		int result = Step(leftX, leftZ, dest_x, dest_z, leftDirection, leftDistance, WALLHUG_TURN_LEFT, type);
		if (result != WALLHUG_RESULT_MOVED)
		{
			return result != WALLHUG_RESULT_FAILED ? WALLHUG_TURN_LEFT : WALLHUG_TURN_NONE;
		}
		if (leftX == dest_x && leftZ == dest_z)
		{
			return WALLHUG_TURN_LEFT;
		}
		result = Step(rightX, rightZ, dest_x, dest_z, rightDirection, rightDistance, WALLHUG_TURN_RIGHT, type);
		if (result != WALLHUG_RESULT_MOVED)
		{
			return result != WALLHUG_RESULT_FAILED ? WALLHUG_TURN_RIGHT : WALLHUG_TURN_NONE;
		}
		if (rightX == dest_x && rightZ == dest_z)
		{
			return WALLHUG_TURN_RIGHT;
		}
	}
	long left = GUtils::XZWholeMapDistance(leftX, leftZ, dest_x, dest_z);
	long right = GUtils::XZWholeMapDistance(rightX, rightZ, dest_x, dest_z);
	if (left < right)
	{
		return WALLHUG_TURN_LEFT;
	}
	if (left > right)
	{
		return WALLHUG_TURN_RIGHT;
	}
	return GAME_RAND(109, 2);
}

int Wallhug::Step(long& x, long& z, long dest_x, long dest_z, COLLIDE_TYPE type)
{
	return Step(x, z, dest_x, dest_z, Direction, Distance, Turn, type);
}

bool32_t Wallhug::HasChangedBlock(const MapCoords& from, const MapCoords& to)
{
	return !to.IsEqual(from, MapCoords::GetGlobalCollideStep());
}

void Wallhug::GetBlockCentre(long x, long z, const MapCoords& pos, MapCoords& centre)
{
	centre.SetWholeX(x * MAP_COORDS_UNITS_PER_BLOCK + MAP_COORDS_UNITS_PER_BLOCK / 2);
	centre.SetWholeZ(z * MAP_COORDS_UNITS_PER_BLOCK + MAP_COORDS_UNITS_PER_BLOCK / 2);
}

int Wallhug::Step(const MapCoords& pos, const MapCoords& dest, MapCoords& next, COLLIDE_TYPE type)
{
	long          x = (uint32_t)pos.WholeX() / MAP_COORDS_UNITS_PER_BLOCK;
	long          z = (uint32_t)pos.WholeZ() / MAP_COORDS_UNITS_PER_BLOCK;
	unsigned long destX = dest.WholeX();
	unsigned long destZ = dest.WholeZ();
	int result = Step(x, z, destX / MAP_COORDS_UNITS_PER_BLOCK, destZ / MAP_COORDS_UNITS_PER_BLOCK, Direction, Distance,
	                  Turn, type);
	if (result != WALLHUG_RESULT_FAILED)
	{
		GetBlockCentre(x, z, pos, next);
	}
	return result;
}

int Wallhug::Step(long& x, long& z, long dest_x, long dest_z, int8_t& direction, uint16_t& distance, int turn,
                  COLLIDE_TYPE type)
{
	int away;
	int back;
	if (turn)
	{
		away = WALLHUG_DIRECTION_OFFSET_RIGHT;
		back = WALLHUG_DIRECTION_OFFSET_LEFT;
	}
	else
	{
		away = WALLHUG_DIRECTION_OFFSET_LEFT;
		back = WALLHUG_DIRECTION_OFFSET_RIGHT;
	}
	int tryDirection = direction;
	int i;
	for (i = 0; i < MAP_XZ_DIRECTION_COUNT; i++, tryDirection = (tryDirection + away) & (MAP_XZ_DIRECTION_COUNT - 1))
	{
		long  nextX = MapXZDirections[tryDirection].x + x;
		long  nextZ = MapXZDirections[tryDirection].z + z;
		GMap& map = GGame::g_game->map;
		if (map.InBounds(nextX, nextZ) && !map.ToMap(nextX, nextZ)->Collide(type))
		{
			direction = (tryDirection + back) & (MAP_XZ_DIRECTION_COUNT - 1);
			long nextDistance = GUtils::XZWholeMapDistance(nextX, nextZ, dest_x, dest_z);
			if (nextDistance < distance)
			{
				int directionX = x < dest_x   ? WALLHUG_DIRECTION_EAST
				                 : x > dest_x ? WALLHUG_DIRECTION_WEST
				                              : WALLHUG_DIRECTION_NONE;
				int directionZ = z < dest_z   ? WALLHUG_DIRECTION_NORTH
				                 : z > dest_z ? WALLHUG_DIRECTION_SOUTH
				                              : WALLHUG_DIRECTION_NONE;
				if (direction != directionX && direction != directionZ)
				{
					return WALLHUG_RESULT_LEFT_WALL;
				}
				distance = nextDistance;
			}
			x = nextX;
			z = nextZ;
			break;
		}
	}
	return i != MAP_XZ_DIRECTION_COUNT;
}

int Wallhug::MoveTowards(MapCoords& pos, const MapCoords& dest, MapCoords& next, long dx, long dz, bool32_t& hugging,
                         int& direction, COLLIDE_TYPE type)
{
	if (hugging)
	{
		MapCoords moved(pos.WholeX() + dx, pos.WholeZ() + dz, pos.GetAltitude());
		if (!moved.InBounds())
		{
			return WALLHUG_RESULT_FAILED;
		}
		if (HasChangedBlock(pos, moved))
		{
			int result = Step(moved, dest, next, type);
			if (result != WALLHUG_RESULT_MOVED)
			{
				if (result == WALLHUG_RESULT_FAILED)
				{
					return WALLHUG_RESULT_FAILED;
				}
				hugging = false;
			}
			direction = WALLHUG_DIRECTION_ALONG_WALL;
			pos = moved;
			return WALLHUG_RESULT_MOVED;
		}
		direction = WALLHUG_DIRECTION_NONE;
		pos = moved;
		return WALLHUG_RESULT_MOVED;
	}
	if (MoveBy(pos, dx, dz, direction, type) == WALLHUG_RESULT_COLLIDED)
	{
		if (!Start(pos, dest, direction, type))
		{
			return WALLHUG_RESULT_FAILED;
		}
		int result = Step(pos, dest, next, type);
		if (result != WALLHUG_RESULT_MOVED)
		{
			if (result == WALLHUG_RESULT_FAILED)
			{
				return WALLHUG_RESULT_FAILED;
			}
		}
		else
		{
			direction = WALLHUG_DIRECTION_ALONG_WALL;
			hugging = true;
		}
	}
	return WALLHUG_RESULT_MOVED;
}

bool32_t Wallhug::CanReach(const MapCoords& from, const MapCoords& to, void (*callback)(MapCoords&), COLLIDE_TYPE type,
                           unsigned long max_distance, unsigned long* distance)
{
	MapCoords previous;
	MapCoords pos;
	MapCoords next;
	Wallhug   hug;
	int       direction;
	if (from.Collide(type) || to.Collide(type))
	{
		return false;
	}
	previous = from;
	pos = from;
	uint16_t      angle = GUtils::GetAngleFromXZ(previous.WholeX(), previous.WholeZ(), to.WholeX(), to.WholeZ());
	long          dx = GetXByAngle(angle);
	long          dz = GetZByAngle(angle);
	bool32_t      hugging = false;
	unsigned long travelled = 0;
	while (travelled < max_distance)
	{
		if (previous.IsEqual(to, MapCoords::GetGlobalCollideStep()))
		{
			if (distance != NULL)
			{
				*distance = travelled;
			}
			return true;
		}
		if (!hug.MoveTowards(pos, to, next, dx, dz, hugging, direction, type))
		{
			return false;
		}
		if (direction != WALLHUG_DIRECTION_NONE)
		{
			if (direction == WALLHUG_DIRECTION_ALONG_WALL)
			{
				angle = GUtils::GetAngleFromXZ(pos.WholeX(), pos.WholeZ(), next.WholeX(), next.WholeZ());
			}
			else
			{
				angle = GUtils::GetAngleFromXZ(pos.WholeX(), pos.WholeZ(), to.WholeX(), to.WholeZ());
			}
			if (callback != NULL)
			{
				callback(pos);
			}
			dx = GetXByAngle(angle);
			dz = GetZByAngle(angle);
		}
		travelled += GUtils::FastDistance(previous, pos);
		previous = pos;
	}
	return false;
}

int Wallhug::MoveBy(MapCoords& pos, long dx, long dz, int& direction, COLLIDE_TYPE type)
{
	unsigned long step = pos.GetCollideStep();
	MapCoords     next(pos.WholeX() + dx, pos.WholeZ() + dz, pos.GetAltitude());
	MapCoords     edge = pos;
	if (next.WholeX() / step != pos.WholeX() / step)
	{
		if (next.WholeZ() / step != pos.WholeZ() / step)
		{
			if (abs(dz) > abs(dx))
			{
				edge.AddToWholeZ(dz);
				edge.SetWholeX(edge.WholeX() - (edge.WholeX() % step));
				if (dx > 0)
				{
					edge.AddToWholeX(step - 1);
				}
				if (!edge.Collide(type))
				{
					direction = dx > 0 ? WALLHUG_DIRECTION_EAST : WALLHUG_DIRECTION_WEST;
				}
				else
				{
					direction = dz > 0 ? WALLHUG_DIRECTION_NORTH : WALLHUG_DIRECTION_SOUTH;
					return WALLHUG_RESULT_COLLIDED;
				}
			}
			else
			{
				edge.AddToWholeX(dx);
				edge.SetWholeZ(edge.WholeZ() - (pos.WholeZ() % step));
				if (dz > 0)
				{
					edge.AddToWholeZ(step - 1);
				}
				if (!edge.Collide(type))
				{
					direction = dz > 0 ? WALLHUG_DIRECTION_NORTH : WALLHUG_DIRECTION_SOUTH;
				}
				else
				{
					direction = dx > 0 ? WALLHUG_DIRECTION_EAST : WALLHUG_DIRECTION_WEST;
					return WALLHUG_RESULT_COLLIDED;
				}
			}
		}
		else
		{
			direction = dx > 0 ? WALLHUG_DIRECTION_EAST : WALLHUG_DIRECTION_WEST;
		}
	}
	else if (next.WholeZ() / step != pos.WholeZ() / step)
	{
		direction = dz > 0 ? WALLHUG_DIRECTION_NORTH : WALLHUG_DIRECTION_SOUTH;
	}
	else
	{
		direction = WALLHUG_DIRECTION_NONE;
	}
	pos = next;
	return WALLHUG_RESULT_MOVED;
}
