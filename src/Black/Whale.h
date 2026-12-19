#ifndef BW1_DECOMP_WHALE_INCLUDED_H
#define BW1_DECOMP_WHALE_INCLUDED_H

#include <assert.h>                           /* For static_assert */
#include <stdint.h>                           /* For uint32_t, uint8_t */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "MobileObject.h" /* For struct MobileObject */

// Forward Declares

class Base;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct MapCoords;
class Object;
struct LHPoint;

#define WHALE_COLOUR          0xff303070
#define WHALE_SCALE           2.0f
#define WHALE_SPRAY_INTERVAL  50
#define WHALE_SPRAY_GROWTH    10.0f
#define WHALE_SPRAY_ASPECT    0.5f
#define WHALE_SPRAY_AGE_SPEED 0.5f
#define WHALE_SPRAY_FRAME     49
#define WHALE_SPRAY_COLOUR    0x90ffffff

class Whale : public MobileObject
{
public:
	// BW1W120 00775140 BW1M119 01090cd0
	static void ProcessAll();
	// BW1W120 00775120 BW1M119 01091d60
	static void PreDrawAll();
	// BW1W120 00774e30 BW1M119 01168680
	void PreDraw();
	// BW1W120 00774c50 BW1M119 01168ea0
	static Whale* Create(const MapCoords& coords, const GMobileObjectInfo* info, Object* parent, float y_angle,
	                     float scale);
	// BW1W120 00775170 BW1M119 011683d0
	void Spray(LHPoint* pos);

	float             Speed;
	float             Heading;
	LHListNode<Whale> next;

	// Override methods

	// BW1W120 00774c00 BW1M119 01168fc0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 005612b0 BW1M119 01168220
	virtual char* GetDebugText() { return "Whale:"; }
	// BW1W120 007752c0 BW1M119 011682b0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 007752a0 BW1M119 01168310
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 005612a0 BW1M119 011681f0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_WHALE; }
	// BW1W120 007752e0 BW1M119 01168260
	virtual void ResolveLoad();
	// BW1W120 00561280 BW1M119 011681b0
	virtual void PhysicsEditorCreate(int keep_altitude) {}
	// BW1W120 00775280 BW1M119 01168370
	virtual uint32_t Process();
	// BW1W120 00774e10 BW1M119 01168c50
	virtual void Draw();
	// BW1W120 00774ca0 BW1M119 01168cd0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 00561270 BW1M119 01168170
	virtual bool InteractsWithPhysicsObjects() { return true; }
	// BW1W120 00561290 BW1M119 01168130
	virtual bool32_t CanBecomeAPhysicsObject() { return false; }

	// BW1W120 00561250 BW1M119 inlined
	Whale() {}
	// BW1W120 00774ba0 BW1M119 01169240
	Whale(const MapCoords& coords, const GMobileObjectInfo* info, Object* parent, float y_angle, float scale);
};

#endif /* BW1_DECOMP_WHALE_INCLUDED_H */
