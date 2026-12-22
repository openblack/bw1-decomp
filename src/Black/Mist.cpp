#include "Mist.h"
#include "Game.h"                                   /* For class GGame, GAME_SECONDS_PER_TURN */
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

void Mist::SetFade(float start_scale, float end_scale, float start_alpha, float end_alpha, float duration)
{
	Fading = true;
	FadeDuration = duration * (1.0f / GAME_SECONDS_PER_TURN);
	FadeElapsed = 0.0f;
	Scale = start_scale;
	MistObject->Scale = Scale;
	ScalePerTurn = (end_scale - Scale) / FadeDuration;
	MistObject->Alpha = (uint32_t)start_alpha;
	Alpha = start_alpha;
	AlphaPerTurn = (end_alpha - start_alpha) / FadeDuration;
}

float Mist::GetFadePercentage()
{
	return FadeElapsed / FadeDuration;
}

void Mist::Process()
{
	if (Fading)
	{
		float nextTurn = FadeElapsed + 1.0f;
		if (nextTurn > FadeDuration)
		{
			Fading = false;
			return;
		}
		FadeElapsed = nextTurn;
		Scale += ScalePerTurn;
		MistObject->Scale = Scale;
		Alpha += AlphaPerTurn;
		if (Alpha < 0.0f)
			Alpha = 0.0f;
		if (Alpha > MIST_OPACITY_RANGE)
			Alpha = MIST_OPACITY_RANGE;
		MistObject->Alpha = (uint32_t)Alpha;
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
		file.ReadIt(Scale);
		file.ReadIt(Colour);
		file.ReadIt(HeightScale);
		return true;
	}
	return false;
}

bool32_t Mist::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(Scale);
		file.WriteIt(Colour);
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
