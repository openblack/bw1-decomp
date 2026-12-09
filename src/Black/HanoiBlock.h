#ifndef BW1_DECOMP_HANOI_BLOCK_INCLUDED_H
#define BW1_DECOMP_HANOI_BLOCK_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum IMMERSION_EFFECT_TYPE */

#include "MapCoords.h"        /* For struct MapCoords */
#include "MobileObject.h"     /* For struct MobileObject */
#include "MobileObjectInfo.h" /* For class GMobileObjectInfo */

// Forward Declares

class Base;
class GInterfaceStatus;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class LHOSFile;
class Object;
class PuzzleGame;

class HanoiBlock : public MobileObject
{
public:
	MapCoords   RestPos;
	HanoiBlock* BlockAbove;
	HanoiBlock* BlockBelow;
	PuzzleGame* Puzzle;

	// Override methods

	// BW1W120 00561840 BW1M119 01128020
	virtual char* GetDebugText() { return "Hanoi block: "; }
	// BW1W120 006db960 BW1M119 0112d130
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006db9f0 BW1M119 0112d020
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00561830 BW1M119 01127fe0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_HANOI_BLOCK; }
	// BW1W120 006de440 BW1M119 01128060
	virtual bool32_t IsCannotBePickedUp() const;
	// BW1W120 006de3f0 BW1M119 01128130
	virtual bool32_t InterfaceSetInMagicHand(GInterfaceStatus* status);
	// BW1W120 00561800 BW1M119 01127f00
	virtual bool32_t CanBecomeAPhysicsObject()
	{
		if (GetInfo()->MobileObjectType != MOBILE_OBJECT_HANOI_PUZZLE_BASE)
		{
			return BlockBelow == NULL;
		}
		return false;
	}
	// BW1W120 005617f0 BW1M119 01127eb0
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords) { return 0; }
	// BW1W120 00561820 BW1M119 01127f90
	virtual IMMERSION_EFFECT_TYPE GetInHandImmersionTexture() { return IMMERSION_EFFECT_TYPE_HANOI; }

	// BW1W120 inlined BW1M119 inlined
	HanoiBlock() { SetIndestructable(true); }
	// BW1W120 inlined BW1M119 inlined
	HanoiBlock(PuzzleGame* puzzle, const MapCoords& coords, const GMobileObjectInfo* info, Object* parent,
	           float y_angle, float scale)
		: MobileObject(coords, info, parent, y_angle, scale)
	{
		RestPos = coords;
		BlockBelow = NULL;
		BlockAbove = NULL;
		Puzzle = puzzle;
		SetIndestructable(true);
		Flags = (Flags & ~GAME_THING_WITH_POS_FLAG_IMMOVABLE) |
		        (((GetInfo()->MobileObjectType == MOBILE_OBJECT_HANOI_PUZZLE_BASE) & 1)
		         << GAME_THING_WITH_POS_FLAG_IMMOVABLE_BIT);
	}

	// BW1W120 006db8a0 BW1M119 0112d230
	static HanoiBlock* Create(PuzzleGame* puzzle, const MapCoords& coords, const GMobileObjectInfo* info,
	                          Object* parent, float y_angle, float scale);

	// Inliner IL size: 26
	// BW1W120 inlined BW1M119 inlined
	void SetPuzzle(PuzzleGame* puzzle) { Puzzle = puzzle; }
	// BW1W120 inlined BW1M119 0112d6d0
	float GetHanoiHeight()
	{
		switch (GetInfo()->MobileObjectType)
		{
		case MOBILE_OBJECT_HANOI_PUZZLE_BASE:
			return 0.0f;
		case MOBILE_OBJECT_HANOI_PUZZLE_PART1:
			return 4.0f;
		case MOBILE_OBJECT_HANOI_PUZZLE_PART2:
			return 3.0f;
		case MOBILE_OBJECT_HANOI_PUZZLE_PART3:
			return 2.0f;
		case MOBILE_OBJECT_HANOI_PUZZLE_PART4:
			return 1.0f;
		}
		return 0.0f;
	}
};

#endif /* BW1_DECOMP_HANOI_BLOCK_INCLUDED_H */
