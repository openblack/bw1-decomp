#ifndef BW1_DECOMP_ANIMATED_GESTURE_INCLUDED_H
#define BW1_DECOMP_ANIMATED_GESTURE_INCLUDED_H

#include <chlasm/Enum.h> /* For enum GESTURE_TYPE */

#include <Lionhead/LH3DLib/development/LHPoint.h>   /* For struct LHPoint */
#include <Lionhead/LH3DLib/development/LHRegionF.h> /* For struct LHRegionF */

#include "GJBaseUtils.h" /* For GJArray */

class AnimatedGesture
{
public:
	GJArray<LHPoint> Points;
	float            TotalDistance;
	float            AspectRatio;
	float            MaxX;
	float            MinX;
	float            MaxZ;
	float            MinZ;

	// BW1W120 0068c0e0 BW1M119 inlined
	AnimatedGesture();
	// BW1W120 0068c320 BW1M119 inlined
	float GetTotalDistance() const;
	// BW1W120 0068c140 BW1M119 inlined
	void GetUnitSquareRegion(LHRegionF* region);
	// BW1W120 0068c330 BW1M119 inlined
	long GetNumPoints() const;
	// BW1W120 0068c340 BW1M119 0140da40
	void LoadFromFile(GESTURE_TYPE type);
	// BW1W120 0068c1d0 BW1M119 0140e130
	void GetPointAtFrac(float frac, LHPoint* point);
};

class AnimatedGestures
{
public:
	// BW1W120 00d4e760 BW1M119 01b424d8
	static AnimatedGesture* Gestures[GESTURE_TYPE_LAST];

	// BW1W120 0068c650 BW1M119 0140d950
	static AnimatedGesture* GetGesture(GESTURE_TYPE type);
	// BW1W120 0068c110 BW1M119 0140e1e0
	static float RelativeTotalDistance(GESTURE_TYPE type);
};

#endif /* BW1_DECOMP_ANIMATED_GESTURE_INCLUDED_H */
