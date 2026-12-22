#ifndef BW1_DECOMP_STREAM_INCLUDED_H
#define BW1_DECOMP_STREAM_INCLUDED_H

#include <assert.h>                           /* For static_assert */
#include <stdint.h>                           /* For uint32_t, uint8_t */
#include <Lionhead/LHLib/ver5.0/LHListHead.h> /* For struct LHListHead */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "GameThing.h" /* For struct GameThing */

#define STREAM_RIVER_MESH_PATH   "data\\river.l3d"
#define STREAM_RIVER2_MESH_PATH  "data\\river2.l3d"
#define STREAM_RIVER_MESH_LENGTH 30.0f

// Forward Declares

class Base;
struct GStreamPoint;
class GameOSFile;

class GStream : public GameThing
{
public:
	LHListHead<GStreamPoint> Points;
	uint32_t                 ID;
	int32_t                  NumSegments;
	LHListNode<GStream>      next;

	// Override methods

	// BW1W120 00733b10 BW1M119 0115d090
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0055de10 BW1M119 0115d5b0
	virtual char* GetDebugText() { return "Stream:"; }
	// BW1W120 007344e0 BW1M119 0115b8a0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00734380 BW1M119 0115be60
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055de00 BW1M119 0115d570
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_GSTREAM; }
	// BW1W120 00734640 BW1M119 0115b830
	virtual void ResolveLoad();

	// BW1W120 inlined BW1M119 inlined
	GStream() {}

	// Static methods

	// BW1W120 00733d00 BW1M119 null
	static void ProcessAll();
	// BW1W120 00733ff0 BW1M119 0115c920
	static void CreateAll();
	// BW1W120 00733e60 BW1M119 null
	static bool RemoveNearestPoint(const MapCoords& pos, float max_distance);
	// BW1W120 00733f10 BW1M119 null
	static bool IsPointNear(const MapCoords& pos, float max_distance);

	// BW1W120 00733a70 BW1M119 null
	GStream(const MapCoords& coords);
	// BW1W120 00733ac0 BW1M119 0115d3e0
	GStream(unsigned long id);
	// BW1W120 00733b90 BW1M119 0115cf20
	void AddPoint(LHPoint point);
	// BW1W120 00733c30 BW1M119 null
	void RemovePoint(GStreamPoint* point);
	// BW1W120 00733d20 BW1M119 null
	void fn_00733D20();
	// BW1W120 00733fb0 BW1M119 0115c9b0
	static bool32_t SaveAll(LHOSFile& file);
	// BW1W120 00734010 BW1M119 0115c790
	uint32_t SaveObject(LHOSFile& file, const MapCoords& coords);
	// BW1W120 00733c80 BW1M119 null
	void CallVirtualFunctionsForCreation();
	// BW1W120 00733c90 BW1M119 0115cc60
	void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 00733d30 BW1M119 0115ca60
	static GStream* FindNearestPosTo(MapCoords& pos, MapCoords& nearest_pos, float max_distance);
};

#endif /* BW1_DECOMP_STREAM_INCLUDED_H */
