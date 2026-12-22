#ifndef BW1_DECOMP_MAP_COORDS_METERS_INCLUDED_H
#define BW1_DECOMP_MAP_COORDS_METERS_INCLUDED_H

#include "MapCellConstants.h" /* For MetresPerMapCell */
#include "MapCoords.h"        /* For struct MapCoords */

inline float MapCoords::MetersX() const
{
	return (float)((WholeX() * MetresPerMapCell) / MAP_COORDS_UNITS_PER_CELL);
}

inline float MapCoords::MetersZ() const
{
	return (float)((WholeZ() * MetresPerMapCell) / MAP_COORDS_UNITS_PER_CELL);
}

inline void MapCoords::SetMetersX(float meters)
{
	SetWholeX((long)(meters * MAP_COORDS_UNITS_PER_CELL / MetresPerMapCell));
}

inline void MapCoords::SetMetersZ(float meters)
{
	SetWholeZ((long)(meters * MAP_COORDS_UNITS_PER_CELL / MetresPerMapCell));
}

inline MapCoords::MapCoords(float x, float z, float altitude)
{
	SetMetersX(x);
	SetMetersZ(z);
	SetAltitude(altitude);
}

inline float MapCoords::MapMetersX()
{
	return MapX() * MetresPerMapCell;
}

inline float MapCoords::MapMetersZ()
{
	return MapZ() * MetresPerMapCell;
}

inline void MapCoords::SetMapMetersX(float x)
{
	SetMapX((short)(x / MetresPerMapCell));
}

inline void MapCoords::SetMapMetersZ(float z)
{
	SetMapZ((short)(z / MetresPerMapCell));
}

// BW1W120 inlined BW1M119 null
inline void AddMetersX(MapCoords& coords, float meters)
{
	coords.SetMetersX(meters + coords.MetersX());
}

// BW1W120 inlined BW1M119 null
inline void AddMetersZ(MapCoords& coords, float meters)
{
	coords.SetMetersZ(meters + coords.MetersZ());
}

#endif /* BW1_DECOMP_MAP_COORDS_METERS_INCLUDED_H */
