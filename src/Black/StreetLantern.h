#ifndef BW1_DECOMP_STREET_LANTERN_INCLUDED_H
#define BW1_DECOMP_STREET_LANTERN_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/ScriptEnums.h>               /* For enum SCRIPT_OBJECT_TYPE */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "Object.h" /* For struct Object */

// Forward Declares

class Base;
class Creature;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class GMobileStaticInfo;
class LHOSFile;
struct MapCoords;

class GStreetLantern : public Object
{
public:
	// BW1W120 00da0a10
	static bool LanternsOn;

	LHListNode<GStreetLantern> next;
#ifdef VERSION_BW1WCI
	uint8_t  field_0x58[0x8];
	bool32_t Active;

	// BW1WCI 00575bb0 BW1MCI119 01570260
	virtual bool32_t IsActive() const { return Active; }
#else
	uint8_t field_0x58[0xc];
#endif

	// Override methods

	// BW1W120 007347c0 BW1M119 0153e0a0
	virtual ~GStreetLantern();
	// BW1W120 00734ab0 BW1M119 0153d830
	virtual void ToBeDeleted(int param_1);
	// BW1W120 00561460 BW1M119 0153d290
	virtual char* GetDebugText() { return "GStreetLantern:"; }
	// BW1W120 00734be0 BW1M119 0153d590
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00734c90 BW1M119 0153d460
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00561450 BW1M119 0153d250
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_GSTREET_LANTERN; }
	// BW1W120 00561440 BW1M119 0153d210
	virtual bool32_t IsStreetLantern() { return true; }
	// BW1W120 00734d40 BW1M119 01003670
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 00734a70 BW1M119 01030370
	virtual void Draw();
	// BW1W120 00734810 BW1M119 0153dd60
	virtual void CallVirtualFunctionsForCreation(const MapCoords& param_1);
	// BW1W120 007349d0 BW1M119 0153dd10
	virtual bool InteractsWithPhysicsObjects();
	// BW1W120 00734d50 BW1M119 0153d2d0
	virtual bool32_t CreatureMustAvoid(Creature* param_1);
	// BW1W120 00734b10 BW1M119 0153d6c0
	virtual uint32_t SaveObject(LHOSFile& param_1, const MapCoords* param_2);

	// BW1W120 inlined BW1M119 inlined
	GStreetLantern() { SetToZero(); }

	// Static methods

	// BW1W120 007346e0 BW1M119 0153e170
#ifdef VERSION_BW1WCI
	static GStreetLantern* Create(const MapCoords& coords, const GMobileStaticInfo* info, float scale = 1.0f);
#else
	static GStreetLantern* Create(const MapCoords& coords, const GMobileStaticInfo* info);
#endif
	// BW1W120 00734a30 BW1M119 0153da00
	static uint32_t IsALaternWithinDistance(MapCoords coords, float max_dist);
	// BW1W120 007349e0 BW1M119 01090430
	static void SetLanternsOn(bool on);

	// BW1W120 00734800 BW1M119 0153e060
	void SetToZero();
};

#endif /* BW1_DECOMP_STREET_LANTERN_INCLUDED_H */
