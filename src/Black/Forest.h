#ifndef BW1_DECOMP_FOREST_INCLUDED_H
#define BW1_DECOMP_FOREST_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LHLib/ver5.0/LHListNode.h>          /* For struct LHListNode */
#include <Lionhead/LHLib/ver5.0/LHOrderedLinkedList.h> /* For class LHOrderedLinkedList */

#include "Container.h" /* For struct Container */
#include "Tree.h"      /* For struct Tree */

// Forward Declares

class LHOSFile;

class Base;
class Creature;
class GFootpath;
class GFootpathLink;
class BigForest;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class Living;
class Object;
struct MapCoords;

class SortTreesOnDistanceFromForest : public Tree
{
public:
	// BW1W120 0053a890 BW1M119 010fa3b0
	float DistanceToForest();

	// BW1W120 inlined BW1M119 010f9ef0
	bool operator<(SortTreesOnDistanceFromForest& other) { return DistanceToForest() < other.DistanceToForest(); }
};

class Forest : public Container
{
public:
	// BW1W120 0053b2f0 BW1M119 010f8ba0
	static void OnClearMap();
	// BW1W120 00539d70 BW1M119 01027fe0
	static void ProcessForests();

	// Static data

	// BW1W120 00bea238 BW1M119 0171c39c
	static uint32_t NextId;
	// BW1W120 00cd04c8 BW1M119 01a14dc4
	static uint32_t LastTreeCreatedTurn;

	GFootpathLink*                                     FootpathLink;
	uint16_t                                           EmptyCountdown;
	uint16_t                                           TurnsSinceTreeCreated;
	BigForest*                                         BigForestObject;
	bool32_t                                           IsScenic;
	uint32_t                                           id;
	LHListNode<Forest>                                 next;
	LHOrderedLinkedList<SortTreesOnDistanceFromForest> Trees0;
	LHOrderedLinkedList<SortTreesOnDistanceFromForest> Trees1;

	// Override methods

	// BW1W120 00539c60 BW1M119 010fb5d0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0053acf0 BW1M119 010f9bf0
	virtual uint32_t GetNearestPathTo(const MapCoords& coords, float max_distance, bool32_t backwards);
	// BW1W120 0053ad60 BW1M119 010f99b0
	virtual bool32_t UseFootpathIfNecessary(Living* living, const MapCoords& coords, unsigned char state);
	// BW1W120 0053ac50 BW1M119 010f9cf0
	virtual bool32_t AddFootpath(GFootpath* footpath);
	// BW1W120 0053acc0 BW1M119 010f9c40
	virtual bool32_t RemoveFootpath(GFootpath* footpath);
	// BW1W120 0053b070 BW1M119 010f8ce0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0053ae40 BW1M119 010f91b0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00539a60 BW1M119 010f8830
	virtual bool32_t IsFunctional() { return IsAvailable() == true && GetCount() != 0; }
	// BW1W120 00539a80 BW1M119 010f8910
	virtual uint32_t GetCreatureBeliefType() { return CREATURE_BELIEF_TYPE_FOREST; }
	// BW1W120 00539a90 BW1M119 010f8950
	virtual uint32_t GetCreatureBeliefListType() { return 0; }
	// BW1W120 00539aa0 BW1M119 010f8990
	virtual bool32_t IsSuitableForCreatureActivity() { return true; }
	// BW1W120 00539ab0 BW1M119 010f89e0
	virtual bool32_t IsActivityObjectWhichAngerAppliesTo(Creature* creature) { return true; }
	// BW1W120 00539ac0 BW1M119 010f8a40
	virtual const char* GetText() { return "Forest"; }
	// BW1W120 00539ad0 BW1M119 010f8a70
	virtual bool32_t IsForest() { return true; }
	// BW1W120 00539ae0 BW1M119 010f8aa0
	virtual bool32_t IsFootpathLink() { return true; }
	// BW1W120 00539af0 BW1M119 010f8ae0
	virtual GFootpathLink* GetFootpathLink() { return FootpathLink; }
	// BW1W120 00539b00 BW1M119 010f8b20
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_FOREST; }
	// BW1W120 00539b10 BW1M119 010f8b60
	virtual char* GetDebugText() { return "Forest:"; }

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	Forest() {}
	// BW1W120 00539bd0 BW1M119 010fb8f0
	Forest(const MapCoords& coords, unsigned long forest_id = 0);
	// BW1W120 005399e0 BW1M119 010fba30
	Forest(const MapCoords& coords, GameThing* creator);

	// Non-virtual methods

	// BW1W120 0053a5b0 BW1M119 010fa800
	Tree* GetTree(unsigned long index);
	// BW1W120 0053a220 BW1M119 010facd0
	void RemoveTree(Tree* tree);
	// BW1W120 0053a310 BW1M119 010fab00
	void AddTree(Tree* tree);
	// BW1W120 0053a740 BW1M119 010fa5f0
	float GetHeightHighestTree();
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	// BW1W120 00539fd0 BW1M119 010fb290
	Tree* CreateNewTreeIfPossible();
#else
	// BW1W120 00539fd0 BW1M119 010fb290
	void CreateNewTreeIfPossible();
#endif
	// BW1W120 0053a010 BW1M119 010fb080
	Tree* TryToCreateTreeAt(Tree* tree);
	// BW1W120 0053a520 BW1M119 010fa900
	float GrowTrees(long max_trees, float amount);
	// BW1W120 0053a490 BW1M119 010faa00
	float DecayTrees(long max_trees, float amount);
	// BW1W120 0053a650 BW1M119 null
	void StartTreeGrowing(Tree* tree);
	// BW1W120 0053a8d0 BW1M119 null
	void MoveTo(const MapCoords& coords);
	// BW1W120 inlined BW1M119 010f88d0
	uint32_t GetCount() { return Trees0.GetSize() + Trees1.GetSize(); }
	// BW1W120 0053abf0 BW1M119 010f9e00
	Tree* GetForestCentreTree();
	// BW1W120 0053ad00 BW1M119 010f9aa0
	float GetDesireDistanceModifierForLair(float distance, float max_distance);
	// BW1W120 0053adb0 BW1M119 010f9860
	MapCoords GetNearestEdgeToPos(const MapCoords& pos);
	// BW1W120 0053b280 BW1M119 010f8bf0
	float GetWoodValue();
	// BW1W120 0053ae10 BW1M119 010f97b0
	static void RemoveForestFromTowns(Forest* forest);
	// BW1W120 0053a1a0 BW1M119 010faf60
	static Forest* FindClosestForest(const MapCoords& pos, float max_distance, bool32_t empty_only);
	// BW1W120 00539da0 BW1M119 01027d10
	void Process();
#ifndef VERSION_BW1W100
	// BW1W120 00539d90 BW1M119 null
	void fn_00539D90();
#endif
	// BW1W120 0053a7c0 BW1M119 010fa470
	uint32_t SaveObject(LHOSFile& file, const MapCoords& coords);

	// BW1W120 0053a600 BW1M119 010fa6f0
	Tree* GetNextTree(Tree* tree);
};

#endif /* BW1_DECOMP_FOREST_INCLUDED_H */
