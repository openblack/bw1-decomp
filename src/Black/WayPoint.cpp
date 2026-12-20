#include "WayPoint.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "Game.h"
#include "MapCoords.h"
#include "Setup.h"

#if !defined(VERSION_BW1W100)
// BW1W120 00770d00 BW1M119 null
void DeleteAllWayPoints();
#endif

inline uint32_t WayPoint::GetSaveType()
{
	return GAME_THING_TYPE_WAYPOINT;
}

inline char* WayPoint::GetDebugText()
{
	return "WayPoint:";
}

inline const char* WayPoint::GetText()
{
	return "WayPoint";
}

WayPoint::WayPoint(const MapCoords& coords) : GameThingWithPos(coords) {}

WayPoint::WayPoint() {}

WayPoint::~WayPoint() {}

WayPoint* WayPoint::Create(const MapCoords& coords)
{
	WayPoint* wayPoint = NEW(38) WayPoint(coords);
	GGame::g_game->GameLists.waypoints.AddToFirst(wayPoint);
	return wayPoint;
}

void WayPoint::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.waypoints.Remove(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

uint32_t WayPoint::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char text[200];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords pos = Pos;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_DRINK_WAYPOINT),
		        pos.ConvertToText(coordText));
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}

#if !defined(VERSION_BW1W100)
void DeleteAllWayPoints()
{
	GGame::g_game->GameLists.waypoints.ToBeDeletedAvailable();
}
#endif
