#include "GameArea.h"

#include <stdio.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DColor.h>

#include "Game.h"
#include "Setup.h"
#include "Utils.h"

static MapCoords PendingPos;
static bool32_t  PendingPosSet = false;

GameArea::GameArea(const MapCoords& coords, float radius)
{
	Pos = coords;
	Radius = radius;
	GGame::g_game->map.Areas.AddToFirst(this);
}

GameArea::~GameArea()
{
	GGame::g_game->map.Areas.Remove(this);
}

#ifndef VERSION_BW1W100
void GameArea::Draw()
{
	LH3DColor color(0xcd, 0, 0xcd);
	GUtils::Circle::DrawCircleOnMap(Pos, Radius, color, 0.5f, true);
}
#endif

bool32_t GameArea::SaveObject(LHOSFile& file, const MapCoords& origin)
{
	char      command[200];
	char      position[100];
	MapCoords coords = &origin != NULL ? Pos - origin : Pos;
	sprintf(command, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_AREA), coords.ConvertToText(position),
	        Radius);
	GSetup::WriteToFile(this, file, command, strlen(command));
	return true;
}

#ifndef VERSION_BW1W100
float GameArea::GetDistanceFromEdge(const MapCoords& pos)
{
	float     angle = GUtils::Get3DAngleFromXZ(pos, Pos);
	MapCoords edge = Pos + GUtils::GetPosFromAngle(angle, Radius);
	return GUtils::GetDistanceInMetres(edge, pos);
}

void GameArea::DrawAll()
{
	GameArea* area = NULL;
	while ((area = GGame::g_game->map.Areas.GetNext(area)) != NULL)
	{
		area->Draw();
	}
}
#endif

void GameArea::SaveAll(LHOSFile& file, const MapCoords& coords)
{
	GameArea* area = NULL;
	while ((area = GGame::g_game->map.Areas.GetNext(area)) != NULL)
	{
		area->SaveObject(file, coords);
	}
}

#ifndef VERSION_BW1W100
void GameArea::DeleteNearest(const MapCoords& pos)
{
	GameArea* area = NULL;
	GameArea* nearest = NULL;
	float     nearestDistance = GAME_AREA_MAX_DELETE_DISTANCE;
	while ((area = GGame::g_game->map.Areas.GetNext(area)) != NULL)
	{
		float distance = area->GetDistanceFromEdge(pos);
		if (distance < nearestDistance)
		{
			nearestDistance = distance;
			nearest = area;
		}
	}
	if (PendingPosSet && GUtils::GetDistanceInMetres(PendingPos, pos) < nearestDistance)
	{
		PendingPosSet = false;
		return;
	}
	delete nearest;
}

void GameArea::Select() {}

MapCoords* GameArea::GetPos()
{
	return &Pos;
}

float GameArea::GetRadius()
{
	return Radius;
}
#endif
