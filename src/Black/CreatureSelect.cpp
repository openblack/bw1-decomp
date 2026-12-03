#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "CreatureSelect.h"

#include "ColourConstants.h" /* For White */

#include <windows.h> /* For LHSystem.h */

#include <Lionhead/LH3DLib/development/LH3DMenu.h>   /* For BMan_Btn */
#include <Lionhead/LH3DLib/development/LH3DVideo.h>  /* For lblue */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>          /* For LHSys */
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h> /* For LHSession */

#include "ControlHand.h"
#include "CreatureFileName.h"
#include "Game.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Player.h"

static int Unused = 0;

CreatureSelect* CreatureSelect::Create(Prss* parent)
{
	CreatureSelect* select = NEW(46) CreatureSelect;
	select->Parent = parent;
	select->Sub = NULL;
	select->Active = true;
	setfocus(select);
	GGame::g_game->MyInterface()->GetRenderHand()->SetEditorControl(true);
	return select;
}

Prss* CreatureSelect::ProcessTurn()
{
	if (!Active)
	{
		GGame::g_game->MyInterface()->GetRenderHand()->Show(true);
		delete this;
		return NULL;
	}
	return this;
}

void CreatureSelect::Display()
{
	if (!Active)
		return;

	int      x = (LHSys::TheSystem.screen.width - CREATURE_SELECT_BUTTON_WIDTH * BMAN_CHAR_SIZE) / 2;
	int      y = (LHSys::TheSystem.screen.height - CREATURE_SELECT_MENU_LINES * BMAN_CHAR_SIZE) / 2;
	bool32_t singlePlayer = GGame::g_game->network.session->Players.count == 1;
	char*    text;
	if (ChoosingTarget)
	{
		if (GGame::g_game->MyPlayer()->creature.Get() != NULL)
		{
			BMan_SetX(x);
			BMan_SetY(y);
			BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lblue, "Remove creature",
			         CREATURE_SELECT_BUTTON_REMOVE);
		}
		else
		{
			BMan_SetX(x);
			BMan_SetY(y);
			BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lgreen, "Load OLD creature",
			         CREATURE_SELECT_BUTTON_LOAD_OLD);
			y += BMAN_CHAR_SIZE;
			BMan_SetX(x);
			BMan_SetY(y);
			BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lblue, "Create NEW creature",
			         CREATURE_SELECT_BUTTON_TARGET);
		}
		y += BMAN_CHAR_SIZE;
		if (singlePlayer)
		{
			if (GGame::g_game->OtherPlayer()->creature.Get() != NULL)
			{
				BMan_SetX(x);
				BMan_SetY(y);
				BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lblue, "Remove other creature",
				         CREATURE_SELECT_BUTTON_REMOVE_OTHER);
				y += BMAN_CHAR_SIZE;
			}
			BMan_SetX(x);
			BMan_SetY(y);
			BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 1, false, &lblue, "Create OTHER creature",
			         CREATURE_SELECT_BUTTON_TARGET);
			y += BMAN_CHAR_SIZE;
			BMan_SetX(x);
			BMan_SetY(y);
			BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lred, "cancel", CREATURE_SELECT_BUTTON_CANCEL);
		}
	}
	else
	{
		BMan_SetX(x);
		BMan_SetY(y);
		y += BMAN_CHAR_SIZE;
		switch (Target)
		{
		case CREATURE_SELECT_TARGET_NEW:
			text = "New creature";
			break;
		case CREATURE_SELECT_TARGET_OTHER:
			text = "Other creature";
			break;
		case CREATURE_SELECT_TARGET_CONVERT:
			text = "Convert creature";
			break;
		}
		BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lblue, text, 0);
		for (int i = 0; i < CREATURE_TYPE_LAST; i++)
		{
			BMan_SetX(x);
			BMan_SetY(y);
			y += BMAN_CHAR_SIZE;
			BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, i, false, &lgreen, (char*)CreatureFileName::Table[i].Name,
			         CREATURE_SELECT_BUTTON_CREATURE_TYPE);
		}
		BMan_SetX(x);
		BMan_SetY(y);
		BMan_Btn(this, CREATURE_SELECT_BUTTON_WIDTH, 0, false, &lred, "cancel", CREATURE_SELECT_BUTTON_CANCEL);
	}
}

void CreatureSelect::ClickFunction(int id, int button, int data)
{
	switch (id)
	{
	case CREATURE_SELECT_BUTTON_TARGET:
		ChoosingTarget = false;
		Target = (CREATURE_SELECT_TARGET)data;
		return;
	case CREATURE_SELECT_BUTTON_LOAD_OLD: {
		short z = GGame::g_game->MyInterfaceStatus()->Pos.CellZ;
		short x = GGame::g_game->MyInterfaceStatus()->Pos.CellX;
		GGame::g_game->SetPacket(PACKET_TYPE_LOAD_MY_CREATURE, x, z, -1);
	}
	break;
	case CREATURE_SELECT_BUTTON_CREATURE_TYPE:
		ChooseCreatureType(data);
		return;
	case CREATURE_SELECT_BUTTON_REMOVE: {
		short z = GGame::g_game->MyInterfaceStatus()->Pos.CellZ;
		short x = GGame::g_game->MyInterfaceStatus()->Pos.CellX;
		GGame::g_game->SetPacket(PACKET_TYPE_SET_CREATURE, x, z, -1);
	}
	break;
	case CREATURE_SELECT_BUTTON_REMOVE_OTHER: {
		short z = GGame::g_game->MyInterfaceStatus()->Pos.CellZ;
		short x = GGame::g_game->MyInterfaceStatus()->Pos.CellX;
		GGame::g_game->SetPacket(PACKET_TYPE_SET_OTHER_CREATURE, x, z, -1);
	}
	break;
	case CREATURE_SELECT_BUTTON_CANCEL:
		break;
	default:
		return;
	}
	Terminate();
}

void CreatureSelect::ChooseCreatureType(long creature_type)
{
	switch (Target)
	{
	case CREATURE_SELECT_TARGET_NEW: {
		short z = GGame::g_game->MyInterfaceStatus()->Pos.CellZ;
		short x = GGame::g_game->MyInterfaceStatus()->Pos.CellX;
		GGame::g_game->SetPacket(PACKET_TYPE_SET_CREATURE, x, z, creature_type);
	}
	break;
	case CREATURE_SELECT_TARGET_OTHER: {
		short z = GGame::g_game->MyInterfaceStatus()->Pos.CellZ;
		short x = GGame::g_game->MyInterfaceStatus()->Pos.CellX;
		GGame::g_game->SetPacket(PACKET_TYPE_SET_OTHER_CREATURE, x, z, creature_type);
	}
	break;
	case CREATURE_SELECT_TARGET_CONVERT:
		Terminate();
		return;
	default:
		return;
	}
	Terminate();
}
