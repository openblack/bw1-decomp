#include "MagicWood.h"

#include "Game.h"       /* For class GGame */
#include "GameOSFile.h" /* For class GameOSFile */
#include "MagicInfo.h"  /* For class GMagicInfo */
#include "Player.h"     /* For class GPlayer */
#include "PotInfo.h"    /* For class GPotInfo */
#include "Reaction.h"   /* For class Reaction */

MagicWood::MagicWood()
{
	SetToZero();
}

MagicWood::MagicWood(const MapCoords& coords, GPlayer* player, uint32_t resource, MultiMapFixed* parent,
                     bool32_t create_reaction)
	: PileWood(coords, GetInfo(), resource, parent, NULL, create_reaction, 0.0f, 1.0f)
{
	SetToZero();
	Player = player != NULL ? player : GGame::g_game->GetNeutralPlayer();
	SetScale(GetMagicWoodScale());
}

MagicWood::~MagicWood()
{
	Reaction::RemoveAllReactionsInitiatedByObject(this);
}

void MagicWood::SetToZero()
{
	Player.Clear();
}

float MagicWood::GetMagicWoodScale()
{
	return 0.7f;
}

const GPotInfo* MagicWood::GetInfo()
{
	return &GPotInfo::GetInfo()[POT_INFO_MAGIC_WOOD];
}

GMagicInfo* MagicWood::GetMagicInfo()
{
	return GMagicInfo::GetInfo()[MAGIC_TYPE_WOOD];
}

void MagicWood::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	PileWood::CallVirtualFunctionsForCreation(coords);
}

bool32_t MagicWood::Save(GameOSFile& file)
{
	if (PileWood::Save(file))
	{
		file.WritePtr(Player.Get());
		return true;
	}
	return false;
}

bool32_t MagicWood::Load(GameOSFile& file)
{
	if (PileWood::Load(file))
	{
		file.ReadPtr((GameThing**)&Player);
		return true;
	}
	return false;
}
