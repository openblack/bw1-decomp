#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "Furniture.h"
#include "FurnitureInfo.h"
#include "Game.h"

// BW1W120 00cd1688 BW1M119 null
static int UnusedFurnitureInfo;

GFurnitureInfo GFurnitureInfo::Info[FURNITURE_INFO_LAST];

Furniture* Furniture::Create(const MapCoords& coords, const GFurnitureInfo* info)
{
	Furniture* furniture = NEW(14) Furniture(coords, info);
	if (furniture != NULL)
	{
		furniture->CallVirtualFunctionsForCreation(coords);
	}
	return furniture;
}
