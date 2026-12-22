#ifndef BW1_DECOMP_SPELL_TARGETS_INCLUDED_H
#define BW1_DECOMP_SPELL_TARGETS_INCLUDED_H

#include <assert.h>
#include <stddef.h>

#include <Lionhead/LH3DLib/development/LHPoint.h>

#include "GJBaseUtils.h" /* For GJVector */
#include "GTPointer.h"

class GameThing;
class GameThingWithPos;

class SpellTargets
{
public:
	GJVector<GTPointer<GameThing> > Objects;       /* 0x0 */
	GJVector<LHPoint>               Points;        /* 0x14 */
	long                            CurrentTarget; /* 0x28 */

	// Also inlined in BW1M119 PSysManager constructors.
	// BW1W120 00670b60
	SpellTargets() : CurrentTarget(0)
	{
		Points.Clear();
		Objects.Clear();
	}

	// Vector destructors release storage after the clears.
	// BW1W120 00670bc0
	~SpellTargets()
	{
		Points.Clear();
		Objects.Clear();
	}

	// BW1W120 00670c30 BW1M119 013e7d30
	void AddTarget(GameThing* target);
	// BW1W120 00670cf0 BW1M119 013e7cd0
	void AddTarget(const LHPoint& point);
	// BW1W120 00670e30 BW1M119 013e7b60
	void GetNext(LHPoint* point);
	// BW1W120 00670f00 BW1M119 013e7a20
	void TakeTarget(LHPoint* point);
	// BW1W120 00671030 BW1M119 013e7960
	GameThingWithPos* TakeTargetObject();
	// BW1W120 inlined BW1M119 inlined
	template <class T> void TakeTargetObject(GTPointer<T>& target) { target = dynamic_cast<T*>(TakeTargetObject()); }
	// BW1W120 00671050 BW1M119 013e78b0
	GameThing* TakeTargetGameThing();
	// BW1W120 00671080 BW1M119 013e7800
	GameThingWithPos* GetTargetObject();
	// BW1W120 006710b0 BW1M119 013e7780
	long GetSize();
	// BW1W120 006710c0 BW1M119 01082150
	long GetNumObjects();
	// BW1W120 006710d0 BW1M119 013e7620
	long GetNumPoints();
};

static_assert(offsetof(SpellTargets, Points) == 0x14, "SpellTargets points offset is incorrect");
static_assert(offsetof(SpellTargets, CurrentTarget) == 0x28, "SpellTargets index offset is incorrect");
static_assert(sizeof(SpellTargets) == 0x2c, "SpellTargets size is incorrect");

#endif /* BW1_DECOMP_SPELL_TARGETS_INCLUDED_H */
