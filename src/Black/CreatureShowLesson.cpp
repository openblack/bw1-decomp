#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "ColourConstants.h" /* For White */

#include "Creature.h"
#include "CreatureMental.h"
#include "CreatureMentalBelief.h"
#include "Object.h"

void Creature::ShowLessonGeneral(CreatureBelief* belief, long data)
{
	ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, NULL, CREATURE_SHOW_LEARNT_LESSON,
	                            mind->GetBeliefAboutObject(this), NULL, false, true);
}

void Creature::ShowLessonPickUp(CreatureBelief* belief, long data) {}

void Creature::ShowLessonThrow(CreatureBelief* belief, long data)
{
	CreatureBelief* object = GetNearbyObject(&GameThingWithPos::CanBePickedUpByCreature, NULL, NULL);
	if (object != NULL)
	{
		ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, mind->GetBeliefAboutObject(this),
		                            CREATURE_PRACTICE_THROW, object, NULL, false, true);
	}
}

void Creature::MakeCreatureUseObject(CreatureBelief* belief, long data)
{
	ForceMeToActOnObject(dynamic_cast<Object*>(belief->Pointer));
}

void Creature::ShowLessonStomp(CreatureBelief* belief, long data)
{
	CreatureBelief* object = GetNearbyObject(&GameThingWithPos::CanBeStompedOnByCreature, NULL, NULL);
	if (object != NULL && mind->desires.IsActivated(CREATURE_DESIRE_ANGER))
	{
		ForceActivityAndForceAction(CREATURE_DESIRE_ANGER, NULL, CREATURE_STOMP, object, NULL, false, true);
	}
}

void Creature::ShowLessonDance(CreatureBelief* belief, long data)
{
	ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, NULL, CREATURE_PRACTICE_DANCE,
	                            mind->GetBeliefAboutObject(this), NULL, false, true);
}

void Creature::MakeCreatureFollowHand(CreatureBelief* belief, long data)
{
	ForceActivityAndForceAction(CREATURE_DESIRE_TO_IDLE_AROUND_WITH_PLAYER, NULL, CREATURE_GO_TO_HAND,
	                            mind->GetBeliefAboutObject(this), NULL, false, true);
}

void Creature::ShowLessonRun(CreatureBelief* belief, long data)
{
	ForceActivityAndForceAction(CREATURE_DESIRE_CURIOSITY, NULL, CREATURE_RUN_TO_OBJECT, belief, NULL, false, true);
}
