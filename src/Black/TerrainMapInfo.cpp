#include "TerrainMap.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>

void TerrainMapInfo::Clear()
{
	for (uint32_t i = 0; i < ARRAY_SIZE(TypeInfo); ++i)
	{
		TypeInfo[i].Value = 0.0f;
	}
}
