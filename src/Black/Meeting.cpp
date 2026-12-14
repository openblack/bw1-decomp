#ifndef VERSION_BW1W100

#include "GameTimeConstants.h"
#include "Meeting.h"
#include "Dance.h"
#include "DanceInfo.h"
#include "Game.h"
#include "Town.h"

inline Town* Meeting::GetTown()
{
	return HomeTown.Get();
}

inline void Meeting::RemoveDance()
{
	CurrentDance = NULL;
}

inline void Meeting::SetToZero()
{
	Duration = 0;
	StartTurn = 0;
	State = MEETING_STATE_ACTIVE;
	HomeTown = NULL;
}

Meeting::Meeting(bool32_t create_dance, uint8_t dance_type, const MapCoords& pos, Town* town, uint32_t duration)
{
	SetToZero();
	Pos = pos;
	State = MEETING_STATE_ACTIVE;
	StartTurn = GGame::g_game->GetGameTurn();
	Duration = duration;
	HomeTown = town;
	if (create_dance)
	{
		CurrentDance = NEW(20) Dance(Pos, &GDanceInfo::Infos[dance_type], this, 0, false, NULL);
	}
	HomeTown->MeetingList.AddToFirst(this);
}

void Meeting::ToBeDeleted(bool32_t delete_now)
{
	CurrentDance->ToBeDeleted(false);
	GetTown()->MeetingList.Remove(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

uint32_t Meeting::Process()
{
	uint32_t elapsed = GGame::g_game->GetGameTurn() - StartTurn;
	switch (State)
	{
	case MEETING_STATE_ACTIVE:
		if (elapsed > Duration)
			State = MEETING_STATE_FINISHED;
		break;
	case MEETING_STATE_FINISHED:
		ToBeDeleted(false);
		return PROCESS_RESULT_DELETED;
	}
	return PROCESS_RESULT_CONTINUE;
}

GPlayer* Meeting::GetPlayer()
{
	return HomeTown->GetPlayer();
}

#endif
