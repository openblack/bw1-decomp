#include "ParticleConstants.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include "PSysAtomCore.h"
#include "PSysManager.h"
#include "PSysRules.h"
#include <minmax.h>

enum FLOCK_ACCN_TYPE
{
	FLOCK_ACCN_TYPE_CONSTANT = 0,
	FLOCK_ACCN_TYPE_LINEAR = 1,
	FLOCK_ACCN_TYPE_SQUARED = 2,
};

#define FLOCK_MIN_DISTANCE 0.01f

#define FIRST_UPDATE_JITTER 20.0f

#define ARTICULATE_GRADIENT_STEP 0.1f

// BW1W120 00685570 BW1M119 inlined
static float __fastcall DotProduct(const LHPoint& a, const LHPoint& b)
{
	return a.z * b.z + a.y * b.y + a.x * b.x;
}

// BW1W120 inlined BW1M119 inlined
static inline float GetAngleBetween(const LHPoint& a, const LHPoint& b)
{
	return acosf(DotProduct(a, b) / (a.GetNorme() * b.GetNorme()));
}

UR_Flocking::UR_Flocking(PersistentOwner* owner) : UpdateRule(owner)
{
	F_InvertAccnIdealVel = false;
	IdealVelAccnType = FLOCK_ACCN_TYPE_LINEAR;
	K_VelocityMatching = 1.0f;
	K_CentralAttraction = 1.0f;
	K_Damping = 0.0f;
	K_FlockDamping = 0.0f;
	K_NeighbourAccn = 0.0f;
	K_NeighbourAvoidance = 1.0f;
	K_IdealVel = 0.0f;
	AccnType = FLOCK_ACCN_TYPE_CONSTANT;
	NeighbourAccnType = FLOCK_ACCN_TYPE_SQUARED;
	F_MaxAccn = 10.0f;
	F_MaxVel = 100.0f;
	GravityForBanking = 10.0f;
	ReducePitchBy = 1.0f;
	ScaleModifier = 1.0f;
	F_InvertAccn = false;
	SpriteRotation = true;
	NeighbourAccnInvert = false;
	LocalScaleFP = NULL;
}

float UR_Flocking::GetAccnScale(float distance, long accn_type, bool invert) const
{
	if (distance < FLOCK_MIN_DISTANCE)
	{
		distance = FLOCK_MIN_DISTANCE;
	}
	float scaled = distance * ScaleModifier;
	float scale;
	if (accn_type == FLOCK_ACCN_TYPE_CONSTANT)
	{
		scale = 1.0f;
	}
	else if (accn_type == FLOCK_ACCN_TYPE_LINEAR)
	{
		scale = scaled;
	}
	else if (accn_type == FLOCK_ACCN_TYPE_SQUARED)
	{
		scale = scaled * scaled;
	}
	return invert ? scale : 1.0f / scale;
}

bool UR_Flocking::ModifyAtomCollection(AtomCollection* collection) const
{
	if (collection->Atoms.GetCount() == 0)
	{
		return true;
	}
	CollectionData* data;
	collection->GetModifierData(this, data);
	LHPoint flockVelocity = data->Centre;
	float   timeStep = PSysManager::TimeStep;
	LHPoint parentPos;
	collection->GetCurrentParentPosInLocals(&parentPos);

	LHPoint averageVelocity(0.0f, 0.0f, 0.0f);
	LHPoint averagePos(0.0f, 0.0f, 0.0f);
	for (GJDoubleLinkList<AtomCore>::Iterator sum(collection->Atoms); !sum.IsFinished(); sum++)
	{
		averageVelocity += sum->Velocity;
		averagePos += sum->LocalPos;
	}
	float oneOverCount = 1.0f / collection->Atoms.GetCount();
	averageVelocity *= oneOverCount;
	averagePos *= oneOverCount;

	LHPoint toParent = parentPos - averagePos;
	LHPoint parentDirection = toParent;
	parentDirection.FastNormalizeInline();
	LHPoint idealAccn = parentDirection *
	                    (GetAccnScale(sqrt(toParent * toParent), IdealVelAccnType, F_InvertAccnIdealVel) * K_IdealVel);
	data->Centre = data->Centre * (1.0f - K_FlockDamping * timeStep) + idealAccn * timeStep;

	for (GJDoubleLinkList<AtomCore>::Iterator it(collection->Atoms); !it.IsFinished(); it++)
	{
		AtomCore* nearest = NULL;
		float     nearestDistanceSq;
		LHPoint   neighbourAccn(0.0f, 0.0f, 0.0f);
		for (GJDoubleLinkList<AtomCore>::Iterator other(collection->Atoms); !other.IsFinished(); other++)
		{
			LHPoint toOther = other->LocalPos - it->LocalPos;
			float   distanceSq = toOther * toOther;
			if (other.GetRef() != it.GetRef())
			{
				float distance = toOther.Normalize();
				if (LocalScaleFP != NULL)
				{
					distance *= LocalScaleFP->GetValue();
				}
				neighbourAccn += toOther * GetAccnScale(distance, NeighbourAccnType, NeighbourAccnInvert);
				if (nearest == NULL || distanceSq < nearestDistanceSq)
				{
					nearest = other.GetRef();
					nearestDistanceSq = distanceSq;
				}
			}
		}
		neighbourAccn *= K_NeighbourAccn / collection->Atoms.GetCount();
		if (nearest != NULL)
		{
			LHPoint relativeVelocity = it->Velocity - flockVelocity;

			LHPoint toNearest = nearest->LocalPos - it->LocalPos;
			float   nearestDistance = toNearest.Normalize();
			if (LocalScaleFP != NULL)
			{
				nearestDistance *= LocalScaleFP->GetValue();
			}
			LHPoint avoidance =
				toNearest * (GetAccnScale(nearestDistance, FLOCK_ACCN_TYPE_SQUARED, false) * K_NeighbourAvoidance);

			LHPoint toCentre = averagePos - it->LocalPos;
			float   centreDistance = toCentre.Normalize();
			LHPoint attraction =
				toCentre * (GetAccnScale(centreDistance, AccnType, F_InvertAccn) * K_CentralAttraction);

			LHPoint velocityMatching = (averageVelocity - relativeVelocity) * K_VelocityMatching;
			if (LocalScaleFP != NULL)
			{
				velocityMatching *= LocalScaleFP->GetValue();
			}

			LHPoint accn = attraction - avoidance + velocityMatching + neighbourAccn;
			float   accnSize = sqrt(accn.GetSquareNorm());
			float   maxAccn = F_MaxAccn;
			if (accnSize > maxAccn)
			{
				accn.SetSize(maxAccn);
			}

			LHPoint velocity = relativeVelocity * (1.0f - timeStep * K_Damping) + accn * timeStep;
			velocity.Add(data->Centre);
			float maxVelocity = F_MaxVel;
			if (maxVelocity * maxVelocity < velocity.GetNormeSq())
			{
				velocity.SetSize(maxVelocity);
			}

			if (SpriteRotation)
			{
				FaceCamera(it.GetRef(), velocity);
			}
			else
			{
				UpdateBanking(it.GetRef(), velocity, (velocity - it->Velocity) * (1.0f / timeStep));
			}
			it->Velocity = velocity;
		}
	}

	for (GJDoubleLinkList<AtomCore>::Iterator moved(collection->Atoms); !moved.IsFinished(); moved++)
	{
		moved->LocalPos = moved->LocalPos + moved->Velocity * timeStep;
	}
	return true;
}

void UR_Flocking::FaceCamera(AtomCore* atom, const LHPoint& velocity) const
{
	LHPoint inCamera = velocity;
	LH3DTech::g_world_to_camera.TransformVector(inCamera);
	atom->SetAngleY(atan2f(-inCamera.y, inCamera.x) + HALF_PI_F);
}

void UR_Flocking::UpdateBanking(AtomCore* atom, const LHPoint& velocity, const LHPoint& acceleration) const
{
	float horizontalSpeed = sqrt(velocity.z * velocity.z + velocity.x * velocity.x);
	float heading = atan2f(velocity.z, velocity.x);
	float pitch = atan2f(velocity.y, horizontalSpeed) * ReducePitchBy;
	float sidewaysAccn;
	if (horizontalSpeed != 0.0f)
	{
		sidewaysAccn = (acceleration.z * velocity.x - acceleration.x * velocity.z) / horizontalSpeed;
	}
	else
	{
		sidewaysAccn = 0.0f;
	}
	float bank = atanf(sidewaysAccn / GravityForBanking);

	LHMatrix rotation;
	rotation.SetIdentity();
	rotation.PostRotateY(-HALF_PI_F);
	rotation.PostRotateX(bank);
	rotation.PostRotateZ(-pitch);
	rotation.PostRotateY(heading);
	atom->SetRotationMatrix(rotation);
}

UR_Rope::CollectionData::CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
{
	FirstUpdate = true;
}

UR_Rope::CollectionData::~CollectionData() {}

void UR_Rope::OnLoaded()
{
	if (AverageDirections < 0.0f || AverageDirections > 1.0f)
	{
		AverageDirections = CLAMPED(AverageDirections, 0.0f, 1.0f);
	}
}

bool UR_Rope::ModifyAtomCollection(AtomCollection* collection) const
{
	if (collection->GetParentAtom() == NULL)
	{
		return false;
	}
	if (collection->Atoms.GetCount() < 2)
	{
		return false;
	}
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->FirstUpdate == true)
	{
		data->FirstUpdate = false;
		PSysManager::PSysRandR3(&data->WindDirection);
		for (GJDoubleLinkList<AtomCore>::Iterator jittered(collection->Atoms); !jittered.IsFinished(); jittered++)
		{
			LHPoint jitter;
			PSysManager::PSysRandR3(&jitter);
			jitter *= FIRST_UPDATE_JITTER;
			jittered->LocalPos = jittered->LocalPos + jitter;
		}
	}

	float   timeStep = PSysManager::TimeStep * TimeSlowdown;
	float   segmentLength = RopeLength / (collection->Atoms.GetCount() - 1.0f);
	LHPoint direction = data->WindDirection;
	collection->GetParentAtom()->RotationMatrix.TransformVector(direction);
	direction.FastNormalizeInline();

	AtomCore* first = collection->Atoms.Head();
	LHPoint   anchor = collection->GetParentAtom()->LocalPos;
	float     oneOverTimeStep = 1.0f / timeStep;
	first->Velocity = (anchor - first->LocalPos) * oneOverTimeStep;
	first->LocalPos = anchor;

	// BW1W120 00d4e6d8 BW1M119 01b42480
	static GJVector<LHPoint> oldPositions;
	oldPositions.SetSize(collection->Atoms.GetCount());
	long index = 0;
	for (GJDoubleLinkList<AtomCore>::Iterator saved(collection->Atoms); !saved.IsFinished(); saved++)
	{
		oldPositions[index++] = saved->LocalPos;
	}

	GJDoubleLinkList<AtomCore>::Iterator previous(collection->Atoms);
	GJDoubleLinkList<AtomCore>::Iterator it = previous.GetNext();
	for (; !it.IsFinished(); it++)
	{
		LHPoint target = previous->LocalPos + direction * segmentLength;
		LHPoint accn = (target - it->LocalPos) * Stiffness + LHPoint(0.0f, -Gravity, 0.0f) + it->Velocity * -Damping;
		it->Velocity = it->Velocity + accn * timeStep;

		LHPoint segment = it->LocalPos - previous->LocalPos;
		segment.FastNormalizeInline();
		direction = direction * (1.0f - AverageDirections) + segment * AverageDirections;
		previous = it;
	}

	previous = collection->Atoms;
	for (it = previous.GetNext(); !it.IsFinished(); it++)
	{
		it->LocalPos = it->LocalPos + it->Velocity * timeStep;
		previous = it;
	}

	previous = collection->Atoms;
	for (it = previous.GetNext(); !it.IsFinished(); it++)
	{
		LHPoint segment = it->LocalPos - previous->LocalPos;
		segment.FastNormalizeInline();
		it->LocalPos = previous->LocalPos + segment * segmentLength;
		previous = it;
	}

	index = 1;
	previous = collection->Atoms;
	for (it = previous.GetNext(); !it.IsFinished(); it++)
	{
		it->Velocity = (it->LocalPos - oldPositions[index++]) * oneOverTimeStep;
		previous = it;
	}
	return true;
}

bool UR_Articulate::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->FirstUpdate == true)
	{
		data->FirstUpdate = false;
		for (GJDoubleLinkList<AtomCore>::Iterator it(collection->Atoms); !it.IsFinished(); it++)
		{
			LHPoint jitter;
			PSysManager::PSysRandR3(&jitter);
			jitter *= FIRST_UPDATE_JITTER;
			it->LocalPos = it->LocalPos + jitter;
		}
	}

	float                                timeStep = PSysManager::TimeStep;
	GJDoubleLinkList<AtomCore>::Iterator previous(NULL);
	GJDoubleLinkList<AtomCore>::Iterator it(collection->Atoms);
	while (!it.IsFinished())
	{
		GJDoubleLinkList<AtomCore>::Iterator next = it.GetNext();
		AtomCore*                            core = it.GetRef();
		AtomData*                            atomData;
		core->GetModifierData(this, atomData);
		if (!next.IsFinished() && !previous.IsFinished())
		{
			LHPoint steps[3];
			steps[0].x = ARTICULATE_GRADIENT_STEP;
			steps[0].y = 0.0f;
			steps[0].z = 0.0f;
			steps[1].x = 0.0f;
			steps[1].y = ARTICULATE_GRADIENT_STEP;
			steps[1].z = 0.0f;
			steps[2].x = 0.0f;
			steps[2].y = 0.0f;
			steps[2].z = ARTICULATE_GRADIENT_STEP;
			float angle = GetAngleBetween(core->LocalPos - previous->LocalPos, next->LocalPos - core->LocalPos);
			for (int axis = 0; axis < 3; axis++)
			{
				LHPoint pos = core->LocalPos + steps[axis];
				(&atomData->Gradient.x)[axis] =
					fabsf(angle) - fabsf(GetAngleBetween(pos - previous->LocalPos, next->LocalPos - pos));
			}
			float nextAngle = GetAngleBetween(core->LocalPos + core->Velocity * timeStep - previous->LocalPos,
			                                  next->LocalPos - (core->LocalPos + core->Velocity * timeStep));
			atomData->AngularSpeed = fabsf(angle - nextAngle) / timeStep;
		}
		else
		{
			atomData->Gradient.x = 0.0f;
			atomData->Gradient.y = 0.0f;
			atomData->Gradient.z = 0.0f;
			atomData->AngularSpeed = 0.0f;
		}
		previous = it;
		it = next;
	}

	GJDoubleLinkList<AtomCore>::Iterator moved(collection->Atoms);
	while (!moved.IsFinished())
	{
		GJDoubleLinkList<AtomCore>::Iterator next = moved.GetNext();
		AtomCore*                            core = moved.GetRef();
		AtomData*                            atomData;
		core->GetModifierData(this, atomData);
		LHPoint velocity = core->Velocity;
		float   damping = CLAMPED(1.0f - atomData->AngularSpeed * VelocityDamping, 0.0f, 1.0f);
		velocity *= damping;
		velocity += atomData->Gradient * K_Spring;
		core->Velocity = velocity;
		core->LocalPos = core->LocalPos + core->Velocity * timeStep;
		moved = next;
	}
	return true;
}

UR_Articulate::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	FirstUpdate = true;
}

UR_Articulate::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), AngularSpeed(0.0f)
{
}
