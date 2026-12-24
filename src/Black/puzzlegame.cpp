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
#include "PhysicsObject.h" /* For class PhysicsObject */
#include "PotInfo.h"       /* For class GPotInfo */
#include "Rand.h"
#include "Script.h"
#include "SoundTag.h" /* For SoundTag::GetRandomSample */
#include "StreetLantern.h"
#include "Tree.h"
#include "TreeInfo.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For LHSinTable */
#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For struct LH3DMesh */
#include <Lionhead/LHLib/ver5.0/LHRand.h>          /* For LHRand */
#include <chlasm/LHEditorSample.h>                 /* For LH_EDITOR_SAMPLE_G_ROCK_V_GROUND_L_01 */
#include <chlasm/ScriptSfxEnum.h>                  /* For LH_SCRIPT_SAMPLE_WOLFPUZZLEBELL */

// BW1W120 006d7190 BW1M119 01135070
static int roundNice(float value);
// BW1W120 006dc0d0 BW1M119 inlined
static int CountBits(int value);
// BW1W120 inlined BW1M119 inlined
static inline bool CanStackOn(HanoiBlock* block, HanoiBlock* base);

float         PuzzleGame::TotemScale = 1.0f;
LH3DMapCoords PuzzleGame::AppliedMapPos;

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
			Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j] = NULL;
			Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j] = NULL;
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
				pos.AddToWholeX((int)(LHSinTable[i * GAME_ANGLE_HALF_TURN / ARRAY_SIZE(Totems)] * Scale * 2));
				pos.AddToWholeZ(
					(int)(LHSinTable[i * GAME_ANGLE_HALF_TURN / ARRAY_SIZE(Totems) + LH_SIN_TABLE_COSINE_OFFSET] *
				          Scale * 2));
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
				if (ArmyPositions[PUZZLE_ARMY_LION][i] != GetGridSize() - 2)
				{
					return false;
				}
			}
		}
		else if (Way == PUZZLE_WAY_GOOD)
		{
			for (i = 0; i < GetGridSize(); i++)
			{
				if (ArmyPositions[PUZZLE_ARMY_SHEEP][i] != GetGridSize() - 2)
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
		if (WalkState != PUZZLE_WALK_STATE_ARRIVED)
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
				if (Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j] != NULL)
				{
					Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j]->ToBeDeleted(false);
					Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j] = NULL;
				}
				if (Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j] != NULL)
				{
					Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j]->ToBeDeleted(false);
					Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j] = NULL;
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

void PuzzleGame::ToBeDeleted(bool32_t delete_now)
{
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
	if (GameType == SCRIPT_PUZZLE_GAME_TYPE_HANOI)
	{
		for (int i = 0; i < PUZZLE_HANOI_BLOCK_COUNT; i++)
		{
			if (Blocks[i] != NULL)
			{
				Blocks[i]->SetPuzzle(NULL);
			}
		}
	}
	GGame::g_game->GameLists.puzzle_game.Remove(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

void PuzzleGame::RecreateFences()
{
	for (int i = 0; i < PUZZLE_FENCE_GRID_SIZE; i++)
	{
		for (int j = 0; j < PUZZLE_FENCE_GRID_SIZE; j++)
		{
			if (Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j] != NULL)
			{
				Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j]->SetTemperature(0.0f, NULL);
				if (!Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j]->IsAvailable())
				{
					Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j] = CreateFenceForPos(i, j, true);
				}
				else if (Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j]->Pos != GetPosForObject(i * 2, j * 2 + 1))
				{
					GoolooGooloo(Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j]);
					Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j]->ToBeDeleted(false);
					Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j] = CreateFenceForPos(i, j, true);
					Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j]->Flags |=
						GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
				}
			}
			if (Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j] != NULL)
			{
				Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j]->SetTemperature(0.0f, NULL);
				if (!Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j]->IsAvailable())
				{
					Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j] = CreateFenceForPos(i, j, false);
				}
				else if (Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j]->Pos != GetPosForObject(i * 2 + 1, j * 2))
				{
					GoolooGooloo(Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j]);
					Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j]->ToBeDeleted(false);
					Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j] = CreateFenceForPos(i, j, false);
					Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j]->Flags |=
						GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
				}
			}
		}
	}
}

void PuzzleGame::RecreateHanoiBlock(HanoiBlock*& block)
{
	HanoiBlock* newBlock = HanoiBlock::Create(this, block->RestPos, block->GetInfo(), NULL, 0.0f, 1.0f);
	newBlock->BlockBelow = block->BlockBelow;
	newBlock->BlockAbove = block->BlockAbove;
	if (newBlock->BlockAbove != NULL)
	{
		newBlock->BlockAbove->BlockBelow = newBlock;
	}
	if (newBlock->BlockBelow != NULL)
	{
		newBlock->BlockBelow->BlockAbove = newBlock;
	}
	block = newBlock;
	newBlock->SetControlledByScript(true);
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_EDITOR];
	options.SampleNumber = SoundTag::GetRandomSample((LH_SAMPLE)LH_EDITOR_SAMPLE_G_ROCK_V_GROUND_L_01, 9);
	options.Follow = false;
	options.AttachedObject = NULL;
	options.Positional = false;
	GGlobal::Global.audio->PlaySoundEffect(&options);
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

inline bool CanStackOn(HanoiBlock* block, HanoiBlock* base)
{
	if (base->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_BASE)
	{
		return true;
	}
	else if (base->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_PART1)
	{
		if (block->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_BASE)
		{
			return false;
		}
		return true;
	}
	else if (base->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_PART2)
	{
		if (block->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_BASE ||
		    block->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_PART1)
		{
			return false;
		}
		return true;
	}
	else if (base->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_PART3)
	{
		if (block->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_BASE ||
		    block->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_PART1 ||
		    block->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_PART2)
		{
			return false;
		}
		return true;
	}
	else if (base->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_PART4)
	{
		if (block->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_BASE ||
		    block->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_PART1 ||
		    block->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_PART2 ||
		    block->GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_PART3)
		{
			return false;
		}
		return true;
	}
	return false;
}

void PuzzleGame::Process()
{
	int i;
	int j;

	for (i = 0; i < ARRAY_SIZE(CornerTrees); i++)
	{
		if (CornerTrees[i] != NULL && !CornerTrees[i]->IsAvailable())
		{
			CornerTrees[i] = NULL;
		}
		if (SideLanterns[i] != NULL && !SideLanterns[i]->IsAvailable())
		{
			SideLanterns[i] = NULL;
		}
	}
	if (Complete)
	{
		return;
	}
	if (IsComplete())
	{
		Complete = true;
		return;
	}
	switch (GameType)
	{
	case SCRIPT_PUZZLE_GAME_TYPE_TILT1:
	case SCRIPT_PUZZLE_GAME_TYPE_TILT2:
		RecreateFences();
		if (TiltGoal == NULL || Walker == NULL)
		{
			break;
		}
		if (!TiltGoal->IsAvailable() || !Walker->IsAvailable())
		{
			ResetToStartConfig();
		}
		if (TiltGoal->GetTopState() != VILLAGER_STATE_MOVE_TO_POS &&
		    Walker->GetTopState() != VILLAGER_STATE_MOVE_TO_POS)
		{
			if (TiltGoal->Pos != GetPosForObject(CellX * 2 + 1, CellY * 2 + 1))
			{
				TiltGoal->MoveMapObject(GetPosForObject(CellX * 2 + 1, CellY * 2 + 1));
			}
			for (i = 0; i < PUZZLE_TILT_TOTEM_COUNT - 1; i++)
			{
				if (Totems[i] != NULL && !Totems[i]->IsAvailable())
				{
					RecreateTotem(Totems[i]);
				}
				if (Totems[i]->ActualHeight != 0)
				{
					GParticleContainer::CreateSpotVisualWithSpecifiedDuration(
						Totems[i]->Pos, SPOT_VISUAL_CREATURE_TARGET, 2.0f, 3, NULL);
					LH_SamplePlayOptions options;
					options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_SCRIPT_SFX];
					options.SampleNumber = LH_SCRIPT_SAMPLE_WOLFPUZZLEBELL;
					options.Follow = false;
					LHPoint point = Totems[i]->Pos.GetLHPoint();
					options.XPos = point.x;
					options.YPos = point.y;
					options.ZPos = point.z;
					options.AttachedObject = (Base*)&Totems[i];
					options.Positional = true;
					GGlobal::Global.audio->PlaySoundEffect(&options);
					GameBegun = true;
					while (!IsBlockInDirection(TiltCellX, TiltCellY, i))
					{
						switch (i)
						{
						case PUZZLE_DIRECTION_NORTH:
							Heading = GAME_ANGLE_QUARTER_TURN;
							TiltCellY++;
							WalkState = PUZZLE_WALK_STATE_TURN;
							break;
						case PUZZLE_DIRECTION_EAST:
							Heading = 0;
							TiltCellX++;
							WalkState = PUZZLE_WALK_STATE_TURN;
							break;
						case PUZZLE_DIRECTION_SOUTH:
							Heading = GAME_ANGLE_QUARTER_TURN * 3;
							TiltCellY--;
							WalkState = PUZZLE_WALK_STATE_TURN;
							break;
						case PUZZLE_DIRECTION_WEST:
							Heading = GAME_ANGLE_HALF_TURN;
							TiltCellX--;
							WalkState = PUZZLE_WALK_STATE_TURN;
							break;
						}
					}
					break;
				}
			}
			Walker->SetTowardsAngle(Heading);
			if (Heading == Walker->GameAngle)
			{
				if (WalkState == PUZZLE_WALK_STATE_TURN)
				{
					Walker->SetSpeedInMetresPerSecond(PUZZLE_THESEUS_SPEED);
					Walker->SetupMoveToPos(GetPosForObject(TiltCellX * 2 + 1, TiltCellY * 2 + 1),
					                       ANIMAL_STATE_DECIDE_WHAT_TO_DO);
					WalkState = PUZZLE_WALK_STATE_MOVE;
				}
				else if (WalkState == PUZZLE_WALK_STATE_MOVE && Walker->AreWeThere(0.0f))
				{
					WalkState = PUZZLE_WALK_STATE_ARRIVED;
				}
			}
			if (Totems[PUZZLE_TILT_TOTEM_COUNT - 1]->ActualHeight != 0)
			{
				ResetToStartConfig();
			}
		}
		for (i = 0; i < PUZZLE_TILT_TOTEM_COUNT; i++)
		{
			Totems[i]->ActualHeight = 0;
		}
		return;
	case SCRIPT_PUZZLE_GAME_TYPE_TREE_1:
	case SCRIPT_PUZZLE_GAME_TYPE_TREE_2:
		for (i = 0; i < PUZZLE_TREE_GRID_SIZE; i++)
		{
			for (j = 0; j < PUZZLE_TREE_GRID_SIZE; j++)
			{
				if (Mists[i][j] != NULL && !Mists[i][j]->IsAvailable())
				{
					Mists[i][j] = NULL;
				}
				if (Animals[i][j] != NULL && !Animals[i][j]->IsAvailable())
				{
					Animals[i][j] = NULL;
				}
				if (Trees[i][j] != NULL)
				{
					if (!Trees[i][j]->IsAvailable() || Trees[i][j]->Pos != GetPosForObject(i, j))
					{
						GameBegun = true;
						ChangePt(i, j);
					}
					else
					{
						if (Trees[i][j]->GetScale() < Trees[i][j]->TargetScale)
						{
							Trees[i][j]->Grow(PUZZLE_TREE_GROW_AMOUNT, true, false);
						}
					}
				}
			}
		}
		return;
	case SCRIPT_PUZZLE_GAME_TYPE_HANOI: {
		bool stable = true;
		bool placed = false;
		for (i = 0; i < PUZZLE_HANOI_PEG_COUNT; i++)
		{
			if (Pegs[i] != NULL && Pegs[i]->Pos != GetPosForObject(0, i))
			{
				GoolooGooloo(Pegs[i]);
				Pegs[i]->ToBeDeleted(false);
				Pegs[i] = HanoiBlock::Create(this, GetPosForObject(0, i),
				                             &GMobileObjectInfo::GetInfo()[MOBILE_OBJECT_HANOI_PUZZLE_BASE], NULL, 0.0f,
				                             1.0f);
				Pegs[i]->SetControlledByScript(true);
			}
			if (Pegs[i] != NULL && !Pegs[i]->IsAvailable())
			{
				RecreateHanoiBlock(Pegs[i]);
			}
		}
		for (i = 0; i < PUZZLE_HANOI_BLOCK_COUNT; i++)
		{
			if (Blocks[i] != NULL && !Blocks[i]->IsAvailable())
			{
				RecreateHanoiBlock(Blocks[i]);
			}
			if (Blocks[i] != NULL && Blocks[i]->Pos != Blocks[i]->RestPos &&
			    !(Blocks[i]->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE))
			{
				MapCoords   coords = Blocks[i]->Pos;
				HanoiBlock* found = NULL;
				int         count = PUZZLE_HANOI_SEARCH_SPIRAL_COUNT;
				long        spiralX = 1;
				long        spiralZ = 1;
				while (count != 0)
				{
					for (Object* obj = coords.FindType(OBJECT_TYPE_ANY, NULL); obj != NULL;
					     obj = coords.FindType(OBJECT_TYPE_ANY, obj))
					{
						if (obj->Pos.GetDistance(Blocks[i]->Pos) <= PUZZLE_HANOI_SEARCH_DISTANCE)
						{
							HanoiBlock* block = dynamic_cast<HanoiBlock*>(obj);
							if (block != NULL && Blocks[i] != block)
							{
								while (block->BlockAbove != NULL)
								{
									block = block->BlockAbove;
									if (Blocks[i] == block)
									{
										break;
									}
								}
								if (Blocks[i] != block)
								{
									found = block;
									break;
								}
							}
						}
					}
					if (found != NULL)
					{
						break;
					}
					count--;
					coords += *GUtils::Spiral(spiralX, spiralZ);
				}
				if (found != NULL)
				{
					if (CanStackOn(Blocks[i], found))
					{
						Blocks[i]->BlockBelow = found;
						found->BlockAbove = Blocks[i];
						Blocks[i]->RestPos = found->RestPos;
						Blocks[i]->RestPos.altitude += found->GetHanoiHeight();
						placed = true;
						GameBegun = true;
					}
				}
				if (!placed)
				{
					stable = false;
					if (HanoiStableCount > -HANOI_STABLE_TICKS)
					{
						HanoiStableCount--;
					}
					if (HanoiStableCount < 0)
					{
						coords = Blocks[i]->RestPos;
						HanoiBlock* below = NULL;
						int         restCount = PUZZLE_HANOI_SEARCH_SPIRAL_COUNT;
						long        restSpiralX = 1;
						long        restSpiralZ = 1;
						while (restCount != 0)
						{
							for (Object* obj = coords.FindType(OBJECT_TYPE_ANY, NULL); obj != NULL;
							     obj = coords.FindType(OBJECT_TYPE_ANY, obj))
							{
								if (obj->Pos.GetDistance(Blocks[i]->RestPos) <= PUZZLE_HANOI_SEARCH_DISTANCE)
								{
									HanoiBlock* block = dynamic_cast<HanoiBlock*>(obj);
									if (block != NULL && Blocks[i] != block)
									{
										while (block->BlockAbove != NULL)
										{
											block = block->BlockAbove;
											if (Blocks[i] == block)
											{
												break;
											}
										}
										if (Blocks[i] != block)
										{
											below = block;
											break;
										}
									}
								}
							}
							if (below != NULL)
							{
								below->BlockAbove = Blocks[i];
								break;
							}
							restCount--;
							coords += *GUtils::Spiral(restSpiralX, restSpiralZ);
						}
						Blocks[i]->BlockAbove = NULL;
						Blocks[i]->BlockBelow = below;
					}
				}
				if (HanoiStableCount < 0 || placed)
				{
					GoolooGooloo(Blocks[i]);
					Blocks[i]->ToBeDeleted(false);
					RecreateHanoiBlock(Blocks[i]);
				}
			}
		}
		if (stable && HanoiStableCount < HANOI_STABLE_TICKS)
		{
			HanoiStableCount++;
		}
		break;
	}
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_1:
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_2:
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_3:
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_4:
		for (i = 0; i < PUZZLE_TOTEM_COUNT; i++)
		{
			if (Totems[i] != NULL && !Totems[i]->IsAvailable())
			{
				RecreateTotem(Totems[i]);
			}
			if (Totems[i] != NULL && TotemHeights[i] != Totems[i]->ActualHeight)
			{
				GameBegun = true;
				int change = Totems[i]->ActualHeight - TotemHeights[i] + PUZZLE_TOTEM_GOAL_HEIGHT + 1;
				TotemHeights[i] = (TotemHeights[i] + change) % (PUZZLE_TOTEM_GOAL_HEIGHT + 1);
				for (j = 0; j < PUZZLE_TOTEM_COUNT; j++)
				{
					if (j != i)
					{
						TotemHeights[j] =
							(GetTotemLinkTable()[i][j] * change + TotemHeights[j]) % (PUZZLE_TOTEM_GOAL_HEIGHT + 1);
					}
				}
				for (j = 0; j < PUZZLE_TOTEM_COUNT; j++)
				{
					Totems[j]->PreviousHeight = Totems[j]->ActualHeight;
					Totems[j]->ActualHeight = TotemHeights[j];
					if (j != i)
					{
						Totems[j]->HeightBlendCountdown = PUZZLE_TOTEM_HEIGHT_BLEND_TICKS;
					}
					Totems[j]->InitTotemPosFromWorshipPercentage();
				}
				for (j = 0; j < PUZZLE_TOTEM_COUNT; j++)
				{
					if (SpotVisuals[j] != NULL)
					{
						SpotVisuals[j]->ToBeDeleted(false);
					}
					SpotVisuals[j] = NULL;
					if (TotemHeights[j] == PUZZLE_TOTEM_GOAL_HEIGHT)
					{
						if (GameType != SCRIPT_PUZZLE_GAME_TYPE_TOTEM_1 && GameType != SCRIPT_PUZZLE_GAME_TYPE_TOTEM_2)
						{
							MapCoords pos = Pos;
							pos.AddToWholeX(
								(int)(LHSinTable[j * GAME_ANGLE_HALF_TURN / ARRAY_SIZE(Totems)] * Scale * 2));
							pos.AddToWholeZ((int)(LHSinTable[j * GAME_ANGLE_HALF_TURN / ARRAY_SIZE(Totems) +
							                                 LH_SIN_TABLE_COSINE_OFFSET] *
							                      Scale * 2));
							SpotVisuals[j] =
								GParticleContainer::CreateSpotVisual(pos, SPOT_VISUAL_CREATURE_TARGET, 5.0f, NULL);
						}
						else
						{
							SpotVisuals[j] = GParticleContainer::CreateSpotVisual(
								GetPosForObject(j, 0), SPOT_VISUAL_CREATURE_TARGET, 5.0f, NULL);
						}
					}
				}
				return;
			}
			if (Totems[i]->HeightBlendCountdown != 0)
			{
				Totems[i]->InitTotemPosFromWorshipPercentage();
			}
		}
		return;
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS1:
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS2:
		ProcessTheSius();
		return;
	case SCRIPT_PUZZLE_GAME_TYPE_FISHES1:
		if (FishChallenge == NULL)
		{
			LHPoint center;
			center = Pos.ConvertToLHPoint();
			FishChallenge = NEW(1059)
				FishRush::Challenge(&center, PUZZLE_FISH_NET_RADIUS, PUZZLE_FISH_TARGET, PUZZLE_FISH_DURATION);
			center.x += PUZZLE_FISH_RUSH_OFFSET;
			center.z += PUZZLE_FISH_RUSH_OFFSET;
			FishRush1 = NEW(1062) FishRush(&center, FishChallenge);
			center.x -= PUZZLE_FISH_RUSH_OFFSET * 2;
			FishRush2 = NEW(1064) FishRush(&center, FishChallenge);
			GameBegun = true;
		}
		break;
	case SCRIPT_PUZZLE_GAME_TYPE_LIONSHEEP: {
		RecreateFences();
		if (Totems[0] != NULL && !Totems[0]->IsAvailable())
		{
			RecreateTotem(Totems[0]);
		}
		bool moving = false;
		for (i = 0; i < GetGridSize(); i++)
		{
			if (!Lions[i]->IsAvailable())
			{
				CreateLion(i);
			}
			if (!Sheep[i]->IsAvailable())
			{
				CreateSheep(i);
			}
			if (Lions[i]->GetTopState() == VILLAGER_STATE_MOVE_TO_POS)
			{
				moving = true;
			}
			if (Sheep[i]->GetTopState() == VILLAGER_STATE_MOVE_TO_POS)
			{
				moving = true;
			}
		}
		if (moving)
		{
			for (i = 0; i < GetGridSize(); i++)
			{
				Lions[i]->Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
				Sheep[i]->Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
			}
			return;
		}
		bool finished = true;
		if (Way == PUZZLE_WAY_EVIL)
		{
			for (i = 0; i < GetGridSize(); i++)
			{
				if (ArmyPositions[PUZZLE_ARMY_SHEEP][i] != GetGridSize() - 2)
				{
					finished = false;
				}
			}
		}
		else if (Way == PUZZLE_WAY_GOOD)
		{
			for (i = 0; i < GetGridSize(); i++)
			{
				if (ArmyPositions[PUZZLE_ARMY_LION][i] != GetGridSize() - 2)
				{
					finished = false;
				}
			}
		}
		else
		{
			finished = false;
		}
		if (finished)
		{
			for (i = 0; i < GetGridSize(); i++)
			{
				ArmyPositions[PUZZLE_ARMY_SHEEP][i] = 0;
				ArmyPositions[PUZZLE_ARMY_LION][i] = 0;
				CreateLion(i);
				CreateSheep(i);
			}
		}
		for (i = 0; i < GetGridSize(); i++)
		{
			if (Lions[i]->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE)
			{
				Way = PUZZLE_WAY_EVIL;
				GameBegun = true;
			}
			if (Sheep[i]->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE)
			{
				Way = PUZZLE_WAY_GOOD;
				GameBegun = true;
			}
		}
		int moved = 0;
		for (i = 0; i < GetGridSize(); i++)
		{
			if (!(Lions[i]->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE) &&
			    Lions[i]->Pos != GetLionArmyPosition(i))
			{
				if (Way == PUZZLE_WAY_EVIL)
				{
					float dx = Lions[i]->Pos.WholeX() - Pos.WholeX();
					float dz = Lions[i]->Pos.WholeZ() - Pos.WholeZ();
					int   x = roundNice((ScaledCos * dx - ScaledSin * dz) /
					                    (Scale * Scale * PUZZLE_CHESS_SCALED_ONE * PUZZLE_CHESS_SCALED_ONE));
					int   z = roundNice((ScaledCos * dz + ScaledSin * dx) /
					                    (Scale * Scale * PUZZLE_CHESS_SCALED_ONE * PUZZLE_CHESS_SCALED_ONE));
					if (x / 2 == i && z / 2 >= 0 && z / 2 < GetGridSize() - ArmyPositions[PUZZLE_ARMY_SHEEP][i] - 1)
					{
						if (ArmyPositions[PUZZLE_ARMY_LION][i] != z / 2)
						{
							moved++;
						}
						ArmyPositions[PUZZLE_ARMY_LION][i] = z / 2;
					}
				}
				CreateLion(i);
			}
			if (!(Sheep[i]->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE) &&
			    Sheep[i]->Pos != GetSheepArmyPosition(i))
			{
				if (Way == PUZZLE_WAY_GOOD)
				{
					float dx = Sheep[i]->Pos.WholeX() - Pos.WholeX();
					float dz = Sheep[i]->Pos.WholeZ() - Pos.WholeZ();
					int   x = roundNice((ScaledCos * dx - ScaledSin * dz) /
					                    (Scale * Scale * PUZZLE_CHESS_SCALED_ONE * PUZZLE_CHESS_SCALED_ONE));
					int   z = roundNice((ScaledCos * dz + ScaledSin * dx) /
					                    (Scale * Scale * PUZZLE_CHESS_SCALED_ONE * PUZZLE_CHESS_SCALED_ONE));
					if (x / 2 == i)
					{
						int position = GetGridSize() - z / 2 - 1;
						if (position >= 0 && position < GetGridSize() - ArmyPositions[PUZZLE_ARMY_LION][i] - 1)
						{
							if (ArmyPositions[PUZZLE_ARMY_SHEEP][i] != position)
							{
								moved++;
							}
							ArmyPositions[PUZZLE_ARMY_SHEEP][i] = position;
						}
					}
				}
				CreateSheep(i);
			}
		}
		if (moved != 0)
		{
			if (Way == PUZZLE_WAY_EVIL)
			{
				int nimSum = 0;
				for (i = 0; i < GetGridSize(); i++)
				{
					nimSum ^=
						GetGridSize() - ArmyPositions[PUZZLE_ARMY_LION][i] - ArmyPositions[PUZZLE_ARMY_SHEEP][i] - 2;
				}
				if (nimSum == 0)
				{
					int army = GAME_RAND(1204, GetGridSize());
					for (i = 0; i < GetGridSize(); i++, army = (army + 1) % GetGridSize())
					{
						int gap = GetGridSize() - ArmyPositions[PUZZLE_ARMY_LION][army] - 2;
						if (gap != 0)
						{
							int position = GAME_RAND(1210, gap);
							if (position >= ArmyPositions[PUZZLE_ARMY_SHEEP][army])
							{
								position++;
							}
							ArmyPositions[PUZZLE_ARMY_SHEEP][army] = position;
							Sheep[army]->SetupMoveToPos(GetSheepArmyPosition(army), ANIMAL_STATE_DECIDE_WHAT_TO_DO);
							break;
						}
					}
				}
				else
				{
					int army = GAME_RAND(1221, GetGridSize());
					for (i = 0; i < GetGridSize(); i++, army = (army + 1) % GetGridSize())
					{
						int gap = GetGridSize() - ArmyPositions[PUZZLE_ARMY_LION][army] -
						          ArmyPositions[PUZZLE_ARMY_SHEEP][army] - 2;
						if ((gap ^ nimSum) < gap)
						{
							ArmyPositions[PUZZLE_ARMY_SHEEP][army] += gap - (gap ^ nimSum);
							Sheep[army]->SetupMoveToPos(GetSheepArmyPosition(army), ANIMAL_STATE_DECIDE_WHAT_TO_DO);
							break;
						}
					}
				}
			}
			else
			{
				int nimSum = 0;
				for (i = 0; i < GetGridSize(); i++)
				{
					nimSum ^=
						GetGridSize() - ArmyPositions[PUZZLE_ARMY_LION][i] - ArmyPositions[PUZZLE_ARMY_SHEEP][i] - 2;
				}
				if (nimSum == 0)
				{
					int army = GAME_RAND(1247, GetGridSize());
					for (i = 0; i < GetGridSize(); i++, army = (army + 1) % GetGridSize())
					{
						int gap = GetGridSize() - ArmyPositions[PUZZLE_ARMY_SHEEP][army] - 2;
						if (gap != 0)
						{
							int position = GAME_RAND(1253, gap);
							if (position >= ArmyPositions[PUZZLE_ARMY_LION][army])
							{
								position++;
							}
							ArmyPositions[PUZZLE_ARMY_LION][army] = position;
							Lions[army]->SetupMoveToPos(GetLionArmyPosition(army), ANIMAL_STATE_DECIDE_WHAT_TO_DO);
							break;
						}
					}
				}
				else
				{
					int army = GAME_RAND(1264, GetGridSize());
					for (i = 0; i < GetGridSize(); i++, army = (army + 1) % GetGridSize())
					{
						int gap = GetGridSize() - ArmyPositions[PUZZLE_ARMY_LION][army] -
						          ArmyPositions[PUZZLE_ARMY_SHEEP][army] - 2;
						if ((gap ^ nimSum) < gap)
						{
							ArmyPositions[PUZZLE_ARMY_LION][army] += gap - (gap ^ nimSum);
							Lions[army]->SetupMoveToPos(GetLionArmyPosition(army), ANIMAL_STATE_DECIDE_WHAT_TO_DO);
							break;
						}
					}
				}
			}
		}
		for (i = 0; i < GetGridSize(); i++)
		{
			Lions[i]->Flags = (Lions[i]->Flags & ~GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP) |
			                  (((Way == PUZZLE_WAY_GOOD) & 1) << GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP_BIT);
			Sheep[i]->Flags = (Sheep[i]->Flags & ~GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP) |
			                  (((Way == PUZZLE_WAY_EVIL) & 1) << GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP_BIT);
		}
		return;
	}
	case SCRIPT_PUZZLE_GAME_TYPE_IMMERSION:
		ProcessImmersion();
		return;
	case SCRIPT_PUZZLE_GAME_TYPE_IMMERSION2:
		ProcessImmersion2();
		break;
	}
}

void PuzzleGame::ProcessTheSius()
{
	if (SpotVisual != NULL && !SpotVisual->IsAvailable())
	{
		SpotVisual->ToBeDeleted(false);
		SpotVisual = NULL;
	}
	RecreateFences();
	if (Goal != NULL && !Goal->IsAvailable())
	{
		ResetToStartConfig();
		return;
	}
	if (Walker != NULL && !Walker->IsAvailable())
	{
		ResetToStartConfig();
		return;
	}
	if (Goal->GetTopState() != VILLAGER_STATE_MOVE_TO_POS && Walker->GetTopState() != VILLAGER_STATE_MOVE_TO_POS &&
	    WalkState == PUZZLE_WALK_STATE_ARRIVED && GoalWalkState == PUZZLE_WALK_STATE_ARRIVED)
	{
		if (SpotVisual != NULL)
		{
			SpotVisual->ToBeDeleted(false);
			SpotVisual = NULL;
		}
		if (Goal->Pos == Walker->Pos)
		{
			ResetToStartConfig();
			return;
		}
		Goal->Pos != GetPosForObject(CellX * 2 + 1, CellY * 2 + 1);
		Walker->Pos != GetPosForObject(TiltCellX * 2 + 1, TiltCellY * 2 + 1);
		PUZZLE_DIRECTION direction = PUZZLE_DIRECTION_INVALID;
		if ((AppliedMapPos.MapZ() == 0 && AppliedMapPos.MapX() == 0) ||
		    Goal->GetTopState() == VILLAGER_STATE_MOVE_TO_POS || Walker->GetTopState() == VILLAGER_STATE_MOVE_TO_POS ||
		    (uint32_t)AppliedMapPos.WholeX() < Pos.WholeX() ||
		    (uint32_t)AppliedMapPos.WholeX() > GetPosForObject(GetGridSize() * 2 + 2, GetGridSize() * 2 + 2).WholeX())
			return;
		uint32_t clickZ = AppliedMapPos.WholeZ();
		if (clickZ < Pos.WholeZ() || clickZ > GetPosForObject(GetGridSize() * 2 + 2, GetGridSize() * 2 + 2).WholeZ())
			return;
		float dx = AppliedMapPos.WholeX() - Pos.WholeX();
		float dz = AppliedMapPos.WholeZ() - Pos.WholeZ();
		int   x = (long)((ScaledCos * dx - ScaledSin * dz) /
		                 (Scale * Scale * PUZZLE_CHESS_SCALED_ONE * PUZZLE_CHESS_SCALED_ONE)) /
		              2 * 2 +
		          1;
		int   z = (long)((ScaledSin * dx + ScaledCos * dz) /
		                 (Scale * Scale * PUZZLE_CHESS_SCALED_ONE * PUZZLE_CHESS_SCALED_ONE)) /
		              2 * 2 +
		          1;
		if (SpotVisual != NULL)
		{
			SpotVisual->ToBeDeleted(false);
			SpotVisual = NULL;
		}
		SpotVisual =
			GParticleContainer::CreateSpotVisual(GetPosForObject(x, z), SPOT_VISUAL_CREATURE_TARGET, 1.0f, NULL);
		PUZZLE_DIRECTION clicked = PUZZLE_DIRECTION_INVALID;
		x -= CellX * 2 + 1;
		z -= CellY * 2 + 1;
		if (abs(x) == 0 && abs(z) == 0)
		{
			clicked = PUZZLE_DIRECTION_NONE;
		}
		else if (abs(x) <= 1 && abs(z) <= 1)
		{
			clicked = PUZZLE_DIRECTION_NONE;
		}
		else if (abs(x) <= 1 && z > 0)
		{
			clicked = PUZZLE_DIRECTION_NORTH;
		}
		else if (abs(x) <= 1 && z < 0)
		{
			clicked = PUZZLE_DIRECTION_SOUTH;
		}
		else if (abs(z) <= 1 && x > 0)
		{
			clicked = PUZZLE_DIRECTION_EAST;
		}
		else if (abs(z) <= 1 && x < 0)
		{
			clicked = PUZZLE_DIRECTION_WEST;
		}
		if (clicked != PUZZLE_DIRECTION_INVALID)
			if (!IsBlockInDirection(CellX, CellY, clicked))
				direction = clicked;
		bool32_t    move = true;
		const float quarterTurn = GAME_ANGLE_QUARTER_TURN;
		// BW1W120 00d4eee0
		static float baseAngle = -quarterTurn;
		float        angle = baseAngle;
		switch (direction)
		{
		case PUZZLE_DIRECTION_INVALID:
			return;
		case PUZZLE_DIRECTION_NONE:
			move = false;
			break;
		case PUZZLE_DIRECTION_NORTH:
			CellY++;
			angle += GAME_ANGLE_HALF_TURN;
			break;
		case PUZZLE_DIRECTION_EAST:
			CellX++;
			angle += GAME_ANGLE_QUARTER_TURN;
			break;
		case PUZZLE_DIRECTION_SOUTH:
			CellY--;
			break;
		case PUZZLE_DIRECTION_WEST:
			CellX--;
			angle += GAME_ANGLE_QUARTER_TURN * 3;
			break;
		}
		WRAP_ONCE(angle, 0.0f, GAME_ANGLE_FULL_TURN, GAME_ANGLE_FULL_TURN);
		if (move)
		{
			GoalHeading = (uint16_t)angle;
			GoalWalkState = PUZZLE_WALK_STATE_TURN;
		}

		bool32_t walkerMoves = true;
		int      steps = 0;
		int      count = 2;
		while (count > 0)
		{
			count--;
			GameBegun = true;
			if (CellX > TiltCellX && !IsBlockInDirection(TiltCellX, TiltCellY, PUZZLE_DIRECTION_EAST))
			{
				TiltCellX++;
				if (steps != 3)
				{
					steps += 3;
				}
			}
			else if (CellX < TiltCellX && !IsBlockInDirection(TiltCellX, TiltCellY, PUZZLE_DIRECTION_WEST))
			{
				TiltCellX--;
				if (steps != 18)
				{
					steps += 18;
				}
			}
			else if (CellY > TiltCellY && !IsBlockInDirection(TiltCellX, TiltCellY, PUZZLE_DIRECTION_NORTH))
			{
				TiltCellY++;
				if (steps != 9)
				{
					steps += 9;
				}
			}
			else if (CellY < TiltCellY && !IsBlockInDirection(TiltCellX, TiltCellY, PUZZLE_DIRECTION_SOUTH))
			{
				TiltCellY--;
				if (steps != 1)
				{
					steps += 1;
				}
			}
			else
			{
				break;
			}
		}
		angle = baseAngle;
		switch (steps)
		{
		case 0:
			walkerMoves = false;
			break;
		case 1:
			angle += 0.0f;
			break;
		case 3:
			angle += GAME_ANGLE_QUARTER_TURN;
			break;
		case 9:
			angle += GAME_ANGLE_HALF_TURN;
			break;
		case 18:
			angle += GAME_ANGLE_QUARTER_TURN * 3;
			break;
		case 4:
			angle += GAME_ANGLE_QUARTER_TURN / 2;
			break;
		case 12:
			angle += GAME_ANGLE_QUARTER_TURN * 3 / 2;
			break;
		case 27:
			angle += GAME_ANGLE_QUARTER_TURN * 5 / 2;
			break;
		case 19:
			angle += GAME_ANGLE_QUARTER_TURN * 7 / 2;
			break;
		}
		WRAP_ONCE(angle, 0.0f, GAME_ANGLE_FULL_TURN, GAME_ANGLE_FULL_TURN);
		if (walkerMoves)
		{
			Heading = (uint16_t)angle;
			WalkState = PUZZLE_WALK_STATE_TURN;
		}
	}
	Walker->SetTowardsAngle(Heading);
	if (Heading == Walker->GameAngle)
	{
		if (WalkState == PUZZLE_WALK_STATE_TURN)
		{
			Walker->SetSpeedInMetresPerSecond(PUZZLE_THESEUS_SPEED);
			Walker->SetupMoveToPos(GetPosForObject(TiltCellX * 2 + 1, TiltCellY * 2 + 1),
			                       ANIMAL_STATE_DECIDE_WHAT_TO_DO);
			WalkState = PUZZLE_WALK_STATE_MOVE;
		}
		else if (WalkState == PUZZLE_WALK_STATE_MOVE && Walker->AreWeThere(0.0f))
		{
			WalkState = PUZZLE_WALK_STATE_ARRIVED;
		}
	}
	Goal->SetTowardsAngle(GoalHeading);
	if (GoalHeading == Goal->GameAngle)
	{
		if (GoalWalkState == PUZZLE_WALK_STATE_TURN)
		{
			Goal->SetSpeedInMetresPerSecond(PUZZLE_THESEUS_SPEED);
			Goal->SetupMoveToPos(GetPosForObject(CellX * 2 + 1, CellY * 2 + 1), ANIMAL_STATE_DECIDE_WHAT_TO_DO);
			GoalWalkState = PUZZLE_WALK_STATE_MOVE;
		}
		else if (GoalWalkState == PUZZLE_WALK_STATE_MOVE && Goal->AreWeThere(0.0f))
		{
			GoalWalkState = PUZZLE_WALK_STATE_ARRIVED;
		}
	}
}

MapCoords PuzzleGame::GetPosForObject(int x, int y)
{
	MapCoords pos = Pos;
	pos.AddToWholeX(ScaledCos * x + ScaledSin * y);
	pos.AddToWholeZ(ScaledCos * y - ScaledSin * x);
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

static int roundNice(float value)
{
	if (value >= 0.0f)
	{
		return (int)(value + 0.5);
	}
	return -roundNice(-value);
}

void PuzzleGame::InitImmersionOther()
{
	int i;
	int remaining;

	for (i = 0; i < PUZZLE_IMMERSION2_ITEM_COUNT; i++)
	{
		Immersion2TreeNodes[i] = i + PUZZLE_IMMERSION2_ITEM_COUNT;
	}
	for (i = 0, remaining = PUZZLE_IMMERSION2_ITEM_COUNT; remaining > 1; i++, remaining--)
	{
		int* other = &Immersion2TreeNodes[i + GAME_RAND(2948, remaining)];
		int  value = Immersion2TreeNodes[i];
		Immersion2TreeNodes[i] = *other;
		*other = value;
	}
	for (i = 0; i < PUZZLE_IMMERSION2_ITEM_COUNT; i++)
	{
		CreateGrainForPos(i);
	}
}

PuzzleGrain::PuzzleGrain(const MapCoords& coords, const GPotInfo* info, uint32_t resource, MultiMapFixed* parent,
                         Town* town, bool32_t create_reaction, float y_angle, float scale)
	: PileFood(coords, info, resource, parent, town, create_reaction, y_angle, scale)
{
	ResourceType = RESOURCE_TYPE_NONE;
}

MapCoords PuzzleGame::GetGrainPos(int index)
{
	return GetPosForObject((index % PUZZLE_GRAIN_ROW_SIZE) * 2, (index / PUZZLE_GRAIN_ROW_SIZE) * 2);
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

static int CountBits(int value)
{
	int count = 0;
	while (value != 0)
	{
		value >>= 1;
		count++;
	}
	return count;
}

bool32_t PuzzleGrain::IsCompatibleWith(int value)
{
	if (CountBits(value) != CountBits(TreeNode))
	{
		return false;
	}
	return ((value ^ TreeNode) & ~1) == 0;
}

void PuzzleGame::CreateGrainForPos(int index)
{
	if (Immersion2Slots[index] != NULL)
	{
		GoolooGooloo(Immersion2Slots[index]);
		Immersion2Slots[index]->ToBeDeleted(false);
	}
	PuzzleGrain* grain = NEW(3067) PuzzleGrain(GetGrainPos(index), &GPotInfo::GetInfo()[POT_INFO_HAND_FOOD],
	                                           PUZZLE_GRAIN_RESOURCE, NULL, NULL, false, 0.0f, 1.0f);
	if (grain != NULL)
	{
		grain->CallVirtualFunctionsForCreation(GetGrainPos(index));
		grain->TreeNode = Immersion2TreeNodes[index];
	}
	Immersion2Slots[index] = grain;
}

void PuzzleGame::CreateAltar()
{
	Altar = MobileObject::Create(Pos, &GMobileObjectInfo::GetInfo()[MOBILE_OBJECT_CAULDRON], NULL,
	                             YAngle * (PI_F / GAME_ANGLE_QUARTER_TURN), Scale);
	Altar->Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
	Altar->Flags |= GAME_THING_WITH_POS_FLAG_IMMOVABLE;
}

void PuzzleGame::InitImmersion()
{
	int i;

	ScaledSin /= 2;
	ScaledCos /= 2;
	ImmersionStatus = SCRIPT_PUZZLE_GAME_STATUS_GAME_IN_PROGRESS;
	for (i = 0; i < PUZZLE_IMMERSION_SLOT_COUNT; i++)
	{
		Immersion2TreeNodes[i] = 0;
	}
	CreateAltar();
	for (i = 0; i < PUZZLE_IMMERSION_SLOT_COUNT; i++)
	{
		CreateImmersionMushroomRing(i);
	}
}

void PuzzleGame::CreateImmersionMushroomRing(int index)
{
	// BW1W120 00c098f8
	static float sizeVariation = 0.4f;

	unsigned long seed = index * PUZZLE_IMMERSION_SEED_MULTIPLIER;
	float scale = sizeVariation -
	              LHRand(sizeVariation * 2 * PUZZLE_IMMERSION_RAND_RANGE, seed) * (1.0f / PUZZLE_IMMERSION_RAND_RANGE);
	float yAngle = LHRand(PUZZLE_IMMERSION_ANGLE_RANGE, seed) * (1.0f / PUZZLE_IMMERSION_RAND_RANGE);
	scale += Scale;
	if (ImmersionSlots[index] != NULL)
	{
		GoolooGooloo(ImmersionSlots[index]);
		ImmersionSlots[index]->ToBeDeleted(false);
	}
	PuzzleMobileObject* mushroom = NEW(3167)
		PuzzleMobileObject(GetImmersionMushroomPos(index),
	                       &GMobileObjectInfo::GetInfo()[MOBILE_OBJECT_INFO_MAGIC_MUSHROOM], NULL, yAngle, scale);
	if (mushroom != NULL)
	{
		mushroom->CallVirtualFunctionsForCreation(GetImmersionMushroomPos(index));
		mushroom->ImmersionSlot = index;
	}
	ImmersionSlots[index] = mushroom;
}

// BW1W120 0093a818
static const float ImmersionRingDistance = 0.8f;

MapCoords PuzzleGame::GetImmersionMushroomPos(int index)
{
	// BW1W120 00c098fc
	static int positionVariation = 2500;
	// BW1W120 00c09900
	static float distanceVariation = 0.1f;
	// BW1W120 00c09904
	static float distanceOffset = 0.05f;

	MapCoords     pos = Pos;
	unsigned long seed = index * PUZZLE_IMMERSION_SEED_MULTIPLIER;
	int           jitter = positionVariation - LHRand(positionVariation * 2, seed);
	float         distance =
		distanceOffset -
		LHRand(distanceVariation * PUZZLE_IMMERSION_RAND_RANGE, seed) * (1.0f / PUZZLE_IMMERSION_RAND_RANGE) +
		ImmersionRingDistance;
	pos.AddToWholeX(
		(int)((LHSinTable[(uint32_t)(index * GAME_ANGLE_FULL_TURN) / PUZZLE_IMMERSION_SLOT_COUNT] * distance) * Scale +
	          jitter));
	pos.AddToWholeZ((int)((LHSinTable[(uint32_t)(index * GAME_ANGLE_FULL_TURN) / PUZZLE_IMMERSION_SLOT_COUNT +
	                                  LH_SIN_TABLE_COSINE_OFFSET] *
	                       distance) *
	                          Scale +
	                      jitter));
	return pos;
}

// BW1W120 inlined BW1M119 inlined
static inline int GetGridX(PuzzleGame* game, float dx, float dz)
{
	return roundNice((game->ScaledCos * dx - game->ScaledSin * dz) /
	                 (game->Scale * game->Scale * LH_SIN_TABLE_ONE * LH_SIN_TABLE_ONE / 4));
}

// BW1W120 inlined BW1M119 inlined
static inline int GetGridZ(PuzzleGame* game, float dx, float dz)
{
	return roundNice((game->ScaledSin * dx + game->ScaledCos * dz) /
	                 (game->Scale * game->Scale * LH_SIN_TABLE_ONE * LH_SIN_TABLE_ONE / 4));
}

void PuzzleGame::ProcessImmersion()
{
	int i;

	for (i = 0; i < PUZZLE_IMMERSION_SLOT_COUNT; i++)
	{
		if (ImmersionSlots[i] != NULL && !ImmersionSlots[i]->IsAvailable())
		{
			CreateImmersionMushroomRing(i);
		}
	}
	if (Altar != NULL && (!Altar->IsAvailable() || Altar->Pos != Pos))
	{
		if (Altar->IsAvailable())
		{
			GoolooGooloo(Altar);
			Altar->ToBeDeleted(false);
		}
		CreateAltar();
	}
	for (i = 0; i < PUZZLE_IMMERSION_SLOT_COUNT; i++)
	{
		if (ImmersionSlots[i] == NULL ||
		    (ImmersionSlots[i]->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE))
		{
			continue;
		}
		if (ImmersionSlots[i]->Pos != GetImmersionMushroomPos(i))
		{
			int dx = ImmersionSlots[i]->Pos.WholeX() - Pos.WholeX();
			int dz = ImmersionSlots[i]->Pos.WholeZ() - Pos.WholeZ();
			int x = GetGridX(this, dx, dz);
			int z = GetGridZ(this, dx, dz);
			GameBegun = true;
			if (x == 0 && z == 0)
			{
				if (ImmersionSlots[i]->ImmersionSlot != PUZZLE_IMMERSION_WINNING_MUSHROOM)
				{
					ImmersionStatus = SCRIPT_PUZZLE_GAME_STATUS_LOST;
				}
				else
				{
					ImmersionStatus = SCRIPT_PUZZLE_GAME_STATUS_WON;
				}
				if (ImmersionSlots[i]->InPhysics)
				{
					PhysicsObject::RemoveObject(ImmersionSlots[i], true, true);
				}
				GoolooGooloo(ImmersionSlots[i]);
				ImmersionSlots[i]->ToBeDeleted(false);
				ImmersionSlots[i] = NULL;
			}
			if (ImmersionSlots[i] != NULL)
			{
				CreateImmersionMushroomRing(i);
			}
		}
	}
}

void PuzzleGame::ProcessImmersion2()
{
	int i;

	for (i = 0; i < PUZZLE_IMMERSION2_SLOT_COUNT; i++)
	{
		if (Immersion2Slots[i] != NULL && !Immersion2Slots[i]->IsAvailable())
		{
			CreateGrainForPos(i);
		}
	}
	if (Altar != NULL &&
	    (!Altar->IsAvailable() || Altar->Pos != GetPosForObject(PUZZLE_IMMERSION2_ALTAR_X, PUZZLE_IMMERSION2_ALTAR_Y)))
	{
		if (Altar->IsAvailable())
		{
			GoolooGooloo(Altar);
			Altar->ToBeDeleted(false);
		}
		CreateAltar();
	}
	for (i = 0; i < PUZZLE_IMMERSION2_SLOT_COUNT; i++)
	{
		if (Immersion2Slots[i] == NULL ||
		    (Immersion2Slots[i]->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE))
		{
			continue;
		}
		if (Immersion2Slots[i]->Pos != GetGrainPos(i))
		{
			int dx = Immersion2Slots[i]->Pos.WholeX() - Pos.WholeX();
			int dz = Immersion2Slots[i]->Pos.WholeZ() - Pos.WholeZ();
			int x = GetGridX(this, dx, dz);
			int z = GetGridZ(this, dx, dz);
			GameBegun = true;
			for (int j = 0; j < PUZZLE_IMMERSION2_ITEM_COUNT; j++)
			{
				if (Immersion2Slots[j] != NULL && (j % PUZZLE_GRAIN_ROW_SIZE) * 2 == x &&
				    (j / PUZZLE_GRAIN_ROW_SIZE) * 2 == z && j != i)
				{
					if (Immersion2Slots[j]->IsCompatibleWith(Immersion2Slots[i]->TreeNode))
					{
						GoolooGooloo(Immersion2Slots[i]);
						Immersion2Slots[i]->ToBeDeleted(false);
						Immersion2Slots[i] = NULL;
						Immersion2Slots[j]->TreeNode >>= 1;
					}
					else
					{
						InitImmersionOther();
					}
					break;
				}
			}
			if (Immersion2Slots[i] != NULL)
			{
				CreateGrainForPos(i);
			}
		}
	}
}

IMMERSION_EFFECT_TYPE PuzzleMobileObject::GetImmersionTexture()
{
	// BW1W120 00c09868
	static uint32_t gainAndFrequency[PUZZLE_IMMERSION_SLOT_COUNT][2] = {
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
	if (ImmersionSlot < PUZZLE_IMMERSION_SLOT_COUNT)
	{
		GGame::g_game->MyInterface()->SetImmersionGainAndFrequency(IMMERSION_EFFECT_TYPE_MUSHROOM_CHALLENGE,
		                                                           gainAndFrequency[ImmersionSlot][0],
		                                                           gainAndFrequency[ImmersionSlot][1]);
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
			Mists[i][j] = Mist::Create(GetPosForObject(i, j), 1.0f, PUZZLE_TREE_MIST_RED, PUZZLE_TREE_MIST_BLUE,
			                           PUZZLE_TREE_MIST_GREEN, PUZZLE_TREE_MIST_ALPHA, PUZZLE_TREE_MIST_HEIGHT_SCALE);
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
		                             YAngle * PI_F / (double)GAME_ANGLE_QUARTER_TURN + HALF_PI_F, 0.0f, Scale);
	}
	else
	{
		fence = MobileStatic::Create(GetPosForObject(x * 2 + 1, z * 2),
		                             &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_CELT_FENCE_SHORT], NULL, NULL, 0.0f,
		                             YAngle * PI_F / (double)GAME_ANGLE_QUARTER_TURN, 0.0f, Scale);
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
				Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j] = CreateFenceForPos(i, j, true);
			}
			if (i != GetGridSize())
			{
				Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j] = CreateFenceForPos(i, j, false);
			}
		}
	}
	for (i = 0; i < GetGridSize(); i++)
	{
		ArmyPositions[PUZZLE_ARMY_SHEEP][i] = 0;
		ArmyPositions[PUZZLE_ARMY_LION][i] = 0;
	}
	for (i = 0; i < GetGridSize(); i++)
	{
		CreateLion(i);
		CreateSheep(i);
	}
}

MapCoords PuzzleGame::GetLionArmyPosition(int index)
{
	return GetPosForObject(index * 2 + 1, ArmyPositions[PUZZLE_ARMY_LION][index] * 2 + 1);
}

MapCoords PuzzleGame::GetSheepArmyPosition(int index)
{
	return GetPosForObject(index * 2 + 1, (GetGridSize() - ArmyPositions[PUZZLE_ARMY_SHEEP][index]) * 2 - 1);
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

bool32_t PuzzleGame::CanTogglePt(int x, int z)
{
	return true;
}

bool32_t PuzzleGame::Save(GameOSFile& file)
{
	int i;
	int j;

	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(GameType);
		file.WriteIt(ImmersionStatus);
		file.WriteIt(GameBegun);
		file.WriteIt(field_0x580);
		file.WriteArray(TotemHeights, PUZZLE_TOTEM_COUNT);
		file.WritePtrArray((GameThing**)Totems, PUZZLE_TOTEM_COUNT);
		file.WritePtrArray((GameThing**)CornerTrees, ARRAY_SIZE(CornerTrees));
		file.WritePtrArray((GameThing**)SideLanterns, ARRAY_SIZE(SideLanterns));
		for (i = 0; i < PUZZLE_HANOI_PEG_COUNT; i++)
		{
			file.WritePtr(Pegs[i]);
		}
		for (i = 0; i < PUZZLE_HANOI_BLOCK_COUNT; i++)
		{
			file.WritePtr(Blocks[i]);
		}
		for (i = 0; i < PUZZLE_TREE_GRID_SIZE; i++)
		{
			for (j = 0; j < PUZZLE_TREE_GRID_SIZE; j++)
			{
				file.WriteIt(TreeStates[i][j]);
				file.WritePtr(Trees[i][j]);
				file.WritePtr(Mists[i][j]);
				file.WritePtr(Animals[i][j]);
			}
		}
		for (i = 0; i < PUZZLE_FENCE_GRID_SIZE; i++)
		{
			for (j = 0; j < PUZZLE_FENCE_GRID_SIZE; j++)
			{
				file.WritePtr(Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j]);
				file.WritePtr(Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j]);
			}
			if (i < PUZZLE_LION_SHEEP_ARMY_SIZE)
			{
				file.WritePtr(Lions[i]);
				file.WritePtr(Sheep[i]);
				file.WriteIt(ArmyPositions[PUZZLE_ARMY_LION][i]);
				file.WriteIt(ArmyPositions[PUZZLE_ARMY_SHEEP][i]);
			}
		}
		for (i = 0; i < PUZZLE_IMMERSION_SLOT_COUNT; i++)
		{
			file.WritePtr(ImmersionSlots[i]);
		}
		file.WritePtrArray((GameThing**)Immersion2Slots, PUZZLE_IMMERSION2_SLOT_COUNT);
		file.WriteIt(Way);
		file.WriteIt(Scale);
		file.WriteIt(YAngle);
		file.WriteIt(ScaledCos);
		file.WriteIt(ScaledSin);
		file.WriteIt(CellX);
		file.WriteIt(CellY);
		file.WriteIt(TiltCellX);
		file.WriteIt(TiltCellY);
		file.WritePtr(Walker);
		file.WritePtr(TiltGoal);
		file.WritePtr(Goal);
		file.WritePtr(Altar);
		file.WriteIt(Complete);
		file.WriteIt(WalkState);
		file.WriteIt(GoalWalkState);
		return true;
	}
	return false;
}

bool32_t PuzzleGame::Load(GameOSFile& file)
{
	int i;
	int j;

	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(GameType);
		file.ReadIt(ImmersionStatus);
		file.ReadIt(GameBegun);
		file.ReadIt(field_0x580);
		file.ReadArray(TotemHeights);
		file.ReadPtrArray((GameThing**)Totems);
		file.ReadPtrArray((GameThing**)CornerTrees);
		file.ReadPtrArray((GameThing**)SideLanterns);
		for (i = 0; i < PUZZLE_HANOI_PEG_COUNT; i++)
		{
			file.ReadPtr((GameThing**)&Pegs[i]);
		}
		for (i = 0; i < PUZZLE_HANOI_BLOCK_COUNT; i++)
		{
			file.ReadPtr((GameThing**)&Blocks[i]);
		}
		for (i = 0; i < PUZZLE_TREE_GRID_SIZE; i++)
		{
			for (j = 0; j < PUZZLE_TREE_GRID_SIZE; j++)
			{
				file.ReadIt(TreeStates[i][j]);
				file.ReadPtr((GameThing**)&Trees[i][j]);
				file.ReadPtr((GameThing**)&Mists[i][j]);
				file.ReadPtr((GameThing**)&Animals[i][j]);
			}
		}
		for (i = 0; i < PUZZLE_FENCE_GRID_SIZE; i++)
		{
			for (j = 0; j < PUZZLE_FENCE_GRID_SIZE; j++)
			{
				file.ReadPtr((GameThing**)&Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j]);
				file.ReadPtr((GameThing**)&Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j]);
			}
			if (i < PUZZLE_LION_SHEEP_ARMY_SIZE)
			{
				file.ReadPtr((GameThing**)&Lions[i]);
				file.ReadPtr((GameThing**)&Sheep[i]);
				file.ReadIt(ArmyPositions[PUZZLE_ARMY_LION][i]);
				file.ReadIt(ArmyPositions[PUZZLE_ARMY_SHEEP][i]);
			}
		}
		for (i = 0; i < PUZZLE_IMMERSION_SLOT_COUNT; i++)
		{
			file.ReadPtr((GameThing**)&ImmersionSlots[i]);
		}
		file.ReadPtrArray((GameThing**)Immersion2Slots);
		file.ReadIt(Way);
		file.ReadIt(Scale);
		file.ReadIt(YAngle);
		file.ReadIt(ScaledCos);
		file.ReadIt(ScaledSin);
		file.ReadIt(CellX);
		file.ReadIt(CellY);
		file.ReadIt(TiltCellX);
		file.ReadIt(TiltCellY);
		file.ReadPtr((GameThing**)&Walker);
		file.ReadPtr((GameThing**)&TiltGoal);
		file.ReadPtr((GameThing**)&Goal);
		file.ReadPtr((GameThing**)&Altar);
		file.ReadIt(Complete);
		file.ReadIt(WalkState);
		file.ReadIt(GoalWalkState);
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
		file.ReadIt(TreeNode);
		return true;
	}
	return false;
}

bool32_t PuzzleGrain::Save(GameOSFile& file)
{
	if (PileFood::Save(file))
	{
		file.WriteIt(TreeNode);
		return true;
	}
	return false;
}

bool32_t PuzzleMobileObject::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadIt(ImmersionSlot);
		return true;
	}
	return false;
}

bool32_t PuzzleMobileObject::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WriteIt(ImmersionSlot);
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

// BW1W120 00d4eefc
static int ChessReserved1 = 0;
// BW1W120 00d4ef00
static int ChessReserved2 = 0;

LHLinkedList<Living*> Chess::Pions[2];
Living*               Chess::SelectedPion = NULL;
PuzzleGame*           Chess::Game = NULL;
GParticleContainer*   Chess::SelectedVisual = NULL;
bool32_t              Chess::Active = false;
int                   PuzzleGame::Reserved = 0;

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
	long posX = BoxX;
	long posZ = BoxZ;
	long stepX = 0;
	long stepZ = 0;
	if (BoxX - x > 0)
	{
		stepX = -1;
	}
	else if (BoxX - x < 0)
	{
		stepX = 1;
	}
	if (BoxZ - z > 0)
	{
		stepZ = -1;
	}
	else if (BoxZ - z < 0)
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
	if (abs(BoxX - x) != abs(BoxZ - z))
	{
		return false;
	}
	long posX = BoxX;
	long posZ = BoxZ;
	long stepX = 0;
	long stepZ = 0;
	if (BoxX - x > 0)
	{
		stepX = -1;
	}
	else if (BoxX - x < 0)
	{
		stepX = 1;
	}
	if (BoxZ - z > 0)
	{
		stepZ = -1;
	}
	else if (BoxZ - z < 0)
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
			pos.AddToWholeX((int)(LHSinTable[i * GAME_ANGLE_HALF_TURN / ARRAY_SIZE(Totems)] * Scale * 2));
			pos.AddToWholeZ(
				(int)(LHSinTable[i * GAME_ANGLE_HALF_TURN / ARRAY_SIZE(Totems) + LH_SIN_TABLE_COSINE_OFFSET] * Scale *
			          2));
			Totems[i] = PuzzleTotem::Create(pos, &GAbodeInfo::GetInfo()[ABODE_INFO_JAPANESE_TOTEM], NULL, 0.0f,
			                                TotemScale, 1.0f, false);
			Totems[i]->MaxHeight = PUZZLE_TOTEM_GOAL_HEIGHT;
			Totems[i]->ActualHeight = TotemHeights[i];
			Totems[i]->Flags |= GAME_THING_WITH_POS_FLAG_IMMOVABLE;
			LHPoint delta = pos.GetLHPoint() - GetPosForObject(0, 0).GetLHPoint();
			Totems[i]->SetYAngle(atan2f(delta.z, delta.x) - HALF_PI_F);
		}
	}
}

// BW1W120 0093a820
static const int TotemLinkTable1[PUZZLE_TOTEM_COUNT][PUZZLE_TOTEM_COUNT] = {
	{0, 4, 0, 0, 0, 2}, {0, 0, 0, 0, 0, 0}, {1, 1, 0, 2, 0, 0},
	{0, 0, 1, 0, 0, 0}, {0, 0, 0, 0, 0, 1}, {0, 3, 0, 1, 0, 0},
};
// BW1W120 0093a8b0
static const int TotemLinkTable2[PUZZLE_TOTEM_COUNT][PUZZLE_TOTEM_COUNT] = {
	{1, 0, 0, 0, 0, 3}, {1, 1, 1, 1, 0, 0}, {1, 1, 0, 0, 0, 0},
	{1, 1, 1, 0, 1, 0}, {1, 1, 1, 0, 0, 0}, {2, 0, 0, 0, 0, 1},
};

const int (*PuzzleGame::GetTotemLinkTable()) [PUZZLE_TOTEM_COUNT] {
	switch (GameType)
	{
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_1:
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_3:
		return TotemLinkTable1;
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_2:
	case SCRIPT_PUZZLE_GAME_TYPE_TOTEM_4:
		return TotemLinkTable2;
	}
	return TotemLinkTable1;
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
		// BW1W120 00c09864
		static float heightChangeScale = 1.5f;
		InteractHeightOffset += info->HeightChange / heightChangeScale;
		float range = GetTotemRange();
		CLAMP(InteractHeightOffset, -range, 0.0f);
		float   maxHeight = MaxHeight;
		int32_t height = (int32_t)((range - (float)fabs(InteractHeightOffset)) / range * maxHeight);
		if (height > MaxHeight)
		{
			height = MaxHeight;
		}
		float altitude = range * -(1.0f - height / maxHeight);
		InteractPos.SetAltitude(InteractBasePos.Altitude() + altitude);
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

// BW1W120 0093a940
static const char TheseusMaze1[PUZZLE_FENCE_GRID_SIZE][PUZZLE_FENCE_GRID_SIZE] = {
	"........", //
	"¯¯¯¯¯¯¬.", //
	"|¯¯¯¯¯|.", //
	"..¯¯¯¬|.", //
	".¯¯|.||.", //
	"||..|||.", //
	"||..¯¯|.", //
	".¯¯¯¯¯¯.", //
};
// BW1W120 0093a994
static const char TheseusMaze2[PUZZLE_FENCE_GRID_SIZE][PUZZLE_FENCE_GRID_SIZE] = {
	"¯¯¯¯¯¯.¬", //
	"|¯¯¯¯|.|", //
	".¯..|¯.|", //
	"...|...|", //
	".||....|", //
	"|¬¯....|", //
	"|......|", //
	".¯¯....|", //
};
// BW1W120 0093a9e8
static const char TiltMaze1[PUZZLE_FENCE_GRID_SIZE][PUZZLE_FENCE_GRID_SIZE] = {
	"........", //
	"¯¯¯¯¬¯¬.", //
	"|¯¬...¬.", //
	"..¯.¬.|.", //
	"¯.¯..¬|.", //
	"¯.|¯.¬|.", //
	"....¯.|.", //
	".¬.|..¬.", //
};
// BW1W120 0093aa3c
static const char TiltMaze2[PUZZLE_FENCE_GRID_SIZE][PUZZLE_FENCE_GRID_SIZE] = {
	"¯¯¯¬¯¯¬¬", //
	"..|.|..¬", //
	"|.|....|", //
	"¯...¯|¯|", //
	"¬.....¯|", //
	"...¬.¯.|", //
	".¯.||..|", //
	"..|..|¯|", //
};
// BW1W120 0093aa90
static const char ChessMaze[PUZZLE_FENCE_GRID_SIZE][PUZZLE_FENCE_GRID_SIZE] = {
	"¯¯¯¯¯¯¯¯", //
	"¯......|", //
	"¯......|", //
	"|......|", //
	"|......|", //
	"|......|", //
	".......|", //
	"........", //
};

const char (*PuzzleGame::GetMaze()) [PUZZLE_FENCE_GRID_SIZE] {
	switch (GameType)
	{
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS1:
		return TheseusMaze1;
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS2:
		return TheseusMaze2;
	case SCRIPT_PUZZLE_GAME_TYPE_CHESS:
		return ChessMaze;
	case SCRIPT_PUZZLE_GAME_TYPE_TILT1:
		return TiltMaze1;
	case SCRIPT_PUZZLE_GAME_TYPE_TILT2:
		return TiltMaze2;
	}
	return TheseusMaze1;
}

int PuzzleGame::GetStartCellX()
{
	switch (GameType)
	{
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS1:
		return 2;
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS2:
		return 2;
	case SCRIPT_PUZZLE_GAME_TYPE_TILT1:
		return 4;
	case SCRIPT_PUZZLE_GAME_TYPE_TILT2:
		return 0;
	}
	return 0;
}

int PuzzleGame::GetStartCellY()
{
	switch (GameType)
	{
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS1:
		return 3;
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS2:
		return 7;
	case SCRIPT_PUZZLE_GAME_TYPE_TILT1:
		return 4;
	case SCRIPT_PUZZLE_GAME_TYPE_TILT2:
		return 4;
	}
	return 0;
}

int PuzzleGame::GetStartTiltCellX()
{
	switch (GameType)
	{
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS1:
		return 2;
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS2:
		return 1;
	case SCRIPT_PUZZLE_GAME_TYPE_TILT1:
		return 1;
	case SCRIPT_PUZZLE_GAME_TYPE_TILT2:
		return 6;
	}
	return 0;
}

int PuzzleGame::GetStartTiltCellY()
{
	switch (GameType)
	{
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS1:
		return 5;
	case SCRIPT_PUZZLE_GAME_TYPE_THESIUS2:
		return 6;
	case SCRIPT_PUZZLE_GAME_TYPE_TILT1:
		return 3;
	case SCRIPT_PUZZLE_GAME_TYPE_TILT2:
		return 4;
	}
	return 0;
}

bool32_t PuzzleGame::IsBlockInDirection(int x, int z, int direction)
{
	switch (direction)
	{
	case PUZZLE_DIRECTION_NONE:
		return false;
	case PUZZLE_DIRECTION_NORTH:
	case PUZZLE_DIRECTION_EAST:
		return IsBlockInDirectionSimple(x, z, direction);
	case PUZZLE_DIRECTION_SOUTH:
		return IsBlockInDirectionSimple(x, z - 1, PUZZLE_DIRECTION_NORTH);
	case PUZZLE_DIRECTION_WEST:
		return IsBlockInDirectionSimple(x - 1, z, PUZZLE_DIRECTION_EAST);
	}
	return false;
}

bool32_t PuzzleGame::IsBlockInDirectionSimple(int x, int z, int direction)
{
	if (x >= PUZZLE_LARGE_GRID_SIZE || x < 0 || z >= PUZZLE_LARGE_GRID_SIZE || z < 0)
	{
		return true;
	}
	if (direction == PUZZLE_DIRECTION_NORTH)
	{
		return GetMaze()[PUZZLE_LARGE_GRID_SIZE - 1 - z][x] == PUZZLE_MAZE_FENCE_HORIZONTAL ||
		       GetMaze()[PUZZLE_LARGE_GRID_SIZE - 1 - z][x] == PUZZLE_MAZE_FENCE_BOTH;
	}
	if (direction == PUZZLE_DIRECTION_EAST)
	{
		return GetMaze()[PUZZLE_LARGE_GRID_SIZE - 1 - z][x] == PUZZLE_MAZE_FENCE_VERTICAL ||
		       GetMaze()[PUZZLE_LARGE_GRID_SIZE - 1 - z][x] == PUZZLE_MAZE_FENCE_BOTH;
	}
	return true;
}

void PuzzleGame::InitTheseus()
{
	int i;
	int j;

	ScaledSin /= PUZZLE_LION_SHEEP_SCALE_DIVISOR;
	ScaledCos /= PUZZLE_LION_SHEEP_SCALE_DIVISOR;
	GoalWalkState = PUZZLE_WALK_STATE_TURN;
	WalkState = PUZZLE_WALK_STATE_TURN;
	for (i = 0; i < GetGridSize() + 1; i++)
	{
		for (j = 0; j < GetGridSize() + 1; j++)
		{
			if (j != GetGridSize() && IsBlockInDirectionSimple(i - 1, j, PUZZLE_DIRECTION_EAST))
			{
				Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j] = CreateFenceForPos(i, j, true);
				Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j]->Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
			}
			if (i != GetGridSize() && IsBlockInDirectionSimple(i, j - 1, PUZZLE_DIRECTION_NORTH))
			{
				Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j] = CreateFenceForPos(i, j, false);
				Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j]->Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
			}
		}
	}
	CornerTrees[0] = Tree::Create(GetPosForObject(0, 0), &GTreeInfo::Infos[TREE_INFO_PALM], NULL, 1.0f, 0.0f, 1.0f);
	CornerTrees[1] = Tree::Create(GetPosForObject(GetGridSize() * 2, GetGridSize() * 2),
	                              &GTreeInfo::Infos[TREE_INFO_PALM], NULL, 1.0f, 0.0f, 1.0f);
	CornerTrees[2] =
		Tree::Create(GetPosForObject(GetGridSize() * 2, 0), &GTreeInfo::Infos[TREE_INFO_PALM], NULL, 1.0f, 0.0f, 1.0f);
	CornerTrees[3] =
		Tree::Create(GetPosForObject(0, GetGridSize() * 2), &GTreeInfo::Infos[TREE_INFO_PALM], NULL, 1.0f, 0.0f, 1.0f);
	for (i = 0; i < 4; i++)
	{
		if (CornerTrees[i] != NULL)
		{
			CornerTrees[i]->SetControlledByScript(true);
		}
	}
	int width = GetGridSize() * 2 + 2;
	int height = GetGridSize() * 2 + 2;
	SideLanterns[0] = GStreetLantern::Create(GetPosForObject(width / 2 - 2, 0),
	                                         &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_STREET_LANTERN]);
	SideLanterns[1] = GStreetLantern::Create(GetPosForObject(width - 2, height / 2 - 2),
	                                         &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_STREET_LANTERN]);
	SideLanterns[2] = GStreetLantern::Create(GetPosForObject(width / 2 - 2, height - 2),
	                                         &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_STREET_LANTERN]);
	SideLanterns[3] = GStreetLantern::Create(GetPosForObject(0, height / 2 - 2),
	                                         &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_STREET_LANTERN]);
	ResetToStartConfig();
}

void PuzzleGame::ResetToStartConfig()
{
	if (GameType == SCRIPT_PUZZLE_GAME_TYPE_TOTEM_1 || GameType == SCRIPT_PUZZLE_GAME_TYPE_TOTEM_2 ||
	    GameType == SCRIPT_PUZZLE_GAME_TYPE_TOTEM_3 || GameType == SCRIPT_PUZZLE_GAME_TYPE_TOTEM_4)
	{
		InitTotem();
		return;
	}
	if (TiltGoal != NULL && TiltGoal->IsAvailable())
	{
		GoolooGooloo(TiltGoal);
		TiltGoal->ToBeDeleted(false);
	}
	if (Goal != NULL && Goal->IsAvailable())
	{
		GoolooGooloo(Goal);
		Goal->ToBeDeleted(false);
	}
	if (Walker != NULL && Walker->IsAvailable())
	{
		GoolooGooloo(Walker);
		Walker->ToBeDeleted(false);
	}
	Walker = NULL;
	TiltGoal = NULL;
	Goal = NULL;
	CellX = GetStartCellX();
	CellY = GetStartCellY();
	TiltCellX = GetStartTiltCellX();
	TiltCellY = GetStartTiltCellY();
	if (GameType == SCRIPT_PUZZLE_GAME_TYPE_THESIUS1 || GameType == SCRIPT_PUZZLE_GAME_TYPE_THESIUS2)
	{
		Goal = NEW(2717) PuzzleVillager(GetPosForObject(CellX * 2 + 1, CellY * 2 + 1),
		                                &GAnimalInfo::GetInfo()[ANIMAL_INFO_PUZZLE_VILLAGER], PUZZLE_THESEUS_AGE);
	}
	else
	{
		TiltGoal = NEW(2720) PuzzleSheep(GetPosForObject(CellX * 2 + 1, CellY * 2 + 1),
		                                 &GAnimalInfo::GetInfo()[ANIMAL_INFO_PUZZLE_SHEEP], PUZZLE_THESEUS_AGE);
	}
	Walker = NEW(2722) PuzzleLion(GetPosForObject(TiltCellX * 2 + 1, TiltCellY * 2 + 1),
	                              &GAnimalInfo::GetInfo()[ANIMAL_INFO_PUZZLE_WOLF], PUZZLE_THESEUS_AGE);
	if (Goal != NULL)
	{
		Goal->CallVirtualFunctionsForCreation(GetPosForObject(TiltCellX * 2 + 1, TiltCellY * 2 + 1));
		Goal->SetIndestructable(true);
	}
	if (Walker != NULL)
	{
		Walker->CallVirtualFunctionsForCreation(GetPosForObject(TiltCellX * 2 + 1, TiltCellY * 2 + 1));
		Walker->SetIndestructable(true);
	}
	if (TiltGoal != NULL)
	{
		TiltGoal->CallVirtualFunctionsForCreation(GetPosForObject(CellX * 2 + 1, CellY * 2 + 1));
		TiltGoal->SetIndestructable(true);
	}
	if (GameType == SCRIPT_PUZZLE_GAME_TYPE_THESIUS1 || GameType == SCRIPT_PUZZLE_GAME_TYPE_THESIUS2)
	{
		GParticleContainer::CreateSpotVisualWithSpecifiedDuration(Goal->Pos, SPOT_VISUAL_CREATURE_TARGET, 2.0f,
		                                                          PUZZLE_THESEUS_SPOT_DURATION, NULL);
	}
	else
	{
		GParticleContainer::CreateSpotVisualWithSpecifiedDuration(TiltGoal->Pos, SPOT_VISUAL_CREATURE_TARGET, 2.0f,
		                                                          PUZZLE_THESEUS_SPOT_DURATION, NULL);
	}
	GParticleContainer::CreateSpotVisualWithSpecifiedDuration(Walker->Pos, SPOT_VISUAL_CREATURE_TARGET, 2.0f,
	                                                          PUZZLE_THESEUS_SPOT_DURATION, NULL);
}

void PuzzleGame::InitHanoi()
{
	int i;

	ScaledSin *= 2;
	ScaledCos *= 2;
	for (i = 0; i < PUZZLE_HANOI_PEG_COUNT; i++)
	{
		Pegs[i] = HanoiBlock::Create(this, GetPosForObject(0, i),
		                             &GMobileObjectInfo::GetInfo()[MOBILE_OBJECT_HANOI_PUZZLE_BASE], NULL, 0.0f, 1.0f);
	}
	MapCoords pos = GetPosForObject(0, 0);
	float     baseHeight = Pegs[0]->GetHanoiHeight();
	pos.altitude += baseHeight;
	Blocks[0] = HanoiBlock::Create(this, pos, &GMobileObjectInfo::GetInfo()[MOBILE_OBJECT_HANOI_PUZZLE_PART1], NULL,
	                               0.0f, 1.0f);
	pos.altitude += Blocks[0]->GetHanoiHeight();
	Blocks[1] = HanoiBlock::Create(this, pos, &GMobileObjectInfo::GetInfo()[MOBILE_OBJECT_HANOI_PUZZLE_PART2], NULL,
	                               0.0f, 1.0f);
	pos.altitude += Blocks[1]->GetHanoiHeight();
	Blocks[2] = HanoiBlock::Create(this, pos, &GMobileObjectInfo::GetInfo()[MOBILE_OBJECT_HANOI_PUZZLE_PART3], NULL,
	                               0.0f, 1.0f);
	pos.altitude += Blocks[2]->GetHanoiHeight();
	Blocks[3] = HanoiBlock::Create(this, pos, &GMobileObjectInfo::GetInfo()[MOBILE_OBJECT_HANOI_PUZZLE_PART4], NULL,
	                               0.0f, 1.0f);
	for (i = 0; i < PUZZLE_HANOI_BLOCK_COUNT; i++)
	{
		if (i != 0)
		{
			Blocks[i]->Game3dObject->SetShadowOnTexture(false);
		}
		else
		{
			Blocks[i]->Game3dObject->Flags2 |= LH3D_OBJECT_FLAGS2_UPDATES_LAND_TEXTURE;
		}
	}
	Pegs[0]->BlockAbove = Blocks[0];
	Blocks[0]->BlockAbove = Blocks[1];
	Blocks[1]->BlockAbove = Blocks[2];
	Blocks[2]->BlockAbove = Blocks[3];
	Blocks[3]->BlockAbove = NULL;
	Blocks[0]->BlockBelow = Pegs[0];
	Blocks[1]->BlockBelow = Blocks[0];
	Blocks[2]->BlockBelow = Blocks[1];
	Blocks[3]->BlockBelow = Blocks[2];
}

HanoiBlock* HanoiBlock::Create(PuzzleGame* puzzle, const MapCoords& coords, const GMobileObjectInfo* info,
                               Object* parent, float y_angle, float scale)
{
	HanoiBlock* block = NEW(2822) HanoiBlock(puzzle, coords, info, parent, y_angle, scale);
	if (block != NULL)
	{
		block->CallVirtualFunctionsForCreation(coords);
		return block;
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
		uint32_t sample = GRand::LocalRand(HANOI_PICK_UP_SAY_COUNT) + HELP_TEXT_BEACH_PUZZLE_09;
		GScript::SaySoundEffect(sample, false, false, NULL);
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

bool32_t PuzzleGame::InterfaceClickForChess(const MapCoords& coords)
{
	if (!Chess::Active)
	{
		return true;
	}

	long  clickX = coords.WholeX();
	long  originX = Chess::Game->GetPosForObject(0, 0).WholeX();
	long  clickZ = coords.WholeZ();
	long  originZ = Chess::Game->GetPosForObject(0, 0).WholeZ();
	float dz = (int)(clickZ - originZ);
	float dx = (int)(clickX - originX);
	long  x = (long)((Chess::Game->ScaledCos * dx - Chess::Game->ScaledSin * dz) /
	                 (Chess::Game->Scale * Chess::Game->Scale * PUZZLE_CHESS_SCALED_ONE * PUZZLE_CHESS_SCALED_ONE)) /
	          2;
	long  z = (long)((Chess::Game->ScaledSin * dx + Chess::Game->ScaledCos * dz) /
	                 (Chess::Game->Scale * Chess::Game->Scale * PUZZLE_CHESS_SCALED_ONE * PUZZLE_CHESS_SCALED_ONE)) /
	          2;

	LHLinkedNode<Living*>* node;
	Living*                piece = NULL;
	for (node = Chess::Pions[0].GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->GetBoxXForChessGame() == x && node->payload->GetBoxZForChessGame() == z)
		{
			piece = node->payload;
			break;
		}
	}
	if (piece == NULL)
	{
		for (node = Chess::Pions[1].GetStart(); node != NULL; node = node->next.Get())
		{
			if (node->payload->GetBoxXForChessGame() == x && node->payload->GetBoxZForChessGame() == z)
			{
				piece = node->payload;
				break;
			}
		}
	}
	if (piece != NULL && piece->IsLiving())
	{
		if (Chess::SelectedPion != NULL)
		{
			if (Chess::SelectedVisual != NULL)
			{
				Chess::SelectedVisual->ToBeDeleted(false);
				Chess::SelectedVisual = NULL;
			}
		}
		else
		{
			if (Chess::SelectedVisual != NULL)
			{
				Chess::SelectedVisual->ToBeDeleted(false);
				Chess::SelectedVisual = NULL;
			}
			Chess::SelectedPion = piece;
			Chess::SelectedVisual =
				GParticleContainer::CreateSpotVisual(piece->Pos, SPOT_VISUAL_CREATURE_TARGET, 1.0f, NULL);
			return true;
		}
	}
	if (Chess::SelectedPion == NULL)
	{
		return true;
	}
	if (Chess::SelectedVisual != NULL)
	{
		Chess::SelectedVisual->ToBeDeleted(false);
		Chess::SelectedVisual = NULL;
	}

	Living* selected = Chess::SelectedPion;
	if (selected != NULL && (x != selected->GetBoxXForChessGame() || z != selected->GetBoxZForChessGame()))
	{
		for (node = Chess::Pions[(uint8_t)selected->GetTeamForChessGame()].GetStart(); node != NULL;
		     node = node->next.Get())
		{
			if (node->payload->GetBoxXForChessGame() == x && node->payload->GetBoxZForChessGame() == z)
			{
				Chess::SelectedPion = NULL;
				return true;
			}
		}

		bool32_t attack = false;
		Living*  victim = NULL;
		for (node = Chess::Pions[((uint8_t)selected->GetTeamForChessGame() + 1) % 2].GetStart(); node != NULL;
		     node = node->next.Get())
		{
			if (node->payload->GetBoxXForChessGame() == x && node->payload->GetBoxZForChessGame() == z)
			{
				if (Chess::SelectedVisual != NULL)
				{
					Chess::SelectedVisual->ToBeDeleted(false);
					Chess::SelectedVisual = NULL;
				}
				victim = node->payload;
				attack = true;
				break;
			}
		}

		bool32_t allowed;
		if (x > PUZZLE_LARGE_GRID_SIZE - 1 || z > PUZZLE_LARGE_GRID_SIZE - 1)
		{
			allowed = false;
		}
		else if (attack == true)
		{
			allowed = selected->AttackAllowedForChessGame(x, z);
		}
		else
		{
			allowed = selected->MoveAllowedForChessGame(x, z);
		}
		if (!allowed)
		{
			Chess::SelectedPion = NULL;
			return true;
		}

		selected->SetBoxXForChessGame(x);
		selected->SetBoxZForChessGame(z);
		selected->Pos = Chess::Game->GetPosForObject(selected->GetBoxXForChessGame() * 2 + 1,
		                                             selected->GetBoxZForChessGame() * 2 + 1);
		Chess::SelectedVisual = GParticleContainer::CreateSpotVisualWithSpecifiedDuration(
			Chess::Game->GetPosForObject(selected->GetBoxXForChessGame() * 2 + 1,
		                                 selected->GetBoxZForChessGame() * 2 + 1),
			SPOT_VISUAL_CREATURE_TARGET, 1.0f, 3, NULL);
		if (attack)
		{
			victim->ToBeDeleted(false);
			Chess::Pions[(uint8_t)victim->GetTeamForChessGame()].Remove(victim);
		}
	}
	Chess::SelectedPion = NULL;
	return true;
}

void PuzzleGame::ProcessChess() {}

void PuzzleGame::CreatePion(char team, long x, long z, char type)
{
	int      gridX = x * 2 + 1;
	int      gridZ = z * 2 + 1;
	uint16_t angles[2] = {GAME_ANGLE_QUARTER_TURN, GAME_ANGLE_QUARTER_TURN * 3};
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

void PuzzleGame::InitChess()
{
	ChessGame = NEW(3790) Chess();
	Chess::Game = this;
	Chess::Active = true;
	ScaledSin /= PUZZLE_LION_SHEEP_SCALE_DIVISOR;
	ScaledCos /= PUZZLE_LION_SHEEP_SCALE_DIVISOR;
	for (int i = 0; i < PUZZLE_LARGE_GRID_SIZE; i++)
	{
		for (int j = 0; j < PUZZLE_LARGE_GRID_SIZE; j++)
		{
			if (j != GetGridSize())
			{
				Fences[PUZZLE_FENCE_DIRECTION_VERTICAL][i][j] = CreateFenceForPos(i, j, true);
			}
			if (i != GetGridSize())
			{
				Fences[PUZZLE_FENCE_DIRECTION_HORIZONTAL][i][j] = CreateFenceForPos(i, j, false);
			}
			if (j == 1)
			{
				CreatePion(0, i, j, CHESS_PIECE_TYPE_PION);
			}
			else if (j == PUZZLE_LARGE_GRID_SIZE - 2)
			{
				CreatePion(1, i, j, CHESS_PIECE_TYPE_PION);
			}
			else if (j == 0 || j == PUZZLE_LARGE_GRID_SIZE - 1)
			{
				char team;
				if (j == 0)
				{
					team = 0;
				}
				else
				{
					team = 1;
				}
				switch (i)
				{
				case 0:
				case 7:
					CreatePion(team, i, j, CHESS_PIECE_TYPE_TOWER);
					break;
				case 1:
				case 6:
					CreatePion(team, i, j, CHESS_PIECE_TYPE_KNIGHT);
					break;
				case 2:
				case 5:
					CreatePion(team, i, j, CHESS_PIECE_TYPE_MAD);
					break;
				case 3:
					CreatePion(team, i, j, CHESS_PIECE_TYPE_QUEEN);
					break;
				case 4:
					CreatePion(team, i, j, CHESS_PIECE_TYPE_KING);
					break;
				}
			}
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

MESH_LIST ChessPion::GetMesh()
{
	return MSH_A_SHEEP_1;
}

MESH_LIST ChessTower::GetMesh()
{
	return MSH_A_LION_1;
}

MESH_LIST ChessKnight::GetMesh()
{
	return MSH_A_HORSE_1;
}

MESH_LIST ChessMad::GetMesh()
{
	return MSH_A_COW_1;
}

MESH_LIST ChessQueen::GetMesh()
{
	return MSH_A_TORTOISE_1;
}

MESH_LIST ChessKing::GetMesh()
{
	return MSH_A_PIG_1;
}
