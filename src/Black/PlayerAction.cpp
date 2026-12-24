#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "ColourConstants.h"
#include "ParticleConstants.h"
#include "PlayerSubStateTableEntry.h"
#include "PlayerComputer.h"

#include <string.h> /* For strcpy */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "Game.h"
#include "GameOSFile.h"
#include "Global.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "MagicEffectInfo.h"
#include "MapCoords.h"
#include "Player.h"
#include "Interface.h"
#include "FrontEnd.h"
#include "GameInfo.h"
#include "MagicInfo.h"
#include "AnimatedGesture.h"
#include "SpellSeedInfo.h"
#include <stdio.h>

// clang-format off
PlayerSubStateTableEntry PlayerSubStateTableEntry::SubStateTable[PLAYER_SUB_ACTION_LAST] = {
	{"PickUpObject",                        {&PlayerActionState::SubStateInitiatePickUpObject,                 &PlayerActionState::SubStatePerformPickUpObject,                      &PlayerActionState::SubStateFinishPickUpObject                }, &PlayerActionState::EstimateTimeForPickUp,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"MoveHandToPos",                       {&PlayerActionState::SubStateInitiateMoveHandToPos,                &PlayerActionState::SubStatePerformMoveHandToPos,                     &PlayerActionState::SubStateFinishMoveHandToPos               }, &PlayerActionState::EstimateTimeForMoveToPos,          PLAYER_SUB_ACTION_LAST               },
	{"MoveHandToObject",                    {&PlayerActionState::SubStateInitiateMoveHandToObject,             &PlayerActionState::SubStatePerformMoveHandToObject,                  &PlayerActionState::SubStateFinishMoveHandToObject            }, &PlayerActionState::EstimateTimeForMoveToObject,       PLAYER_SUB_ACTION_LAST               },
	{"MoveHandToCreatureHead",              {&PlayerActionState::SubStateInitiateMoveHandToCreatureHead,       &PlayerActionState::SubStatePerformMoveHandToCreatureHead,            &PlayerActionState::SubStateFinishMoveHandToCreatureHead      }, &PlayerActionState::EstimateTimeForMoveToCreatureHead, PLAYER_SUB_ACTION_LAST               },
	{"MoveHandNearPos",                     {&PlayerActionState::SubStateInitiateMoveHandNearPos,              &PlayerActionState::SubStatePerformMoveHandNearPos,                   &PlayerActionState::SubStateFinishMoveHandNearPos             }, &PlayerActionState::EstimateTimeForMoveNearPos,        PLAYER_SUB_ACTION_LAST               },
	{"MoveHandNearObject",                  {&PlayerActionState::SubStateInitiateMoveHandNearObject,           &PlayerActionState::SubStatePerformMoveHandNearObject,                &PlayerActionState::SubStateFinishMoveHandNearObject          }, &PlayerActionState::EstimateTimeForMoveNearObject,     PLAYER_SUB_ACTION_LAST               },
	{"MoveHandToPosStopWhenOutOfInfluence", {&PlayerActionState::SubStateInitiateMoveHandToPos,                &PlayerActionState::SubStatePerformMoveHandToPosInInfluence,          &PlayerActionState::SubStateFinishMoveHandToPos               }, &PlayerActionState::EstimateTimeForMoveToPos,          PLAYER_SUB_ACTION_LAST               },
	{"ThrowObjectInHandAtPos",              {&PlayerActionState::SubStateInitiateThrowObjectInHandAtPos,       &PlayerActionState::SubStatePerformThrowObjectInHandAtPos,            &PlayerActionState::SubStateFinishThrowObjectInHandAtPos      }, &PlayerActionState::EstimateTimeForThrowObjectAtPos,   PLAYER_SUB_ACTION_MOVE_HAND_NEAR_POS },
	{"DropObjectInHandAtPos",               {&PlayerActionState::SubStateInitiateDropObjectInHand,             &PlayerActionState::SubStatePerformDropObjectInHand,                  &PlayerActionState::SubStateFinishDropObjectInHand            }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_POS   },
	{"SayText",                             {NULL,                                                             &PlayerActionState::SubStatePerformSayText,                           &PlayerActionState::SubStateFinishSayText                     }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_LAST               },
	{"GiveObjectInHandToCreature",          {&PlayerActionState::SubStateInitiateGiveObjectInHandToCreature,   &PlayerActionState::SubStatePerformGiveObjectInHandToCreature,        &PlayerActionState::SubStateFinishGiveObjectInHandToCreature  }, &PlayerActionState::EstimateTimeGiveObjectToCreature,  PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"SetLeash",                            {&PlayerActionState::SubStateInitiateSetLeash,                     &PlayerActionState::SubStatePerformSetLeash,                          &PlayerActionState::SubStateFinishPickUpObject                }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_LAST               },
	{"AttachLeashToObject",                 {&PlayerActionState::SubStateInitiateAttachLeashToObject,          &PlayerActionState::SubStatePerformAttachLeashToObject,               &PlayerActionState::SubStateFinishAttachLeashToObject         }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_LAST               },
	{"SlapCreature",                        {&PlayerActionState::SubStateInitiateSlapCreature,                 &PlayerActionState::SubStatePerformSlapCreature,                      &PlayerActionState::SubStateFinishSlapCreature                }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"StrokeCreature",                      {&PlayerActionState::SubStateInitiateStrokeCreature,               &PlayerActionState::SubStatePerformStrokeCreature,                    &PlayerActionState::SubStateFinishStrokeCreature              }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"CastSpellAtObject",                   {&PlayerActionState::SubStateInitiateCastSpellAtObject,            &PlayerActionState::SubStatePerformCastSpellAtObject,                 &PlayerActionState::SubStateFinishCastSpellAtObject           }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"CastSpellAtPos",                      {&PlayerActionState::SubStateInitiateCastSpellAtPos,               &PlayerActionState::SubStatePerformCastSpellAtPos,                    &PlayerActionState::SubStateFinishCastSpellAtPos              }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_POS   },
	{"CastSpellTowardPos",                  {&PlayerActionState::SubStateInitiateCastSpellAtPos,               &PlayerActionState::SubStatePerformCastSpellAtPos,                    &PlayerActionState::SubStateFinishCastSpellAtPos              }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_LAST               },
	{"CastShieldAtPos",                     {NULL,                                                             &PlayerActionState::SubStatePerformCastShieldAtPos,                   NULL                                                          }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_POS   },
	{"CloseDownCurrentSpell",               {NULL,                                                             &PlayerActionState::SubStatePerformCloseDownCurrentSpell,             NULL                                                          }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_LAST               },
	{"RaiseTotem",                          {&PlayerActionState::SubStateInitiateRaiseTotem,                   &PlayerActionState::SubStatePerformRaiseTotem,                        &PlayerActionState::SubStateFinishRaiseTotem                  }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"LowerTotem",                          {&PlayerActionState::SubStateInitiateLowerTotem,                   &PlayerActionState::SubStatePerformLowerTotem,                        &PlayerActionState::SubStateFinishLowerTotem                  }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"MakeGesture",                         {&PlayerActionState::SubStateInitiateMakeGesture,                  &PlayerActionState::SubStatePerformMakeGesture,                       &PlayerActionState::SubStateFinishMakeGesture                 }, &PlayerActionState::EstimateTimeForGesture,            PLAYER_SUB_ACTION_LAST               },
	{"Wait",                                {&PlayerActionState::SubStateInitiateWait,                         &PlayerActionState::SubStatePerformWait,                              NULL                                                          }, &PlayerActionState::EstimateTimeForWait,               PLAYER_SUB_ACTION_LAST               },
	{"DropObjectInHandOnObject",            {&PlayerActionState::SubStateInitiateDropObjectOnObject,           &PlayerActionState::SubStatePerformDropObjectOnObject,                &PlayerActionState::SubStateFinishDropObjectOnObject          }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"ForceCreatureToPerformAction",        {&PlayerActionState::SubStateInitiateForceCreatureToPerformAction, &PlayerActionState::SubStatePerformForceCreatureToPerformAction,      &PlayerActionState::SubStateFinishForceCreatureToPerformAction}, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"ForceCreatureDominantDesire",         {&PlayerActionState::SubStateInitiateForceCreatureDominantDesire,  &PlayerActionState::SubStatePerformForceCreatureDominantDesire,       NULL                                                          }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"WaitForObjectToBeNearPos",            {&PlayerActionState::SubStateInitiateWaitForObjectToBeNear,        &PlayerActionState::SubStatePerformWaitForObjectToBeNear,             NULL                                                          }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"WaitForSpellToWearOff",               {NULL,                                                             &PlayerActionState::SubStatePerformWaitForSpellToWearOff,             NULL                                                          }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"CreateFoodFromContainer",             {NULL,                                                             &PlayerActionState::SubStatePerformCreateFoodFromContainer,           NULL                                                          }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"CreateWoodFromContainer",             {NULL,                                                             &PlayerActionState::SubStatePerformCreateWoodFromContainer,           NULL                                                          }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"SetCreatureSpeedForJourney",          {NULL,                                                             &PlayerActionState::SubStatePerformSetCreatureSpeedForJourney,        NULL                                                          }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT},
	{"MakeWorshippersChantForSpell",        {&PlayerActionState::SubStateInitiateMakeWorshippersChantForSpell, &PlayerActionState::SubStatePerformMakeWorshippersChantForSpell,      &PlayerActionState::SubStateFinishMakeWorshippersChantForSpell}, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_LAST               },
	{"MakeWorshippersChantForSpellNoWait",  {&PlayerActionState::SubStateInitiateMakeWorshippersChantForSpell, &PlayerActionState::SubStatePerformMakeWorshippersChantForSpell,      NULL                                                          }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_LAST               },
	{"SetHandToPos",                        {NULL,                                                             &PlayerActionState::SubStatePerformSetHandToPos,                      NULL                                                          }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_LAST               },
	{"MoveHandToPosDirectYInterpolation",   {&PlayerActionState::SubStateInitiateMoveHandToPos,                &PlayerActionState::SubStatePerformMoveHandToPosDirectYInterpolation, &PlayerActionState::SubStateFinishMoveHandToPos               }, &PlayerActionState::EstimateTimeForMoveToPos,          PLAYER_SUB_ACTION_LAST               },
	{"SetHandToPosDirectY",                 {NULL,                                                             &PlayerActionState::SubStatePerformSetHandToPosDirectY,               NULL                                                          }, &PlayerActionState::EstimateTimeVeryShort,             PLAYER_SUB_ACTION_LAST               },
};
// clang-format on

PlayerActionState::PlayerActionState(GComputerPlayer* computer_player, unsigned long player_number, float hand_speed)
	: GameThingWithPos(MapCoords((unsigned short)128, (unsigned short)128))
{
	ComputerPlayer = computer_player;
	PlayerNumber = player_number;
	field_0x48 = true;
	Uninterruptible = false;
	HandSpeed = hand_speed;
	strcpy(FailureText, "Undefined");
	strcpy(SetupFailureText, "Undefined");
	SetToZero();
	Clear();
}

void PlayerActionState::SetToZero()
{
	NeedPreSubAction = false;
	PreSubActionInserted = false;
	SubActionPart = 0;
	StartTurn = 0;
	EstimatedTime = 0.0f;
	Timer = 0;
	HandPoint.x = HandPoint.y = HandPoint.z = 0.0f;
	TargetPoint.x = TargetPoint.y = TargetPoint.z = 0.0f;
	field_0x70 = 0;
	SpellTarget = NULL;
	GestureProgress = 0.0f;
	HandPointBeforeGesture.x = HandPointBeforeGesture.y = HandPointBeforeGesture.z = 0.0f;
}

void PlayerActionState::ToBeDeleted(bool32_t delete_now)
{
	SubActions.DeleteAll();
	GameThingWithPos::ToBeDeleted(delete_now);
}

void PlayerActionState::CodeCommonToClearAndClearMap()
{
	Uninterruptible = false;
	SubActions.DeleteAll();
	SubActionPart = 0;
	NeedPreSubAction = true;
	PreSubActionInserted = false;
	Timer = 0;
	StartTurn = 0;
	SpellTarget = NULL;
	strcpy(FailureText, "Undefined");
	strcpy(SetupFailureText, "Undefined");
}

void PlayerActionState::Clear()
{
	CodeCommonToClearAndClearMap();
	if (GetPlayer() != NULL)
	{
		DropObjectInHand();
	}
}

void PlayerActionState::OnClearMap()
{
	CodeCommonToClearAndClearMap();
}

void PlayerActionState::AddSubAction(PLAYER_SUB_ACTION type, LHLinkedList<PlayerSubActionArgument*>* arguments)
{
	SubActions.AddToLast(NEW(152) PlayerSubAction(type, arguments));
}

bool PlayerActionState::CheckForDeletedObjectsInAgenda()
{
	for (LHLinkedNode<PlayerSubAction*>* node = SubActions.GetStart(); node != NULL; node = node->next.Get())
	{
		for (LHLinkedNode<PlayerSubActionArgument*>* argumentNode = node->payload->Arguments.GetStart();
		     argumentNode != NULL; argumentNode = argumentNode->next.Get())
		{
			PlayerSubActionArgument* argument = argumentNode->payload;
			if (argument->Type == PLAYER_SUB_ACTION_ARGUMENT_TYPE_THING)
			{
				if (argument->Thing == NULL || (argument->Thing->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
				{
					Clear();
					return false;
				}
				dynamic_cast<GameThingWithPos*>(argument->Thing);
			}
		}
	}
	return true;
}

bool PlayerActionState::Process()
{
	bool result = true;
	GLandscape::ConvertLandscapePointToMapCoord(HandPoint, Pos);
	GetPlayer()->GetLeaderInterfaceStatus()->ReportedHandPos.Set(HandPoint);
	if (IsBusy())
	{
		PlayerSubAction*  subAction = SubActions.GetStart()->payload;
		PLAYER_SUB_ACTION type = subAction->Type;
		if (NeedPreSubAction == true)
		{
			PLAYER_SUB_ACTION preSubAction = PlayerSubStateTableEntry::SubStateTable[type].PreSubAction;
			if (preSubAction != PLAYER_SUB_ACTION_LAST)
			{
				if (type == PLAYER_SUB_ACTION_CAST_SPELL_AT_OBJECT || type == PLAYER_SUB_ACTION_CAST_SPELL_AT_POS)
				{
					long magic = subAction->Arguments.GetAtPosition(1)->IntValue;
					if (magic >= 0 && magic < MAGIC_TYPE_LAST &&
					    GMagicEffectInfo::GetInfo()[magic].PerceivedPlayerDesire == CREATURE_DESIRE_ANGER)
					{
						if (type == PLAYER_SUB_ACTION_CAST_SPELL_AT_OBJECT)
						{
							preSubAction = PLAYER_SUB_ACTION_MOVE_HAND_NEAR_OBJECT;
						}
						else
						{
							preSubAction = PLAYER_SUB_ACTION_MOVE_HAND_NEAR_POS;
						}
					}
				}
				PlayerSubActionArgument* argument = NEW(223) PlayerSubActionArgument(*subAction->Arguments.GetHead());
				LHLinkedList<PlayerSubActionArgument*>* arguments = PlayerSubActionArgument::CreateList(argument);
				SubActions.Add(NEW(226) PlayerSubAction(preSubAction, arguments));
				NeedPreSubAction = false;
				PreSubActionInserted = true;
				return true;
			}
		}
		int partResult = PLAYER_SUB_STATE_RESULT_FINISHED;
		int (PlayerActionState::*function)(LHLinkedList<PlayerSubActionArgument*>& arguments) =
			PlayerSubStateTableEntry::SubStateTable[type].Function[SubActionPart];
		if (function != NULL)
		{
			partResult = (this->*function)(subAction->Arguments);
		}
		switch (partResult)
		{
		case PLAYER_SUB_STATE_RESULT_FINISHED:
			NextSubActionPart();
			break;
		case PLAYER_SUB_STATE_RESULT_FAILURE:
			Clear();
			result = false;
			break;
		}
	}
	GetPlayer()->GetLeaderInterfaceStatus()->CameraPos = HandPoint;
	MapCoords handCoords(HandPoint);
	handCoords.altitude = 0.0f;
	GetPlayer()->GetLeaderInterfaceStatus()->UpdateHandInfo(handCoords, HandPoint);
	for (LHLinkedNode<PlayerSubAction*>* node = SubActions.GetStart(); node != NULL; node = node->next.Get())
	{
		GGlobal::Global.debug.SetMessage(PLAYER_ACTION_DEBUG_CATEGORY, node->payload->GetText());
	}
	return result;
}

void PlayerActionState::NextSubActionPart()
{
	SubActionPart++;
	if (SubActionPart == PLAYER_SUB_STATE_FUNCTION_LAST)
	{
		SubActionPart = 0;
		PlayerSubAction* subAction = SubActions.GetStart()->payload;
		subAction->Arguments.DeleteAll();
		SubActions.Remove(subAction);
		delete subAction;
		if (PreSubActionInserted)
		{
			PreSubActionInserted = false;
		}
		else
		{
			NeedPreSubAction = true;
		}
	}
}

void PlayerActionState::AllSubActionsAddedNow()
{
	StartTurn = GGame::g_game->data.GameTurn;
	EstimatedTime = 0.0f;
	for (LHLinkedNode<PlayerSubAction*>* node = SubActions.GetStart(); node != NULL; node = node->next.Get())
	{
		float (PlayerActionState::*estimateTime)(LHLinkedList<PlayerSubActionArgument*>& arguments) =
			PlayerSubStateTableEntry::SubStateTable[node->payload->Type].EstimateTime;
		EstimatedTime += (this->*estimateTime)(node->payload->Arguments);
	}
}

bool32_t PlayerActionState::IsBusy()
{
	return SubActions.count > 0;
}

float PlayerActionState::GetProgress()
{
	float progress = (float)((GGame::g_game->data.GameTurn - StartTurn) / GGameInfo::Info.NumGameTicksPerSecond());
	if (EstimatedTime <= 0.0f)
	{
		progress = 0.0f;
	}
	else
	{
		progress /= EstimatedTime;
		CLAMP(progress, 0.0f, 1.0f);
	}
	return progress;
}

GPlayer* PlayerActionState::GetPlayer()
{
	return GGame::g_game->GetPlayer(PlayerNumber);
}

void PlayerActionState::UpdateHandPointAltitude()
{
	HandPoint.y = LH3DIsland::GetAltitude(HandPoint) + PLAYER_ACTION_HAND_HEIGHT;
}

void PlayerActionState::fn_00650950(LHPoint* points)
{
	if (SpellTarget != NULL)
	{
		points[1] = HandPoint;
		GLandscape::ConvertMapCoordToLandscapePoint(SpellTarget->GetInteractPos(), points[0]);
		points[2] = points[0] - points[1];
		points[2].Normalize();
	}
}

void PlayerActionState::GetGesturePoint(GESTURE_TYPE type, float fraction, LHPoint* point)
{
	AnimatedGesture* gesture = AnimatedGestures::GetGesture(type);
	LHPoint          offset;
	gesture->GetPointAtFrac(fraction, &offset);
	LHPoint position = HandPointBeforeGesture;
	position.x += offset.x * PLAYER_ACTION_GESTURE_SCALE;
	point->x = position.x;
	position.y += offset.z * PLAYER_ACTION_GESTURE_SCALE;
	point->y = position.y;
	point->z = position.z;
}

GESTURE_TYPE PlayerActionState::GetGesture(MAGIC_TYPE magic, unsigned long index)
{
	SPELL_SEED_TYPE seed = GMagicInfo::GetInfo()[magic]->SpellSeedType;
	if (index == 0)
		return GSpellSeedInfo::GetInfo()[seed].Gesture;
	return GSpellSeedInfo::GetInfo()[seed].SecondGesture;
}

bool32_t PlayerActionState::ValidateSetup(bool32_t valid, char* failure_text)
{
	if (!valid)
	{
		strcpy(SetupFailureText, failure_text);
	}
	return valid;
}

PlayerSubAction::PlayerSubAction(PLAYER_SUB_ACTION type, LHLinkedList<PlayerSubActionArgument*>* arguments)
{
	Type = type;
	for (LHLinkedNode<PlayerSubActionArgument*>* node = arguments->GetStart(); node != NULL; node = node->next.Get())
	{
		Arguments.AddToLast(node->payload);
	}
	arguments->RemoveAll();
	delete arguments;
}

PlayerSubAction::~PlayerSubAction()
{
	Arguments.DeleteAll();
}

char* PlayerSubAction::GetText()
{
	// BW1W120 00d47b30 BW1M119 01b42e94
	static char text[1024];
	sprintf(text, "%s(", PlayerSubStateTableEntry::SubStateTable[Type].Name);
	for (LHLinkedNode<PlayerSubActionArgument*>* node = Arguments.GetStart(); node; node = node->next.Get())
	{
		sprintf(text + strlen(text), "%s", node->payload->GetText());
		if (node->next.Get())
			sprintf(text + strlen(text), ", ");
	}
	sprintf(text + strlen(text), ")");
	return text;
}

LHLinkedList<PlayerSubActionArgument*>* PlayerSubActionArgument::CreateList(PlayerSubActionArgument* first)
{
	LHLinkedList<PlayerSubActionArgument*>* list = NEW(432) LHLinkedList<PlayerSubActionArgument*>;
	list->AddToLast(first);
	return list;
}

LHLinkedList<PlayerSubActionArgument*>* PlayerSubActionArgument::CreateList(PlayerSubActionArgument* first,
                                                                            PlayerSubActionArgument* second)
{
	LHLinkedList<PlayerSubActionArgument*>* list = NEW(439) LHLinkedList<PlayerSubActionArgument*>;
	list->AddToLast(first);
	list->AddToLast(second);
	return list;
}

LHLinkedList<PlayerSubActionArgument*>* PlayerSubActionArgument::CreateList(PlayerSubActionArgument* first,
                                                                            PlayerSubActionArgument* second,
                                                                            PlayerSubActionArgument* third)
{
	LHLinkedList<PlayerSubActionArgument*>* list = NEW(447) LHLinkedList<PlayerSubActionArgument*>;
	list->AddToLast(first);
	list->AddToLast(second);
	list->AddToLast(third);
	return list;
}

LHLinkedList<PlayerSubActionArgument*>* PlayerSubActionArgument::CreateList(PlayerSubActionArgument* first,
                                                                            PlayerSubActionArgument* second,
                                                                            PlayerSubActionArgument* third,
                                                                            PlayerSubActionArgument* fourth)
{
	LHLinkedList<PlayerSubActionArgument*>* list = NEW(456) LHLinkedList<PlayerSubActionArgument*>;
	list->AddToLast(first);
	list->AddToLast(second);
	list->AddToLast(third);
	list->AddToLast(fourth);
	return list;
}

LHLinkedList<PlayerSubActionArgument*>* PlayerSubActionArgument::NullList()
{
	return NEW(466) LHLinkedList<PlayerSubActionArgument*>;
}

PlayerSubActionArgument::PlayerSubActionArgument(GameThingWithPos* thing)
{
	SetToZero();
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_THING;
	Thing = thing;
}

PlayerSubActionArgument::PlayerSubActionArgument(const LHPoint& point)
{
	SetToZero();
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_POINT;
	PointValue = point;
}

PlayerSubActionArgument::PlayerSubActionArgument(char* text)
{
	SetToZero();
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_TEXT;
	strcpy(Text, text);
}

PlayerSubActionArgument::PlayerSubActionArgument(int value)
{
	SetToZero();
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_INT;
	IntValue = value;
}

PlayerSubActionArgument::PlayerSubActionArgument(GPlayer* player)
{
	SetToZero();
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_PLAYER;
	Player = player;
}

PlayerSubActionArgument::PlayerSubActionArgument(float value)
{
	SetToZero();
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_FLOAT;
	FloatValue = value;
}

void PlayerSubActionArgument::SetToZero()
{
	Thing = NULL;
	Player = NULL;
}

PlayerSubActionArgument& PlayerSubActionArgument::operator=(const PlayerSubActionArgument& other)
{
	switch (other.Type)
	{
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_POINT:
		PointValue = PointValue;
		break;
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_TEXT:
		strncpy(Text, other.Text, sizeof(Text));
		break;
	default:
		break;
	}
	Type = other.Type;
	return *this;
}

PlayerSubActionArgument& PlayerSubActionArgument::operator=(GameThingWithPos* value)
{
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_THING;
	Thing = value;
	return *this;
}

PlayerSubActionArgument& PlayerSubActionArgument::operator=(const LHPoint& value)
{
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_POINT;
	PointValue = value;
	return *this;
}

PlayerSubActionArgument& PlayerSubActionArgument::operator=(char* value)
{
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_TEXT;
	strncpy(Text, value, sizeof(Text));
	return *this;
}

PlayerSubActionArgument& PlayerSubActionArgument::operator=(int value)
{
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_INT;
	IntValue = value;
	return *this;
}

PlayerSubActionArgument& PlayerSubActionArgument::operator=(GPlayer* value)
{
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_PLAYER;
	Player = value;
	return *this;
}

PlayerSubActionArgument& PlayerSubActionArgument::operator=(float value)
{
	Type = PLAYER_SUB_ACTION_ARGUMENT_TYPE_FLOAT;
	FloatValue = value;
	return *this;
}

bool PlayerSubActionArgument::operator==(const PlayerSubActionArgument& other)
{
	if (Type == other.Type)
	{
		switch (Type)
		{
		case PLAYER_SUB_ACTION_ARGUMENT_TYPE_POINT:
			if (PointValue.x == other.PointValue.x && PointValue.y == other.PointValue.y &&
			    PointValue.z == other.PointValue.z)
				return true;
			break;
		case PLAYER_SUB_ACTION_ARGUMENT_TYPE_TEXT:
			return strcmp(Text, other.Text) == 0;
		default:
			return true;
		}
	}
	return false;
}

bool PlayerSubActionArgument::operator!=(const PlayerSubActionArgument& other)
{
	return !(*this == other);
}

bool PlayerSubActionArgument::operator>=(const PlayerSubActionArgument& other)
{
	if (Type != other.Type)
		return false;
	switch (Type)
	{
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_POINT:
		return false;
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_TEXT:
		return strcmp(Text, other.Text) >= 0;
	default:
		return IntValue >= other.IntValue;
	}
}

bool PlayerSubActionArgument::operator<=(const PlayerSubActionArgument& other)
{
	if (Type != other.Type)
		return false;
	switch (Type)
	{
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_POINT:
		return false;
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_TEXT:
		return strcmp(Text, other.Text) <= 0;
	default:
		return IntValue <= other.IntValue;
	}
}

bool PlayerSubActionArgument::operator<(const PlayerSubActionArgument& other)
{
	if (Type != other.Type)
		return false;
	switch (Type)
	{
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_POINT:
		return false;
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_TEXT:
		return strcmp(Text, other.Text) < 0;
	default:
		return IntValue < other.IntValue;
	}
}

bool PlayerSubActionArgument::operator>(const PlayerSubActionArgument& other)
{
	if (Type != other.Type)
		return false;
	switch (Type)
	{
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_POINT:
		return false;
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_TEXT:
		return strcmp(Text, other.Text) > 0;
	default:
		return IntValue > other.IntValue;
	}
}

char* PlayerSubActionArgument::GetText()
{
	// BW1W120 00d47a30 BW1M119 01b42d94
	static char text[256];
	switch (Type)
	{
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_THING:
		sprintf(text, Thing->GetDebugText());
		break;
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_POINT:
		sprintf(text, "%.1f, %.1f, %.1f", PointValue.x, PointValue.y, PointValue.z);
		break;
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_TEXT:
		strcpy(text, Text);
		break;
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_INT:
		sprintf(text, "%d", IntValue);
		break;
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_PLAYER:
		sprintf(text, "%s", WCHAR2CHAR(Player->name));
		break;
	case PLAYER_SUB_ACTION_ARGUMENT_TYPE_FLOAT:
		sprintf(text, "%.2f", FloatValue);
		break;
	default:
		return "Invalid";
	}
	return text;
}

bool32_t PlayerActionState::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WritePtr((GameThing*)ComputerPlayer);
		file.WriteSafe(SubActions);
		file.WriteIt(NeedPreSubAction);
		file.WriteIt(PreSubActionInserted);
		file.WriteIt(SubActionPart);
		file.WriteIt(StartTurn);
		file.WriteIt(EstimatedTime);
		file.WriteIt(Timer);
		file.WriteIt(field_0x48);
		file.WriteIt(PlayerNumber);
		file.WriteIt(HandPoint);
		file.WriteIt(TargetPoint);
		file.WriteIt(HandSpeed);
		file.WritePtr((GameThing*)SpellTarget);
		file.WriteIt(GestureProgress);
		file.WriteIt(HandPointBeforeGesture);
		return true;
	}
	return false;
}

bool32_t PlayerActionState::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadPtr((GameThing**)&ComputerPlayer);
		file.ReadSafe(SubActions);
		file.ReadIt(NeedPreSubAction);
		file.ReadIt(PreSubActionInserted);
		file.ReadIt(SubActionPart);
		file.ReadIt(StartTurn);
		file.ReadIt(EstimatedTime);
		file.ReadIt(Timer);
		file.ReadIt(field_0x48);
		file.ReadIt(PlayerNumber);
		file.ReadIt(HandPoint);
		file.ReadIt(TargetPoint);
		file.ReadIt(HandSpeed);
		file.ReadPtr((GameThing**)&SpellTarget);
		file.ReadIt(GestureProgress);
		file.ReadIt(HandPointBeforeGesture);
		return true;
	}
	return false;
}

void PlayerActionState::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

bool32_t PlayerSubAction::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(Type);
		file.WriteSafe(Arguments);
		return true;
	}
	return false;
}

bool32_t PlayerSubAction::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(Type);
		file.ReadSafe(Arguments);
		return true;
	}
	return false;
}

bool32_t PlayerSubActionArgument::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(Type);
		file.WritePtr((GameThing*)Thing);
		file.WriteArray(Text, sizeof(Text));
		file.WriteIt(IntValue);
		file.WritePtr(Player);
		file.WriteIt(FloatValue);
		file.WriteIt(PointValue);
		return true;
	}
	return false;
}

bool32_t PlayerSubActionArgument::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(Type);
		file.ReadPtr((GameThing**)&Thing);
		file.ReadArray(Text);
		file.ReadIt(IntValue);
		file.ReadPtr((GameThing**)&Player);
		file.ReadIt(FloatValue);
		file.ReadIt(PointValue);
		return true;
	}
	return false;
}

void PlayerActionState::DropObjectInHand()
{
	if (GetPlayer()->GetLeaderInterfaceStatus() == NULL || GetPlayer()->GetLeaderInterfaceStatus()->IsSpaceInHands())
	{
		return;
	}
	GestureSystemPacketData data;
	data.SetCastPosition(MapCoords(HandPoint));
	GInterfaceStatus* status = GetPlayer()->GetLeaderInterfaceStatus();
	LHPoint           zero(0.0f, 0.0f, 0.0f);
	status->HandPhysics.ThrowVelocity = zero;
	status->HandPhysics.ThrowAngularVelocity.Set(0.0f, 0.0f, 0.0f);
	status->HandPhysics.HandPos = HandPoint;
	status->HandPhysics.HandAngleX = 0.0f;
	status->HandPhysics.HandAngleY = 0.0f;
	status->HandPhysics.HandAngleZ = 0.0f;
	GetPlayer()->GetLeaderInterfaceStatus()->GetInterface()->ApplyCoordToHandObject(&data);
}

#ifndef VERSION_BW1W100
// BW1W120 006523d0 BW1M119 null
void fn_006523D0() {}

// BW1W120 006523e0 BW1M119 null
void fn_006523E0() {}

// BW1W120 006523f0 BW1M119 null
void fn_006523F0() {}

// BW1W120 00652400 BW1M119 null
void fn_00652400() {}

// BW1W120 00652410 BW1M119 null
void fn_00652410() {}

// BW1W120 00652420 BW1M119 null
void fn_00652420() {}

// BW1W120 00652430 BW1M119 null
void fn_00652430() {}

// BW1W120 00652440 BW1M119 null
void fn_00652440() {}
#endif
