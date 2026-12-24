#include "GameTimeConstants.h"

#include "ColourConstants.h"      /* For White */
#include "Creature.h"             /* For struct Creature */
#include "CreatureActionInfo.h"   /* For struct CreatureActionInfo */
#include "CreatureMental.h"       /* For struct CreatureMental */
#include "CreatureMentalBelief.h" /* For struct CreatureBelief */
#include "CreaturePhysical.h"     /* For struct CreaturePhysical */
#include "GameInfo.h"             /* For struct GGameInfo */
#include "InterfaceStatus.h"      /* For struct GInterfaceStatus */
#include "Town.h"                 /* For struct Town */
#include "Utils.h"                /* For GUtils::GetDistanceInMetres */

#include <assert.h> /* For static_assert */
#include <minmax.h>

#define NUM_CREATURE_ACTION_SAMPLES 20

struct CreatureActionSampleStack
{
	float    Samples[NUM_CREATURE_ACTION_SAMPLES]; /* 0x0 */
	uint32_t NextSlot;                             /* 0x50 */
	uint32_t Size;

	// Non-virtual methods

	// BW1W120 inlined BW1M119 null
	void Clear()
	{
		NextSlot = 0;
		Size = 0;
	}
	// BW1W120 inlined BW1M119 null
	float& GetNth(unsigned long n)
	{
		long index = NextSlot - 1 - n;
		if (index < 0)
		{
			index += NUM_CREATURE_ACTION_SAMPLES;
		}
		return Samples[index];
	}
};
static_assert(sizeof(CreatureActionSampleStack) == 0x58, "Data type is of wrong size");

struct CreatureActionSamples
{
	CreatureActionSampleStack Stacks[NUM_CREATURE_ACTIONS];

	// Constructors

	// BW1W120 004c3a50 BW1M119 null
	CreatureActionSamples();
};

CreatureActionOpinions::CreatureActionOpinions(const CreatureInfo* info)
{
	for (uint32_t i = 0; i < NUM_CREATURE_ACTIONS; i++)
	{
		entries[i] = CreatureActionInfo::g_CreatureActionInfos[i].InitialOpinion;
	}
}

CreatureActionContext::CreatureActionContext(CreatureContext& context, float priority)
{
	for (int i = 0; i < NUM_ACTION_CONTEXT_VALUES; i++)
	{
		start.Values[i] = context.ActionContextStart[i];
	}
	Priority = priority;
}

float Creature::GetActionPriority(CREATURE_ACTION action, CreaturePlan& plan)
{
	if (IsConfinedToArea() && mind->agenda.ActionUnavailableWhenConfined[action] != false)
	{
		return 0.0f;
	}
	return ((mind->ActionOpinions.entries[action] + 1.0f) * 0.5f) * 0.005f + 0.5f;
}

void Creature::UpdateActionPriority()
{
	GetActionPriority(
		(CREATURE_ACTION)ActionPriorityUpdateIndex,
		mind->agenda.PlanState.plans[CreatureActionInfo::g_CreatureActionInfos[ActionPriorityUpdateIndex].PlanIndex]);
	ActionPriorityUpdateIndex++;
	if (ActionPriorityUpdateIndex >= NUM_CREATURE_ACTIONS)
	{
		ActionPriorityUpdateIndex = 0;
	}
}

CreatureActionSamples::CreatureActionSamples()
{
	for (int i = 0; i < NUM_CREATURE_ACTIONS; i++)
	{
		Stacks[i].Clear();
	}
	for (int action = 0; action < NUM_CREATURE_ACTIONS; action++)
	{
		for (uint32_t n = 0; n < NUM_CREATURE_ACTION_SAMPLES; n++)
		{
			Stacks[action].GetNth(n) = 0.0f;
		}
	}
}

void Creature::ConsiderSamplingWeighting(CREATURE_ACTION action, float weight) {}

float Creature::ConstantActionSource(CreaturePlan& plan)
{
	return 0.2f;
}

float Creature::HowMuchFasterIsObjectThanMe(CreaturePlan& plan)
{
	if (plan.ObjectToActOn != NULL)
	{
		float faster = plan.ObjectToActOn->GetPointer()->GetSpeedInMetres() - GetSpeedInMetres();
		CLAMP(faster, -1.0f, 1.0f);
		return faster;
	}
	return 0.0f;
}

float Creature::HowInterestingIsObject(CreaturePlan& plan)
{
	if (plan.ObjectToActOn != NULL)
	{
		float interest = mind->GetObjectToActOnUsefulness(plan.ObjectToActOn, CREATURE_DESIRE_CURIOSITY);
		CLAMP(interest, -1.0f, 1.0f);
		return interest;
	}
	return 0.0f;
}

float Creature::HowEdibleIsObjectAfterCrush(CreaturePlan& plan)
{
	return 0.0f;
}

float Creature::HowNearIsHome(CreaturePlan& plan)
{
	float distance = GUtils::GetDistanceInMetres(Pos, HomePos);
	distance = min(distance, 250.0f);
	return (1.0f - distance / 250.0f) * 2.0f - 1.0f;
}

float Creature::HowDangerousIsObject(CreaturePlan& plan)
{
	return 0.0f;
}

float Creature::HowMuchStrongerIsOpponentThanMe(CreaturePlan& plan)
{
	if (plan.ObjectToActOn != NULL)
	{
		Creature* opponent = dynamic_cast<Creature*>(plan.ObjectToActOn->GetPointer());
		if (opponent != NULL)
		{
			float opponentStrength = opponent->physical->strength;
			float stronger = opponentStrength - physical->strength;
			CLAMP(stronger, -1.0f, 1.0f);
			return stronger;
		}
	}
	return 0.0f;
}

float Creature::HowMuchMoreLifeHasOpponentThanMe(CreaturePlan& plan)
{
	if (plan.ObjectToActOn != NULL)
	{
		Creature* opponent = dynamic_cast<Creature*>(plan.ObjectToActOn->GetPointer());
		if (opponent != NULL)
		{
			float myLife = GetLife();
			float moreLife = opponent->GetLife() - myLife;
			CLAMP(moreLife, -1.0f, 1.0f);
			return moreLife;
		}
	}
	return 0.0f;
}

float Creature::HowManyDangerousSpellsOpponentKnows(CreaturePlan& plan)
{
	if (plan.ObjectToActOn != NULL)
	{
		Creature* opponent = dynamic_cast<Creature*>(plan.ObjectToActOn->GetPointer());
		if (opponent != NULL)
		{
			uint32_t known = 0;
			for (uint32_t spell = 0; spell < MAGIC_TYPE_LAST; spell++)
			{
				known += opponent->mind->ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_MAGIC, spell);
			}
			return known / (float)MAGIC_TYPE_LAST;
		}
	}
	return 0.0f;
}

float Creature::HowNearIsPlayer(CreaturePlan& plan)
{
	if (GetPlayer() != NULL)
	{
		float distance = GUtils::GetDistanceInMetres(Pos, GetNearestCameraInterfaceStatus()->Pos);
		distance = min(distance, 500.0f);
		return 1.0f - distance / 500.0f;
	}
	return 0.0f;
}

float Creature::HowNearIsSea(CreaturePlan& plan)
{
	MapCoords sea;
	sea.Clear();
	if (mind->ExplorationMap.FindNearest(REGION_TYPE_WATER, Pos, &sea, PREFERENCE_THAT_REGION_HAS_NOT_BEEN_VISITED_1,
	                                     1))
	{
		float distance = GUtils::GetDistanceInMetres(Pos, sea);
		distance = min(distance, 300.0f);
		return (1.0f - distance / 300.0f) * 1.5f - 1.0f;
	}
	return -1.0f;
}

float Creature::HowMuchEnergy(CreaturePlan& plan)
{
	return physical->Energy - 1.0f;
}

float Creature::HowDamagedIsObject(CreaturePlan& plan)
{
	if (plan.ObjectToActOn != NULL)
	{
		return 1.0f - plan.ObjectToActOn->GetPointer()->GetLife();
	}
	return 0.0f;
}

float Creature::HowImpressedIsObject(CreaturePlan& plan)
{
	if (plan.ObjectToActOn != NULL)
	{
		Town* town = plan.ObjectToActOn->GetPointer()->GetTown();
		if (town != NULL)
		{
			float belief = town->GetBeliefInPlayer(GetPlayer());
			CLAMP(belief, 0.0f, 1.0f);
			return belief;
		}
	}
	return 0.0f;
}

float Creature::HowMuchDangerNearMe(CreaturePlan& plan)
{
	return 0.0f;
}

float Creature::HowAbusiveIsPlayer(CreaturePlan& plan)
{
	return -mind->AttitudeToPlayer.HowNicePlayerHasBeenToMe;
}

float Creature::HowNeglectfulIsPlayer(CreaturePlan& plan)
{
	float neglect =
		mind->AttitudeToPlayer.TicksSinceAttention / GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(120.0f);
	CLAMP(neglect, 0.0f, 1.0f);
	return neglect;
}

float Creature::HowMuchDangerNearObject(CreaturePlan& plan)
{
	return 0.0f;
}

float Creature::HowNearIsCamera(CreaturePlan& plan)
{
	if (GetPlayer() != NULL)
	{
		LHPoint   cameraPos = GetNearestCameraInterfaceStatus()->GetCameraPos();
		MapCoords camera;
		camera.SetX(cameraPos.x);
		camera.SetZ(cameraPos.z);
		camera.SetAltitude(0.0f);
		float distance = GUtils::GetDistanceInMetres(Pos, camera);
		distance = min(distance, 250.0f);
		return 1.0f - distance / 250.0f;
	}
	return 0.0f;
}

float Creature::HowMuchFriendNeedsToKnowFireball(CreaturePlan& plan)
{
	if (plan.ObjectToActOn != NULL)
	{
		Creature* friendCreature = dynamic_cast<Creature*>(plan.ObjectToActOn->GetPointer());
		if (friendCreature != NULL)
		{
			float skill = friendCreature->mind->learning.GetSkillAtAction(CREATURE_CAST_FIREBALL);
			CLAMP(skill, 0.0f, 1.0f);
			return skill;
		}
	}
	return 0.0f;
}

float Creature::HowMuchFriendNeedsToKnowLightning(CreaturePlan& plan)
{
	if (plan.ObjectToActOn != NULL)
	{
		Creature* friendCreature = dynamic_cast<Creature*>(plan.ObjectToActOn->GetPointer());
		if (friendCreature != NULL)
		{
			float skill = friendCreature->mind->learning.GetSkillAtAction(CREATURE_CAST_LIGHTNING_BOLT);
			CLAMP(skill, 0.0f, 1.0f);
			return skill;
		}
	}
	return 0.0f;
}

float Creature::HowMuchFriendNeedsToKnowMagicFood(CreaturePlan& plan)
{
	if (plan.ObjectToActOn != NULL)
	{
		Creature* friendCreature = dynamic_cast<Creature*>(plan.ObjectToActOn->GetPointer());
		if (friendCreature != NULL)
		{
			float skill = friendCreature->mind->learning.GetSkillAtAction(CREATURE_CAST_MAGIC_FOOD);
			CLAMP(skill, 0.0f, 1.0f);
			return skill;
		}
	}
	return 0.0f;
}

float Creature::HowMuchFriendNeedsToKnowMagicWood(CreaturePlan& plan)
{
	if (plan.ObjectToActOn != NULL)
	{
		Creature* friendCreature = dynamic_cast<Creature*>(plan.ObjectToActOn->GetPointer());
		if (friendCreature != NULL)
		{
			float skill = friendCreature->mind->learning.GetSkillAtAction(CREATURE_CAST_MAGIC_WOOD);
			CLAMP(skill, 0.0f, 1.0f);
			return skill;
		}
	}
	return 0.0f;
}

float Creature::HowHungryIsFriend(CreaturePlan& plan)
{
	if (plan.ObjectToActOn != NULL)
	{
		Creature* friendCreature = dynamic_cast<Creature*>(plan.ObjectToActOn->GetPointer());
		if (friendCreature != NULL)
		{
			float hunger = friendCreature->mind->desires.Levels[CREATURE_DESIRE_HUNGER];
			CLAMP(hunger, 0.0f, 1.0f);
			return hunger;
		}
	}
	return 0.0f;
}

float Creature::HowInterestingIsPlayer(CreaturePlan& plan)
{
	return mind->AttitudeToPlayer.Interest;
}
