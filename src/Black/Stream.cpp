#include "Stream.h"
#include "StreamPoint.h"
#include "Waterfall.h"

#include <stdio.h>  /* For sprintf */
#include <stdlib.h> /* For malloc */
#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>        /* For LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DJustFootPrint.h> /* For struct LH3DJustFootPrint */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For LH3DMath */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h>        /* For class LH3DObject */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */

#include "Game.h"       /* For class GGame */
#include "GameOSFile.h" /* For class GameOSFile */
#include "Landscape.h"  /* For class GLandscape */
#include "MapCoords.h"  /* For struct MapCoords */
#include "ObjectInfo.h" /* For class GObjectInfo */
#include "Script.h"     /* For enum SCRIPT_FEATURE_COMMANDS */
#include "Setup.h"      /* For class GSetup */
#include "Utils.h"      /* For class GUtils */

// BW1W120 00da0a0c BW1M119 null
static long StreamSaveIndex;

// BW1W120 007341e0 BW1M119 0115c1c0
void CreateRiver(LHPoint* points, long count);

GStream::GStream(const MapCoords& coords)
{
	GGame::g_game->GameLists.streams.AddToFirst(this);
	NumSegments = 0;
	CallVirtualFunctionsForCreation();
}

GStream::GStream(unsigned long id)
{
	ID = id;
	GGame::g_game->GameLists.streams.AddToFirst(this);
}

void GStream::ToBeDeleted(bool32_t delete_now)
{
	Points.DeleteEach();
	GGame::g_game->GameLists.streams.Remove(this);
	GameThing::ToBeDeleted(delete_now);
}

void GStream::AddPoint(LHPoint point)
{
	GStreamPoint* streamPoint = NEW(45) GStreamPoint(point);
	Points.AddToLast(streamPoint);
}

GStreamPoint::GStreamPoint(LHPoint pos)
{
	Pos = pos;
}

void GStream::RemovePoint(GStreamPoint* point)
{
	Points.Remove(point);
	if (Points.count == 0)
	{
		delete this;
	}
}

void GStream::CallVirtualFunctionsForCreation()
{
	CallVirtualFunctionsForCreation(*(const MapCoords*)NULL);
}

void GStream::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	int count = 0;
	for (GStreamPoint* point = Points.head; point != NULL; point = point->next)
	{
		count++;
	}
	NumSegments = count - 1;
	LHPoint* points = (LHPoint*)malloc(count * sizeof(LHPoint));
	int      index = 0;
	for (GStreamPoint* source = Points.head; source != NULL; source = source->next)
	{
		points[index] = source->Pos;
		index++;
	}
	CreateRiver(points, count);
}

void GStream::ProcessAll()
{
	for (GStream* stream = GGame::g_game->GameLists.streams.head; stream != NULL; stream = stream->next)
	{
		stream->fn_00733D20();
	}
}

void GStream::fn_00733D20() {}

GStream* GStream::FindNearestPosTo(MapCoords& pos, MapCoords& nearest_pos, float max_distance)
{
	GStream* found = NULL;
	LHPoint  posPoint;
	GLandscape::ConvertMapCoordToLandscapePoint(pos, posPoint);
	for (GStream* stream = GGame::g_game->GameLists.streams.head; stream != NULL; stream = stream->next)
	{
		for (GStreamPoint* point = stream->Points.head; point != NULL; point = point->next)
		{
			float distance = GUtils::GetDistance(point->Pos, posPoint);
			if (distance < max_distance)
			{
				GLandscape::ConvertLHPointToMapCoord(point->Pos, nearest_pos);
				max_distance = distance;
				found = stream;
			}
		}
	}
	if (found != NULL)
	{
		return found;
	}
	return NULL;
}

bool GStream::RemoveNearestPoint(const MapCoords& pos, float max_distance)
{
	GStreamPoint* nearest = NULL;
	GStream*      found = NULL;
	LHPoint       posPoint;
	GLandscape::ConvertMapCoordToLandscapePoint(pos, posPoint);
	for (GStream* stream = GGame::g_game->GameLists.streams.head; stream != NULL; stream = stream->next)
	{
		for (GStreamPoint* point = stream->Points.head; point != NULL; point = point->next)
		{
			float distance = GUtils::GetDistance(point->Pos, posPoint);
			if (distance < max_distance)
			{
				max_distance = distance;
				nearest = point;
				found = stream;
			}
		}
	}
	if (nearest != NULL)
	{
		found->RemovePoint(nearest);
		return true;
	}
	return false;
}

bool GStream::IsPointNear(const MapCoords& pos, float max_distance)
{
	GStreamPoint* nearest = NULL;
	LHPoint       posPoint;
	GLandscape::ConvertMapCoordToLandscapePoint(pos, posPoint);
	for (GStream* stream = GGame::g_game->GameLists.streams.head; stream != NULL; stream = stream->next)
	{
		for (GStreamPoint* point = stream->Points.head; point != NULL; point = point->next)
		{
			float distance = GUtils::GetDistance(point->Pos, posPoint);
			if (distance < max_distance)
			{
				max_distance = distance;
				nearest = point;
			}
		}
	}
	if (nearest != NULL)
	{
		return true;
	}
	return false;
}

bool32_t GStream::SaveAll(LHOSFile& file)
{
	StreamSaveIndex = 0;
	for (GStream* stream = GGame::g_game->GameLists.streams.head; stream != NULL; stream = stream->next)
	{
		stream->SaveObject(file, *(const MapCoords*)NULL);
	}
	return true;
}

void GStream::CreateAll()
{
	for (GStream* stream = GGame::g_game->GameLists.streams.head; stream != NULL; stream = stream->next)
	{
		stream->CallVirtualFunctionsForCreation();
	}
}

uint32_t GStream::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char text[100];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_STREAM), StreamSaveIndex);
		GSetup::WriteToFile(this, file, text, strlen(text));
		for (GStreamPoint* point = Points.head; point != NULL; point = point->next)
		{
			MapCoords pointCoords(point->Pos);
			MapCoords offset = &coords != NULL ? pointCoords - coords : pointCoords;
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_STREAM_POINT), StreamSaveIndex,
			        offset.ConvertToText(coordText));
			GSetup::WriteToFile(this, file, text, strlen(text));
		}
		StreamSaveIndex++;
	}
	return saved;
}

GWaterfall::GWaterfall(const MapCoords& coords) : Object(coords, &GObjectInfo::Definitions[OBJECT_TYPE_DUMMY]) {}

GWaterfall::~GWaterfall() {}

void GWaterfall::ToBeDeleted(int delete_now) {}

GWaterfall* GWaterfall::Create(const MapCoords& coords)
{
	return NEW(298) GWaterfall(coords);
}

void GWaterfall::CallVirtualFunctionsForCreation(const MapCoords& coords) {}

bool32_t GWaterfall::SaveAll(LHOSFile& file)
{
	return true;
}

uint32_t GWaterfall::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	return 1;
}

void CreateRiver(LHPoint* points, long count)
{
	static LH3DObject* object = LH3DObject::Create(LH3DObject::STATIC);
	static LH3DMesh*   riverMesh = LH3DMesh::CreateFromHD(STREAM_RIVER_MESH_PATH, false);
	static LH3DMesh*   river2Mesh = LH3DMesh::CreateFromHD(STREAM_RIVER2_MESH_PATH, false);

	for (int i = 0; i < count - 1; i++)
	{
		float   angle = LH3DMath::GetYAngle(&points[i], &points[i + 1]);
		LHPoint delta(&points[i + 1]);
		delta.Sub(LHPoint(&points[i]));
		object->SetMesh(riverMesh, NULL, NULL);
		object->SetPosition(points[i], angle, 1.0f);
		object->matrix.GetVectorX() *= delta.GetNorme() / STREAM_RIVER_MESH_LENGTH;
		LH3DJustFootPrint* footPrint = LH3DJustFootPrint::Create(object);
		if (footPrint != NULL)
		{
			footPrint->UseAlpha = true;
		}
		object->SetMesh(river2Mesh, NULL, NULL);
		LH3DJustFootPrint::Create(object);
	}
}

bool32_t GStream::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteSafeElements(Points);
		file.WriteSafe(ID);
		file.WriteSafe(NumSegments);
		return true;
	}
	return false;
}

bool32_t GStream::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadSafeElements(Points);
		file.ReadSafe(ID);
		file.ReadSafe(NumSegments);
		return true;
	}
	return false;
}

void GStream::ResolveLoad()
{
	CallVirtualFunctionsForCreation(*(const MapCoords*)NULL);
}

bool32_t GWaterfall::Save(GameOSFile& file)
{
	return true;
}

bool32_t GWaterfall::Load(GameOSFile& file)
{
	return true;
}
