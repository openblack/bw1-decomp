#include "MapCoordsMeters.h" /* For MetresPerMapCell, ahead of GameTimeConstants.h's constants in .rdata */
#include "GameTimeConstants.h"
#include "Villager.h"

#include "Ball.h"
#include "ColourConstants.h" /* For White */
#include "Football.h"
#include "Landscape.h"
#include "Object.h"
#include "Rand.h"
#include "Utils.h"
#include "VillagerFootballStates.h"

#ifdef VERSION_BW1W100
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - ((line) < 181 ? 0 : (line) < 331 ? 2 : (line) < 597 ? 3 : (line) < 846 ? 6 : 11))

#define FOOTBALL_TOUCH_DISTANCE 0.001f
#else
#define FOOTBALL_TOUCH_DISTANCE GetHeight()
#endif

// clang-format off
VillagerFootballStateEntry VillagerFootballStateEntry::AttackerStates[_FOOTBALL_SUBSTATES_ATTACKER_COUNT] = {
	{"AttackerShoot", &Villager::FootballerIsNearestBallPrecondition, NULL, &Villager::FootballAttackerShootPriority, &Villager::FootballAttackerShootProcess},
	{"AttackerPass", &Villager::FootballerIsNearestBallPrecondition, NULL, &Villager::FootballAttackerPassPriority, &Villager::FootballAttackerPassProcess},
	{"AttackerLobNearGoal", &Villager::FootballerIsNearestBallPrecondition, NULL, &Villager::FootballAttackerLobNearGoalPriority, &Villager::FootballAttackerLobNearGoalProcess},
	{"AttackerDribble", &Villager::FootballerIsNearestBallPrecondition, NULL, &Villager::FootballAttackerDribblePriority, &Villager::FootballAttackerDribbleProcess},
	{"AttackerMoveToBePassed", &Villager::FootballerIsNotNearestBallPrecondition, NULL, &Villager::FootballAttackerMoveToBePassedPriority, &Villager::FootballAttackerMoveToBePassedProcess},
	{"AttackerGoToBall", &Villager::FootballerIsNotTouchingBallPrecondition, NULL, &Villager::FootballAttackerGoToBallPriority, &Villager::FootballAttackerGoToBallProcess},
	{"AttackerGoHome", &Villager::FootballerIsNotTouchingBallPrecondition, &Villager::FootballerIsNotAtHomePrecondition, &Villager::FootballAttackerGoHomePriority, &Villager::FootballAttackerGoHomeProcess},
	{"AttackerIdle", &Villager::FootballerIsNotQuiteNearBallPrecondition, NULL, &Villager::FootballAttackerIdlePriority, &Villager::FootballAttackerIdleProcess},
};

VillagerFootballStateEntry VillagerFootballStateEntry::DefenderStates[_FOOTBALL_SUBSTATES_DEFENDER_COUNT] = {
	{"DefenderSave", &Villager::FootballerIsQuiteNearBallPrecondition, NULL, &Villager::FootballDefenderSavePriority, &Villager::FootballDefenderSaveProcess},
	{"DefenderClear", &Villager::FootballerIsQuiteNearBallPrecondition, NULL, &Villager::FootballDefenderClearPriority, &Villager::FootballDefenderClearProcess},
	{"DefenderDribble", &Villager::FootballerIsQuiteNearBallPrecondition, NULL, &Villager::FootballDefenderDribblePriority, &Villager::FootballDefenderDribbleProcess},
	{"DefenderPass", &Villager::FootballerIsNearestBallPrecondition, NULL, &Villager::FootballDefenderPassPriority, &Villager::FootballDefenderPassProcess},
	{"DefenderMark", &Villager::FootballerIsNotTouchingBallPrecondition, NULL, &Villager::FootballDefenderMarkPriority, &Villager::FootballDefenderMarkProcess},
	{"DefenderGoToBall", &Villager::FootballerIsNotTouchingBallPrecondition, NULL, &Villager::FootballDefenderGoToBallPriority, &Villager::FootballDefenderGoToBallProcess},
	{"DefenderGoHome", &Villager::FootballerIsNotNearestBallPrecondition, &Villager::FootballerIsNotAtHomePrecondition, &Villager::FootballDefenderGoHomePriority, &Villager::FootballDefenderGoHomeProcess},
	{"DefenderIdle", &Villager::FootballerIsNotQuiteNearBallPrecondition, NULL, &Villager::FootballDefenderIdlePriority, &Villager::FootballDefenderIdleProcess},
};

VillagerFootballStateEntry VillagerFootballStateEntry::GoalieStates[_FOOTBALL_SUBSTATES_GOALIE_COUNT] = {
	{"GoalieSave", &Villager::FootballerIsQuiteNearBallPrecondition, &Villager::FootballerIsAtHomePrecondition, &Villager::FootballGoalieSavePriority, &Villager::FootballGoalieSaveProcess},
	{"GoalieClear", &Villager::FootballerIsQuiteNearBallPrecondition, &Villager::FootballerIsAtHomePrecondition, &Villager::FootballGoalieClearPriority, &Villager::FootballGoalieClearProcess},
	{"GoalieLook", &Villager::FootballerIsAtHomePrecondition, NULL, &Villager::FootballGoalieLookPriority, &Villager::FootballGoalieLookProcess},
	{"GoaliePass", &Villager::FootballerIsQuiteNearBallPrecondition, NULL, &Villager::FootballGoaliePassPriority, &Villager::FootballGoaliePassProcess},
	{"GoalieGoToBall", &Villager::FootballerIsNotTouchingBallPrecondition, NULL, &Villager::FootballGoalieGoToBallPriority, &Villager::FootballGoalieGoToBallProcess},
	{"GoalieGoHome", &Villager::FootballerIsNotAtHomePrecondition, NULL, &Villager::FootballGoalieGoHomePriority, &Villager::FootballGoalieGoHomeProcess},
	{"GoalieIdle", &Villager::FootballerIsNotQuiteNearBallPrecondition, &Villager::FootballerIsAtHomePrecondition, &Villager::FootballGoalieIdlePriority, &Villager::FootballGoalieIdleProcess},
};

// clang-format on

void Villager::AssignFootballSubState()
{
	switch ((uint8_t)GetFinalState())
	{
	case VILLAGER_STATE_FOOTBALL_ATTACKER:
		AssignFootballAttackerSubState();
		break;
	case VILLAGER_STATE_FOOTBALL_GOALIE:
		AssignFootballGoalieSubState();
		break;
	case VILLAGER_STATE_FOOTBALL_DEFENDER:
		AssignFootballDefenderSubState();
		break;
	}
}

void Villager::AssignFootballAttackerSubState()
{
	if (FootballSubStateDone)
	{
		int   bestIndex = _FOOTBALL_SUBSTATES_ATTACKER_COUNT;
		float best = FOOTBALL_MIN_PRIORITY;
		for (uint32_t i = 0; i < _FOOTBALL_SUBSTATES_ATTACKER_COUNT; i++)
		{
			VillagerFootballStateEntry& state = VillagerFootballStateEntry::AttackerStates[i];
			bool32_t                    precondition = (this->*state.Precondition)(GetFootball());
			if (state.SecondPrecondition == NULL || (this->*state.SecondPrecondition)(GetFootball()))
			{
				if (precondition)
				{
					float priority = (this->*state.Priority)(GetFootball());
					if (priority > best)
					{
						best = priority;
						bestIndex = i;
					}
				}
			}
		}
		LivingAction& livingAction = action;
		livingAction.FootballSubState = bestIndex;
		FootballSubStateDone = false;
		FootballSubStateTurns = 0;
	}
}

bool32_t Villager::FootballAttacker()
{
	if (GetFootball() != NULL && GetFootball()->GetBall() != NULL)
	{
		if (TurnsUntilNextStateChange >= 1)
		{
			uint32_t index = action.FootballSubState;
			if (index >= _FOOTBALL_SUBSTATES_ATTACKER_COUNT)
			{
				return true;
			}
			(this->*VillagerFootballStateEntry::AttackerStates[index].Process)(GetFootball());
			if (!(this->*VillagerFootballStateEntry::AttackerStates[index].Precondition)(GetFootball()))
			{
				FootballSubStateDone = true;
				return true;
			}
		}
		else
		{
			TurnsUntilNextStateChange++;
		}
		return true;
	}
	return DecideWhatToDo();
}

void Villager::FootballAttackerShootProcess(Football* football)
{
	Ball* ball = football->GetBall();
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this));
			football->PerturbTarget(&goalPos, this);
			ball->KickBallAtDestination(goalPos, GAME_FLOAT_RAND(153, 4.0f) + 12.0f, 1);
			TurnsUntilNextStateChange = 0;
			FootballSubStateDone = true;
			return;
		}
	}
	FootballAttackerGoToBallProcess(football);
}

void Villager::FootballAttackerPassProcess(Football* football)
{
	Ball* ball = football->GetBall();
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			int index = football->GetHowCloseToGoalIndex(this) - 1;
			if (index >= 0)
			{
#ifdef VERSION_BW1W100
				Villager* target = football->GetTeam(this).GetAtPosition(index);
#else
				Villager* target =
					football->NearestToEnemyGoal[football->IsPlayerOnHomeTeam(this) == false].GetAtPosition(index);
#endif
				MapCoords targetPos = target->Pos;
				if (target->IsMoving())
				{
					targetPos = *target->GetDestPos();
				}
				if (GUtils::GetDistanceInMetres(ball->Pos, targetPos) > 1.0f)
				{
					ball->KickBallAtDestination(targetPos, GAME_FLOAT_RAND(181, 1.0f) + 6.0f, 1);
					TurnsUntilNextStateChange = 0;
				}
			}
			FootballSubStateDone = true;
			return;
		}
	}
	FootballAttackerGoToBallProcess(football);
}

void Villager::FootballAttackerLobNearGoalProcess(Football* football)
{
	Ball* ball = football->GetBall();
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this));
			float     jitterX = GAME_FLOAT_RAND(199, 4.0f) - 2.0f;
			goalPos.SetMetersX(goalPos.MetersX() + jitterX);
			float jitterZ = GAME_FLOAT_RAND(200, 4.0f) - 2.0f;
			goalPos.SetMetersZ(goalPos.MetersZ() + jitterZ);
			MapCoords kickPos = goalPos;
			football->PerturbTarget(&kickPos, this);
			ball->KickBallAtDestination(kickPos, GAME_FLOAT_RAND(203, 1.0f) + 3.0f, 1);
			TurnsUntilNextStateChange = 0;
			FootballSubStateDone = true;
			return;
		}
	}
	FootballAttackerGoToBallProcess(football);
}

void Villager::FootballAttackerDribbleProcess(Football* football)
{
	Ball* ball = football->GetBall();
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			LHPoint myPoint = Pos.GetLHPoint();
			LHPoint goalPoint = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this)).GetLHPoint();
			LHPoint direction = goalPoint - myPoint;
			float   dist = direction.GetNorme();
			direction.Normalize();
			LHPoint   kickPoint = myPoint + direction * (dist / 5.0f);
			MapCoords kickPos(kickPoint);
			football->PerturbTarget(&kickPos, this);
			ball->KickBallAtDestination(kickPos, GAME_FLOAT_RAND(226, 1.0f) + 6.0f, 1);
			TurnsUntilNextStateChange = 0;
			FootballSubStateDone = true;
			return;
		}
	}
	FootballAttackerGoToBallProcess(football);
}

void Villager::FootballAttackerMoveToBePassedProcess(Football* football)
{
	TurnsUntilNextStateChange = 0;
	LHPoint from;
	GLandscape::ConvertMapCoordToLandscapePoint(football->GetGoalPosition(football->IsPlayerOnHomeTeam(this) == false),
	                                            from);
	LHPoint to;
	GLandscape::ConvertMapCoordToLandscapePoint(football->GetGoalPosition(football->IsPlayerOnHomeTeam(this)), to);
	LHPoint along;
	along.Set(to - from);
	LHPoint across;
	across.x = -along.z;
	across.z = along.x;
	across.Normalize();
	LHPoint target;
	target.Set(from + along * (GAME_FLOAT_RAND(247, 0.2f) + 0.6));
	target = target + across * (GAME_FLOAT_RAND(248, 18.0f) - 9.0f);
	MapCoords targetPos;
	GLandscape::ConvertLandscapePointToMapCoord(target, targetPos);
	SetupMoveToPos(targetPos, VILLAGER_STATE_FOOTBALL_ATTACKER);
	FootballSubStateDone = true;
}

void Villager::FootballAttackerGoToBallProcess(Football* football)
{
	Ball* ball = football->GetBall();
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			FootballSubStateDone = true;
			return;
		}
	}
	if ((football->GetBall()->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) && GAME_RAND(265, 3) != 0)
	{
		MapCoords destination = ball->Destination;
		SetupMoveToPos(destination, VILLAGER_STATE_FOOTBALL_ATTACKER);
		action.SetState(LIVING_ACTION_INDEX_TOP, VILLAGER_STATE_FOOTBALL_MOVE_TO_BALL);
		return;
	}
	StartMoveToObject(football->GetBall(), VILLAGER_STATE_FOOTBALL_ATTACKER);
}

void Villager::FootballAttackerGoHomeProcess(Football* football)
{
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	SetupMoveToPos(homePos, VILLAGER_STATE_FOOTBALL_ATTACKER);
	FootballSubStateDone = true;
}

void Villager::FootballAttackerIdleProcess(Football* football)
{
#ifndef VERSION_BW1W100
	LookAtObject(football->GetBall(), LIVING_LOOK_AT_SPEED_NORMAL);
#endif
	football->IsPlayerOnHomeTeam(this);
#ifdef VERSION_BW1W100
	int maxTurns = GAME_RAND(288, 10) + 5;
#else
	int maxTurns = FOOTBALL_IDLE_TURNS;
#endif
	if (TurnsUntilNextStateChange >= maxTurns || (uint32_t)football->GetHowCloseToBallIndex(this) < 2)
	{
		FootballSubStateDone = true;
	}
}

float Villager::FootballAttackerShootPriority(Football* football)
{
	MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this));
	float     distance = GUtils::GetDistanceInMetres(Pos, goalPos);
	CLAMP(distance, 0.0f, 40.0f);
	float closeness = 1.0f - distance / 40.0f;
	CLAMP(closeness, 0.1f, 1.0f);
	long      angle = GUtils::GetAngleFromXZ(Pos, goalPos);
	MapCoords centre = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this) == false);
	uint32_t  diff = labs(angle - GUtils::GetAngleFromXZ(centre, goalPos));
	if (diff > 0x400)
	{
		diff = 0x800 - diff;
	}
	float alignment = 1.0f - (float)(diff >> 11);
	CLAMP(alignment, 0.1f, 1.0f);
	return alignment * closeness;
}

float Villager::FootballAttackerPassPriority(Football* football)
{
	if (football->GetHowCloseToGoalIndex(this) - 1 >= 0)
	{
		return GAME_FLOAT_RAND(331, 0.2f) + 0.8f;
	}
	return 0.0;
}

float Villager::FootballAttackerLobNearGoalPriority(Football* football)
{
	return 0.0;
}

float Villager::FootballAttackerDribblePriority(Football* football)
{
	MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this));
	float     distance = GUtils::GetDistanceInMetres(Pos, goalPos);
	CLAMP(distance, 0.0f, 40.0f);
	float priority = distance / 40.0f;
	CLAMP(priority, 0.1f, 1.0f);
	return priority;
}

float Villager::FootballAttackerMoveToBePassedPriority(Football* football)
{
	float distance = GUtils::GetDistanceInMetres(Pos, football->GetBall()->Pos);
	CLAMP(distance, 0.0f, 20.0f);
	float priority = distance / 20.0f;
	CLAMP(priority, 0.0f, 0.2f);
	return priority;
}

float Villager::FootballAttackerGoToBallPriority(Football* football)
{
	return 0.0;
}

float Villager::FootballAttackerGoHomePriority(Football* football)
{
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	float     distance = GUtils::GetDistanceInMetres(Pos, homePos);
	CLAMP(distance, 0.0f, 20.0f);
	float priority = distance / 20.0f;
	CLAMP(priority, 0.1f, 1.0f);
	return priority;
}

float Villager::FootballAttackerIdlePriority(Football* football)
{
	float distance = GUtils::GetDistanceInMetres(Pos, football->GetBall()->Pos);
	CLAMP(distance, 10.0f, 40.0f);
	float     ballFactor = (distance - 10.0f) / 40.0f;
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	float     homeDistance = GUtils::GetDistanceInMetres(Pos, homePos);
	CLAMP(homeDistance, 0.0f, 10.0f);
	float priority = (1.0f - homeDistance / 10.0f) * ballFactor;
#ifdef VERSION_BW1W100
	CLAMP(priority, 0.0f, 0.15f);
#else
	CLAMP(priority, 0.0f, 1.0f);
#endif
	return priority;
}

void Villager::AssignFootballDefenderSubState()
{
	if (FootballSubStateDone)
	{
		int   bestIndex = _FOOTBALL_SUBSTATES_DEFENDER_COUNT;
		float best = FOOTBALL_MIN_PRIORITY;
		for (uint32_t i = 0; i < _FOOTBALL_SUBSTATES_DEFENDER_COUNT; i++)
		{
			VillagerFootballStateEntry& state = VillagerFootballStateEntry::DefenderStates[i];
			bool32_t                    precondition = (this->*state.Precondition)(GetFootball());
			if (state.SecondPrecondition == NULL || (this->*state.SecondPrecondition)(GetFootball()))
			{
				if (precondition)
				{
					float priority = (this->*state.Priority)(GetFootball());
					if (priority > best)
					{
						best = priority;
						bestIndex = i;
					}
				}
			}
		}
		LivingAction& livingAction = action;
		livingAction.FootballSubState = bestIndex;
		FootballSubStateDone = false;
		FootballSubStateTurns = 0;
	}
}

bool32_t Villager::FootballDefender()
{
	if (GetFootball() != NULL && GetFootball()->GetBall() != NULL)
	{
		if (TurnsUntilNextStateChange >= 1)
		{
			uint32_t index = action.FootballSubState;
			if (index >= _FOOTBALL_SUBSTATES_DEFENDER_COUNT)
			{
				return true;
			}
			(this->*VillagerFootballStateEntry::DefenderStates[index].Process)(GetFootball());
			if (!(this->*VillagerFootballStateEntry::DefenderStates[index].Precondition)(GetFootball()))
			{
				FootballSubStateDone = true;
				return true;
			}
		}
		else
		{
			TurnsUntilNextStateChange++;
		}
		return true;
	}
	return DecideWhatToDo();
}

void Villager::FootballDefenderSaveProcess(Football* football)
{
	Ball* ball = football->GetBall();
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this));
			float     jitterX = GAME_FLOAT_RAND(489, 10.0f) - 5.0f;
			goalPos.SetMetersX(goalPos.MetersX() + jitterX);
			float jitterZ = GAME_FLOAT_RAND(490, 10.0f) - 5.0f;
			goalPos.SetMetersZ(goalPos.MetersZ() + jitterZ);
			MapCoords kickPos = goalPos;
			ball->KickBallAtDestination(kickPos, GAME_FLOAT_RAND(492, 3.0f) + 8.0f, 1);
			TurnsUntilNextStateChange = 0;
			FootballSubStateDone = true;
			return;
		}
	}
	FootballDefenderGoToBallProcess(football);
}

void Villager::FootballDefenderClearProcess(Football* football)
{
	FootballDefenderSaveProcess(football);
}

void Villager::FootballDefenderDribbleProcess(Football* football)
{
	Ball* ball = football->GetBall();
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			LHPoint myPoint = Pos.GetLHPoint();
			LHPoint goalPoint = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this)).GetLHPoint();
			LHPoint direction = goalPoint - myPoint;
			float   dist = direction.GetNorme();
			direction.Normalize();
			LHPoint   kickPoint = myPoint + direction * (dist / 5.0f);
			MapCoords kickPos(kickPoint);
			football->PerturbTarget(&kickPos, this);
			ball->KickBallAtDestination(kickPos, GAME_FLOAT_RAND(520, 1.0f) + 6.0f, 1);
			TurnsUntilNextStateChange = 0;
			FootballSubStateDone = true;
			return;
		}
	}
	FootballDefenderGoToBallProcess(football);
}

void Villager::FootballDefenderMarkProcess(Football* football)
{
	Object* mark_target = football->MarkTargets[football->IsPlayerOnHomeTeam(this)];
	if (mark_target != NULL)
	{
		StartMoveToObject(mark_target, VILLAGER_STATE_FOOTBALL_DEFENDER);
	}
	FootballSubStateDone = true;
}

void Villager::FootballDefenderGoToBallProcess(Football* football)
{
	Ball* ball = football->GetBall();
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			FootballSubStateDone = true;
			return;
		}
	}
	if ((football->GetBall()->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) && GAME_RAND(549, 3) != 0)
	{
		MapCoords destination = ball->Destination;
		SetupMoveToPos(destination, VILLAGER_STATE_FOOTBALL_DEFENDER);
		action.SetState(LIVING_ACTION_INDEX_TOP, VILLAGER_STATE_FOOTBALL_MOVE_TO_BALL);
		return;
	}
	StartMoveToObject(football->GetBall(), VILLAGER_STATE_FOOTBALL_DEFENDER);
}

void Villager::FootballDefenderGoHomeProcess(Football* football)
{
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	SetupMoveToPos(homePos, VILLAGER_STATE_FOOTBALL_DEFENDER);
	FootballSubStateDone = true;
}

void Villager::FootballDefenderIdleProcess(Football* football)
{
#ifndef VERSION_BW1W100
	LookAtObject(football->GetBall(), LIVING_LOOK_AT_SPEED_NORMAL);
#endif
	football->IsPlayerOnHomeTeam(this);
#ifdef VERSION_BW1W100
	int maxTurns = GAME_RAND(572, 10) + 5;
#else
	int maxTurns = FOOTBALL_IDLE_TURNS;
#endif
	if (TurnsUntilNextStateChange >= maxTurns || (uint32_t)football->GetHowCloseToBallIndex(this) < 2)
	{
		FootballSubStateDone = true;
	}
}

void Villager::FootballDefenderPassProcess(Football* football)
{
	Ball* ball = football->GetBall();
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			int index = football->GetHowCloseToGoalIndex(this) - 1;
			if (index >= 0)
			{
#ifdef VERSION_BW1W100
				Villager* target = football->GetTeam(this).GetAtPosition(index);
#else
				Villager* target =
					football->NearestToEnemyGoal[football->IsPlayerOnHomeTeam(this) == false].GetAtPosition(index);
#endif
				MapCoords targetPos = target->Pos;
				if (target->IsMoving())
				{
					targetPos = *target->GetDestPos();
				}
				if (GUtils::GetDistanceInMetres(ball->Pos, targetPos) > 1.0f)
				{
					ball->KickBallAtDestination(targetPos, GAME_FLOAT_RAND(597, 1.0f) + 6.0f, 1);
					TurnsUntilNextStateChange = 0;
				}
			}
			FootballSubStateDone = true;
			return;
		}
	}
	FootballDefenderGoToBallProcess(football);
}

float Villager::FootballDefenderSavePriority(Football* football)
{
	return GAME_FLOAT_RAND(615, 0.3f) + 0.7f;
}

float Villager::FootballDefenderClearPriority(Football* football)
{
	return GAME_FLOAT_RAND(622, 0.4f) + 0.6f;
}

float Villager::FootballDefenderDribblePriority(Football* football)
{
	MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this));
	float     distance = GUtils::GetDistanceInMetres(Pos, goalPos);
	CLAMP(distance, 0.0f, 40.0f);
	float priority = distance / 40.0f;
	CLAMP(priority, 0.1f, 1.0f);
	return priority;
}

float Villager::FootballDefenderMarkPriority(Football* football)
{
	return GAME_FLOAT_RAND(640, 1.0f);
}

float Villager::FootballDefenderGoToBallPriority(Football* football)
{
	return 0.0;
}

float Villager::FootballDefenderGoHomePriority(Football* football)
{
	return FootballAttackerGoHomePriority(football);
}

float Villager::FootballDefenderIdlePriority(Football* football)
{
#ifdef VERSION_BW1W100
	return GAME_FLOAT_RAND(659, 1.0f);
#else
	return 1.0f - FootballDefenderGoHomePriority(football);
#endif
}

float Villager::FootballDefenderPassPriority(Football* football)
{
	if (football->GetHowCloseToGoalIndex(this) - 1 >= 0)
	{
		return GAME_FLOAT_RAND(670, 0.2f) + 0.8f;
	}
	return 0.0;
}

bool32_t Villager::FootballGoalie()
{
	if (GetFootball() != NULL && GetFootball()->GetBall() != NULL)
	{
		if (TurnsUntilNextStateChange >= 1)
		{
			uint32_t index = action.FootballSubState;
			if (index >= _FOOTBALL_SUBSTATES_GOALIE_COUNT)
			{
				return true;
			}
			(this->*VillagerFootballStateEntry::GoalieStates[index].Process)(GetFootball());
			if (!(this->*VillagerFootballStateEntry::GoalieStates[index].Precondition)(GetFootball()))
			{
				FootballSubStateDone = true;
				return true;
			}
		}
		else
		{
			TurnsUntilNextStateChange++;
		}
		return true;
	}
	return DecideWhatToDo();
}

void Villager::AssignFootballGoalieSubState()
{
	if (FootballSubStateDone)
	{
		int   bestIndex = _FOOTBALL_SUBSTATES_GOALIE_COUNT;
		float best = FOOTBALL_MIN_PRIORITY;
		for (uint32_t i = 0; i < _FOOTBALL_SUBSTATES_GOALIE_COUNT; i++)
		{
			VillagerFootballStateEntry& state = VillagerFootballStateEntry::GoalieStates[i];
			bool32_t                    precondition = (this->*state.Precondition)(GetFootball());
			if (state.SecondPrecondition == NULL || (this->*state.SecondPrecondition)(GetFootball()))
			{
				if (precondition)
				{
					float priority = (this->*state.Priority)(GetFootball());
					if (priority > best)
					{
						best = priority;
						bestIndex = i;
					}
				}
			}
		}
		LivingAction& livingAction = action;
		livingAction.FootballSubState = bestIndex;
		FootballSubStateDone = false;
		FootballSubStateTurns = 0;
	}
}

void Villager::FootballGoalieSaveProcess(Football* football)
{
	Ball* ball = football->GetBall();
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			MapCoords target = football->Pos;
			for (int i = 0; i < 3; i++)
			{
				football->PerturbTarget(&target, this);
			}
			ball->KickBallAtDestination(target, GAME_FLOAT_RAND(757, 1.0f) + 9.0f, 1);
			TurnsUntilNextStateChange = 0;
			FootballSubStateDone = true;
			return;
		}
	}
	FootballGoalieGoToBallProcess(football);
}

void Villager::FootballGoalieClearProcess(Football* football)
{
	FootballGoalieSaveProcess(football);
}

void Villager::FootballGoalieLookProcess(Football* football)
{
	LookAtObject(football->GetBall(), LIVING_LOOK_AT_SPEED_NORMAL);
	if (++FootballSubStateTurns > FOOTBALL_SUB_STATE_TURNS)
	{
		FootballSubStateDone = true;
	}
	Ball* ball = football->GetBall();
	if (GUtils::GetDistanceInMetres(ball->Pos, Pos) < 6.0f)
	{
		FootballSubStateDone = true;
	}
}

void Villager::FootballGoalieGoToBallProcess(Football* football)
{
	Ball* ball = football->GetBall();
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			FootballSubStateDone = true;
			return;
		}
	}
	if ((football->GetBall()->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) && GAME_RAND(796, 10) >= 8u)
	{
		MapCoords destination = ball->Destination;
		SetupMoveToPos(destination, VILLAGER_STATE_FOOTBALL_GOALIE);
		action.SetState(LIVING_ACTION_INDEX_TOP, VILLAGER_STATE_FOOTBALL_MOVE_TO_BALL);
		return;
	}
	StartMoveToObject(ball, VILLAGER_STATE_FOOTBALL_GOALIE);
}

void Villager::FootballGoalieGoHomeProcess(Football* football)
{
	MapCoords goalPos = football->GetGoalPosition(football->IsPlayerOnHomeTeam(this) == false);
	SetupMoveToPos(goalPos, VILLAGER_STATE_FOOTBALL_GOALIE);
	FootballSubStateDone = true;
}

void Villager::FootballGoalieIdleProcess(Football* football)
{
#ifdef VERSION_BW1W100
	football->IsPlayerOnHomeTeam(this);
	int maxTurns = GAME_RAND(819, 10) + 5;
	if (TurnsUntilNextStateChange >= maxTurns || (uint32_t)football->GetHowCloseToBallIndex(this) < 2)
	{
		FootballSubStateDone = true;
	}
#else
	FootballGoalieLookProcess(football);
#endif
}

void Villager::FootballGoaliePassProcess(Football* football)
{
#ifndef VERSION_BW1W100
	MapCoords goalieHome = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	if (GUtils::GetDistanceInMetres(Pos, goalieHome) > 10.0f)
	{
		FootballSubStateDone = true;
		return;
	}
#endif
	Ball* ball = football->GetBall();
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			int index = football->GetHowCloseToGoalIndex(this) - 1;
			if (index >= 0)
			{
#ifdef VERSION_BW1W100
				Villager* target = football->GetTeam(this).GetAtPosition(index);
#else
				Villager* target =
					football->NearestToEnemyGoal[football->IsPlayerOnHomeTeam(this) == false].GetAtPosition(index);
#endif
				MapCoords targetPos = target->Pos;
				if (target->IsMoving())
				{
					targetPos = *target->GetDestPos();
				}
				if (GUtils::GetDistanceInMetres(ball->Pos, targetPos) > 1.0f)
				{
					ball->KickBallAtDestination(targetPos, GAME_FLOAT_RAND(846, 1.0f) + 6.0f, 1);
					TurnsUntilNextStateChange = 0;
				}
			}
			FootballSubStateDone = true;
			return;
		}
	}
	FootballGoalieGoToBallProcess(football);
}

float Villager::FootballGoalieSavePriority(Football* football)
{
	return GAME_FLOAT_RAND(864, 1.0f);
}

float Villager::FootballGoalieClearPriority(Football* football)
{
	return GAME_FLOAT_RAND(870, 1.0f);
}

float Villager::FootballGoalieLookPriority(Football* football)
{
	return GAME_FLOAT_RAND(876, 1.0f);
}

float Villager::FootballGoalieGoToBallPriority(Football* football)
{
	return 0.0;
}

float Villager::FootballGoalieGoHomePriority(Football* football)
{
	return FootballAttackerGoHomePriority(football);
}

float Villager::FootballGoalieIdlePriority(Football* football)
{
#ifdef VERSION_BW1W100
	return GAME_FLOAT_RAND(895, 1.0f);
#else
	return 1.0f - FootballGoalieGoHomePriority(football);
#endif
}

float Villager::FootballGoaliePassPriority(Football* football)
{
	return FootballDefenderPassPriority(football);
}

bool32_t Villager::FootballerIsTouchingBallPrecondition(Football* football)
{
	return IsTouching(football->GetBall(), FOOTBALL_TOUCH_DISTANCE);
}

bool32_t Villager::FootballerIsNotTouchingBallPrecondition(Football* football)
{
	return !IsTouching(football->GetBall(), FOOTBALL_TOUCH_DISTANCE);
}

bool32_t Villager::FootballerIsNearestBallPrecondition(Football* football)
{
	football->IsPlayerOnHomeTeam(this);
	return football->GetHowCloseToBallIndex(this) == 0;
}

bool32_t Villager::FootballerIsNotNearestBallPrecondition(Football* football)
{
	football->IsPlayerOnHomeTeam(this);
	return 0 < (uint32_t)football->GetHowCloseToBallIndex(this);
}

bool32_t Villager::FootballerIsAtHomePrecondition(Football* football)
{
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	return GUtils::GetDistanceInMetres(Pos, homePos) < 2.0f;
}

bool32_t Villager::FootballerIsNotAtHomePrecondition(Football* football)
{
	MapCoords homePos = football->GetHomePos(this, football->IsPlayerOnHomeTeam(this) == false);
	return GUtils::GetDistanceInMetres(Pos, homePos) > 2.0f;
}

bool32_t Villager::FootballerIsQuiteNearBallPrecondition(Football* football)
{
	return GUtils::GetDistanceInMetres(Pos, football->GetBall()->Pos) <= 5.0f;
}

bool32_t Villager::FootballerIsNotQuiteNearBallPrecondition(Football* football)
{
	return GUtils::GetDistanceInMetres(Pos, football->GetBall()->Pos) > 5.0f;
}

bool32_t Villager::StartMoveToPickUpBallForDeadBall()
{
	bool32_t ballInPlay = GetFootball() != NULL && GetFootball()->GetBall() != NULL;
	if (!ballInPlay)
	{
		return false;
	}
	Ball* ball = GetFootball()->GetBall();
	StartMoveToObject(ball, VILLAGER_STATE_ARRIVED_AT_PICK_UP_BALL_FOR_DEAD_BALL);
	return true;
}

bool32_t Villager::ArrivedAtPickUpBallForDeadBall()
{
	Football* football = GetFootball();
	LookAtObject(football, LIVING_LOOK_AT_SPEED_FAST);
	SetTopState(VILLAGER_STATE_ARRIVED_AT_PUT_DOWN_BALL_FOR_DEAD_BALL_START);
	return true;
}

bool32_t Villager::ArrivedAtPutDownBallForDeadBallStart()
{
	PlayAnimThenSetState(VILLAGER_STATE_ARRIVED_AT_PUT_DOWN_BALL_FOR_DEAD_BALL_END, 1);
	return true;
}

bool32_t Villager::ArrivedAtPutDownBallForDeadBallEnd()
{
	Football* football = GetFootball();
	Ball*     ball = football->GetBall();
#ifdef VERSION_BW1W100
	GUtils::GetAngleFromXZ(Pos, football->Pos);
	ball->KickBallAtDestination(football->Pos, 8.0f, 0);
#else
	if (IsTouching(ball, FOOTBALL_TOUCH_DISTANCE))
	{
		float ballAltitude = ball->Pos.Altitude();
		if (GetHeight() > ballAltitude)
		{
			ball->KickBallAtDestination(football->Pos, 10.0f, 0);
		}
	}
#endif
	StartMoveToObject(ball, VILLAGER_STATE_ARRIVED_AT_PICK_UP_BALL_FOR_DEAD_BALL);
	football->SetPlayState(Football::FOOTBALL_STATES_1);
	return true;
}

bool32_t Villager::FootballMoveToBall()
{
	if (GetFootball() != NULL && GetFootball()->GetBall() != NULL && GetFootball()->GetBall()->IsAvailable() == true)
	{
		Ball* ball = GetFootball()->GetBall();
		if (GUtils::GetDistanceInMetres(&ball->Destination, GetDestPos()) > 1.0f)
		{
			goal = ball->Destination;
#ifndef VERSION_BW1W100
			InitStepsXZ();
#endif
		}
		int result = MoveTo();
		if (result == MOVE_TO_STATES_REACHED_DESTINATION)
		{
			PopFromAgenda();
		}
		return result;
	}
	return DecideWhatToDo();
}
