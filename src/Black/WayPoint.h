#ifndef BW1_DECOMP_WAY_POINT_INCLUDED_H
#define BW1_DECOMP_WAY_POINT_INCLUDED_H

#include <assert.h>                           /* For static_assert */
#include <stdint.h>                           /* For uint32_t */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "GameThingWithPos.h" /* For struct GameThingWithPos */

// Forward Declares

class LHOSFile;
struct MapCoords;

class WayPoint : public GameThingWithPos
{
public:
	LHListNode<WayPoint> next;

	// BW1W120 00770bb0 BW1M119 01167ec0
	virtual ~WayPoint();
	// BW1W120 00770c00 BW1M119 01167c40
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00770b20 BW1M119 01167950
	virtual uint32_t GetSaveType();
	// BW1W120 00770b30 BW1M119 01167990
	virtual char* GetDebugText();
	// BW1W120 00770b40 BW1M119 011679d0
	virtual const char* GetText();

	// BW1W120 00770b70 BW1M119 01167f50
	WayPoint();
	// BW1W120 00770ad0 BW1M119 01167fe0
	WayPoint(const MapCoords& coords);

	// BW1W120 00770bc0 BW1M119 01167dd0
	static WayPoint* Create(const MapCoords& coords);
	// BW1W120 00770c60 BW1M119 01167b20
	uint32_t SaveObject(LHOSFile& file, const MapCoords& coords);
};

#endif /* BW1_DECOMP_WAY_POINT_INCLUDED_H */
