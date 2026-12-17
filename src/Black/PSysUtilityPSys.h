#ifndef BW1_DECOMP_P_SYS_UTILITY_P_SYS_INCLUDED_H
#define BW1_DECOMP_P_SYS_UTILITY_P_SYS_INCLUDED_H

#include <chlasm/Enum.h> /* For enum RESOURCE_TYPE */

#include "PSysGlobal.h" /* For PSysGlobal::PICKUP_TYPE */

// Forward Declares

class PSysInterface;

class PSysUtilityPSys
{
public:
	// BW1W120 00d4e0e8
	static PSysUtilityPSys* Instance;

	// BW1W120 006722a0 BW1M119 013e69f0
	void InitialiseOneTimeOnly();
	// BW1W120 006722b0 BW1M119 013e69b0
	void CloseOneTimeOnly();
	// BW1W120 00672250 BW1M119 013e6a40
	void Reset();
	// BW1W120 006721b0 BW1M119 0102a120
	void GameLoop();
	// BW1W120 00672210 BW1M119 01020780
	void DrawLoop();
	// BW1W120 00671da0 BW1M119 01031320
	void DrawGesturePSys();
	// BW1W120 006715f0 BW1M119 013e70b0
	void CreatePickupPSys(PSysGlobal::PICKUP_TYPE type);
	// BW1W120 006714d0 BW1M119 013e71f0
	void ResetPickupPSys();
	// BW1W120 00671420 BW1M119 013e7280
	void CreatePutdownPSys(RESOURCE_TYPE type, bool poisoned, float scale);
	// BW1W120 00671ad0 BW1M119 0101b4a0
	PSysInterface* GetOrCreateSpellPointPSys();
};

#endif /* BW1_DECOMP_P_SYS_UTILITY_P_SYS_INCLUDED_H */
