#ifndef BW1_DECOMP_CREATURE_CITADEL_INCLUDED_H
#define BW1_DECOMP_CREATURE_CITADEL_INCLUDED_H

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "Creature3D.h" /* For class LH3DCreature */

class CreatureCitadel : public LH3DCreature
{
public:
	// BW1W120 007865d0 BW1M119 0128b630
	virtual float GetAltitude(const LHPoint& pos);
};

#endif /* BW1_DECOMP_CREATURE_CITADEL_INCLUDED_H */
