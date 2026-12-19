#ifndef BW1_DECOMP_WATERFALL_INCLUDED_H
#define BW1_DECOMP_WATERFALL_INCLUDED_H

#include <assert.h>                           /* For static_assert */
#include <stdint.h>                           /* For uint32_t, uint8_t */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "Object.h" /* For struct Object */

// Forward Declares

class Base;
class GameOSFile;
class GameThing;
class LHOSFile;
struct MapCoords;

class GWaterfall : public Object
{
public:
	// BW1W120 00bf34e0
	static bool32_t DesignedWaterFallNeedsReset;

	LHListNode<GWaterfall> next; /* 0x54 */

	// Override methods

	// BW1W120 00734160 BW1M119 0115c610
	virtual ~GWaterfall();
	// BW1W120 00734170 BW1M119 0115c5d0
	virtual void ToBeDeleted(int delete_now);
	// BW1W120 0055de50 BW1M119 0115b770
	virtual char* GetDebugText() { return "Waterfall:"; }
	// BW1W120 00734660 BW1M119 0115b7b0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00734650 BW1M119 0115b7f0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055de40 BW1M119 0115b730
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_GWATERFALL; }
	// BW1W120 007341b0 BW1M119 0115c4b0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& param_1);
	// BW1W120 007341d0 BW1M119 0115c420
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);

	// BW1W120 inlined BW1M119 inlined
	GWaterfall() {}

	// BW1W120 00734130 BW1M119 0115c6a0
	GWaterfall(const MapCoords& coords);

	// BW1W120 00734180 BW1M119 0115c510
	static GWaterfall* Create(const MapCoords& coords);
	// BW1W120 007341c0 BW1M119 0115c470
	static bool32_t SaveAll(LHOSFile& file);
};

#endif /* BW1_DECOMP_WATERFALL_INCLUDED_H */
