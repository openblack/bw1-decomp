#ifdef VERSION_BW1W100
#include "GameTimeConstants.h"
#endif
#include "Mist.h"

#include <Lionhead/LH3DLib/development/LH3DColor.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DMist.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>
#include <d3dtypes.h>
#include <stdio.h>
#include <string.h>

#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "Landscape.h"
#include "Object.h"
#include "Setup.h"
#include "Utils.h"

Mist::Mist(const MapCoords& coords, float scale, unsigned long colour, float height_scale) : GameThingWithPos(coords)
{
	Colour = colour;
	Scale = scale;
	HeightScale = height_scale;
	GGame::g_game->GameLists.mist.AddToFirst(this);
	MistObject = NULL;
	Fading = false;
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

Mist* Mist::Create(const MapCoords& coords, float scale, uint8_t red, uint8_t blue, uint8_t green, uint8_t alpha,
                   float height_scale)
{
	return Create(coords, scale, LH3D_PACK_COLOR(red, green, blue, alpha), height_scale);
}

Mist* Mist::Create(const MapCoords& coords, float scale, unsigned long colour, float height_scale)
{
	Mist* mist = NEW(48) Mist(coords, scale, colour, height_scale);
	if (mist != NULL)
	{
		mist->CallVirtualFunctionsForCreation(coords);
	}
	return mist;
}

void Mist::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		MistObject = (LH3DMist*)LH3DObject::Create(LH3DObject::MIST);
		if (MistObject.Get() != NULL)
		{
			LHPoint point;
			GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
			MistObject->SetPosition(point, 0.0f, 1.0f);
			MistObject->Scale = Scale;
			MistObject->SetColorSpecular(Colour, 0);
			MistObject->Flags |= LH3D_MIST_FLAG_VISIBLE;
			MistObject->Alpha = RGBA_GETALPHA(Colour);
			if (HeightScale != 1.0f)
			{
				MistObject->Ratio = HeightScale;
				MistObject->Flags |= LH3D_MIST_FLAG_ANIMATED;
			}
		}
	}
}

uint32_t Mist::SaveObject(LHOSFile& file, const MapCoords& origin)
{
	char command[200];
	char position[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords coords = &origin != NULL ? Pos - origin : Pos;
		sprintf(command, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_MIST), coords.ConvertToText(position),
		        Pos.Altitude(), Colour, Scale, HeightScale);
		GSetup::WriteToFile(this, file, command, strlen(command));
	}
	return saved;
}

void Mist::SaveAllMists(LHOSFile& file, const MapCoords& coords)
{
	for (Mist* mist = GGame::g_game->GameLists.mist.Get(); mist != NULL;
	     mist = GGame::g_game->GameLists.mist.GetNext(mist))
	{
		mist->SaveObject(file, coords);
	}
}

#ifndef VERSION_BW1W100
void Mist::DeleteMistsNear(const MapCoords& coords)
{
	Mist* mist = GGame::g_game->GameLists.mist.Get();
	while (mist != NULL)
	{
		Mist* next = GGame::g_game->GameLists.mist.GetNext(mist);
		if (mist->IsWithinMistRadius(coords))
		{
			mist->ToBeDeleted(false);
		}
		mist = next;
	}
}
#endif

float Mist::Get2DRadius() const
{
	return Scale * max(MistObject->GetMesh()->GetBoundingBox().size.x, MistObject->GetMesh()->GetBoundingBox().size.z);
}

#ifndef VERSION_BW1W100
float Mist::GetMistHeight()
{
	return MistObject->GetMesh()->GetBoundingBox().size.y * Scale * 2.0f;
}

bool32_t Mist::IsWithinDistance(Object* object, float distance)
{
	return GetDistanceFromObject(object) <= distance;
}

bool32_t Mist::IsWithinMistRadius(const MapCoords& coords)
{
	return GetDistanceFromObject(coords) <= 0.0f;
}

float Mist::GetDistanceFromObject(Object* object)
{
	float         distance = GUtils::GetDistanceInMetres(Pos, object->Pos);
	Game3DObject* object3d = object->Game3dObject;
	float         scale = object->GetScale();
	float extent = max(object3d->GetMesh()->GetBoundingBox().size.x, object3d->GetMesh()->GetBoundingBox().size.z);
	return distance - (Get2DRadius() + extent * scale);
}
#endif

float Mist::GetDistanceFromObject(const MapCoords& target)
{
	return GUtils::GetDistanceInMetres(Pos, target) - Get2DRadius();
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

void Mist::ResolveLoad()
{
	CallVirtualFunctionsForCreation(Pos);
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}
