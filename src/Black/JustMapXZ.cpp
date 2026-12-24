#include "MapCoords.h"

#include "CreatureExplorationMap.h" /* For EXPLORATION_MAP_REGIONS */
#include "Game.h"                   /* For GGame::g_game */
#include "Map.h"                    /* For struct MapCell, struct MapCellIterator */
#include "Utils.h"                  /* For struct GUtils */

struct MapBox
{
	uint32_t Depth;
	int32_t  Height;
	uint32_t Width;

	// BW1W120 005e17e0 BW1M119 null
	bool32_t Overlaps(const MapBox& other, const MapCoords& pos, const MapCoords& other_pos) const;
};

JustMapXZ::JustMapXZ(const MapCoords& coords)
{
	x = coords.MapX();
	z = coords.MapZ();
}

bool32_t MapBox::Overlaps(const MapBox& other, const MapCoords& pos, const MapCoords& other_pos) const
{
	return pos.WholeX() + Width >= other_pos.WholeX() && pos.WholeX() <= other_pos.WholeX() + other.Width &&
	       pos.WholeZ() + Depth >= other_pos.WholeZ() && pos.WholeZ() <= other_pos.WholeZ() + other.Depth &&
	       pos.Altitude() + Height >= other_pos.Altitude() && pos.Altitude() <= other_pos.Altitude() + other.Height;
}

bool32_t JustMapXZ::InBounds()
{
	return GGame::g_game->map.InBounds(x, z);
}

bool32_t JustMapXZ::InExplorationMapBounds()
{
	return x >= 0 && z >= 0 && (uint16_t)x < EXPLORATION_MAP_REGIONS && (uint16_t)z < EXPLORATION_MAP_REGIONS;
}

void JustMapXZ::StepByAngle(unsigned short angle)
{
	GUtils::StepXZByAngle(angle, &x, &z);
}

void JustMapXZ::Init(const MapCoords& coords)
{
	Init(coords.MapX(), coords.MapZ());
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

Object* JustMapXZ::GetFirstObjectFixed() const
{
	return ToMap()->GetFirstObjectFixed();
}

Object* JustMapXZ::GetFirstObjectMobile() const
{
	return ToMap()->GetFirstObjectMobile();
}

MapCellIterator JustMapXZ::GetFirstIterator() const
{
	return ToMap()->GetFirstIterator();
}

void JustWholeMapXZ::Divide(int div_x, int div_z)
{
	if (div_x != 0 && div_z != 0)
	{
		x /= div_x;
		z /= div_z;
	}
}

void JustWholeMapXZ::Divide(int divisor)
{
	if (divisor != 0)
	{
		x /= divisor;
		z /= divisor;
	}
}

JustMapXZ JustMapXZ::operator=(const MapCoords& coords)
{
	x = coords.MapX();
	z = coords.MapZ();
	return *this;
}
