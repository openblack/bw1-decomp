#include "Mist.h"
#include "Game.h"                                   /* For class GGame */
#include "GameOSFile.h"                             /* For class GameOSFile */
#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For LH3D_PACK_COLOR */
#include <Lionhead/LH3DLib/development/LH3DMist.h>  /* For class LH3DMist */

void Mist::SaveAllMists(LHOSFile& file, const MapCoords& coords)
{
	for (Mist* mist = GGame::g_game->GameLists.mist.Get(); mist != NULL;
	     mist = GGame::g_game->GameLists.mist.GetNext(mist))
	{
		mist->SaveObject(file, coords);
	}
}

SCRIPT_OBJECT_TYPE Mist::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_MIST;
}

bool32_t Mist::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(field_0x2c);
		file.ReadIt(field_0x30);
		file.ReadIt(HeightScale);
		return true;
	}
	return false;
}

bool32_t Mist::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(field_0x2c);
		file.WriteIt(field_0x30);
		file.WriteIt(HeightScale);
		return true;
	}
	return false;
}

Mist* Mist::Create(const MapCoords& coords, float scale, uint8_t red, uint8_t blue, uint8_t green, uint8_t alpha,
                   float height_scale)
{
	return Create(coords, scale, LH3D_PACK_COLOR(red, green, blue, alpha), height_scale);
}

void Mist::ResolveLoad()
{
	CallVirtualFunctionsForCreation(Pos);
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}

void Mist::ToBeDeleted(bool32_t delete_now)
{
	if (MistObject.Get() != NULL)
	{
		MistObject->Release();
		MistObject = NULL;
	}
	GGame::g_game->GameLists.mist.Remove(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}
