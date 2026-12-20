#include "MobileWallHug.h"

SubCollideBlockPos SubCollideBlockPos::MakeSubCollideBlockPos(MapCoords& coords)
{
	SubCollideBlockPos blockPos;
	blockPos.x = (coords.CellX << SUB_COLLIDE_BLOCKS_PER_CELL_SHIFT) + (coords.FractionX >> SUB_COLLIDE_BLOCK_SHIFT);
	blockPos.z = (coords.CellZ << SUB_COLLIDE_BLOCKS_PER_CELL_SHIFT) + (coords.FractionZ >> SUB_COLLIDE_BLOCK_SHIFT);
	return blockPos;
}
