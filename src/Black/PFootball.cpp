#include "MapCoordsMeters.h" /* For MetresPerMapCell */
#include "PFootball.h"
#include "FootballPositionInfo.h"
#include "FootballInfo.h"
#include "GameTimeConstants.h"

#include <limits.h> /* For ULONG_MAX */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHFileLength, LHLoadData */
#include <Lionhead/LHLib/ver5.0/LHWin.h>     /* For operator new(size_t, const char*, uint32_t) */

#include "Game3DObject.h"
#include "Landscape.h"
#include "Rand.h"
#include "Town.h"
#include "Utils.h"
#include "Villager.h"

GPFootballInfo GPFootballInfo::Infos[FOOTBALL_INFO_LAST];

GPFootballPositionInfo GPFootballPositionInfo::Infos[PFOOTBALL_POSITION_INFO_LAST];

LH3DMesh* PFootball::Mesh = NULL;

#ifndef VERSION_BW1W100
PPlannedFootball::PPlannedFootball(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle,
                                   float scale, float percent_built)
	: PlannedMultiMapFixed(coords, info, y_angle, scale)
{
	this->town.Set(town);
	if (town != NULL)
	{
		town->AddPlanned(this);
	}
}

void PPlannedFootball::ToBeDeleted(bool32_t delete_now)
{
	if (town.Get() != NULL)
	{
		town->RemovePlanned(this);
	}
	PlannedMultiMapFixed::ToBeDeleted(delete_now);
}

const GPFootballInfo* PPlannedFootball::GetInfo()
{
	return (const GPFootballInfo*)info.Get();
}

MultiMapFixed* PPlannedFootball::CreatePlanned(float percent_built)
{
	const float creationAngle = GetAngle();
	PFootball*  football = PFootball::Create(Pos, GetInfo(), town.Get(), creationAngle, GetScale(), percent_built);
	if (football != NULL)
	{
		PostCreatePlanned(*football);
		ToBeDeleted(false);
		return football;
	}
	return NULL;
}

PFootball::PFootball(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle, float scale,
                     float percent_built)
	: MultiMapFixed(coords, info, y_angle, scale, percent_built, true)
{
	this->town = town;
	if (town != NULL)
	{
		this->town->AddStructureToTown(this);
		State = PFOOTBALL_STATE_WAITING_FOR_PLAYERS;
	}
	if (Mesh == NULL)
	{
		uint32_t length;
		LHFileLength(PFOOTBALL_MESH_PATH, &length);
		void* data = LH3DMem::Alloc(length);
		LHLoadData(PFOOTBALL_MESH_PATH, data, length, NULL);
		Mesh = LH3DMesh::Create(data, false);
		LH3DMem::Free(data);
	}
}

PFootball::~PFootball()
{
	if (town.Get() != NULL)
	{
		town->RemoveStructureFromTown(this);
		State = PFOOTBALL_STATE_NONE;
	}
}

PFootball* PFootball::Create(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle,
                             float scale, float percent_built)
{
	PFootball* football = NEW(111) PFootball(coords, info, town, y_angle, scale, percent_built);
	if (football != NULL)
	{
		football->SetScale(1.0f);
		football->CallVirtualFunctionsForCreation(coords);
	}
	return football;
}

PlannedMultiMapFixed* PFootball::ConvertToPlanned()
{
	PPlannedFootball* planned = NEW(126) PPlannedFootball(Pos, GetInfo(), town.Get(), GetYAngle(), GetScale(), -1.0f);
	if (planned != NULL)
	{
		ToBeDeleted(false);
	}
	return planned;
}

PFOOTBALL_POSITION_INFO PFootball::AddPlayer(Villager* villager)
{
	for (int i = 0; i < ARRAY_SIZE(Players); i++)
	{
		if (Players[i].Get() == villager)
		{
			return (PFOOTBALL_POSITION_INFO)i;
		}
		if (Players[i].Get() == NULL)
		{
			Players[i] = villager;
			return (PFOOTBALL_POSITION_INFO)i;
		}
	}
	State = PFOOTBALL_STATE_FULL;
	return PFOOTBALL_POSITION_INFO_NONE_FREE;
}

PFOOTBALL_POSITION_INFO PFootball::GetPlayerPosition(Villager* villager)
{
	for (int i = 0; i < ARRAY_SIZE(Players); i++)
	{
		if (Players[i].Get() == villager)
		{
			return (PFOOTBALL_POSITION_INFO)i;
		}
	}
	return PFOOTBALL_POSITION_INFO_NONE_FREE;
}

MapCoords PFootball::GetPlayerStartPos(Villager* villager)
{
	for (int i = 0; i < ARRAY_SIZE(Players); i++)
	{
		if (Players[i].Get() == villager)
		{
			return Pos +
			       MapCoords(GPFootballPositionInfo::Infos[i].XOffset, GPFootballPositionInfo::Infos[i].ZOffset, 0.0f);
		}
	}
	return MapCoords((uint16_t)0, (uint16_t)0);
}

MapCoords PFootball::GetRandomEdgePos()
{
	float angle = GAME_FLOAT_RAND(209, TWO_PI);
	return GetNearestEdge(angle, 0.0f);
}

bool32_t PFootball::IsReadyForKickOff()
{
	return State == PFOOTBALL_STATE_FULL && BallState == PFOOTBALL_BALL_STATE_READY;
}

bool32_t PFootball::GetDistanceAndAngleToGoal(Villager* villager, uint32_t* distance, uint32_t* angle)
{
	uint32_t side = GPFootballPositionInfo::Infos[GetPlayerPosition(villager)].Side;
	for (int i = 0; i < ARRAY_SIZE(Players); i++)
	{
		if (Players[i].Get() != villager)
		{
			PFOOTBALL_POSITION_INFO position = GetPlayerPosition(Players[i].Get());
			if ((position == PFOOTBALL_POSITION_INFO_GOAL_1 || position == PFOOTBALL_POSITION_INFO_GOAL_2) &&
			    side != GPFootballPositionInfo::Infos[position].Side)
			{
				MapCoords goal((uint16_t)GPFootballPositionInfo::Infos[position].XOffset,
				               (uint16_t)GPFootballPositionInfo::Infos[position].ZOffset);
				goal += Pos;
				*distance = GUtils::FastDistance(villager->Pos, goal);
				*angle = GUtils::GetAngleFromXZ(villager->Pos, goal) & GAME_ANGLE_MASK;
				return true;
			}
		}
	}
	return false;
}

Villager* PFootball::GetNearestOpponent(Villager* villager, uint32_t* distance)
{
	Villager* nearest;
	uint32_t  nearestDistance = ULONG_MAX;
	for (int i = 0; i < ARRAY_SIZE(Players); i++)
	{
		Villager* player = Players[i].Get();
		if (villager != player && GPFootballPositionInfo::Infos[GetPlayerPosition(villager)].Side !=
		                              GPFootballPositionInfo::Infos[GetPlayerPosition(player)].Side)
		{
			uint32_t playerDistance = GUtils::FastDistance(villager->Pos, Players[i]->Pos);
			if (playerDistance < nearestDistance)
			{
				nearestDistance = playerDistance;
				nearest = player;
			}
		}
	}
	*distance = nearestDistance;
	return nearest;
}

Villager* PFootball::GetNearestTeamMate(Villager* villager, uint32_t* distance)
{
	Villager* nearest;
	uint32_t  nearestDistance = ULONG_MAX;
	for (int i = 0; i < ARRAY_SIZE(Players); i++)
	{
		Villager* player = Players[i].Get();
		if (villager != player && GPFootballPositionInfo::Infos[GetPlayerPosition(villager)].Side ==
		                              GPFootballPositionInfo::Infos[GetPlayerPosition(player)].Side)
		{
			uint32_t playerDistance = GUtils::FastDistance(villager->Pos, Players[i]->Pos);
			if (playerDistance < nearestDistance)
			{
				nearestDistance = playerDistance;
				nearest = player;
			}
		}
	}
	*distance = nearestDistance;
	return nearest;
}

Villager* PFootball::GetFurthestOpponent(Villager* villager, uint32_t* distance)
{
	Villager* furthest;
	uint32_t  furthestDistance = 0;
	for (int i = 0; i < ARRAY_SIZE(Players); i++)
	{
		Villager* player = Players[i].Get();
		if (villager != player && GPFootballPositionInfo::Infos[GetPlayerPosition(villager)].Side !=
		                              GPFootballPositionInfo::Infos[GetPlayerPosition(player)].Side)
		{
			uint32_t playerDistance = GUtils::FastDistance(villager->Pos, Players[i]->Pos);
			if (playerDistance > furthestDistance)
			{
				furthestDistance = playerDistance;
				furthest = player;
			}
		}
	}
	*distance = furthestDistance;
	return furthest;
}

Villager* PFootball::GetFurthestTeamMate(Villager* villager, uint32_t* distance)
{
	Villager* furthest;
	uint32_t  furthestDistance = 0;
	for (int i = 0; i < ARRAY_SIZE(Players); i++)
	{
		Villager* player = Players[i].Get();
		if (villager != player && GPFootballPositionInfo::Infos[GetPlayerPosition(villager)].Side ==
		                              GPFootballPositionInfo::Infos[GetPlayerPosition(player)].Side)
		{
			uint32_t playerDistance = GUtils::FastDistance(villager->Pos, Players[i]->Pos);
			if (playerDistance > furthestDistance)
			{
				furthestDistance = playerDistance;
				furthest = player;
			}
		}
	}
	*distance = furthestDistance;
	return furthest;
}

void PFootball::Draw()
{
	MultiMapFixed::Draw();
}

void PFootball::SetBall(PBall* ball)
{
	Ball = ball;
	BallState = PFOOTBALL_BALL_STATE_NOT_READY;
}

void PFootball::RemoveBall()
{
	Ball = NULL;
	BallState = PFOOTBALL_BALL_STATE_NONE;
}

void PFootball::SetBallReady()
{
	BallState = PFOOTBALL_BALL_STATE_READY;
}

void PFootball::SetBallNotReady()
{
	BallState = PFOOTBALL_BALL_STATE_NOT_READY;
}

void PFootball::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Create3DObject();
	InitialiseIsFixedForMapList();
	Game3dObject->SetMesh(Mesh, NULL, NULL);
	float       scale = GetScale();
	float       yAngle = GetYAngle();
	LH3DObject* object = Game3dObject;
	{
		LHPoint point;
		GLandscape::ConvertAbsoluteMapCoordToLandscapePoint(coords, point);
		point.y += LH3DIsland::GetAltitudeAndSetColorSpecular(coords, (unsigned long*)&object->color,
		                                                      (unsigned long*)&object->specular);
		object->LH3DObject::SetPosition(point, yAngle, scale);
	}
	Game3dObject->SetShadowOnTexture(true);
	AllocateMultiChild();
	if (!IsInMagicHand() && !IsUnavailableOrFlying())
	{
		InsertMapObject();
	}
}

void PFootball::Reset()
{
	State = PFOOTBALL_STATE_WAITING_FOR_PLAYERS;
	BallState = PFOOTBALL_BALL_STATE_NONE;
	for (int i = 0; i < ARRAY_SIZE(Players); i++)
	{
		Players[i] = NULL;
	}
}

bool32_t PFootball::AddPlaytimeVillager(Villager* villager)
{
	return villager->CheckPlaytimeAvailableToPlayPFootball();
}
#endif
