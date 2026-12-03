#include "ColourConstants.h" /* For White */
#include "GameTimeConstants.h"
#include "PuzzleGame.h"
#include "AbodeInfo.h"
#include "Game.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "HanoiBlock.h"
#include "Living.h"
#include "Mist.h"
#include "ParticleContainer.h"
#include "Tree.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For LHSinTable */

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

void ChessPion::ToBeDeleted(bool32_t delete_now)
{
	Object::ToBeDeleted(false);
}

void ChessPion::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::CallVirtualFunctionsForCreation(coords);
}

uint32_t ChessPion::SaveObject(LHOSFile& file, const MapCoords* coords)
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
		file.ReadIt(field_0x68);
		return true;
	}
	return false;
}

bool32_t PuzzleMobileObject::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WriteIt(field_0x68);
		return true;
	}
	return false;
}
