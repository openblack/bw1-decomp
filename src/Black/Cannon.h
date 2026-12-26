#ifndef BW1_DECOMP_CANNON_INCLUDED_H
#define BW1_DECOMP_CANNON_INCLUDED_H

#include <stdint.h> /* For uint8_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>   /* For class LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>     /* For struct LHListNode */

#include "MultiMapFixed.h" /* For class MultiMapFixed */

// Forward Declares

class GMobileStaticInfo;
class MobileStatic;

#define CANNON_SCRIPT_SCALE 0.5f

class Cannon : public MultiMapFixed
{
public:
	uint8_t            field_0x7c[0x20];
	LHListNode<Cannon> next;

#ifdef VERSION_BW1WCI
	LHLinkedList<MobileStatic*> Ammo;

	// BW1WCI 0046a690 BW1MCI119 0162d0c0
	static Cannon* Create(const MapCoords& coords, const GMultiMapFixedInfo* info, GMobileStaticInfo* ammo_info,
	                      float y_angle, float scale);
	// BW1WCI 0046aaf0 BW1MCI119 0162c880
	void Fire();
	// BW1WCI 0046acd0 BW1MCI119 0162c520
	void SetOrientation(float angle, float pitch);
#endif
};

#ifdef VERSION_BW1WCI
struct WaterDrop
{
	// BW1WCI 0046ba70 BW1MCI119 inlined
	static void Create(LHPoint pos, LHPoint velocity, float life, float size, float spread, int type);
};
#endif

#endif /* BW1_DECOMP_CANNON_INCLUDED_H */
