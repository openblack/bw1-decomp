#ifndef BW1_DECOMP_TOTEM_STATUE_INFO_INCLUDED_H
#define BW1_DECOMP_TOTEM_STATUE_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "MultiMapFixedInfo.h" /* For struct GMultiMapFixedInfo */
#include "InfoLoaders.h"       /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;
class GObjectInfo;

class GTotemStatueInfo : public GMultiMapFixedInfo
{
public:
	MESH_LIST Mesh;

	// Override methods

	// BW1W120 00737a70 BW1M119 0154c6e0
	virtual MESH_LIST GetMesh() const { return Mesh; }
	// BW1W120 00737a80 BW1M119 0154f530
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = TRIBE_TYPE_LAST;
		return Infos;
	}

	// Static data

	// BW1W120 00da1d18 BW1M119 01b84d34
	static GTotemStatueInfo Infos[TRIBE_TYPE_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 0154f490
	static GTotemStatueInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in TotemStatue.h.
	INFO_DATA_BLOCK(Mesh, Mesh)
	INFO_DERIVED_LOADERS(19, "TotemStatue.h", GMultiMapFixedInfo)
};

#endif /* BW1_DECOMP_TOTEM_STATUE_INFO_INCLUDED_H */
