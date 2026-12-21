#ifndef BW1_DECOMP_PLAYTIME_DANCE_INCLUDED_H
#define BW1_DECOMP_PLAYTIME_DANCE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "GameThing.h" /* For struct GameThing */

// Forward Declares

class Base;
class Dance;
class GPlaytimeInfo;
class MultiMapFixed;
class Town;
class Villager;

class PlaytimeElement : public GameThing
{
public:
	uint8_t              field_0x14[0x20];
	MultiMapFixed*       Structure;
	const GPlaytimeInfo* info;
	Town*                town;
	Dance*               CurrentDance;

	// Override methods

	// BW1W120 0066c6b0 BW1M119 inlined
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0066c3e0 BW1M119 inlined
	virtual Town* GetTown();
	// BW1W120 0066c810 BW1M119 inlined
	virtual bool32_t IsFunctional();

	// Non-virtual methods

	// BW1W120 0066c9d0 BW1M119 0111f460
	MultiMapFixed* GetStructure();
	// BW1W120 0066ca40 BW1M119 0111f300
	void AddStructure(MultiMapFixed* structure);
	// BW1W120 0066caa0 BW1M119 0111f250
	void RemoveStructure(MultiMapFixed* structure);
	// BW1W120 0066c7d0 BW1M119 0111f590
	void SetStructure(MultiMapFixed* structure);
	// BW1W120 0066c920 BW1M119 null
	bool32_t AddPlaytimeVillager(Villager* villager);
};

#endif /* BW1_DECOMP_PLAYTIME_DANCE_INCLUDED_H */
