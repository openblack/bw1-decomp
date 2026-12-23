#ifndef BW1_DECOMP_LH3D_MEM_INCLUDED_H
#define BW1_DECOMP_LH3D_MEM_INCLUDED_H

#include <stddef.h>    /* For size_t */
#include <string.h>    /* For memset */
#include <re_common.h> /* For bool32_t */

#define LH3D_MEM_MAGIC 0x51627384

struct LH3DMem
{
	// BW1W120 00ef6540 BW1M119 011e36cc (LHCombined Release)
	static uint32_t g_total_count;
	// BW1W120 00ef6544 BW1M119 011e36c8 (LHCombined Release)
	static uint32_t g_total_amount;
	// BW1W120 00ef6548 BW1M119 011e36c4 (LHCombined Release)
	static uint32_t g_current_count;
	// BW1W120 00ef654c BW1M119 011e36c0 (LHCombined Release)
	static uint32_t g_current_amount;
	// BW1W120 00ef6550 BW1M119 011e36bc (LHCombined Release)
	static bool32_t g_open;
	// BW1W120 00ef653c BW1M119 011e36b8 (LHCombined Release)
	static bool32_t g_panic;

	// Static methods

	// BW1W120 00842ce0 BW1M119 0113ad10 (LHCombined Release)
	static void* Alloc(long size);
	// BW1W120 00842d60 BW1M119 010c86b0 (LHCombined Release)
	static void Free(void* ptr);
	// BW1W120 00842df0 BW1M119 010c8960 (LHCombined Release)
	static void* AllocAligned(long size, int alignment);
	// BW1W120 00842e20 BW1M119 01094d90 (LHCombined Release)
	static void FreeAligned(void* ptr);
	// BW1W120 00444d80 BW1M119 011a44f0
	static void* AllocClear(long size)
	{
		void* data = Alloc(size);
		if (data != NULL)
		{
			memset(data, 0, size);
		}
		return data;
	}
};

#endif /* BW1_DECOMP_LH3D_MEM_INCLUDED_H */
