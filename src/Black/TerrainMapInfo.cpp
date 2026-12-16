#include "TerrainMap.h"

#include "MapCellConstants.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>

void TerrainMapInfo::Init(uint32_t x, uint32_t z)
{
	Clear();
	uint32_t cellX = x;
	for (int i = 0; i < LAND_MESH_LOD_0_CELLS; ++i, ++cellX)
	{
		uint32_t cellZ = z;
		for (int j = 0; j < LAND_MESH_LOD_0_CELLS; ++j, ++cellZ)
		{
			TerrainMapTypeInfo* info = GetInfo(Terrain::GetAtmosType(cellX, cellZ));
			info->Value += 1.0f;
		}
	}
}

void TerrainMapInfo::Clear()
{
	for (uint32_t i = 0; i < ARRAY_SIZE(TypeInfo); ++i)
	{
		TypeInfo[i].Value = 0.0f;
	}
}

#ifndef VERSION_BW1W100
void TerrainMapInfo::AddWeighted(TerrainMapInfo& source, float weight)
{
	for (uint32_t i = 0; i < ARRAY_SIZE(TypeInfo); ++i)
	{
		TerrainMapTypeInfo* dst = GetInfo((ATMOS_TYPE)i);
		if (source.GetInfo((ATMOS_TYPE)i)->Value > 0.0f)
		{
			float value = source.GetInfo((ATMOS_TYPE)i)->Value;
			dst->Value += value * weight;
		}
	}
}
#endif // VERSION_BW1W100

void GTerrainMap::Init()
{
	for (uint32_t i = 0; i < ARRAY_SIZE(Blocks); ++i)
	{
		Init(i);
	}
	MapInfo.Clear();
	MapInfo.GetInfo(ATMOS_TYPE_SEA)->Value += LAND_MESH_LOD_0_CELLS * LAND_MESH_LOD_0_CELLS;
}

void GTerrainMap::Clear()
{
	for (uint32_t i = 0; i < ARRAY_SIZE(Blocks); ++i)
	{
		Blocks[i].Clear();
	}
	MapInfo.Clear();
}

void GTerrainMap::Init(uint32_t index)
{
	Blocks[index].Init(index / LAND_BLOCKS_SIDE * LAND_MESH_LOD_0_CELLS,
	                   index % LAND_BLOCKS_SIDE * LAND_MESH_LOD_0_CELLS);
}

#ifndef VERSION_BW1W100
float GTerrainMap::GetBlockOverlap(int x, int z, float min_x, float min_z, float max_x, float max_z)
{
	float cellX = x * (float)LAND_MESH_LOD_0_CELLS;
	float blockX = cellX * MetresPerMapCell;
	float cellZ = z * (float)LAND_MESH_LOD_0_CELLS;
	float blockZ = cellZ * MetresPerMapCell;
	float endX = blockX + LAND_MESH_LOD_0_CELLS * MetresPerMapCell;
	float endZ = blockZ + LAND_MESH_LOD_0_CELLS * MetresPerMapCell;

	if (min_x < blockX)
		min_x = blockX;
	else if (min_x > endX)
		return 0.0f;
	if (min_z < blockZ)
		min_z = blockZ;
	else if (min_z > endZ)
		return 0.0f;
	if (max_x > endX)
		max_x = endX;
	else if (max_x < blockX)
		return 0.0f;
	if (max_z > endZ)
		max_z = endZ;
	else if (max_z < blockZ)
		return 0.0f;
	return (max_x - min_x) * (max_z - min_z) / (MetresPerMapCell * (LAND_MESH_LOD_0_CELLS * LAND_MESH_LOD_0_CELLS));
}

void GTerrainMap::GetAreaInfo(TerrainMapInfo& result, int x, int z, float radius)
{
	float minX = x * MetresPerMapCell;
	float minZ = z * MetresPerMapCell;
	float maxX = minX + radius;
	minX -= radius;
	float maxZ = minZ + radius;
	minZ -= radius;
	int startX = (int)(minX / MetresPerMapCell / LAND_MESH_LOD_0_CELLS);
	if (minX < 0.0f)
		--startX;
	int endX = (int)(maxX / MetresPerMapCell / LAND_MESH_LOD_0_CELLS);
	int endZ = (int)(maxZ / MetresPerMapCell / LAND_MESH_LOD_0_CELLS);
	result.Clear();
	for (; startX <= endX; ++startX)
	{
		int startZ = (int)(minZ / MetresPerMapCell / LAND_MESH_LOD_0_CELLS);
		if (minZ < 0.0f)
			--startZ;
		for (int j = startZ; j <= endZ; ++j)
		{
			float weight = GetBlockOverlap(startX, j, minX, minZ, maxX, maxZ);
			if (weight > 0.0f)
			{
				int row = startX * LAND_BLOCKS_SIDE;
				result.AddWeighted(row >= 0 && row < ARRAY_SIZE(Blocks) && j >= 0 &&
				                           j < ARRAY_SIZE(Blocks) / LAND_BLOCKS_SIDE
				                       ? Blocks[row + j]
				                       : MapInfo,
				                   weight);
			}
		}
	}
}
#endif // VERSION_BW1W100
