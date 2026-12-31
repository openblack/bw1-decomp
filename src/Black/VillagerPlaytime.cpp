#include "CellSize.h" /* For CellSize */

#include "GameTimeConstants.h"
#include "Villager.h"

#include "Football.h"
#include "Town.h"

// BW1W120 007630e0 BW1M119 01593980
bool Villager::IsPlaytime()
{
	return GetTown() != NULL;
}

// BW1W120 007630f0 BW1M119 01593930
bool32_t Villager::CheckPlaytimeAvailableToPlayPFootball()
{
	return 1;
}

// BW1W120 00763100 BW1M119 015938e0
bool32_t Villager::CheckPlaytimeSettingUpPlayPFootball()
{
	return 1;
}

// BW1W120 00763110 BW1M119 01593890
bool32_t Villager::MoveToFootballPitchConstruction()
{
	return 1;
}

// BW1W120 00763120 BW1M119 01593830
bool32_t Villager::FootballWalkToPosition()
{
	MoveTo();
	return 1;
}

// BW1W120 00763130 BW1M119 010a1e70
bool32_t Villager::CheckSatisfyPlaytimeDesire()
{
#if defined(VERSION_BW1W100)
	if (GetTown() != NULL && GetTown()->FootballPitch != NULL)
		return ((MultiMapFixed*)GetTown()->FootballPitch)->AddPlaytimeVillager(this);
#endif
	return 0;
}

// BW1W120 00763140 BW1M119 01593750
bool32_t Villager::WaitForKickOff()
{
	if (GetFootball()->PlayState == Football::FOOTBALL_STATES_IN_PLAY)
		SetTopState(VILLAGER_STATE_FOOTBALL_ATTACKER);
	return 1;
}

// BW1W120 00763170 BW1M119 015936b0
bool32_t Villager::FootballMatchPaused()
{
	if (GetFootball() != NULL && GetFootball()->GetBall() != NULL)
		LookAtObject((GameThingWithPos*)GetFootball()->GetBall(), LIVING_LOOK_AT_SPEED_NORMAL);
	return 1;
}

// BW1W120 007631b0 BW1M119 015935f0
bool32_t Villager::FootballMexicanWave()
{
	if (GetTown() == NULL)
		return DecideWhatToDo();
	Football* football = GetFootball();
	LookAtObject(football, LIVING_LOOK_AT_SPEED_FAST);
	PlayAnimThenSetState(VILLAGER_STATE_FOOTBALL_WATCH_MATCH, 1);
	return 1;
}

// BW1W120 007631f0 BW1M119 015934b0
bool32_t Villager::FootballWatchMatch()
{
	if (GetTown() == NULL)
		return DecideWhatToDo();
	Football*         football = GetFootball();
	GameThingWithPos* ball = (GameThingWithPos*)football->GetBall();
	if (ball == NULL)
		return DecideWhatToDo();
	Football::FOOTBALL_STATES playState = football->PlayState;
	if (playState == Football::FOOTBALL_STATES_WAITING_FOR_PLAYERS)
		return LookAtObject(football, LIVING_LOOK_AT_SPEED_NORMAL);
	if (playState == Football::FOOTBALL_STATES_IN_PLAY)
		return LookAtObject(ball, LIVING_LOOK_AT_SPEED_NORMAL);
	if (playState == Football::FOOTBALL_STATES_ENDED)
	{
		Flags &= ~0x80;
		if (DecideWhatToDo() != 1)
			GoHome();
	}
	return 1;
}

// BW1W120 00763280 BW1M119 015933b0
bool32_t Villager::ExitFootball(unsigned char exit_state)
{
	circle_hug_info.Reset(this);
	if (IsStateExitFunctionSameAs((VILLAGER_STATES)exit_state) || exit_state == VILLAGER_STATE_MOVE_TO_POS ||
	    exit_state == VILLAGER_STATE_MOVE_TO_OBJECT)
		return 1;
#if defined(VERSION_BW1W100)
	if (exit_state == VILLAGER_STATE_IN_HAND)
		return 1;
#endif
	Football* football = GetFootball();
	if (football->BallChaser == this)
		football->BallChaser = NULL;
	if (football->RemoveVillagerFromTeam(this) != 1)
		football->RemoveVillagerFromMexicanWave(this);
	Flags &= ~0x80;
	return 1;
}
