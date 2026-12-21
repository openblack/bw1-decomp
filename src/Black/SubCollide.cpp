#include "MobileWallHug.h"

SubCollideBlockPos SubCollideBlockPos::MakeSubCollideBlockPos(MapCoords& coords)
{
	SubCollideBlockPos blockPos;
	blockPos.x = (coords.CellX << 3) + (coords.FractionX >> 13);
	blockPos.z = (coords.CellZ << 3) + (coords.FractionZ >> 13);
	return blockPos;
}
