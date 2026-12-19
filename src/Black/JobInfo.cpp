#include "GameTimeConstants.h"
#include "JobInfo.h"

#include "GameInfo.h"     /* For GGameInfo::Info */
#include "Villager.h"     /* For class Villager */
#include "VillagerInfo.h" /* For class GVillagerInfo */

GJobInfo        GJobInfo::InfoList[JOB_INFO_LAST];
static uint32_t BssPadding = 0;

uint32_t GJobInfo::GetJobActivity() const
{
	return Activity[GGameInfo::Info.GetSeason()];
}

#ifndef VERSION_BW1W100
uint32_t GJobInfo::GetJobTime(const Villager* villager) const
{
	return (uint32_t)(JobTime * villager->GetInfo()->JobEfficency);
}
#endif
