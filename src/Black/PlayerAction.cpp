#include "GameTimeConstants.h"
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

#define PLAYER_ACTION_DEBUG_CATEGORY 4

PlayerActionState::PlayerActionState(GComputerPlayer* computer_player, unsigned long player_number, float hand_speed)
	: GameThingWithPos(MapCoords((unsigned short)128, (unsigned short)128))
{
	ComputerPlayer = computer_player;
	PlayerNumber = player_number;
	field_0x48 = true;
	field_0x88 = false;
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
	field_0x88 = false;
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
	SubActions.AddToEnd(NEW(152) PlayerSubAction(type, arguments));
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

GPlayer* PlayerActionState::GetPlayer()
{
	return GGame::g_game->GetPlayer(PlayerNumber);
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
		Arguments.AddToEnd(node->payload);
	}
	arguments->RemoveAll();
	delete arguments;
}

PlayerSubAction::~PlayerSubAction()
{
	Arguments.DeleteAll();
}

void PlayerActionState::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}
