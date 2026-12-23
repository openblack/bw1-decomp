#include "RoutePlan.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetCell, LH3DIsland::IsWater */
#include <Lionhead/LH3DLib/development/LHPoint.h>    /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include <math.h> /* For sqrt */
#include <windows.h>

#ifdef VERSION_BW1WCI
#include <string.h>

#define ISLE_ONE_PREFIX "Isle01."

#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 38)
#endif

#define FLOOD_DIRECTIONS    4
#define DIRECTION_ROTATIONS 4

#ifdef VERSION_BW1WCI
// BW1WCI 006fc5c0 BW1MCI119 null
bool32_t IsBlockedOrEdge(int z, int x, LandAvoidCell* map);
// BW1WCI 006fcf40 BW1MCI119 inlined
bool32_t HasIslandNeighbour(int z, int x, int island);
#endif

struct FloodPoint
{
	uint16_t X;
	uint16_t Z;
};

static int DirectionX[FLOOD_DIRECTIONS] = {0, -1, -1, -1};
static int DirectionZ[FLOOD_DIRECTIONS] = {-1, -1, 0, 1};

static int    Unused = 0;
static int    DirectionIndex;
bool32_t      LandAvoidValid;
LandAvoidCell LandAvoid[LAND_MAP_SIZE * LAND_MAP_SIZE];

#ifdef VERSION_BW1WCI
bool32_t IsBlockedOrEdge(int z, int x, LandAvoidCell* map)
{
	const uint8_t type = map[z * LAND_MAP_SIZE + x].Type;
	return type == LAND_AVOID_TYPE_BLOCKED || type == LAND_AVOID_TYPE_EDGE;
}
#endif

void ReflectDirections()
{
	DirectionX[0] = -DirectionX[0];
	DirectionX[1] = -DirectionX[1];
	DirectionX[2] = -DirectionX[2];
	DirectionX[3] = -DirectionX[3];
}

void RotateDirections()
{
	int oldX = DirectionX[0];
	DirectionX[0] = DirectionZ[0];
	DirectionZ[0] = -oldX;
	oldX = DirectionX[1];
	DirectionX[1] = DirectionZ[1];
	DirectionZ[1] = -oldX;
	oldX = DirectionX[2];
	DirectionX[2] = DirectionZ[2];
	DirectionZ[2] = -oldX;
	oldX = DirectionX[3];
	DirectionX[3] = DirectionZ[3];
	DirectionZ[3] = -oldX;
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

	int floodSeedX = 0;
	int floodSeedZ = 0;
	for (int z = 0; z < LAND_MAP_SIZE; z++)
	{
		int      runLength = 0;
		bool32_t inWalkableRun = false;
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
			maxHeight = max(maxHeight, height);
			minHeight = min(minHeight, height);

			cell = LH3DIsland::GetCell(x + 1, z);
			uint8_t altitude10 = cell != NULL ? cell->altitude : 0;
			height = altitude10 * LH3DIsland::g_height_unit;
			maxHeight = max(maxHeight, height);
			minHeight = min(minHeight, height);

			cell = LH3DIsland::GetCell(x + 1, z + 1);
			uint8_t altitude11 = cell != NULL ? cell->altitude : 0;
			height = altitude11 * LH3DIsland::g_height_unit;
			maxHeight = max(maxHeight, height);
			minHeight = min(minHeight, height);

#ifdef VERSION_BW1WCI
			bool32_t submerged = altitude00 == 0 && altitude01 == 0 && altitude10 == 0 && altitude11 == 0;
			if (maxHeight - minHeight <= LAND_AVOID_MAX_HEIGHT_DIFFERENCE && !submerged)
#else
			if (maxHeight - minHeight <= LAND_AVOID_MAX_HEIGHT_DIFFERENCE &&
			    (altitude00 != 0 || altitude01 != 0 || altitude10 != 0 || altitude11 != 0))
#endif
			{
				const int index = z * LAND_MAP_SIZE + x;
				LandAvoid[index].Type = LAND_AVOID_TYPE_UNREACHED;
#ifdef VERSION_BW1WCI
				LandAvoid[index].Island = LAND_AVOID_UNASSIGNED_ISLAND;
#endif
				runLength++;
				inWalkableRun = true;
				continue;
			}

			const int index = z * LAND_MAP_SIZE + x;
			LandAvoid[index].Type = LAND_AVOID_TYPE_EDGE;
#ifdef VERSION_BW1WCI
			if (submerged)
			{
				LandAvoid[index].Island = 0;
			}
			else
			{
				LandAvoid[index].Island = LAND_AVOID_UNASSIGNED_ISLAND;
			}
#endif
			if (inWalkableRun)
			{
				if (runLength > 0)
				{
					floodSeedX = x - 1;
					floodSeedZ = z;
				}
				inWalkableRun = false;
				runLength = 0;
			}
		}
	}

	FloodAnalyse(floodSeedX, floodSeedZ);

	LandAvoidCell* avoidCell = LandAvoid;
	for (int cellZ = 0; cellZ < LAND_MAP_SIZE; cellZ++)
	{
		for (int cellX = 0; cellX < LAND_MAP_SIZE; cellX++)
		{
			if (avoidCell->Type == LAND_AVOID_TYPE_CLEAR && LH3DIsland::IsWater(cellX, cellZ))
			{
				avoidCell->Type = LAND_AVOID_TYPE_WATER;
			}
			avoidCell++;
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
	LandAvoidCell& start = LandAvoid[z * LAND_MAP_SIZE + x];
	if (start.Type != LAND_AVOID_TYPE_UNREACHED)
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

	start.Type = LAND_AVOID_TYPE_FLOODING;
	FloodPoint* pending = NEW(251) FloodPoint[LAND_MAP_SIZE * LAND_MAP_SIZE];
	pending[0].X = x;
	pending[0].Z = z;
	int pendingCount = 1;
	while (pendingCount != 0)
	{
		LandAvoidCell* currentCell = &LandAvoid[pending[0].Z * LAND_MAP_SIZE + pending[0].X];
		for (int i = 0; i < FLOOD_DIRECTIONS; i++)
		{
			int neighbourX = offsetX[i] + pending[0].X;
			int neighbourZ = offsetZ[i] + pending[0].Z;
			if (neighbourX < 0 || neighbourX >= LAND_MAP_SIZE || neighbourZ < 0 || neighbourZ >= LAND_MAP_SIZE)
			{
				continue;
			}

			LandAvoidCell* neighbour = &LandAvoid[neighbourZ * LAND_MAP_SIZE + neighbourX];
			switch (neighbour->Type)
			{
			case LAND_AVOID_TYPE_EDGE:
				neighbour->Type = LAND_AVOID_TYPE_EDGE_REACHED;
				break;
			case LAND_AVOID_TYPE_UNREACHED: {
				FloodPoint* nextPoint = &pending[pendingCount++];
				nextPoint->X = neighbourX;
				nextPoint->Z = neighbourZ;
				neighbour->Type = LAND_AVOID_TYPE_FLOODING;
				break;
			}
			}
		}
		currentCell->Type = LAND_AVOID_TYPE_CLEAR;
		pendingCount--;
		pending[0] = pending[pendingCount];
	}
	delete[] pending;

	LandAvoidCell* cell = LandAvoid;
	for (int i = 0; i < LAND_MAP_SIZE * LAND_MAP_SIZE; i++, cell++)
	{
		switch (cell->Type)
		{
		case LAND_AVOID_TYPE_UNREACHED:
#ifdef VERSION_BW1WCI
			cell->Type = LAND_AVOID_TYPE_CLEAR;
#else
			cell->Type = LAND_AVOID_TYPE_BLOCKED;
#endif
			break;
		case LAND_AVOID_TYPE_EDGE:
			cell->Type = LAND_AVOID_TYPE_BLOCKED;
			break;
		case LAND_AVOID_TYPE_EDGE_REACHED:
			cell->Type = LAND_AVOID_TYPE_EDGE;
			break;
		}
	}

#ifdef VERSION_BW1WCI
	bool32_t edgeAdded = true;
	while (edgeAdded)
	{
		edgeAdded = false;
		cell = LandAvoid;
		for (int row = 0; row < LAND_MAP_SIZE; row++)
		{
			for (int column = 0; column < LAND_MAP_SIZE; cell++, column++)
			{
				if (cell->Type != LAND_AVOID_TYPE_BLOCKED || row == 0 || column == 0 || row >= LAND_MAP_MAX ||
				    column >= LAND_MAP_MAX)
				{
					continue;
				}
				const bool32_t surroundedByBlockedOrEdge =
					IsBlockedOrEdge(row - 1, column - 1, LandAvoid) && IsBlockedOrEdge(row - 1, column, LandAvoid) &&
					IsBlockedOrEdge(row - 1, column + 1, LandAvoid) && IsBlockedOrEdge(row, column - 1, LandAvoid) &&
					IsBlockedOrEdge(row, column + 1, LandAvoid) && IsBlockedOrEdge(row + 1, column - 1, LandAvoid) &&
					IsBlockedOrEdge(row + 1, column, LandAvoid) && IsBlockedOrEdge(row + 1, column + 1, LandAvoid);
				if (surroundedByBlockedOrEdge)
				{
					continue;
				}
				cell->Type = LAND_AVOID_TYPE_EDGE;
				edgeAdded = true;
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
bool32_t HasIslandNeighbour(int z, int x, int island)
{
	if (z > 1 && LandAvoid[(z - 1) * LAND_MAP_SIZE + x].Island == island)
	{
		return true;
	}
	if (x > 1 && LandAvoid[z * LAND_MAP_SIZE + (x - 1)].Island == island)
	{
		return true;
	}
	if (z < LAND_MAP_MAX && LandAvoid[(z + 1) * LAND_MAP_SIZE + x].Island == island)
	{
		return true;
	}
	if (x < LAND_MAP_MAX && LandAvoid[z * LAND_MAP_SIZE + (x + 1)].Island == island)
	{
		return true;
	}
	return false;
}

void FillIsland(int z, int x, int island)
{

	const int seedIndex = z * LAND_MAP_SIZE + x;
	int       islandSize = 1;
	LandAvoid[seedIndex].Island = island;
	bool32_t islandGrew = true;
	while (islandGrew)
	{
		islandGrew = false;
		for (int row = 0; row < LAND_MAP_SIZE; row++)
		{
			for (int column = 0; column < LAND_MAP_SIZE; column++)
			{
				const int index = row * LAND_MAP_SIZE + column;
				if (LandAvoid[index].Island == LAND_AVOID_UNASSIGNED_ISLAND && HasIslandNeighbour(row, column, island))
				{
					islandSize++;
					LandAvoid[index].Island = island;
					islandGrew = true;
				}
			}
		}
	}
}

static inline void ApplyIsleOneExclusions()
{
	const char*  landscapePath = LH3DIsland::g_name_mnt_to_load;
	const size_t pathLength = strlen(landscapePath);
	const size_t prefixLength = sizeof(ISLE_ONE_PREFIX) - 1;
	const size_t lndExtensionLength = 3;
	const size_t fileNameLength = prefixLength + lndExtensionLength;
	if (strncmp(landscapePath + pathLength - fileNameLength, ISLE_ONE_PREFIX, prefixLength) != 0)
	{
		return;
	}

	LandAvoid[260 * LAND_MAP_SIZE + 328].Island = 0;
	LandAvoid[261 * LAND_MAP_SIZE + 327].Island = 0;
	LandAvoid[263 * LAND_MAP_SIZE + 327].Island = 0;
	LandAvoid[262 * LAND_MAP_SIZE + 327].Island = 0;
	LandAvoid[261 * LAND_MAP_SIZE + 328].Island = 0;
	LandAvoid[260 * LAND_MAP_SIZE + 329].Island = 0;
	LandAvoid[263 * LAND_MAP_SIZE + 326].Island = 0;
	LandAvoid[264 * LAND_MAP_SIZE + 326].Island = 0;
	LandAvoid[265 * LAND_MAP_SIZE + 326].Island = 0;
	LandAvoid[266 * LAND_MAP_SIZE + 326].Island = 0;
	LandAvoid[267 * LAND_MAP_SIZE + 326].Island = 0;
	LandAvoid[255 * LAND_MAP_SIZE + 331].Island = 0;
	LandAvoid[255 * LAND_MAP_SIZE + 332].Island = 0;
	LandAvoid[255 * LAND_MAP_SIZE + 333].Island = 0;
	LandAvoid[255 * LAND_MAP_SIZE + 334].Island = 0;
}

void CreateMultiIsland()
{
	int      island = 0;
	bool32_t searchForSeed = true;

	ApplyIsleOneExclusions();

	while (searchForSeed)
	{
		island++;
		int seedIndex = 0;
		while (seedIndex < LAND_MAP_SIZE * LAND_MAP_SIZE && LandAvoid[seedIndex].Island != LAND_AVOID_UNASSIGNED_ISLAND)
		{
			seedIndex++;
		}
		if (seedIndex == LAND_MAP_SIZE * LAND_MAP_SIZE)
		{
			searchForSeed = false;
		}
		else
		{
			const int seedZ = seedIndex / LAND_MAP_SIZE;
			const int seedX = seedIndex & LAND_MAP_MAX;
			FillIsland(seedZ, seedX, island);
		}
		if (island == LAND_AVOID_MAX_ISLANDS)
		{
			break;
		}
	}
}
#endif
