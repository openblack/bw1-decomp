#ifndef BW1_DECOMP_EDITOR_HUG_INCLUDED_H
#define BW1_DECOMP_EDITOR_HUG_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t */

#include <list>
#include <map>

#include <chlasm/LHKeyBoard.h>                 /* For enum LH_KEY */
#include <Lionhead/LH3DLib/development/Prss.h> /* For struct Prss */

#include "MapCoords.h" /* For struct MapCoords */

#define EDITOR_HUG_VILLAGER_AGE       21
#define EDITOR_HUG_VILLAGER_SPEED     0x514
#define EDITOR_HUG_MAX_STEPS          10000
#define EDITOR_HUG_PATH_MARKER_HEIGHT 10.0f

// Forward Declares

struct MouseInput;

class EditorHug : public Prss
{
public:
	MapCoords            Start;
	MapCoords            Goal;
	int                  MovingCount;
	int                  FootpathCount;
	std::list<MapCoords> Path;

	// BW1W120 00cc6340 BW1M119 null
	static std::map<MapCoords, int> DebugCells;

	// Static methods

	// BW1W120 0051f0b0 BW1M119 null
	static EditorHug* Create(Prss* parent);

	// Override methods

	// BW1W120 0051f180 BW1M119 null
	virtual Prss* ProcessTurn();
	// BW1W120 0051f200 BW1M119 null
	virtual void Display();
	// BW1W120 0060db30 BW1M119 null
	virtual void PrssKey(LH_KEY key, uint16_t modifier);
	// BW1W120 0051f3b0 BW1M119 null
	virtual void PrssMouse(MouseInput* input);
	// BW1W120 0051f5b0 BW1M119 null
	virtual void ClickFunction(int id, int button, int data);
};
static_assert(sizeof(EditorHug) == 0x3c, "Data type is of wrong size");

#endif /* BW1_DECOMP_EDITOR_HUG_INCLUDED_H */
