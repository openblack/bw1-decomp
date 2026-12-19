#include "GameTimeConstants.h"
#include "MagicTree.h"
#include "Game.h"                        /* For class GGame */
#include "GameOSFile.h"                  /* For class GameOSFile */
#include "Reaction.h"                    /* For class Reaction */
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

uint32_t MagicTree::GetSaveType()
{
	return GAME_THING_TYPE_MAGIC_TREE;
}

IMPRESSIVE_TYPE MagicTree::GetImpressiveType()
{
	return IMPRESSIVE_TYPE_MAGIC_TREE;
}

char* MagicTree::GetDebugText()
{
	return "MagicTree:";
}

bool32_t MagicTree::Load(GameOSFile& file)
{
	if (Tree::Load(file))
	{
		file.ReadIt(PlayerNumber);
		file.ReadIt(field_0x70);
		return true;
	}
	return false;
}

bool32_t MagicTree::Save(GameOSFile& file)
{
	if (Tree::Save(file))
	{
		file.WriteIt(PlayerNumber);
		file.WriteIt(field_0x70);
		return true;
	}
	return false;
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
