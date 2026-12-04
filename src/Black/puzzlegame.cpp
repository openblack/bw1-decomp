#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */
#include "PuzzleGame.h"
#include "AbodeInfo.h"
#include "AnimatedStaticInfo.h" /* For class GAnimatedStaticInfo */
#include "Audio.h"
#include "ControlHand.h"   /* For struct ControlHandUpdateInfo */
#include "ContainerInfo.h" /* For class GContainerInfo */
#include "Flock.h"
#include "Game.h"
#include "Game3DObject.h" /* For class Game3DObject */
#include "Global.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "HanoiBlock.h"
#include "Interface.h"
#include "Living.h"
#include "Mist.h"
#include "MobileStaticInfo.h" /* For class GMobileStaticInfo */
#include "ParticleContainer.h"
#include "Rand.h"
#include "Script.h"
#include "StreetLantern.h"
#include "Tree.h"
#include "TreeInfo.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For LHSinTable */
#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For struct LH3DMesh */

float                 PuzzleGame::TotemScale = 1.0f;
LH3DMapCoords         PuzzleGame::AppliedMapPos;
LHLinkedList<Living*> Chess::Pions[2];
Living*               Chess::SelectedPion = NULL;
PuzzleGame*           Chess::Game = NULL;
GParticleContainer*   Chess::SelectedVisual = NULL;
bool32_t              Chess::Active = false;

PuzzleGame::PuzzleGame(const MapCoords& coords, SCRIPT_PUZZLE_GAME_TYPE type, uint16_t y_angle, float scale)
	: GameThingWithPos(coords)
{
	int i;
	int j;

	YAngle = y_angle;
	GameType = type;
	Scale = scale;
	FishChallenge = NULL;
	FishRush1 = NULL;
	FishRush2 = NULL;
	Complete = false;
	SpotVisual = NULL;
	GameBegun = false;
	HanoiStableCount = HANOI_STABLE_TICKS;
	ScaledCos = LHSinTable[y_angle + LH_SIN_TABLE_COSINE_OFFSET] * scale;
	ScaledSin = LHSinTable[y_angle] * scale;
	GGame::g_game->GameLists.puzzle_game.AddToFirst(this);
	for (i = 0; i < PUZZLE_TREE_GRID_SIZE; i++)
	{
		for (j = 0; j < PUZZLE_TREE_GRID_SIZE; j++)
		{
			Trees[i][j] = NULL;
			Mists[i][j] = NULL;
			Animals[i][j] = NULL;
		}
	}
	for (i = 0; i < ARRAY_SIZE(CornerTrees); i++)
	{
		CornerTrees[i] = NULL;
		SideLanterns[i] = NULL;
	}
	for (i = 0; i < PUZZLE_TOTEM_COUNT; i++)
	{
		Totems[i] = NULL;
	}
	for (i = 0; i < PUZZLE_HANOI_PEG_COUNT; i++)
	{
		Pegs[i] = NULL;
	}
	for (i = 0; i < PUZZLE_HANOI_BLOCK_COUNT; i++)
	{
		Blocks[i] = NULL;
	}
	for (i = 0; i < PUZZLE_LION_SHEEP_ARMY_SIZE; i++)
	{
		Sheep[i] = NULL;
	}
	for (i = 0; i < PUZZLE_LION_SHEEP_ARMY_SIZE; i++)
	{
		Lions[i] = NULL;
	}
	for (i = 0; i < PUZZLE_IMMERSION_SLOT_COUNT; i++)
	{
		ImmersionSlots[i] = 0;
	}
	for (i = 0; i < PUZZLE_IMMERSION2_SLOT_COUNT; i++)
	{
		Immersion2Slots[i] = NULL;
	}
	for (i = 0; i < PUZZLE_FENCE_GRID_SIZE; i++)
	{
		for (j = 0; j < PUZZLE_FENCE_GRID_SIZE; j++)
		{
			HorizontalFences[i][j] = NULL;
			VerticalFences[i][j] = NULL;
		}
	}
	Walker = NULL;
	TiltGoal = NULL;
	Altar = NULL;
	switch (GameType)
	{
	case SCRIPT_PUZZLE_GAME_TYPE_TREE_1:
	case SCRIPT_PUZZLE_GAME_TYPE_TREE_2:
		InitTrees();
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_HANOI:
		InitHanoi();
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_1:
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_2:
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_3:
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_4:
		InitTotem();
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS1:
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS2:
		InitTheseus();
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_CHESS:
		InitChess();
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_TILT1:
	case SCRIPT_PUZZLE_GAME_TYPE_TILT2:
		InitTheseus();
		Totems[0] = PuzzleTotem::Create(GetPosForObject(GetGridSize(), GetGridSize() * 2 + 3),
		                                &GAbodeInfo::GetInfo()[ABODE_INFO_BELLTOWER], NULL, 0.0f, 0.5f, 1.0f, false);
		Totems[1] = PuzzleTotem::Create(GetPosForObject(GetGridSize() * 2 + 3, GetGridSize()),
		                                &GAbodeInfo::GetInfo()[ABODE_INFO_BELLTOWER], NULL, 4.5f, 0.5f, 1.0f, false);
		Totems[2] = PuzzleTotem::Create(GetPosForObject(GetGridSize(), -3),
		                                &GAbodeInfo::GetInfo()[ABODE_INFO_BELLTOWER], NULL, 3.0f, 0.5f, 1.0f, false);
		Totems[3] = PuzzleTotem::Create(GetPosForObject(-3, GetGridSize()),
		                                &GAbodeInfo::GetInfo()[ABODE_INFO_BELLTOWER], NULL, 1.5f, 0.5f, 1.0f, false);
		Totems[4] = PuzzleTotem::Create(GetPosForObject(-3, -3), &GAbodeInfo::GetInfo()[ABODE_INFO_BELLTOWER], NULL,
		                                2.4f, 0.5f, 1.0f, false);
		Totems[3]->MaxHeight = -1;
		Totems[2]->MaxHeight = -1;
		Totems[1]->MaxHeight = -1;
		Totems[0]->MaxHeight = -1;
		Totems[4]->MaxHeight = -1;
		Totems[3]->ActualHeight = 0;
		Totems[2]->ActualHeight = 0;
		Totems[1]->ActualHeight = 0;
		Totems[0]->ActualHeight = 0;
		Totems[4]->ActualHeight = 0;
		for (i = 0; i < PUZZLE_TILT_TOTEM_COUNT; i++)
		{
			Totems[i]->Flags |= GAME_THING_WITH_POS_FLAG_IMMOVABLE;
			Totems[i]->SetControlledByScript(true);
		}
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_LIONSHEEP:
		InitLionSheep();
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_IMMERSION:
		InitImmersion();
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_IMMERSION2:
		ScaledSin /= 2;
		ScaledCos /= 2;
		InitImmersionOther();
		break;
	}
}

PuzzleGame* PuzzleGame::Create(const MapCoords& coords, SCRIPT_PUZZLE_GAME_TYPE type, uint16_t y_angle, float scale)
{
	PuzzleGame* game = NEW(168) PuzzleGame(coords, type, y_angle, scale);
	if (game != NULL)
	{
		game->CallVirtualFunctionsForCreation(coords);
		return game;
	}
	return NULL;
}

bool32_t PuzzleGame::IsComplete()
{
	int  i;
	int  j;
	int  count;
	bool arrived;

	switch (GameType)
	{
	case SCRIPT_PUZZLE_GAME_TYPE_IMMERSION:
		if (ImmersionStatus == SCRIPT_PUZZLE_GAME_STATUS_GAME_IN_PROGRESS)
		{
			return false;
		}
		for (i = 0; i < PUZZLE_IMMERSION_SLOT_COUNT; i++)
		{
			ImmersionSlots[i] = 0;
		}
		Altar = NULL;
		return true;
	case SCRIPT_PUZZLE_GAME_TYPE_IMMERSION2:
		count = 0;
		for (i = 0; i < PUZZLE_IMMERSION2_ITEM_COUNT; i++)
		{
			if (Immersion2Slots[i] != NULL)
			{
				count++;
			}
		}
		if (count != 1)
		{
			return false;
		}
		for (i = 0; i < PUZZLE_IMMERSION2_SLOT_COUNT; i++)
		{
			Immersion2Slots[i] = NULL;
		}
		return true;
	case SCRIPT_PUZZLE_GAME_TYPE_TREE_1:
	case SCRIPT_PUZZLE_GAME_TYPE_TREE_2:
		for (i = 0; i < PUZZLE_TREE_GRID_SIZE; i++)
		{
			for (j = 0; j < PUZZLE_TREE_GRID_SIZE; j++)
			{
				if (Trees[i][j] == NULL)
				{
					return false;
				}
				if (Trees[i][j]->GetScale() < Trees[i][j]->TargetScale)
				{
					return false;
				}
				int divisor = (GameType != SCRIPT_PUZZLE_GAME_TYPE_TREE_1) + 2;
				if (TreeStates[i][j] % divisor != TreeStates[0][0] % divisor)
				{
					return false;
				}
			}
		}
		for (i = 0; i < PUZZLE_TREE_GRID_SIZE; i++)
		{
			for (j = 0; j < PUZZLE_TREE_GRID_SIZE; j++)
			{
				Trees[i][j]->SetLife(0.5f);
				Trees[i][j]->SetOnFire(1.0f);
				Trees[i][j] = NULL;
				if (Mists[i][j] != NULL)
				{
					Mists[i][j]->ToBeDeleted(0);
				}
				Mists[i][j] = NULL;
				if (Animals[i][j] != NULL)
				{
					Animals[i][j]->SetTopState(ANIMAL_STATE_SET_DYING);
				}
				Animals[i][j] = NULL;
			}
		}
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_HANOI:
		if (Blocks[3]->BlockBelow != Blocks[2])
		{
			return false;
		}
		if (Blocks[2]->BlockBelow != Blocks[1])
		{
			return false;
		}
		if (Blocks[1]->BlockBelow != Blocks[0])
		{
			return false;
		}
		if (Blocks[0]->BlockBelow == Pegs[1] || Blocks[0]->BlockBelow == Pegs[0])
		{
			return false;
		}
		for (i = 0; i < PUZZLE_HANOI_BLOCK_COUNT; i++)
		{
			Blocks[i]->Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
			Blocks[i]->Flags |= GAME_THING_WITH_POS_FLAG_IMMOVABLE;
		}
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_1:
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_2:
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_3:
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_4:
		for (i = 0; i < PUZZLE_TOTEM_COUNT; i++)
		{
			if (TotemHeights[i] != PUZZLE_TOTEM_GOAL_HEIGHT)
			{
				return false;
			}
		}
		for (i = 0; i < PUZZLE_TOTEM_COUNT; i++)
		{
			if (SpotVisuals[i] != NULL)
			{
				SpotVisuals[i]->ToBeDeleted(0);
			}
			SpotVisuals[i] = NULL;
		}
		if (GameType != SCRIPT_PUZZLE_GAME_TYPE_TOTEM_1 && GameType != SCRIPT_PUZZLE_GAME_TYPE_TOTEM_2)
		{
			for (i = 0; i < PUZZLE_TOTEM_COUNT; i++)
			{
				MapCoords pos = Pos;
				pos.x += (int)(LHSinTable[i * 0x400 / ARRAY_SIZE(Totems)] * Scale * 2);
				pos.z += (int)(LHSinTable[i * 0x400 / ARRAY_SIZE(Totems) + LH_SIN_TABLE_COSINE_OFFSET] * Scale * 2);
				GParticleContainer::CreateSpotVisualWithSpecifiedDuration(pos, SPOT_VISUAL_CREATURE_TARGET, 5.0f, 3,
				                                                          NULL);
			}
		}
		else
		{
			for (i = 0; i < PUZZLE_TOTEM_COUNT; i++)
			{
				GParticleContainer::CreateSpotVisualWithSpecifiedDuration(GetPosForObject(i, 0),
				                                                          SPOT_VISUAL_CREATURE_TARGET, 5.0f, 3, NULL);
			}
		}
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_FISHES1:
		if (FishChallenge == NULL)
		{
			return false;
		}
		if (!FishChallenge->Done)
		{
			return false;
		}
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS1:
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS2:
		if (CellX != GetGridSize() && CellY != GetGridSize())
		{
			return false;
		}
		GParticleContainer::CreateSpotVisualWithSpecifiedDuration(Goal->Pos, SPOT_VISUAL_CREATURE_TARGET, 2.0f, 3,
		                                                          NULL);
		if (Goal != NULL)
		{
			Goal->ToBeDeleted(0);
			Goal = NULL;
		}
		if (Walker != NULL)
		{
			Walker->ToBeDeleted(0);
			Walker = NULL;
		}
		if (SpotVisual != NULL && SpotVisual->IsAvailable())
		{
			SpotVisual->ToBeDeleted(0);
			SpotVisual = NULL;
			Complete = true;
			return true;
		}
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_LIONSHEEP:
		if (Way == PUZZLE_WAY_EVIL)
		{
			for (i = 0; i < GetGridSize(); i++)
			{
				if (LionArmyPosition[i] != GetGridSize() - 2)
				{
					return false;
				}
			}
		}
		else if (Way == PUZZLE_WAY_GOOD)
		{
			for (i = 0; i < GetGridSize(); i++)
			{
				if (SheepArmyPosition[i] != GetGridSize() - 2)
				{
					return false;
				}
			}
		}
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_TILT1:
	case SCRIPT_PUZZLE_GAME_TYPE_TILT2:
		if (Walker == NULL || TiltGoal == NULL)
		{
			return false;
		}
		if (Walker->GetTopState() == VILLAGER_STATE_MOVE_TO_POS)
		{
			return false;
		}
		if (WalkState != 2)
		{
			return false;
		}
		arrived = false;
		if (Walker->AreWeThere(0.0f) && TiltCellX == CellX && TiltCellY == CellY)
		{
			arrived = true;
		}
		if (!arrived)
		{
			return false;
		}
		GParticleContainer::CreateSpotVisualWithSpecifiedDuration(TiltGoal->Pos, SPOT_VISUAL_CREATURE_TARGET, 2.0f, 3,
		                                                          NULL);
		TiltGoal->ToBeDeleted(0);
		TiltGoal = NULL;
		Walker->ToBeDeleted(0);
		Walker = NULL;
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_CHESS:
		return false;
	}
	Complete = true;
	return true;
}

void PuzzleGame::CallVirtualFunctionsForCreation(const MapCoords& coords) {}

void PuzzleGame::FullDelete(bool32_t delete_now)
{
	int i;
	int j;

	for (i = 0; i < ARRAY_SIZE(CornerTrees); i++)
	{
		if (CornerTrees[i] != NULL && CornerTrees[i]->IsAvailable())
		{
			CornerTrees[i]->ToBeDeleted(false);
			CornerTrees[i] = NULL;
		}
		if (SideLanterns[i] != NULL && SideLanterns[i]->IsAvailable())
		{
			SideLanterns[i]->ToBeDeleted(false);
			SideLanterns[i] = NULL;
		}
	}
	for (i = 0; i < PUZZLE_TREE_GRID_SIZE; i++)
	{
		for (j = 0; j < PUZZLE_TREE_GRID_SIZE; j++)
		{
			if (Trees[i][j] != NULL)
			{
				Trees[i][j]->ToBeDeleted(false);
				Trees[i][j] = NULL;
			}
		}
	}
	if (Walker != NULL)
	{
		Walker->ToBeDeleted(false);
		Walker = NULL;
	}
	if (Goal != NULL)
	{
		Goal->ToBeDeleted(false);
		Goal = NULL;
	}
	if (TiltGoal != NULL)
	{
		TiltGoal->ToBeDeleted(false);
		TiltGoal = NULL;
	}
	if (GameType != SCRIPT_PUZZLE_GAME_TYPE_TOTEM_3)
	{
		for (i = 0; i < PUZZLE_FENCE_GRID_SIZE; i++)
		{
			for (j = 0; j < PUZZLE_FENCE_GRID_SIZE; j++)
			{
				if (VerticalFences[i][j] != NULL)
				{
					VerticalFences[i][j]->ToBeDeleted(false);
					VerticalFences[i][j] = NULL;
				}
				if (HorizontalFences[i][j] != NULL)
				{
					HorizontalFences[i][j]->ToBeDeleted(false);
					HorizontalFences[i][j] = NULL;
				}
			}
		}
		for (i = 0; i < PUZZLE_TOTEM_COUNT; i++)
		{
			if (Totems[i] != NULL)
			{
				Totems[i]->ToBeDeleted(false);
				Totems[i] = NULL;
			}
		}
	}
	for (i = 0; i < PUZZLE_HANOI_PEG_COUNT; i++)
	{
		if (Pegs[i] != NULL)
		{
			Pegs[i]->ToBeDeleted(false);
			Pegs[i] = NULL;
		}
	}
	for (i = 0; i < PUZZLE_HANOI_BLOCK_COUNT; i++)
	{
		if (Blocks[i] != NULL)
		{
			Blocks[i]->ToBeDeleted(false);
			Blocks[i] = NULL;
		}
	}
	for (i = 0; i < PUZZLE_LION_SHEEP_ARMY_SIZE; i++)
	{
		if (Lions[i] != NULL)
		{
			Lions[i]->ToBeDeleted(false);
			Lions[i] = NULL;
		}
	}
	for (i = 0; i < PUZZLE_LION_SHEEP_ARMY_SIZE; i++)
	{
		if (Sheep[i] != NULL)
		{
			Sheep[i]->ToBeDeleted(false);
			Sheep[i] = NULL;
		}
	}
	for (i = 0; i < PUZZLE_IMMERSION2_SLOT_COUNT; i++)
	{
		if (Immersion2Slots[i] != NULL)
		{
			Immersion2Slots[i]->ToBeDeleted(false);
			Immersion2Slots[i] = NULL;
		}
	}
	Complete = true;
	if (FishChallenge != NULL)
	{
		delete FishChallenge;
		FishChallenge = NULL;
	}
	if (FishRush2 != NULL)
	{
		delete FishRush2;
		FishRush2 = NULL;
	}
	if (FishRush1 != NULL)
	{
		delete FishRush1;
		FishRush1 = NULL;
	}
	ToBeDeleted(delete_now);
}

void RecreateTotem(PuzzleTotem*& totem)
{
	MapCoords pos = totem->Pos;
	pos.SetAltitude(0.0f);
	PuzzleTotem* newTotem = PuzzleTotem::Create(pos, totem->GetInfo(), NULL, 0.0f, PuzzleGame::TotemScale, 1.0f, false);
	newTotem->MaxHeight = totem->MaxHeight;
	newTotem->ActualHeight = totem->ActualHeight;
	totem = newTotem;
	newTotem->Flags |= GAME_THING_WITH_POS_FLAG_IMMOVABLE;
	newTotem->SetControlledByScript(true);
}

MapCoords PuzzleGame::GetPosForObject(int x, int y)
{
	MapCoords pos = Pos;
	pos.x += ScaledCos * x + ScaledSin * y;
	pos.z += ScaledCos * y - ScaledSin * x;
	return pos;
}

int PuzzleGame::GetGridSize()
{
	switch (GameType)
	{
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS1:
	case SCRIPT_PUZZLE_GAME_TYPE_TILT1:
	case SCRIPT_PUZZLE_GAME_TYPE_LIONSHEEP:
		return PUZZLE_SMALL_GRID_SIZE;
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS2:
	case SCRIPT_PUZZLE_GAME_TYPE_TILT2:
		return PUZZLE_LARGE_GRID_SIZE;
	}
	return 0;
}

uint32_t PuzzleGame::GetPuzzleGameStatus()
{
	if (!IsComplete())
	{
		return GameBegun ? SCRIPT_PUZZLE_GAME_STATUS_GAME_IN_PROGRESS : SCRIPT_PUZZLE_GAME_STATUS_GAME_NOT_YET_BEGUN;
	}
	switch (GameType)
	{
	case SCRIPT_PUZZLE_GAME_TYPE_IMMERSION:
		return ImmersionStatus;
	case SCRIPT_PUZZLE_GAME_TYPE_LIONSHEEP:
		if (Way == PUZZLE_WAY_EVIL)
		{
			return SCRIPT_PUZZLE_GAME_STATUS_WON_EVILWAY;
		}
		if (Way == PUZZLE_WAY_GOOD)
		{
			return SCRIPT_PUZZLE_GAME_STATUS_WON_GOODWAY;
		}
		break;
	}
	return SCRIPT_PUZZLE_GAME_STATUS_WON;
}

IMMERSION_EFFECT_TYPE PuzzleMobileObject::GetImmersionTexture()
{
	static uint32_t gainAndFrequency[PUZZLE_IMMERSION_TEXTURE_COUNT][2] = {
		{742, 5000}, //
		{65, 9000},  //
		{50, 6000},  //
		{50, 10000}, //
		{13, 5000},  //
		{340, 5000}, //
		{17, 8000},  //
		{18, 8000},  //
		{13, 10000}, //
		{20, 5000},  //
		{20, 5000},  //
		{20, 5000},  //
		{20, 5000},  //
		{20, 5000},  //
		{20, 5000},  //
		{20, 5000},  //
		{20, 5000},  //
		{20, 5000},  //
	};
	if (ImmersionTexture < PUZZLE_IMMERSION_TEXTURE_COUNT)
	{
		GGame::g_game->MyInterface()->SetImmersionGainAndFrequency(IMMERSION_EFFECT_TYPE_MUSHROOM_CHALLENGE,
		                                                           gainAndFrequency[ImmersionTexture][0],
		                                                           gainAndFrequency[ImmersionTexture][1]);
		return IMMERSION_EFFECT_TYPE_MUSHROOM_CHALLENGE;
	}
	return IMMERSION_EFFECT_TYPE_NONE;
}

void PuzzleGame::TogglePt(int x, int z)
{
	if (x > -1 && x < PUZZLE_TREE_GRID_SIZE && z > -1 && z < PUZZLE_TREE_GRID_SIZE)
	{
		TreeStates[x][z]++;
		if (Trees[x][z] != NULL)
		{
			GoolooGooloo(Trees[x][z]);
			Trees[x][z]->ToBeDeleted(false);
		}
		Trees[x][z] = CreateTreeForPos(x, z);
		Trees[x][z]->SetControlledByScript(true);
	}
}

int PuzzleGame::GetTreeInfoForState(int state)
{
	switch (state % ((GameType != SCRIPT_PUZZLE_GAME_TYPE_TREE_1) + 2))
	{
	case 0:
		return TREE_INFO_CONIFER;
	case 1:
		return TREE_INFO_OAK;
	case 2:
		return TREE_INFO_BIRCH;
	}
	return TREE_INFO_BEECH;
}

float PuzzleGame::GetTreeTargetScaleForState(int state)
{
	switch (state % ((GameType != SCRIPT_PUZZLE_GAME_TYPE_TREE_1) + 2))
	{
	case 0:
		return 1.0f;
	case 1:
		return 1.0f;
	case 2:
		return 1.0f;
	}
	return 0.0f;
}

Tree* PuzzleGame::CreateTreeForPos(int x, int z)
{
	MapCoords        pos = GetPosForObject(x, z);
	const GTreeInfo* info = &GTreeInfo::Infos[GetTreeInfoForState(TreeStates[x][z])];
	return Tree::Create(pos, info, NULL, GetTreeTargetScaleForState(TreeStates[x][z]), 0.0f, 0.1f);
}

void PuzzleGame::ChangePt(int x, int z)
{
	TogglePt(x + 1, z);
	TogglePt(x - 1, z);
	TogglePt(x, z + 1);
	TogglePt(x, z - 1);
	TogglePt(x, z);
}

void PuzzleGame::InitTrees()
{
	int i;
	int j;

	for (i = 0; i < PUZZLE_TREE_GRID_SIZE; i++)
	{
		for (j = 0; j < PUZZLE_TREE_GRID_SIZE; j++)
		{
			TreeStates[i][j] = 0;
		}
	}
	for (i = 0; i < PUZZLE_TREE_GRID_SIZE; i++)
	{
		for (j = 0; j < PUZZLE_TREE_GRID_SIZE; j++)
		{
			Trees[i][j] = CreateTreeForPos(i, j);
			Trees[i][j]->SetControlledByScript(true);
		}
	}
	for (i = 0; i < PUZZLE_TREE_SHUFFLE_COUNT; i++)
	{
		ChangePt(GAME_RAND(1675, PUZZLE_TREE_GRID_SIZE), GAME_RAND(1675, PUZZLE_TREE_GRID_SIZE));
	}
	SideLanterns[0] =
		GStreetLantern::Create(GetPosForObject(-1, -1), &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_STREET_LANTERN]);
	SideLanterns[1] = GStreetLantern::Create(GetPosForObject(-1, PUZZLE_TREE_GRID_SIZE),
	                                         &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_STREET_LANTERN]);
	SideLanterns[2] = GStreetLantern::Create(GetPosForObject(PUZZLE_TREE_GRID_SIZE, -1),
	                                         &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_STREET_LANTERN]);
	SideLanterns[3] = GStreetLantern::Create(GetPosForObject(PUZZLE_TREE_GRID_SIZE, PUZZLE_TREE_GRID_SIZE),
	                                         &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_STREET_LANTERN]);
	Flock* flock =
		NEW(1688) Flock(GetPosForObject(1, 1), (const GFlockInfo*)&GContainerInfo::Definitions[CONTAINER_INFO_FLOCK],
	                    GGame::g_game->GetNeutralPlayer(), FLOCK_MAGIC);
	flock->DomainRadius = PUZZLE_TREE_FLOCK_DOMAIN_RADIUS;
	flock->FlockDistance = PUZZLE_TREE_FLOCK_DISTANCE;
	for (i = 0; i < PUZZLE_TREE_GRID_SIZE; i++)
	{
		for (j = 0; j < PUZZLE_TREE_GRID_SIZE; j++)
		{
			Mists[i][j] = Mist::Create(GetPosForObject(i, j), 1.0f, 59, 139, 101, 20, 4.0f);
			Animals[i][j] = Animal::CreateFromType(GetPosForObject(1, 1), &GAnimalInfo::Infos[ANIMAL_INFO_BAT], NULL,
			                                       flock, PUZZLE_TREE_ANIMAL_AGE);
			Animals[i][j]->SetTopState(ANIMAL_STATE_DECIDE_WHAT_TO_DO);
		}
	}
}

MobileStatic* PuzzleGame::CreateFenceForPos(int x, int z, bool32_t vertical)
{
	MobileStatic* fence;
	if (vertical)
	{
		fence = MobileStatic::Create(GetPosForObject(x * 2, z * 2 + 1),
		                             &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_CELT_FENCE_SHORT], NULL, NULL, 0.0f,
		                             YAngle * PI_F / 512.0 + HALF_PI_F, 0.0f, Scale);
	}
	else
	{
		fence = MobileStatic::Create(GetPosForObject(x * 2 + 1, z * 2),
		                             &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_CELT_FENCE_SHORT], NULL, NULL, 0.0f,
		                             YAngle * PI_F / 512.0, 0.0f, Scale);
	}
	fence->SetIndestructable(true);
	return fence;
}

void PuzzleGame::InitLionSheep()
{
	int i;
	int j;

	ScaledSin /= PUZZLE_LION_SHEEP_SCALE_DIVISOR;
	ScaledCos /= PUZZLE_LION_SHEEP_SCALE_DIVISOR;
	for (i = 0; i < GetGridSize() + 1; i++)
	{
		for (j = 0; j < GetGridSize() + 1; j++)
		{
			if (j != GetGridSize())
			{
				VerticalFences[i][j] = CreateFenceForPos(i, j, true);
			}
			if (i != GetGridSize())
			{
				HorizontalFences[i][j] = CreateFenceForPos(i, j, false);
			}
		}
	}
	for (i = 0; i < GetGridSize(); i++)
	{
		SheepArmyPosition[i] = 0;
		LionArmyPosition[i] = 0;
	}
	for (i = 0; i < GetGridSize(); i++)
	{
		CreateLion(i);
		CreateSheep(i);
	}
}

MapCoords PuzzleGame::GetLionArmyPosition(int index)
{
	return GetPosForObject(index * 2 + 1, LionArmyPosition[index] * 2 + 1);
}

MapCoords PuzzleGame::GetSheepArmyPosition(int index)
{
	return GetPosForObject(index * 2 + 1, (GetGridSize() - SheepArmyPosition[index]) * 2 - 1);
}

void PuzzleGame::CreateSheep(int index)
{
	if (Sheep[index] != NULL && Sheep[index]->IsAvailable())
	{
		GoolooGooloo(Sheep[index]);
		Sheep[index]->ToBeDeleted(false);
	}
	PuzzleSheep* sheep = NEW(2912) PuzzleSheep(
		GetSheepArmyPosition(index), &GAnimalInfo::GetInfo()[ANIMAL_INFO_PUZZLE_SHEEP], PUZZLE_LION_SHEEP_AGE);
	if (sheep != NULL)
	{
		sheep->CallVirtualFunctionsForCreation(GetSheepArmyPosition(index));
	}
	sheep->SetIndestructable(true);
	Sheep[index] = sheep;
}

void PuzzleGame::CreateLion(int index)
{
	if (Lions[index] != NULL && Lions[index]->IsAvailable())
	{
		GoolooGooloo(Lions[index]);
		Lions[index]->ToBeDeleted(false);
	}
	PuzzleLion* lion = NEW(2928)
		PuzzleLion(GetLionArmyPosition(index), &GAnimalInfo::GetInfo()[ANIMAL_INFO_PUZZLE_WOLF], PUZZLE_LION_SHEEP_AGE);
	if (lion != NULL)
	{
		lion->CallVirtualFunctionsForCreation(GetLionArmyPosition(index));
	}
	lion->SetIndestructable(true);
	Lions[index] = lion;
}

bool32_t PuzzleVillager::DecideWhatToDo()
{
	return true;
}

bool32_t PuzzleVillager::AttackAllowedForChessGame(long x, long z)
{
	return false;
}

bool32_t PuzzleVillager::MoveAllowedForChessGame(long x, long z)
{
	return false;
}

void PuzzleLion::AddToBoxPositionForChessGame(long x, long z)
{
	BoxX += x;
	BoxZ += z;
}

void PuzzleHorse::AddToBoxPositionForChessGame(long x, long z)
{
	BoxX += x;
	BoxZ += z;
}

void PuzzleTortoise::AddToBoxPositionForChessGame(long x, long z)
{
	BoxX += x;
	BoxZ += z;
}

void PuzzleCow::AddToBoxPositionForChessGame(long x, long z)
{
	BoxX += x;
	BoxZ += z;
}

void PuzzlePig::AddToBoxPositionForChessGame(long x, long z)
{
	BoxX += x;
	BoxZ += z;
}

bool32_t PuzzleLion::DecideWhatToDo()
{
	return true;
}

char* PuzzleHorse::GetDebugText()
{
	return "PuzzleLion: ";
}

char* PuzzleTortoise::GetDebugText()
{
	return "PuzzleSheep: ";
}

char* PuzzleCow::GetDebugText()
{
	return "PuzzleSheep: ";
}

char* PuzzlePig::GetDebugText()
{
	return "PuzzleSheep: ";
}

bool32_t PuzzleCow::CanBeFrighteningToCreature(Creature* creature)
{
	return false;
}

bool32_t PuzzleCow::CanBecomeAPhysicsObject()
{
	return false;
}

bool32_t PuzzleCow::DecideWhatToDo()
{
	return true;
}

bool32_t PuzzleHorse::CanBecomeAPhysicsObject()
{
	return false;
}

bool32_t PuzzlePig::CanBecomeAPhysicsObject()
{
	return false;
}

bool32_t PuzzleTortoise::CanBecomeAPhysicsObject()
{
	return false;
}

bool32_t PuzzleTortoise::DecideWhatToDo()
{
	return true;
}

bool32_t PuzzleHorse::DecideWhatToDo()
{
	return true;
}

bool32_t PuzzlePig::DecideWhatToDo()
{
	return true;
}

const char* ChessGamePuzzle::GetText()
{
	return "ChessGamePuzzle";
}

void ChessGamePuzzle::ToBeDeleted(bool32_t delete_now)
{
	GameThingWithPos::ToBeDeleted(delete_now);
}

void ChessPiece::ToBeDeleted(bool32_t delete_now)
{
	Object::ToBeDeleted(false);
}

void ChessPiece::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::CallVirtualFunctionsForCreation(coords);
}

uint32_t ChessPiece::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	return 1;
}

bool32_t PuzzleTotem::NetworkFriendlyEndLockedSelect(GInterfaceStatus*)
{
	return true;
}

bool32_t PuzzleTotem::Load(GameOSFile& file)
{
	if (Totem::Load(file))
	{
		file.ReadIt(MaxHeight);
		file.ReadIt(ActualHeight);
		return true;
	}
	return false;
}

bool32_t PuzzleTotem::Save(GameOSFile& file)
{
	if (Totem::Save(file))
	{
		file.WriteIt(MaxHeight);
		file.WriteIt(ActualHeight);
		return true;
	}
	return false;
}

void PuzzleSheep::AddToBoxPositionForChessGame(long x, long z)
{
	BoxX += x;
	BoxZ += z;
}

bool32_t PuzzleSheep::DecideWhatToDo()
{
	return true;
}

uint32_t PieceCow::ProcessNeeds()
{
	return 0;
}

uint32_t PieceCow::CheckNeeds()
{
	return 0;
}

bool32_t PuzzleGrain::Load(GameOSFile& file)
{
	if (PileFood::Load(file))
	{
		file.ReadIt(field_0xbc);
		return true;
	}
	return false;
}

bool32_t PuzzleGrain::Save(GameOSFile& file)
{
	if (PileFood::Save(file))
	{
		file.WriteIt(field_0xbc);
		return true;
	}
	return false;
}

bool32_t PuzzleMobileObject::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadIt(ImmersionTexture);
		return true;
	}
	return false;
}

bool32_t PuzzleMobileObject::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WriteIt(ImmersionTexture);
		return true;
	}
	return false;
}

bool32_t PuzzleLion::AttackAllowedForChessGame(long x, long z)
{
	return MoveAllowedForChessGame(x, z);
}

bool32_t PuzzleHorse::AttackAllowedForChessGame(long x, long z)
{
	return MoveAllowedForChessGame(x, z);
}

bool32_t PuzzleTortoise::AttackAllowedForChessGame(long x, long z)
{
	return MoveAllowedForChessGame(x, z);
}

bool32_t PuzzleCow::AttackAllowedForChessGame(long x, long z)
{
	return MoveAllowedForChessGame(x, z);
}

bool32_t PuzzlePig::AttackAllowedForChessGame(long x, long z)
{
	return MoveAllowedForChessGame(x, z);
}

bool32_t PuzzleHorse::MoveAllowedForChessGame(long x, long z)
{
	if (abs(BoxX - x) == 2)
	{
		if (abs(BoxZ - z) == 1)
		{
			return true;
		}
	}
	else if (abs(BoxX - x) == 1 && abs(BoxZ - z) == 2)
	{
		return true;
	}
	return false;
}

bool32_t PuzzlePig::MoveAllowedForChessGame(long x, long z)
{
	if (abs(BoxX - x) <= 1 && abs(BoxZ - z) <= 1)
	{
		return true;
	}
	return false;
}

Chess::Chess() {}

Living* Chess::GetPionAtPosition(long x, long z)
{
	LHLinkedNode<Living*>* node;

	for (node = Pions[0].GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->GetBoxXForChessGame() == x && node->payload->GetBoxZForChessGame() == z)
		{
			return node->payload;
		}
	}
	for (node = Pions[1].GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->GetBoxXForChessGame() == x && node->payload->GetBoxZForChessGame() == z)
		{
			return node->payload;
		}
	}
	return NULL;
}

bool32_t PuzzleSheep::AttackAllowedForChessGame(long x, long z)
{
	if (BoxX == x)
	{
		return false;
	}
	return BoxZ - z == Team * 2 - 1;
}

bool32_t PuzzleSheep::MoveAllowedForChessGame(long x, long z)
{
	if (BoxX != x)
	{
		return false;
	}
	if ((BoxZ == CHESS_PION_START_ROW || BoxZ == CHESS_BOARD_SIZE - 1 - CHESS_PION_START_ROW) &&
	    BoxZ - z == Team * 4 - 2 && Chess::GetPionAtPosition(x, z + Team * 2 - 1) == NULL)
	{
		return true;
	}
	return BoxZ - z == Team * 2 - 1;
}

bool32_t PuzzleLion::MoveAllowedForChessGame(long x, long z)
{
	if (BoxX != x && BoxZ != z)
	{
		return false;
	}
	long posZ = BoxZ;
	long posX = BoxX;
	long stepX = 0;
	long stepZ = 0;
	if (posX - x > 0)
	{
		stepX = -1;
	}
	else if (posX - x < 0)
	{
		stepX = 1;
	}
	if (posZ - z > 0)
	{
		stepZ = -1;
	}
	else if (posZ - z < 0)
	{
		stepZ = 1;
	}
	for (posX += stepX, posZ += stepZ; posX != x || posZ != z; posX += stepX, posZ += stepZ)
	{
		if (Chess::GetPionAtPosition(posX, posZ) != NULL)
		{
			return false;
		}
	}
	return true;
}

bool32_t PuzzleTortoise::MoveAllowedForChessGame(long x, long z)
{
	if (BoxX != x && BoxZ != z && abs(BoxX - x) != abs(BoxZ - z))
	{
		return false;
	}
	long posX = BoxX;
	long posZ = BoxZ;
	long stepX = 0;
	long stepZ = 0;
	if (posX - x > 0)
	{
		stepX = -1;
	}
	else if (posX - x < 0)
	{
		stepX = 1;
	}
	if (posZ - z > 0)
	{
		stepZ = -1;
	}
	else if (posZ - z < 0)
	{
		stepZ = 1;
	}
	for (posX += stepX, posZ += stepZ; posX != x || posZ != z; posX += stepX, posZ += stepZ)
	{
		if (Chess::GetPionAtPosition(posX, posZ) != NULL)
		{
			return false;
		}
	}
	return true;
}

bool32_t PuzzleCow::MoveAllowedForChessGame(long x, long z)
{
	if (BoxX == x || BoxZ == z)
	{
		return false;
	}
	long posX = BoxX;
	long posZ = BoxZ;
	long dx = posX - x;
	long dz = posZ - z;
	if (abs(dx) != abs(dz))
	{
		return false;
	}
	long stepX = 0;
	long stepZ = 0;
	if (dx > 0)
	{
		stepX = -1;
	}
	else if (dx < 0)
	{
		stepX = 1;
	}
	if (dz > 0)
	{
		stepZ = -1;
	}
	else if (dz < 0)
	{
		stepZ = 1;
	}
	for (posX += stepX, posZ += stepZ; posX != x || posZ != z; posX += stepX, posZ += stepZ)
	{
		if (Chess::GetPionAtPosition(posX, posZ) != NULL)
		{
			return false;
		}
	}
	return true;
}

bool32_t PuzzleTotem::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	return IsFunctional() != false;
}

uint32_t PuzzleTotem::InterfaceValidToTap(GInterfaceStatus* status)
{
	return MaxHeight == -1;
}

uint32_t PuzzleTotem::InterfaceTap(GInterfaceStatus* status)
{
	if (MaxHeight == -1)
	{
		ActualHeight = -1;
	}
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = LH_SAMPLE_G_ACKNOWLEDGECOMMAND;
	options.AttachedObject = NULL;
	options.Positional = false;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	return true;
}

void PuzzleTotem::SetWorshipPercentage(float percentage)
{
	int32_t maxHeight = MaxHeight;
	if (maxHeight == -1)
	{
		ActualHeight = maxHeight;
		return;
	}
	ActualHeight = (int32_t)(maxHeight * percentage);
	if (ActualHeight > maxHeight)
	{
		ActualHeight = maxHeight;
	}
}

void PuzzleTotem::SetActualHeight(float height)
{
	if (height < MaxHeight)
	{
		ActualHeight = (int32_t)height;
	}
	else
	{
		ActualHeight = MaxHeight;
	}
}

void PuzzleTotem::SetMaxHeight(float height)
{
	MaxHeight = (int32_t)height;
	SetHeight(ActualHeight);
}

bool32_t PuzzleTotem::NetworkFriendlyStartLockedSelect(GInterfaceStatus* status)
{
	InteractPos = Pos;
	LastInteractAltitude = InteractHeightOffset = InteractPos.Altitude() - InteractBasePos.Altitude();
	return true;
}

bool32_t PuzzleTotem::NetworkUnfriendlyStartLockedSelect()
{
	InteractPos = Pos;
	LastInteractAltitude = InteractHeightOffset = InteractPos.Altitude() - InteractBasePos.Altitude();
	return true;
}

bool32_t PuzzleTotem::NetworkUnfriendlyEndLockedSelect()
{
	if (MaxHeight == -1)
	{
		ActualHeight = -1;
		return true;
	}
	GGame::g_game->SetPacket(PACKET_TYPE_MOVE_TOTEM, GetIndexOffset(), InteractPos);
	return true;
}

void PuzzleGame::InitTotem()
{
	int i;

	for (i = 0; i < PUZZLE_TOTEM_COUNT; i++)
	{
		TotemHeights[i] = PUZZLE_TOTEM_GOAL_HEIGHT;
	}
	TotemHeights[0] = 0;
	TotemHeights[1] = 0;
	TotemHeights[2] = 0;
	TotemHeights[3] = 0;
	TotemHeights[4] = 0;
	TotemHeights[5] = 0;
	if (GameType == SCRIPT_PUZZLE_GAME_TYPE_TOTEM_1 || GameType == SCRIPT_PUZZLE_GAME_TYPE_TOTEM_2)
	{
		for (i = 0; i < PUZZLE_TOTEM_COUNT; i++)
		{
			Totems[i] = PuzzleTotem::Create(GetPosForObject(i, 0), &GAbodeInfo::GetInfo()[ABODE_INFO_JAPANESE_TOTEM],
			                                NULL, 0.0f, TotemScale, 1.0f, false);
			Totems[i]->MaxHeight = PUZZLE_TOTEM_GOAL_HEIGHT;
			Totems[i]->ActualHeight = TotemHeights[i];
			Totems[i]->Flags |= GAME_THING_WITH_POS_FLAG_IMMOVABLE;
		}
	}
	else
	{
		for (i = 0; i < PUZZLE_TOTEM_COUNT; i++)
		{
			MapCoords pos = Pos;
			pos.x += (int)(LHSinTable[i * 0x400 / ARRAY_SIZE(Totems)] * Scale * 2);
			pos.z += (int)(LHSinTable[i * 0x400 / ARRAY_SIZE(Totems) + LH_SIN_TABLE_COSINE_OFFSET] * Scale * 2);
			Totems[i] = PuzzleTotem::Create(pos, &GAbodeInfo::GetInfo()[ABODE_INFO_JAPANESE_TOTEM], NULL, 0.0f,
			                                TotemScale, 1.0f, false);
			Totems[i]->MaxHeight = PUZZLE_TOTEM_GOAL_HEIGHT;
			Totems[i]->ActualHeight = TotemHeights[i];
			Totems[i]->Flags |= GAME_THING_WITH_POS_FLAG_IMMOVABLE;
			LHPoint delta = pos.GetLHPoint() - GetPosForObject(0, 0).GetLHPoint();
			Totems[i]->SetYAngle((float)atan2(delta.z, delta.x) - HALF_PI_F);
		}
	}
}

bool32_t PuzzleTotem::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info)
{
	if (MaxHeight == -1)
	{
		ActualHeight = -1;
		return true;
	}
	if (Flags & GAME_THING_WITH_POS_FLAG_INTERACTING)
	{
		static float heightChangeScale = 1.5f;
		InteractHeightOffset += info->HeightChange / heightChangeScale;
		float range = GetTotemRange();
		if (InteractHeightOffset < -range)
		{
			InteractHeightOffset = -range;
		}
		else if (InteractHeightOffset > 0.0f)
		{
			InteractHeightOffset = 0.0f;
		}
		float   maxHeight = MaxHeight;
		int32_t height = (int32_t)((range - (float)fabs(InteractHeightOffset)) / range * maxHeight);
		if (height > MaxHeight)
		{
			height = MaxHeight;
		}
		float altitude = range * -(1.0f - height / maxHeight);
		InteractPos.altitude = InteractBasePos.Altitude() + altitude;
		if (LastInteractAltitude != altitude)
		{
			LastInteractAltitude = altitude;
			GGame::g_game->SetPacket(PACKET_TYPE_MOVE_TOTEM, GetIndexOffset(), InteractPos);
		}
	}
	return true;
}

float PuzzleTotem::GetWorshipPercentage()
{
	int32_t maxHeight = MaxHeight;
	if (maxHeight == -1)
	{
		return 1.0f;
	}
	if (HeightBlendCountdown != 0)
	{
		HeightBlendCountdown--;
		return ((PUZZLE_TOTEM_HEIGHT_BLEND_TICKS - HeightBlendCountdown) * ActualHeight +
		        (float)PreviousHeight * HeightBlendCountdown) /
		       PUZZLE_TOTEM_HEIGHT_BLEND_TICKS / maxHeight;
	}
	return (float)ActualHeight / maxHeight;
}

PuzzleTotem* PuzzleTotem::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
                                 float scale, float percent_built, bool32_t under_construction)
{
	PuzzleTotem* totem = NEW(2016) PuzzleTotem(coords, info, town, y_angle, scale, percent_built, under_construction);
	if (totem != NULL)
	{
		totem->CallVirtualFunctionsForCreation(coords);
		return totem;
	}
	return NULL;
}

bool32_t HanoiBlock::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadIt(RestPos);
		file.ReadPtr((GameThing**)&BlockAbove);
		file.ReadPtr((GameThing**)&BlockBelow);
		file.ReadPtr((GameThing**)&Puzzle);
		return true;
	}
	return false;
}

bool32_t HanoiBlock::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WriteIt(RestPos);
		file.WritePtr(BlockAbove);
		file.WritePtr(BlockBelow);
		file.WritePtr(Puzzle);
		return true;
	}
	return false;
}

bool32_t HanoiBlock::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	if (BlockBelow != NULL)
	{
		BlockBelow->BlockAbove = NULL;
	}
	BlockAbove = NULL;
	BlockBelow = NULL;
	if (GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_PART1)
	{
		GScript::SaySoundEffect(GRand::LocalRand(HANOI_PICK_UP_SAY_COUNT) + HELP_TEXT_BEACH_PUZZLE_09, false, false,
		                        NULL);
	}
	return true;
}

bool32_t HanoiBlock::IsCannotBePickedUp() const
{
	if (GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_BASE || BlockAbove != NULL || Puzzle == NULL ||
	    Puzzle->HanoiStableCount < HANOI_STABLE_TICKS)
	{
		return true;
	}
	return GameThingWithPos::IsCannotBePickedUp();
}

void PuzzleGame::CreatePion(char team, long x, long z, char type)
{
	int      gridX = x * 2 + 1;
	int      gridZ = z * 2 + 1;
	uint16_t angles[2] = {0x200, 0x600};
	switch (type)
	{
	case CHESS_PIECE_TYPE_PION: {
		PuzzleSheep* sheep = NEW(3718) PuzzleSheep(GetPosForObject(gridX, gridZ),
		                                           &GAnimalInfo::GetInfo()[ANIMAL_INFO_PUZZLE_SHEEP], CHESS_PIECE_AGE);
		sheep->CallVirtualFunctionsForCreation(GetPosForObject(gridX, gridZ));
		sheep->BoxX = gridX / 2;
		sheep->BoxZ = gridZ / 2;
		sheep->Team = team;
		sheep->SetIndestructable(true);
		sheep->SetGameAngle(angles[team]);
		Chess::Pions[team].Add(sheep);
		break;
	}
	case CHESS_PIECE_TYPE_TOWER: {
		PuzzleLion* lion = NEW(3728) PuzzleLion(GetPosForObject(gridX, gridZ),
		                                        &GAnimalInfo::GetInfo()[ANIMAL_INFO_PUZZLE_LION], CHESS_PIECE_AGE);
		lion->CallVirtualFunctionsForCreation(GetPosForObject(gridX, gridZ));
		lion->SetIndestructable(true);
		lion->BoxX = gridX / 2;
		lion->BoxZ = gridZ / 2;
		lion->Team = team;
		lion->SetGameAngle(angles[team]);
		Chess::Pions[team].Add(lion);
		break;
	}
	case CHESS_PIECE_TYPE_KNIGHT: {
		PuzzleHorse* horse = NEW(3738)
			PuzzleHorse(GetPosForObject(gridX, gridZ), &GAnimalInfo::GetInfo()[ANIMAL_INFO_HORSE], CHESS_PIECE_AGE);
		horse->CallVirtualFunctionsForCreation(GetPosForObject(gridX, gridZ));
		horse->SetIndestructable(true);
		horse->BoxX = gridX / 2;
		horse->BoxZ = gridZ / 2;
		horse->Team = team;
		horse->SetGameAngle(angles[team]);
		Chess::Pions[team].Add(horse);
		break;
	}
	case CHESS_PIECE_TYPE_MAD: {
		PuzzleCow* cow = NEW(3748)
			PuzzleCow(GetPosForObject(gridX, gridZ), &GAnimalInfo::GetInfo()[ANIMAL_INFO_COW], CHESS_PIECE_AGE);
		cow->CallVirtualFunctionsForCreation(GetPosForObject(gridX, gridZ));
		cow->SetIndestructable(true);
		cow->BoxX = gridX / 2;
		cow->BoxZ = gridZ / 2;
		cow->Team = team;
		cow->SetGameAngle(angles[team]);
		Chess::Pions[team].Add(cow);
		break;
	}
	case CHESS_PIECE_TYPE_QUEEN: {
		PuzzleTortoise* tortoise = NEW(3758) PuzzleTortoise(
			GetPosForObject(gridX, gridZ), &GAnimalInfo::GetInfo()[ANIMAL_INFO_TORTOISE], CHESS_PIECE_AGE);
		tortoise->CallVirtualFunctionsForCreation(GetPosForObject(gridX, gridZ));
		tortoise->SetIndestructable(true);
		tortoise->BoxX = gridX / 2;
		tortoise->BoxZ = gridZ / 2;
		tortoise->Team = team;
		tortoise->SetScale(CHESS_PIECE_SCALE);
		tortoise->SetGameAngle(angles[team]);
		Chess::Pions[team].Add(tortoise);
		break;
	}
	case CHESS_PIECE_TYPE_KING: {
		PuzzlePig* pig = NEW(3769)
			PuzzlePig(GetPosForObject(gridX, gridZ), &GAnimalInfo::GetInfo()[ANIMAL_INFO_PIG], CHESS_PIECE_AGE);
		pig->CallVirtualFunctionsForCreation(GetPosForObject(gridX, gridZ));
		pig->SetIndestructable(true);
		pig->BoxX = gridX / 2;
		pig->BoxZ = gridZ / 2;
		pig->Team = team;
		pig->SetGameAngle(angles[team]);
		Chess::Pions[team].Add(pig);
		break;
	}
	}
}

ChessGamePuzzle::ChessGamePuzzle() {}

ChessGamePuzzle* ChessGamePuzzle::Create(const MapCoords& coords)
{
	ChessGamePuzzle* game = NEW(4124) ChessGamePuzzle();
	game->CallVirtualFunctionsForCreation(coords);
	return game;
}

void ChessGamePuzzle::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	for (uint32_t z = 0; z < CHESS_BOARD_SIZE; z++)
	{
		for (uint32_t x = 0; x < CHESS_BOARD_SIZE; x++)
		{
			Board[x][z] = NULL;
			if (z == CHESS_PION_START_ROW)
			{
				Board[x][z] = ChessPiece::Create(coords, 0, CHESS_PIECE_TYPE_PION);
			}
			else if (z == CHESS_BOARD_SIZE - 1 - CHESS_PION_START_ROW)
			{
				Board[x][z] = ChessPiece::Create(coords, 1, CHESS_PIECE_TYPE_PION);
			}
			else if (z == 0 || z == CHESS_BOARD_SIZE - 1)
			{
				uint8_t team;
				if (z == 0)
				{
					team = 0;
				}
				else
				{
					team = 1;
				}
				switch (x)
				{
				case 0:
				case 7:
					Board[x][z] = ChessPiece::Create(coords, team, CHESS_PIECE_TYPE_TOWER);
					break;
				case 1:
				case 6:
					Board[x][z] = ChessPiece::Create(coords, team, CHESS_PIECE_TYPE_KNIGHT);
					break;
				case 2:
				case 5:
					Board[x][z] = ChessPiece::Create(coords, team, CHESS_PIECE_TYPE_MAD);
					break;
				case 3:
					Board[x][z] = ChessPiece::Create(coords, team, CHESS_PIECE_TYPE_QUEEN);
					break;
				case 4:
					Board[x][z] = ChessPiece::Create(coords, team, CHESS_PIECE_TYPE_KING);
					break;
				}
			}
		}
	}
}

ChessPiece* ChessPiece::Create(const MapCoords& coords, uint8_t team, uint8_t type)
{
	ChessPiece* piece;
	switch (type)
	{
	case CHESS_PIECE_TYPE_PION:
		piece = NEW(4221) ChessPion(coords, &GAnimatedStaticInfo::Infos[ANIMATED_STATIC_INFO_CHESS_PION_TEAMA + team],
		                            0.0f, 1.0f, 1.0f, false);
		break;
	case CHESS_PIECE_TYPE_TOWER:
		piece = NEW(4224) ChessTower(coords, &GAnimatedStaticInfo::Infos[ANIMATED_STATIC_INFO_CHESS_TOWER_TEAMA + team],
		                             0.0f, 1.0f, 1.0f, false);
		break;
	case CHESS_PIECE_TYPE_KNIGHT:
		piece =
			NEW(4227) ChessKnight(coords, &GAnimatedStaticInfo::Infos[ANIMATED_STATIC_INFO_CHESS_KNIGHT_TEAMA + team],
		                          0.0f, 1.0f, 1.0f, false);
		break;
	case CHESS_PIECE_TYPE_MAD:
		piece = NEW(4230) ChessMad(coords, &GAnimatedStaticInfo::Infos[ANIMATED_STATIC_INFO_CHESS_MAD_TEAMA + team],
		                           0.0f, 1.0f, 1.0f, false);
		break;
	case CHESS_PIECE_TYPE_QUEEN:
		piece = NEW(4233) ChessQueen(coords, &GAnimatedStaticInfo::Infos[ANIMATED_STATIC_INFO_CHESS_QUEEN_TEAMA + team],
		                             0.0f, 1.0f, 1.0f, false);
		break;
	case CHESS_PIECE_TYPE_KING:
		piece = NEW(4236) ChessKing(coords, &GAnimatedStaticInfo::Infos[ANIMATED_STATIC_INFO_CHESS_KING_TEAMA + team],
		                            0.0f, 1.0f, 1.0f, false);
		break;
	}
	piece->CallVirtualFunctionsForCreation(coords);
	piece->Game3dObject = Game3DObject::Create(LH3DObject::MORPHABLE);
	piece->Game3dObject->SetCastDynamicShadow(true);
	piece->Game3dObject->importance = 0.0f;
	piece->Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(piece->GetMesh()), NULL, NULL);
	return piece;
}
