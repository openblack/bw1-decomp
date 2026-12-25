#ifndef BW1_DECOMP_TOM_NAVIGATOR_INCLUDED_H
#define BW1_DECOMP_TOM_NAVIGATOR_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

#include "MobileWallHug.h" /* For struct SubCollideBlockPos */

#define TOM_NAVIGATOR_MAX_WAYPOINTS   6
#define TOM_NAVIGATOR_MAX_PATH_LENGTH 600
#define TOM_NAVIGATOR_MIN_HUG_LENGTH  5
#define TOM_NAVIGATOR_REMOVED         0xffff

enum TOM_NAVIGATOR_DIRECTION
{
	TOM_NAVIGATOR_DIRECTION_POSITIVE_X = 0x0,
	TOM_NAVIGATOR_DIRECTION_POSITIVE_Z = 0x1,
	TOM_NAVIGATOR_DIRECTION_NEGATIVE_X = 0x2,
	TOM_NAVIGATOR_DIRECTION_NEGATIVE_Z = 0x3,
};

struct TOMNavigatorNode
{
	int Deviation; /* 0x0 */
	int Index;

	// BW1W120 00735b80 BW1M119 null
	TOMNavigatorNode(int deviation, int index);
	// BW1W120 00735ba0 BW1M119 null
	TOMNavigatorNode();
};

struct TOMNavigatorHeap
{
	TOMNavigatorNode* Nodes; /* 0x0 */
	int               Count;

	// BW1W120 00735a20 BW1M119 null
	TOMNavigatorHeap(int capacity);

	// BW1W120 00735a80 BW1M119 null
	~TOMNavigatorHeap();

	// BW1W120 007359b0 BW1M119 null
	TOMNavigatorNode Pop();
	// BW1W120 007359f0 BW1M119 null
	void Push(TOMNavigatorNode node);
	// BW1W120 00735a90 BW1M119 null
	void Swap(int first, int second);
	// BW1W120 00735af0 BW1M119 null
	void SiftDown(int index);
	// BW1W120 00735b40 BW1M119 null
	void SiftUp(int index);
};

struct TOMNavigatorState
{
	uint32_t Direction : 2; /* 0x0 */
	uint32_t Direct : 1;
	uint32_t field_0x0_3 : 1;
	uint32_t Distance : 12;

	// BW1W120 00736f66 BW1M119 null
	static TOMNavigatorState MakeDirect();

	// BW1W120 inlined BW1M119 null
	void Next()
	{
		switch (Direction)
		{
		case TOM_NAVIGATOR_DIRECTION_POSITIVE_X:
			Direction = TOM_NAVIGATOR_DIRECTION_POSITIVE_Z;
			break;
		case TOM_NAVIGATOR_DIRECTION_POSITIVE_Z:
			Direction = TOM_NAVIGATOR_DIRECTION_NEGATIVE_X;
			break;
		case TOM_NAVIGATOR_DIRECTION_NEGATIVE_X:
			Direction = TOM_NAVIGATOR_DIRECTION_NEGATIVE_Z;
			break;
		case TOM_NAVIGATOR_DIRECTION_NEGATIVE_Z:
			Direction = TOM_NAVIGATOR_DIRECTION_POSITIVE_X;
			break;
		}
	}
	// BW1W120 inlined BW1M119 null
	void Previous()
	{
		switch (Direction)
		{
		case TOM_NAVIGATOR_DIRECTION_POSITIVE_X:
			Direction = TOM_NAVIGATOR_DIRECTION_NEGATIVE_Z;
			break;
		case TOM_NAVIGATOR_DIRECTION_POSITIVE_Z:
			Direction = TOM_NAVIGATOR_DIRECTION_POSITIVE_X;
			break;
		case TOM_NAVIGATOR_DIRECTION_NEGATIVE_X:
			Direction = TOM_NAVIGATOR_DIRECTION_POSITIVE_Z;
			break;
		case TOM_NAVIGATOR_DIRECTION_NEGATIVE_Z:
			Direction = TOM_NAVIGATOR_DIRECTION_NEGATIVE_X;
			break;
		}
	}
};

struct TOMNavigator
{
	SubCollideBlockPos Waypoints[TOM_NAVIGATOR_MAX_WAYPOINTS]; /* 0x0 */
	uint32_t           Failed : 1;                             /* 0x18 */
	uint32_t : 1;
	uint32_t          WaypointCount : 6;
	TOMNavigatorState State; /* 0x1c */

	// BW1W120 00999a18 BW1M119 null
	static const int SearchBudget;

	// BW1W120 00735bb0 BW1M119 null
	bool IsBlocked(const SubCollideBlockPos& pos, float radius, int mask);
	// BW1W120 00735bf0 BW1M119 null
	bool IsWater(const SubCollideBlockPos& pos, float radius, int mask);
	// BW1W120 00735c30 BW1M119 null
	int TracePath(SubCollideBlockPos from, SubCollideBlockPos to, SubCollideBlockPos* path, TOMNavigatorState state,
	              TOMNavigatorState* states, float radius, int mask, int max_length);
	// BW1W120 007364f0 BW1M119 null
	bool Advance(int* budget, float radius, int mask);
	// BW1W120 007365e0 BW1M119 null
	int SimplifyPath(int first, int last, SubCollideBlockPos* path, float radius, int mask);
	// BW1W120 00736ae0 BW1M119 null
	void RemoveBacktracks(int first, int last, SubCollideBlockPos* path, float radius, int mask);
	// BW1W120 00736c20 BW1M119 null
	bool32_t FindPath(SubCollideBlockPos from, SubCollideBlockPos to, SubCollideBlockPos* next, int* budget,
	                  float radius, int mask, SubCollideBlockPos* path);
};

static_assert(sizeof(TOMNavigator) == 0x20, "TOMNavigator size is incorrect");

// BW1W120 00736490 BW1M119 null
int GetBlockDistance(SubCollideBlockPos& first, SubCollideBlockPos& second);

#endif /* BW1_DECOMP_TOM_NAVIGATOR_INCLUDED_H */
