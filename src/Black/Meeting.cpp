#include "GameTimeConstants.h"
#include "Meeting.h"
#include "Dance.h"
#include "Town.h"

Town* Meeting::GetTown()
{
	return town;
}

void Meeting::RemoveDance()
{
	dance = NULL;
}

void Meeting::ToBeDeleted(bool32_t delete_now)
{
	dance->ToBeDeleted(false);
	GetTown()->MeetingList.Remove(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

GPlayer* Meeting::GetPlayer()
{
	return town->GetPlayer();
}
