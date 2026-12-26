#ifndef BW1_DECOMP_TERRAIN_MATERIAL_INFO_INCLUDED_H
#define BW1_DECOMP_TERRAIN_MATERIAL_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For TERRAIN_MATERIAL_TYPE_LAST, enum IMMERSION_EFFECT_TYPE, enum SOUND_SURFACE_TYPE, enum TREE_INFO */
#include <chlasm/HelpTextEnums.h> /* For enum HELP_TEXT */

#include "BaseInfo.h"    /* For struct GBaseInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
struct MapCoords;

class GTerrainMaterialInfo : public GBaseInfo
{
public:
	SOUND_SURFACE_TYPE    SoundSurfaceType;
	IMMERSION_EFFECT_TYPE ImmersionTexture;
	float                 SurfaceFriction;
	char                  DebugString[0x30];
	HELP_TEXT             QueryFirstEnumText;
	HELP_TEXT             QueryLastEnumText;
	uint32_t              ColourRed;
	uint32_t              ColourGreen;
	uint32_t              ColourBlue;
	TREE_INFO             MagicTreeTypes[MAGIC_TREE_TYPE_LAST];

	// Override methods

	// BW1W120 00735230 BW1M119 0154b260
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = TERRAIN_MATERIAL_TYPE_LAST;
		return Infos;
	}

	// Static data

	// fabricated name
	// BW1W120 00da0a20
	static GTerrainMaterialInfo Infos[TERRAIN_MATERIAL_TYPE_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 0154b1b0
	static GTerrainMaterialInfo* GetInfo() { return Infos; }
#ifndef VERSION_BW1W100
	// BW1W120 00735360 BW1M119 null
	static float GetSurfaceFriction(uint16_t x, uint16_t z);
	// BW1W120 007353f0 BW1M119 null
	static IMMERSION_EFFECT_TYPE GetImmersionTexture(const MapCoords& coords);
#endif

	// TODO(#377): The original declared this class in Terrain.h.
	INFO_DATA_BLOCK(SoundSurfaceType, MagicTreeTypes)
	INFO_ROOT_LOADERS(15, "Terrain.h")
};

#endif /* BW1_DECOMP_TERRAIN_MATERIAL_INFO_INCLUDED_H */
