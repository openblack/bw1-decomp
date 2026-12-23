#ifndef BW1_DECOMP_INITIAL_THROW_INFO_INCLUDED_H
#define BW1_DECOMP_INITIAL_THROW_INFO_INCLUDED_H

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

struct InitialThrowInfo
{
	LHPoint ThrowVelocity;
	LHPoint ThrowAngularVelocity;
	LHPoint HandPos;
	float   HandAngleX;
	float   HandAngleY;
	float   HandAngleZ;

	// Constructors

	// Inliner IL size: 80
	// BW1W120 005db6f0 BW1M119 01006d30
	InitialThrowInfo()
	{
		ThrowAngularVelocity.SetNull();
		HandAngleX = HandAngleY = HandAngleZ = 0.0f;
	}
};

#endif /* BW1_DECOMP_INITIAL_THROW_INFO_INCLUDED_H */
