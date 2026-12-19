#include "GameTimeConstants.h"
#include "PSysModifiers.h"
#include "PSysRules.h"

#include "Game3DObject.h"
#include "Object.h"
#include "PSysGlobal.h"

uint32_t UR_Explosion::CollectionData::GetSaveType()
{
	return GAME_THING_TYPE_UR_EXPLOSION_COLLECTION_DATA;
}

char* UR_Explosion::CollectionData::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

struct ExplodeObjectInf
{
	LH3DMesh* Mesh;
	LHMatrix  Matrix;
	LHPoint   Centre;
	float     Force;
	float     Unused;
};

struct ExplodeObjectInf2 : public ExplodeObjectInf
{
};

// BW1W120 00d4e320 BW1M119 01b420b4
static GJVector<ExplodeObjectInf> Explosions;
// BW1W120 00d4e308 BW1M119 01b42094
static GJVector<ExplodeObjectInf2> SecondaryExplosions;

// BW1W120 006812b0 BW1M119 inlined
static void AddExplodeObject(LH3DObject* object, const LHMatrix& matrix, const LHPoint& centre, float force,
                             float unused, bool use_second_rule)
{
	LH3DMesh* mesh = object->GetMesh();
	if (mesh == NULL)
	{
		return;
	}
	ExplodeObjectInf2 inf;
	inf.Mesh = mesh;
	inf.Matrix = matrix;
	inf.Centre = centre;
	inf.Force = force;
	inf.Unused = unused;
	if (use_second_rule)
	{
		SecondaryExplosions.PushBack(inf);
	}
	else
	{
		Explosions.PushBack(inf);
	}
}

void PSysGlobal::ExplodeObjectMesh(Object* object, bool unused)
{
	ExplodeObjectMesh(object, object->Pos.GetLHPoint(), PSYS_GLOBAL_EXPLODE_OBJECT_MESH_FORCE,
	                  PSYS_GLOBAL_EXPLODE_OBJECT_MESH_UNUSED, false);
}

void PSysGlobal::ExplodeObjectMesh(Object* object, const LHPoint& point, float force, float unused,
                                   bool use_second_rule)
{
	if (object != NULL && object->Game3dObject != NULL)
	{
		LHMatrix matrix;
		object->GetWorldMatrix(&matrix);
		AddExplodeObject(object->Game3dObject, matrix, point, force, unused, use_second_rule);
	}
}
