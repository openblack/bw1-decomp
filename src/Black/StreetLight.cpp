#include "StreetLight.h"

#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>
#include <stdio.h>
#include <string.h>

#include "Game.h"
#include "Game3DObject.h"
#include "Object.h"
#include "Setup.h"
#include "Utils.h"

GStreetLight::GStreetLight(const MapCoords& coords) : GameThingWithPos(coords)
{
	GGame::g_game->GameLists.StreetLights.AddToFirst(this);
}

void GStreetLight::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.StreetLights.Remove(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

GStreetLight* GStreetLight::Create(const MapCoords& coords)
{
	GStreetLight* light = NEW(31) GStreetLight(coords);
	if (light != NULL)
	{
		light->CallVirtualFunctionsForCreation(coords);
	}
	return light;
}

void GStreetLight::CallVirtualFunctionsForCreation(const MapCoords&) {}

uint32_t GStreetLight::SaveObject(LHOSFile& file, const MapCoords& origin)
{
	char command[200];
	char position[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords coords = &origin != NULL ? Pos - origin : Pos;
		sprintf(command, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_STREET_LIGHT),
		        coords.ConvertToText(position));
		GSetup::WriteToFile(this, file, command, strlen(command));
	}
	return saved;
}

void GStreetLight::SaveAllStreetLights(LHOSFile& file, const MapCoords& origin)
{
	for (GStreetLight* light = GGame::g_game->GameLists.StreetLights.Get(); light != NULL;
	     light = GGame::g_game->GameLists.StreetLights.GetNext(light))
	{
		light->SaveObject(file, origin);
	}
}

#ifndef VERSION_BW1W100
void GStreetLight::DeleteStreetLightsNear(const MapCoords& coords)
{
	GStreetLight* light = GGame::g_game->GameLists.StreetLights.Get();
	while (light != NULL)
	{
		GStreetLight* next = GGame::g_game->GameLists.StreetLights.GetNext(light);
		if (light->IsWithinLightRadius(coords))
		{
			light->ToBeDeleted(false);
		}
		light = next;
	}
}

bool32_t GStreetLight::IsWithinDistance(Object* object, float distance)
{
	return GetDistanceFromObject(object) <= distance;
}

bool32_t GStreetLight::IsWithinLightRadius(const MapCoords& coords)
{
	return GetDistanceFromObject(coords) <= 0.0f;
}
#endif

float GStreetLight::Get2DRadius() const
{
	return STREET_LIGHT_RADIUS_METRES;
}

#ifndef VERSION_BW1W100
float GStreetLight::GetDistanceFromObject(Object* object)
{
	float         distance = GUtils::GetDistanceInMetres(Pos, object->Pos);
	Game3DObject* object3d = object->Game3dObject;
	float         scale = object->GetScale();
	float extent = max(object3d->GetMesh()->GetBoundingBox().size.x, object3d->GetMesh()->GetBoundingBox().size.z);
	return distance - (Get2DRadius() + extent * scale);
}
#endif

float GStreetLight::GetDistanceFromObject(const MapCoords& target)
{
	return GUtils::GetDistanceInMetres(Pos, target) - Get2DRadius();
}

bool32_t GStreetLight::Save(GameOSFile& file)
{
	return GameThingWithPos::Save(file) != false;
}

bool32_t GStreetLight::Load(GameOSFile& file)
{
	return GameThingWithPos::Load(file) != false;
}

void GStreetLight::ResolveLoad()
{
	CallVirtualFunctionsForCreation(Pos);
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}
