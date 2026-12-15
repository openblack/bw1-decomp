#include "InterfaceFlags.h"
#include "Game.h"

#ifndef VERSION_BW1W100
void GInterfaceFlags::SetSelectLock()
{
	if (!IsLocked())
	{
		SelectLock = true;
		LockGameTurn = GGame::g_game->GetGameTurn();
	}
}
#endif

void GInterfaceFlags::SetApplyLock()
{
	if (!IsLocked())
	{
		ApplyLock = true;
		LockGameTurn = GGame::g_game->GetGameTurn();
	}
}
