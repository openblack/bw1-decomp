#include "CreatureHelpEntry.h"
#include "MapCellConstants.h"
#include "MaxFloat.h"
#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "Creature.h"
#include "CreatureHelp.h"
#include "CreatureHelpInvalidation.h"
#include "Creature3D.h"
#include "CreatureInfo.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "CreatureMental.h"
#include "CreaturePhysical.h"
#include "MagicEffectInfo.h"
#include "Script.h"
#include "ScriptDLL.h"
#include "Player.h"
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include "ColourConstants.h" /* For White */
#include "Game.h"
#include "GameInfo.h"
#include "HelpSystem.h"

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 18)
#endif

const float HelpOffsetScale = 0.7f;

inline float GetHelpOffsetScale()
{
	return HelpOffsetScale;
}

#define HELP_REPEAT_SECONDS        60.0f
#define HELP_DESIRE_REPEAT_SECONDS 5.0f

#define HELP_DESIRE_MIN_HAND_OVER_LEVEL 0.25f

#define HELP_NORMAL_ACTION_COUNT       6
#define HELP_CANT_LEARN_MAGIC_COUNT    2
#define HELP_TOWN_ATTITUDE_COUNT       5
#define HELP_FAILURE_EXPLANATION_COUNT 9
#define HELP_MISCELLANEOUS_COUNT       99
#ifdef VERSION_BW1WCI
#define HELP_SPELL_COUNT      CREATURE_RECEIVE_SPELL_LAST
#define HELP_OFF_SCREEN_COUNT 337
#else
#define HELP_SPELL_COUNT      16
#define HELP_OFF_SCREEN_COUNT 328
#endif

// clang-format off
CreatureHelpEntry CreatureHelpEntry::HelpTable[CREATURE_HELP_TYPE_LAST] = {
	{"LessonIncreaseSource", 3, CreatureHelpEntry::RunScriptShowIncreaseSource, NUM_CREATURE_DESIRE_SOURCES, NULL, true, false},
	{"LessonDecreaseSource", 3, CreatureHelpEntry::RunScriptShowDecreaseSource, NUM_CREATURE_DESIRE_SOURCES, NULL, true, false},
	{"LessonIncreaseDesire", 3, CreatureHelpEntry::RunScriptShowIncreaseDesire, NUM_CREATURE_DESIRES, NULL, true, false},
	{"LessonDecreaseDesire", 3, CreatureHelpEntry::RunScriptShowDecreaseDesire, NUM_CREATURE_DESIRES, NULL, true, false},
	{"LessonIncreaseOpinion", 3, CreatureHelpEntry::RunScriptShowIncreaseOpinion, NUM_CREATURE_DESIRES, NULL, true, false},
	{"LessonDecreaseOpinion", 3, CreatureHelpEntry::RunScriptShowDecreaseOpinion, NUM_CREATURE_DESIRES, NULL, true, false},
	{"LessonNormalAction", 2, CreatureHelpEntry::RunScriptShowLearnNormalAction, HELP_NORMAL_ACTION_COUNT, NULL, true, false},
	{"LessonMagicAction", 2, CreatureHelpEntry::RunScriptShowLearnMagicAction, MAGIC_TYPE_LAST, NULL, true, false},
	{"NearlyLearntNormalAction", 2, CreatureHelpEntry::RunScriptShowNearlyLearntNormalAction, HELP_NORMAL_ACTION_COUNT, NULL, true, false},
	{"NearlyLearntMagicAction", 2, CreatureHelpEntry::RunScriptShowNearlyLearntMagicAction, MAGIC_TYPE_LAST, NULL, true, false},
	{"CantLearnNormalActionYet", 4, CreatureHelpEntry::RunScriptShowCantLearnNormalActionYet, HELP_NORMAL_ACTION_COUNT, &Creature::GetInterfaceStatusLookingAtCreature, false, false},
	{"CantLearnMagicActionYet", 4, CreatureHelpEntry::RunScriptShowCantLearnMagicActionYet, HELP_CANT_LEARN_MAGIC_COUNT, &Creature::GetInterfaceStatusLookingAtCreature, false, false},
	{"DevelopmentStageInitial", 1, CreatureHelpEntry::RunScriptShowStageInitial, 1, NULL, true, false},
	{"DevelopmentStageLearnToEat", 1, CreatureHelpEntry::RunScriptShowStageLearnToEat, 1, NULL, true, false},
	{"DevelopmentStagePunishment", 1, CreatureHelpEntry::RunScriptShowStagePunishment, 1, NULL, true, false},
	{"DevelopmentStageLeashPullAndPickup", 1, CreatureHelpEntry::RunScriptShowStageLeashPullAndPickup, 1, NULL, true, false},
	{"DevelopmentStageLeashAttachToHouse", 1, CreatureHelpEntry::RunScriptShowStageLeashAttachToHouse, 1, NULL, true, false},
	{"DevelopmentStageMeetGuide", 1, CreatureHelpEntry::RunScriptShowStageMeetGuide, 1, NULL, true, false},
	{"DevelopmentStageFriendsWithGuide", 1, CreatureHelpEntry::RunScriptShowStageFriendsWithGuide, 1, NULL, true, false},
	{"DevelopmentStageGuideExplainsHistory", 1, CreatureHelpEntry::RunScriptShowStageGuideExplainsHistory, 1, NULL, true, false},
	{"DevelopmentStageLearnSpell", 1, CreatureHelpEntry::RunScriptShowStageLearnSpell, 1, NULL, true, false},
	{"DevelopmentStageLearnToImpressTown", 1, CreatureHelpEntry::RunScriptShowStageLearnToImpressTown, 1, NULL, true, false},
	{"DevelopmentStageLearnToFight", 1, CreatureHelpEntry::RunScriptShowStageLearnToFight, 1, NULL, true, false},
	{"DevelopmentStageLearnToHelpTown", 1, CreatureHelpEntry::RunScriptShowStageLearnToHelpTown, 1, NULL, true, false},
	{"DevelopmentStageLeashGoodAndEvil", 1, CreatureHelpEntry::RunScriptShowStageLeashGoodAndEvil, 1, NULL, true, false},
	{"DevelopmentStageFullyMature", 1, CreatureHelpEntry::RunScriptShowStageFullyMature, 1, NULL, true, false},
	{"ReceivedSpell", 1, CreatureHelpEntry::RunScriptShowReceivedSpell, HELP_SPELL_COUNT, NULL, true, false},
	{"FinishedReceivingSpell", 1, CreatureHelpEntry::RunScriptShowFinishedSpell, HELP_SPELL_COUNT, NULL, true, false},
	{"Tutorial", 1, CreatureHelpEntry::RunScriptShowTutorial, CREATURE_TUTORIAL_LAST, &Creature::GetInterfaceStatusLookingAtCreature, true, false},
	{"CurrentSource", 4, CreatureHelpEntry::RunScriptShowCurrentSource, NUM_CREATURE_DESIRE_SOURCES, NULL, false, false},
	{"PhysicalProblem", 2, CreatureHelpEntry::RunScriptShowPhysicalProblem, CREATURE_PHYSICAL_PROBLEM_LAST, NULL, true, false},
	{"MentalProblem", 2, CreatureHelpEntry::RunScriptShowMentalProblem, 1, NULL, true, false},
	{"PromptHasntLearntNormalAction", 2, CreatureHelpEntry::RunScriptShowHasntLearntNormalAction, HELP_NORMAL_ACTION_COUNT, &Creature::GetInterfaceStatusLookingAtCreature, true, false},
	{"TownAttitudeToCreature", 2, CreatureHelpEntry::RunScriptShowTownAttitudeToCreature, HELP_TOWN_ATTITUDE_COUNT, &Creature::GetInterfaceStatusLookingAtCreature, false, false},
	{"CannotLearnActionInThisDevelopmentPhase", 2, CreatureHelpEntry::RunScriptShowCannotLearnActionInThisDevelopmentPhase, DEVELOPMENT_PHASE_LAST, &Creature::GetInterfaceStatusLookingAtCreature, true, false},
	{"ShowDevelopmentCriteria", 2, CreatureHelpEntry::RunScriptShowDevelopmentCriteria, DEVELOPMENT_PHASE_LAST, &Creature::GetInterfaceStatusLookingAtCreature, true, false},
	{"SomethingInterestingOffScreen", 1, CreatureHelpEntry::RunScriptCurrentDesire, HELP_OFF_SCREEN_COUNT, NULL, false, true},
	{"MiscellaneousStacked", 1, CreatureHelpEntry::RunScriptMiscellaneousStackedHelp, HELP_MISCELLANEOUS_COUNT, NULL, true, false},
	{"MiscellaneousUnStacked", 1, CreatureHelpEntry::RunScriptMiscellaneousUnStackedHelp, HELP_MISCELLANEOUS_COUNT, NULL, false, false},
	{"MessedUpAction", 1, CreatureHelpEntry::RunScriptMessedUpAction, CREATURE_MESSED_UP_ACTION_LAST, NULL, true, false},
	{"FailureExplanation", 3, CreatureHelpEntry::RunScriptFailureExplanation, HELP_FAILURE_EXPLANATION_COUNT, &Creature::GetInterfaceStatusLookingAtCreature, false, false},
	{"CurrentDesire", 2, CreatureHelpEntry::RunScriptCurrentDesire, NUM_CREATURE_DESIRES, NULL, false, true},
};
// clang-format on

uint32_t CreatureHelpInvalidation::LastTurn = 0;

bool32_t (Creature::* CreatureHelpEntry::TutorialConditions[CREATURE_TUTORIAL_LAST])() = {
	&Creature::IsCreatureNotSelected,          //
	&Creature::DoesCreatureKnowHowToRun,       //
	&Creature::True,                           //
	&Creature::IsCreatureSelected,             //
	&Creature::DoesCreatureWantToBuildHisHome, //
	&Creature::DoesCreatureKnowHowToPickUp,    //
	&Creature::DoesCreatureWantToBuildHisHome, //
	&Creature::IsCreatureHoldingSomething,     //
	&Creature::IsCreatureHoldingSomething,     //
	&Creature::True,                           //
	&Creature::IsCreatureThirsty,              //
	&Creature::DoesCreatureNeedAPoo,           //
};

CreatureHelpState::CreatureHelpState()
{
	LastProblemHelpTurn = 0;
	field_0x4 = 0;
	field_0x8 = 0;
	field_0x8c = 0;
	LastTutorialHelpTurn = 0;
	field_0xc = 0;
	for (int i = 0; i < CREATURE_TUTORIAL_LAST; i++)
	{
		TutorialShown[i] = false;
		TutorialShownTurn[i] = 0;
	}
	for (int j = 0; j < 6; j++)
	{
		field_0x70[j] = 0;
	}
	CurrentDesireHelpToggle = false;
	HelpLevel = 10;
}

void Creature::UpdateHelp()
{
	float                     seconds = (float)((GGame::g_game->data.GameTurn - HelpState.LastProblemHelpTurn) /
	                                            (1000 / GGameInfo::Info.MillisecondsPerGameTurn));
	CREATURE_PHYSICAL_PROBLEM problem = CREATURE_PHYSICAL_PROBLEM_LAST;
	if (seconds > GetInfo()->ProblemHelpIntervalSeconds)
	{
		if (physical->Energy < GetInfo()->EnergyHelpThreshold[0])
		{
			problem = CREATURE_PHYSICAL_PROBLEM_LOW_ENERGY;
		}
		else if (physical->Energy < GetInfo()->EnergyHelpThreshold[1])
		{
			problem = CREATURE_PHYSICAL_PROBLEM_NO_ENERGY;
		}
		else if (GetLife() < GetInfo()->LifeHelpThreshold[0])
		{
			problem = CREATURE_PHYSICAL_PROBLEM_LOW_LIFE;
		}
		else if (GetLife() < GetInfo()->LifeHelpThreshold[1])
		{
			problem = CREATURE_PHYSICAL_PROBLEM_NO_LIFE;
		}
		else if (physical->GetExhaustion() > GetInfo()->ExhaustionHelpThreshold[0])
		{
			problem = CREATURE_PHYSICAL_PROBLEM_TIRED;
		}
		else if (physical->GetExhaustion() > GetInfo()->ExhaustionHelpThreshold[1])
		{
			problem = CREATURE_PHYSICAL_PROBLEM_EXHAUSTED;
		}
		else if (physical->GetDehydration() > GetInfo()->DehydrationHelpThreshold[0])
		{
			problem = CREATURE_PHYSICAL_PROBLEM_THIRSTY;
		}
		else if (physical->GetDehydration() > GetInfo()->DehydrationHelpThreshold[1])
		{
			problem = CREATURE_PHYSICAL_PROBLEM_DEHYDRATED;
		}
	}
	LHPoint offset = physical->Creature3d->GetPos() - GGame::g_game->MyInterface()->status->GetCameraPos();
	offset.ScaleToSize(1.0f);
	if (problem != CREATURE_PHYSICAL_PROBLEM_LAST)
	{
		SendCandidateHelpScript(CREATURE_HELP_TYPE_SHOW_PHYSICAL_PROBLEM, problem, NULL, NULL, 0);
		HelpState.LastProblemHelpTurn = GGame::g_game->data.GameTurn;
		return;
	}
	if (HandOverCreatureLevel >= HELP_DESIRE_MIN_HAND_OVER_LEVEL && mind->agenda.CurrentPlan.IsValid() &&
	    !GGame::g_game->help_system->IsDialogueControlled()
#ifdef VERSION_BW1WCI
	    && !(mind->agenda.CommandState.Commanded == true &&
	         mind->agenda.CurrentPlan.CreatureDesire == CREATURE_DESIRE_HUNGER)
#endif
	)
	{
		if (mind->desires.GetDominantSource(mind->agenda.CurrentPlan.CreatureDesire) != INVALID_CREATURE_DESIRE_SOURCE
#ifdef VERSION_BW1WCI
		    && mind->agenda.CurrentPlan.CreatureDesire != CREATURE_DESIRE_FOR_WATER
#endif
		)
		{
			SendCandidateHelpScript(CREATURE_HELP_TYPE_CURRENT_DESIRE, mind->agenda.CurrentPlan.CreatureDesire, NULL,
			                        NULL, 0);
		}
		HelpState.CurrentDesireHelpToggle = !HelpState.CurrentDesireHelpToggle;
		return;
	}
	seconds = (float)((GGame::g_game->data.GameTurn - HelpState.LastTutorialHelpTurn) /
	                  (1000 / GGameInfo::Info.MillisecondsPerGameTurn));
	if (seconds > GetInfo()->TutorialHelpIntervalSeconds)
	{
		uint32_t          oldest = 0xFFFFFFFF;
		CREATURE_TUTORIAL tutorial = CREATURE_TUTORIAL_LAST;
		for (uint32_t i = 0; i < CREATURE_TUTORIAL_LAST; i++)
		{
			if (!HelpState.TutorialShown[i] && (this->*CreatureHelpEntry::TutorialConditions[i])() &&
			    HelpState.TutorialShownTurn[i] < oldest)
			{
				oldest = HelpState.TutorialShownTurn[i];
				tutorial = (CREATURE_TUTORIAL)i;
			}
		}
		seconds = (float)((GGame::g_game->data.GameTurn - oldest) / (1000 / GGameInfo::Info.MillisecondsPerGameTurn));
		if (oldest == 0 && tutorial == CREATURE_TUTORIAL_SELECT)
		{
			seconds = MaxFloat;
		}
		if (seconds > GetInfo()->TutorialHelpIntervalSeconds && tutorial != CREATURE_TUTORIAL_LAST)
		{
			SendCandidateHelpScript(CREATURE_HELP_TYPE_TUTORIAL, tutorial, NULL, NULL, 0);
			HelpState.TutorialShownTurn[tutorial] = HelpState.LastTutorialHelpTurn = GGame::g_game->data.GameTurn;
		}
	}
}

void Creature::SendCandidateHelpScript(CREATURE_HELP_TYPE type, unsigned long help, GameThingWithPos* thing,
                                       const MapCoords* pos, int force)
{
#ifdef VERSION_BW1WCI
	if (!GGame::g_game->help_system->IsHelpEnabled())
	{
		return;
	}
#endif
	if (HelpState.HelpLevel < CreatureHelpEntry::HelpTable[type].MinHelpLevel)
	{
		return;
	}
	if (GGame::g_game->IsInCitadel())
	{
		return;
	}
	if (GetPlayer() != GGame::g_game->MyPlayer())
	{
		return;
	}
	bool32_t isDevelopmentHelp = false;
	if (type >= CREATURE_HELP_TYPE_DEVELOPMENT_PHASE_INITIAL &&
	    type <= CREATURE_HELP_TYPE_DEVELOPMENT_PHASE_FULLY_MATURE)
	{
		isDevelopmentHelp = true;
	}
	else
	{
		if (DevelopmentPhase < DEVELOPMENT_PHASE_FULLY_MATURE)
		{
			return;
		}
		if (!GGame::g_game->help_system->CreatureHelp)
		{
			return;
		}
	}
	if (type < CREATURE_HELP_TYPE_CANNOT_LEARN_ACTION_IN_THIS_DEVELOPMENT_PHASE ||
	    type > CREATURE_HELP_TYPE_FAILURE_EXPLANATION)
	{
		if (!isDevelopmentHelp && DevelopmentPhase < DEVELOPMENT_PHASE_LEASH_PULL_AND_PICKUP)
		{
			return;
		}
	}
	if (!isDevelopmentHelp && force == 0)
	{
		switch (mind->agenda.CurrentPlan.creature_action)
		{
		case CREATURE_DEAD:
		case CREATURE_SLEEP:
		case CREATURE_SLEEP_BY_OBJECT:
		case CREATURE_SLEEP_AT_POS:
			return;
		}
	}
#ifdef VERSION_BW1WCI
	if (type == CREATURE_HELP_TYPE_CURRENT_DESIRE && mind->agenda.CommandState.Commanded &&
	    GetInterfaceStatusLeashOn() == NULL)
	{
		switch (mind->agenda.CurrentPlan.creature_action)
		{
		case CREATURE_EAT_ALIVE:
		case CREATURE_EAT_OBJECT_IN_HAND:
			return;
		}
	}
	if (ConfinedCreatures.count > 0 && mind->agenda.CurrentPlan.creature_action == CREATURE_SHOW_CREATURE_YOU_HATE_HIM)
	{
		return;
	}
#endif
	if (GGame::g_game->help_system->IsDialogueControlled() ||
	    ((Flags & GAME_THING_WITH_POS_FLAG_INTERACTING) && force == 0) ||
	    (CreatureHelpInvalidation::LastTurn == GGame::g_game->data.GameTurn && !isDevelopmentHelp) ||
	    IsControlledByScript() || (IsShowingDevelopmentHelpScript == 1 && !isDevelopmentHelp))
	{
		if (CreatureHelpEntry::HelpTable[type].Stackable)
		{
			AddToHelpStack(type, help, thing, pos);
		}
		return;
	}
	if (CreatureHelpEntry::HelpTable[type].Condition != NULL &&
	    !(this->*CreatureHelpEntry::HelpTable[type].Condition)())
	{
		return;
	}
	if (HelpHasntBeenDisplayedRecently(type, help) || force != 0)
	{
		InvalidateHelpStackEntry(type, help);
		CreatureHelpInvalidation::LastTurn = GGame::g_game->data.GameTurn;
		RunHelpScript(type, help, thing, pos);
	}
	else if (CreatureHelpEntry::HelpTable[type].Stackable)
	{
		AddToHelpStack(type, help, thing, pos);
	}
}

void Creature::RunHelpScript(CREATURE_HELP_TYPE type, unsigned long help, GameThingWithPos* thing, const MapCoords* pos)
{
	CreatureHelpEntry::HelpTable[type].Script(this, help);
}

void Creature::CheatClearHelpTimeDisplayed()
{
	for (int type = 0; type < CREATURE_HELP_TYPE_LAST; type++)
	{
		for (LHLinkedNode<CreatureHelpStackEntry*>* node = HelpStack.Entries[type].GetStart(); node != NULL;
		     node = node->next.Get())
		{
			node->payload->LastDisplayedTurn = 0;
		}
	}
}

bool32_t Creature::HelpHasntBeenDisplayedRecently(CREATURE_HELP_TYPE type, unsigned long help)
{
	for (LHLinkedNode<CreatureHelpStackEntry*>* node = HelpStack.Entries[type].GetStart(); node != NULL;
	     node = node->next.Get())
	{
		CreatureHelpStackEntry* entry = node->payload;
		if (entry->Help == help)
		{
			uint32_t turns = GGame::g_game->data.GameTurn - entry->LastDisplayedTurn;
			float    seconds = (float)(turns / (1000 / GGameInfo::Info.MillisecondsPerGameTurn));
			float repeat = type == CREATURE_HELP_TYPE_CURRENT_DESIRE ? HELP_DESIRE_REPEAT_SECONDS : HELP_REPEAT_SECONDS;
			if (entry->LastDisplayedTurn != 0 && seconds < repeat)
			{
				return false;
			}
			return true;
		}
	}
	return true;
}

void Creature::AddToHelpStack(CREATURE_HELP_TYPE type, unsigned long help, GameThingWithPos* thing,
                              const MapCoords* pos)
{
	for (LHLinkedNode<CreatureHelpStackEntry*>* node = HelpStack.Entries[type].GetStart(); node != NULL;
	     node = node->next.Get())
	{
		CreatureHelpStackEntry* entry = node->payload;
		if (entry->Help == help || CreatureHelpEntry::HelpTable[type].SingleEntry)
		{
			if (entry->LastDisplayedTurn != 0)
			{
				uint32_t turns = GGame::g_game->data.GameTurn - entry->LastDisplayedTurn;
				if ((float)(turns / (1000 / GGameInfo::Info.MillisecondsPerGameTurn)) <= HELP_REPEAT_SECONDS)
				{
					return;
				}
			}
			entry->Thing = thing;
			entry->Help = help;
			if (pos != NULL)
			{
				entry->Coords = *pos;
			}
			entry->Pending = true;
			return;
		}
	}
	CreatureHelpStackEntry* entry = NEW(411) CreatureHelpStackEntry(help, thing, *pos);
	HelpStack.Entries[type].AddToLast(entry);
}

void Creature::InvalidateHelpStackEntry(CREATURE_HELP_TYPE type, unsigned long help)
{
	for (LHLinkedNode<CreatureHelpStackEntry*>* node = HelpStack.Entries[type].GetStart(); node != NULL;
	     node = node->next.Get())
	{
		CreatureHelpStackEntry* entry = node->payload;
		if (entry->Help == help)
		{
			entry->LastDisplayedTurn = GGame::g_game->data.GameTurn;
			entry->Pending = false;
			return;
		}
	}
	CreatureHelpStackEntry* entry = NEW(428) CreatureHelpStackEntry(help, NULL, *(const MapCoords*)NULL);
	entry->LastDisplayedTurn = GGame::g_game->data.GameTurn;
	entry->Pending = false;
	HelpStack.Entries[type].AddToLast(entry);
}

void Creature::ClearHelpStack(CREATURE_HELP_TYPE type)
{
	HelpStack.Entries[type].DeleteAll();
}

CreatureHelpStack::~CreatureHelpStack()
{
	for (int i = 0; i < CREATURE_HELP_TYPE_LAST; i++)
	{
		Entries[i].DeleteAll();
	}
}

void Creature::ProcessHelpStack()
{
	if (GGame::g_game->help_system->IsDialogueControlled())
	{
		return;
	}
	for (uint32_t type = 0; type < CREATURE_HELP_TYPE_LAST; type++)
	{
		for (LHLinkedNode<CreatureHelpStackEntry*>* node = HelpStack.Entries[type].GetStart(); node != NULL;
		     node = node->next.Get())
		{
			CreatureHelpStackEntry* entry = node->payload;
			if (entry->Pending)
			{
				SendCandidateHelpScript((CREATURE_HELP_TYPE)type, entry->Help, entry->Thing, &entry->Coords, 0);
				entry->LastDisplayedTurn = GGame::g_game->data.GameTurn;
				entry->Pending = false;
				return;
			}
		}
	}
}

CreatureHelpStackEntry::CreatureHelpStackEntry(uint32_t help, GameThingWithPos* thing, const MapCoords& coords)
{
	Help = help;
	Thing = thing;
	if (&coords != NULL)
	{
		Coords = coords;
	}
	LastDisplayedTurn = 0;
	Pending = true;
}

void CreatureHelpEntry::RunScriptShowIncreaseSource(Creature* creature, unsigned long help)
{
#ifdef VERSION_BW1WCI
	if (help == FOR_WATER_FROM_DEHYDRATION)
	{
		return;
	}
#endif
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_LESSON_INCREASE_SOURCE_01));
	GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
}

void CreatureHelpEntry::RunScriptShowDecreaseSource(Creature* creature, unsigned long help)
{
#ifdef VERSION_BW1WCI
	if (help == FOR_WATER_FROM_DEHYDRATION)
	{
		return;
	}
#endif
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_LESSON_DECREASE_SOURCE_01));
	GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
}

void CreatureHelpEntry::RunScriptShowIncreaseDesire(Creature* creature, unsigned long help)
{
#ifdef VERSION_BW1WCI
	if (help == CREATURE_DESIRE_FOR_WATER)
	{
		return;
	}
#endif
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_LESSON_INCREASE_DESIRE_01));
	GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
}

void CreatureHelpEntry::RunScriptShowDecreaseDesire(Creature* creature, unsigned long help)
{
#ifdef VERSION_BW1WCI
	if (help == CREATURE_DESIRE_FOR_WATER)
	{
		return;
	}
#endif
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_LESSON_DECREASE_DESIRE_01));
	GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
}

void CreatureHelpEntry::RunScriptShowIncreaseOpinion(Creature* creature, unsigned long help)
{
#ifdef VERSION_BW1WCI
	if (help == CREATURE_DESIRE_FOR_WATER)
	{
		return;
	}
#endif
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_LESSON_INCREASE_OPINION_01));
	GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
}

void CreatureHelpEntry::RunScriptShowDecreaseOpinion(Creature* creature, unsigned long help)
{
#ifdef VERSION_BW1WCI
	if (help == CREATURE_DESIRE_FOR_WATER)
	{
		return;
	}
#endif
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_LESSON_DECREASE_OPINION_01));
	GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
}

void CreatureHelpEntry::RunScriptShowLearnNormalAction(Creature* creature, unsigned long help)
{
	if (help > 0)
	{
		GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_LESSON_LEARN_NORMAL_ACTION_01));
		GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
	}
}

void CreatureHelpEntry::RunScriptShowLearnMagicAction(Creature* creature, unsigned long help)
{
	uint32_t text = GMagicEffectInfo::GetInfo()[help].LearntHelpText;
	if (text != 0)
	{
		GScript::GetLib()->FLOAT_PUSH((float)text);
		GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
	}
}

void CreatureHelpEntry::RunScriptShowNearlyLearntNormalAction(Creature* creature, unsigned long help)
{
	if (help > 0)
	{
		GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_LESSON_NEARLY_LEARNT_NORMAL_ACTION_01));
		GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
	}
}

void CreatureHelpEntry::RunScriptShowNearlyLearntMagicAction(Creature* creature, unsigned long help)
{
	uint32_t text = GMagicEffectInfo::GetInfo()[help].NearlyLearntHelpText;
	if (text != 0)
	{
		GScript::GetLib()->FLOAT_PUSH((float)text);
		GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
	}
}

void CreatureHelpEntry::RunScriptCurrentDesire(Creature* creature, unsigned long help)
{
#ifdef VERSION_BW1WCI
	if (help == CREATURE_DESIRE_TO_OBEY_CREATURE)
	{
		return;
	}
	if (GGame::g_game->MyPlayer()->GetCreature() == NULL)
	{
		return;
	}
	if (help == CREATURE_DESIRE_FOR_WATER)
	{
		return;
	}
#endif
	GGame::g_game->MyPlayer()->GetCreature()->mind->learning.GetCurrentContext()->WasSeen = true;
	GScript::GetLib()->TaskNumber();
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_CURRENT_DESIRE_01));
	GGame::g_game->script->StartScript("HelpForCreatureJustText");
	if (!GGame::g_game->IsMultiplayerGame())
	{
		creature->mind->agenda.PlayerHasBeenTold = true;
	}
}

void CreatureHelpEntry::RunScriptShowReceivedSpell(Creature* creature, unsigned long help)
{
#ifdef VERSION_BW1WCI
	if (help >= CREATURE_RECEIVE_SPELL_ANTI_SPELL)
	{
		GScript::GetLib()->FLOAT_PUSH(
			(float)(help - CREATURE_RECEIVE_SPELL_ANTI_SPELL + HELP_TEXT_CREATURE_RECEIVED_SPELL_17));
	}
	else
#endif
	{
		GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_RECEIVED_SPELL_01));
	}
	GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
}

void CreatureHelpEntry::RunScriptShowFinishedSpell(Creature* creature, unsigned long help)
{
#ifdef VERSION_BW1WCI
	if (help >= CREATURE_RECEIVE_SPELL_ANTI_SPELL)
	{
		GScript::GetLib()->FLOAT_PUSH(
			(float)(help - CREATURE_RECEIVE_SPELL_ANTI_SPELL + HELP_TEXT_CREATURE_FINISHED_SPELL_17));
	}
	else
#endif
	{
		GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_FINISHED_SPELL_01));
	}
	GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
}

void CreatureHelpEntry::RunScriptShowTutorial(Creature* creature, unsigned long help)
{
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_TUTORIAL_01));
	GGame::g_game->script->StartScript("HelpForCreatureJustText");
}

void CreatureHelpEntry::RunScriptShowStageInitial(Creature* creature, unsigned long help) {}

void CreatureHelpEntry::RunScriptShowStageLearnToEat(Creature* creature, unsigned long help)
{
	GGame::g_game->script->StartScript("CreatureDevLearnToEat");
	creature->IsShowingDevelopmentHelpScript = true;
}

void CreatureHelpEntry::RunScriptShowStagePunishment(Creature* creature, unsigned long help)
{
	GGame::g_game->script->StartScript("CreatureDevPunishment");
	creature->IsShowingDevelopmentHelpScript = true;
}

void CreatureHelpEntry::RunScriptShowStageLeashPullAndPickup(Creature* creature, unsigned long help)
{
	GGame::g_game->script->StartScript("CreatureDevLeashIntro");
	creature->IsShowingDevelopmentHelpScript = true;
}

void CreatureHelpEntry::RunScriptShowStageLeashAttachToHouse(Creature* creature, unsigned long help)
{
	GGame::g_game->script->StartScript("CreatureDevLeashAttachToHouse");
	creature->IsShowingDevelopmentHelpScript = true;
}

void CreatureHelpEntry::RunScriptShowStageLeashGoodAndEvil(Creature* creature, unsigned long help)
{
	GGame::g_game->script->StartScript("CreatureDevLeashGoodAndEvil");
	creature->IsShowingDevelopmentHelpScript = true;
}

void CreatureHelpEntry::RunScriptShowStageLearnSpell(Creature* creature, unsigned long help)
{
	GGame::g_game->script->StartScript("CreatureDevTeachesSpells");
	creature->IsShowingDevelopmentHelpScript = true;
}

void CreatureHelpEntry::RunScriptShowStageLearnToImpressTown(Creature* creature, unsigned long help)
{
	GGame::g_game->script->StartScript("CreatureDevImpressTown");
	creature->IsShowingDevelopmentHelpScript = true;
}

void CreatureHelpEntry::RunScriptShowStageMeetGuide(Creature* creature, unsigned long help)
{
	GGame::g_game->script->StartScript("MeetTheGuide");
	creature->IsShowingDevelopmentHelpScript = true;
}

void CreatureHelpEntry::RunScriptShowStageFriendsWithGuide(Creature* creature, unsigned long help)
{
	GGame::g_game->script->StartScript("CreatureDevFriendsWithGuide");
	creature->IsShowingDevelopmentHelpScript = true;
}

void CreatureHelpEntry::RunScriptShowStageGuideExplainsHistory(Creature* creature, unsigned long help)
{
	GGame::g_game->script->StartScript("CreatureDevExplainsPast");
	creature->IsShowingDevelopmentHelpScript = true;
}

void CreatureHelpEntry::RunScriptShowStageLearnToFight(Creature* creature, unsigned long help)
{
	GGame::g_game->script->StartScript("CreatureDevGuideTeachesFight");
	creature->IsShowingDevelopmentHelpScript = true;
}

void CreatureHelpEntry::RunScriptShowStageLearnToHelpTown(Creature* creature, unsigned long help)
{
	GGame::g_game->script->StartScript("CreatureDevHelpTown");
	creature->IsShowingDevelopmentHelpScript = true;
}

void CreatureHelpEntry::RunScriptShowStageFullyMature(Creature* creature, unsigned long help)
{
	if (GGame::g_game->LandNumber == 1)
	{
		GGame::g_game->script->StartScript("TheStorm");
		creature->IsShowingDevelopmentHelpScript = true;
	}
	else
	{
		GScript::GetLib()->FLOAT_PUSH(HELP_TEXT_CREATURE_DEVELOPMENT_STAGE_FULLY_MATURE_01);
		GScript::GetLib()->FLOAT_PUSH(HELP_TEXT_CREATURE_DEVELOPMENT_STAGE_FULLY_MATURE_01);
		GGame::g_game->script->StartScript("HelpForCreatureMoveToNewDevelopmentPhase");
	}
}

void CreatureHelpEntry::RunScriptShowCurrentSource(Creature* creature, unsigned long help)
{
#ifdef VERSION_BW1WCI
	if (help == TIREDNESS_INNATE_LETHARGY)
	{
		return;
	}
#endif
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_CURRENT_SOURCE_01));
	GGame::g_game->script->StartScript("HelpForCreatureJustText");
	if (!GGame::g_game->IsMultiplayerGame())
	{
		creature->mind->agenda.PlayerHasBeenTold = true;
	}
}

void CreatureHelpEntry::RunScriptShowPhysicalProblem(Creature* creature, unsigned long help)
{
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_PHYSICAL_STATE_01));
	GGame::g_game->script->StartScript("HelpForCreatureJustText");
}

void CreatureHelpEntry::RunScriptShowMentalProblem(Creature* creature, unsigned long help)
{
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_MENTAL_PROBLEM_01));
}

void CreatureHelpEntry::RunScriptShowHasntLearntNormalAction(Creature* creature, unsigned long help)
{
	if (help > 0)
	{
		GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_LESSON_HASNT_LEARN_NORMAL_ACTION_01));
		GGame::g_game->script->StartScript("HelpForCreatureJustText");
	}
}

void CreatureHelpEntry::RunScriptShowTownAttitudeToCreature(Creature* creature, unsigned long help)
{
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_TOWN_ATTITUDE_TO_CREATURE_01));
	GGame::g_game->script->StartScript("HelpForCreatureJustText");
}

void CreatureHelpEntry::RunScriptShowCannotLearnActionInThisDevelopmentPhase(Creature* creature, unsigned long help)
{
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_CANNOT_LEARN_LESSON_YET_01));
	GGame::g_game->script->StartScript("HelpForCreatureJustText");
}

void CreatureHelpEntry::RunScriptShowDevelopmentCriteria(Creature* creature, unsigned long help)
{
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_SHOW_CREATURE_DEVELOPMENT_CRITERIA_01));
	GGame::g_game->script->StartScript("HelpForCreatureJustText");
}

void CreatureHelpEntry::RunScriptMessedUpAction(Creature* creature, unsigned long help)
{
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_MESSED_UP_ACTION_01));
	GGame::g_game->script->StartScript("HelpForCreaturePointAtCreature");
}

void CreatureHelpEntry::RunScriptShowCantLearnNormalActionYet(Creature* creature, unsigned long help)
{
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_LESSON_CANT_LEARN_NORMAL_ACTION_YET_01));
	GGame::g_game->script->StartScript("HelpForCreatureJustText");
}

void CreatureHelpEntry::RunScriptShowCantLearnMagicActionYet(Creature* creature, unsigned long help)
{
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_LESSON_CANT_LEARN_MAGIC_ACTION_YET_01));
	GGame::g_game->script->StartScript("HelpForCreatureJustText");
}

void CreatureHelpEntry::RunScriptMiscellaneousStackedHelp(Creature* creature, unsigned long help)
{
#ifdef VERSION_BW1WCI
	switch (help)
	{
	case CREATURE_MISCELLANEOUS_HELP_STACKED_CREATURE_CANNOT_PICK_UP:
		GScript::GetLib()->FLOAT_PUSH(HELP_TEXT_ROTATION_BETTER_15);
		break;
	case CREATURE_MISCELLANEOUS_HELP_STACKED_TYKE_CANNOT_MIMIC:
		GScript::GetLib()->FLOAT_PUSH(HELP_TEXT_TYKE_NOT_YET_ABLE_10);
		break;
	default:
		GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_MISCELLANEOUS_STACKED_01));
		break;
	}
#else
	if (help == CREATURE_MISCELLANEOUS_HELP_STACKED_CREATURE_CANNOT_PICK_UP)
	{
		GScript::GetLib()->FLOAT_PUSH(HELP_TEXT_ROTATION_BETTER_15);
	}
	else
	{
		GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_MISCELLANEOUS_STACKED_01));
	}
#endif
	GGame::g_game->script->StartScript("HelpForCreatureJustText");
}

void CreatureHelpEntry::RunScriptMiscellaneousUnStackedHelp(Creature* creature, unsigned long help)
{
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_MISCELLANEOUS_UNSTACKED_01));
	GGame::g_game->script->StartScript("HelpForCreatureJustText");
}

void CreatureHelpEntry::RunScriptFailureExplanation(Creature* creature, unsigned long help)
{
	GScript::GetLib()->FLOAT_PUSH((float)(help + HELP_TEXT_CREATURE_FAILURE_EXPLANATION_01));
	GGame::g_game->script->StartScript("HelpForCreatureJustText");
}
