#ifndef BW1_DECOMP_SHOW_NEEDS_INFO_INCLUDED_H
#define BW1_DECOMP_SHOW_NEEDS_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "ObjectInfo.h"  /* For struct GObjectInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;

class GShowNeedsInfo : public GObjectInfo
{
public:
	MESH_LIST Mesh; /* 0x100 */
	ANIM_LIST Anim;
	float     MaxNeed;
	float     MinNeed;
	float     MaxHeight; /* 0x110 */

	// Override methods

	// BW1W120 00719a00 BW1M119 0114cbd0
	virtual MESH_LIST GetMesh() const { return Mesh; }
	// BW1W120 00719a10 BW1M119 0114e3f0
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = SHOW_NEEDS_INFO_LAST;
		return Infos;
	}

	// Static data

	// BW1W120 00d99738 BW1M119 01a68c1c
	static GShowNeedsInfo Infos[SHOW_NEEDS_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 0114e350
	static GShowNeedsInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in ShowNeeds.h.
	INFO_DATA_BLOCK(Mesh, MaxHeight)
	INFO_DERIVED_LOADERS(13, "ShowNeeds.h", GObjectInfo)
};

#endif /* BW1_DECOMP_SHOW_NEEDS_INFO_INCLUDED_H */
