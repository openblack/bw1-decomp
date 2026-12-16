#include "TerrainMaterialInfo.h"
#include "GameTimeConstants.h"
#include "Terrain.h"
#include "Climate.h"
#include "MapCoords.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>

GTerrainMaterialInfo GTerrainMaterialInfo::Infos[TERRAIN_MATERIAL_TYPE_LAST];

GBaseInfo* GTerrainMaterialInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = TERRAIN_MATERIAL_TYPE_LAST;
	return Infos;
}

ATMOS_TYPE Terrain::GetAtmosType(uint16_t x, uint16_t z)
{
	LandCell* cell = LH3DIsland::GetCell(x, z);
	if (cell != NULL)
	{
		return (ATMOS_TYPE)cell->GetSoundIndex();
	}
	return ATMOS_TYPE_SEA;
}

GTerrainMaterialInfo* Terrain::GetMaterialInfo(uint16_t x, uint16_t z)
{
	TERRAIN_MATERIAL_TYPE type = GetTerrainMaterial(x, z);
	if (type > TERRAIN_MATERIAL_TYPE_LAST)
	{
		type = TERRAIN_MATERIAL_TYPE_NONE;
	}
	return &GTerrainMaterialInfo::GetInfo()[type];
}

TERRAIN_MATERIAL_TYPE Terrain::GetTerrainMaterial(uint16_t x, uint16_t z)
{
	if (GClimate::GetSnow(MapCoords(x, z).GetLHPoint()) >= TERRAIN_SNOW_THRESHOLD)
	{
		return TERRAIN_MATERIAL_TYPE_SNOW;
	}
	TERRAIN_MATERIAL_TYPE type = (TERRAIN_MATERIAL_TYPE)LH3DIsland::GetTerrainMaterial(x, z);
	if (type == TERRAIN_MATERIAL_TYPE_NONE)
	{
		type = TERRAIN_MATERIAL_TYPE_DEEP_WATER;
	}
	return type;
}
