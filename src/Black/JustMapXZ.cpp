#include "MapCoords.h"

#include "CreatureExplorationMap.h" /* For EXPLORATION_MAP_REGIONS */
#include "Game.h"                   /* For GGame::g_game */
#include "Map.h"                    /* For struct MapCell, struct MapCellIterator */

JustMapXZ::JustMapXZ(const MapCoords& coords)
{
	x = coords.CellX;
	z = coords.CellZ;
}

bool32_t JustMapXZ::InBounds()
{
	return GGame::g_game->map.InBounds(x, z);
}

bool32_t JustMapXZ::InExplorationMapBounds()
{
	return x >= 0 && z >= 0 && (uint16_t)x < EXPLORATION_MAP_REGIONS && (uint16_t)z < EXPLORATION_MAP_REGIONS;
}

void JustMapXZ::Init(const MapCoords& coords)
{
	Init(coords.CellX, coords.CellZ);
}

void JustWholeMapXZ::Init(const MapCoords& coords)
{
	x = coords.WholeX();
	z = coords.WholeZ();
}

void JustMapXZ::Init(MapCell* cell)
{
	x = cell->GetX();
	z = cell->GetZ();
}

MapCell* JustMapXZ::ToMap() const
{
	return GGame::g_game->map.ToMap(x, z);
}
