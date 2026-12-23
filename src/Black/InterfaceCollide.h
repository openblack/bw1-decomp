#ifndef BW1_DECOMP_INTERFACE_COLLIDE_INCLUDED_H
#define BW1_DECOMP_INTERFACE_COLLIDE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <float.h>  /* For FLT_MAX */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHFastPointer.h> /* For class LHFastPointer */

#include "Base.h"      /* For struct Base */
#include "MapCoords.h" /* For struct MapCoords */

// Forward Declares

struct Bubble;
class Object;

#define INTERFACE_LANDSCAPE_DEPTH_BIAS    2.3f
#define INTERFACE_SECONDS_PER_MILLISECOND 0.001f

class GInterfaceCollide : public Base
{
public:
	MapCoords             pos;         /* 0x8 */
	float                 PosDistance; /* 0x14 */
	LHFastPointer<Object> object;
	float                 ObjectDistance;
	Bubble*               bubble; /* 0x20 */
	float                 BubbleDistance;
	bool32_t              LeashHit;
	float                 LeashDistance;

	// Constructors

	// BW1W120 inlined BW1M119 01374260
	GInterfaceCollide() {}

	// Non-virtual methods

	// BW1W120 005d5dd0
	bool32_t IsObjectInteractable() const;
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
	void ClearPos();
	// BW1W120 inlined BW1M119 0100f810
	MapCoords& GetPos() { return pos; }
	// BW1W120 inlined BW1M119 010b9c30
	Object* GetObjectA() { return object.Get(); }
	// BW1W120 inlined BW1M119 01095120
	Bubble* GetBubble() { return bubble; }
	// BW1W120 inlined BW1M119 010a29b0
	float GetObjectDistance() const;
	float GetPosDistance() const;
	// BW1W120 inlined BW1M119 01344a30
	float GetBubbleDistance() const { return BubbleDistance; }
	// BW1W120 inlined BW1M119 01360430
	void ClearObject()
	{
		object.Clear();
		ObjectDistance = FLT_MAX;
	}
	// BW1W120 inlined BW1M119 013603e0
	void ClearBubble();
	void SetLeash(float distance);
	// BW1W120 inlined BW1M119 01360390
	void ClearLeash()
	{
		LeashHit = false;
		LeashDistance = FLT_MAX;
	}

	// BW1W120 inlined BW1M119 01081a50
	void Clear()
	{
		ClearPos();
		ClearObject();
		ClearBubble();
		ClearLeash();
	}
};

#endif /* BW1_DECOMP_INTERFACE_COLLIDE_INCLUDED_H */
