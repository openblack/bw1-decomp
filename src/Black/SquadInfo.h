#ifndef BW1_DECOMP_SQUAD_INFO_INCLUDED_H
#define BW1_DECOMP_SQUAD_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "BaseInfo.h" /* For struct GBaseInfo */

// Forward Declares

class Base;

#define GSQUAD_INFO_COUNT     2
#define GSQUAD_INFO_NUM_SLOTS 5

class GSquadInfo : public GBaseInfo
{
public:
	uint32_t field_0x10;
	uint32_t field_0x14[GSQUAD_INFO_NUM_SLOTS];

	// Static data

	// BW1W120 00d4f658
	static GSquadInfo Infos[GSQUAD_INFO_COUNT];

	// Static methods

	// BW1W120 inlined BW1M119 0113cad0
	static GSquadInfo* GetInfo() { return Infos; }

	// Override methods

	// BW1W120 006e07b0 BW1M119 0113c920
	virtual ~GSquadInfo();
	// BW1W120 006e0750 BW1M119 0113cb70
	virtual GBaseInfo* GetBaseInfo(uint32_t& param_1);
};

#endif /* BW1_DECOMP_SQUAD_INFO_INCLUDED_H */
