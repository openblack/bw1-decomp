#include <windows.h>
#include "GameTimeConstants.h"
#include "PhysicsObject.h"

#include "Abode.h"
#include "ColourConstants.h"
#include "Game3DObject.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "Reaction.h"
#include "ViscousLiquid.h"

static PhysicsObject* Objects;
static int            NumObjects;
static int            MaxObjects;
static int            NumSoundEvents;
static bool32_t       UpdatingPhysics;

uint32_t        PhysicsObject::PredictionActive;
Object*         PhysicsObject::PredictionObject;
PhysOb          PhysicsObject::PredictionPhysOb;
static LHMatrix PredictionMatrices[PHYSICS_PREDICTION_FRAMES];
static long     NumPredictionFrames;
static long     PredictionFrame;

void PhysicsObject::DeleteAll()
{
	for (int i = 0; i < NumObjects; i++)
		Objects[i].Physics.DeInitialise();
	delete[] Objects;
	Objects = NULL;
	NumObjects = 0;
	MaxObjects = 0;
	NumSoundEvents = 0;
	if (PredictionActive)
	{
		PredictionActive = false;
		PredictionPhysOb.DeInitialise();
		PredictionObject = NULL;
	}
}

PhysicsObject::PhysicsObject()
{
	Matrix.SetIdentity();
}

PhysicsObject::~PhysicsObject() {}

void PhysicsObject::MakeSureEndSlotIsFree()
{
	int capacity = MaxObjects;
	if (NumObjects == capacity)
	{
		capacity += PHYSICS_OBJECT_ALLOCATION_STEP;
		MaxObjects = capacity;
		PhysicsObject* newObjects = NEW(436) PhysicsObject[capacity];
		if (Objects)
		{
			memcpy(newObjects, Objects, sizeof(PhysicsObject) * NumObjects);
			delete[] Objects;
		}
		for (int i = 0; i < NumObjects; i++)
		{
			if (newObjects[i].WhoHitMe)
				newObjects[i].WhoHitMe = &newObjects[newObjects[i].WhoHitMe - Objects];
		}
		Objects = newObjects;
	}
}

Object* PhysicsObject::GetGameObjectWhoHitMe()
{
	return WhoHitMe ? WhoHitMe->object : NULL;
}

GInterfaceStatus* PhysicsObject::GetInterfaceStatusWhoHitMe()
{
	return WhoHitMe ? WhoHitMe->status : NULL;
}

void PhysicsObject::UpdateFakeObject(long count)
{
	count = min(count, PHYSICS_PREDICTION_FRAMES - 1);
	NumPredictionFrames = count;
	for (int i = 0; i < count; i++)
	{
		PredictionMatrices[i] = PredictionPhysOb.Matrix;
		for (int j = 0; j < PHYSICS_STEPS_PER_TURN; j++)
		{
			PredictionPhysOb.ZeroForces();
			PredictionPhysOb.CheckVGround();
			PredictionPhysOb.UpdateForces();
			PredictionPhysOb.UpdateMotion();
		}
	}
	PredictionMatrices[i] = PredictionPhysOb.Matrix;
	PredictionFrame = 0;
}

PhysicsObject* PhysicsObject::SearchForPhysicsObject(Object* object)
{
	PhysicsObject* physics = Objects;
	for (int i = 0; i < NumObjects; physics++, i++)
	{
		if (physics->object == object)
			return physics;
	}
	return NULL;
}

Object* PhysicsObject::FindObject(bool32_t(__cdecl* check)(GameThingWithPos* thing, SCRIPT_OBJECT_TYPE type,
                                                           uint32_t subtype),
                                  SCRIPT_OBJECT_TYPE type, uint32_t subtype)
{
	PhysicsObject* physics = Objects;
	for (int i = 0; i < NumObjects; i++, physics++)
	{
		if (check(physics->object, type, subtype))
			return physics->object;
	}
	return NULL;
}

#ifndef VERSION_BW1W100
PhysicsObject* PhysicsObject::GetLastObject()
{
	return &Objects[NumObjects - 1];
}
#endif

void PhysicsObject::RemoveReferencesToObject(Object* object)
{
	PhysicsObject* physics = Objects;
	for (int i = 0; i < NumObjects; i++)
	{
		if (object->PhysicallyDestroysAbodes())
		{
			Abode* abode = dynamic_cast<Abode*>(physics[i].object);
			if (abode)
			{
				if (abode->DestructionMesh && abode->DestructionMesh->LastHitter == object)
					abode->DestructionMesh->LastHitter = NULL;
				if (physics[i].CollidedWith == object)
					physics[i].CollidedWith = NULL;
			}
		}
	}
}

GPlayer* PhysicsObject::GetPlayer()
{
	if (!status)
		return NULL;
	return status->GetPlayer();
}

#ifndef VERSION_BW1W100
GPlayer* PhysicsObject::GetPlayerWhoHitMe()
{
	if (!GetInterfaceStatusWhoHitMe())
		return NULL;
	return GetInterfaceStatusWhoHitMe()->GetPlayer();
}
#endif
