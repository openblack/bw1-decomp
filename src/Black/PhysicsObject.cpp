#include <windows.h>
#include "GameTimeConstants.h"
#include "PhysicsObject.h"

#include "Abode.h"
#include "ColourConstants.h"
#include "Game3DObject.h"
#include "DeadTree.h"
#include "FireEffect.h"
#include "Fragment.h"
#include "Game.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "Reaction.h"
#include "ViscousLiquid.h"

PhysicsObject* PhysicsObject::Objects;
int            PhysicsObject::NumObjects;
int            PhysicsObject::MaxObjects;
int            PhysicsObject::NumSoundEvents;
bool32_t       PhysicsObject::UpdatingPhysics;

uint32_t        PhysicsObject::PredictionActive;
Object*         PhysicsObject::PredictionObject;
PhysOb          PhysicsObject::PredictionPhysOb;
static LHMatrix PredictionMatrices[PHYSICS_PREDICTION_FRAMES];
static long     NumPredictionFrames;
static long     PredictionFrame;

// BW1W120 007fcb30 BW1M119 inlined
inline void __fastcall TransformVector(const LHMatrix& matrix, LHPoint& result, const LHPoint& vector)
{
	result.x = vector.x * matrix.m[0] + vector.y * matrix.m[3] + vector.z * matrix.m[6];
	result.y = vector.x * matrix.m[1] + vector.y * matrix.m[4] + vector.z * matrix.m[7];
	result.z = vector.x * matrix.m[2] + vector.y * matrix.m[5] + vector.z * matrix.m[8];
}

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

PhysicsObject* PhysicsObject::AddObject(Object* object, const LHPoint& velocity, const LHPoint& angular_velocity,
                                        Object* thrower, GInterfaceStatus* status)
{
	if (!object->CanBecomeAPhysicsObject())
		return NULL;
	if (object->Flags & GAME_THING_WITH_POS_FLAG_IMMOVABLE)
		return NULL;
	MakeSureEndSlotIsFree();
	bool32_t       found = false;
	int            index;
	PhysicsObject* existing;
	for (int i = 0; i < NumObjects; i++)
	{
		if (Objects[i].object == object)
		{
			found = true;
			index = i;
			existing = &Objects[i];
		}
	}
	if (found)
	{
		if (existing->Physics.Frozen)
		{
			Objects[index].Physics.DeInitialise();
			NumObjects--;
			if (index != NumObjects)
				Objects[index] = Objects[NumObjects];
		}
		else
			return NULL;
	}
	Game3DObject* mesh = object->Game3dObject;
	MakeSureEndSlotIsFree();
	PhysicsObject* physics = &Objects[NumObjects];

	physics->Physics.Initialise(mesh, object->GetScale());
	object->SetUpPhysOb(&physics->Physics);
	LHPoint spin;
	LHMATRIX_TRANSFORM_POINT(spin, angular_velocity, physics->Physics.InertiaTensor);
	TransformVector(physics->Physics.Matrix, physics->Physics.AngularVelocity, spin);
	physics->Physics.Velocity = velocity;
	if (physics->Physics.Velocity.GetNormeSq() > PhysOb::MaximumVelocity * PhysOb::MaximumVelocity)
		physics->Physics.Velocity.SetLength(PhysOb::MaximumVelocity);
	physics->object = object;
	physics->CollidedWith = thrower;
	physics->Physics.Frozen = false;
	if (dynamic_cast<Villager*>(object))
		physics->Type = PHYSICS_OBJECT_TYPE_VILLAGER;
	else
		physics->Type = PHYSICS_OBJECT_TYPE_NORMAL;
	physics->Flags = PHYSICS_OBJECT_FLAG_ACTIVE;
	physics->AlwaysRemainsInSystem = object->GetAlwaysRemainsInPhysicsInternalSystem();
	physics->status = status;
	physics->ImpactForce.SetNull();
	physics->WhoHitMe = NULL;
	NumObjects++;
	return physics;
}

void PhysicsObject::MakeSureEndSlotIsFree()
{
	if (NumObjects == MaxObjects)
	{
		MaxObjects += PHYSICS_OBJECT_ALLOCATION_STEP;
		PhysicsObject* newObjects = NEW(436) PhysicsObject[MaxObjects];
		if (Objects)
		{
			memcpy(newObjects, Objects, sizeof(PhysicsObject) * NumObjects);
			delete[] Objects;
		}
		PhysicsObject* physics = newObjects;
		for (int i = 0; i < NumObjects; physics++, i++)
		{
			if (physics->WhoHitMe)
				physics->WhoHitMe = &newObjects[physics->WhoHitMe - Objects];
		}
		Objects = newObjects;
	}
}

void PhysicsObject::InternalAddToSystem(Object* object)
{
	Game3DObject* mesh = object->Game3dObject;
	object->GetWorldMatrix(&mesh->matrix);
	MakeSureEndSlotIsFree();
	PhysicsObject* physics = &Objects[NumObjects];
	physics->Physics.Initialise(mesh, object->GetScale());
	object->SetUpPhysOb(&physics->Physics);
	physics->Physics.AngularVelocity.Set(0.0f, 0.0f, 0.0f);
	physics->Physics.Velocity.Set(0.0f, 0.0f, 0.0f);
	physics->object = object;
	physics->CollidedWith = NULL;
	physics->Physics.Frozen = true;
	physics->ImpactDamage = 0.0f;
	if (dynamic_cast<Villager*>(object))
		physics->Type = PHYSICS_OBJECT_TYPE_VILLAGER;
	else
		physics->Type = PHYSICS_OBJECT_TYPE_NORMAL;
	physics->status = NULL;
	physics->ImpactForce.SetNull();
	physics->WhoHitMe = NULL;
	physics->Flags = PHYSICS_OBJECT_FLAG_ACTIVE;
	physics->AlwaysRemainsInSystem = object->GetAlwaysRemainsInPhysicsInternalSystem();
	NumObjects++;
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

Object* PhysicsObject::RemoveObject(Object* object, bool insert_back_into_map, bool end_physics)
{
	if (UpdatingPhysics == true)
		return NULL;
	Object* result = NULL;
	for (int i = 0; i < NumObjects; i++)
	{
		Object* current = Objects[i].object;
		if (current == object)
		{
			float x, y, z;
			Objects[i].Physics.Matrix.GetYXZ(&y, &x, &z);
			current->SetXYZAngles(x, y, z);
			LHMatrix matrix;
			Objects[i].Physics.FillPositionMatrixGameFriendly(matrix);
			LHPoint pos;
			pos.Set(matrix.m[9], matrix.m[10], matrix.m[11]);
			current->Pos.SetWholeX((long)(pos.x / (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL)));
			current->Pos.SetWholeZ((long)(pos.z / (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL)));
			current->Pos.SetAltitude(pos.y - LH3DIsland::GetAltitude(pos));
			if (end_physics)
			{
				current = current->EndPhysics(&Objects[i], insert_back_into_map);
				if (Objects[i].Landed && current->Pos.IsLand())
					current->DropSfx();
			}
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(current, REACTION_REACT_TO_FLYING_OBJECT);
			current->Flags &= ~GAME_THING_WITH_POS_FLAG_IN_PHYSICS;
			current->SetXYZAngles(x, y, z);
			Objects[i].Physics.DeInitialise();
			current->GetWorldMatrix(&current->Game3dObject->matrix);
			result = current;
			NumObjects--;
			if (i != NumObjects)
			{
				Objects[i] = Objects[NumObjects];
				i--;
			}
		}
		else if (object->PhysicallyDestroysAbodes())
		{
			Abode* abode = dynamic_cast<Abode*>(current);
			if (abode)
			{
				if (abode->DestructionMesh && abode->DestructionMesh->LastHitter == object)
					abode->DestructionMesh->LastHitter = NULL;
				if (Objects[i].CollidedWith == object)
					Objects[i].CollidedWith = NULL;
			}
		}
	}
	return result;
}

void PhysicsObject::RemoveReferencesToObject(Object* object)
{
	PhysicsObject* physics = Objects;
	for (int i = 0; i < NumObjects; physics++, i++)
	{
		if (object->PhysicallyDestroysAbodes())
		{
			Abode* abode = dynamic_cast<Abode*>(physics->object);
			if (abode)
			{
				if (abode->DestructionMesh && abode->DestructionMesh->LastHitter == object)
					abode->DestructionMesh->LastHitter = NULL;
				if (physics->CollidedWith == object)
					physics->CollidedWith = NULL;
			}
		}
	}
}

void PhysicsObject::DrawAll()
{
	PhysicsObject* physics = Objects;
	for (int i = 0; i < NumObjects; physics++, i++)
	{
		if (!physics->Physics.Frozen && physics->Physics.Matrix.GetPos().y > -physics->Physics.Radius)
		{
			Object*       object = physics->object;
			Game3DObject* mesh = object->Game3dObject;
			Fragment*     fragment = dynamic_cast<Fragment*>(object);
			if (fragment)
			{
				if (fragment->frag_mesh && mesh)
					fragment->frag_mesh->Draw(&mesh->matrix, mesh->matrix.GetPos());
			}
			else if (mesh)
			{
				bool32_t shadowed = false;
				if (object->Get3DType() == LH3DObject::ANIMATED)
				{
					shadowed = mesh->IsHumanShadowed();
					if (shadowed)
						mesh->SetHumanShadowed(false);
					mesh->SetCurrentCycleTime(object->MoveAnimByTime(
						mesh->GetCurrentAnim(), mesh->GetCurrentCycleTime(), GGame::g_game->TimeInc));
				}
				Objects[i].object->DrawOutOfMap(true);
				Objects[i].Matrix = Objects[i].object->Game3dObject->matrix;
				if (shadowed)
					mesh->SetHumanShadowed(true);
			}
		}
	}
	if (PredictionActive)
	{
		Game3DObject* mesh = PredictionObject->Game3dObject;
		if (mesh)
		{
			if (PredictionObject->GetFireEffect())
				mesh->CombineColorFromPos(0xffffffff, PredictionObject->GetFireEffect()->GetFireEffectSpecularColor());
			else
				LH3DIsland::GetColorAndSpecularWithFog(&mesh->matrix.GetPos(), &mesh->color, &mesh->specular);
			mesh->AddForDrawing(NULL);
			if (PredictionObject->IsARootedObject())
				DeadTree::DrawRoots(mesh);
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
