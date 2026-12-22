#include <windows.h>
#include "PhysicsObject.h"

bool32_t       PhysicsObject::UpdatingPhysics;
Object*        PhysicsObject::PredictionObject;
uint32_t       PhysicsObject::PredictionActive;
int            PhysicsObject::NumSoundEvents;
int            PhysicsObject::MaxObjects;
int            PhysicsObject::NumObjects;
PhysicsObject* PhysicsObject::Objects;

static uint32_t UnusedStatic;

#include "ColourConstants.h"
#include "GameTimeConstants.h"
#include "Abode.h"
#include "Audio.h"
#include "Camera.h"
#include "Creature.h"
#include "Creature3D.h"
#include "CreatureMorph.h"
#include "DeadTree.h"
#include "FireEffect.h"
#include "Fragment.h"
#include "Game.h"
#include "Game3DObject.h"
#include "Global.h"
#include "InterfaceStatus.h"
#include "JCMisc.h"
#include "Landscape.h"
#include <Lionhead/LH3DLib/development/LiquidParticle.h>
#include "Map.h"
#ifdef VERSION_BW1WCI
#include "MobileStaticInfo.h"
#endif
#include "ObjectInfo.h"
#include "Player.h"
#include "Rand.h"
#include "Reaction.h"
#include "RoutePlan.h"
#include "Script.h"
#include "SoundTag.h"
#include "Utils.h"
#include <Lionhead/LH3DLib/development/LH3DFragMesh.h>

#include <Lionhead/LH3DLib/development/LH3DDynamicShadow.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/Water.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <chlasm/LHSample.h>

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 2)
#endif

struct PhysicsSoundEvent
{
	Object* ObjectA;
	Object* ObjectB;
	int     Turns;
};
static PhysicsSoundEvent SoundEvents[PHYSICS_MAX_SOUND_EVENTS];

PhysOb          PhysicsObject::PredictionPhysOb;
static long     PredictionFrame;
static long     NumPredictionFrames;
static LHMatrix PredictionMatrices[PHYSICS_PREDICTION_FRAMES];

static long TargetSounds[] = {
	11, 14, 10, 10, 10, 10, 10, 9,  9,  9,  9,  10, 15, 12, 12, 12, 12,
	12, 20, 15, 23, 19, 14, 13, 14, 15, 15, 16, 18, 17, 21, 22, 24,
#ifdef VERSION_BW1WCI
	0,
#endif
};
static long HitterSounds[] = {
	21, 24, 20, 20, 20, 20, 20, 19, 19, 19, 19, 20, 25, 22, 22, 22, 22,
	22, 30, 25, 35, 31, 24, 23, 24, 25, 25, 21, 21, 21, 33, 34, 42,
#ifdef VERSION_BW1WCI
	45,
#endif
};
static float MaxParticleSize = 5.0f;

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

	spin.x = physics->Physics.InertiaTensor.m[0] * angular_velocity.x +
	         (physics->Physics.InertiaTensor.m[3] * angular_velocity.y +
	          physics->Physics.InertiaTensor.m[6] * angular_velocity.z) +
	         physics->Physics.InertiaTensor.m[9];
	spin.y = physics->Physics.InertiaTensor.m[1] * angular_velocity.x +
	         physics->Physics.InertiaTensor.m[4] * angular_velocity.y +
	         physics->Physics.InertiaTensor.m[7] * angular_velocity.z + physics->Physics.InertiaTensor.m[10];
	spin.z = physics->Physics.InertiaTensor.m[2] * angular_velocity.x +
	         physics->Physics.InertiaTensor.m[5] * angular_velocity.y +
	         physics->Physics.InertiaTensor.m[8] * angular_velocity.z + physics->Physics.InertiaTensor.m[11];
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

void PhysicsObject::RaiseUntilNotIntersecting(PhysicsObject** physics_object)
{
	PhysicsObject* physics = *physics_object;
	float          radius = physics->Physics.Radius;
	{
		LHPoint corners[2];
		corners[1] = physics->Physics.Matrix.GetPos();
		corners[0] = physics->Physics.Matrix.GetPos();
		corners[0].x -= radius;
		corners[0].z -= radius;
		corners[1].x += radius;
		corners[1].z += radius;
		int       minX, maxX, minZ, maxZ;
		MapCoords coords;
		for (int i = 0; i < (int)ARRAY_SIZE(corners); i++)
		{
			GLandscape::ConvertLandscapePointToMapCoord(corners[i], coords);
			if (!coords.InBounds())
				coords.MakeInBounds();
			if (!i || coords.MapX() < minX)
				minX = coords.MapX();
			if (!i || coords.MapX() > maxX)
				maxX = coords.MapX();
			if (!i || coords.MapZ() < minZ)
				minZ = coords.MapZ();
			if (!i || coords.MapZ() > maxZ)
				maxZ = coords.MapZ();
		}
		for (int x = minX; x <= maxX; x++)
		{
			for (int z = minZ; z <= maxZ; z++)
			{
				JustMapXZ cell(x, z);
				if (!cell.InBounds())
					continue;
				for (MapCellIterator it = cell.ToMap()->GetFirstIterator(); it.object;
				     it.object = it.object->GetMapChild(*it.cell), it.MoveToMobileObsIfNeededAndPoss())
				{
					bool32_t add = it.object != physics->CollidedWith &&
					               it.object->ShouldPhysicsRaiseObjectUntilNotIntersectingThis(physics->object);
					for (int j = 0; j < NumObjects && add; j++)
					{
						if (Objects[j].object == it.object)
							add = false;
					}
					if (add && it.object->Game3dObject)
					{
						int index = physics - Objects;
						InternalAddToSystem(it.object);
						*physics_object = physics = &Objects[index];
					}
				}
			}
		}
	}
	LHPoint up(0.0f, 1.0f, 0.0f);
	LHPoint down(0.0f, -1.0f, 0.0f);
	bool    raised;
	do
	{
		float height = 0.0f;
		raised = false;
		PhysicsObject* other = Objects;
		for (int k = 0; k < NumObjects; other++, k++)
		{
			if (other == physics || (physics->Type == PHYSICS_OBJECT_TYPE_VILLAGER && other->Pushed) ||
			    (other->Type == PHYSICS_OBJECT_TYPE_VILLAGER && physics->Pushed))
				continue;
			float distance = other->Physics.Radius + physics->Physics.Radius;
			if (physics->Physics.Matrix.GetPos().GetDistanceSq(other->Physics.Matrix.GetPos()) < distance * distance)
			{
				float a = physics->Physics.GetMaxCompression(&other->Physics, down);
				float b = other->Physics.GetMaxCompression(&physics->Physics, up);
				float compression = max(a, b);
				height = max(height, compression);
				if (height > PHYS_OB_MIN_DISTANCE)
				{
					physics->Physics.Matrix.m[10] += height;
					physics->Physics.FillPositionMatrixGameFriendly(physics->Physics.obj->matrix);
					physics->Physics.SetUpPos();
					raised = true;
					k = NumObjects;
				}
			}
		}
	} while (raised);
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

static inline void AddImpactCircle(float growth, float speed, const LHPoint& pos, long frame)
{
	for (unsigned long i = 0; i < GWATER_MAX_CIRCLES; i++)
	{
		if (!GWater::g_circle[i].IsValid())
		{
			GWater::g_circle[i].SetValid(true);
			GWater::g_circle[i].Pos.Set(pos);
			GWater::g_circle[i].Growth = growth;
			GWater::g_circle[i].Age = 0;
			GWater::g_circle[i].Size = 1.0f;
			GWater::g_circle[i].Aspect = 1.0f;
			GWater::g_circle[i].Frame = frame;
			GWater::g_circle[i].Angle = 0.0f;
			GWater::g_circle[i].Colour = 0xffffffff;
			GWater::g_circle[i].AgeSpeed = speed;
			GWater::g_count_activated_circle++;
			break;
		}
	}
}

static inline void PlayFlybySound()
{
	GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_ROCKPAST_01 + GetTickCount() % PHYSICS_FLYBY_SAMPLES,
	                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
}

void PhysicsObject::GameTurnUpdate()
{
	for (int i = 0; i < NumObjects; i++)
	{
		PhysicsObject* physics = &Objects[i];
		if (physics->object->GetLife() < PHYSICS_LOW_LIFE)
			physics->Physics.Density += PHYSICS_SINK_DENSITY_STEP;
		if (!physics->object->IsAvailable())
		{
			physics->Physics.DeInitialise();
			NumObjects--;
			if (i != NumObjects)
				Objects[i] = Objects[NumObjects];
			i--;
		}
		else
		{
			physics->Physics.OldMatrix = Objects[i].Physics.Matrix;
			physics->ImpactForce.SetNull();
			physics->Physics.LastCollider = NULL;
		}
	}
	if (PredictionActive)
	{
		if (!PredictionObject->IsAvailable())
		{
			PredictionActive = false;
			PredictionPhysOb.DeInitialise();
		}
		else
		{
			PredictionPhysOb.OldMatrix = PredictionPhysOb.Matrix;
			PredictionPhysOb.LastCollider = NULL;
		}
	}
	MapCell* visited[PHYSICS_MAX_VISITED_CELLS];
	int      numVisited = 0;
	for (i = 0; i < NumObjects; i++)
	{
		PhysicsObject& physics = Objects[i];
		if (physics.Active)
		{
			if (physics.Physics.Frozen && !physics.AlwaysRemainsInSystem)
				physics.Active = false;
		}
		else if (!physics.Physics.Frozen)
			physics.Active = true;
	}
	for (i = 0; i < NumObjects; i++)
	{
		PhysicsObject* physics = &Objects[i];
		if (physics->Physics.Frozen)
			continue;
		float   radius = physics->Physics.Radius + range_2d(physics->Physics.Velocity) * PHYSICS_TURN_DURATION;
		LHPoint corners[2];
		corners[1] = physics->Physics.Matrix.GetPos();
		corners[0] = physics->Physics.Matrix.GetPos();
		corners[0].x -= radius;
		corners[0].z -= radius;
		corners[1].x += radius;
		corners[1].z += radius;
		int minX, maxX, minZ, maxZ;
		for (int n = 0; n < (int)ARRAY_SIZE(corners); n++)
		{
			MapCoords coords;
			GLandscape::ConvertLandscapePointToMapCoord(corners[n], coords);
			if (!coords.InBounds())
				coords.MakeInBounds();
			if (!n || coords.MapX() < minX)
				minX = coords.MapX();
			if (!n || coords.MapX() > maxX)
				maxX = coords.MapX();
			if (!n || coords.MapZ() < minZ)
				minZ = coords.MapZ();
			if (!n || coords.MapZ() > maxZ)
				maxZ = coords.MapZ();
		}
		for (int x = minX; x <= maxX && NumObjects < MaxObjects; x++)
		{
			for (int z = minZ; z <= maxZ && NumObjects < MaxObjects; z++)
			{
				JustMapXZ coords(x, z);
				if (!coords.InBounds())
					continue;
				MapCell* cell = coords.ToMap();
				bool     check = true;
				for (int j = 0; check && j < numVisited; j++)
					if (cell == visited[j])
						check = false;
				if (!check)
					continue;
				if (numVisited < PHYSICS_MAX_VISITED_CELLS)
					visited[numVisited++] = cell;
				for (MapCellIterator it = cell->GetFirstIterator(); it.object ? NumObjects < MaxObjects : false;
				     it.object = it.object->GetMapChild(*it.cell), it.MoveToMobileObsIfNeededAndPoss())
				{
					bool32_t add = it.object->InteractsWithPhysicsObjects();
					for (int k = 0; k < NumObjects && add; k++)
					{
						if (Objects[k].object == it.object)
						{
							Objects[k].Active = true;
							add = false;
						}
					}
					if (add && it.object->Game3dObject)
						InternalAddToSystem(it.object);
				}
			}
		}
	}
	for (i = 0; i < NumObjects; i++)
	{
		PhysicsObject* physics = &Objects[i];
		if (!physics->Active)
		{
			physics->Physics.DeInitialise();
			Creature* creature = dynamic_cast<Creature*>(physics->object);
			if (creature)
			{
				LH3DCreature* mesh = creature->GetCreature3D();
				if (mesh)
					mesh->PhysicsOb = NULL;
			}
			NumObjects--;
			if (i != NumObjects)
				Objects[i] = Objects[NumObjects];
			i--;
		}
	}
	UpdatingPhysics = true;
	for (int step = 0; step < PHYSICS_STEPS_PER_TURN; step++)
	{
		PhysicsObject* physics;
		PhysOb*        body;
		for (int indexInStep = 0; indexInStep < NumObjects; indexInStep++)
		{
			physics = &Objects[indexInStep];
			body = &physics->Physics;
			body->ZeroForces();
#ifdef VERSION_BW1WCI
			if (body->CheckVGround())
			{
				physics->object->ReactToPhysicsImpactWithGround();
				GGame::g_game->script->SetObjectHitLand(physics->object);
			}
#else
			body->CheckVGround();
#endif
		}
		for (indexInStep = 0; indexInStep < NumObjects; indexInStep++)
		{
			physics = &Objects[indexInStep];
			body = &physics->Physics;
			if (!physics->object->ChecksVerticesVObjects() || physics->SkipVertexChecks)
				continue;
			for (int j = 0; j < NumObjects; j++)
			{
				if (indexInStep == j)
					continue;
				PhysOb* other = &Objects[j].Physics;
				if (body->Frozen && other->Frozen && !body->Settling && !other->Settling)
					continue;
				if (physics->Type == PHYSICS_OBJECT_TYPE_VILLAGER && Objects[j].Pushed)
					continue;
				if (Objects[j].Type == PHYSICS_OBJECT_TYPE_VILLAGER && physics->Pushed)
					continue;
				if (physics->CollidedWith == Objects[j].object || Objects[j].CollidedWith == physics->object)
					continue;
				float distance = other->Radius + body->Radius;
				if (body->Matrix.GetPos().GetDistanceSq(other->Matrix.GetPos()) < distance * distance)
					body->CheckVFaces(other);
			}
		}
		physics = Objects;
		for (indexInStep = 0; indexInStep < NumObjects; physics++, indexInStep++)
			physics->Physics.UpdateForces();
		LHPoint camera;
		GGame::g_game->GetCamera()->GetPosition(camera);
		for (int motionIndex = 0; motionIndex < NumObjects; motionIndex++)
		{
			physics = &Objects[motionIndex];
			body = &physics->Physics;
			float   oldVelocity = body->Velocity.y;
			LHPoint oldPos = body->Matrix.GetPos();
			if (!body)
				return;
			int motion = body->UpdateMotion();
			if (!body->Frozen && body->Radius * 0.5f > body->Matrix.GetPos().y)
			{
				if (body->Density > 1.0f && physics->object->HasSunk())
				{
					body->Velocity.SetNull();
					body->AngularVelocity.SetNull();
					motion = PHYS_OB_MOTION_SETTLED;
				}
				if (oldVelocity * body->Velocity.y < 0.0f)
					AddImpactCircle(body->Radius * 2.0f, 1.0f / body->Radius,
					                LHPoint(body->Matrix.GetPos().x, PHYSICS_RIPPLE_ALTITUDE, body->Matrix.GetPos().z),
					                GWATER_PLOUF_FRAME);
			}
			const LHPoint& newPos = body->Matrix.GetPos();
			if (newPos.GetDistanceSq(camera) < PHYSICS_FLYBY_DISTANCE_SQ &&
			    oldPos.GetDistanceSq(camera) > PHYSICS_FLYBY_DISTANCE_SQ)
			{
				float vx = body->Velocity.x;
				float vy = body->Velocity.y;
				float vz = body->Velocity.z;
				float speedSq = vx * vx;
				speedSq += vz * vz;
				speedSq += vy * vy;
				if (speedSq > PHYSICS_FLYBY_SPEED_SQ)
				{
					if (physics->object->GetCollideSoundType() == SOUND_COLLISION_TYPE_MUCK)
						PlayFlybySound();
					else
						PlayFlybySound();
				}
			}
			switch (motion)
			{
			case PHYS_OB_MOTION_MOVING: {
				Object* object = physics->object;
				float   x, y, z;
				body->Matrix.GetYXZ(&y, &x, &z);
				LHMatrix matrix;
				body->FillPositionMatrixGameFriendly(matrix);
				LHPoint pos;
				pos.Set(matrix.m[9], matrix.m[10], matrix.m[11]);
				GLandscape::ConvertLandscapePointToMapCoord(pos, object->Pos);
				object->Pos.SetAltitude(pos.y - LH3DIsland::GetAltitude(pos));
				object->SetXYZAngles(x, y, z);
				break;
			}
			case PHYS_OB_MOTION_FALLEN:
				if (physics->object->IsAvailable())
					physics->object->ToBeDeleted(false);
				break;
			case PHYS_OB_MOTION_SETTLED: {
				Object* object = physics->object;
				RemoveReferencesToObject(object);
				float x, y, z;
				body->Matrix.GetYXZ(&y, &x, &z);
				object->SetXYZAngles(x, y, z);
				LHMatrix matrix;
				float    height, altitude;
				if (object->IsVillager(NULL))
				{
					LHPoint& pos = physics->Physics.Matrix.GetPos();
					GLandscape::ConvertLandscapePointToMapCoord(pos, object->Pos);
					altitude = LH3DIsland::GetAltitude(pos);
					height = pos.y;
				}
				else
				{
					body->FillPositionMatrixGameFriendly(matrix);
					LHPoint& pos = matrix.GetPos();
					GLandscape::ConvertLandscapePointToMapCoord(pos, object->Pos);
					altitude = LH3DIsland::GetAltitude(pos);
					height = pos.y;
				}
				height -= altitude;
				object->Pos.SetAltitude(height);
				int index = physics - Objects;
				object = object->EndPhysics(physics, true);
				physics = &Objects[index];
				physics->object = object;
				if (physics->Physics.Shadow)
				{
					physics->Physics.Shadow->Release();
					physics->Physics.Shadow = NULL;
				}
				object->SetXYZAngles(x, y, z);
				body->Frozen = true;
				object->GetWorldMatrix(&object->Game3dObject->matrix);
				GLandscape::DrawListRebuildCount = 1;
				break;
			}
			case PHYS_OB_MOTION_FROZEN:
				if (physics->object->CanBecomeAPhysicsObject() &&
				    !(physics->object->Flags & GAME_THING_WITH_POS_FLAG_IMMOVABLE))
				{
					LHPoint zero(0.0f, 0.0f, 0.0f);
					int     index = physics - Objects;
					if (physics->object->InitialisePhysics(zero, zero, NULL, false, NULL).Started == true)
					{
						physics = &Objects[index];
						body->Frozen = false;
						GLandscape::DrawListRebuildCount = 1;
					}
				}
				break;
			}
			if (physics->Physics.Touched)
			{
				LHPoint&       impact = physics->ImpactForce;
				const LHPoint& force = physics->Physics.TotalForce;
				impact.x += force.x;
				impact.y += force.y;
				impact.z += force.z;
			}
		}
	}
	if (PredictionActive)
		PredictionFrame++;
	for (i = 0; i < NumObjects; i++)
	{
		PhysicsObject* physics = &Objects[i];
		physics->Physics.Force.SetNull();
		physics->Physics.Torque.SetNull();
		if (physics->Type == PHYSICS_OBJECT_TYPE_FALLING_TREE &&
		    physics->Physics.Matrix.GetVectorY().y < PHYSICS_TREE_TILT)
		{
			Object* tree = physics->object;
			if (tree->GetHeight() > PHYSICS_TREE_SOUND_HEIGHT)
				SoundTag::Create(tree->Pos, SoundTag::GetRandomSample(LH_SAMPLE_G_TREEFALL_01, 1), false,
				                 LH_SAMPLE_PLAY_TYPE_RESTART, 0, false, true, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
			physics->Type = PHYSICS_OBJECT_TYPE_FALLEN_TREE;
		}
		if (physics->Physics.Frozen)
		{
			PhysOb&   body = physics->Physics;
			LHMatrix& matrix = body.Matrix;
			GLandscape::ConvertMapCoordToLandscapePoint(physics->object->Pos, matrix.GetPos());
			LHPoint centre;
			TransformVector(matrix, centre, body.CentreOfMass);
			matrix.GetPos() += centre * body.Scale;
		}
		float force = physics->ImpactForce.GetNormeSq();
		if (force > PHYSICS_MIN_IMPACT_SQ)
		{
			float damage = (float)sqrt(force) * (1.0f / PHYSICS_STEPS_PER_TURN);
			physics->ImpactDamage = damage;
			PhysOb* collider = physics->Physics.LastCollider;
			if (collider)
			{
				for (int j = 0; j < NumObjects; j++)
				{
					if (collider == &Objects[j].Physics)
					{
						if (!physics->status)
							physics->status = Objects[j].status;
						physics->WhoHitMe = &Objects[j];
						j = NumObjects;
					}
				}
			}
			else
				physics->WhoHitMe = NULL;
			if (!physics->Physics.Frozen &&
			    (physics->WhoHitMe || physics->Physics.Mass * (PHYS_OB_GRAVITY * 0.5f) < damage))
			{
				float strength = damage / (physics->object->info->weight * PHYS_OB_GRAVITY);
				long  level;
				if (strength < PHYSICS_LIGHT_IMPACT)
					level = IMPACT_SOUND_LEVEL_LIGHT;
				else if (strength > PHYSICS_HEAVY_IMPACT)
					level = IMPACT_SOUND_LEVEL_HEAVY;
				else
					level = IMPACT_SOUND_LEVEL_MEDIUM;
				AttemptToAddSoundEvent(physics, physics->Physics.Matrix.GetPos(), physics->object,
				                       physics->GetGameObjectWhoHitMe(), level);
			}
			physics->object->ReactToPhysicsImpact(physics, false);
			physics = &Objects[i];
			if (physics->FromHand && physics->status && physics->object &&
			    (physics->object->IsLiving() || physics->object->IsRock()) && !physics->object->IsAnyKindOfTree())
				physics->status->GetPlayer()->ConsiderMakingCreatureMimicPlayer(
					physics->status, DETECTED_PLAYER_ACTION_DAMAGE_BY_THROWING, physics->object, MAGIC_TYPE_NONE);
			if (physics->WhoHitMe)
			{
				GGame::g_game->script->SetHitObject(physics->object, physics->GetGameObjectWhoHitMe());
				if (physics->status && physics->object && (physics->object->IsLiving() || physics->object->IsRock()) &&
				    physics->FromHand && !physics->object->IsAnyKindOfTree())
					physics->status->GetPlayer()->ConsiderMakingCreatureMimicPlayer(
						physics->status, DETECTED_PLAYER_ACTION_DAMAGE_BY_THROWING_AT, physics->object,
						MAGIC_TYPE_NONE);
			}
		}
	}
	UpdatingPhysics = false;
	for (i = 0; i < NumSoundEvents; i++)
	{
		PhysicsSoundEvent& event = SoundEvents[i];
		event.Turns--;
		if (event.Turns == 0)
		{
			for (int j = i; j < NumSoundEvents - 1; j++)
				SoundEvents[j] = SoundEvents[j + 1];
			NumSoundEvents--;
			i--;
		}
	}
}

void PhysicsObject::AttemptToAddSoundEvent(PhysicsObject* physics_object, LHPoint& position, Object* object,
                                           Object* hit_by, long type)
{
	if (object && object->PhysicallyDestroysAbodes() && hit_by && hit_by->IsAbode())
		return;
	if (NumSoundEvents == PHYSICS_MAX_SOUND_EVENTS)
		return;
	for (int i = 0; i < NumSoundEvents; i++)
	{
		if ((SoundEvents[i].ObjectA == object && SoundEvents[i].ObjectB == hit_by) ||
		    (SoundEvents[i].ObjectA == hit_by && SoundEvents[i].ObjectB == object))
			return;
	}
	SOUND_COLLISION_TYPE hitter;
	if (!object)
		hitter = SOUND_COLLISION_TYPE_GROUND;
	else
	{
		hitter = object->GetCollideSoundType();
		if (hitter == SOUND_COLLISION_TYPE_FRAGMENT)
			return;
	}
	SOUND_COLLISION_TYPE target;
	if (!hit_by)
		target = SOUND_COLLISION_TYPE_GROUND;
	else
	{
		target = hit_by->GetCollideSoundType();
		if (target == SOUND_COLLISION_TYPE_FRAGMENT)
			return;
	}
	if (target == SOUND_COLLISION_TYPE_GROUND)
	{

		unsigned long colour = PHYSICS_DUST_COLOUR;
		if (!MapCoords(physics_object->Physics.Matrix.GetPos()).IsDryLand())
		{
			LandCell* cell =
				LH3DIsland::GetCell(FloatToInt(physics_object->Physics.Matrix.GetPos().x / MAP_COORDS_METRES_PER_CELL),
			                        FloatToInt(physics_object->Physics.Matrix.GetPos().z / MAP_COORDS_METRES_PER_CELL));
			if (!cell || cell->altitude < PHYSICS_DRY_LAND_ALTITUDE)
			{
				target = SOUND_COLLISION_TYPE_WATER;
				colour = PHYSICS_SPLASH_COLOUR;
				GUtils::ScareFish(&physics_object->Physics.Matrix.GetPos());
			}
			AddImpactCircle(physics_object->Physics.Radius * 2.0f, 1.0f / physics_object->Physics.Radius,
			                LHPoint(physics_object->Physics.Matrix.GetPos().x, PHYSICS_RIPPLE_ALTITUDE,
			                        physics_object->Physics.Matrix.GetPos().z),
			                PHYSICS_SPLASH_FRAME);
		}
		float size = min(physics_object->Physics.Radius * 2.0f, MaxParticleSize);
		for (int j = 0; j < PHYSICS_IMPACT_PARTICLES; j++)
		{
			LHPoint point;
			point.Set(physics_object->Physics.Matrix.GetPos());
			point.y = LH3DIsland::GetAltitude(point);
			LHPoint velocity(((long)GRand::LocalRand(PHYSICS_PARTICLE_RANGE * 2 + 1) - PHYSICS_PARTICLE_RANGE) /
			                     PHYSICS_PARTICLE_SPEED_DIVISOR,
			                 ((long)GRand::LocalRand(PHYSICS_PARTICLE_RANGE * 2 + 1) - PHYSICS_PARTICLE_RANGE) /
			                     PHYSICS_PARTICLE_SPEED_DIVISOR,
			                 ((long)GRand::LocalRand(PHYSICS_PARTICLE_RANGE * 2 + 1) - PHYSICS_PARTICLE_RANGE) /
			                     PHYSICS_PARTICLE_SPEED_DIVISOR);
			AddLiquidParticle(point, velocity, MixWithSnowColour(colour, point), size, LIQUID_PARTICLE_TYPE_PUFF);
		}
	}
	long sound[SOUND_KEY_LENGTH];
	sound[0] = type;
	sound[1] = 0;
	sound[2] = HitterSounds[hitter];
	sound[3] = TargetSounds[target];
	sound[4] = IMPACT_SOUND_EVENT_COLLISION;
	if (hitter == SOUND_COLLISION_TYPE_GRAIN && type == IMPACT_SOUND_LEVEL_HEAVY)
		sound[0] = IMPACT_SOUND_LEVEL_MEDIUM;
	bool32_t follow = true;
	if (sound[2] == IMPACT_SOUND_HITTER_STONE)
		follow = false;
	LHPoint camera;
	GGame::g_game->GetCamera()->GetPosition(camera);
	GGlobal::Global.audio->SamplePlayAnimEffect(object, camera.GetDistance(position), sound, 0,
	                                            GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_EDITOR), follow,
	                                            0.0f, 0.0f);
	PhysicsSoundEvent& event = SoundEvents[NumSoundEvents];
	event.ObjectA = object;
	event.ObjectB = hit_by;
	event.Turns = PHYSICS_SOUND_EVENT_TURNS;
	NumSoundEvents++;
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
				mesh->CombineColorFromPos(LH3D_OBJECT_DEFAULT_COLOR,
				                          PredictionObject->GetFireEffect()->GetFireEffectSpecularColor());
			else
				LH3DIsland::GetColorAndSpecularWithFog(&mesh->matrix.GetPos(), &mesh->color, &mesh->specular);
			mesh->AddForDrawing(NULL);
			if (PredictionObject->IsARootedObject())
				DeadTree::DrawRoots(mesh);
		}
	}
}

void PhysicsObject::DrawAllUnderWater()
{
	for (int i = 0; i < NumObjects; i++)
	{
		PhysOb* body = &Objects[i].Physics;
		if (body->Frozen || body->Matrix.GetPos().y <= -body->Radius)
			continue;
		Object*       object = Objects[i].object;
		Game3DObject* mesh = object->Game3dObject;
		if (!mesh)
			continue;
#ifdef VERSION_BW1WCI
		if (object->info == &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_WATER_CANNON_AMMO])
			continue;
#endif
		if (object->Get3DType() == LH3DObject::ANIMATED)
		{
			LH3DAnim* anim = mesh->GetCurrentAnim();
			if (anim)
			{
				mesh->SetCurrentCycleTime(
					object->MoveAnimByTime(anim, mesh->GetCurrentCycleTime(), GGame::g_game->TimeInc));
				body->PrepareForDraw(mesh, GGame::g_game->TurnFraction);
				mesh->DrawUnderWater();
			}
		}
		else
		{
			body->PrepareForDraw(mesh, GGame::g_game->TurnFraction);
			mesh->DrawUnderWater();
			if (object->IsARootedObject())
			{
				DeadTree::RootObject->SetColorSpecular(mesh->color, mesh->specular);
				DeadTree::RootObject->matrix = mesh->matrix;
				float scale = mesh->GetMesh()->GetBoundingBox().size.x;
				scale *= PHYSICS_UNDERWATER_ROOT_SCALE;
				DeadTree::RootObject->matrix.PreScale(scale, scale, scale);
				DeadTree::RootObject->SetNeedClipping(true);
				DeadTree::RootObject->DrawUnderWater();
			}
		}
		float scale = mesh->scale;
		FlyingObjects::Add(&mesh->matrix.GetPos(), -1, scale * mesh->GetMesh()->BoundingBox.DiagonalLength);
	}
	if (PredictionActive)
	{
		Game3DObject* mesh = PredictionObject->Game3dObject;
		if (mesh)
		{
			if (PredictionObject->Get3DType() == LH3DObject::ANIMATED)
				mesh->SetCurrentCycleTime(PredictionObject->MoveAnimByTime(
					mesh->GetCurrentAnim(), mesh->GetCurrentCycleTime(), GGame::g_game->TimeInc));
			if (!PredictionPhysOb.Shadow)
				PredictionPhysOb.Shadow = LH3DDynamicShadow::Create();
			if (PredictionFrame < NumPredictionFrames)
				mesh->matrix.SetBlend(PredictionMatrices[PredictionFrame], PredictionMatrices[PredictionFrame + 1],
				                      GGame::g_game->TurnFraction);
			else
				mesh->matrix = PredictionMatrices[NumPredictionFrames];
			mesh->matrix.NormaliseMatrixOnly();
			for (int j = 0; j < 9; j++)
				mesh->matrix.m[j] *= PredictionPhysOb.Scale;
			LHPoint centre;
			TransformVector(mesh->matrix, centre, PredictionPhysOb.CentreOfMass);
			mesh->matrix.GetPos() -= centre;
			PredictionPhysOb.Shadow->Prepare(mesh);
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
