#include "GameTimeConstants.h"
#include "MagicFood.h"

#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "MagicInfo.h"  /* For class GMagicInfo */
#include "MagicWood.h"
#include "Player.h" /* For class GPlayer */
#include "PotInfo.h"

// BW1W120 00d37ce8 BW1M119 null
static uint32_t UnusedStatic = 0;

Pot* MagicResource::Create(const MapCoords& coords, GPlayer* player, RESOURCE_TYPE type, unsigned long amount,
                           MultiMapFixed* parent)
{
	Pot* pot = NULL;
	switch (type)
	{
	case RESOURCE_TYPE_FOOD:
		pot = NEW(22) MagicFood(coords, player, amount, parent, true);
		break;
	case RESOURCE_TYPE_WOOD:
		pot = NEW(25) MagicWood(coords, player, amount, parent, true);
		break;
	}
	if (pot != NULL)
	{
		pot->CallVirtualFunctionsForCreation(coords);
	}
	return pot;
}

MagicFood::MagicFood()
{
	SetToZero();
}

MagicFood::MagicFood(const MapCoords& coords, GPlayer* player, uint32_t resource, MultiMapFixed* parent,
                     bool32_t create_reaction)
	: PileFood(coords, GetInfo(), resource, parent, NULL, create_reaction, 0.0f, 1.0f)
{
	SetToZero();
	Player = player != NULL ? player : GGame::g_game->GetNeutralPlayer();
	SetScale(GetMagicFoodScale());
}

MagicFood::~MagicFood() {}

void MagicFood::SetToZero()
{
	Player = NULL;
}

const GPotInfo* MagicFood::GetInfo()
{
	return &GPotInfo::GetInfo()[POT_INFO_MAGIC_FOOD];
}

#ifndef VERSION_BW1W100
GMagicInfo* MagicFood::GetMagicInfo()
{
	return GMagicInfo::GetInfo()[MAGIC_TYPE_FOOD];
}
#endif

void MagicFood::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	PileFood::CallVirtualFunctionsForCreation(coords);
	if (Game3dObject != NULL)
	{
		Game3dObject->SetCastDynamicShadow(false);
		Game3dObject->SetShadowOnTexture(false);
	}
}

float MagicFood::GetMagicFoodScale()
{
	return 0.3f;
}

#ifndef VERSION_BW1W100
uint32_t MagicFood::GetMagicFoodAmount()
{
	return ResourceAmount;
}
#endif

bool32_t MagicFood::Save(GameOSFile& file)
{
	if (PileFood::Save(file))
	{
		file.WritePtr(Player);
		return true;
	}
	return false;
}

bool32_t MagicFood::Load(GameOSFile& file)
{
	if (PileFood::Load(file))
	{
		file.ReadPtr((GameThing**)&Player);
		return true;
	}
	return false;
}
