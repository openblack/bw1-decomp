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

inline TownCreatureInfo::TownCreatureInfo(Creature* creature, uint32_t turn)
{
	AboutCreature = creature;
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

void Town::UpdateAttitudeToCreature()
{
	LHLinkedNode<TownCreatureInfo*>* next;
	for (LHLinkedNode<TownCreatureInfo*>* node = CreatureInfoList.GetStart(); node != NULL; node = next)
	{
		next = node->next.Get();
		TownCreatureInfo* info = node->payload;
		Creature*         creature = info->AboutCreature;
		if (creature->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE)
		{
			CreatureInfoList.Remove(info);
			delete info;
		}
		else
		{
			Town* town = Pos.GetNearestTown(TOWN_ATTITUDE_SEARCH_RADIUS);
			if (creature->mind->agenda.CurrentPlan.IsValid() && town == this)
			{
				CREATURE_ACTION           action = creature->CalculatePerceivedCurrentAction();
				GameThingWithPos*         target = creature->mind->agenda.CurrentPlan.ObjectToActOn->GetPointer();
				TOWN_ATTITUDE_TO_CREATURE attitude =
					(TOWN_ATTITUDE_TO_CREATURE)(target->*CreatureAgenda::ActionTable[action].AttitudeToCreature)();
				if (creature->mind->agenda.CurrentPlan.CreatureDesire == CREATURE_DESIRE_HUNGER &&
				    creature->mind->agenda.CurrentPlan.ObjectToActOn != NULL &&
				    creature->mind->agenda.CurrentPlan.ObjectToActOn->GetType() == CREATURE_BELIEF_TYPE_VILLAGER &&
				    creature->physical->ObjectCarried == creature->mind->agenda.CurrentPlan.ObjectToActOn->GetPointer())
					attitude = TOWN_ATTITUDE_TO_CREATURE_FEAR;
				if (attitude != TOWN_ATTITUDE_TO_CREATURE_NONE)
				{
					bool32_t changed = attitude != info->Attitude;
					if (changed || attitude == TOWN_ATTITUDE_TO_CREATURE_FEAR)
					{
						info->Attitude = attitude;
						info->AttitudeTurn = GGame::g_game->GetGameTurn();
						if (changed
#ifdef VERSION_BW1WCI
						    && GetPopulation()
#endif
						)
							creature->SendCandidateHelpScript(CREATURE_HELP_TYPE_SHOW_TOWN_ATTITUDE_TO_CREATURE,
							                                  attitude, NULL, NULL, false);
					}
				}
			}
			float durations[] = {15.0f, 0.0f, 10.0f, 30.0f, 10.0f};
			switch (info->Attitude)
			{
			case TOWN_ATTITUDE_TO_CREATURE_NONE:
				break;
			default: {
				float elapsed =
					(GGame::g_game->GetGameTurn() - info->AttitudeTurn) / GGameInfo::Info.NumGameTicksPerSecond();
				float duration = 0.0f;
				if (info->Attitude < (int)ARRAY_SIZE(durations))
					duration = durations[info->Attitude];
				if (elapsed > duration)
				{
					info->Attitude = TOWN_ATTITUDE_TO_CREATURE_NONE;
					info->LastResetTurn = GGame::g_game->GetGameTurn();
				}
			}
			}
		}
	}
}
