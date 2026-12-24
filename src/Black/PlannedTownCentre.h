#ifndef BW1_DECOMP_PLANNED_TOWN_CENTRE_INCLUDED_H
#define BW1_DECOMP_PLANNED_TOWN_CENTRE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "PlannedAbode.h" /* For struct PlannedAbode */

// Forward Declares

class Base;
class GAbodeInfo;
class GameThing;
struct MapCoords;
class Town;
class TownCentre;

class PlannedTownCentre : public PlannedAbode
{
public:
	// Override methods

	// BW1W120 00744550 BW1M119 015637b0
	virtual MultiMapFixed* CreatePlannedNoFixedCheck(float food);
	// BW1W120 0055dbe0 BW1M119 01562e90
	virtual bool32_t IsCivic() { return true; }
	// BW1W120 0055dc00 BW1M119 01562f10
	virtual char* GetDebugText() { return "PlannedTownCentre:"; }
	// BW1W120 0055dbf0 BW1M119 01562ed0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PLANNED_TOWN_CENTRE; }

	// Static methods

#ifndef VERSION_BW1W100
	// BW1W120 00744490 BW1M119 null
	static PlannedTownCentre* CreateNoInit(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
	                                       float scale);
#endif
	// BW1W120 007444d0 BW1M119 015638e0
	static PlannedTownCentre* Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
	                                 float scale);

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	PlannedTownCentre() {}
	// BW1W120 00744460 BW1M119 inlined
	PlannedTownCentre(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale);
	// BW1W120 00744410 BW1M119 015639f0
	PlannedTownCentre(TownCentre* town_centre);
};

#endif /* BW1_DECOMP_PLANNED_TOWN_CENTRE_INCLUDED_H */
