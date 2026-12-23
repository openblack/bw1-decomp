#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "RandomBuildingPlacementDefence.h"

#include <math.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DPolygonIsland.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include "Landscape.h"
#include "MapCoordsMeters.h"
#include "Rand.h"
#include "Town.h"

LHLinkedList<RandomBuildingPlacementDefence*> RandomBuildingPlacementDefence::Defences;

#ifndef VERSION_BW1W100
void RandomBuildingPlacementDefence::ProcessAll()
{
	for (RandomBuildingPlacementDefence* defence = Defences.FindNext(NULL); defence != NULL;
	     defence = Defences.FindNext(defence))
	{
		defence->Process();
	}
}

void RandomBuildingPlacementDefence::Create(Town* town, float radius)
{
	RandomBuildingPlacementDefence* defence = NEW(24) RandomBuildingPlacementDefence;
	defence->TownAltitude = LH3DIsland::GetHeightAsFloat(town->Pos.MapX(), town->Pos.MapZ());
	MapCoords pos;
	defence->Radius = radius;
	defence->DefendedTown = town;
	Defences.AddToLast(defence);
	if (defence->TownAltitude < 24.0f)
	{
		defence->State = RANDOM_BUILDING_PLACEMENT_DEFENCE_STATE_LOW_GROUND;
	}
	else
	{
		defence->State = RANDOM_BUILDING_PLACEMENT_DEFENCE_STATE_HIGH_GROUND;
	}
	if (defence->TownAltitude > 90.0f)
	{
		float angle = GAME_FLOAT_RAND(39, TWO_PI);
		for (float distance = 300.0f; distance > 250.0f; distance -= 1.0f)
		{
			for (float turned = 0.0f; turned < TWO_PI; turned += PI_F / 20.0f, angle += PI_F / 20.0f)
			{
				pos = town->Pos;
				pos.SetMetersX(cos(angle) * distance + pos.MetersX());
				pos.SetMetersZ(sin(angle) * distance + pos.MetersZ());
				LHPoint point;
				GLandscape::ConvertMapCoordToLandscapePoint(pos, point);
				if (LH3DIsland::GetAltitude(point) < 30.0f)
				{
					float edge = radius * 0.6f;
					defence->LowGroundPos = pos;
					pos = town->Pos;
					pos.SetMetersX(cos(angle) * edge + pos.MetersX());
					pos.SetMetersZ(sin(angle) * edge + pos.MetersZ());
					defence->TownEdgePos = pos;
					defence->CheckPositions();
					return;
				}
			}
		}
	}
}

void RandomBuildingPlacementDefence::Process()
{
	switch (State)
	{
	case RANDOM_BUILDING_PLACEMENT_DEFENCE_STATE_HIGH_GROUND:
		FindLevelCirclePoints(true);
	case RANDOM_BUILDING_PLACEMENT_DEFENCE_STATE_LOW_GROUND:
		FindLevelCirclePoints(false);
	case RANDOM_BUILDING_PLACEMENT_DEFENCE_STATE_CHECK_POSITIONS:
		CheckPositions();
	}
}

void RandomBuildingPlacementDefence::FindLevelCirclePoints(bool32_t)
{
	LHLinkedList<LHPoint*> points;
	MapCoords              coords;
	int                    counter = 0;
	float                  altitude = LH3DIsland::GetAltitude(DefendedTown->Pos);
	int                    index = (int)(Radius + 0.5f);
	int                    limit = (int)LH3DPolygonIsland::me->CirclePoints[index].count / 4;
	int                    quarter = limit;
	limit -= quarter / 5;
	for (LHLinkedNode<LH3DPolygonIsland::SPoint*>* node = LH3DPolygonIsland::me->CirclePoints[index].GetStart();
	     node != NULL; node = node->next.Get())
	{
		if (++counter < limit)
		{
			LH3DPolygonIsland::SPoint* circle_point = node->payload;
			coords.SetMapX(circle_point->Y);
			coords.SetMapZ(circle_point->X);
			LHPoint point;
			GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
			if (fabs(LH3DIsland::GetAltitude(point) - altitude) < 10.0)
			{
				points.AddToLast(NEW(109) LHPoint(point));
			}
		}
		else if (counter == quarter)
		{
			counter = 0;
		}
	}
	points.DeleteAll();
}

void RandomBuildingPlacementDefence::CheckPositions()
{
	LH3DIsland::GetAltitude(LowGroundPos);
	LH3DIsland::GetAltitude(TownEdgePos);
}
#endif
