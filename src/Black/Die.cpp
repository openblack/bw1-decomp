#ifdef VERSION_BW1WCI

#include "Die.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For PI_F, HALF_PI_F, TWO_PI, WRAP_BELOW */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */

#include "Game.h"
#include "GameOSFile.h"
#include "MobileStaticInfo.h"
#include "PhysicsObject.h"

// BW1WCI 00906b74 BW1MCI119 0171dd18
const long DieValues[4][4] = {
	{1, 5, 6, 2}, //
	{4, 4, 4, 4}, //
	{6, 2, 1, 5}, //
	{3, 3, 3, 3}, //
};
// BW1WCI 00906bb4 BW1MCI119 0171dde4
const float DieAngleTolerance = 0.8f;
const int   Die::MinRolls = 4;

Die::Die() {}

Die::Die(const MapCoords& coords, float y_angle, float scale)
	: MobileStatic(coords, &GMobileStaticInfo::GetInfo()[MOBILE_STATIC_INFO_TOY_DIE], NULL, y_angle, scale)
{
	GGame::g_game->GameLists.dice.AddToFirst(this);
	Check = true;
}

Die::~Die()
{
	GGame::g_game->GameLists.dice.Remove(this);
}

Die* Die::Create(const MapCoords& coords, float y_angle, float scale)
{
	Die* die = NEW(30) Die(coords, y_angle, scale);
	die->CallVirtualFunctionsForCreation(coords);
	return die;
}

long Die::GetValue()
{
	long value = -1;
	if (!InPhysics)
	{
		if ((XRolls + ZRolls >= MinRolls && ZRolls > 0 && XRolls > 0) || !Check)
		{
			float xAngle = GetXAngle();
			float zAngle = GetZAngle();
			int   xRotations = GetRotationsFromAngle(xAngle);
			int   zRotations = GetRotationsFromAngle(zAngle);
			if (xRotations >= 0 && zRotations >= 0)
			{
				value = DieValues[xRotations][zRotations];
			}
		}
	}
	return value;
}

int Die::GetRotationsFromAngle(float angle)
{
	int  rotations = -1;
	bool positive = true;
	if (angle < 0.0f)
	{
		angle *= -1.0f;
		positive = false;
	}
	float low = angle - DieAngleTolerance;
	float high = DieAngleTolerance + angle;
	if (angle < DieAngleTolerance)
	{
		rotations = 0;
	}
	else if (low < HALF_PI_F && high > HALF_PI_F)
	{
		rotations = positive ? 1 : 3;
	}
	else if (low < PI_F && high > PI_F)
	{
		rotations = 2;
	}
	else if (low < 3 * HALF_PI_F && high > 3 * HALF_PI_F)
	{
		rotations = positive ? 3 : 1;
	}
	return rotations;
}

float Die::GetAngleFromRotations(long rotations)
{
	return rotations * HALF_PI_F;
}

void Die::SetValue(long value)
{
	long xRotations = 0;
	long zRotations = 0;
	bool searching = true;
	for (int x = 0; x < 4 && searching; x++)
	{
		for (int z = 0; z < 4 && searching; z++)
		{
			if (DieValues[x][z] == value)
			{
				searching = false;
				xRotations = x;
				zRotations = z;
			}
		}
	}
	SetXYZAngles(GetAngleFromRotations(xRotations), GetYAngle(), GetAngleFromRotations(zRotations));
	LHPoint        velocity(0.0f, 0.0f, 0.0f);
	PhysicsObject* physicsObject = InitialisePhysics(velocity, velocity, NULL, true, NULL).Physics;
	if (physicsObject != NULL)
	{
		physicsObject->Physics.AdjustToGroundLevel(false, false);
		PhysicsObject::RaiseUntilNotIntersecting(&physicsObject);
	}
	XRolls = MinRolls;
	ZRolls = MinRolls;
}

Object* Die::EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map)
{
	return Fixed::EndPhysics(physics_object, insert_back_into_map);
}

uint32_t Die::InterfaceTap(GInterfaceStatus* status)
{
	return true;
}

uint32_t Die::Process()
{
	if (InPhysics)
	{
		PhysicsObject* physicsObject = PhysicsObject::SearchForPhysicsObject(this);
		if (physicsObject != NULL && physicsObject->FromHand)
		{
			float xAngle = GetXAngle();
			WRAP_BELOW(xAngle, 0.0f, TWO_PI);
			float zAngle = GetZAngle();
			WRAP_BELOW(zAngle, 0.0f, TWO_PI);
			if (LastXAngle <= PI_F && xAngle > PI_F)
			{
				XRolls++;
			}
			if (LastZAngle <= PI_F && zAngle > PI_F)
			{
				ZRolls++;
			}
			LastXAngle = xAngle;
			LastZAngle = zAngle;
		}
	}
	return true;
}

PhysicsObject* Die::InitialisePhysicsFromHand(LHPoint& velocity, LHPoint& angular_velocity, GInterfaceStatus* status,
                                              Object* thrower, bool32_t dont_replant)
{
	XRolls = 0;
	ZRolls = 0;
	return Object::InitialisePhysicsFromHand(velocity, angular_velocity, status, thrower, dont_replant);
}

bool32_t Die::Load(GameOSFile& file)
{
	if (MobileStatic::Load(file))
	{
		file.ReadIt(LastXAngle);
		file.ReadIt(LastZAngle);
		file.ReadIt(XRolls);
		file.ReadIt(ZRolls);
		file.ReadIt(Check);
		return true;
	}
	return false;
}

bool32_t Die::Save(GameOSFile& file)
{
	if (MobileStatic::Save(file))
	{
		file.WriteIt(LastXAngle);
		file.WriteIt(LastZAngle);
		file.WriteIt(XRolls);
		file.WriteIt(ZRolls);
		file.WriteIt(Check);
		return true;
	}
	return false;
}

#endif
