#include "TownCreatureInfo.h"
#include "Town.h"

uint32_t Town::GetTownAttitudeToCreature(Creature* creature)
{
	for (LHLinkedNode<TownCreatureInfo*>* node = CreatureInfoList.GetStart(); node != NULL; node = node->next.Get())
		if (node->payload->AboutCreature == creature)
			return node->payload->Attitude;
	return TOWN_ATTITUDE_TO_CREATURE_NEVER_SEEN;
}

GBaseInfo* TownCreatureInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = 0;
	return NULL;
}
