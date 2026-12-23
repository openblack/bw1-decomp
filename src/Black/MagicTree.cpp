#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "GameTimeConstants.h"
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For the std::ctype<unsigned short>::id guard */
#endif
#include "MagicTree.h"
#include "Forest.h"                      /* For class Forest */
#include "Game.h"                        /* For class GGame */
#include "GameOSFile.h"                  /* For class GameOSFile */
#include "Player.h"                      /* For class GPlayer */
#include "Reaction.h"                    /* For class Reaction */
#include "SpellForest.h"                 /* For class SpellForest */
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

// BW1W120 00d38210 BW1M119 null
static uint32_t UnusedStatic[2] = {0};

MagicTree::MagicTree()
{
	SetToZero();
}

MagicTree::MagicTree(const MapCoords& coords, SpellForest* spell, const GTreeInfo* info, Forest* forest, float y_angle,
                     float scale, float wood_value_multiplier)
	: Tree(coords, info, forest, 1.0f, y_angle, scale)
{
	SetToZero();
	WoodValueMultiplier = wood_value_multiplier;
	Magic = true;
	PlayerNumber =
		spell != NULL ? spell->GetPlayer()->GetPlayerNumber() : GGame::g_game->GetNeutralPlayer()->GetPlayerNumber();
	Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_TREE, GetPlayer(), false);
}

void MagicTree::SetToZero()
{
	WoodValueMultiplier = 1.0f;
	PlayerNumber = 0;
}

MagicTree* MagicTree::Create(const MapCoords& coords, SpellForest* spell, const GTreeInfo* info, Forest* forest,
                             float y_angle, float scale, float wood_value_multiplier)
{
	MagicTree* tree = NEW(39) MagicTree(coords, spell, info, forest, y_angle, scale, wood_value_multiplier);
	if (tree != NULL)
	{
		tree->CallVirtualFunctionsForCreation(coords);
	}
	return tree;
}

GPlayer* MagicTree::GetPlayer()
{
	return GGame::g_game->GetPlayer(PlayerNumber);
}

void MagicTree::ToBeDeleted(bool32_t delete_now)
{
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		Forest* treeForest = forest;
		Reaction::RemoveAllReactionsInitiatedByObject(this);
		Tree::ToBeDeleted(delete_now);
		if (treeForest != NULL && treeForest->IsAvailable() == true && treeForest->GetCount() == 0)
		{
			treeForest->ToBeDeleted(delete_now);
			forest = NULL;
		}
	}
}

float MagicTree::GetWoodValueMultiplier()
{
	return WoodValueMultiplier;
}

void MagicTree::StartOnFire()
{
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(this, REACTION_REACT_TO_MAGIC_TREE);
}

void MagicTree::EndOnFire()
{
	if (!(GGame::g_game->GameFlags & GAME_FLAG_CLEARING_MAP))
	{
		Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_TREE, GetPlayer(), false);
	}
}

bool32_t MagicTree::Save(GameOSFile& file)
{
	if (Tree::Save(file))
	{
		file.WriteIt(PlayerNumber);
		file.WriteIt(WoodValueMultiplier);
		return true;
	}
	return false;
}

bool32_t MagicTree::Load(GameOSFile& file)
{
	if (Tree::Load(file))
	{
		file.ReadIt(PlayerNumber);
		file.ReadIt(WoodValueMultiplier);
		return true;
	}
	return false;
}
