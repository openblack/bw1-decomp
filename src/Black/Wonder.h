#ifndef BW1_DECOMP_WONDER_INCLUDED_H
#define BW1_DECOMP_WONDER_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For enum LH3DObject__ObjectType */

#include "Abode.h" /* For struct Abode */

class Base;
class Creature;
class GAbodeInfo;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct MapCoords;
class MultiMapFixed;
class Object;
class PhysicsObject;
class Town;

class Wonder : public Abode
{
public:
	float Power; /* 0xc4 */

	// BW1W120 00778e60 BW1M119 01169df0
	virtual void DeleteDependancys();
	// BW1W120 00778f20 BW1M119 01169c30
	virtual void MakeFunctional();
	// BW1W120 005611d0 BW1M119 01169460
	virtual bool32_t CanBeHiddenIn() { return false; }
	// BW1W120 00779040 BW1M119 01169930
	virtual GTribeInfo* GetTribe();
	// BW1W120 00778e40 BW1M119 01169e60
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00561210 BW1M119 01169570
	virtual char* GetDebugText() { return "Wonder:"; }
	// BW1W120 007790f0 BW1M119 01169710
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00779080 BW1M119 011697e0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00561200 BW1M119 01169530
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_WONDER; }
	// BW1W120 005611b0 BW1M119 011693c0
	virtual MapCoords GetArrivePos() { return Pos; }
	// BW1W120 005611e0 BW1M119 011694a0
	virtual bool32_t CanActAsAContainer(Creature* creature) { return false; }
	// BW1W120 005611f0 BW1M119 011694f0
	virtual bool32_t IsStoragePit(Creature* creature) { return false; }
	// BW1W120 00779160 BW1M119 01169660
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 00779190 BW1M119 011695b0
	virtual LH3DObject::ObjectType Get3DType();
	// BW1W120 00778f30 BW1M119 01169bc0
	virtual bool32_t Built();
	// BW1W120 00779070 BW1M119 011698c0
	virtual void SetPower(float power);
	// BW1W120 00778fc0 BW1M119 011699a0
	virtual void AddToPlayer();
	// BW1W120 00778f50 BW1M119 01169ab0
	virtual void RemoveFromPlayer();
#ifdef VERSION_BW1WCI
	// BW1WCI 00791580 BW1MCI119 0117f070
	virtual uint32_t GetOverwriteTapToolTip();
#endif

	// BW1W120 00778e80 BW1M119 01169c80
	static Wonder* Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
	                      float food, int wood);

	// BW1W120 inlined BW1M119 inlined
	Wonder() { SetToZero(); }
	// BW1W120 00778e00 BW1M119 01169ee0
	Wonder(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale, float food,
	       int wood);

	// BW1W120 00779060 BW1M119 011698f0
	void SetToZero();
	// BW1W120 00778f10 BW1M119 null
	void fn_00778F10(int param_1);
	// BW1W120 00779030 BW1M119 inlined
	float GetPower();
	// BW1W120 007791d0 BW1M119 null
	void fn_007791D0(PhysicsObject* physics_object);
};

#endif /* BW1_DECOMP_WONDER_INCLUDED_H */
