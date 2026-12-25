#ifndef BW1_DECOMP_LANDSCAPE_COLLIDE_INCLUDED_H
#define BW1_DECOMP_LANDSCAPE_COLLIDE_INCLUDED_H

#include "PSysModifiers.h"

#include "PSysBaseModifiers.h"

class LandscapeCollide : public AtomCollectionModifier
{
public:
	// BW1W120 inlined BW1M119 inlined
	LandscapeCollide(PersistentOwner* owner) : AtomCollectionModifier(owner)
	{
		Flags |= PSYS_MODIFIER_FLAGS_LANDSCAPE_COLLISION;
		SendEvent = true;
	}

	// BW1W120 006b4c10 BW1M119 0145d6d0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0067d6e0 BW1M119 013fd0d0
	virtual void ModifyAtomCore(AtomCore* core) const;

	bool SendEvent;
};
static_assert(offsetof(LandscapeCollide, SendEvent) == 0x20, "Data member is at wrong offset");
static_assert(sizeof(LandscapeCollide) == 0x24, "Data type is of wrong size");

#endif
