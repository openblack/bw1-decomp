#ifndef BW1_DECOMP_MAGIC_LIVING_INFO_INCLUDED_H
#define BW1_DECOMP_MAGIC_LIVING_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/AllMeshes.h> /* For enum MESH_LIST */
#include <chlasm/Enum.h>      /* For MAGIC_LIVING_INFO_LAST */

#include "LivingInfo.h" /* For struct GLivingInfo */

class GMagicLivingInfo : public GLivingInfo
{
public:
	uint8_t   field_0x1f4[0xc];
	MESH_LIST Mesh;
	uint32_t  field_0x204;

	// BW1W120 00d37dc8
	static GMagicLivingInfo Infos[MAGIC_LIVING_INFO_LAST];

	// BW1W120 005fb900 BW1M119 inlined
	virtual MESH_LIST GetMesh() const { return Mesh; }

	// BW1W120 005fb910 BW1M119 inlined
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = MAGIC_LIVING_INFO_LAST;
		return Infos;
	}
};
#ifdef VERSION_BW1WCI
static_assert(sizeof(GMagicLivingInfo) == 0x20c, "Data type is of wrong size");
#else
static_assert(sizeof(GMagicLivingInfo) == 0x208, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_MAGIC_LIVING_INFO_INCLUDED_H */
