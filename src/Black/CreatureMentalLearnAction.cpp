#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "CreatureMental.h"

#include <math.h> /* For floor */

#include "ColourConstants.h" /* For White */

#include "Creature.h"
#include "CreatureActionInfo.h"
#include "CreatureActionPrerequisite.h"
#include "CreatureInfo.h"
#include "CreatureMentalLearnAction.h"
#include "Game.h"
#include "GameInfo.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"
#include "MagicEffectInfo.h"
#include "MagicInfo.h"
#include "Reaction.h"
#include "SpellSeedInfo.h"

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 30)
#endif

#define MAGIC_ACTION_SEEN_AGAIN_GAME_TURNS      50
#define MAGIC_ACTION_RECENTLY_LEARNT_SIGHTINGS  3.0f
#define NEARLY_LEARNT_MAGIC_ACTION_FRACTION     0.75f
#define NEARLY_LEARNT_NORMAL_ACTION_LIGHTBULB   0.5f
#define ROPE_LEASH_EXTRA_MAGIC_ACTION_SIGHTINGS 2
#define MIN_NORMAL_ACTION_SIGHTINGS             1
#define CONFINED_CREATURE_TIMES_TO_SEE_SCALE    0.3f

// clang-format off
CreatureActionPrerequisite CreatureActionPrerequisite::Table[CREATURE_ACTION_LEARNING_TYPE_LAST][MAGIC_TYPE_LAST] = {
    {
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, 0},
    },
    {
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_MAGIC, MAGIC_TYPE_FIREBALL},
        {CREATURE_ACTION_LEARNING_TYPE_MAGIC, MAGIC_TYPE_FIREBALL},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_MAGIC, MAGIC_TYPE_LIGHTNING_BOLT},
        {CREATURE_ACTION_LEARNING_TYPE_MAGIC, MAGIC_TYPE_LIGHTNING_BOLT},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_MAGIC, MAGIC_TYPE_EXPLOSION_ONE},
        {CREATURE_ACTION_LEARNING_TYPE_MAGIC, MAGIC_TYPE_EXPLOSION_ONE_PU_ONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_MAGIC, MAGIC_TYPE_HEAL},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_FOOD},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_MAGIC, MAGIC_TYPE_STORM_WIND_RAIN},
        {CREATURE_ACTION_LEARNING_TYPE_MAGIC, MAGIC_TYPE_STORM_WIND_RAIN_LIGHTNING},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_WATER},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
#if defined(VERSION_BW1WCI)
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
        {CREATURE_ACTION_LEARNING_TYPE_NONE, MAGIC_TYPE_NONE},
#endif
    },
};
// clang-format on

CreatureActionsKnownAbout::CreatureActionsKnownAbout(const CreatureInfo* info) {}

CreatureActionsKnownAbout::~CreatureActionsKnownAbout()
{
	for (int type = 0; type < CREATURE_ACTION_LEARNING_TYPE_LAST; type++)
	{
		ActionsKnown[type].DeleteAll();
	}
}

float CreatureLearning::GetSkillAtAction(CREATURE_ACTION action)
{
	float skill = NumTimesActionPerformed[action] / CreatureActionInfo::GetInfo()[action].FullSkillCount;
	if (skill < 0.0f)
	{
		return 0.0f;
	}
	if (skill > 1.0f)
	{
		return 1.0f;
	}
	return skill;
}

#ifndef VERSION_BW1W100
void CreatureLearning::SetSkillAtAction(CREATURE_ACTION action, float skill)
{
	NumTimesActionPerformed[action] = (uint32_t)(skill * CreatureActionInfo::GetInfo()[action].FullSkillCount);
}
#endif

bool32_t CreatureMental::ConsiderLearningAction(CREATURE_ACTION_LEARNING_TYPE type, unsigned long action)
{
#ifdef VERSION_BW1WCI
	if (creature.Get()->ConfinedCreatures.count > 0)
	{
		Creature* confined = creature.Get()->ConfinedCreatures.GetStart()->payload;
		if (confined != NULL && confined->IsFacingObject(creature.Get()) && !confined->IsControlledByScript())
		{
			GameThingWithPos* object = NULL;
			if (creature.Get()->reaction.Get() != NULL)
			{
				object = creature.Get()->reaction.Get()->GetInitiatingObject();
			}
			if (object != NULL)
			{
				confined->mind->ConsiderLearningAction(type, action);
				confined->mind->agenda.PosToRunAwayFrom = object->Pos;
				CreatureBelief* belief = confined->mind->GetBeliefAboutObject(confined);
				confined->ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, NULL, CREATURE_EXAMINE_POS, belief,
				                                      NULL, false, true);
			}
		}
	}
#endif
	if (!debug.IsProcessing)
	{
		return false;
	}

	if (CreatureActionPrerequisite::Table[type][action].Type != CREATURE_ACTION_LEARNING_TYPE_NONE &&
	    !ActionsKnownAbout.KnowsAction(CreatureActionPrerequisite::Table[type][action].Type,
	                                   CreatureActionPrerequisite::Table[type][action].Action))
	{
		return false;
	}

	bool32_t learnt = false;
	switch (type)
	{
	case CREATURE_ACTION_LEARNING_TYPE_NORMAL:
#ifdef VERSION_BW1WCI
		if (!learning.CanLearn[action])
		{
			break;
		}
#endif
		if (creature.Get()->DevelopmentPhase >=
		    CreatureActionKnownAboutEntry::GetNormalActionKnownAboutInfo()[action].DevelopmentPhase)
		{
			if (learning.GameTurnNormalActionFirstSeen[action] == 0)
			{
				learning.GameTurnNormalActionFirstSeen[action] = GGame::g_game->data.GameTurn;
			}
			learning.NumTimesNormalActionSeen[action]++;
			if (learning.NumTimesNormalActionSeen[action] >= MIN_NORMAL_ACTION_SIGHTINGS &&
			    (GGame::g_game->data.GameTurn - learning.GameTurnNormalActionFirstSeen[action]) /
			            GGameInfo::Info.NumGameTicksPerSecond() >=
			        CreatureActionKnownAboutEntry::GetNormalActionKnownAboutInfo()[action].SecondsToLearn)
			{
				learnt = true;
				if (!ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_NORMAL, action))
				{
					creature.Get()->CreateLightbulb(1.0f);
				}
				ActionsKnownAbout.AddActionLearnt(creature.Get(), type, action, true);
			}
			else if (!ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_NORMAL, action))
			{
				creature.Get()->SendCandidateHelpScript(CREATURE_HELP_TYPE_SHOW_LESSON_NEARLY_LEARNT_NORMAL_ACTION,
				                                        action, NULL, NULL, 0);
				creature.Get()->CreateLightbulb(NEARLY_LEARNT_NORMAL_ACTION_LIGHTBULB);
			}
		}
		else
		{
			creature.Get()->SendCandidateHelpScript(CREATURE_HELP_TYPE_SHOW_LESSON_CANT_LEARN_NORMAL_ACTION_YET, action,
			                                        NULL, NULL, 0);
		}
		break;
	case CREATURE_ACTION_LEARNING_TYPE_MAGIC:
		if (creature.Get()->DevelopmentPhase >=
		    CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[action].DevelopmentPhase)
		{
#ifdef VERSION_BW1WCI
			float previousProgress =
				min(1.0f, learning.NumTimesMagicActionSeen[action] /
			                  creature.Get()->NumTimesMagicActionMustBeSeenBeforeItIsLearnt(action));
#endif
			if (GGame::g_game->data.GameTurn - learning.GameTurnMagicActionLastSeen[action] >
			        MAGIC_ACTION_SEEN_AGAIN_GAME_TURNS ||
			    learning.GameTurnMagicActionLastSeen[action] == 0)
			{
				learning.NumTimesMagicActionSeen[action]++;
				if (creature.Get()->GetInterfaceStatusLeashOn() != NULL &&
				    creature.Get()->GetInterfaceStatusLeashOn()->LeashStatus != NULL &&
				    creature.Get()->GetInterfaceStatusLeashOn()->LeashStatus->GetLeashType() == LEASH_TYPE_ROPE)
				{
					learning.NumTimesMagicActionSeen[action] += ROPE_LEASH_EXTRA_MAGIC_ACTION_SIGHTINGS;
				}
			}
			learning.GameTurnMagicActionLastSeen[action] = GGame::g_game->data.GameTurn;
			ActionsKnownAbout.AddActionLearnt(creature.Get(), type, action, false);

			if (learning.NumTimesMagicActionSeen[action] >=
			    creature.Get()->NumTimesMagicActionMustBeSeenBeforeItIsLearnt(action))
			{
				learnt = true;
#ifdef VERSION_BW1WCI
				if (previousProgress < 1.0f)
				{
					creature.Get()->SendCandidateHelpScript(CREATURE_HELP_TYPE_SHOW_LESSON_LEARN_MAGIC_ACTION, action,
					                                        NULL, NULL, 0);
					creature.Get()->CreateLightbulb(1.0f);
				}
#else
				creature.Get()->SendCandidateHelpScript(CREATURE_HELP_TYPE_SHOW_LESSON_LEARN_MAGIC_ACTION, action, NULL,
				                                        NULL, 0);
				if (learning.NumTimesMagicActionSeen[action] -
				        creature.Get()->NumTimesMagicActionMustBeSeenBeforeItIsLearnt(action) <
				    MAGIC_ACTION_RECENTLY_LEARNT_SIGHTINGS)
				{
					creature.Get()->CreateLightbulb(1.0f);
				}
#endif
			}
			else
			{
				float progress = min(1.0f, learning.NumTimesMagicActionSeen[action] /
				                               creature.Get()->NumTimesMagicActionMustBeSeenBeforeItIsLearnt(action));
				if (progress >= NEARLY_LEARNT_MAGIC_ACTION_FRACTION)
				{
					creature.Get()->SendCandidateHelpScript(CREATURE_HELP_TYPE_SHOW_LESSON_NEARLY_LEARNT_MAGIC_ACTION,
					                                        action, NULL, NULL, 0);
				}
				creature.Get()->CreateLightbulb(progress);
			}
		}
		else
		{
			creature.Get()->SendCandidateHelpScript(CREATURE_HELP_TYPE_SHOW_LESSON_CANT_LEARN_MAGIC_ACTION_YET, action,
			                                        NULL, NULL, 0);
		}
		break;
	}
	return learnt;
}

#ifndef VERSION_BW1W100
void CreatureActionsKnownAbout::ToggleKnowsAction(Creature* creature, CREATURE_ACTION_LEARNING_TYPE type,
                                                  unsigned long action)
{
	for (LHLinkedNode<CreatureActionKnownAbout*>* node = ActionsKnown[type].GetStart(); node != NULL;
	     node = node->next.Get())
	{
		CreatureActionKnownAbout* known = node->payload;
		if (known->Action == action)
		{
			ActionsKnown[type].Remove(known);
			return;
		}
	}
	AddActionLearnt(creature, type, action, true);
}
#endif

void CreatureActionsKnownAbout::SetKnowsAction(Creature* creature, CREATURE_ACTION_LEARNING_TYPE type,
                                               unsigned long action, bool32_t knows)
{
	if (knows)
	{
		AddActionLearnt(creature, type, action, true);
		return;
	}
	for (LHLinkedNode<CreatureActionKnownAbout*>* node = ActionsKnown[type].GetStart(); node != NULL;
	     node = node->next.Get())
	{
		CreatureActionKnownAbout* known = node->payload;
		if (known->Action == action)
		{
			ActionsKnown[type].Remove(known);
			return;
		}
	}
}

bool32_t CreatureActionsKnownAbout::KnowsAction(CREATURE_ACTION_LEARNING_TYPE type, unsigned long action)
{
	for (LHLinkedNode<CreatureActionKnownAbout*>* node = ActionsKnown[type].GetStart(); node != NULL;
	     node = node->next.Get())
	{
		if (node->payload->Action == action)
		{
			return true;
		}
	}
	return false;
}

CreatureActionKnownAbout* CreatureActionsKnownAbout::AddActionLearnt(Creature*                     creature,
                                                                     CREATURE_ACTION_LEARNING_TYPE type,
                                                                     unsigned long action, bool32_t show_help)
{
	for (LHLinkedNode<CreatureActionKnownAbout*>* node = ActionsKnown[type].GetStart(); node != NULL;
	     node = node->next.Get())
	{
		CreatureActionKnownAbout* known = node->payload;
		if (known->Action == action)
		{
			return known;
		}
	}

	CreatureActionKnownAbout* learnt = NEW(299) CreatureActionKnownAbout;
	learnt->Action = action;
	ActionsKnown[type].AddToLast(learnt);

	if (show_help)
	{
		switch (type)
		{
		case CREATURE_ACTION_LEARNING_TYPE_NORMAL:
			if (creature != NULL)
			{
				creature->SendCandidateHelpScript(CREATURE_HELP_TYPE_SHOW_LESSON_LEARN_NORMAL_ACTION, action, NULL,
				                                  NULL, 0);
			}
			break;
		case CREATURE_ACTION_LEARNING_TYPE_MAGIC:
			if (creature != NULL)
			{
				creature->SendCandidateHelpScript(CREATURE_HELP_TYPE_SHOW_LESSON_LEARN_MAGIC_ACTION, action, NULL, NULL,
				                                  0);
			}
			break;
		}
	}
	return learnt;
}

#ifndef VERSION_BW1W100
bool32_t Creature::PossibilityOfErrorFromLackOfSkill(CREATURE_ACTION action)
{
	return false;
}
#endif

uint32_t CreatureMental::GetNumNormalActionsLeftToLearnWhichCanBeTaughtByComputerPlayer()
{
	uint32_t count = 0;
	for (unsigned long action = 0; action < CREATURE_ACTION_KNOWN_ABOUT_LAST; action++)
	{
		if (CreatureActionKnownAboutEntry::GetNormalActionKnownAboutInfo()[action].CanBeTaughtByComputerPlayer &&
		    !ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_NORMAL, action))
		{
			count++;
		}
	}
	return count;
}

#ifndef VERSION_BW1W100
uint32_t CreatureMental::GetNumMagicActionsLeftToLearnWhichCanBeTaughtByComputerPlayer()
{
	uint32_t count = 0;
	for (unsigned long action = 0; action < MAGIC_TYPE_LAST; action++)
	{
		if (CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[action].CanBeTaughtByComputerPlayer &&
		    !ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_MAGIC, action))
		{
			count++;
		}
	}
	return count;
}
#endif

bool32_t CreatureMental::FillInFirstNormalActionLeftToLearn(CREATURE_ACTION_LEARNING_TYPE* type, unsigned long* action)
{
	for (unsigned long i = 0; i < CREATURE_ACTION_KNOWN_ABOUT_LAST; i++)
	{
		if (CreatureActionKnownAboutEntry::GetNormalActionKnownAboutInfo()[i].CanBeTaughtByComputerPlayer &&
		    !ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_NORMAL, i))
		{
			*type = CREATURE_ACTION_LEARNING_TYPE_NORMAL;
			*action = i;
			return true;
		}
	}
	return false;
}

bool32_t CreatureMental::FillInFirstAggressiveMagicActionLeftToLearn(CREATURE_ACTION_LEARNING_TYPE* type,
                                                                     unsigned long*                 action)
{
	for (unsigned long i = 0; i < MAGIC_TYPE_LAST; i++)
	{
		if (CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[i].CanBeTaughtByComputerPlayer &&
		    !ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_MAGIC, i) &&
		    GMagicEffectInfo::GetInfo()[i].PerceivedPlayerDesire == CREATURE_DESIRE_ANGER)
		{
			GMagicInfo* info = GMagicInfo::Infos[i];
			if (info->GetSpellSeedInfo() != NULL && info->GetSpellSeedInfo()->Enabled)
			{
				*type = CREATURE_ACTION_LEARNING_TYPE_MAGIC;
				*action = i;
				return true;
			}
		}
	}
	return false;
}

bool32_t CreatureMental::FillInFirstCompassionateMagicActionLeftToLearn(CREATURE_ACTION_LEARNING_TYPE* type,
                                                                        unsigned long*                 action)
{
	for (unsigned long i = 0; i < MAGIC_TYPE_LAST; i++)
	{
		if (CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[i].CanBeTaughtByComputerPlayer &&
		    !ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_MAGIC, i) &&
		    GMagicEffectInfo::GetInfo()[i].PerceivedPlayerDesire == CREATURE_DESIRE_COMPASSION)
		{
			GMagicInfo* info = GMagicInfo::Infos[i];
			if (info->GetSpellSeedInfo() != NULL && info->GetSpellSeedInfo()->Enabled)
			{
				*type = CREATURE_ACTION_LEARNING_TYPE_MAGIC;
				*action = i;
				return true;
			}
		}
	}
	return false;
}

bool32_t CreatureMental::FillInFirstImpressiveMagicActionLeftToLearn(CREATURE_ACTION_LEARNING_TYPE* type,
                                                                     unsigned long*                 action)
{
	for (unsigned long i = 0; i < MAGIC_TYPE_LAST; i++)
	{
		if (CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[i].CanBeTaughtByComputerPlayer &&
		    !ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_MAGIC, i))
		{
			GMagicInfo* info = GMagicInfo::Infos[i];
			if (info->GetSpellSeedInfo() != NULL && info->GetSpellSeedInfo()->Enabled)
			{
				*type = CREATURE_ACTION_LEARNING_TYPE_MAGIC;
				*action = i;
				return true;
			}
		}
	}
	return false;
}

#ifdef VERSION_BW1WCI
float Creature::NumTimesMagicActionMustBeSeenBeforeItIsLearnt(unsigned long magic_type)
{
	if (magic_type < MAGIC_TYPE_LAST)
	{
		float timesToSee =
			CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[magic_type].NumTimesToSeeBeforeLearnt;
		float timesNeeded = timesToSee * GetInfo()->TimesToSeeBeforeLearntScale;
		if (ConfinedToObject)
		{
			if (CreatureActionPrerequisite::Table[CREATURE_ACTION_LEARNING_TYPE_MAGIC][magic_type].Type ==
			    CREATURE_ACTION_LEARNING_TYPE_NONE)
			{
				timesNeeded = timesToSee * CONFINED_CREATURE_TIMES_TO_SEE_SCALE;
			}
			else
			{
				timesNeeded = timesToSee;
			}
		}
		return floor(timesNeeded);
	}
	return 0.0f;
}
#endif
