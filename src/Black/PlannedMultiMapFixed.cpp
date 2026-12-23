#include "PlannedMultiMapFixed.h"

#include <Lionhead/LH3DLib/development/RPHolder.h>

#include "FootpathLink.h"
#include "Game.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "GameTimeConstants.h"
#include "MultiMapFixed.h"
#include "MultiMapFixedInfo.h"
#include "StandardBuildingSite.h"
#include "Town.h"

PlannedMultiMapFixed::PlannedMultiMapFixed(const MapCoords& coords, const GMultiMapFixedInfo* info, float y_angle,
                                           float scale)
	: GameThingWithPos(coords)
{
	Pos = coords;
	YAngle = y_angle;
	this->scale = scale;
	CreationTurn = GGame::g_game->data.GameTurn;
	this->info = info;
	WasConstructed = false;
	field_0x34 = 0;
}

PlannedMultiMapFixed::PlannedMultiMapFixed(MultiMapFixed* fixed) : GameThingWithPos(fixed->Pos)
{
	Pos = fixed->Pos;
	YAngle = fixed->GetYAngle();
	scale = fixed->GetScale();
	info = fixed->GetInfo();
	CreationTurn = GGame::g_game->data.GameTurn;
	if (fixed->Constructed)
	{
		WasConstructed = true;
	}
	else
	{
		WasConstructed = false;
	}
}

uint32_t PlannedMultiMapFixed::GetGameTurnsSinceCreation()
{
	return GGame::g_game->data.GameTurn - CreationTurn;
}

float PlannedMultiMapFixed::GetInfluence()
{
	return info->influence * GetScale();
}

float PlannedMultiMapFixed::GetDesireToBeRepaired()
{
	if (WasConstructed)
	{
		return info->DesireToBeRepaired;
	}
	return 0.0f;
}

void PlannedMultiMapFixed::Draw() {}

const char* PlannedMultiMapFixed::GetText()
{
	return info->DebugString;
}

BuildingSite* PlannedMultiMapFixed::CreateBuildingSite()
{
	return NEW(78) StandardBuildingSite(this);
}

bool32_t PlannedMultiMapFixed::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(YAngle);
		file.WriteIt(scale);
		file.WriteIt(WasConstructed);
		file.WriteIt(field_0x34);
		file.WriteIt(CreationTurn);
		file.WritePtr(FootpathLink.Get());
		file.WriteInfo(info.Get());
		return true;
	}
	return false;
}

bool32_t PlannedMultiMapFixed::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(YAngle);
		file.ReadIt(scale);
		file.ReadIt(WasConstructed);
		file.ReadIt(field_0x34);
		file.ReadIt(CreationTurn);
		file.ReadPtr((GameThing**)&FootpathLink);
		file.ReadInfo((const GBaseInfo**)&info);
		return true;
	}
	return false;
}

void PlannedMultiMapFixed::PostCreatePlanned(MultiMapFixed& fixed)
{
	delete fixed.FootpathLink;
	fixed.FootpathLink = FootpathLink.Get();
	FootpathLink = NULL;
	Town* town = GetTown();
	if (town != NULL)
	{
		town->CheckWhenNewBuildingCreated(fixed);
	}
}
