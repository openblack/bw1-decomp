#ifndef BW1_DECOMP_PLANNED_SPELL_DISPENSER_INCLUDED_H
#define BW1_DECOMP_PLANNED_SPELL_DISPENSER_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum MAGIC_TYPE */

#include "PlannedAbode.h" /* For class PlannedAbode */

class GAbodeInfo;
class GameOSFile;
struct MapCoords;
class MultiMapFixed;
class SpellDispenser;
class Town;

class PlannedSpellDispenser : public PlannedAbode
{
public:
	uint32_t   ProduceEvery;
	MAGIC_TYPE MagicTypeProduced;
	bool32_t   Active;

	// BW1WCI 005763b0 BW1MCI119 015558b0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PLANNED_SPELL_DISPENSER; }
	// BW1WCI 005763c0 BW1MCI119 01555900
	virtual char* GetDebugText() { return "PlannedSpellDispenser:"; }
	// BW1WCI 0073e8c0 BW1MCI119 01555ae0
	virtual bool32_t Load(GameOSFile& file);
	// BW1WCI 0073e9a0 BW1MCI119 01555950
	virtual bool32_t Save(GameOSFile& file);
	// BW1WCI 0073e820 BW1MCI119 01555c50
	virtual MultiMapFixed* CreatePlannedNoFixedCheck(float food);

	// BW1WCI 00576370 BW1MCI119 inlined
	PlannedSpellDispenser() {}
	// BW1WCI 0073e670 BW1MCI119 01555f80
	PlannedSpellDispenser(SpellDispenser* dispenser);
	// BW1WCI 0073e6b0 BW1MCI119 null
	PlannedSpellDispenser(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
	                      unsigned long produce_every, MAGIC_TYPE magic_type, bool32_t active);

	// BW1WCI 0073e700 BW1MCI119 null
	static PlannedSpellDispenser* CreateNoInit(const MapCoords& coords, const GAbodeInfo* info, Town* town,
	                                           float y_angle, float scale);
	// BW1WCI 0073e760 BW1MCI119 null
	static PlannedSpellDispenser* Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
	                                     float scale, unsigned long produce_every, MAGIC_TYPE magic_type,
	                                     bool32_t active);
	// BW1WCI 0073e7d0 BW1MCI119 01555e70
	static PlannedSpellDispenser* Create(SpellDispenser* dispenser);
};
static_assert(sizeof(PlannedSpellDispenser) == 0x58, "Data type is of wrong size");

#endif /* BW1_DECOMP_PLANNED_SPELL_DISPENSER_INCLUDED_H */
