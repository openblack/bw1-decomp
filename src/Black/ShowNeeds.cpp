#include "ShowNeeds.h"

#include <math.h> /* For atan2 */

#include "Camera.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "GameThingWithPos.h"
#include "Landscape.h"
#include "ShowNeedsInfo.h"
#include "ShowNeedsVisuals.h"
#include "WorshipSite.h"
#include "WorshipTotem.h"
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>

GShowNeedsInfo GShowNeedsInfo::Infos[SHOW_NEEDS_INFO_LAST];

MESH_LIST GShowNeedsInfo::GetMesh() const
{
	return Mesh;
}

GBaseInfo* GShowNeedsInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = SHOW_NEEDS_INFO_LAST;
	return Infos;
}

ShowNeeds::ShowNeeds(GameThingWithPos* game_thing)
{
	thing.Set(game_thing);
	for (uint32_t i = 0; i < ARRAY_SIZE(visuals); i++)
	{
		visuals[i] = NEW(23) ShowNeedsVisuals(game_thing->Pos, this, &GShowNeedsInfo::GetInfo()[i]);
		if (visuals[i] == NULL)
		{
			return;
		}
	}
}

void ShowNeeds::ToBeDeleted(bool32_t delete_now)
{
	for (uint32_t i = 0; i < ARRAY_SIZE(visuals); i++)
	{
		if (visuals[i] != NULL)
		{
			visuals[i]->ToBeDeleted(delete_now);
		}
	}
	GameThing::ToBeDeleted(delete_now);
}

ShowNeeds* ShowNeeds::Create(GameThingWithPos* game_thing)
{
	ShowNeeds* showNeeds = NEW(49) ShowNeeds(game_thing);
	if (showNeeds != NULL)
	{
		return showNeeds;
	}
	return NULL;
}

uint32_t ShowNeeds::Process()
{
	if (thing.Get() != NULL && thing.Get()->IsAvailable() == true)
	{
		for (uint32_t i = 0; i < ARRAY_SIZE(visuals); i++)
		{
			float need;
			switch (i)
			{
			case SHOW_NEEDS_INFO_HUNGER:
				need = thing.Get()->CalculateDesireForFood();
				break;
			case SHOW_NEEDS_INFO_LIFE:
				need = thing.Get()->CalculateDesireForRest();
				break;
			case SHOW_NEEDS_INFO_HIDING:
				need = thing.Get()->CalculatePeopleHidingIndicator();
				break;
			}
			visuals[i]->Process(need);
		}
		return 1;
	}
	ToBeDeleted(false);
	return 3;
}

void ShowNeeds::Draw()
{
	for (uint32_t i = 0; i < ARRAY_SIZE(visuals); i++)
	{
		visuals[i]->Draw(i);
	}
}

GPlayer* ShowNeeds::GetPlayer()
{
	if (thing.Get() != NULL)
	{
		return thing.Get()->GetPlayer();
	}
	return NULL;
}

#ifndef VERSION_BW1W100
void ShowNeeds::GetThingPos(LHPoint* pos)
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(thing.Get()->Pos, point);
	point.y += thing.Get()->GetHeight();
	pos->x = point.x;
	pos->z = point.z;
	pos->y = point.y;
}
#endif

bool32_t ShowNeeds::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WritePtr(thing.Get());
		file.WritePtrArray((GameThing**)visuals, ARRAY_SIZE(visuals));
		return true;
	}
	return false;
}

bool32_t ShowNeeds::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadPtr((GameThing**)&thing);
		file.ReadPtrArray((GameThing**)visuals);
		return true;
	}
	return false;
}

uint32_t ShowNeeds::GetShowNeedsPos(uint32_t need, MapCoords* pos)
{
	((WorshipTotem*)thing.Get())->Site->GetShowNeedsPos(need, pos);
	return 1;
}

ShowNeedsVisuals::ShowNeedsVisuals(const MapCoords& coords, GameThing* game_thing, const GShowNeedsInfo* info)
	: Object(coords, info)
{
	this->game_thing.Set(game_thing);
	Need = 0.0f;
	ScaleZoomer.SetPosition(0.0f);
	CallVirtualFunctionsForCreation(Pos);
}

void ShowNeedsVisuals::ToBeDeleted(bool32_t delete_now)
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
	GameThingWithPos::ToBeDeleted(delete_now);
}

void ShowNeedsVisuals::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Game3dObject = Game3DObject::Create(Get3DType(GetMesh()));
	if (Game3dObject != NULL)
	{
		Game3dObject->SetDynamicLighting(true);
		Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetMesh()), NULL, NULL);
		field_0x54 = 0;
		SetScale(1.0f);
	}
}

uint32_t ShowNeedsVisuals::Process(float need)
{
	Need = need;
	return 1;
}

void ShowNeedsVisuals::Draw(unsigned long index)
{
	if (Game3dObject != NULL)
	{
		Game3dObject->SnowLevelScale = SHOW_NEEDS_VISUALS_SNOW_LEVEL_SCALE;
		Game3dObject->MaxSnowLevel = SHOW_NEEDS_VISUALS_MAX_SNOW_LEVEL;
	}
	const GShowNeedsInfo* needsInfo = (const GShowNeedsInfo*)info;
	if (Need > needsInfo->MinNeed)
	{
		if (Game3dObject == NULL)
		{
			return;
		}
		ScaleZoomer.SetDestination(GetNeedPercentage(), 1.0f);
		ScaleZoomer.Update(LH3DTech::GetGameTimeInc() / 1000.0f);
		float     scale = ScaleZoomer.GetCurrentValue();
		float     height = scale * ((const GShowNeedsInfo*)info)->MaxHeight;
		MapCoords coords;
		game_thing.Get()->GetShowNeedsPos(index, &coords);
		coords.SetAltitude(height);
		LHPoint pos;
		GLandscape::ConvertMapCoordToLandscapePoint(coords, pos);
		LHPoint camera;
		GGame::g_game->GetCamera()->GetPosition(camera);
		camera.x -= pos.x;
		camera.z -= pos.z;
		float angle = (float)atan2(camera.z, camera.x) + HALF_PI_F;
		SetPositionOnMap(Game3dObject, coords, angle, 1.0f);
		float threshold = (((const GShowNeedsInfo*)info)->MaxNeed - ((const GShowNeedsInfo*)info)->MinNeed) /
		                  SHOW_NEEDS_VISUALS_SHRINK_RANGE_DIVISOR;
		if (scale < threshold)
		{
			float shrink =
				(scale - ((const GShowNeedsInfo*)info)->MinNeed) / (threshold - ((const GShowNeedsInfo*)info)->MinNeed);
			LHMatrix matrix = Game3dObject->matrix;
			Game3dObject->matrix.ScaleMatrixOnly(shrink);
			Game3DObject* object = Game3dObject;
			LH3DIsland::GetColorAndSpecularWithFog(&object->matrix.GetPos(), &object->color, &object->specular);
			object->AddForDrawing(this);
			Game3dObject->matrix = matrix;
		}
		else
		{
			Game3DObject* object = Game3dObject;
			LH3DIsland::GetColorAndSpecularWithFog(&object->matrix.GetPos(), &object->color, &object->specular);
			object->AddForDrawing(this);
		}
	}
	else
	{
		ScaleZoomer.SetPosition(Need);
	}
}

GPlayer* ShowNeedsVisuals::GetPlayer()
{
	return game_thing.Get()->GetPlayer();
}

#ifndef VERSION_BW1W100
void ShowNeedsVisuals::SetAnim()
{
	Game3dObject->SetCurrentAnim(LH3DAnim::GetPackedAnim(((const GShowNeedsInfo*)info)->Anim));
	Game3dObject->SetCurrentCycleTime(0);
}
#endif

float ShowNeedsVisuals::GetNeedPercentage()
{
	return min(Need, ((const GShowNeedsInfo*)info)->MaxNeed) / ((const GShowNeedsInfo*)info)->MaxNeed;
}

bool32_t ShowNeedsVisuals::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WriteIt(field_0x54);
		file.WriteIt(Scale);
		file.WritePtr(game_thing.Get());
		file.WriteIt(Need);
		return true;
	}
	return false;
}

bool32_t ShowNeedsVisuals::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadIt(field_0x54);
		file.ReadIt(Scale);
		file.ReadPtr((GameThing**)&game_thing);
		file.ReadIt(Need);
		return true;
	}
	return false;
}

void ShowNeedsVisuals::ResolveLoad()
{
	CallVirtualFunctionsForCreation(Pos);
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}
