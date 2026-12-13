#include "GameTimeConstants.h"
#include "TerrainMaterialInfo.h"
#include "Terrain.h"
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
