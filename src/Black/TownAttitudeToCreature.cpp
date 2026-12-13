#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "ColourConstants.h"

#include "TownCreatureInfo.h"
#include "Town.h"
#include "Creature.h"
#include "CreatureMental.h"
#include "CreatureMentalBelief.h"
#include "CreaturePhysical.h"
#include "CreatureActionTableEntry.h"
#include "Game.h"
#include "GameInfo.h"
#include <Lionhead/LHLib/ver5.0/LHWin.h>

uint32_t Town::GetTownAttitudeToCreature(Creature* creature)
{
	for (LHLinkedNode<TownCreatureInfo*>* node = CreatureInfoList.GetStart(); node != NULL; node = node->next.Get())
		if (node->payload->AboutCreature == creature)
			return node->payload->Attitude;
	return TOWN_ATTITUDE_TO_CREATURE_NEVER_SEEN;
}

inline GBaseInfo* TownCreatureInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = 0;
	return NULL;
}

inline TownCreatureInfo::TownCreatureInfo(Creature* creature, uint32_t turn) : AboutCreature(creature)
{
	Attitude = TOWN_ATTITUDE_TO_CREATURE_NEVER_SEEN;
	AttitudeTurn = LastResetTurn = turn;
}

void Town::CreateCreatureInfo(Creature* creature)
{
	for (LHLinkedNode<TownCreatureInfo*>* node = CreatureInfoList.GetStart(); node != NULL; node = node->next.Get())
		if (node->payload->AboutCreature == creature)
			return;

	CreatureInfoList.Add(NEW(39) TownCreatureInfo(creature, GGame::g_game->GetGameTurn()));
}
