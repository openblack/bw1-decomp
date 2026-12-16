#include "RoutePlan.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetCell, LH3DIsland::IsWater */
#include <Lionhead/LH3DLib/development/LHPoint.h>    /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include <math.h> /* For sqrt */

#ifdef VERSION_BW1WCI
#include <string.h>

#define ISLE_ONE_PREFIX      "Isle01."
#define LAND_AVOID_TYPE_MASK 7
#define UNASSIGNED_ISLAND    31
#define MAX_ISLANDS          25

#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 38)
#endif

#define FLOOD_DIRECTIONS    4
#define DIRECTION_ROTATIONS 4

struct FloodPoint
{
	uint16_t x;
	uint16_t z;
};

static int DirectionX[FLOOD_DIRECTIONS] = {0, -1, -1, -1};
static int DirectionZ[FLOOD_DIRECTIONS] = {-1, -1, 0, 1};

static int Unused = 0;
static int DirectionIndex;
bool32_t   LandAvoidValid;
uint8_t    LandAvoid[LAND_MAP_SIZE][LAND_MAP_SIZE];

#ifdef VERSION_BW1WCI
static inline uint8_t WithIslandNumber(uint8_t cell, int island)
{
	return (cell & LAND_AVOID_TYPE_MASK) | (island << 3);
}

bool32_t IsBlockedOrEdge(int z, int x, uint8_t map[][LAND_MAP_SIZE])
{
	uint8_t type = map[z][x] & LAND_AVOID_TYPE_MASK;
	return type == LAND_AVOID_TYPE_BLOCKED || type == LAND_AVOID_TYPE_EDGE;
}
#endif

static inline uint8_t LandAvoidType(uint8_t cell)
{
#ifdef VERSION_BW1WCI
	return cell & LAND_AVOID_TYPE_MASK;
#else
	return cell;
#endif
}

static inline void SetLandAvoidType(uint8_t& cell, LAND_AVOID_TYPE type)
{
#ifdef VERSION_BW1WCI
	cell = (cell & (UNASSIGNED_ISLAND << 3)) | type;
#else
	cell = type;
#endif
}

void ReflectDirections()
{
	DirectionX[0] = -DirectionX[0];
	DirectionX[1] = -DirectionX[1];
	DirectionX[2] = -DirectionX[2];
	DirectionX[3] = -DirectionX[3];
}

void RotateDirections()
{
	int temp;
	temp = DirectionX[0];
	DirectionX[0] = DirectionZ[0];
	DirectionZ[0] = -temp;
	temp = DirectionX[1];
	DirectionX[1] = DirectionZ[1];
	DirectionZ[1] = -temp;
	temp = DirectionX[2];
	DirectionX[2] = DirectionZ[2];
	DirectionZ[2] = -temp;
	temp = DirectionX[3];
	DirectionX[3] = DirectionZ[3];
	DirectionZ[3] = -temp;
}

void NextDirections()
{
	if (DirectionIndex == DIRECTION_ROTATIONS - 1)
	{
		ReflectDirections();
	}
	else if (DirectionIndex == DIRECTION_ROTATIONS * 2 - 1)
	{
		ReflectDirections();
		DirectionIndex = 0;
	}
	else
	{
		RotateDirections();
	}
	DirectionIndex++;
}

void ValidateLandAvoid()
{
	if (LandAvoidValid)
	{
		return;
	}
	LandAvoidValid = true;

#ifdef VERSION_BW1WCI
	uint8_t* cells = reinterpret_cast<uint8_t*>(&LandAvoid);
#endif
	int startX = 0;
	int startZ = 0;
	for (int z = 0; z < LAND_MAP_SIZE; z++)
	{
		int      count = 0;
		bool32_t inRun = false;
		for (int x = 0; x < LAND_MAP_SIZE; x++)
		{
			LandCell* cell = LH3DIsland::GetCell(x, z);
			uint8_t   altitude00 = cell != NULL ? cell->altitude : 0;
			float     minHeight = altitude00 * LH3DIsland::g_height_unit;
			float     maxHeight = minHeight;
			float     height;

			cell = LH3DIsland::GetCell(x, z + 1);
			uint8_t altitude01 = cell != NULL ? cell->altitude : 0;
			height = altitude01 * LH3DIsland::g_height_unit;
			if (maxHeight <= height)
			{
				maxHeight = height;
			}
			if (minHeight >= height)
			{
				minHeight = height;
			}

			cell = LH3DIsland::GetCell(x + 1, z);
			uint8_t altitude10 = cell != NULL ? cell->altitude : 0;
			height = altitude10 * LH3DIsland::g_height_unit;
			if (maxHeight <= height)
			{
				maxHeight = height;
			}
			if (minHeight >= height)
			{
				minHeight = height;
			}

			cell = LH3DIsland::GetCell(x + 1, z + 1);
			uint8_t altitude11 = cell != NULL ? cell->altitude : 0;
			height = altitude11 * LH3DIsland::g_height_unit;
			if (maxHeight <= height)
			{
				maxHeight = height;
			}
			if (minHeight >= height)
			{
				minHeight = height;
			}

#ifdef VERSION_BW1WCI
			bool32_t submerged = altitude00 == 0 && altitude01 == 0 && altitude10 == 0 && altitude11 == 0;
			if (maxHeight - minHeight <= LAND_AVOID_MAX_HEIGHT_DIFFERENCE && !submerged)
#else
			if (maxHeight - minHeight <= LAND_AVOID_MAX_HEIGHT_DIFFERENCE &&
			    (altitude00 != 0 || altitude01 != 0 || altitude10 != 0 || altitude11 != 0))
#endif
			{
#ifdef VERSION_BW1WCI
				const int index = z * LAND_MAP_SIZE + x;
				cells[index] = (cells[index] & (UNASSIGNED_ISLAND << 3)) | LAND_AVOID_TYPE_UNREACHED;
				cells[index] = WithIslandNumber(cells[index], UNASSIGNED_ISLAND);
#else
				LandAvoid[z][x] = LAND_AVOID_TYPE_UNREACHED;
#endif
				count++;
				inRun = true;
			}
			else
			{
#ifdef VERSION_BW1WCI
				const int index = z * LAND_MAP_SIZE + x;
				cells[index] = (cells[index] & (UNASSIGNED_ISLAND << 3)) | LAND_AVOID_TYPE_EDGE;
				cells[index] =
					submerged ? WithIslandNumber(cells[index], 0) : WithIslandNumber(cells[index], UNASSIGNED_ISLAND);
#else
				LandAvoid[z][x] = LAND_AVOID_TYPE_EDGE;
#endif
				if (inRun)
				{
					if (count > 0)
					{
						startX = x - 1;
						startZ = z;
					}
					inRun = false;
					count = 0;
				}
			}
		}
	}

	FloodAnalyse(startX, startZ);

	uint8_t* avoid = reinterpret_cast<uint8_t*>(&LandAvoid);
	for (int cellZ = 0; cellZ < LAND_MAP_SIZE; cellZ++)
	{
		for (int cellX = 0; cellX < LAND_MAP_SIZE; cellX++)
		{
			if (LandAvoidType(*avoid) == LAND_AVOID_TYPE_CLEAR && LH3DIsland::IsWater(cellX, cellZ))
			{
				SetLandAvoidType(*avoid, LAND_AVOID_TYPE_WATER);
			}
			avoid++;
		}
	}
#ifdef VERSION_BW1WCI
	CreateMultiIsland();
#endif
}

void FloodAnalyse(int x, int z)
{
	if (x < 0 || x >= LAND_MAP_SIZE || z < 0 || z >= LAND_MAP_SIZE)
	{
		return;
	}
	uint8_t& start = LandAvoid[z][x];
	if (LandAvoidType(start) != LAND_AVOID_TYPE_UNREACHED)
	{
		return;
	}

	int offsetX[FLOOD_DIRECTIONS];
	int offsetZ[FLOOD_DIRECTIONS];
	offsetX[0] = -1;
	offsetZ[0] = 0;
	offsetX[1] = 0;
	offsetZ[1] = -1;
	offsetX[2] = 1;
	offsetZ[2] = 0;
	offsetX[3] = 0;
	offsetZ[3] = 1;

	SetLandAvoidType(start, LAND_AVOID_TYPE_FLOODING);
	FloodPoint* points = NEW(251) FloodPoint[LAND_MAP_SIZE * LAND_MAP_SIZE];
	points[0].x = x;
	points[0].z = z;
	int count = 1;
	while (count != 0)
	{
		uint8_t* current = &LandAvoid[points[0].z][points[0].x];
		for (int i = 0; i < FLOOD_DIRECTIONS; i++)
		{
			int cellX = offsetX[i] + points[0].x;
			int cellZ = offsetZ[i] + points[0].z;
			if (cellX >= 0 && cellX < LAND_MAP_SIZE && cellZ >= 0 && cellZ < LAND_MAP_SIZE)
			{
				uint8_t* avoid = &LandAvoid[cellZ][cellX];
				switch (LandAvoidType(*avoid))
				{
				case LAND_AVOID_TYPE_EDGE:
					SetLandAvoidType(*avoid, LAND_AVOID_TYPE_EDGE_REACHED);
					break;
				case LAND_AVOID_TYPE_UNREACHED: {
					FloodPoint* next = &points[count++];
					next->x = cellX;
					next->z = cellZ;
					SetLandAvoidType(*avoid, LAND_AVOID_TYPE_FLOODING);
					break;
				}
				}
			}
		}
		SetLandAvoidType(*current, LAND_AVOID_TYPE_CLEAR);
		count--;
		points[0] = points[count];
	}
	delete[] points;

	uint8_t* avoid = reinterpret_cast<uint8_t*>(&LandAvoid);
	for (int i = 0; i < LAND_MAP_SIZE * LAND_MAP_SIZE; i++, avoid++)
	{
		switch (LandAvoidType(*avoid))
		{
		case LAND_AVOID_TYPE_UNREACHED:
#ifdef VERSION_BW1WCI
			SetLandAvoidType(*avoid, LAND_AVOID_TYPE_CLEAR);
#else
			SetLandAvoidType(*avoid, LAND_AVOID_TYPE_BLOCKED);
#endif
			break;
		case LAND_AVOID_TYPE_EDGE:
			SetLandAvoidType(*avoid, LAND_AVOID_TYPE_BLOCKED);
			break;
		case LAND_AVOID_TYPE_EDGE_REACHED:
			SetLandAvoidType(*avoid, LAND_AVOID_TYPE_EDGE);
			break;
		}
	}

#ifdef VERSION_BW1WCI
	bool32_t changed = true;
	while (changed)
	{
		changed = false;
		avoid = reinterpret_cast<uint8_t*>(&LandAvoid);
		for (int row = 0; row < LAND_MAP_SIZE; row++)
		{
			for (int column = 0; column < LAND_MAP_SIZE; avoid++, column++)
			{
				if (LandAvoidType(*avoid) != LAND_AVOID_TYPE_BLOCKED || row == 0 || column == 0 ||
				    row >= LAND_MAP_MAX || column >= LAND_MAP_MAX)
				{
					continue;
				}
				if (!IsBlockedOrEdge(row - 1, column - 1, LandAvoid) || !IsBlockedOrEdge(row - 1, column, LandAvoid) ||
				    !IsBlockedOrEdge(row - 1, column + 1, LandAvoid) || !IsBlockedOrEdge(row, column - 1, LandAvoid) ||
				    !IsBlockedOrEdge(row, column + 1, LandAvoid) || !IsBlockedOrEdge(row + 1, column - 1, LandAvoid) ||
				    !IsBlockedOrEdge(row + 1, column, LandAvoid) || !IsBlockedOrEdge(row + 1, column + 1, LandAvoid))
				{
					SetLandAvoidType(*avoid, LAND_AVOID_TYPE_EDGE);
					changed = true;
				}
			}
		}
	}
#endif
}

float range_2d(LHPoint& a, LHPoint& b)
{
	float dx = b.x - a.x;
	float dz = b.z - a.z;
	return sqrt(dx * dx + dz * dz);
}

float range_2d(LHPoint& point)
{
	return sqrt(point.x * point.x + point.z * point.z);
}

bool32_t in_range_2d(LHPoint& a, LHPoint& b, float range)
{
	float dx = b.x - a.x;
	float dz = b.z - a.z;
	return dx * dx + dz * dz < range * range;
}

float sqr_range_2d(LHPoint& a, LHPoint& b)
{
	float dx = b.x - a.x;
	float dz = b.z - a.z;
	return dx * dx + dz * dz;
}

float sqr_range_2d(LHPoint& point)
{
	return point.x * point.x + point.z * point.z;
}

float y_of_vector_product_2d(LHPoint& a, LHPoint& b)
{
	return a.z * b.x - b.z * a.x;
}

float scalar_product_2d(LHPoint& a, LHPoint& b)
{
	return a.z * b.z + a.x * b.x;
}

#ifdef VERSION_BW1WCI
static inline int IslandNumber(uint8_t cell)
{
	return cell >> 3;
}

bool32_t HasIslandNeighbour(int z, int x, int island)
{
	if (z > 1 && IslandNumber(LandAvoid[z - 1][x]) == island)
	{
		return true;
	}
	if (x > 1 && IslandNumber(LandAvoid[z][x - 1]) == island)
	{
		return true;
	}
	if (z < LAND_MAP_MAX && IslandNumber(LandAvoid[z + 1][x]) == island)
	{
		return true;
	}
	if (x < LAND_MAP_MAX && IslandNumber(LandAvoid[z][x + 1]) == island)
	{
		return true;
	}
	return false;
}

void FillIsland(int z, int x, int island)
{
	uint8_t*  cells = reinterpret_cast<uint8_t*>(&LandAvoid);
	const int seed = z * LAND_MAP_SIZE + x;
	int       islandSize = 1;
	cells[seed] = WithIslandNumber(cells[seed], island);
	bool32_t changed = true;
	while (changed)
	{
		changed = false;
		for (int row = 0; row < LAND_MAP_SIZE; row++)
		{
			for (int column = 0; column < LAND_MAP_SIZE; column++)
			{
				const int index = row * LAND_MAP_SIZE + column;
				if ((cells[index] & (UNASSIGNED_ISLAND << 3)) == (UNASSIGNED_ISLAND << 3) &&
				    HasIslandNeighbour(row, column, island))
				{
					islandSize++;
					cells[index] = WithIslandNumber(cells[index], island);
					changed = true;
				}
			}
		}
	}
}

void CreateMultiIsland()
{
	int          island = 0;
	bool32_t     found = true;
	const char*  name = LH3DIsland::g_name_mnt_to_load;
	const size_t length = strlen(name);
	const size_t prefixLength = sizeof(ISLE_ONE_PREFIX) - 1;
	const size_t lndExtensionLength = 3;
	const size_t fileNameLength = prefixLength + lndExtensionLength;
	if (strncmp(name + length - fileNameLength, ISLE_ONE_PREFIX, prefixLength) == 0)
	{
		LandAvoid[260][328] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[261][327] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[263][327] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[262][327] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[261][328] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[260][329] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[263][326] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[264][326] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[265][326] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[266][326] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[267][326] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[255][331] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[255][332] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[255][333] &= LAND_AVOID_TYPE_MASK;
		LandAvoid[255][334] &= LAND_AVOID_TYPE_MASK;
	}

	const uint8_t* cells = reinterpret_cast<const uint8_t*>(&LandAvoid);
	while (found)
	{
		island++;
		int index = 0;
		while (index < LAND_MAP_SIZE * LAND_MAP_SIZE &&
		       (cells[index] & (UNASSIGNED_ISLAND << 3)) != (UNASSIGNED_ISLAND << 3))
		{
			index++;
		}
		if (index == LAND_MAP_SIZE * LAND_MAP_SIZE)
		{
			found = false;
		}
		else
		{
			FillIsland(index / LAND_MAP_SIZE, index & LAND_MAP_MAX, island);
		}
		if (island == MAX_ISLANDS)
		{
			break;
		}
	}
}
#endif
