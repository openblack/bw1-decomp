#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */
#include "Football.h"

#include "Ball.h"
#include "Game.h"
#include "GameInfo.h"
#include "Global.h"
#include "InterfaceStatus.h"
#include "Player.h"
#include "Reaction.h"
#include "Town.h"
#include "TownDesire.h"
#include "TownInfo.h"
#include "Utils.h"
#include "Villager.h"

void Football::AssignTeamMembersTasks(LHLinkedList<Villager*>& team)
{
	unsigned long index = 0;
	for (LHLinkedNode<Villager*>* node = team.GetStart(); node != NULL; node = node->next.Get(), index++)
	{
		VILLAGER_STATES state;
		if (index == team.count - 1)
		{
			state = VILLAGER_STATE_FOOTBALL_GOALIE;
		}
		else if (index >= team.count / 2)
		{
			state = VILLAGER_STATE_FOOTBALL_DEFENDER;
			node->payload->FootballPositionIndex = index - team.count / 2;
		}
		else
		{
			state = VILLAGER_STATE_FOOTBALL_ATTACKER;
			node->payload->FootballPositionIndex = index;
		}
		Villager* villager = node->payload;
		if (villager->GetFinalState() != state)
		{
			Villager* player = node->payload;
			player->SetTopState(state);
			player->TurnsUntilNextStateChange = FOOTBALL_SUB_STATE_TURNS;
			player->FootballSubStateDone = true;
		}
		villager->AssignFootballSubState();
	}
}

void Football::AssignTeamMembersSubTasks(LHLinkedList<Villager*>& team)
{
	for (LHLinkedNode<Villager*>* node = team.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->AssignFootballSubState();
	}
}

// BW1W120 inlined BW1M119 inlined
static inline int GetIndexInList(LHLinkedList<Villager*>& list, Villager* villager);

static inline int GetIndexInList(LHLinkedList<Villager*>& list, Villager* villager)
{
	int index = 0;
	for (LHLinkedNode<Villager*>* node = list.GetStart(); node != NULL; node = node->next.Get(), index++)
	{
		if (node->payload == villager)
		{
			return index;
		}
	}
	return -1;
}

int Football::GetHowCloseToBallIndex(Villager* villager)
{
	if (IsPlayerOnHomeTeam(villager))
	{
		return GetIndexInList(HomeTeam, villager);
	}
	return GetIndexInList(AwayTeam, villager);
}

int Football::GetHowCloseToGoalIndex(Villager* villager)
{
	bool32_t onHomeTeam = IsPlayerOnHomeTeam(villager);
	return GetIndexInList(NearestToEnemyGoal[!onHomeTeam], villager);
}

void Football::SetPlayState(FOOTBALL_STATES state)
{
	PlayState = state;
	PlayStateTimer = (uint32_t)(FOOTBALL_PLAY_STATE_SECONDS * GGameInfo::Info.NumGameTicksPerSecond());
}

void Football::SortList(LHLinkedList<Villager*>& list, unsigned long side)
{
	Ball* ball = GetBall();
	if (ball == NULL || !ball->IsAvailable())
	{
		CreateBall();
		ball = GetBall();
	}
	if (list.count > 0 && ball != NULL)
	{
		bool32_t sorted = false;
		while (!sorted)
		{
			LHLinkedNode<Villager*>* node = list.GetStart();
			sorted = true;
			for (unsigned long i = 0; i < list.count - 1; i++)
			{
				Villager*     current = node->payload;
				Villager*     next = node->next.Get()->payload;
				unsigned long distance = GUtils::FastDistance(current->Pos, ball->Pos);
				if (GUtils::FastDistance(next->Pos, ball->Pos) < distance)
				{
					node->payload = next;
					node->next.Get()->payload = current;
					sorted = false;
				}
				node = node->next.Get();
			}
		}

		unsigned long            nearest = 0xffffffff;
		LHLinkedNode<Villager*>* node;
		for (node = list.GetStart(); node != NULL; node = node->next.Get())
		{
			Villager*     villager = node->payload;
			unsigned long distance = GUtils::FastDistance(villager->Pos, ball->Pos);
			if (villager->GetFinalState() == VILLAGER_STATE_FOOTBALL_ATTACKER && distance < nearest)
			{
				nearest = distance;
				MarkTargets[side] = villager;
			}
		}
		for (node = list.GetStart(); node != NULL; node = node->next.Get())
		{
			Villager*     villager = node->payload;
			unsigned long distance = GUtils::FastDistance(villager->Pos, ball->Pos);
			if (villager->GetFinalState() == VILLAGER_STATE_FOOTBALL_DEFENDER && distance < nearest)
			{
				nearest = distance;
				NearestDefenderToBall[side] = villager;
			}
		}
	}
}

void Football::SortNearestToEnemyGoal()
{
	for (unsigned long side = 0; side < 2; side++)
	{
		LHLinkedList<Villager*>& list = NearestToEnemyGoal[side];
		list.RemoveAll();
		LHLinkedList<Villager*>& team = side == 0 ? HomeTeam : AwayTeam;
		MapCoords                goal = GetGoalPosition(!side);
		for (LHLinkedNode<Villager*>* node = team.GetStart(); node != NULL; node = node->next.Get())
		{
			Villager* villager = node->payload;
			if (NearestToEnemyGoal[side].count == 0)
			{
				list.Add(villager);
				continue;
			}
			unsigned long            distance = GUtils::FastDistance(goal, villager->Pos);
			bool32_t                 inserted = false;
			LHLinkedNode<Villager*>* other;
			for (other = list.GetStart(); other != NULL; other = other->next.Get())
			{
				if (distance < GUtils::FastDistance(goal, other->payload->Pos))
				{
					LHLinkedNode<Villager*>* previous = NULL;
					for (LHLinkedNode<Villager*>* search = list.GetStart(); search != NULL && search != other;
					     search = search->next.Get())
					{
						previous = search;
					}
					list.InsertAfter(villager, previous);
					inserted = true;
					break;
				}
			}
			if (!inserted)
			{
				list.AddToLast(villager);
			}
		}
	}
}
