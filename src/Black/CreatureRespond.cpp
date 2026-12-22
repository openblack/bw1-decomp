#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "Creature.h"
#include "CreatureForcedAction.h"
#include "CreatureMental.h"
#include "CreatureMentalBelief.h"

bool32_t Creature::DecideToRespondToCreature(CreatureBeliefAboutCreature* belief)
{
	CreatureDesiresTried desiresTried;
	return DecideToRespondToCreature(belief, desiresTried);
}

bool32_t Creature::DecideToRespondToCreature(CreatureBeliefAboutCreature* belief, CreatureDesiresTried& desires_tried)
{
	Object*              object = dynamic_cast<Object*>(belief->Pointer);
	Creature*            other = dynamic_cast<Creature*>(object);
	CreatureDesiresTried otherDesiresTried;
	CREATURE_DESIRES     desire = mind->FindBestGoalForActivityObject(belief, desires_tried);
	CREATURE_DESIRES     otherDesire =
		other->mind->FindBestGoalForActivityObject(other->mind->AddBeliefAboutObject(other, this), otherDesiresTried);
	if (desire < INVALID_CREATURE_DESIRE)
	{
		if (desire == CREATURE_DESIRE_ANGER)
		{
			ForceActivityAndDecideAction(CREATURE_DESIRE_ANGER, belief);
			return true;
		}
		if (otherDesire == CREATURE_DESIRE_ANGER)
		{
			float anger = mind->CalculateDesirabilityOfProposedActivity(CREATURE_DESIRE_ANGER, other);
			float fear = mind->CalculateDesirabilityOfProposedActivity(CREATURE_DESIRE_FEAR, other);
			if (anger > fear)
				ForceActivityAndDecideAction(CREATURE_DESIRE_ANGER, belief);
			else
				ForceActivityAndDecideAction(CREATURE_DESIRE_FEAR, belief);
			return true;
		}
		if (desire == CREATURE_DESIRE_FEAR)
		{
			if (otherDesire == CREATURE_DESIRE_FEAR && IsDominantCreature(other))
			{
				desires_tried.Push(CREATURE_DESIRE_FEAR);
				return DecideToRespondToCreature(belief, desires_tried);
			}
			ForceActivityAndDecideAction(CREATURE_DESIRE_FEAR, belief);
			return true;
		}
		ForceActivityAndDecideAction(desire, belief);
		return true;
	}
	return false;
}

int Creature::RespondToGeneralRequest(Creature* requester)
{
	CREATURE_ACTION action = mind->agenda.CurrentPlan.creature_action;
	if (action == CREATURE_DEAD || action == CREATURE_DEAD_FOREVER)
		return CREATURE_RESPONSE_REFUSE;
	if (requester != NULL && IsControlledByScript() != requester->IsControlledByScript())
		return CREATURE_RESPONSE_REFUSE;
	if (mind->agenda.SubActionAgenda.Partner == requester)
		return CREATURE_RESPONSE_ALREADY_PARTNER;
	return mind->agenda.SubActionAgenda.Partner == NULL ? CREATURE_RESPONSE_UNDECIDED : CREATURE_RESPONSE_REFUSE;
}

int Creature::RespondToRequestToFight(Creature* requester)
{
	float ratio = GetHeight() / requester->GetHeight();
	if (ratio < CREATURE_FIGHT_MIN_HEIGHT_RATIO || ratio > CREATURE_FIGHT_MAX_HEIGHT_RATIO)
		return CREATURE_RESPONSE_REFUSE;
	int response = RespondToGeneralRequest(requester);
	return response == 3 ? 0 : response;
}

int Creature::RespondToRequestToPlay(Creature* requester)
{
	int response = RespondToGeneralRequest(requester);
	if (response != CREATURE_RESPONSE_UNDECIDED)
		return response;
	if (CreatureForcedAction::InProgress)
		return CREATURE_RESPONSE_ACCEPT;
	CREATURE_DESIRES desires[4] = {CREATURE_DESIRE_TO_PLAY, CREATURE_DESIRE_TO_BE_FRIENDS, CREATURE_DESIRE_FEAR,
	                               CREATURE_DESIRE_ANGER};
	CREATURE_DESIRES bestDesire = INVALID_CREATURE_DESIRE;
	float            bestDesirability = 0.0f;
	for (int i = 0; i < 4; i++)
	{
		float desirability = mind->CalculateDesirabilityOfProposedActivity(desires[i], requester);
		if (desirability > bestDesirability)
		{
			bestDesirability = desirability;
			bestDesire = desires[i];
		}
	}
	if (bestDesire == CREATURE_DESIRE_TO_PLAY || bestDesire == CREATURE_DESIRE_TO_BE_FRIENDS)
		return CREATURE_RESPONSE_ACCEPT;
	SendCandidateHelpScript(CREATURE_HELP_TYPE_FAILURE_EXPLANATION,
	                        CREATURE_FAILURE_EXPLANATION_OPPONENT_REFUSED_TO_PLAY, NULL, NULL, 0);
	return CREATURE_RESPONSE_REFUSE;
}

int Creature::RespondToRequestToLearnFromFriend(Creature* requester)
{
	int response = RespondToGeneralRequest(requester);
	if (response != CREATURE_RESPONSE_UNDECIDED)
		return response;
	if (CreatureForcedAction::InProgress)
		return CREATURE_RESPONSE_ACCEPT;
	CREATURE_DESIRES desires[3] = {CREATURE_DESIRE_CURIOSITY, CREATURE_DESIRE_FEAR, CREATURE_DESIRE_ANGER};
	CREATURE_DESIRES bestDesire = INVALID_CREATURE_DESIRE;
	float            bestDesirability = 0.0f;
	for (int i = 0; i < 3; i++)
	{
		float desirability = mind->CalculateDesirabilityOfProposedActivity(desires[i], requester);
		if (desirability > bestDesirability)
		{
			bestDesirability = desirability;
			bestDesire = desires[i];
		}
	}
	if (bestDesire == CREATURE_DESIRE_CURIOSITY)
		return CREATURE_RESPONSE_ACCEPT;
	SendCandidateHelpScript(CREATURE_HELP_TYPE_FAILURE_EXPLANATION,
	                        CREATURE_FAILURE_EXPLANATION_OPPONENT_REFUSED_TO_BE_FRIENDS, NULL, NULL, 0);
	return CREATURE_RESPONSE_REFUSE;
}

int Creature::RespondToRequestToBeFriends(Creature* requester)
{
#ifdef VERSION_BW1WCI
	if (mind->agenda.MimicState.Mimicking || requester->mind->agenda.MimicState.Mimicking)
		return CREATURE_RESPONSE_REFUSE;
	if (HasPhysicalProblem() || requester->HasPhysicalProblem())
		return CREATURE_RESPONSE_REFUSE;
#endif
	int response = RespondToGeneralRequest(requester);
	if (response != CREATURE_RESPONSE_UNDECIDED)
		return response;
	if (CreatureForcedAction::InProgress)
		return CREATURE_RESPONSE_ACCEPT;
	CREATURE_DESIRES desires[3] = {CREATURE_DESIRE_TO_BE_FRIENDS, CREATURE_DESIRE_FEAR, CREATURE_DESIRE_ANGER};
	CREATURE_DESIRES bestDesire = INVALID_CREATURE_DESIRE;
	float            bestDesirability = 0.0f;
	for (int i = 0; i < 3; i++)
	{
		float desirability = mind->CalculateDesirabilityOfProposedActivity(desires[i], requester);
		if (desirability > bestDesirability)
		{
			bestDesirability = desirability;
			bestDesire = desires[i];
		}
	}
	if (bestDesire == CREATURE_DESIRE_TO_BE_FRIENDS)
		return CREATURE_RESPONSE_ACCEPT;
	SendCandidateHelpScript(CREATURE_HELP_TYPE_FAILURE_EXPLANATION,
	                        CREATURE_FAILURE_EXPLANATION_OPPONENT_REFUSED_TO_BE_FRIENDS, NULL, NULL, 0);
	return CREATURE_RESPONSE_REFUSE;
}
