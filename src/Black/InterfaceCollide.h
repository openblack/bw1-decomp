#ifndef BW1_DECOMP_INTERFACE_COLLIDE_INCLUDED_H
#define BW1_DECOMP_INTERFACE_COLLIDE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <float.h>  /* For FLT_MAX */
#include <stdint.h> /* For uint32_t */

#include "Base.h"      /* For struct Base */
#include "MapCoords.h" /* For struct MapCoords */

// Forward Declares

struct Bubble;
struct Leash;
class Object;

class GInterfaceCollide : public Base
{
public:
	MapCoords pos;         /* 0x8 */
	float     PosDistance; /* 0x14 */
	Object*   object;
	float     ObjectDistance;
	Bubble*   bubble; /* 0x20 */
	float     BubbleDistance;
	Leash*    leash;
	float     LeashDistance;

	// Non-virtual methods

	// BW1W120 005d5df0 BW1M119 0107b200
	void Validate();
	// BW1W120 005d5e40 BW1M119 010a07f0
	void SetObject(Object* obj, float distance);
	void SetPos(const MapCoords& coords, float distance)
	{
		pos = coords;
		PosDistance = distance;
	}
	// BW1W120 inlined BW1M119 01360480
	void ClearPos()
	{
		pos.Clear();
		PosDistance = FLT_MAX;
	}
	// BW1W120 inlined BW1M119 0100f810
	MapCoords& GetPos() { return pos; }
	// BW1W120 inlined BW1M119 010b9c30
	Object* GetObjectA() { return object; }
	// BW1W120 inlined BW1M119 01095120
	Bubble* GetBubble() { return bubble; }
	// BW1W120 inlined BW1M119 01344a30
	float GetBubbleDistance() const { return BubbleDistance; }
	// BW1W120 inlined BW1M119 01360430
	void ClearObject()
	{
		object = NULL;
		ObjectDistance = FLT_MAX;
	}
	// BW1W120 inlined BW1M119 013603e0
	void ClearBubble()
	{
		bubble = NULL;
		BubbleDistance = FLT_MAX;
	}
	// BW1W120 inlined BW1M119 01360390
	void ClearLeash()
	{
		leash = NULL;
		LeashDistance = FLT_MAX;
	}

	// Implicit destructor, only Base is destroyed.
	// BW1W120 005ce380
};

#endif /* BW1_DECOMP_INTERFACE_COLLIDE_INCLUDED_H */
