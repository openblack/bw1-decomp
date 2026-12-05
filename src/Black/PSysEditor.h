#ifndef BW1_DECOMP_P_SYS_EDITOR_INCLUDED_H
#define BW1_DECOMP_P_SYS_EDITOR_INCLUDED_H

#include <chlasm/LHKeyBoard.h> /* For enum LH_KEY */
#include <re_common.h>         /* For bool32_t */

struct MapCoords;

class PSysEditorInterface
{
public:
	// BW1W120 0067d5d0 BW1M119 013fb240
	static bool32_t PCInput(LH_KEY key, unsigned short modifier);
	// BW1W120 0067d5e0 BW1M119 null
	static bool32_t IsActive();
	// BW1W120 0067d5f0 BW1M119 null
	static void Init();
	// BW1W120 0067d600 BW1M119 null
	static void Close();
	// BW1W120 0067d610 BW1M119 01093ae0
	static void ProcessFrameInputs();
	// BW1W120 0067d620 BW1M119 010178a0
	static void Draw3D();
	// BW1W120 0067d630 BW1M119 01090610
	static void ProcessGameTurn();
	// BW1W120 0067d640 BW1M119 01022620
	static int ProcessHand(const MapCoords& coords, int, int);
};

#endif /* BW1_DECOMP_P_SYS_EDITOR_INCLUDED_H */
