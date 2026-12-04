#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "ColourConstants.h" /* For White */

#include "Creature.h"
#include "CreatureMental.h"
#include "CreatureMentalBelief.h"
#include "Object.h"

static const bool32_t lessonForcedByPlayer = false;
static const bool32_t stopCurrentAction = true;

void Creature::ShowLessonGeneral(CreatureBelief*, long)
{
	ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, NULL, CREATURE_SHOW_LEARNT_LESSON,
	                            mind->GetBeliefAboutObject(this), NULL, lessonForcedByPlayer, stopCurrentAction);
}

void Creature::ShowLessonPickUp(CreatureBelief*, long) {}

void Creature::ShowLessonThrow(CreatureBelief*, long)
{
	CreatureBelief* pickupObjectBelief = GetNearbyObject(&GameThingWithPos::CanBePickedUpByCreature, NULL, NULL);
	if (pickupObjectBelief != NULL)
	{
		ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, mind->GetBeliefAboutObject(this),
		                            CREATURE_PRACTICE_THROW, pickupObjectBelief, NULL, lessonForcedByPlayer,
		                            stopCurrentAction);
	}
}

#ifndef VERSION_BW1W100
void Creature::MakeCreatureUseObject(CreatureBelief* object_belief, long)
{
	Object* targetObject = dynamic_cast<Object*>(object_belief->Pointer);
	ForceMeToActOnObject(targetObject);
}
#endif

void Creature::ShowLessonStomp(CreatureBelief*, long)
{
	CreatureBelief* stompTargetBelief = GetNearbyObject(&GameThingWithPos::CanBeStompedOnByCreature, NULL, NULL);
	if (stompTargetBelief != NULL && mind->desires.IsActivated(CREATURE_DESIRE_ANGER))
	{
		ForceActivityAndForceAction(CREATURE_DESIRE_ANGER, NULL, CREATURE_STOMP, stompTargetBelief, NULL,
		                            lessonForcedByPlayer, stopCurrentAction);
	}
}

void Creature::ShowLessonDance(CreatureBelief*, long)
{
	ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, NULL, CREATURE_PRACTICE_DANCE,
	                            mind->GetBeliefAboutObject(this), NULL, lessonForcedByPlayer, stopCurrentAction);
}

void Creature::MakeCreatureFollowHand(CreatureBelief*, long)
{
	ForceActivityAndForceAction(CREATURE_DESIRE_TO_IDLE_AROUND_WITH_PLAYER, NULL, CREATURE_GO_TO_HAND,
	                            mind->GetBeliefAboutObject(this), NULL, lessonForcedByPlayer, stopCurrentAction);
}

void Creature::ShowLessonRun(CreatureBelief* destination_belief, long)
{
	ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, NULL, CREATURE_RUN_TO_OBJECT, destination_belief, NULL,
	                            lessonForcedByPlayer, stopCurrentAction);
}
