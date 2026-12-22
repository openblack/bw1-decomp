#ifndef BW1_DECOMP_P_SYS_UTILITY_P_SYS_INCLUDED_H
#define BW1_DECOMP_P_SYS_UTILITY_P_SYS_INCLUDED_H

#include <chlasm/Enum.h> /* For enum RESOURCE_TYPE */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHWin.h>          /* For operator new */

#include "PSysGlobal.h" /* For PSysGlobal::PICKUP_TYPE */

// Forward Declares

class GJPSysInterface;
class PSysInterface;

class PSysUtilityPSys
{
public:
	PSysInterface*   LocalGesturePSys;
	bool             LocalGestureActive;
	PSysInterface*   GesturePSys;
	PSysInterface*   FirePSys;
	PSysInterface*   ExplodeObjectPSys;
	PSysInterface*   LightningStrikePSys;
	PSysInterface*   SpellPointPSys;
	PSysInterface*   BeliefSpritePSys;
	PSysInterface*   SpellSelectionPSys;
	bool             SpellSelectionActive;
	GJPSysInterface* PickupPSys;
	GJPSysInterface* PutdownPSys;
	float            PutdownLifetime;
	LHPoint          PutdownPosition;

	// BW1W120 00d4e0e8
	static PSysUtilityPSys* Instance;

	// BW1W120 inlined BW1M119 inlined
	PSysUtilityPSys()
	{
		BeliefSpritePSys = NULL;
		SpellPointPSys = NULL;
		ExplodeObjectPSys = NULL;
		FirePSys = NULL;
		LocalGesturePSys = NULL;
		GesturePSys = NULL;
		LightningStrikePSys = NULL;
		SpellSelectionPSys = NULL;
		PutdownPSys = NULL;
		PickupPSys = NULL;
		LocalGestureActive = false;
		SpellSelectionActive = false;
		PutdownPosition.SetNull();
		PutdownLifetime = 0.0f;
	}
	// BW1W120 006710e0 BW1M119 013e73d0
	~PSysUtilityPSys();

	// BW1W120 inlined BW1M119 inlined
	static void Create() { Instance = new (PSYS_3D_SOURCE_FILE, ORIGINAL_LINE(244)) PSysUtilityPSys(); }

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
	GJPSysInterface* CreatePutdownPSys(RESOURCE_TYPE type, bool poisoned, float scale);
	// BW1W120 00671ad0 BW1M119 0101b4a0
	PSysInterface* GetOrCreateSpellPointPSys();

	// BW1W120 00671110 BW1M119 inlined
	PSysInterface* GetOrCreateLocalGesturePSys();
	// BW1W120 006711b0 BW1M119 inlined
	void ResetLocalGesturePSys();
	// BW1W120 006711d0 BW1M119 inlined
	PSysInterface* GetOrCreateSpellSelectionPSys();
	// BW1W120 00671240 BW1M119 inlined
	void ResetSpellSelectionPSys();
	// BW1W120 00671260 BW1M119 inlined
	PSysInterface* GetOrCreateGesturePSys();
	// BW1W120 00671300 BW1M119 inlined
	void ResetGesturePSys();
	// BW1W120 00671320 BW1M119 inlined
	void ResetPutdownPSys();
	// BW1W120 00671340 BW1M119 inlined
	void DrawPutdownPSys();
	// BW1W120 006714f0 BW1M119 inlined
	void DrawPickupPSys();
	// BW1W120 00671690 BW1M119 inlined
	void ResetFirePSys();
	// BW1W120 006716b0 BW1M119 inlined
	void DrawFirePSys();
	// BW1W120 006716d0 BW1M119 inlined
	PSysInterface* GetOrCreateFirePSys();
	// BW1W120 00671740 BW1M119 inlined
	void ProcessFirePSys(unsigned long milliseconds);
	// BW1W120 006717f0 BW1M119 inlined
	void ProcessExplodeObjectPSys();
	// BW1W120 006718a0 BW1M119 inlined
	void DrawExplodeObjectPSys();
	// BW1W120 006718c0 BW1M119 inlined
	void ResetExplodeObjectPSys();
	// BW1W120 006718e0 BW1M119 inlined
	PSysInterface* GetOrCreateExplodeObjectPSys();
	// BW1W120 00671950 BW1M119 inlined
	void ResetLightningStrikePSys();
	// BW1W120 00671970 BW1M119 inlined
	PSysInterface* GetOrCreateLightningStrikePSys();
	// BW1W120 006719e0 BW1M119 inlined
	void ProcessLightningStrikePSys();
	// BW1W120 00671a90 BW1M119 inlined
	void DrawLightningStrikePSys();
	// BW1W120 00671ab0 BW1M119 inlined
	void ResetSpellPointPSys();
	// BW1W120 00671b40 BW1M119 inlined
	void ProcessSpellPointPSys();
	// BW1W120 00671bf0 BW1M119 inlined
	void DrawSpellPointPSys();
	// BW1W120 00671c10 BW1M119 inlined
	void ResetBeliefSpritePSys();
	// BW1W120 00671c30 BW1M119 inlined
	PSysInterface* GetOrCreateBeliefSpritePSys();
	// BW1W120 00671cd0 BW1M119 inlined
	void ProcessBeliefSpritePSys();
	// BW1W120 00671d80 BW1M119 inlined
	void DrawBeliefSpritePSys();
	// BW1W120 00672100 BW1M119 inlined
	void ProcessGesturePSys();
};

#endif /* BW1_DECOMP_P_SYS_UTILITY_P_SYS_INCLUDED_H */
