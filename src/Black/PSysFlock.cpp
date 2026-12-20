#include "ParticleConstants.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include "PSysAtomCore.h"
#include "PSysManager.h"
#include "PSysRules.h"

enum FLOCK_ACCN_TYPE
{
	FLOCK_ACCN_TYPE_CONSTANT = 0,
	FLOCK_ACCN_TYPE_LINEAR = 1,
	FLOCK_ACCN_TYPE_SQUARED = 2,
};

#define FLOCK_MIN_DISTANCE 0.01f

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

void UR_Flocking::FaceCamera(AtomCore* atom, const LHPoint& velocity) const
{
	LHPoint inCamera = velocity;
	LH3DTech::g_world_to_camera.TransformVector(inCamera);
	atom->SetAngleY(atan2f(-inCamera.y, inCamera.x) + HALF_PI_F);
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
		AverageDirections = AverageDirections > 0.0f ? (AverageDirections < 1.0f ? AverageDirections : 1.0f) : 0.0f;
	}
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
