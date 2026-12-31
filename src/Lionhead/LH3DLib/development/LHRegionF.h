#ifndef BW1_DECOMP_LH_REGION_F_INCLUDED_H
#define BW1_DECOMP_LH_REGION_F_INCLUDED_H

#include <assert.h> /* For static_assert */

#include "LHCoordF.h" /* For struct LHCoordF */
#include "LHRegion.h" /* For struct LHRegion */

struct LHRegionF
{
	struct LHCoordF start; /* 0x0 */
	struct LHCoordF end;

	// BW1W120 inlined BW1M119 null
	operator LHRegion() const
	{
		LHRegion region;
		region.start.Set(start.X(), start.Y());
		region.end.Set(end.X(), end.Y());
		return region;
	}

	// Non-virtual methods

	// BW1W120 inlined BW1M119 null
	float Width() const { return end.X() - start.X() + 1.0f; }
	// BW1W120 inlined BW1M119 null
	float Height() const { return end.Y() - start.Y() + 1.0f; }
	// BW1W120 007deb70 BW1M119 0114c9c0 (LHCombined Release)
	int CoordInRegion(const LHCoordF& coord) const;
	// BW1W120 007debc0 BW1M119 0114c870 (LHCombined Release)
	void CentreCoord(LHCoordF* out) const;
	// BW1W120 007dec00 BW1M119 0114c7c0 (LHCombined Release)
	void BoundWithRegion(LHRegionF* other);
};
static_assert(sizeof(LHRegionF) == 0x10, "Data type is of wrong size");

#endif /* BW1_DECOMP_LH_REGION_F_INCLUDED_H */
