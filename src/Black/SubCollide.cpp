#include "SubCollide.h"

#include <windows.h> /* For min, max */

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For struct LH3DIsland */

#include "MobileWallHug.h" /* For struct SubCollideBlockPos */

bool32_t IsSlopeTOM(long x, long z)
{
	long blockX = x / LAND_MESH_LOD_0_CELLS;
	long blockZ = z / LAND_MESH_LOD_0_CELLS;
	long cellX = x & LAND_BLOCK_MASK;
	long cellZ = z & LAND_BLOCK_MASK;
	int  index = LH3DIsland::GetIndex(blockX, blockZ);
	if (index != 0)
	{
		LandBlock* block = LH3DIsland::g_ptr_blocks[index];
		if (block != NULL)
		{
			LandCell* cell = &block->Cells[cellX][cellZ];
			uint8_t   altitude00 = cell[0].altitude;
			uint8_t   altitude01 = cell[1].altitude;
			int       highest = max(altitude00, altitude01);
			highest = max(highest, cell[LAND_BLOCK_SIDE_POINTS].altitude);
			highest = max(highest, cell[LAND_BLOCK_SIDE_POINTS + 1].altitude);
			int lowest = min(altitude00, altitude01);
			lowest = min(lowest, cell[LAND_BLOCK_SIDE_POINTS].altitude);
			lowest = min(lowest, cell[LAND_BLOCK_SIDE_POINTS + 1].altitude);
			if (highest - lowest > IS_SLOPE_TOM_MAX_ALTITUDE_DIFFERENCE)
			{
				return true;
			}
		}
	}
	return false;
}

SubCollideBlockPos SubCollideBlockPos::MakeSubCollideBlockPos(MapCoords& coords)
{
	SubCollideBlockPos blockPos;
	blockPos.x = (coords.CellX << 3) + (coords.FractionX >> 13);
	blockPos.z = (coords.CellZ << 3) + (coords.FractionZ >> 13);
	return blockPos;
}
