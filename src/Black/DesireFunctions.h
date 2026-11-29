#ifndef BW1_DECOMP_DESIRE_FUNCTIONS_INCLUDED_H
#define BW1_DECOMP_DESIRE_FUNCTIONS_INCLUDED_H

#include <assert.h>
#include <stdint.h> /* For uint8_t */

#include <chlasm/Enum.h> /* For TOWN_DESIRE_INFO_LAST */
#include <re_common.h>

class Town;
class Villager;

class DesireFunctions
{
public:
	char*   Name;
	uint8_t field_0x4[0xc];
	float (Town::*CalculateDesire)();
	uint32_t (Town::*CalculateActualAmount)();
	uint32_t (Town::*CalculateDesiredAmount)();
	bool32_t (Villager::*CheckSatisfyDesire)();
	float (Town::*GetVillagerModification)(TOWN_DESIRE_INFO);
	bool32_t AllowChildren;
	uint8_t  field_0x64[0x4];

	// Static data

	// BW1W120 00da32c8
	static DesireFunctions Infos[TOWN_DESIRE_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 0105ffe0
	static DesireFunctions* GetInfo() { return Infos; }
};
static_assert(sizeof(DesireFunctions) == 0x68, "Data type is of wrong size");

#endif /* BW1_DECOMP_DESIRE_FUNCTIONS_INCLUDED_H */
