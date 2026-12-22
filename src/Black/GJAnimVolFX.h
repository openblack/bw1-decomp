#ifndef BW1_DECOMP_GJ_ANIM_VOL_FX_INCLUDED_H
#define BW1_DECOMP_GJ_ANIM_VOL_FX_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHListHead.h> /* For struct LHListHead */

#include "PSysBase.h" /* For struct PSysBase */

// Forward Declares

class GameThing;
class LH3DGJAnimVolFX;
class LH3DObject;
class Object;

class GJAnimVolFX : public PSysBase
{
public:
	LHListNode<GJAnimVolFX> next;
	LH3DGJAnimVolFX*        VolFX;
	GameThing*              Owner;
	uint32_t                field_0x20;

	// BW1W120 00d4ecd0 BW1M119 01b429e0
	static LHListHead<GJAnimVolFX> List;

	// BW1W120 0069d220 BW1M119 inlined
	GJAnimVolFX(GameThing* owner, LH3DObject* object);

	// Override methods

	// BW1W120 0069d2d0 BW1M119 inlined
	virtual ~GJAnimVolFX();

	// BW1W120 0069d340 BW1M119 0108f050
	static void ProcessAll();
	// BW1W120 0069d360 BW1M119 01017cf0
	static void DrawAll();
	// BW1W120 0069d380 BW1M119 0142e990
	static void Reset();

	// BW1W120 0069d3b0 BW1M119 inlined
	void Process();
	// BW1W120 0069d3d0 BW1M119 inlined
	void Draw();
	// BW1W120 0069d4b0 BW1M119 inlined
	static GJAnimVolFX* Find(GameThing* owner);
	// BW1W120 0069d4d0 BW1M119 inlined
	static void Remove(GameThing* owner);
	// BW1W120 0069d500 BW1M119 inlined
	static void Create(Object* object);
};

#endif /* BW1_DECOMP_GJ_ANIM_VOL_FX_INCLUDED_H */
