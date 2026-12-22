#ifndef BW1_DECOMP_MAGIC_TREE_INCLUDED_H
#define BW1_DECOMP_MAGIC_TREE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum IMPRESSIVE_TYPE */

#include "Tree.h" /* For struct Tree */

// Forward Declares

class Base;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class Object;
class Forest;
class GTreeInfo;
class SpellForest;
struct MapCoords;

class MagicTree : public Tree
{
public:
	uint32_t PlayerNumber;
	float    WoodValueMultiplier;

	// Override methods

	// BW1W120 005fcf00 BW1M119 013ba280
	virtual IMPRESSIVE_TYPE GetImpressiveType() { return IMPRESSIVE_TYPE_MAGIC_TREE; }
	// BW1W120 005fcf10 BW1M119 013ba2c0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_MAGIC_TREE; }
	// BW1W120 005fcf20 BW1M119 013ba300
	virtual char* GetDebugText() { return "MagicTree:"; }
	// BW1W120 005fd070 BW1M119 013ba6b0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 005fd060 BW1M119 013ba790
	virtual GPlayer* GetPlayer();
	// BW1W120 005fd1c0 BW1M119 013ba340
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 005fd110 BW1M119 013ba460
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 005fd0d0 BW1M119 013ba620
	virtual void StartOnFire();
	// BW1W120 005fd0e0 BW1M119 013ba590
	virtual void EndOnFire();
	// BW1W120 005fd0c0 BW1M119 013ba670
	virtual float GetWoodValueMultiplier();

	// BW1W120 005fcec0 BW1M119 013baa90
	MagicTree();
	// BW1W120 005fcf50 BW1M119 013ba920
	MagicTree(const MapCoords& coords, SpellForest* spell, const GTreeInfo* info, Forest* forest, float y_angle,
	          float scale, float wood_value_multiplier);

	// BW1W120 005fcff0 BW1M119 inlined
	void SetToZero();

	// BW1W120 005fd000 BW1M119 013ba7f0
	static MagicTree* Create(const MapCoords& coords, SpellForest* spell, const GTreeInfo* info, Forest* forest,
	                         float y_angle, float scale, float wood_value_multiplier);
};
static_assert(sizeof(MagicTree) == 0x74, "Data type is of wrong size");

#endif /* BW1_DECOMP_MAGIC_TREE_INCLUDED_H */
