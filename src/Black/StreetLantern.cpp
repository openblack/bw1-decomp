#include "StreetLantern.h"

#include <Lionhead/LH3DLib/development/EclairagePublic.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>
#include <stdio.h>
#include <string.h>

#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "Landscape.h"
#include "MobileStaticInfo.h"
#include "Setup.h"
#include "SoundTag.h"
#include "Utils.h"

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 4)
#endif

bool GStreetLantern::LanternsOn;

#ifndef VERSION_BW1W100
// BW1W120 00734980 BW1M119 null
void fn_00734980(bool32_t insert);
#endif

#ifdef VERSION_BW1WCI
inline GStreetLantern::GStreetLantern(const MapCoords& coords, const GObjectInfo* info, float scale)
	: Object(coords, info)
{
	SetToZero();
	SetScale(scale);
}
#else
inline GStreetLantern::GStreetLantern(const MapCoords& coords, const GObjectInfo* info) : Object(coords, info)
{
	SetToZero();
}
#endif

#ifdef VERSION_BW1WCI
GStreetLantern* GStreetLantern::Create(const MapCoords& coords, const GMobileStaticInfo* info, float scale)
#else
GStreetLantern* GStreetLantern::Create(const MapCoords& coords, const GMobileStaticInfo* info)
#endif
{
	Object* object = NULL;
	while ((object = coords.FindType(OBJECT_TYPE_MOBILE_STATIC, object)) != NULL)
	{
#ifdef VERSION_BW1WCI
		if (info == object->info &&
		    GUtils::GetDistanceInMetres(coords, object->Pos) < STREET_LANTERN_MIN_SPACING_METRES)
#else
		if (GUtils::GetDistanceInMetres(coords, object->Pos) < STREET_LANTERN_MIN_SPACING_METRES)
#endif
		{
			return NULL;
		}
	}

#ifdef VERSION_BW1WCI
	GStreetLantern* lantern = NEW(30) GStreetLantern(coords, info, scale);
#else
	GStreetLantern* lantern = NEW(30) GStreetLantern(coords, info);
#endif
	GGame::g_game->GameLists.StreetLanterns.AddToFirst(lantern);
	if (info == &GMobileStaticInfo::GetInfo()[MOBILE_STATIC_INFO_STREET_LANTERN])
	{
		lantern->LanternType = STREET_LANTERN_TYPE_STREET;
	}
	else
	{
		lantern->LanternType = STREET_LANTERN_TYPE_COUNTRY;
	}
	lantern->CallVirtualFunctionsForCreation(coords);
	return lantern;
}

GStreetLantern::~GStreetLantern()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
	}
	Game3dObject = NULL;
	if (Light != NULL)
	{
		Light->Release();
	}
	Light = NULL;
}

void GStreetLantern::SetToZero()
{
	Sound = NULL;
	Light = NULL;
#ifdef VERSION_BW1WCI
	Active = false;
#endif
}

void GStreetLantern::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Game3dObject = Game3DObject::Create(LH3DObject::STATIC);
	if (LanternType != STREET_LANTERN_TYPE_STREET)
	{
		Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(MSH_B_CAMPFIRE), NULL, NULL);
	}
	else
	{
		Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(MSH_O_TOWNLIGHT), NULL, NULL);
	}
#ifdef VERSION_BW1WCI
	SetPositionOnMap(Game3dObject, coords, GetYAngle(), GetScale());
#else
	SetPositionOnMap(Game3dObject, coords, 0.0f, 1.0f);
#endif
	InitialiseIsFixedForMapList();
	if (!IsInMagicHand() && !IsUnavailableOrFlying())
	{
		InsertMapObject();
	}

	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, pos);
	Light = EclairagePublic::Create(&pos, LanternType);

	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		Sound = SoundTag::Create(this, LHPoint(0.0f, GetHeight(), 0.0f), LH_SAMPLE_G_LANTERN_01, false, 2, -1, false,
		                         true, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
		Sound->SetActive(LanternsOn);
	}
}

#ifndef VERSION_BW1W100
void fn_00734980(bool32_t insert)
{
	for (GStreetLantern* lantern = GGame::g_game->GameLists.StreetLanterns.Get(); lantern != NULL;
	     lantern = GGame::g_game->GameLists.StreetLanterns.GetNext(lantern))
	{
		if (insert)
		{
			lantern->InsertMapObject();
		}
		else
		{
			lantern->RemoveMapObject();
		}
	}
}
#endif

bool GStreetLantern::InteractsWithPhysicsObjects()
{
	return false;
}

void GStreetLantern::SetLanternsOn(bool on)
{
	if (LanternsOn != on)
	{
		LanternsOn = on;
		for (GStreetLantern* lantern = GGame::g_game->GameLists.StreetLanterns.Get(); lantern != NULL;
		     lantern = lantern->next.Get())
		{
			if (lantern->Sound != NULL)
			{
				lantern->Sound->SetActive(on);
			}
		}
	}
}

uint32_t GStreetLantern::IsALaternWithinDistance(MapCoords coords, float max_dist)
{
	for (GStreetLantern* lantern = GGame::g_game->GameLists.StreetLanterns.Get(); lantern != NULL;
	     lantern = lantern->next.Get())
	{
		if (GUtils::GetDistanceInMetres(coords, lantern->Pos) <= max_dist)
		{
			return true;
		}
	}
	return false;
}

void GStreetLantern::Draw()
{
#ifdef VERSION_BW1WCI
	Light->AlwaysDrawFlames = Active;
#endif
	Game3DObject* object = Game3dObject;
	LH3DIsland::GetColorAndSpecularWithFog(&object->matrix.GetPos(), &object->color, &object->specular);
	object->AddForDrawing(this);
}

void GStreetLantern::ToBeDeleted(bool32_t delete_now)
{
	Sound = NULL;
	GGame::g_game->GameLists.StreetLanterns.Remove(this);
	Object::ToBeDeleted(delete_now);
}

uint32_t GStreetLantern::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char coordText[100];

	if (CheckAndSetSaved())
	{
		MapCoords                relative = (coords != NULL) ? (Pos - *coords) : Pos;
		const GMobileStaticInfo* lanternInfo = (const GMobileStaticInfo*)info;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_STREET_LANTERN),
		        relative.ConvertToText(coordText), lanternInfo - GMobileStaticInfo::Infos);
		GSetup::WriteToFile(this, file, text, strlen(text));
		return CheckAndSetSaved();
	}
	return false;
}

bool32_t GStreetLantern::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadIt(LanternType);
		file.ReadIt(LanternsOn);
#ifdef VERSION_BW1WCI
		file.ReadIt(Active);
#endif
		return true;
	}
	return false;
}

bool32_t GStreetLantern::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WriteIt(LanternType);
		file.WriteIt(LanternsOn);
#ifdef VERSION_BW1WCI
		file.WriteIt(Active);
#endif
		return true;
	}
	return false;
}

SCRIPT_OBJECT_TYPE GStreetLantern::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_MOBILE_STATIC;
}

bool32_t GStreetLantern::CreatureMustAvoid(Creature*)
{
	return false;
}
