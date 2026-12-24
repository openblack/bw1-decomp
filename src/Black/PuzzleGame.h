#ifndef BW1_DECOMP_PUZZLE_GAME_INCLUDED_H
#define BW1_DECOMP_PUZZLE_GAME_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h>        /* For enum IMMERSION_EFFECT_TYPE */
#include <chlasm/GStates.h>     /* For enum VILLAGER_STATES */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_PUZZLE_GAME_TYPE */
#include <re_common.h>          /* For bool32_t */

#include <LH3DDivers.h>                                 /* For class FishRush */
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h> /* For struct LH3DMapCoords */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>         /* For class LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHListHead.h>           /* For struct LHListHead */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>           /* For struct LHListNode */

#include "Animal.h"           /* For struct Animal */
#include "AnimalCow.h"        /* For struct Cow */
#include "AnimalHorse.h"      /* For struct Horse */
#include "AnimalLion.h"       /* For struct Lion */
#include "AnimalPig.h"        /* For struct Pig */
#include "AnimalSheep.h"      /* For struct Sheep */
#include "AnimalTortoise.h"   /* For struct Tortoise */
#include "AnimalWolf.h"       /* For struct Wolf */
#include "AnimatedStatic.h"   /* For struct AnimatedStatic */
#include "GameThingWithPos.h" /* For struct GameThingWithPos */
#include "MobileObject.h"     /* For struct MobileObject */
#include "Object.h"           /* For enum FOOD_TYPE */
#include "PileFood.h"         /* For struct PileFood */
#include "Totem.h"            /* For struct Totem */

#define HANOI_STABLE_TICKS                5
#define HANOI_PICK_UP_SAY_COUNT           8
#define PUZZLE_TOTEM_DEFAULT_MAX_HEIGHT   100
#define PUZZLE_TOTEM_GOAL_HEIGHT          4
#define PUZZLE_TOTEM_HEIGHT_BLEND_TICKS   5
#define PUZZLE_TOTEM_COUNT                6
#define PUZZLE_HANOI_PEG_COUNT            3
#define PUZZLE_HANOI_BLOCK_COUNT          4
#define PUZZLE_TREE_GRID_SIZE             3
#define PUZZLE_FENCE_GRID_SIZE            9
#define PUZZLE_LION_SHEEP_ARMY_SIZE       8
#define PUZZLE_TILT_TOTEM_COUNT           5
#define PUZZLE_IMMERSION_SLOT_COUNT       0x12
#define PUZZLE_IMMERSION2_SLOT_COUNT      0x14
#define PUZZLE_IMMERSION2_ITEM_COUNT      8
#define PUZZLE_WAY_GOOD                   1
#define PUZZLE_WAY_EVIL                   2
#define PUZZLE_SMALL_GRID_SIZE            7
#define PUZZLE_TREE_SHUFFLE_COUNT         7
#define PUZZLE_LION_SHEEP_SCALE_DIVISOR   5
#define PUZZLE_LION_SHEEP_AGE             20
#define PUZZLE_THESEUS_AGE                20
#define PUZZLE_THESEUS_SPEED              4.0f
#define PUZZLE_TREE_GROW_AMOUNT           0.05f
#define PUZZLE_HANOI_SEARCH_SPIRAL_COUNT  9
#define PUZZLE_HANOI_SEARCH_DISTANCE      10.0
#define PUZZLE_FISH_NET_RADIUS            11.0f
#define PUZZLE_FISH_TARGET                30
#define PUZZLE_FISH_DURATION              500
#define PUZZLE_FISH_RUSH_OFFSET           12.0f
#define PUZZLE_GRAIN_RESOURCE             10
#define PUZZLE_GRAIN_ROW_SIZE             4
#define PUZZLE_IMMERSION_SEED_MULTIPLIER  795587
#define PUZZLE_IMMERSION_RAND_RANGE       65535
#define PUZZLE_IMMERSION_ANGLE_RANGE      205884
#define PUZZLE_IMMERSION_WINNING_MUSHROOM 8
#define PUZZLE_CHESS_SCALED_ONE           (0x10000 / PUZZLE_LION_SHEEP_SCALE_DIVISOR)
#define PUZZLE_IMMERSION_SCALED_ONE       (0x10000 / 2)
#define PUZZLE_IMMERSION2_ALTAR_X         3
#define PUZZLE_IMMERSION2_ALTAR_Y         -2
#define PUZZLE_THESEUS_SPOT_DURATION      10
#define PUZZLE_MAZE_FENCE_HORIZONTAL      '\xAF'
#define PUZZLE_MAZE_FENCE_VERTICAL        '|'
#define PUZZLE_MAZE_FENCE_BOTH            '\xAC'
#define PUZZLE_TREE_ANIMAL_AGE            20
#define PUZZLE_TREE_FLOCK_DOMAIN_RADIUS   25
#define PUZZLE_TREE_FLOCK_DISTANCE        24
#define PUZZLE_LARGE_GRID_SIZE            8
#define CHESS_BOARD_SIZE                  8
#define CHESS_PION_START_ROW              1
#define CHESS_PIECE_SCALE                 2.0f
#define CHESS_PIECE_AGE                   20
#define PUZZLE_TREE_MIST_RED              0x3B
#define PUZZLE_TREE_MIST_BLUE             0x8B
#define PUZZLE_TREE_MIST_GREEN            0x65
#define PUZZLE_TREE_MIST_ALPHA            0x14
#define PUZZLE_TREE_MIST_HEIGHT_SCALE     4.0f

enum CHESS_PIECE_TYPE
{
	CHESS_PIECE_TYPE_PION,
	CHESS_PIECE_TYPE_TOWER,
	CHESS_PIECE_TYPE_KNIGHT,
	CHESS_PIECE_TYPE_MAD,
	CHESS_PIECE_TYPE_QUEEN,
	CHESS_PIECE_TYPE_KING
};

enum PUZZLE_FENCE_DIRECTION
{
	PUZZLE_FENCE_DIRECTION_VERTICAL,
	PUZZLE_FENCE_DIRECTION_HORIZONTAL,
	PUZZLE_FENCE_DIRECTION_COUNT
};

enum PUZZLE_ARMY
{
	PUZZLE_ARMY_LION,
	PUZZLE_ARMY_SHEEP,
	PUZZLE_ARMY_COUNT
};

enum PUZZLE_DIRECTION
{
	PUZZLE_DIRECTION_INVALID = -2,
	PUZZLE_DIRECTION_NONE = -1,
	PUZZLE_DIRECTION_NORTH = 0,
	PUZZLE_DIRECTION_EAST = 1,
	PUZZLE_DIRECTION_SOUTH = 2,
	PUZZLE_DIRECTION_WEST = 3
};

enum PUZZLE_WALK_STATE
{
	PUZZLE_WALK_STATE_TURN,
	PUZZLE_WALK_STATE_MOVE,
	PUZZLE_WALK_STATE_ARRIVED
};

// Forward Declares

class Abode;
class Base;
struct ControlHandUpdateInfo;
class Creature;
class GInterfaceStatus;
class GParticleContainer;
class GPlayer;
class GStreetLantern;
class GameOSFile;
class GameThing;
class HanoiBlock;
class LHOSFile;
class Living;
struct MapCoords;
class Mist;
class MobileStatic;
class MultiMapFixed;
class Object;
class PaintBrush;
struct PhysOb;
class PhysicsObject;
class PlannedMultiMapFixed;
class PuzzleGame;
class PuzzleLion;
class PuzzleSheep;
class PuzzleTotem;
class PuzzleMobileObject;
class PuzzleGrain;
class PuzzleVillager;
struct RPHolder;
class Tree;

class ChessPiece;

class Chess
{
public:
	// BW1W120 00d4eed0 BW1M119 01a22590
	static LHLinkedList<Living*> Pions[2];
	// BW1W120 00d4ef04 BW1M119 01a225b4
	static Living* SelectedPion;
	// BW1W120 00d4ef08 BW1M119 01a225b0
	static PuzzleGame* Game;
	// BW1W120 00d4ef0c BW1M119 01a225ac
	static GParticleContainer* SelectedVisual;
	// BW1W120 00d4ef10 BW1M119 01a2258c
	static bool32_t Active;

	// BW1W120 006dc9f0 BW1M119 0112ae80
	static Living* GetPionAtPosition(long x, long z);

	// BW1W120 006dc9e0 BW1M119 inlined
	Chess();
};

class PuzzleGame : public GameThingWithPos
{
public:
	// BW1W120 00d4eee8 BW1M119 01a225b8
	static LH3DMapCoords AppliedMapPos;
	// BW1W120 00d4ef14 BW1M119 01b4698c
	static int Reserved;
	// BW1W120 00c09860 BW1M119 016d45ec
	static float TotemScale;
	// BW1W120 006d6680 BW1M119 011366f0
	static PuzzleGame* Create(const MapCoords& coords, SCRIPT_PUZZLE_GAME_TYPE type, uint16_t y_angle, float scale);

	Chess*                    ChessGame;
	LHListNode<PuzzleGame>    next;
	GParticleContainer*       SpotVisual;
	LHListHead<PaintBrush>    PaintBrushes;
	bool32_t                  Complete;
	uint16_t                  Heading;
	uint16_t                  GoalHeading;
	uint16_t                  WalkState;
	uint16_t                  GoalWalkState;
	SCRIPT_PUZZLE_GAME_TYPE   GameType;
	int8_t                    TreeStates[PUZZLE_TREE_GRID_SIZE][PUZZLE_TREE_GRID_SIZE];
	Tree*                     Trees[PUZZLE_TREE_GRID_SIZE][PUZZLE_TREE_GRID_SIZE];
	Mist*                     Mists[PUZZLE_TREE_GRID_SIZE][PUZZLE_TREE_GRID_SIZE];
	Animal*                   Animals[PUZZLE_TREE_GRID_SIZE][PUZZLE_TREE_GRID_SIZE];
	Tree*                     CornerTrees[4];
	GStreetLantern*           SideLanterns[4];
	GParticleContainer*       SpotVisuals[PUZZLE_TOTEM_COUNT];
	MobileStatic*             Fences[PUZZLE_FENCE_DIRECTION_COUNT][PUZZLE_FENCE_GRID_SIZE][PUZZLE_FENCE_GRID_SIZE];
	MobileObject*             Altar;
	float                     Scale;
	uint16_t                  YAngle;
	int32_t                   ScaledCos;
	int32_t                   ScaledSin;
	PuzzleTotem*              Totems[PUZZLE_TOTEM_COUNT];
	HanoiBlock*               Pegs[PUZZLE_HANOI_PEG_COUNT];
	HanoiBlock*               Blocks[PUZZLE_HANOI_BLOCK_COUNT];
	int32_t                   TotemHeights[PUZZLE_TOTEM_COUNT];
	int32_t                   CellX;
	int32_t                   CellY;
	int32_t                   TiltCellX;
	int32_t                   TiltCellY;
	Living*                   Walker;
	PuzzleSheep*              TiltGoal;
	PuzzleVillager*           Goal;
	FishRush*                 FishRush1;
	FishRush*                 FishRush2;
	FishRush::Challenge*      FishChallenge;
	int32_t                   HanoiStableCount;
	PuzzleLion*               Lions[PUZZLE_LION_SHEEP_ARMY_SIZE];
	PuzzleSheep*              Sheep[PUZZLE_LION_SHEEP_ARMY_SIZE];
	int32_t                   ArmyPositions[PUZZLE_ARMY_COUNT][PUZZLE_LION_SHEEP_ARMY_SIZE];
	int32_t                   Way;
	PuzzleGrain*              Immersion2Slots[PUZZLE_IMMERSION2_SLOT_COUNT];
	PuzzleMobileObject*       ImmersionSlots[PUZZLE_IMMERSION_SLOT_COUNT];
	int32_t                   Immersion2TreeNodes[PUZZLE_IMMERSION2_SLOT_COUNT];
	SCRIPT_PUZZLE_GAME_STATUS ImmersionStatus;
	uint32_t                  field_0x580;
	bool32_t                  GameBegun;

	// Override methods

	// BW1W120 006d6ff0 BW1M119 01135110
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00561b60 BW1M119 0113c5e0
	virtual char* GetDebugText() { return "PuzzleGame: "; }
	// BW1W120 006d9d40 BW1M119 0112fc40
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006d96c0 BW1M119 011305d0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00561b50 BW1M119 0113c5a0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PUZZLE_GAME; }
	// BW1W120 00561b10 BW1M119 0113c480
	virtual MapCoords GetPos() { return Pos; }
	// BW1W120 00561b30 BW1M119 0113c520
	virtual const char* GetText() { return "PuzzleGame"; }
	// BW1W120 00561b40 BW1M119 0113c560
	virtual bool32_t IsPuzzleGame() { return true; }
	// BW1W120 006d6cb0 BW1M119 01135ab0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);

	// BW1W120 006d61d0 BW1M119 01136800
	PuzzleGame(const MapCoords& coords, SCRIPT_PUZZLE_GAME_TYPE type, uint16_t y_angle, float scale);
	// BW1W120 inlined BW1M119 inlined
	PuzzleGame() { HanoiStableCount = HANOI_STABLE_TICKS; }

	// Non-virtual methods

	// BW1W120 006d7480 BW1M119 01132350
	void Process();
	// BW1W120 006d8b00 BW1M119 01131790
	void ProcessTheSius();
	// BW1W120 006d6cc0 BW1M119 01135550
	void FullDelete(bool32_t delete_now);
	// BW1W120 006d66e0 BW1M119 01135b10
	bool32_t IsComplete();
	// BW1W120 006dc070 BW1M119 0112c1f0
	uint32_t GetPuzzleGameStatus();
	// BW1W120 006db160 BW1M119 0112d790
	void ResetToStartConfig();
	// BW1W120 006d9290 BW1M119 01131640
	MapCoords GetPosForObject(int x, int y);
	// BW1W120 006d92f0 BW1M119 01131530
	void TogglePt(int x, int z);
	// BW1W120 006d9360 BW1M119 inlined
	int GetTreeInfoForState(int state);
	// BW1W120 006d93a0 BW1M119 inlined
	float GetTreeTargetScaleForState(int state);
	// BW1W120 006d93e0 BW1M119 01131350
	Tree* CreateTreeForPos(int x, int z);
	// BW1W120 006d9450 BW1M119 01131290
	void ChangePt(int x, int z);
	// BW1W120 006d94a0 BW1M119 01130f60
	void InitTrees();
	// BW1W120 006d96b0 BW1M119 null
	bool32_t CanTogglePt(int x, int z);
	// BW1W120 006da350 BW1M119 0112f920
	void InitTotem();
	// BW1W120 006da520 BW1M119 inlined
	const int (*GetTotemLinkTable())[PUZZLE_TOTEM_COUNT];
	// BW1W120 006dab00 BW1M119 inlined
	const char (*GetMaze())[PUZZLE_FENCE_GRID_SIZE];
	// BW1W120 006dab60 BW1M119 inlined
	int GetStartCellX();
	// BW1W120 006daba0 BW1M119 inlined
	int GetStartCellY();
	// BW1W120 006dabe0 BW1M119 inlined
	int GetStartTiltCellX();
	// BW1W120 006dac20 BW1M119 inlined
	int GetStartTiltCellY();
	// BW1W120 006dac60 BW1M119 inlined
	bool32_t IsBlockInDirection(int x, int z, int direction);
	// BW1W120 006dacd0 BW1M119 0112e960
	bool32_t IsBlockInDirectionSimple(int x, int z, int direction);
	// BW1W120 006dad50 BW1M119 0112e210
	void InitTheseus();
	// BW1W120 006db020 BW1M119 0112e0a0
	MobileStatic* CreateFenceForPos(int x, int z, bool32_t vertical);
	// BW1W120 006db520 BW1M119 inlined
	int GetGridSize();
	// BW1W120 006db570 BW1M119 0112d400
	void InitHanoi();
	// BW1W120 006dba80 BW1M119 0112cc70
	void InitLionSheep();
	// BW1W120 006dbba0 BW1M119 0112cbf0
	MapCoords GetLionArmyPosition(int index);
	// BW1W120 006dbbd0 BW1M119 0112cb00
	MapCoords GetSheepArmyPosition(int index);
	// BW1W120 006dbc10 BW1M119 0112c970
	void CreateSheep(int index);
	// BW1W120 006dbcf0 BW1M119 0112c7e0
	void CreateLion(int index);
	// BW1W120 006dbdd0 BW1M119 0112c6d0
	void InitImmersionOther();
	// BW1W120 006dc030 BW1M119 0112c2d0
	MapCoords GetGrainPos(int index);
	// BW1W120 006dc140 BW1M119 0112bf70
	void CreateGrainForPos(int index);
	// BW1W120 006dc220 BW1M119 0112be90
	void CreateAltar();
	// BW1W120 006dc270 BW1M119 0112bd90
	void InitImmersion();
	// BW1W120 006dc2d0 BW1M119 0112bad0
	void CreateImmersionMushroomRing(int index);
	// BW1W120 006dc420 BW1M119 0112b7e0
	MapCoords GetImmersionMushroomPos(int index);
	// BW1W120 006d71d0 BW1M119 01134e30
	void RecreateFences();
	// BW1W120 006d7330 BW1M119 01134cc0
	void RecreateHanoiBlock(HanoiBlock*& block);
	// BW1W120 006dc560 BW1M119 0112b390
	void ProcessImmersion();
	// BW1W120 006dc740 BW1M119 0112afc0
	void ProcessImmersion2();
	// BW1W120 006dd7d0 BW1M119 01128ba0
	void InitChess();
	// BW1W120 006dcb90 BW1M119 0112a2b0
	static bool32_t InterfaceClickForChess(const MapCoords& coords);
	// BW1W120 006dcfc0 BW1M119 null
	void ProcessChess();
	// BW1W120 006dcfd0 BW1M119 01128e80
	void CreatePion(char team, long x, long z, char type);
};

// BW1W120 006d7400 BW1M119 01134b90
void RecreateTotem(PuzzleTotem*& totem);

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
static_assert(sizeof(PuzzleGame) == 0x588, "Data type is of wrong size");
#endif

class ChessGamePuzzle : public GameThingWithPos
{
public:
	LHLinkedList<ChessPiece*> field_0x28[2];
	ChessPiece*               Board[CHESS_BOARD_SIZE][CHESS_BOARD_SIZE];

	// BW1W120 006ddde0 BW1M119 null
	static ChessGamePuzzle* Create(const MapCoords& coords);

	// Override methods

	// BW1W120 006dde30 BW1M119 null
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 006ddda0 BW1M119 null
	virtual const char* GetText();

	// BW1W120 006dde60 BW1M119 null
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);

	// BW1W120 006ddd50 BW1M119 null
	ChessGamePuzzle();
};

class ChessPiece : public AnimatedStatic
{
public:
	uint32_t field_0x98;

	// BW1W120 006ddf60 BW1M119 null
	static ChessPiece* Create(const MapCoords& coords, uint8_t team, uint8_t type);

	// Override methods

	// BW1W120 purecall BW1M119 null
	virtual CHESS_PIECE_TYPE GetPieceType() = 0;
	// BW1W120 006dde40 BW1M119 null
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 006dde50 BW1M119 null
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 006de260 BW1M119 null
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);

	// BW1W120 inlined BW1M119 null
	ChessPiece(const MapCoords& coords, const GFeatureInfo* info, float y_angle, float scale, float percent_built,
	           bool32_t under_construction)
		: AnimatedStatic(coords, info, y_angle, scale, percent_built, under_construction)
	{
	}
};

class ChessKing : public ChessPiece
{
public:
	// Override methods

	// BW1W120 006de3b0 BW1M119 null
	virtual CHESS_PIECE_TYPE GetPieceType() { return CHESS_PIECE_TYPE_KING; }

	// Non-virtual methods

	// BW1W120 006de4d0 BW1M119 null
	MESH_LIST GetMesh();

	// BW1W120 inlined BW1M119 null
	ChessKing(const MapCoords& coords, const GFeatureInfo* info, float y_angle, float scale, float percent_built,
	          bool32_t under_construction)
		: ChessPiece(coords, info, y_angle, scale, percent_built, under_construction)
	{
	}
};

class ChessKnight : public ChessPiece
{
public:
	// Override methods

	// BW1W120 006de2f0 BW1M119 null
	virtual CHESS_PIECE_TYPE GetPieceType() { return CHESS_PIECE_TYPE_KNIGHT; }

	// Non-virtual methods

	// BW1W120 006de4a0 BW1M119 null
	MESH_LIST GetMesh();

	// BW1W120 inlined BW1M119 null
	ChessKnight(const MapCoords& coords, const GFeatureInfo* info, float y_angle, float scale, float percent_built,
	            bool32_t under_construction)
		: ChessPiece(coords, info, y_angle, scale, percent_built, under_construction)
	{
	}
};

class ChessMad : public ChessPiece
{
public:
	// Override methods

	// BW1W120 006de330 BW1M119 null
	virtual CHESS_PIECE_TYPE GetPieceType() { return CHESS_PIECE_TYPE_MAD; }

	// Non-virtual methods

	// BW1W120 006de4b0 BW1M119 null
	MESH_LIST GetMesh();

	// BW1W120 inlined BW1M119 null
	ChessMad(const MapCoords& coords, const GFeatureInfo* info, float y_angle, float scale, float percent_built,
	         bool32_t under_construction)
		: ChessPiece(coords, info, y_angle, scale, percent_built, under_construction)
	{
	}
};

class ChessPion : public ChessPiece
{
public:
	// Override methods

	// BW1W120 006de270 BW1M119 null
	virtual CHESS_PIECE_TYPE GetPieceType() { return CHESS_PIECE_TYPE_PION; }

	// Non-virtual methods

	// BW1W120 006de480 BW1M119 null
	MESH_LIST GetMesh();

	// BW1W120 inlined BW1M119 null
	ChessPion(const MapCoords& coords, const GFeatureInfo* info, float y_angle, float scale, float percent_built,
	          bool32_t under_construction)
		: ChessPiece(coords, info, y_angle, scale, percent_built, under_construction)
	{
	}
};

class ChessQueen : public ChessPiece
{
public:
	// Override methods

	// BW1W120 006de370 BW1M119 null
	virtual CHESS_PIECE_TYPE GetPieceType() { return CHESS_PIECE_TYPE_QUEEN; }

	// Non-virtual methods

	// BW1W120 006de4c0 BW1M119 null
	MESH_LIST GetMesh();

	// BW1W120 inlined BW1M119 null
	ChessQueen(const MapCoords& coords, const GFeatureInfo* info, float y_angle, float scale, float percent_built,
	           bool32_t under_construction)
		: ChessPiece(coords, info, y_angle, scale, percent_built, under_construction)
	{
	}
};

class ChessTower : public ChessPiece
{
public:
	// Override methods

	// BW1W120 006de2b0 BW1M119 null
	virtual CHESS_PIECE_TYPE GetPieceType() { return CHESS_PIECE_TYPE_TOWER; }

	// Non-virtual methods

	// BW1W120 006de490 BW1M119 null
	MESH_LIST GetMesh();

	// BW1W120 inlined BW1M119 null
	ChessTower(const MapCoords& coords, const GFeatureInfo* info, float y_angle, float scale, float percent_built,
	           bool32_t under_construction)
		: ChessPiece(coords, info, y_angle, scale, percent_built, under_construction)
	{
	}
};

class PieceHorse : public Horse
{
public:
	// Override methods

	// BW1W120 0041d820 BW1M119 01139c80
	virtual bool32_t DecideWhatToDo() { return true; }
	// BW1W120 0041d830 BW1M119 01139cc0
	virtual uint32_t ProcessNeeds() { return 0; }
	// BW1W120 0041d840 BW1M119 01139d00
	virtual uint32_t CheckNeeds() { return ANIMAL_NEEDS_NONE; }
	// BW1W120 0041d850 BW1M119 01139d40
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PIECE_SHEEP; }
	// BW1W120 0041d860 BW1M119 01139d80
	virtual char* GetDebugText() { return "Animal: Horse for Puzzle"; }

	// BW1W120 inlined BW1M119 inlined
	PieceHorse() {}
	// BW1W120 inlined BW1M119 01129e20
	PieceHorse(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : Horse(coords, info, age) {}

	// Static methods

	// BW1W120 0041d7c0 BW1M119 inlined
	static PieceHorse* Create(const MapCoords& coords, const GAnimalInfo* info, unsigned long age);
};

class PieceLion : public Lion
{
public:
	// Override methods

	// BW1W120 004200a0 BW1M119 0117e450
	virtual uint32_t ProcessNeeds() { return false; }
	// BW1W120 004200b0 BW1M119 0117e490
	virtual uint32_t CheckNeeds() { return ANIMAL_NEEDS_NONE; }
	// BW1W120 004200c0 BW1M119 0117e4d0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PIECE_LION; }
	// BW1W120 004200d0 BW1M119 0117e510
	virtual char* GetDebugText() { return "Animal: Lion for Puzzle"; }
	// BW1W120 004200e0 BW1M119 0117e550
	virtual bool32_t CanBeFrighteningToCreature(Creature* creature) { return false; }
	// BW1W120 00420120 BW1M119 0117e5a0
	virtual bool32_t DecideWhatToDo();

	// BW1W120 inlined BW1M119 inlined
	PieceLion() {}
	// BW1W120 inlined BW1M119 inlined
	PieceLion(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : Lion(coords, info, age) {}

	// Static methods

	// BW1W120 00420040 BW1M119 0117e5e0
	static PieceLion* Create(const MapCoords& coords, const GAnimalInfo* info, unsigned long age);
};

class PiecePig : public Pig
{
public:
	// Override methods

	// BW1W120 0041da60 BW1M119 0113a090
	virtual uint32_t ProcessNeeds() { return 0; }
	// BW1W120 0041da70 BW1M119 0113a0d0
	virtual bool32_t DecideWhatToDo() { return true; }
	// BW1W120 0041da80 BW1M119 0113a110
	virtual uint32_t CheckNeeds() { return ANIMAL_NEEDS_NONE; }
	// BW1W120 0041da90 BW1M119 0113a150
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PIECE_SHEEP; }
	// BW1W120 0041daa0 BW1M119 0113a190
	virtual char* GetDebugText() { return "Animal: Pig for Puzzle"; }

	// BW1W120 inlined BW1M119 inlined
	PiecePig() {}
	// BW1W120 inlined BW1M119 011299a0
	PiecePig(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : Pig(coords, info, age) {}

	// Static methods

	// BW1W120 0041da00 BW1M119 inlined
	static PiecePig* Create(const MapCoords& coords, const GAnimalInfo* info, unsigned long age);
};

class PieceSheep : public Sheep
{
public:
	// Override methods

	// BW1W120 0041d5e0 BW1M119 011372c0
	virtual bool32_t DecideWhatToDo() { return true; }
	// BW1W120 0041d5f0 BW1M119 01137300
	virtual uint32_t ProcessNeeds() { return 0; }
	// BW1W120 0041d600 BW1M119 01137340
	virtual uint32_t CheckNeeds() { return ANIMAL_NEEDS_NONE; }
	// BW1W120 0041d610 BW1M119 01137380
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PIECE_SHEEP; }
	// BW1W120 0041d620 BW1M119 011373c0
	virtual char* GetDebugText() { return "Animal: Sheep for Puzzle"; }

	// BW1W120 inlined BW1M119 0130fc30
	PieceSheep() {}
	// BW1W120 inlined BW1M119 0112a190
	PieceSheep(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : Sheep(coords, info, age) {}

	// Static methods

	// BW1W120 0041d580 BW1M119 0117b0e0
	static PieceSheep* Create(const MapCoords& coords, const GAnimalInfo* info, unsigned long age);
};

class PieceTortoise : public Tortoise
{
public:
	// Override methods

	// BW1W120 0041dbf0 BW1M119 01139f50
	virtual bool32_t DecideWhatToDo() { return true; }
	// BW1W120 0041dc00 BW1M119 01139f90
	virtual uint32_t ProcessNeeds() { return 0; }
	// BW1W120 0041dc10 BW1M119 01139fd0
	virtual uint32_t CheckNeeds() { return ANIMAL_NEEDS_NONE; }
	// BW1W120 0041dc20 BW1M119 0113a010
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PIECE_SHEEP; }
	// BW1W120 0041dc30 BW1M119 0113a050
	virtual char* GetDebugText() { return "Animal: Tortoise for Puzzle"; }

	// BW1W120 inlined BW1M119 inlined
	PieceTortoise() {}
	// BW1W120 inlined BW1M119 01129b50
	PieceTortoise(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : Tortoise(coords, info, age) {}

	// Static methods

	// BW1W120 0041db90 BW1M119 inlined
	static PieceTortoise* Create(const MapCoords& coords, const GAnimalInfo* info, unsigned long age);
};

class PieceVillager : public Animal
{
public:
	// Override methods

	// BW1W120 0041bc00 BW1M119 0116d2c0
	virtual bool32_t DecideWhatToDo();
	// BW1W120 0041bb80 BW1M119 0113bfc0
	virtual uint32_t ProcessNeeds() { return ANIMAL_NEEDS_NONE; }
	// BW1W120 0041bb90 BW1M119 0113c000
	virtual uint32_t CheckNeeds() { return ANIMAL_NEEDS_NONE; }
	// BW1W120 0041cf20 BW1M119 011762c0
	virtual uint32_t MoveAnimation();
	// BW1W120 0041cf50 BW1M119 01176240
	virtual uint32_t DyingAnimation();
	// BW1W120 0041cf60 BW1M119 01176200
	virtual uint32_t DeadAnimation();
	// BW1W120 0041cf70 BW1M119 011761c0
	virtual uint32_t EatAnimation();
	// BW1W120 0041cf80 BW1M119 01176170
	virtual uint32_t StartToEatAnimation();
	// BW1W120 0041cf90 BW1M119 01176120
	virtual uint32_t FinishEatingAnimation();
	// BW1W120 0041cfa0 BW1M119 011760e0
	virtual uint32_t SleepAnimation();
	// BW1W120 0041cfb0 BW1M119 011760a0
	virtual uint32_t PounceAnimation();
	// BW1W120 0041cfc0 BW1M119 01176060
	virtual uint32_t HideAnimation();
	// BW1W120 0041d030 BW1M119 01175fe0
	virtual uint32_t InHandAnimation();
	// BW1W120 0041cf40 BW1M119 01176280
	virtual uint32_t LandedAnimation();
	// BW1W120 0041d040 BW1M119 01175fa0
	virtual uint32_t ThrownAnimation();
	// BW1W120 0041bba0 BW1M119 0116d090
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PIECE_VILLAGER; }
	// BW1W120 0041bbb0 BW1M119 0116d0d0
	virtual char* GetDebugText() { return "Animal: Villager for Puzzle"; }
	// BW1W120 0041bbc0 BW1M119 0113c040
	virtual bool32_t CanBeFrighteningToCreature(Creature* creature) { return false; }
	// BW1W120 0041cfd0 BW1M119 01176020
	virtual uint32_t StandAnimation();

	// BW1W120 0041cfe0 BW1M119 null
	uint32_t StartToSleepAnimation();
	// BW1W120 0041cff0 BW1M119 null
	uint32_t FinishSleepingAnimation();
	// BW1W120 0041d000 BW1M119 null
	uint32_t StartToSitAnimation();
	// BW1W120 0041d010 BW1M119 null
	uint32_t FinishSittingAnimation();
	// BW1W120 0041d020 BW1M119 null
	uint32_t SitAnimation();

	// BW1W120 inlined BW1M119 0130fb80
	PieceVillager() {}

	// BW1W120 inlined BW1M119 0112de60
	PieceVillager(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : Animal(coords, info, age) {}

	// Static methods

	// BW1W120 0041bb20 BW1M119 0116d300
	static PieceVillager* Create(const MapCoords& coords, const GAnimalInfo* info, unsigned long age);
};

class PieceWolf : public Wolf
{
public:
	// Override methods

	// BW1W120 00421dd0 BW1M119 01181490
	virtual bool32_t DecideWhatToDo();
	// BW1W120 00421d50 BW1M119 0113bb50
	virtual uint32_t ProcessNeeds() { return 0; }
	// BW1W120 00421d60 BW1M119 0113bb90
	virtual uint32_t CheckNeeds() { return ANIMAL_NEEDS_NONE; }
	// BW1W120 00421d70 BW1M119 01181410
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PIECE_WOLF; }
	// BW1W120 00421d80 BW1M119 01181450
	virtual char* GetDebugText() { return "Animal: Wolf for Puzzle"; }
	// BW1W120 00421d90 BW1M119 0113bbd0
	virtual bool32_t CanBeFrighteningToCreature(Creature* creature) { return false; }

	// BW1W120 inlined BW1M119 0130fb10
	PieceWolf() {}
	// BW1W120 inlined BW1M119 01129fe0
	PieceWolf(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : Wolf(coords, info, age) {}

	// Static methods

	// BW1W120 00421cf0 BW1M119 011814d0
	static PieceWolf* Create(const MapCoords& coords, const GAnimalInfo* info, unsigned long age);
};

class PieceCow : public Cow
{
public:
	// Override methods

	// BW1W120 006dd490 BW1M119 01139dc0
	virtual uint32_t ProcessNeeds();
	// BW1W120 006dd4a0 BW1M119 01139e00
	virtual uint32_t CheckNeeds();

	// BW1W120 inlined BW1M119 01129d00
	PieceCow(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : Cow(coords, info, age) {}
};

// BW1W120 inlined BW1M119 inlined
inline bool GetChessTeam(long& team)
{
	return (bool&)team;
}

class PuzzleCow : public PieceCow
{
public:
	long BoxX; /* 0x148 */
	long BoxZ;
	long Team; /* 0x150 */

	// Override methods

	// BW1W120 006db140 BW1M119 0112df20
	virtual bool32_t DecideWhatToDo();
	// BW1W120 006dcb30 BW1M119 0112aca0
	virtual void AddToBoxPositionForChessGame(long x, long z);
	// BW1W120 006ddc00 BW1M119 01128420
	virtual bool32_t MoveAllowedForChessGame(long x, long z);
	// BW1W120 006ddcb0 BW1M119 011283b0
	virtual bool32_t AttackAllowedForChessGame(long x, long z);
	// BW1W120 006dd6a0 BW1M119 0113af70
	virtual long GetBoxXForChessGame() { return BoxX; }
	// BW1W120 006dd6b0 BW1M119 0113afb0
	virtual long GetBoxZForChessGame() { return BoxZ; }
	// BW1W120 006dd6c0 BW1M119 0113aff0
	virtual void SetBoxXForChessGame(long x) { BoxX = x; }
	// BW1W120 006dd6d0 BW1M119 0113b030
	virtual void SetBoxZForChessGame(long z) { BoxZ = z; }
	// BW1W120 006dd6e0 BW1M119 0113b070
	virtual bool GetTeamForChessGame() { return GetChessTeam(Team); }
	// BW1W120 006dd680 BW1M119 0113aef0
	virtual char* GetDebugText();
	// BW1W120 006dd670 BW1M119 0113aeb0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PUZZLE_SHEEP; }
	// BW1W120 006dd4b0 BW1M119 null
	virtual bool32_t CanBeFrighteningToCreature(Creature* creature);
	// BW1W120 006dd690 BW1M119 0113af30
	virtual bool32_t CanBecomeAPhysicsObject();

	// BW1W120 inlined BW1M119 inlined
	PuzzleCow(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : PieceCow(coords, info, age)
	{
		SetScale(CHESS_PIECE_SCALE);
		Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
	}
};

class PuzzleGrain : public PileFood
{
public:
	int32_t TreeNode;

	// Override methods

	// BW1W120 00561910 BW1M119 0113a430
	virtual char* GetDebugText() { return "PuzzleGrain: "; }
	// BW1W120 006dbe40 BW1M119 0112c5f0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006dbeb0 BW1M119 0112c510
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00561900 BW1M119 0113a3f0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PUZZLE_GRAIN; }
	// BW1W120 00561920 BW1M119 0113a470
	virtual bool32_t CanBeEatenByCreature(Creature* creature) { return false; }
	// BW1W120 00561930 BW1M119 0113a4c0
	virtual bool32_t CanBePickedUpByCreature(Creature* creature) { return false; }
	// BW1W120 00561a20 BW1M119 0113aa10
	virtual void Draw() { MobileObject::Draw(); }
	// BW1W120 00561a30 BW1M119 0112c0e0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords)
	{
		MobileObject::CallVirtualFunctionsForCreation(coords);
	}
	// BW1W120 00561a10 BW1M119 0113a9c0
	virtual float GetFoodValue(FOOD_TYPE type) { return 0.0f; }
	// BW1W120 00561940 BW1M119 0113a510
	virtual bool32_t ValidForLockedSelectProcess(GInterfaceStatus* status) { return false; }
	// BW1W120 00561950 BW1M119 0113a570
	virtual bool32_t NetworkFriendlyStartLockedSelect(GInterfaceStatus* status) { return true; }
	// BW1W120 00561960 BW1M119 0113a5d0
	virtual bool32_t NetworkUnfriendlyStartLockedSelect() { return true; }
	// BW1W120 00561970 BW1M119 0113a620
	virtual bool32_t IsReadyForNetworkUnfriendlyLockedSelect() { return true; }
	// BW1W120 00561980 BW1M119 0113a680
	virtual bool32_t NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info) { return true; }
	// BW1W120 00561990 BW1M119 0113a6e0
	virtual bool32_t GetReadyForNetworkUnfriendlyEndLockedSelect() { return true; }
	// BW1W120 005619a0 BW1M119 0113a740
	virtual bool32_t IsReadyForNetworkUnfriendlyEndLockedSelect() { return true; }
	// BW1W120 005619b0 BW1M119 0113a7a0
	virtual bool32_t NetworkUnfriendlyEndLockedSelect() { return true; }
	// BW1W120 005619c0 BW1M119 0113a7f0
	virtual bool32_t NetworkFriendlyEndLockedSelect(GInterfaceStatus* status) { return true; }
	// BW1W120 005619d0 BW1M119 0113a850
	virtual bool32_t ValidAsInterfaceTarget() { return true; }
	// BW1W120 005619f0 BW1M119 0113a900
	virtual bool32_t InterfaceSetInMagicHand(GInterfaceStatus* status) { return true; }
	// BW1W120 00561a00 BW1M119 0113a960
	virtual bool32_t InterfaceSetOutMagicHand(GInterfaceStatus* status) { return true; }
	// BW1W120 005619e0 BW1M119 0113a8a0
	virtual uint32_t ValidToApplyThisToObject(GInterfaceStatus* status, Object* object) { return 0; }
	// BW1W120 00561a40 BW1M119 0113aa60
	virtual Object* EndPhysics(PhysicsObject* physics_object, bool param_2)
	{
		return Object::EndPhysics(physics_object, param_2);
	}
	// BW1W120 00561a60 BW1M119 0113aac0
	virtual bool32_t CanBecomeAPhysicsObject() { return false; }
	// BW1W120 006dc550 BW1M119 0112b6f0
	virtual IMMERSION_EFFECT_TYPE GetImmersionTexture() { return IMMERSION_EFFECT_TYPE_MUSHROOM_CHALLENGE; }

	// BW1W120 inlined BW1M119 inlined
	PuzzleGrain() { ResourceType = RESOURCE_TYPE_NONE; }
	// BW1W120 006dbfe0 BW1M119 inlined
	PuzzleGrain(const MapCoords& coords, const GPotInfo* info, uint32_t resource, MultiMapFixed* parent, Town* town,
	            bool32_t create_reaction, float y_angle, float scale);

	// Non-virtual methods

	// BW1W120 006dc0f0 BW1M119 0112c150
	bool32_t IsCompatibleWith(int value);
};

class PuzzleHorse : public PieceHorse
{
public:
	long BoxX; /* 0x148 */
	long BoxZ;
	long Team; /* 0x150 */

	// Override methods

	// BW1W120 006dd520 BW1M119 0113b3f0
	virtual char* GetDebugText();
	// BW1W120 006dd530 BW1M119 0113b430
	virtual bool32_t CanBecomeAPhysicsObject();
	// BW1W120 006db120 BW1M119 0112dfa0
	virtual bool32_t DecideWhatToDo();
	// BW1W120 006dcad0 BW1M119 0112ad60
	virtual void AddToBoxPositionForChessGame(long x, long z);
	// BW1W120 006ddab0 BW1M119 011287a0
	virtual bool32_t MoveAllowedForChessGame(long x, long z);
	// BW1W120 006ddb10 BW1M119 01128730
	virtual bool32_t AttackAllowedForChessGame(long x, long z);
	// BW1W120 006dd540 BW1M119 0113b480
	virtual long GetBoxXForChessGame() { return BoxX; }
	// BW1W120 006dd550 BW1M119 0113b4c0
	virtual long GetBoxZForChessGame() { return BoxZ; }
	// BW1W120 006dd560 BW1M119 0113b500
	virtual void SetBoxXForChessGame(long x) { BoxX = x; }
	// BW1W120 006dd570 BW1M119 0113b540
	virtual void SetBoxZForChessGame(long z) { BoxZ = z; }
	// BW1W120 006dd580 BW1M119 0113b580
	virtual bool GetTeamForChessGame() { return GetChessTeam(Team); }

	// BW1W120 inlined BW1M119 inlined
	PuzzleHorse(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : PieceHorse(coords, info, age)
	{
		SetScale(CHESS_PIECE_SCALE);
		Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
	}
};

class PuzzleLion : public PieceWolf
{
public:
	long BoxX; /* 0x148 */
	long BoxZ;
	long Team; /* 0x150 */

	// Override methods

	// BW1W120 006db100 BW1M119 0112e020
	virtual bool32_t DecideWhatToDo();
	// BW1W120 006dd940 BW1M119 01128a80
	virtual bool32_t MoveAllowedForChessGame(long x, long z);
	// BW1W120 006dd9d0 BW1M119 01128a10
	virtual bool32_t AttackAllowedForChessGame(long x, long z);
	// BW1W120 006dcaa0 BW1M119 0112adc0
	virtual void AddToBoxPositionForChessGame(long x, long z);
	// BW1W120 005615e0 BW1M119 0113ba00
	virtual long GetBoxXForChessGame() { return BoxX; }
	// BW1W120 005615f0 BW1M119 0113ba40
	virtual long GetBoxZForChessGame() { return BoxZ; }
	// BW1W120 00561600 BW1M119 0113ba80
	virtual void SetBoxXForChessGame(long x) { BoxX = x; }
	// BW1W120 00561610 BW1M119 0113bac0
	virtual void SetBoxZForChessGame(long z) { BoxZ = z; }
	// BW1W120 00561620 BW1M119 0113bb00
	virtual bool GetTeamForChessGame() { return GetChessTeam(Team); }
	// BW1W120 005615c0 BW1M119 0113b970
	virtual char* GetDebugText() { return "PuzzleLion: "; }
	// BW1W120 005615b0 BW1M119 0113b930
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PUZZLE_LION; }
	// BW1W120 005615d0 BW1M119 0113b9b0
	virtual bool32_t CanBecomeAPhysicsObject() { return false; }

	// BW1W120 inlined BW1M119 inlined
	PuzzleLion() { Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP; }
	// BW1W120 inlined BW1M119 inlined
	PuzzleLion(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : PieceWolf(coords, info, age)
	{
		SetScale(CHESS_PIECE_SCALE);
		Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
	}
};

class PuzzleMobileObject : public MobileObject
{
public:
	int32_t ImmersionSlot;

	// Override methods

	// BW1W120 00561ae0 BW1M119 0113a310
	virtual char* GetDebugText() { return "Immersion Mushroom: "; }
	// BW1W120 006dbf20 BW1M119 0112c430
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006dbf80 BW1M119 0112c350
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00561ad0 BW1M119 0113a2d0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PUZZLE_MOBILE_OBJECT; }
	// BW1W120 006dc510 BW1M119 0112b730
	virtual IMMERSION_EFFECT_TYPE GetImmersionTexture();
	// BW1W120 00561ac0 BW1M119 0113a260
	virtual IMMERSION_EFFECT_TYPE GetInHandImmersionTexture() { return GetImmersionTexture(); }

	// BW1W120 00561aa0 BW1M119 inlined
	PuzzleMobileObject() { SetIndestructable(true); }
	// BW1W120 inlined BW1M119 inlined
	PuzzleMobileObject(const MapCoords& coords, const GMobileObjectInfo* info, Object* parent, float y_angle,
	                   float scale)
		: MobileObject(coords, info, parent, y_angle, scale)
	{
		SetIndestructable(true);
		Flags &= ~GAME_THING_WITH_POS_FLAG_IMMOVABLE;
	}
};

class PuzzlePig : public PiecePig
{
public:
	long BoxX; /* 0x148 */
	long BoxZ;
	long Team; /* 0x150 */

	// Override methods

	// BW1W120 006dd730 BW1M119 0113b190
	virtual char* GetDebugText();
	// BW1W120 006dd720 BW1M119 0113b150
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PUZZLE_SHEEP; }
	// BW1W120 006dd740 BW1M119 0113b1d0
	virtual bool32_t CanBecomeAPhysicsObject();
	// BW1W120 006db130 BW1M119 0112df60
	virtual bool32_t DecideWhatToDo();
	// BW1W120 006dcb60 BW1M119 0112ac40
	virtual void AddToBoxPositionForChessGame(long x, long z);
	// BW1W120 006ddcd0 BW1M119 01128300
	virtual bool32_t MoveAllowedForChessGame(long x, long z);
	// BW1W120 006ddd10 BW1M119 01128290
	virtual bool32_t AttackAllowedForChessGame(long x, long z);
	// BW1W120 006dd750 BW1M119 0113b210
	virtual long GetBoxXForChessGame() { return BoxX; }
	// BW1W120 006dd760 BW1M119 0113b250
	virtual long GetBoxZForChessGame() { return BoxZ; }
	// BW1W120 006dd770 BW1M119 0113b290
	virtual void SetBoxXForChessGame(long x) { BoxX = x; }
	// BW1W120 006dd780 BW1M119 0113b2d0
	virtual void SetBoxZForChessGame(long z) { BoxZ = z; }
	// BW1W120 006dd790 BW1M119 0113b310
	virtual bool GetTeamForChessGame() { return GetChessTeam(Team); }

	// BW1W120 inlined BW1M119 inlined
	PuzzlePig(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : PiecePig(coords, info, age)
	{
		SetScale(CHESS_PIECE_SCALE);
		Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
	}
};

class PuzzleSheep : public PieceSheep
{
public:
	long BoxX; /* 0x148 */
	long BoxZ;
	long Team; /* 0x150 */

	// Override methods

	// BW1W120 006dd9f0 BW1M119 01128910
	virtual bool32_t MoveAllowedForChessGame(long x, long z);
	// BW1W120 006dda70 BW1M119 01128890
	virtual bool32_t AttackAllowedForChessGame(long x, long z);
	// BW1W120 006dca70 BW1M119 0112ae20
	virtual void AddToBoxPositionForChessGame(long x, long z);
	// BW1W120 00561770 BW1M119 0113b740
	virtual long GetBoxXForChessGame() { return BoxX; }
	// BW1W120 00561780 BW1M119 0113b780
	virtual long GetBoxZForChessGame() { return BoxZ; }
	// BW1W120 00561790 BW1M119 0113b7c0
	virtual void SetBoxXForChessGame(long x) { BoxX = x; }
	// BW1W120 005617a0 BW1M119 0113b800
	virtual void SetBoxZForChessGame(long z) { BoxZ = z; }
	// BW1W120 005617b0 BW1M119 0113b840
	virtual bool GetTeamForChessGame() { return GetChessTeam(Team); }
	// BW1W120 00561750 BW1M119 0113b6b0
	virtual char* GetDebugText() { return "PuzzleSheep: "; }
	// BW1W120 00561740 BW1M119 0113b670
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PUZZLE_SHEEP; }
	// BW1W120 00561760 BW1M119 0113b6f0
	virtual bool32_t CanBecomeAPhysicsObject() { return false; }
	// BW1W120 006db110 BW1M119 0112dfe0
	virtual bool32_t DecideWhatToDo();

	// BW1W120 inlined BW1M119 inlined
	PuzzleSheep() { Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP; }
	// BW1W120 inlined BW1M119 inlined
	PuzzleSheep(const MapCoords& coords, const GAnimalInfo* info, unsigned long age) : PieceSheep(coords, info, age)
	{
		SetScale(CHESS_PIECE_SCALE);
		Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
	}
};

class PuzzleTortoise : public PieceTortoise
{
public:
	long BoxX; /* 0x148 */
	long BoxZ;
	long Team; /* 0x150 */

	// Override methods

	// BW1W120 006db150 BW1M119 0112dee0
	virtual bool32_t DecideWhatToDo();
	// BW1W120 006dcb00 BW1M119 0112ad00
	virtual void AddToBoxPositionForChessGame(long x, long z);
	// BW1W120 006ddb30 BW1M119 011285e0
	virtual bool32_t MoveAllowedForChessGame(long x, long z);
	// BW1W120 006ddbe0 BW1M119 01128570
	virtual bool32_t AttackAllowedForChessGame(long x, long z);
	// BW1W120 006dd5f0 BW1M119 0113ac80
	virtual long GetBoxXForChessGame() { return BoxX; }
	// BW1W120 006dd600 BW1M119 0113acd0
	virtual long GetBoxZForChessGame() { return BoxZ; }
	// BW1W120 006dd610 BW1M119 0113ad20
	virtual void SetBoxXForChessGame(long x) { BoxX = x; }
	// BW1W120 006dd620 BW1M119 0113ad70
	virtual void SetBoxZForChessGame(long z) { BoxZ = z; }
	// BW1W120 006dd630 BW1M119 0113adc0
	virtual bool GetTeamForChessGame() { return GetChessTeam(Team); }
	// BW1W120 006dd5d0 BW1M119 0113abf0
	virtual char* GetDebugText();
	// BW1W120 006dd5c0 BW1M119 0113abb0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PUZZLE_SHEEP; }
	// BW1W120 006dd5e0 BW1M119 0113ac30
	virtual bool32_t CanBecomeAPhysicsObject();

	// BW1W120 inlined BW1M119 inlined
	PuzzleTortoise(const MapCoords& coords, const GAnimalInfo* info, unsigned long age)
		: PieceTortoise(coords, info, age)
	{
		SetScale(CHESS_PIECE_SCALE);
		Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
	}
};

class PuzzleTotem : public Totem
{
public:
	// BW1W120 006da550 BW1M119 0112f730
	static PuzzleTotem* Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
	                           float percent_built, bool32_t under_construction);

	int32_t MaxHeight;
	int32_t ActualHeight;
	int32_t PreviousHeight;
	int32_t HeightBlendCountdown;
	float   InteractHeightOffset;
	float   LastInteractAltitude;

	// Override methods

	// BW1W120 00561890 BW1M119 0113c180
	virtual char* GetDebugText() { return "PuzzleTotem: "; }
	// BW1W120 006da740 BW1M119 0112f2b0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006da7f0 BW1M119 0112f180
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00561880 BW1M119 0113c140
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PUZZLE_TOTEM; }
	// BW1W120 006da710 BW1M119 0112f3d0
	virtual void SetMaxHeight(float height);
	// BW1W120 005618a0 BW1M119 0113c1c0
	virtual float GetMaxHeight() { return MaxHeight; }
	// BW1W120 006da5d0 BW1M119 0112f6a0
	virtual bool32_t ValidForLockedSelectProcess(GInterfaceStatus* status);
	// BW1W120 006da8a0 BW1M119 0112f0c0
	virtual bool32_t NetworkFriendlyStartLockedSelect(GInterfaceStatus* status);
	// BW1W120 006da8e0 BW1M119 0112f010
	virtual bool32_t NetworkUnfriendlyStartLockedSelect();
	// BW1W120 006da970 BW1M119 0112ed00
	virtual bool32_t NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info);
	// BW1W120 006da920 BW1M119 0112ef60
	virtual bool32_t NetworkUnfriendlyEndLockedSelect();
	// BW1W120 006da960 BW1M119 0112ef00
	virtual bool32_t NetworkFriendlyEndLockedSelect(GInterfaceStatus* status);
	// BW1W120 006da5f0 BW1M119 0112f640
	virtual uint32_t InterfaceValidToTap(GInterfaceStatus* status);
	// BW1W120 006da610 BW1M119 0112f580
	virtual uint32_t InterfaceTap(GInterfaceStatus* status);
	// BW1W120 005618b0 BW1M119 0113c220
	virtual void ReactToPhysicsImpact(PhysicsObject* physics, bool transferred_damage)
	{
		Object::ReactToPhysicsImpact(physics, transferred_damage);
	}
	// BW1W120 006daa90 BW1M119 0112ebd0
	virtual float GetWorshipPercentage();
	// BW1W120 006da680 BW1M119 0112f4e0
	virtual void SetWorshipPercentage(float percentage);

	// BW1W120 inlined BW1M119 inlined
	PuzzleTotem()
	{
		HeightBlendCountdown = 0;
		SetIndestructable(true);
		MaxHeight = PUZZLE_TOTEM_DEFAULT_MAX_HEIGHT;
	}
	// BW1W120 inlined BW1M119 inlined
	PuzzleTotem(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
	            float percent_built, bool32_t under_construction)
		: Totem(coords, info, town, y_angle, scale, percent_built, under_construction)
	{
		HeightBlendCountdown = 0;
		SetIndestructable(true);
		MaxHeight = PUZZLE_TOTEM_DEFAULT_MAX_HEIGHT;
	}

	// Non-virtual methods

	// BW1W120 006da6d0 BW1M119 0112f460
	void SetActualHeight(float height);
	// BW1W120 inlined BW1M119 01509160
	float GetActualHeight() { return ActualHeight; }
};

class PuzzleVillager : public PieceVillager
{
public:
	long BoxX; /* 0x148 */
	long BoxZ;
	long Team; /* 0x150 */

	// Override methods

	// BW1W120 006db0f0 BW1M119 0112e060
	virtual bool32_t DecideWhatToDo();
	// BW1W120 006ddd40 BW1M119 011281f0
	virtual bool32_t MoveAllowedForChessGame(long x, long z);
	// BW1W120 006ddd30 BW1M119 01128240
	virtual bool32_t AttackAllowedForChessGame(long x, long z);
	// BW1W120 00561690 BW1M119 0113bdd0
	virtual void AddToBoxPositionForChessGame(long x, long z)
	{
		BoxX += x;
		BoxZ += z;
	}
	// BW1W120 005616c0 BW1M119 0113be30
	virtual long GetBoxXForChessGame() { return BoxX; }
	// BW1W120 005616d0 BW1M119 0113be80
	virtual long GetBoxZForChessGame() { return BoxZ; }
	// BW1W120 005616e0 BW1M119 0113bed0
	virtual void SetBoxXForChessGame(long x) { BoxX = x; }
	// BW1W120 005616f0 BW1M119 0113bf20
	virtual void SetBoxZForChessGame(long z) { BoxZ = z; }
	// BW1W120 00561700 BW1M119 0113bf70
	virtual bool GetTeamForChessGame() { return GetChessTeam(Team); }
	// BW1W120 00561670 BW1M119 0113bd40
	virtual char* GetDebugText() { return "PuzzleVillager: "; }
	// BW1W120 00561660 BW1M119 0113bd00
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PUZZLE_VILLAGER; }
	// BW1W120 00561680 BW1M119 0113bd80
	virtual bool32_t CanBecomeAPhysicsObject() { return false; }

	// BW1W120 inlined BW1M119 inlined
	PuzzleVillager() { Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP; }
	// BW1W120 inlined BW1M119 inlined
	PuzzleVillager(const MapCoords& coords, const GAnimalInfo* info, unsigned long age)
		: PieceVillager(coords, info, age)
	{
		Flags |= GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP;
	}
};

#endif /* BW1_DECOMP_PUZZLE_GAME_INCLUDED_H */
