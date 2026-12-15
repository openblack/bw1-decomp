#ifndef BW1_DECOMP_LEVEL_OF_DETAIL_INCLUDED_H
#define BW1_DECOMP_LEVEL_OF_DETAIL_INCLUDED_H

#include <assert.h>
#include <stdint.h>
#include <re_common.h>

#include <Lionhead/LH3DLib/development/Prss.h>

#define LEVEL_OF_DETAIL_REGISTRY_UNITS 10000.0f

class LevelOfDetail : public Prss
{
public:
	float    DragStartDetail;
	int      DragStartX;
	bool32_t Dragging;

	// BW1W120 005e7720 BW1M119 null
	virtual Prss* ProcessTurn();
	// BW1W120 005e77a0 BW1M119 null
	virtual void Display();
	// BW1W120 005e7970 BW1M119 null
	virtual void PrssKey(LH_KEY key, uint16_t modifier);
	// BW1W120 005e7980 BW1M119 null
	virtual void ClickFunction(int id, int button, int data);
};

static_assert(sizeof(LevelOfDetail) == 0x1c, "LevelOfDetail is the wrong size");

#endif
