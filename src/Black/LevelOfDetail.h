#ifndef BW1_DECOMP_LEVEL_OF_DETAIL_INCLUDED_H
#define BW1_DECOMP_LEVEL_OF_DETAIL_INCLUDED_H

#include <assert.h>
#include <stdint.h>
#include <re_common.h>

#include <Lionhead/LH3DLib/development/Prss.h>

#define LEVEL_OF_DETAIL_REGISTRY_UNITS           10000.0f
#define LEVEL_OF_DETAIL_BOX_WIDTH_SCALE          0.4f
#define LEVEL_OF_DETAIL_BOX_HEIGHT               46
#define LEVEL_OF_DETAIL_TITLE_OFFSET_Y           16
#define LEVEL_OF_DETAIL_TITLE_HEIGHT             22
#define LEVEL_OF_DETAIL_SLIDER_WIDTH_SCALE       0.38f
#define LEVEL_OF_DETAIL_SLIDER_HEIGHT            10
#define LEVEL_OF_DETAIL_SLIDER_MARGIN            4
#define LEVEL_OF_DETAIL_SLIDER_HANDLE_HALF_WIDTH 3

class LevelOfDetail : public Prss
{
public:
	float    DragStartDetail;
	int      DragStartX;
	bool32_t Dragging;

	LevelOfDetail() { Dragging = false; }

	// BW1W120 005e76c0 BW1M119 null
	static LevelOfDetail* Create(Prss* parent);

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
