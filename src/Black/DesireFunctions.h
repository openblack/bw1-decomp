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
	char* Name;
	float (Town::*CalculateDesire)();
	uint32_t (Town::*CalculateActualAmount)();
	uint32_t (Town::*CalculateDesiredAmount)();
	bool32_t (Villager::*CheckSatisfyDesire)();
	float (Town::*GetVillagerModification)(TOWN_DESIRE_INFO);
	bool32_t AllowChildren;
	int      VillagerJob;

	// Constructors

	// BW1W120 inlined BW1M119 01567fe0
	DesireFunctions(char* name, float (Town::*calculate_desire)(), uint32_t (Town::*calculate_actual_amount)(),
	                uint32_t (Town::*calculate_desired_amount)(), bool32_t (Villager::*check_satisfy_desire)(),
	                float (Town::*get_villager_modification)(TOWN_DESIRE_INFO), bool32_t allow_children,
	                int villager_job)
		: Name(name), CalculateDesire(calculate_desire), CalculateActualAmount(calculate_actual_amount),
		  CalculateDesiredAmount(calculate_desired_amount), CheckSatisfyDesire(check_satisfy_desire),
		  GetVillagerModification(get_villager_modification), AllowChildren(allow_children), VillagerJob(villager_job)
	{
	}

	// Static data

	// BW1W120 00da32c8
	static DesireFunctions Infos[TOWN_DESIRE_INFO_LAST];

	// Static methods

	// BW1W120 inlined BW1M119 0105ffe0
	static DesireFunctions* GetInfo() { return Infos; }
};
static_assert(sizeof(DesireFunctions) == 0x68, "Data type is of wrong size");

#endif /* BW1_DECOMP_DESIRE_FUNCTIONS_INCLUDED_H */
