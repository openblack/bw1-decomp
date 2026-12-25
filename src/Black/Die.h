#ifndef BW1_DECOMP_DIE_INCLUDED_H
#define BW1_DECOMP_DIE_INCLUDED_H

#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "MobileStatic.h" /* For class MobileStatic */

class Die : public MobileStatic
{
public:
	LHListNode<Die> next;
#ifdef VERSION_BW1WCI
	float    LastXAngle;
	float    LastZAngle;
	int      XRolls;
	int      ZRolls;
	bool32_t Check;

	// BW1WCI 00906bb8 BW1MCI119 null
	static const int MinRolls;

	// Override methods

	// BW1WCI 00528db0 BW1MCI119 01633700
	virtual ~Die();
	// BW1WCI 00528cd0 BW1MCI119 01632aa0
	virtual uint32_t InterfaceValidToTap(GInterfaceStatus* status) { return true; }
	// BW1WCI 00528ce0 BW1MCI119 01632af0
	virtual bool32_t IsDice() { return true; }
	// BW1WCI 00528cf0 BW1MCI119 01632b20
	virtual bool32_t IsDeletedWhenReleasedFromScript() { return true; }
	// BW1WCI 00528d00 BW1MCI119 01632b70
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_DIE; }
	// BW1WCI 00528d10 BW1MCI119 01632ba0
	virtual char* GetDebugText() { return "Die:"; }
	// BW1WCI 00529220 BW1MCI119 01632de0
	virtual bool32_t Load(GameOSFile& file);
	// BW1WCI 00529370 BW1MCI119 01632bd0
	virtual bool32_t Save(GameOSFile& file);
	// BW1WCI 00529110 BW1MCI119 01633060
	virtual uint32_t Process();
	// BW1WCI 00529100 BW1MCI119 016331a0
	virtual uint32_t InterfaceTap(GInterfaceStatus* status);
	// BW1WCI 005291f0 BW1MCI119 01632fd0
	virtual PhysicsObject* InitialisePhysicsFromHand(LHPoint& velocity, LHPoint& angular_velocity,
	                                                 GInterfaceStatus* status, Object* thrower, bool32_t dont_replant);
	// BW1WCI 005290e0 BW1MCI119 016331f0
	virtual Object* EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map);

	// Constructors

	// BW1WCI 00528cb0 BW1MCI119 01633950
	Die();
	// BW1WCI 00528d50 BW1MCI119 01633850
	Die(const MapCoords& coords, float y_angle, float scale);

	// Non-virtual methods

	// BW1WCI 00528e10 BW1MCI119 01633610
	static Die* Create(const MapCoords& coords, float y_angle, float scale);
	// BW1WCI 00528e70 BW1MCI119 016334f0
	long GetValue();
	// BW1WCI 00528f00 BW1MCI119 01633410
	int GetRotationsFromAngle(float angle);
	// BW1WCI 00528fe0 BW1MCI119 inlined
	float GetAngleFromRotations(long rotations);
	// BW1WCI 00528ff0 BW1MCI119 01633250
	void SetValue(long value);
#endif
};

#endif /* BW1_DECOMP_DIE_INCLUDED_H */
