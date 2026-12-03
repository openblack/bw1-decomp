#ifndef BW1_DECOMP_PLANNED_CREATURE_PEN_INCLUDED_H
#define BW1_DECOMP_PLANNED_CREATURE_PEN_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "PlannedCitadelPart.h" /* For struct PlannedCitadelPart */

// Forward Declares

class Base;
class GameThingWithPos;

class PlannedCreaturePen : public PlannedCitadelPart
{
public:
	// Override methods

	// BW1W120 004ef040 BW1M119 01278750
	virtual const char* GetText() { return "Planned Pen"; }
	// BW1W120 004ef070 BW1M119 01278b40
	virtual MultiMapFixed* CreatePlanned(float food);

	// BW1W120 inlined BW1M119 inlined
	PlannedCreaturePen(const MapCoords& coords, const GCitadelPartInfo* info, Citadel* citadel, float y_angle,
	                   float scale)
		: PlannedCitadelPart(coords, info, citadel, y_angle, scale)
	{
	}
};

#endif /* BW1_DECOMP_PLANNED_CREATURE_PEN_INCLUDED_H */
