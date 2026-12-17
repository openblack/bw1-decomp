#include "GameTimeConstants.h"
#include "Interface.h"

#include "ColourConstants.h" /* For White */
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameOSFile.h"                             /* For class GameOSFile */
#include "InterfaceStatus.h"                        /* For class GInterfaceStatus */
#include "Player.h"                                 /* For class GPlayer */
#include "Game.h"                                   /* For GGame */
#include "HelpSystem.h"                             /* For GHelpSystem */
#include "LeashStatus.h"                            /* For GLeashStatus */
#include <Lionhead/LHMultiplayer/ver4.0/LHPlayer.h> /* For LHPlayer */

uint32_t GInterface::GetSaveType()
{
	return GAME_THING_TYPE_GPLAYER_INTERFACE;
}

char* GInterface::GetDebugText()
{
	return "Interface:";
}

bool32_t GInterface::LoadFiles()
{
	return true;
}

bool32_t GInterface::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadPtr((GameThing**)&status);
		return true;
	}
	return false;
}

bool32_t GInterface::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WritePtr(status);
		return true;
	}
	return false;
}

void GInterface::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

GPlayer* GInterface::GetPlayer()
{
	return status->GetPlayer();
}

void GInterface::Cheat() {}

GInterface::~GInterface() {}

void GInterface::PostDrawProcess()
{
	UpdateAllLeashes();
	UpdateInterfaceCollide();
	UpdateCollideImmersion();
}

Object* GInterface::GetInteractObject()
{
	Object* object = Collide.object;
	if (object != NULL && (object->Flags & GAME_THING_WITH_POS_FLAG_INTERACTING) && object->ValidAsInterfaceTarget())
	{
		return Collide.object;
	}
	return NULL;
}

void GInterface::ProcessFrameUpdates()
{
	ProcessMessageBuffer();
}

void GInterface::SetActive(bool32_t active)
{
	if (GGame::g_game->help_system != NULL)
	{
		GGame::g_game->help_system->SkipNextClick = flags.IsSelect();
	}
	Limits.Inactive = !active;
	flags.ClearDoubleClicked();
	InterfaceActionForceToNormal();
	ResetActionState();
	ResetImmersion();
}

bool32_t GInterface::InGameEditor() const
{
	return false;
}

void GInterface::ResolveLoadForCreature()
{
	InterfaceActionForceToNormal();
	status->LeashStatus->ResolveLoadForCreature();
	status->Flags &= ~GAME_THING_WITH_POS_FLAG_LOCKED_SELECT;
}

bool32_t GInterface::IsLeaderInterface()
{
	if (player == NULL && GetPlayer()->GetHumanNumberInPlayer() == 0)
	{
		return true;
	}
	if (player == NULL)
	{
		return false;
	}
	return player->TeamMemberNumber == 1;
}

Object* GInterface::GetLastRClickedObject()
{
	return (Object*)LastRClickedObject.GetBase();
}
