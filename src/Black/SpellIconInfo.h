#ifndef BW1_DECOMP_SPELL_ICON_INFO_INCLUDED_H
#define BW1_DECOMP_SPELL_ICON_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "MultiMapFixedInfo.h" /* For struct GMultiMapFixedInfo */
#include "InfoLoaders.h"       /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;
class GObjectInfo;
class Town;

class GSpellIconInfo : public GMultiMapFixedInfo
{
public:
	MESH_LIST Mesh;
	float     RadiusFromCitadel;
	float     GatheringChantAddPerGameTurn;

	// Override methods

	// BW1W120 00725f30 BW1M119 0152c180
	virtual MESH_LIST GetMesh() const { return Mesh; }
	// BW1W120 00725f40 BW1M119 0152e450
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = SPELL_ICON_INFO_LAST;
		return Infos;
	}

	// Static data

	// BW1W120 00d9d3e8
	static GSpellIconInfo Infos[SPELL_ICON_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 0152e240
	static GSpellIconInfo* GetInfo() { return Infos; }

	// BW1W120 00726390 BW1M119 null
	bool32_t IsOkToCreateAtPos(const MapCoords& coords, float y_angle, float scale, Town* town) const;

	// TODO(#377): The original declared this class in SpellIcon.h.
	// Out of line: LoadBinary at 0042f4e0, Load at 0042f440.
	INFO_DATA_BLOCK(Mesh, GatheringChantAddPerGameTurn)
	INFO_DERIVED_LOADERS(26, "SpellIcon.h", GMultiMapFixedInfo)
};

#endif /* BW1_DECOMP_SPELL_ICON_INFO_INCLUDED_H */
