#include "MaxFloat.h"
#include "CreatureAttitudeConstants.h"
#include "CreatureMimicInfo.h"
#include "GameTimeConstants.h"
#include "CreatureMimic.h"

#include "ColourConstants.h" /* For White */

#include "Animal.h"
#include "Citadel.h"
#include "Creature.h"
#include "CreatureContext.h"
#include "CreatureInitialDesireInfo.h"
#include "CreatureMental.h"
#include "CreatureMentalBelief.h"
#include "CreatureMentalLearnAction.h"
#include "CreaturePhysical.h"
#include "CreaturePlan.h"
#include "Game.h"
#include "GameInfo.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"
#include "MagicEffectInfo.h"
#include "Object.h"
#include "Player.h"
#include "Rand.h"
#include "Reaction.h"
#include "ReactionInfo.h"
#include "Town.h"
#include "Utils.h"
#include "Villager.h"
#include "VillagerInfo.h"

#define MIMIC_NEARBY_TOWN_DISTANCE           100.0f
#define MIMIC_OBJECT_NEAR_CITADEL_DISTANCE   80.0f
#define MIMIC_STAGE_TIMEOUT_SECONDS          180.0f
#define MIMIC_DESIRE_SECONDS                 120.0f
#define MIMIC_MAX_TURNS_WITHOUT_ACTION       40
#define MIMIC_FOLLOW_DESIRE_SUPPRESS_SECONDS 40.0f
#define MIMIC_LESSON_FEEDBACK                0.5f
#define MIMIC_DESIRE_SOURCE_CHANGE           0.1f
#define MIMIC_FOLLOW_SOURCE_CHANGE           0.3f

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 237 ? 0 : (line) < 282 ? 5 : (line) < 320 ? 6 : 7))
#endif // VERSION_BW1WCI

CreatureMimicInfo CreatureMimicInfo::Infos[DETECTED_PLAYER_ACTION_LAST];

CreatureMimicState::CreatureMimicState()
{
	Mimicking = false;
}

void CreatureMimicState::SetCreatureIntoStateOfMimicking(DETECTED_PLAYER_ACTION action, GameThingWithPos* object,
                                                         MAGIC_TYPE magic_type)
{
	Mimicking = true;
	ActionUnderway = false;
	DetectedPlayerAction = action;
	MagicType = magic_type;
	Object = object;
	if (Object != NULL)
	{
		ObjectPos = Object->Pos;
		MimicType = Object->GetCreatureMimicType();
	}
	Stage = MIMIC_STAGE_NOTICE;
	StageProgress = 0;
	uint32_t numActions = CreatureMimicInfo::GetInfo()[DetectedPlayerAction].NumActionsPerStage;
	StageLimit = numActions + GAME_RAND(39, 1);
	GameTurnStageStarted = GGame::g_game->data.GameTurn;
}

DETECTED_PLAYER_ACTION CreatureMimicState::ComputeDetectedAction(GameThingWithPos* object, MAGIC_TYPE magic_type,
                                                                 GPlayer* player)
{
	if (GMagicEffectInfo::GetInfo()[magic_type].PerceivedPlayerDesire != CREATURE_DESIRE_ANGER)
	{
		Town* town = object->Pos.GetNearestTown(MIMIC_NEARBY_TOWN_DISTANCE);
		if (town != NULL && town->GetPlayer() != player)
		{
			return DETECTED_PLAYER_ACTION_IMPRESS_WITH_MAGIC;
		}
	}

	switch (magic_type)
	{
	case MAGIC_TYPE_FIREBALL:
	case MAGIC_TYPE_FIREBALL_PU_ONE:
	case MAGIC_TYPE_FIREBALL_PU_TWO:
		return DETECTED_PLAYER_ACTION_DAMAGE_WITH_FIRE;
	case MAGIC_TYPE_FOOD:
	case MAGIC_TYPE_FOOD_PU_ONE:
		if (object->IsWorshipSite(NULL))
		{
			return DETECTED_PLAYER_ACTION_CAST_MAGIC_FOOD_IN_WORSHIP_SITE;
		}
		if (object->IsStoragePit(NULL))
		{
			return DETECTED_PLAYER_ACTION_CAST_MAGIC_FOOD_IN_STORAGE_PIT;
		}
		break;
	case MAGIC_TYPE_WOOD:
		if (object->IsStoragePit(NULL))
		{
			return DETECTED_PLAYER_ACTION_CAST_MAGIC_WOOD_IN_STORAGE_PIT;
		}
		if (object->IsBuildingWhichIsBeingBuilt(NULL))
		{
			return DETECTED_PLAYER_ACTION_CAST_MAGIC_WOOD_BY_BUILDING_SITE;
		}
		break;
	case MAGIC_TYPE_WATER:
	case MAGIC_TYPE_WATER_PU_ONE:
		if (object->IsField(NULL))
		{
			return DETECTED_PLAYER_ACTION_CAST_WATER_ON_CROPS;
		}
		return object->IsOnFire(NULL) ? DETECTED_PLAYER_ACTION_CAST_WATER_TO_PUT_OUT_FIRE
		                              : DETECTED_PLAYER_ACTION_CAST_WATER_ON_CROPS;
	case MAGIC_TYPE_HEAL:
	case MAGIC_TYPE_HEAL_PU_ONE:
		return DETECTED_PLAYER_ACTION_HEAL;
	case MAGIC_TYPE_LIGHTNING_BOLT:
	case MAGIC_TYPE_LIGHTNING_BOLT_PU_ONE:
	case MAGIC_TYPE_LIGHTNING_BOLT_PU_TWO:
	case MAGIC_TYPE_EXPLOSION_ONE:
	case MAGIC_TYPE_EXPLOSION_ONE_PU_ONE:
		return DETECTED_PLAYER_ACTION_DAMAGE_WITH_MAGIC;
	case MAGIC_TYPE_FLOCK_FLYING:
	case MAGIC_TYPE_FLOCK_GROUND:
		return DETECTED_PLAYER_ACTION_IMPRESS_WITH_MAGIC;
	}
	return DETECTED_PLAYER_ACTION_LAST;
}

void Creature::ProcessMimicState()
{
	CreatureMimicState* mimic = &mind->agenda.MimicState;
	if (mimic->StageProgress < mimic->StageLimit && (mimic->Stage != MIMIC_STAGE_NOTICE || mimic->StageProgress < 1) &&
	    GGame::g_game->data.GameTurn - mimic->GameTurnStageStarted <=
	        GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(MIMIC_STAGE_TIMEOUT_SECONDS))
	{
		switch (mimic->Stage)
		{
		case MIMIC_STAGE_NOTICE:
			MimicForceNoticingAction();
			break;
		case MIMIC_STAGE_COPY_ACTION:
			MimicForceCopyingAction();
			break;
		case MIMIC_STAGE_COPY_DESIRE:
#ifdef VERSION_BW1WCI
			if (!ConfinedToObject)
#endif // VERSION_BW1WCI
			{
				MimicForceDesire();
			}
			break;
		}

		CreatureAgenda* agenda = &mind->agenda;
		if (agenda->CurrentPlan.IsValid() && agenda->SubActionAgenda.IsValid())
		{
			mimic->ActionUnderway = true;
		}
		return;
	}

	mimic->Stage = (MIMIC_STAGE)(mimic->Stage + 1);
	if (mimic->Stage < MIMIC_STAGE_LAST && (mimic->Stage != MIMIC_STAGE_COPY_DESIRE ||
	                                        CreatureMimicInfo::GetInfo()[mimic->DetectedPlayerAction].CopiesDesire))
	{
		mimic->StageProgress = 0;
		uint32_t numActions = CreatureMimicInfo::GetInfo()[mimic->DetectedPlayerAction].NumActionsPerStage;
		mimic->StageLimit = numActions + GAME_RAND(137, 1);
		mimic->GameTurnStageStarted = GGame::g_game->data.GameTurn;
		return;
	}

	mimic->Mimicking = false;
}

CREATURE_ACTION Creature::GetMimickingAction(DETECTED_PLAYER_ACTION action, unsigned long index, MAGIC_TYPE magic_type)
{
	if (action == DETECTED_PLAYER_ACTION_DAMAGE_WITH_MAGIC)
	{
		return CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[magic_type].MimickingAction;
	}
	return CreatureMimicInfo::GetInfo()[action].CopyingActions[index];
}

void Creature::MimicForceNoticingAction()
{
	CreatureMental* mental = mind;
	if (mental->agenda.MimicState.Object != NULL)
	{
		CreatureBelief* belief = mental->AddBeliefAboutObject(this, mental->agenda.MimicState.Object);
		if (belief != NULL)
		{
			ForceActivityAndForceAction(
				CREATURE_DESIRE_CURIOSITY, NULL,
				CreatureMimicInfo::GetInfo()[mental->agenda.MimicState.DetectedPlayerAction].NoticingAction, belief,
				NULL, true, true);
		}
	}
}

void Creature::MimicForceCopyingAction()
{
	CreatureMental* mental = mind;
#ifdef VERSION_BW1WCI
	bool32_t actionForced = false;
#endif // VERSION_BW1WCI
	CREATURE_DESIRES desire = CreatureMimicInfo::GetInfo()[mental->agenda.MimicState.DetectedPlayerAction].Desire;
	unsigned long    i;

	if (mental->agenda.MimicState.Object != NULL)
	{
		CreatureBelief* belief = mental->AddBeliefAboutObject(this, mental->agenda.MimicState.Object);
		if (belief != NULL)
		{
			if (belief->GetPointer() != NULL &&
			    (belief->GetPointer()->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE) != 0)
			{
				mind->agenda.MimicState.Mimicking = false;
				return;
			}

			AddBeliefAboutAssociatedObject(belief);
			for (i = 0; i < MAX_NUM_MIMICKING_ACTIONS; i++)
			{
				CREATURE_ACTION action = GetMimickingAction(mental->agenda.MimicState.DetectedPlayerAction, i,
				                                            mental->agenda.MimicState.MagicType);
				if (action != FIRST_CREATURE_ACTION)
				{
					CreaturePlan plan(desire, action, NULL, belief, NULL, 1.0f);
					if (CanCreatureCurrentlyPerformAction(action, plan) &&
					    mind->agenda.IsObjectSuitableForAction(belief->GetPointer(), action))
					{
						plan.ActivityObject = AddBeliefAboutAssociatedObject(plan.ObjectToActOn);
						if (plan.ActivityObject == NULL && CreatureInitialDesireInfo::GetInfo()[desire].Social)
						{
							Town* town = Pos.GetNearestTown(MaxFloat);
							if (town != NULL)
							{
								plan.ActivityObject = mind->AddBeliefAboutObject(this, town);
							}
						}
						if (FindBestObjectToUseIfNecessary(plan) && plan.IsValid())
						{
							ForceActivityAndForceAction(plan, true, true);
#ifdef VERSION_BW1WCI
							actionForced = true;
#endif // VERSION_BW1WCI
							if (GAME_RAND(237, 2) == 0)
							{
								return;
							}
						}
					}
				}
			}
		}
	}

	for (i = 0; i < MAX_NUM_MIMICKING_ACTIONS; i++)
	{
		CREATURE_ACTION action =
			GetMimickingAction(mental->agenda.MimicState.DetectedPlayerAction, i, mental->agenda.MimicState.MagicType);
		if (action != FIRST_CREATURE_ACTION)
		{
			CreaturePlan plan(desire, action, NULL, NULL, NULL, 1.0f);
			FindBestObjectOfSameMimicTypeFromAction(plan);
			if (plan.ObjectToActOn != NULL && CanCreatureCurrentlyPerformAction(action, plan))
			{
				plan.ActivityObject = AddBeliefAboutAssociatedObject(plan.ObjectToActOn);
				if (plan.ActivityObject == NULL && CreatureInitialDesireInfo::GetInfo()[desire].Social)
				{
					Town* town = Pos.GetNearestTown(MaxFloat);
					if (town != NULL)
					{
						plan.ActivityObject = mind->AddBeliefAboutObject(this, town);
					}
				}
				if (FindBestObjectToUseIfNecessary(plan) && plan.IsValid())
				{
					ForceActivityAndForceAction(plan, true, true);
#ifdef VERSION_BW1WCI
					actionForced = true;
#endif // VERSION_BW1WCI
					if (GAME_RAND(282, 2) == 0)
					{
						return;
					}
				}
			}
		}
	}

	for (i = 0; i < MAX_NUM_MIMICKING_ACTIONS; i++)
	{
		CREATURE_ACTION action =
			GetMimickingAction(mental->agenda.MimicState.DetectedPlayerAction, i, mental->agenda.MimicState.MagicType);
		if (action != FIRST_CREATURE_ACTION)
		{
			CreaturePlan plan(desire, action, NULL, NULL, NULL, 1.0f);
			FindBestObjectToActOnFromAction(plan, CREATURE_BELIEF_TYPE_LAST);
			if (plan.ObjectToActOn != NULL && CanCreatureCurrentlyPerformAction(action, plan))
			{
				plan.ActivityObject = AddBeliefAboutAssociatedObject(plan.ObjectToActOn);
				if (plan.ActivityObject == NULL && CreatureInitialDesireInfo::GetInfo()[desire].Social)
				{
					Town* town = Pos.GetNearestTown(MaxFloat);
					if (town != NULL)
					{
						plan.ActivityObject = mind->AddBeliefAboutObject(this, town);
					}
				}
				if (FindBestObjectToUseIfNecessary(plan) && plan.IsValid())
				{
					ForceActivityAndForceAction(plan, true, true);
#ifdef VERSION_BW1WCI
					actionForced = true;
#endif // VERSION_BW1WCI
					if (GAME_RAND(320, 2) == 0)
					{
						return;
					}
				}
			}
		}
	}
#ifdef VERSION_BW1WCI
	if (ConfinedToObject && !actionForced)
	{
		mind->agenda.ForcedActionFunction = &Creature::LookCurious;
		SendCandidateHelpScript(CREATURE_HELP_TYPE_MISCELLANEOUS_STACKED,
		                        CREATURE_MISCELLANEOUS_HELP_STACKED_TYKE_CANNOT_MIMIC, NULL, NULL, 0);
	}
#endif // VERSION_BW1WCI
}

void Creature::MimicForceDesire()
{
	float hunger = mind->desires.Levels[CREATURE_DESIRE_HUNGER];
	float tiredness = mind->desires.Levels[CREATURE_DESIRE_TIREDNESS];

	mind->SetCheatDominantDesire(CreatureMimicInfo::GetInfo()[mind->agenda.MimicState.DetectedPlayerAction].Desire,
	                             MIMIC_DESIRE_SECONDS, false);
	mind->desires.UnsuppressDesire(CREATURE_DESIRE_TO_FOLLOW_PLAYER_DESIRE);
	mind->agenda.MimicState.ActionUnderway = true;
	if (mind->agenda.NumTurnsWithoutAction > MIMIC_MAX_TURNS_WITHOUT_ACTION)
	{
		mind->agenda.MimicState.Mimicking = false;
		mind->desires.SuppressDesire(CREATURE_DESIRE_TO_FOLLOW_PLAYER_DESIRE, MIMIC_FOLLOW_DESIRE_SUPPRESS_SECONDS);
	}

	mind->desires.SetDesire(CREATURE_DESIRE_HUNGER, hunger);
	mind->desires.SetDesire(CREATURE_DESIRE_TIREDNESS, tiredness);
}

#ifndef VERSION_BW1W100
void Creature::MimicPlayer(DETECTED_PLAYER_ACTION action, GameThingWithPos* object, MAGIC_TYPE magic_type)
{
	if (magic_type != MAGIC_TYPE_NONE)
	{
		int   timesStillToSee = (int)(NumTimesMagicActionMustBeSeenBeforeItIsLearnt(magic_type) -
		                              mind->learning.NumTimesMagicActionSeen[magic_type]);
		float progress = min(1.0f, mind->learning.NumTimesMagicActionSeen[magic_type] /
		                               NumTimesMagicActionMustBeSeenBeforeItIsLearnt(magic_type));
		if (timesStillToSee > 0)
		{
			mind->ConsiderLearningAction(CREATURE_ACTION_LEARNING_TYPE_MAGIC, magic_type);
#ifdef VERSION_BW1WCI
			if (timesStillToSee >= 1)
			{
				return;
			}
#else
			if (timesStillToSee > 1)
			{
				return;
			}
			if (GAME_RAND(364, 2) == 0)
			{
				return;
			}
#endif // VERSION_BW1WCI
		}
	}

	CreatureBelief*  belief = mind->AddBeliefAboutObject(this, object);
	CreatureBelief*  associatedBelief = AddBeliefAboutAssociatedObject(belief);
	unsigned long    lessonCount = 0;
	CREATURE_ACTION  mimickingAction = GetMimickingAction(action, 0, magic_type);
	CREATURE_DESIRES desire = CreatureMimicInfo::GetInfo()[action].Desire;
	CreaturePlan     plan(desire, mimickingAction, associatedBelief, belief, belief, 1.0f);
	CreatureContext  context(this, plan, INVALID_CREATURE_DESIRE_SOURCE, 0, mind->ContextBelief);
	for (int lessonType = LESSON_TYPE_ACTIVITY_OBJECT; lessonType <= LESSON_TYPE_ACTION_OBJECT; lessonType++)
	{
		mind->LearnParticularLessonFromFeedback(context, MIMIC_LESSON_FEEDBACK, (LESSON_TYPE)lessonType, 1,
		                                        &lessonCount, LESSON_ORIGIN_TYPE_DIRECT_PLAYER_FEEDBACK);
	}
	context.CleanUp();

	if (desire == CREATURE_DESIRE_ANGER && object != NULL && object->GetPlayer() == GetPlayer())
	{
		mind->AvoidOwnPlayersThingsWhenAngry = false;
	}

	FinishActionUnsuccessfully("mimicking", true, true);
	RecentTrees.Clear();
	mind->agenda.MimicState.SetCreatureIntoStateOfMimicking(action, object, magic_type);
	mind->AttitudeToPlayer.ObservedAction.Action = action;
	mind->AttitudeToPlayer.ObservedAction.Object = object;
	mind->AttitudeToPlayer.ObservedAction.MagicType = magic_type;
	if (associatedBelief != NULL)
	{
		mind->AttitudeToPlayer.ObservedAction.AssociatedObject = associatedBelief->GetPointer();
	}
	mind->desires.ChangeSource(CreatureInitialDesireInfo::GetInfo()[desire].Sources[0], MIMIC_DESIRE_SOURCE_CHANGE);
	mind->desires.ChangeSource(TO_FOLLOW_PLAYER_DESIRE, MIMIC_FOLLOW_SOURCE_CHANGE);
	if (magic_type != MAGIC_TYPE_NONE)
	{
		mind->ActionsKnownAbout.AddActionLearnt(this, CREATURE_ACTION_LEARNING_TYPE_MAGIC, magic_type, true);
	}
}
#endif // VERSION_BW1W100

void GPlayer::ConsiderMakingCreatureMimicPlayer(GInterfaceStatus* status, DETECTED_PLAYER_ACTION action,
                                                GameThingWithPos* thing, MAGIC_TYPE magic)
{
	Creature* creature = GetCreature();
	if (creature == NULL)
	{
		return;
	}
	if ((creature->Flags & GAME_THING_WITH_POS_FLAG_INTERACTING) != 0)
	{
		return;
	}
	GInterfaceStatus* leashStatus = creature->GetInterfaceStatusLeashOn();
	if (leashStatus != NULL && !leashStatus->LeashStatus->LeashWorks)
	{
		return;
	}
#ifdef VERSION_BW1W100
	CREATURE_DESIRES desire = CreatureMimicInfo::GetInfo()[action].Desire;
#endif // VERSION_BW1W100
	if (creature->GetPlayer() == NULL || creature->GetPlayer()->type == PLAYER_TYPE_COMPUTER)
	{
		return;
	}
	if (creature->DevelopmentPhase < DEVELOPMENT_PHASE_LEASH_PULL_AND_PICKUP)
	{
		return;
	}
	if (!(creature->GetInterfaceStatusLeashOn() != NULL &&
	      creature->GetInterfaceStatusLeashOn()->LeashStatus->GetLeashType() == LEASH_TYPE_ROPE &&
	      creature->GetInterfaceStatusLeashOn()->LeashStatus->GetObjectAttachedTo() == NULL &&
	      creature->GetInterfaceStatusLeashOn() == status) &&
	    CreatureMimicInfo::GetInfo()[action].MimickedOnlyOnLeash)
	{
		return;
	}
	if (creature->reaction.Get() != NULL &&
	    creature->reaction.Get()->GetInfo()->priority >= CREATURE_MIMICKING_MIN_REACTION_PRIORITY)
	{
		return;
	}
	if (!creature->CanSeePos(thing->Pos))
	{
		return;
	}
	if (GUtils::GetDistanceInMetres(thing->Pos, creature->Pos) >= creature->physical->GetVisionRange())
	{
		return;
	}

	float    priority = CreatureMimicInfo::GetInfo()[action].Priority;
	bool32_t mimic = false;
	if (!creature->mind->agenda.MimicState.Mimicking)
	{
		if (priority > 0.0f)
		{
			mimic = true;
		}
	}
	else if (creature->mind->agenda.MimicState.Stage == MIMIC_STAGE_COPY_DESIRE)
	{
		mimic = true;
	}
	else
	{
		DETECTED_PLAYER_ACTION current = creature->mind->agenda.MimicState.DetectedPlayerAction;
		float                  currentPriority = CreatureMimicInfo::GetInfo()[current].Priority;
		if (priority >= currentPriority && action != current)
		{
			mimic = true;
		}
	}
	if (mimic)
	{
#ifdef VERSION_BW1W100
		if (magic != MAGIC_TYPE_NONE)
		{
			int   timesStillToSee = (int)(creature->NumTimesMagicActionMustBeSeenBeforeItIsLearnt(magic) -
			                              creature->mind->learning.NumTimesMagicActionSeen[magic]);
			float progress = min(1.0f, creature->mind->learning.NumTimesMagicActionSeen[magic] /
			                               creature->NumTimesMagicActionMustBeSeenBeforeItIsLearnt(magic));
			if (timesStillToSee > 0)
			{
				creature->mind->ConsiderLearningAction(CREATURE_ACTION_LEARNING_TYPE_MAGIC, magic);
				if (timesStillToSee > 1)
				{
					return;
				}
				if (GAME_RAND(428, 2) == 0)
				{
					return;
				}
			}
		}

		CreatureBelief* belief = creature->mind->AddBeliefAboutObject(creature, thing);
		CreatureBelief* associatedBelief = creature->AddBeliefAboutAssociatedObject(belief);
		unsigned long   lessonCount = 0;
		CREATURE_ACTION mimickingAction = creature->GetMimickingAction(action, 0, magic);
		CreaturePlan    plan(desire, mimickingAction, associatedBelief, belief, belief, 1.0f);
		CreatureContext context(creature, plan, INVALID_CREATURE_DESIRE_SOURCE, 0, creature->mind->ContextBelief);
		for (int lessonType = LESSON_TYPE_ACTIVITY_OBJECT; lessonType <= LESSON_TYPE_ACTION_OBJECT; lessonType++)
		{
			creature->mind->LearnParticularLessonFromFeedback(context, MIMIC_LESSON_FEEDBACK, (LESSON_TYPE)lessonType,
			                                                  1, &lessonCount,
			                                                  LESSON_ORIGIN_TYPE_DIRECT_PLAYER_FEEDBACK);
		}
		context.CleanUp();

		if (desire == CREATURE_DESIRE_ANGER && thing != NULL && thing->GetPlayer() == creature->GetPlayer())
		{
			creature->mind->AvoidOwnPlayersThingsWhenAngry = false;
		}

		creature->FinishActionUnsuccessfully("mimicking", true, true);
		creature->RecentTrees.Clear();
		creature->mind->agenda.MimicState.SetCreatureIntoStateOfMimicking(action, thing, magic);
		creature->mind->AttitudeToPlayer.ObservedAction.Action = action;
		creature->mind->AttitudeToPlayer.ObservedAction.Object = thing;
		creature->mind->AttitudeToPlayer.ObservedAction.MagicType = magic;
		if (associatedBelief != NULL)
		{
			creature->mind->AttitudeToPlayer.ObservedAction.AssociatedObject = associatedBelief->GetPointer();
		}
		creature->mind->desires.ChangeSource(CreatureInitialDesireInfo::GetInfo()[desire].Sources[0],
		                                     MIMIC_DESIRE_SOURCE_CHANGE);
		creature->mind->desires.ChangeSource(TO_FOLLOW_PLAYER_DESIRE, MIMIC_FOLLOW_SOURCE_CHANGE);
		if (magic != MAGIC_TYPE_NONE)
		{
			creature->mind->ActionsKnownAbout.AddActionLearnt(creature, CREATURE_ACTION_LEARNING_TYPE_MAGIC, magic,
			                                                  true);
		}
#else
		creature->MimicPlayer(action, thing, magic);
#endif // VERSION_BW1W100
	}
}

void Object::ConsiderCreatureMimickingWhenObjectLands()
{
	GInterfaceStatus* status = GetInterfaceStatusWhoLastDroppedMe();
	if (status == NULL)
	{
		return;
	}

	GPlayer* player = status->GetPlayer();
	Town*    nearestTown = Pos.GetNearestTown(MaxFloat);
	Citadel* citadel = player->GetCitadel();
	Town*    town = GetTown();
	if (citadel != NULL && GUtils::GetDistanceInMetres(citadel->Pos, Pos) < MIMIC_OBJECT_NEAR_CITADEL_DISTANCE)
	{
		if (town != NULL && town->GetPlayer() != player)
		{
			player->ConsiderMakingCreatureMimicPlayer(status, DETECTED_PLAYER_ACTION_STEAL_OBJECT_AND_PUT_BY_CITADEL,
			                                          this, MAGIC_TYPE_NONE);
			return;
		}
		player->ConsiderMakingCreatureMimicPlayer(status, DETECTED_PLAYER_ACTION_TAKE_OBJECT_HOME, this,
		                                          MAGIC_TYPE_NONE);
		return;
	}

	if (town != NULL && town->GetPlayer() != player && nearestTown != NULL && nearestTown->GetPlayer() != NULL &&
	    nearestTown->GetPlayer() == player)
	{
		player->ConsiderMakingCreatureMimicPlayer(status, DETECTED_PLAYER_ACTION_STEAL_OBJECT_AND_PUT_IN_TOWN, this,
		                                          MAGIC_TYPE_NONE);
	}
}

uint32_t Villager::GetCreatureMimicType()
{
	if (IsChild())
	{
		return CREATURE_MIMIC_TYPE_CHILD;
	}
	return GetInfo()->sex != SEX_MALE ? CREATURE_MIMIC_TYPE_FEMALE_VILLAGER : CREATURE_MIMIC_TYPE_MALE_VILLAGER;
}

uint32_t Animal::GetCreatureMimicType()
{
	return info->AlignmentType == ALIGNMENT_TYPE_ANIMAL_NASTY ? CREATURE_MIMIC_TYPE_NASTY_ANIMAL
	                                                          : CREATURE_MIMIC_TYPE_NICE_ANIMAL;
}
