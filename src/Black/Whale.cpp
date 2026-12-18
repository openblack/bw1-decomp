#include "GameTimeConstants.h"
#include "Whale.h"

#include "Game.h"         /* For GGame::g_game */
#include "Game3DObject.h" /* For class Game3DObject */

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For struct LandCell */

void Whale::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.whales.Remove(this);
	MobileObject::ToBeDeleted(false);
}

void Whale::Draw()
{
	Game3dObject->SetColorSpecular(LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS], 0);
	Game3dObject->DrawCutByPlane();
}

void Whale::PreDrawAll()
{
	for (Whale* whale = GGame::g_game->GameLists.whales.Get(); whale != NULL; whale = whale->next.Get())
	{
		whale->PreDraw();
	}
}

void Whale::ProcessAll()
{
	for (Whale* whale = GGame::g_game->GameLists.whales.Get(); whale != NULL; whale = whale->next.Get())
	{
		whale->Process();
	}
}

uint32_t Whale::Process()
{
	coords = Pos;
	return true;
}

void Whale::ResolveLoad()
{
	Object::ResolveLoad();
}

bool32_t Whale::Load(GameOSFile& file)
{
	return MobileObject::Load(file) != false;
}

bool32_t Whale::Save(GameOSFile& file)
{
	return MobileObject::Save(file) != false;
}
