#ifndef BW1_DECOMP_LHDD_ENUM_INCLUDED_H
#define BW1_DECOMP_LHDD_ENUM_INCLUDED_H

#include <assert.h>  /* For static_assert */
#include <windows.h> /* For GUID */

#include <re_common.h> /* For bool32_t */

#define LHDD_ENUM_MAX_DEVICES 5

// A DirectDraw device found by LHScreen::DDrawInitialiseDevices.
struct LHDDEnum
{
	char     Description[0xc8]; /* 0x0 */
	GUID*    DriverGUID;        /* 0xc8  NULL for the primary device */
	GUID     DriverGUIDStorage; /* 0xcc */
	GUID     DeviceGUID;        /* 0xdc */
	bool32_t IsSecondary;       /* 0xec */
#ifndef VERSION_BW1W100
	bool32_t IsBanshee; /* 0xf0 */
#endif
	bool32_t IsVoodoo; /* 0xf4 */

	// BW1W120 00e8c5c8 BW1M119 0136d660 (LHCombined Release)
	static uint32_t g_count;

	// Destructors

	// BW1W120 007dd010 BW1M119 0114e5a0 (LHCombined Release)
	~LHDDEnum() {}
};
#ifdef VERSION_BW1W100
static_assert(sizeof(LHDDEnum) == 0xf4, "Data type is of wrong size");
#else
static_assert(sizeof(LHDDEnum) == 0xf8, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_LHDD_ENUM_INCLUDED_H */
