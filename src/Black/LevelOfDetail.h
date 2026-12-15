#ifndef BW1_DECOMP_LEVEL_OF_DETAIL_INCLUDED_H
#define BW1_DECOMP_LEVEL_OF_DETAIL_INCLUDED_H

#include <assert.h>
#include <stdint.h>
#include <re_common.h>

#include <Lionhead/LH3DLib/development/Prss.h>

class LevelOfDetail : public Prss
{
public:
	float    DragStartDetail;
	int      DragStartX;
	bool32_t Dragging;

	virtual Prss* ProcessTurn();
	virtual void  Display();
	virtual void  PrssKey(LH_KEY key, uint16_t modifier);
	virtual void  ClickFunction(int id, int button, int data);
};

static_assert(sizeof(LevelOfDetail) == 0x1c, "LevelOfDetail is the wrong size");

#endif
