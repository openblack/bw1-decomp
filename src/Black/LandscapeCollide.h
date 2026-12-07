#ifndef BW1_DECOMP_LANDSCAPE_COLLIDE_INCLUDED_H
#define BW1_DECOMP_LANDSCAPE_COLLIDE_INCLUDED_H

#include "PSysModifiers.h"

#include "PSysBaseModifiers.h"

class LandscapeCollide : public AtomCollectionModifier
{
public:
	LandscapeCollide(PersistentOwner* owner) : AtomCollectionModifier(owner)
	{
		Flags |= 0x60;
		SendEvent = true;
	}

	// BW1W120 006b4c10 BW1M119 0145d6d0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0067d6e0 BW1M119 013fd0d0
	virtual void ModifyAtomCore(AtomCore* core) const;

	bool    SendEvent;
	uint8_t field_0x21;
	uint8_t field_0x22;
	uint8_t field_0x23;
};
static_assert(sizeof(LandscapeCollide) == 0x24, "Data type is of wrong size");

#endif
