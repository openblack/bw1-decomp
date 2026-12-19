const float MinimumUsefulness = 0.1f;

#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "CreatureMental.h"

#include "ColourConstants.h" /* For White */

#include "Creature.h"
#include "CreatureDesireTableEntry.h"
#include "CreatureInitialDesireInfo.h"
#include "CreatureMentalBelief.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"
#include "Object.h"
#include "Town.h"
#include "Utils.h"

float CreatureMental::GetActivityObjectUsefulness(CreatureBelief* object, CREATURE_DESIRES desire)
{
	if (desire < NUM_CREATURE_DESIRES && CreatureInitialDesireInfo::GetInfo()[desire].Social != false &&
	    object->AssociatedBeliefs.count == 0 && object->GetType() != CREATURE_BELIEF_TYPE_CREATURE)
	{
		return 0.0f;
	}

	GInterfaceStatus* status = creature.Get()->GetInterfaceStatusLeashOn();
	if (status != NULL && status->LeashStatus->ObjectAttachedTo != NULL)
	{
		CreatureBelief* belief = GetBeliefAboutObject(status->LeashStatus->ObjectAttachedTo);
		if (belief != NULL)
		{
			CreatureBelief* associated = creature.Get()->AddBeliefAboutAssociatedObject(belief);
			if (associated != NULL && associated != object)
			{
				return 0.0f;
			}
		}
	}

	if (creature.Get()->IsConfinedToArea() != false)
	{
		float distance = GUtils::GetDistanceInMetres(creature.Get()->Pos, object->Pos);
#ifdef VERSION_BW1WCI
		if (distance > creature.Get()->ConfinementRadius * CREATURE_MENTAL_CONFINEMENT_RADIUS_SCALE &&
#else
		if (distance > creature.Get()->ConfinementRadius &&
#endif
		    (desire != CREATURE_DESIRE_TO_HANG_AROUND_AT_HOME || object->Pointer->IsCitadelPart() == false))
		{
			return 0.0f;
		}
	}

	if (desire == CREATURE_DESIRE_ANGER)
	{
		if (object->Pointer != NULL && object->Pointer->IsCreature() != false)
		{
			Creature* other = object->Pointer->CastCreature();
			if (other != NULL && (creature.Get()->Friends.IsThisInList(other) != false ||
			                      other->Friends.IsThisInList(creature.Get()) != false))
			{
				return 0.0f;
			}
		}
#ifdef VERSION_BW1WCI
		if (status != NULL && status->LeashStatus->ObjectAttachedTo != NULL &&
		    status->LeashStatus->LeashType == LEASH_TYPE_EVIL && object->Pointer != NULL)
		{
			Town* town = dynamic_cast<Town*>(object->Pointer);
			if (town != NULL && status->LeashStatus->ObjectAttachedTo->GetTown() == town)
			{
				return 1.0f;
			}
		}
#endif
	}

	DecisionTreeCollection* collection = &decision_tree_collection;
	return collection->ConvertUtilityToUsefulness(collection->GetActivityObjectUtility(object, desire));
}

float CreatureMental::GetObjectToActOnUsefulness(CreatureBelief* object, CREATURE_DESIRES desire)
{
	if (creature.Get()->IsConfinedToArea() != false)
	{
		float distance = GUtils::GetDistanceInMetres(creature.Get()->Pos, object->Pos);
		if (distance > creature.Get()->ConfinementRadius &&
		    (desire != CREATURE_DESIRE_TO_HANG_AROUND_AT_HOME || object->Pointer->IsCitadelPart() == false))
		{
			return 0.0f;
		}
	}

	float multiplier = 1.0f;
	float (GameThingWithPos::*usefulnessMultiplier)(Creature* creature) =
		CreatureDesireTableEntry::Table[desire].UsefulnessMultiplier;
	if (usefulnessMultiplier != NULL)
	{
		multiplier = (object->Pointer->*usefulnessMultiplier)(creature.Get());
	}

	if (desire == CREATURE_DESIRE_CURIOSITY)
	{
		Object* thing = dynamic_cast<Object*>(object->GetPointer());
		if (thing != NULL && thing->IsDoingSomethingInteresting(creature.Get()) == false &&
		    ObjectsInspected.Inspected[thing->GetCreatureBeliefType()] != false)
		{
			multiplier = CREATURE_MENTAL_INSPECTED_OBJECT_USEFULNESS;
		}
	}

	float                   distancePriority = CalculateDistancePriority(desire, object);
	DecisionTreeCollection* collection = &decision_tree_collection;
	float usefulness = collection->ConvertUtilityToUsefulness(collection->GetActionObjectUtility(object, desire));
	return usefulness * distancePriority * multiplier;
}

#ifndef VERSION_BW1W100
float CreatureMental::GetUsefulnessOfUsingObject(CreatureBelief* object, CREATURE_ACTION action,
                                                 CreatureBelief* object_to_act_on)
{
	return MinimumUsefulness;
}
#endif

float CreatureMental::GetUsefulnessOfUsingObject(CreatureBelief* object, CREATURE_ACTION action)
{
	return MinimumUsefulness;
}
