#include "SubCollide.h"

#include <windows.h> /* For min, max */

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For struct LH3DIsland */

#include "Game.h"          /* For class GGame */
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
	blockPos.x = (coords.MapX() << 3) + (coords.BlockX() >> 13);
	blockPos.z = (coords.MapZ() << 3) + (coords.BlockZ() >> 13);
	return blockPos;
}

int SubCollideBlockPos::GetCellX() const
{
	return x >> 3;
}

int SubCollideBlockPos::GetCellZ() const
{
	return z >> 3;
}

int SubCollideBlockPos::GetBlockInCellX() const
{
	return x % 8;
}

int SubCollideBlockPos::GetBlockInCellZ() const
{
	return z % 8;
}

uint16_t& SubCollideBlockPos::X()
{
	return x;
}

uint16_t& SubCollideBlockPos::Z()
{
	return z;
}

SUB_COLLIDE_RESULT SubCollideBlockPos::Collide(int) const
{
	if (!GGame::g_game->map.InBounds(GetCellX(), GetCellZ()))
	{
		return SUB_COLLIDE_RESULT_WATER;
	}
	if (IsSlopeTOM(GetCellX(), GetCellZ()))
	{
		return SUB_COLLIDE_RESULT_SLOPE;
	}
	MapCell* cell = GGame::g_game->map.ToMap(GetCellX(), GetCellZ());
	if (LH3DIsland::IsWater(GetCellX(), GetCellZ()))
	{
		return SUB_COLLIDE_RESULT_WATER;
	}
	int collide = cell->CollideWithFixe(ToMapCoords(0.0f));
	if (collide & COLLIDE_TYPE_FIXED)
	{
		return SUB_COLLIDE_RESULT_FIXED;
	}
	return SUB_COLLIDE_RESULT_CLEAR;
}

MapCoords SubCollideBlockPos::ToMapCoords(float altitude) const
{
	MapCoords coords;
	coords.SetWholeX(x * MAP_COORDS_UNITS_PER_BLOCK + MAP_COORDS_UNITS_PER_BLOCK / 2);
	coords.SetWholeZ(z * MAP_COORDS_UNITS_PER_BLOCK + MAP_COORDS_UNITS_PER_BLOCK / 2);
	coords.SetAltitude(altitude);
	return coords;
}
