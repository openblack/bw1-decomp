#ifndef VERSION_BW1W100
#include "LevelOfDetail.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHLog/ver4.0/LHRegistry.h>

#include "ControlHand.h"
#include "Game.h"
#include "Interface.h"

#define BWSETUP_REGISTRY_KEY "Software\\Lionhead Studios Ltd\\Black & White\\BWSetup"

Prss* LevelOfDetail::ProcessTurn()
{
	if (!Active)
	{
		RegistrySetULong(BWSETUP_REGISTRY_KEY, "LevelOfDetail",
		                 FloatToInt(LH3DTech::g_level_of_detail * LEVEL_OF_DETAIL_REGISTRY_UNITS));
		GGame::g_game->MyInterface()->GetRenderHand()->Show(true);
		delete this;
		return NULL;
	}
	return this;
}

void LevelOfDetail::PrssKey(LH_KEY key, uint16_t modifier)
{
	Terminate();
}

void LevelOfDetail::ClickFunction(int id, int button, int data) {}
#endif
