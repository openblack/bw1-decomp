#include "MaxFloat.h"
#include "CreatureDesireTableEntry.h"
#include "CreaturePlanConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"

#include "ColourConstants.h" /* For White */
#include "Creature.h"        /* For struct Creature */
#include "CreatureMental.h"  /* For struct CreatureMental */

bool32_t Creature::ForceActivityAndDecideAction(CREATURE_DESIRES desire, CreatureBelief* activity_object)
{
	FinishActionUnsuccessfully(NULL, 1, 1);
	mind->desires.MakeDesireFullyDominant(desire, GetInfo());
	CreaturePlan plan;
	plan.CreatureDesire = desire;
	plan.ActivityObject = activity_object;
	plan.ActivityPriority = 1.0f;
	FindBestActionForPlan(plan);
	if (plan.IsValid())
	{
		ConstructCurrentPlanFromPlan(plan, false);
		return true;
	}
	return false;
}

void Creature::ForceActivityAndForceAction(CREATURE_DESIRES desire, CreatureBelief* activity_object,
                                           CREATURE_ACTION action, CreatureBelief* object_to_act_on,
                                           CreatureBelief* object_to_use, bool32_t forced_by_player,
                                           bool32_t stop_current_action)
{
	CreaturePlan plan(desire, action, activity_object, object_to_act_on, object_to_use, MaxFloat);
	ForceActivityAndForceAction(plan, forced_by_player, stop_current_action);
}

void Creature::ForceActivityAndForceAction(CreaturePlan& plan, bool32_t forced_by_player, bool32_t stop_current_action)
{
#ifdef VERSION_BW1WCI
	if (Fainted && !(Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT))
	{
		return;
	}
#endif // VERSION_BW1WCI
	if (reaction.Get() != NULL)
	{
		StopReacting();
	}
	FinishActionUnsuccessfully("stopping because new action forcing me", stop_current_action, stop_current_action);
	mind->agenda.CurrentPlan = plan;
	if (mind->agenda.ConstructSubActionsFromActionAgenda(mind->agenda.CurrentPlan.creature_action))
	{
		CopyPlanToPreviousContext(forced_by_player);
		mind->desires.SuppressDesiresAfterDecidingOnActivity(mind->agenda.CurrentPlan.CreatureDesire);
		ActionForced = true;
	}
}

void Creature::CommandActivityAndAction(CREATURE_DESIRES desire, CreatureBelief* activity_object,
                                        CREATURE_ACTION action, CreatureBelief* object_to_act_on,
                                        CreatureBelief* object_to_use)
{
	ForceActivityAndForceAction(desire, activity_object, action, object_to_act_on, object_to_use, true, true);
	mind->agenda.CommandState.Commanded = true;
}

float CreatureMental::CalculateDesirabilityOfProposedActivity(CREATURE_DESIRES  desire,
                                                              GameThingWithPos* activity_object)
{
	CreatureBelief*                 belief = AddBeliefAboutObject(creature.Get(), activity_object);
	float                           distancePriority = CalculateDistancePriority(desire, belief);
	float                           desireLevel = desires.Levels[desire];
	BoundedNumber<PercentageBounds> desirability;
	desirability = GetActivityObjectUsefulness(belief, desire) * desireLevel * distancePriority;
	return desirability;
}

float CreatureMental::CalculateDesirabilityOfProposedAction(CREATURE_DESIRES desire, GameThingWithPos* activity_object,
                                                            CREATURE_ACTION action, GameThingWithPos* object_to_act_on,
                                                            GameThingWithPos* object_to_use)
{
	CreatureBelief* activityObject = NULL;
	CreatureBelief* objectToActOn = AddBeliefAboutObject(creature.Get(), object_to_act_on);
	if (!CreatureDesireTableEntry::Table[desire].NeedsSeparateObjectToActOn)
	{
		activityObject = AddBeliefAboutObject(creature.Get(), activity_object);
	}
	CreaturePlan                    plan(desire, action, activityObject, objectToActOn, NULL, 0.0f);
	BoundedNumber<PercentageBounds> priority;
	priority = creature.Get()->GetActionPriority(action, plan);
	if (object_to_use != NULL)
	{
		CreatureBelief* objectToUse = AddBeliefAboutObject(creature.Get(), object_to_use);
		priority *= GetUsefulnessOfUsingObject(objectToUse, action);
	}
	else
	{
		priority *= MinimumUsefulness;
	}
	priority += creature.Get()->GetActionPriorityModificationFromWhenLastDone(action);
	return priority;
}

float CreatureMental::CalculateDesirabilityOfBestAction(CREATURE_DESIRES desire, GameThingWithPos* activity_object)
{
	CreatureBelief* belief = activity_object ? AddBeliefAboutObject(creature.Get(), activity_object) : NULL;
	CreaturePlan    plan;
	plan.CreatureDesire = desire;
	plan.ActivityObject = belief;
	plan.ActivityPriority = 1.0f;
	creature.Get()->FindBestActionForPlan(plan);
	if (plan.IsValid())
	{
		return plan.ActionPriority;
	}
	return 0.0f;
}

float CreatureMental::CalculateRelativeDesirabilityOfProposedAction(CREATURE_DESIRES  desire,
                                                                    GameThingWithPos* activity_object,
                                                                    CREATURE_ACTION   action,
                                                                    GameThingWithPos* object_to_act_on,
                                                                    GameThingWithPos* object_to_use)
{
	float actionDesirability =
		CalculateDesirabilityOfProposedAction(desire, activity_object, action, object_to_act_on, object_to_use);
	float bestActionDesirability = CalculateDesirabilityOfBestAction(desire, activity_object);
	return actionDesirability - bestActionDesirability;
}

uint32_t Creature::CreatureActionIndex[NUM_CREATURE_ACTIONS];

void Creature::ComputeActionIndices()
{
	for (uint32_t i = 0; i < NUM_CREATURE_ACTIONS; i++)
	{
		CreatureActionIndex[i] = 0;
	}
	for (uint32_t desire = 0; desire < NUM_CREATURE_DESIRES; desire++)
	{
		for (uint32_t j = 0; j < MAX_NUM_ACTIONS_FOR_EACH_DESIRE; j++)
		{
			CreatureActionIndex[CreatureDesireActionEntry::g_CreatureDesireActionEntries[desire].Actions[j]] = j;
		}
	}
}
