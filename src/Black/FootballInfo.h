#ifndef BW1_DECOMP_FOOTBALL_INFO_INCLUDED_H
#define BW1_DECOMP_FOOTBALL_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For ARRAY_SIZE */

#include "MultiMapFixedInfo.h" /* For struct GMultiMapFixedInfo */
#include "InfoLoaders.h"       /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;
class GObjectInfo;

class GPFootballInfo : public GMultiMapFixedInfo
{
public:
	MESH_LIST Mesh;

	// Override methods

	// BW1W120 006435c0 BW1M119 0111ab50
	virtual MESH_LIST GetMesh() const { return Mesh; }
	// BW1W120 006435d0 BW1M119 0111af50
	virtual GBaseInfo* GetBaseInfo(uint32_t& num_infos)
	{
		num_infos = ARRAY_SIZE(Infos);
		return GetInfo();
	}

	// Static data

	// BW1W120 00d46ae8 BW1M119 01a1fe80
	static GPFootballInfo Infos[FOOTBALL_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 0111ae10
	static GPFootballInfo* GetInfo() { return Infos; }

	// TODO(#377): The original declared this class in PFootball.h.
	INFO_DATA_BLOCK(Mesh, Mesh)
	INFO_DERIVED_LOADERS(36, "PFootball.h", GMultiMapFixedInfo)
};

#endif /* BW1_DECOMP_FOOTBALL_INFO_INCLUDED_H */
