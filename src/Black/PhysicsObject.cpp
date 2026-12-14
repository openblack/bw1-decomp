#include <windows.h>
#include "GameTimeConstants.h"
#include "PhysicsObject.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/Water.h>

#include "Audio.h"
#include "Camera.h"
#include "CreatureMorph.h"
#include "Global.h"
#include "Rand.h"
#include "Utils.h"
#include "LiquidParticle.h"
#include "JCMisc.h"
#include <Lionhead/LH3DLib/development/LH3DDynamicShadow.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include "Abode.h"
#include "ColourConstants.h"
#include "Game3DObject.h"
#include "DeadTree.h"
#include "FireEffect.h"
#include "Fragment.h"
#include "Game.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "Map.h"
#include "Reaction.h"
#include "ViscousLiquid.h"

struct PhysicsSoundEvent
{
	Object* ObjectA;
	Object* ObjectB;
	int     Turns;
};
static PhysicsSoundEvent SoundEvents[PHYSICS_MAX_SOUND_EVENTS];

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
		int minX, maxX, minZ, maxZ;
		for (int i = 0; i < (int)ARRAY_SIZE(corners); i++)
		{
			MapCoords coords;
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
					LH3DObject* mesh = physics->Physics.obj;
					physics->Physics.Matrix.GetPos().y += height;
					physics->Physics.FillPositionMatrixGameFriendly(mesh->matrix);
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

static inline void AddImpactCircle(const LHPoint& pos, float radius, long frame)
{
	float x = pos.x;
	float z = pos.z;
	float speed = 1.0f / radius;
	float growth = radius * 2.0f;
	for (unsigned long i = 0; i < GWATER_MAX_CIRCLES; i++)
	{
		GWater::Circle& circle = GWater::g_circle[i];
		if (!circle.IsValid())
		{
			circle.SetValid(true);
			circle.Pos.Set(x, PHYSICS_RIPPLE_ALTITUDE, z);
			circle.Growth = growth;
			circle.Age = 0;
			circle.Size = 1.0f;
			circle.Aspect = 1.0f;
			circle.Frame = frame;
			circle.Angle = 0.0f;
			circle.Colour = 0xffffffff;
			circle.AgeSpeed = speed;
			GWater::g_count_activated_circle++;
			break;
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
	SOUND_COLLISION_TYPE hitter = SOUND_COLLISION_TYPE_GROUND;
	if (object)
	{
		hitter = object->GetCollideSoundType();
		if (hitter == SOUND_COLLISION_TYPE_FRAGMENT)
			return;
	}
	SOUND_COLLISION_TYPE target = SOUND_COLLISION_TYPE_GROUND;
	if (hit_by)
	{
		target = hit_by->GetCollideSoundType();
		if (target == SOUND_COLLISION_TYPE_FRAGMENT)
			return;
	}
	if (target == SOUND_COLLISION_TYPE_GROUND)
	{
		LHPoint&      pos = physics_object->Physics.Matrix.GetPos();
		unsigned long colour = PHYSICS_DUST_COLOUR;
		if (!MapCoords(pos).IsDryLand())
		{
			LandCell* cell = LH3DIsland::GetCell(FloatToInt(pos.x / MAP_COORDS_METRES_PER_CELL),
			                                     FloatToInt(pos.z / MAP_COORDS_METRES_PER_CELL));
			if (!cell || cell->altitude < PHYSICS_DRY_LAND_ALTITUDE)
			{
				target = SOUND_COLLISION_TYPE_WATER;
				colour = PHYSICS_SPLASH_COLOUR;
				GUtils::ScareFish(&pos);
			}
			AddImpactCircle(pos, physics_object->Physics.Radius, PHYSICS_SPLASH_FRAME);
		}
		float size = min(physics_object->Physics.Radius * 2.0f, MaxParticleSize);
		for (int j = 0; j < PHYSICS_IMPACT_PARTICLES; j++)
		{
			LHPoint point;
			point = pos;
			point.y = LH3DIsland::GetAltitude(point);
			LHPoint velocity;
			velocity.z = ((long)GRand::LocalRand(PHYSICS_PARTICLE_RANGE * 2 + 1) - PHYSICS_PARTICLE_RANGE) *
			             PHYSICS_PARTICLE_SPEED;
			velocity.y = ((long)GRand::LocalRand(PHYSICS_PARTICLE_RANGE * 2 + 1) - PHYSICS_PARTICLE_RANGE) *
			             PHYSICS_PARTICLE_SPEED;
			velocity.x = ((long)GRand::LocalRand(PHYSICS_PARTICLE_RANGE * 2 + 1) - PHYSICS_PARTICLE_RANGE) *
			             PHYSICS_PARTICLE_SPEED;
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
	SoundEvents[NumSoundEvents].ObjectA = object;
	SoundEvents[NumSoundEvents].ObjectB = hit_by;
	SoundEvents[NumSoundEvents].Turns = PHYSICS_SOUND_EVENT_TURNS;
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
				float scale = mesh->GetMesh()->GetBoundingBox().size.x * PHYSICS_UNDERWATER_ROOT_SCALE;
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
			LHMatrix& matrix = mesh->matrix;
			if (PredictionFrame < NumPredictionFrames)
				matrix.SetBlend(PredictionMatrices[PredictionFrame], PredictionMatrices[PredictionFrame + 1],
				                GGame::g_game->TurnFraction);
			else
				matrix = PredictionMatrices[NumPredictionFrames];
			matrix.NormaliseMatrixOnly();
			for (int j = 0; j < 9; j++)
				matrix.m[j] *= PredictionPhysOb.Scale;
			LHPoint centre;
			TransformVector(matrix, centre, PredictionPhysOb.CentreOfMass);
			matrix.GetPos() -= centre;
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
