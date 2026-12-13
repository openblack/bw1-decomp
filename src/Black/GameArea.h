#ifndef BW1_DECOMP_GAME_AREA_INCLUDED_H
#define BW1_DECOMP_GAME_AREA_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */
#include <Lionhead/LHLib/ver5.0/LHWin.h>      /* For NEW */

#include "Base.h"      /* For struct Base */
#include "MapCoords.h" /* For struct MapCoords */

// Forward Declares

class LHOSFile;

#define GAME_AREA_MAX_DELETE_DISTANCE 50.0f

class GameArea : public Base
{
public:
	MapCoords            Pos;    /* 0x8 */
	float                Radius; /* 0x14 */
	LHListNode<GameArea> next;   /* 0x18 */

	// Override methods

	// BW1W120 00557220 BW1M119 013007c0
	virtual ~GameArea();

	// BW1W120 005571c0 BW1M119 01300a00
	GameArea(const MapCoords& coords, float radius);
	// BW1W120 inlined BW1M119 inlined
	static GameArea* Create(const MapCoords& coords, float radius) { return NEW(14) GameArea(coords, radius); }
#ifndef VERSION_BW1W100
	// BW1W120 00557290 BW1M119 null
	void Draw();
#endif
	// BW1W120 005572d0 BW1M119 01300690
	bool32_t SaveObject(LHOSFile& file, const MapCoords& origin);
#ifndef VERSION_BW1W100
	// BW1W120 00557370 BW1M119 null
	float GetDistanceFromEdge(const MapCoords& pos);
	// BW1W120 005573d0 BW1M119 null
	static void DrawAll();
#endif
	// BW1W120 00557400 BW1M119 013005c0
	static void SaveAll(LHOSFile& file, const MapCoords& coords);
#ifndef VERSION_BW1W100
	// BW1W120 00557440 BW1M119 null
	static void DeleteNearest(const MapCoords& pos);
	// BW1W120 005574d0 BW1M119 null
	void Select();
	// BW1W120 005574e0 BW1M119 null
	MapCoords* GetPos();
	// BW1W120 005574f0 BW1M119 null
	float GetRadius();
#endif
};

static_assert(sizeof(GameArea) == 0x1c, "Data type is of wrong size");

#endif /* BW1_DECOMP_GAME_AREA_INCLUDED_H */
