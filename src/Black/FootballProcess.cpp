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

// BW1W120 008ddf88 BW1M119 0161e954
static const float PlayStateSeconds = 15.0f;

// BW1W120 00be9fd0 BW1M119 019730e8
static char PlayStateNames[Football::_FOOTBALL_STATES_COUNT][64] = {
	"WaitingForPlayers", //
	"Playing",           //
	"Paused",            //
	"Scored",            //
	"Ended",             //
};

uint32_t Football::Process()
{
#if !defined(VERSION_BW1W100)
	Ball* ball = GetBall();
	if (GUtils::GetDistanceInMetres(ball->Pos, Pos) > FOOTBALL_MAX_BALL_DISTANCE || ball->Pos.IsWater())
	{
		ball->ToBeDeleted(false);
		TheBall = NULL;
		GetBall();
		return true;
	}
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		if (player->GetLeaderInterfaceStatus() != NULL &&
		    player->GetLeaderInterfaceStatus()->GetFirstObjectInCurrentHand() == ball &&
		    GUtils::GetDistanceInMetres(ball->Pos, Pos) > FOOTBALL_MAX_HELD_BALL_DISTANCE)
		{
			ball->ToBeDeleted(false);
			TheBall = NULL;
			GetBall();
			return true;
		}
	}
#endif

	// BW1W120 00cd0350 BW1M119 016d48f8
	static uint32_t LastTurn = 0;
#if defined(VERSION_BW1W100)
	if (GGame::g_game->GetGameTurn() == LastTurn)
	{
		return true;
	}
#else
	if (GGame::g_game->GetGameTurn() != LastTurn)
#endif
	{
		LastTurn = GGame::g_game->GetGameTurn();
		GGlobal::Global.debug.SetMessage(FOOTBALL_DEBUG_CATEGORY, "Football State: %s", PlayStateNames[PlayState]);
		GGlobal::Global.debug.SetMessage(FOOTBALL_DEBUG_CATEGORY, "Home (%d) v Away (%d)", HomeScore, AwayScore);

		if (MexicanWaveTimer == 0)
		{
			if (MexicanWave[MexicanWaveIndex].Get() != NULL && !MexicanWave[MexicanWaveIndex].Get()->IsMoving())
			{
				MexicanWave[MexicanWaveIndex].Get()->SetTopState(VILLAGER_STATE_FOOTBALL_MEXICAN_WAVE);
			}
			MexicanWaveIndex++;
			if (MexicanWaveIndex >= ARRAY_SIZE(MexicanWave))
			{
				MexicanWaveTimer = FOOTBALL_MEXICAN_WAVE_TURNS;
				MexicanWaveIndex = 0;
			}
		}
		else
		{
			MexicanWaveTimer--;
		}

		if (PlayState == FOOTBALL_STATES_WAITING_FOR_PLAYERS)
		{
			if (HasMostHomeTeamPositionsBeenFilled() && HasMostAwayTeamPositionsBeenFilled())
			{
				if (++TurnCounter > GameInfo.ConvertRealWorldSecondsToGameTicks(FOOTBALL_KICK_OFF_WAIT_SECONDS))
				{
#if defined(VERSION_BW1W100)
					GetBall()->MoveMapObject(Pos);
#else
					if (!ball->InPhysics)
					{
						ball->MoveMapObject(Pos);
					}
#endif
					ReadyForKickOff = true;
					TurnCounter = 0;
				}
				if (ReadyForKickOff == true && HasMostPlayersGotIntoPosition() == true)
				{
					PlayState = FOOTBALL_STATES_IN_PLAY;
					PlayStateTimer = GameInfo.ConvertRealWorldSecondsToGameTicks(PlayStateSeconds);
					SortNearestToEnemyGoal();
					for (uint32_t side = 0; side < ARRAY_SIZE(NearestToEnemyGoal); side++)
					{
						AssignTeamMembersTasks(NearestToEnemyGoal[side]);
					}
				}
			}
#if !defined(VERSION_BW1W100)
			else if (++TurnCounter > GameInfo.ConvertRealWorldSecondsToGameTicks(FOOTBALL_ABANDON_SECONDS))
			{
				LHLinkedNode<Villager*>* node = HomeTeam.GetStart();
				while (node != NULL)
				{
					LHLinkedNode<Villager*>* next = node->next.Get();
					if (node != NULL && node->payload != NULL)
					{
						node->payload->SetTopState(VILLAGER_STATE_GO_HOME);
					}
					node = next;
				}
				node = AwayTeam.GetStart();
				while (node != NULL)
				{
					LHLinkedNode<Villager*>* next = node->next.Get();
					if (node != NULL && node->payload != NULL)
					{
						node->payload->SetTopState(VILLAGER_STATE_GO_HOME);
					}
					node = next;
				}
				if (TheBall != NULL)
				{
					Reaction::RemoveAllReactionsInitiatedByObject(TheBall);
				}
			}
#endif
		}
		else if (PlayState == FOOTBALL_STATES_IN_PLAY)
		{
#if !defined(VERSION_BW1W100)
			if (GetNumberOfPeopleInHomeTeam() == 0 || GetNumberOfPeopleInAwayTeam() == 0 ||
			    (GetNumberOfPeopleInHomeTeam() == 1 && GetNumberOfPeopleInAwayTeam() == 1))
			{
				PlayState = FOOTBALL_STATES_WAITING_FOR_PLAYERS;
			}
			else
#endif
			{
				if (AvailableToVillagers == true)
				{
					TurnCounter++;
#if defined(VERSION_BW1W100)
					if (GetTown()->desire.GetSortedDesire(0)->Type != TOWN_DESIRE_INFO_FOR_RELAXATION &&
					    TurnCounter >
					        GameInfo.ConvertRealWorldSecondsToGameTicks(GetTown()->GetInfo()->FootballMatchDuration))
					{
						StopFootballGame();
					}
#else
					TOWN_DESIRE_INFO desire = GetTown()->desire.GetSortedDesire(0)->Type;
					if (desire != TOWN_DESIRE_INFO_FOR_RELAXATION && desire != TOWN_DESIRE_INFO_FOR_PLAYTIME &&
					    TurnCounter > FOOTBALL_DESIRE_TURNS)
					{
						LastMatchTurn = GGame::g_game->GetGameTurn();
						StopFootballGame();
					}
#endif
				}
				Ball* matchBall = GetBall();
				if (matchBall != NULL)
				{
					if (ProcessBall(matchBall) != true)
					{
						Villager* homePlayer = HomeTeam.GetHead();
						Villager* awayPlayer = AwayTeam.GetHead();
						float     homeDistance = (uint32_t)GUtils::FastDistance(homePlayer->Pos, matchBall->Pos);
						float     awayDistance = (uint32_t)GUtils::FastDistance(awayPlayer->Pos, matchBall->Pos);
						Villager* retriever = homeDistance > awayDistance ? homePlayer : awayPlayer;
						LHLinkedNode<Villager*>* node;
						for (node = HomeTeam.GetStart(); node != NULL; node = node->next.Get())
						{
							Villager* player = node->payload;
							if (player != retriever && player != BallChaser && PlayState != FOOTBALL_STATES_SCORED
#if !defined(VERSION_BW1W100)
							    && player->GetTopState() != VILLAGER_STATE_FOOTBALL_MATCH_PAUSED
#endif
							)
							{
								player->SetTopState(VILLAGER_STATE_FOOTBALL_MATCH_PAUSED);
							}
						}
						for (node = AwayTeam.GetStart(); node != NULL; node = node->next.Get())
						{
							Villager* player = node->payload;
							if (player != retriever && player != BallChaser && PlayState != FOOTBALL_STATES_SCORED
#if !defined(VERSION_BW1W100)
							    && player->GetTopState() != VILLAGER_STATE_FOOTBALL_MATCH_PAUSED
#endif
							)
							{
								player->SetTopState(VILLAGER_STATE_FOOTBALL_MATCH_PAUSED);
							}
						}
						if (BallChaser == NULL)
						{
							retriever->StartMoveToObject(matchBall,
							                             VILLAGER_STATE_ARRIVED_AT_PICK_UP_BALL_FOR_DEAD_BALL);
							BallChaser = retriever;
						}
					}
					else
					{
						BallChaser = NULL;
						SortList(HomeTeam, 0);
						SortList(AwayTeam, 1);
						SortNearestToEnemyGoal();
						if (PlayStateTimer >= GameInfo.ConvertRealWorldSecondsToGameTicks(PlayStateSeconds))
						{
							for (uint32_t side = 0; side < ARRAY_SIZE(NearestToEnemyGoal); side++)
							{
								AssignTeamMembersTasks(NearestToEnemyGoal[side]);
							}
							PlayStateTimer = 0;
						}
						else
						{
							PlayStateTimer++;
						}
						for (uint32_t team = 0; team < ARRAY_SIZE(NearestToEnemyGoal); team++)
						{
							AssignTeamMembersSubTasks(NearestToEnemyGoal[team]);
						}
					}
				}
				field_0x20c = 0;
			}
		}
		else if (PlayState == FOOTBALL_STATES_SCORED)
		{
			GoalTimer++;
			if (GoalTimer > FOOTBALL_GOAL_CELEBRATION_TURNS)
			{
				PlayState = FOOTBALL_STATES_IN_PLAY;
				PlayStateTimer = GameInfo.ConvertRealWorldSecondsToGameTicks(PlayStateSeconds);
			}
		}
	}

#if !defined(VERSION_BW1W100)
	if (TheBall != NULL && !TheBall->IsAvailable())
	{
		TheBall = NULL;
		StopGame();
	}
#endif
	uint32_t i;
	for (i = 0; i < ARRAY_SIZE(Players); i++)
	{
		if (Players[i] != NULL && !Players[i]->IsAvailable())
		{
			Players[i] = NULL;
		}
	}
	for (i = 0; i < ARRAY_SIZE(Spectators); i++)
	{
		if (Spectators[i] != NULL && !Spectators[i]->IsAvailable())
		{
			Spectators[i] = NULL;
		}
	}
	if (TrackedThing != NULL && !TrackedThing->IsAvailable())
	{
		TrackedThing = NULL;
	}
	if (Referee != NULL && !Referee->IsAvailable())
	{
		Referee = NULL;
	}
	LHLinkedNode<Villager*>* next;
	LHLinkedNode<Villager*>* node;
	for (node = HomeTeam.GetStart(); node != NULL; node = next)
	{
		next = node->next.Get();
		if (node != NULL && node->payload != NULL && !node->payload->IsAvailable())
		{
			HomeTeam.Remove(node->payload);
		}
	}
	for (node = AwayTeam.GetStart(); node != NULL; node = next)
	{
		next = node->next.Get();
		if (node != NULL && node->payload != NULL && !node->payload->IsAvailable())
		{
			AwayTeam.Remove(node->payload);
		}
	}
	for (i = 0; i < ARRAY_SIZE(NearestToEnemyGoal); i++)
	{
		for (node = NearestToEnemyGoal[i].GetStart(); node != NULL; node = next)
		{
			next = node->next.Get();
			if (node != NULL && node->payload != NULL && !node->payload->IsAvailable())
			{
				NearestToEnemyGoal[i].Remove(node->payload);
			}
		}
	}
	for (i = 0; i < ARRAY_SIZE(MarkTargets); i++)
	{
		if (MarkTargets[i] != NULL && !MarkTargets[i]->IsAvailable())
		{
			MarkTargets[i] = NULL;
		}
		if (NearestDefenderToBall[i] != NULL && !NearestDefenderToBall[i]->IsAvailable())
		{
			NearestDefenderToBall[i] = NULL;
		}
	}
	if (BallChaser != NULL && !BallChaser->IsAvailable())
	{
		BallChaser = NULL;
	}
	for (i = 0; i < ARRAY_SIZE(MexicanWave); i++)
	{
		if (MexicanWave[i].Get() != NULL && !MexicanWave[i].Get()->IsAvailable())
		{
			MexicanWave[i].Clear();
		}
	}
	return true;
}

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
	PlayStateTimer = GameInfo.ConvertRealWorldSecondsToGameTicks(PlayStateSeconds);
}

LHLinkedList<Villager*>& Football::GetTeam(Villager* villager)
{
	return IsPlayerOnHomeTeam(villager) ? HomeTeam : AwayTeam;
}

#if !defined(VERSION_BW1W100)
LHLinkedList<Villager*>& Football::GetOpposingTeam(Villager* villager)
{
	return IsPlayerOnHomeTeam(villager) ? AwayTeam : HomeTeam;
}
#endif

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
