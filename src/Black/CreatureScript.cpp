#include "MapCellConstants.h"
#include "MaxFloat.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "CreatureScript.h"

#include "ColourConstants.h"      /* For White */
#include "Creature.h"             /* For Creature */
#include "CreatureForcedAction.h" /* For CreatureForcedAction */
#include "CreatureMental.h"       /* For CreatureMental */
#include "CreatureInfo.h"
#include "CreaturePhysical.h"
#include "Creature3D.h"
#include "Game.h"
#include "GJUtils.h"
#ifdef VERSION_BW1WCI
#include "CreatureReceiveSpell.h"
#endif

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 113 ? 2 : (line) < 114 ? 3 : (line) < 118 ? 5 : (line) < 120 ? 6 : 8))

static int Unused = 0;
#endif

#ifdef VERSION_BW1WCI
Creature* Creature::ScriptCreateCreatureRelativeToCreature(Creature* creature, float scale, const MapCoords& coords,
                                                           CREATURE_TYPE type, bool32_t dumb)
#else
Creature* Creature::ScriptCreateCreatureRelativeToCreature(Creature* creature, float scale, const MapCoords& coords,
                                                           CREATURE_TYPE type)
#endif
{
	GPlayer* player;
	for (player = GGame::g_game->GetNextPlayer(NULL); player != NULL && player->creature.Get() != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
		;
#ifdef VERSION_BW1WCI
	Creature* newCreature = Create(coords, &CreatureInfo::Infos[type], player, dumb);
#else
	Creature* newCreature = Create(coords, &CreatureInfo::Infos[type], player);
#endif
	newCreature->ReactionsEnabled = false;
	newCreature->LearningEnabled = false;
	float size = scale * creature->physical->Size;
	newCreature->physical->Creature3d->SetSize(size);
	newCreature->physical->Size = size;
	newCreature->physical->SetStrength(creature->physical->GetStrength() * scale);
	float weakStrong = creature->physical->Creature3d->GetWeakStrong();
	if (weakStrong < 0.0f)
	{
		weakStrong /= scale;
	}
	else
	{
		weakStrong *= scale;
	}
	CLAMP(weakStrong, 0.0f, 1.0f);
	newCreature->physical->Creature3d->SetWeakStrong(weakStrong);
	return newCreature;
}

void Creature::SetFocus(const LHPoint& focus)
{
	mind->LookState.ScriptFocus = true;
	mind->LookState.ScriptFocusType = CREATURE_LOOK_FOCUS_TYPE_POINT;
	mind->LookState.ScriptFocusPoint = focus;
	PrepareCreatureForScriptedAction(true);
	LHPoint point = focus;
	mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_TURN_TO_FACE_POS,
	                                          NEW(40) SubArgumentPoint(point), &Creature::LookAtPosition, NULL);
}

void Creature::SetFocus(GameThingWithPos* thing)
{
	mind->LookState.ScriptFocus = true;
	mind->LookState.ScriptFocusType = CREATURE_LOOK_FOCUS_TYPE_OBJECT;
	mind->LookState.ScriptFocusObject = thing;
	PrepareCreatureForScriptedAction(true);
	CreatureBelief* belief = mind->AddBeliefAboutObject(this, thing);
	mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_TURN_TO_FACE_OBJECT,
	                                          NEW(50) SubArgumentObjectAndFloat(belief, 2.0f), NULL, NULL);
}

void Creature::ScriptTurnOffAllDesires()
{
	for (uint32_t desire = 0; desire < NUM_CREATURE_DESIRES; desire++)
	{
		mind->desires.SetActivated((CREATURE_DESIRES)desire, false);
	}
}

void Creature::ScriptTurnOnDesireAndMakeItMaximum(CREATURE_DESIRES desire)
{
	mind->desires.SetActivated(desire, true);
	mind->desires.MakeDesireMax(desire);
}

void Creature::ScriptLearnDistinctionAboutActivityObject(CREATURE_DESIRES desire, ATTRIBUTE_TYPE attribute,
                                                         unsigned long amount)
{
	DecisionTreeAgenda* agenda =
		mind->decision_tree_collection.agendas[DECISION_TREE_TYPE_ACTIVITY_OBJECT].contents[desire];
	LHLinkedList<CreatureLearningEpisode*> examples;
	agenda->Initialise(examples);
	agenda->CurrentNode->TestedAttribute = attribute;
	for (uint32_t value = 0; value < AttributeTest::AttributeArray[attribute]->Instance->ValueRange(); value++)
	{
		AttributeTest* test = NEW(75) AttributeTest(attribute, value, agenda->CurrentNode, agenda);
		if (value == amount)
		{
			test->Result = ATTRIBUTE_TEST_DISTINCTION_UTILITY;
		}
		else
		{
			test->Result = 0;
		}
		agenda->CurrentNode->Children.AddToEnd(test);
	}
	agenda->CurrentTree.Root = agenda->CurrentNode;
	agenda->BestTree.Root = agenda->CurrentNode;
}

void Creature::PrepareCreatureForScriptedAction(int stop_moving)
{
	if (!IsControlledByScript())
	{
		SetControlledByScript(true);
	}
	FinishActionUnsuccessfully(NULL, stop_moving, true);
	CreaturePlan plan(CREATURE_DESIRE_TO_OBEY_PLAYER, CREATURE_FOLLOW_PLAYER, NULL, mind->GetBeliefAboutObject(this),
	                  NULL, MaxFloat);
	mind->agenda.CurrentPlan = plan;
	mind->agenda.SubActionAgenda.ClearSubActionAgenda();
}

const float MoveToPosBaseDistance = 22.0f;
const float MoveToPosDistanceScale = 0.7f;

void Creature::ScriptMoveToPos(LHPoint* pos, float speed)
{
	PrepareCreatureForScriptedAction(false);
	float distance = pos->GetDistance2D(Pos.GetLHPoint()) * (1.0f / 6.0f);
	float size = GetCreature3D()->Size1 * 15.0f;
	float maxDistance = MoveToPosBaseDistance + MoveToPosDistanceScale * size;
	CLAMP(distance, GetHeight(), maxDistance);
	if (speed != 0.0f)
	{
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
		                                          NEW(111) SubArgumentPointAndFloat(*pos, speed),
		                                          &Creature::LookAtPosition, NULL);
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
		                                          NEW(112) SubArgumentPointAndFloat(*pos, speed),
		                                          &Creature::LookAtPosition, NULL);
#ifdef VERSION_BW1WCI
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_TURN_OFF_NAVIGATION, NULL, NULL, NULL);
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
		                                          NEW(113) SubArgumentPointAndFloat(*pos, speed),
		                                          &Creature::LookAtPosition, NULL);
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_TURN_ON_NAVIGATION, NULL, NULL, NULL);
#endif
	}
	else
	{
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
		                                          NEW(116) SubArgumentPointAndFloat(*pos, distance),
		                                          &Creature::LookAtPosition, NULL);
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
		                                          NEW(117) SubArgumentPointAndFloat(*pos, GetHeight()),
		                                          &Creature::LookAtPosition, NULL);
#ifdef VERSION_BW1WCI
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_TURN_OFF_NAVIGATION, NULL, NULL, NULL);
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
		                                          NEW(118) SubArgumentPointAndFloat(*pos, GetHeight()),
		                                          &Creature::LookAtPosition, NULL);
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_TURN_ON_NAVIGATION, NULL, NULL, NULL);
#endif
	}
}

void Creature::ScriptPlayIndividualAnimation(unsigned long anim)
{
	PrepareCreatureForScriptedAction(true);
	for (uint32_t repeat = 0; repeat < ScriptAnimRepeats; repeat++)
	{
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_INDIVIDUAL_ACTION,
		                                          NEW(127) SubArgumentInteger(anim), NULL, NULL);
	}
	mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_WAIT_UNTIL_FREE, NULL, NULL, NULL);
}

void Creature::ScriptPlayStaticAnimation(unsigned long anim, float duration)
{
	PrepareCreatureForScriptedAction(true);
	for (uint32_t repeat = 0; repeat < ScriptAnimRepeats; repeat++)
	{
		mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_STATIC_ACTION,
		                                          NEW(137) SubArgumentIntegerAndFloat(anim, duration), NULL, NULL);
	}
	mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_WAIT_UNTIL_FREE, NULL, NULL, NULL);
}

void Creature::ScriptDoAction(CREATURE_ACTION action, GameThingWithPos* object, GameThingWithPos* second_object)
{
	CreatureForcedAction::InProgress = true;
	PrepareCreatureForScriptedAction(true);
	CreatureBelief* belief = mind->AddBeliefAboutObject(this, object);
	CreatureBelief* secondBelief = second_object ? mind->AddBeliefAboutObject(this, second_object) : NULL;
	ForceActivityAndForceAction(CREATURE_DESIRE_TO_OBEY_PLAYER, NULL, action, belief, secondBelief, true, true);
}

void Creature::ScriptReleaseFromScript()
{
	mind->LookState.ScriptFocus = false;
#ifdef VERSION_BW1WCI
	RightHandOnly = false;
	Navigation = true;
#endif
	FinishActionUnsuccessfully("finishing script", 1, 1);
#ifdef VERSION_BW1WCI
	ScriptScale = 0.0f;
	if (!Dumb)
	{
		ReactionsEnabled = true;
	}
#endif
}

void Creature::ScriptLearnEverything()
{
	CheatLearnEverything();
}

#ifdef VERSION_BW1WCI
void Creature::ScriptSetKnowsAction(CREATURE_ACTION_LEARNING_TYPE type, unsigned long action, bool32_t knows,
                                    float progress)
{
	mind->ActionsKnownAbout.SetKnowsAction(this, type, action, knows);
	if (knows && type == CREATURE_ACTION_LEARNING_TYPE_MAGIC)
	{
		mind->learning.NumTimesMagicActionSeen[action] =
			(uint32_t)(NumTimesMagicActionMustBeSeenBeforeItIsLearnt(action) * progress);
	}
}
#else
void Creature::ScriptSetKnowsAction(CREATURE_ACTION_LEARNING_TYPE type, unsigned long action, bool32_t knows)
{
	mind->ActionsKnownAbout.SetKnowsAction(this, type, action, knows);
	if (knows && type == CREATURE_ACTION_LEARNING_TYPE_MAGIC)
	{
		mind->learning.NumTimesMagicActionSeen[action] =
			(uint32_t)NumTimesMagicActionMustBeSeenBeforeItIsLearnt(action);
	}
}
#endif

void Creature::ScriptSetAgendaPriority(float priority)
{
	mind->agenda.CurrentPlan.AgendaPriority = priority;
}

#ifdef VERSION_BW1WCI
void Creature::ClearCreatureForScriptActing()
{
	ClearFightQueue();
	ReceiveSpell->TryFinishAllSpells();
	SetTemperature(Pos.GetTemperature(), NULL);
}
#endif
