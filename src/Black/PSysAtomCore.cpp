#include "GameTimeConstants.h"
#include "PSysAtomCore.h"
#include "PSysBaseModifiers.h"
#include "PSysManager.h"
#include "PSysRenderParticle.h"
#include "PSysSound.h"

uint32_t AtomCore::GetSaveType()
{
	return GAME_THING_TYPE_ATOM_CORE;
}

char* AtomCore::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

uint32_t AtomCollection::GetSaveType()
{
	return GAME_THING_TYPE_ATOM_COLLECTION;
}

char* AtomCollection::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

// BW1W120 00d4e108
static const LHPoint NoParentVelocity(0.0f, 0.0f, 0.0f);

AtomCore* AtomCore::Create()
{
	AtomCore* core = NEW(46) AtomCore();
	core->RandomSeed = PSysManager::PSysRand(ATOM_CORE_RANDOM_SEED_COUNT);
	return core;
}

AtomCore::~AtomCore()
{
	DeleteSubCollections();
	if (Particle != NULL)
	{
		delete Particle;
		Particle = NULL;
	}
	while (Sounds.First != NULL)
	{
		PSysSound* sound = Sounds.First;
		sound->Core = NULL;
		Sounds.RemoveFromList(sound);
	}
	while (ModifierData.First != NULL)
	{
		ModifierData.DeleteFromList(ModifierData.First);
	}
	if (Offset != NULL)
	{
		Offset->DecReference();
		Offset = NULL;
	}
}

void AtomCore::SetDrawOffset(DrawOffset* offset)
{
	if (Offset != NULL)
	{
		Offset->DecReference();
	}
	Offset = offset;
	offset->AddReference();
}

void AtomCore::AddSubCollection(long group)
{
	if (group != -1)
	{
		Collection->Manager->CreateCollection(group, this);
	}
}

float AtomCore::GetRadius()
{
	if (Particle == NULL)
	{
		return 1.0f;
	}
	return Particle->GetRadius(Scale * BaseScale);
}

long AtomCore::GetIndexInCollection()
{
	long index = 0;
	for (AtomCore* atom = Collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		if (atom == this)
		{
			return index;
		}
		index++;
	}
	return 0;
}

float AtomCore::GetAtomAge() const
{
	PSysManager* manager = Collection->Manager;
	if (manager == NULL)
	{
		return 0.0f;
	}
	return manager->Age - BirthTime;
}

void AtomCore::SetAtomAge(float age)
{
	PSysManager* manager = Collection->Manager;
	if (manager != NULL)
	{
		BirthTime = manager->Age - age;
	}
}

void AtomCore::LocalToGlobal(LHPoint* pos) const
{
	if (Collection != NULL)
	{
		Collection->LocalToGlobal(pos);
	}
}

void AtomCore::GlobalToLocal(LHPoint* pos) const
{
	if (Collection != NULL)
	{
		Collection->GlobalToLocal(pos);
	}
}

void AtomCore::CalculateGlobalPos(LHPoint* pos) const
{
	*pos = LocalPos;
	LocalToGlobal(pos);
}

void AtomCore::CompLocalMatrix(LHMatrix* matrix) const
{
	*matrix = RotationMatrix;
	float scale = Scale * BaseScale;
	float stretchedScale = scale * StretchHeight;
	matrix->_11 *= scale;
	matrix->_12 *= scale;
	matrix->_13 *= scale;
	matrix->_21 *= stretchedScale;
	matrix->_22 *= stretchedScale;
	matrix->_23 *= stretchedScale;
	matrix->_31 *= scale;
	matrix->_32 *= scale;
	matrix->_33 *= scale;
	matrix->_41 = LocalPos.x;
	matrix->_42 = LocalPos.y;
	matrix->_43 = LocalPos.z;
}

void AtomCore::CalculateGlobalPos(LHMatrix* matrix) const
{
	CompLocalMatrix(matrix);
	PostMultTransToTop(matrix);
}

void AtomCore::GetRandomSurfacePos(LHPoint* pos) const
{
	if (Particle != NULL)
	{
		LHMatrix matrix;
		CalculateGlobalPos(&matrix);
		Particle->GetRandomSurfacePos(matrix, pos);
	}
}

long AtomCore::GetFrame() const
{
	return (long)fmodf(FrameTime, (float)AnimInfo.FrameCount);
}

void AtomCore::SetFrame(long frame)
{
	PreviousFrameTime = frame;
	FrameTime = frame;
}

void AtomCore::SetRotationMatrix(const LHMatrix& matrix)
{
	RotationMatrix = matrix;
	RotationMatrix._41 = 0.0f;
	RotationMatrix._42 = 0.0f;
	RotationMatrix._43 = 0.0f;
}

void AtomCore::SetAngleXYZ(float angle_x, float angle_y, float angle_z)
{
	RotationMatrix.SetRotationX(angle_x);
	RotationMatrix.PostRotateY(angle_y);
	RotationMatrix.PostRotateZ(angle_z);
}

void AtomCore::SetAngleY(float angle)
{
	RotationMatrix.SetRotationY(angle);
}

void AtomCore::GetLastGlobalMovement(LHPoint* movement) const
{
	if (DrawPosState == DRAW_POS_STATE_READY)
	{
		*movement = LHPoint(LastDrawPosInfo.Transform._41 - DrawPosInfo.Transform._41,
		                    LastDrawPosInfo.Transform._42 - DrawPosInfo.Transform._42,
		                    LastDrawPosInfo.Transform._43 - DrawPosInfo.Transform._43);
	}
	else
	{
		*movement = NoParentVelocity;
	}
}

void AtomCore::StopSound(PSysSound* sound)
{
	sound->Core = NULL;
	Sounds.RemoveFromList(sound);
}

AtomCollection::AtomCollection() : Previous(NULL), Next(NULL)
{
	Init();
}

AtomCollection::~AtomCollection()
{
	RemoveAllModifiers();
	while (Atoms.First != NULL)
	{
		DeleteFromAtomList(Atoms.First);
	}
	delete ParticleChain;
	while (ModifierData.First != NULL)
	{
		ModifierData.DeleteFromList(ModifierData.First);
	}
}

const LHPoint* AtomCollection::GetCurrentParentPos()
{
	if (ParentAtom == NULL)
	{
		return Manager->GetOrigin();
	}
	return &ParentAtom->LocalPos;
}

void AtomCollection::GetCurrentParentPosInLocals(LHPoint* pos)
{
	if (ParentAtom == NULL)
	{
		*pos = *Manager->GetOrigin();
		GlobalToLocal(pos);
		return;
	}
	*pos = ParentAtom->LocalPos;
	ParentAtom->LocalToGlobal(pos);
	GlobalToLocal(pos);
}

const LHPoint* AtomCollection::GetCurrentParentVel()
{
	if (ParentAtom == NULL)
	{
		return &NoParentVelocity;
	}
	return &ParentAtom->Velocity;
}

void AtomCollection::DeleteFromAtomList(AtomCore* core)
{
	Atoms.RemoveFromList(core);
	delete core;
	Manager->NumAtoms--;
}

void AtomCollection::InitNewAtom(AtomCore* core, const GJArray<long>& groups)
{
	CommonInitNewAtom(core);
	core->AddSubCollections(groups);
}

bool AtomCollection::IsThereAModifierOfType(long flags)
{
	for (LHLinkedNode<const AtomCollectionModifier*>* node = Modifiers.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		if (node->payload->Flags & flags)
		{
			return true;
		}
	}
	for (AtomCore* atom = Atoms.First; atom != NULL; atom = atom->Next)
	{
		for (AtomCollection* sub = atom->SubCollections.First; sub != NULL; sub = sub->Next)
		{
			if (sub->IsThereAModifierOfType(flags))
			{
				return true;
			}
		}
	}
	return false;
}

void AtomCollection::InitNewAtom(AtomCore* core, long group)
{
	CommonInitNewAtom(core);
	core->AddSubCollection(group);
}

float AtomCollection::GetAge()
{
	if (Manager == NULL)
	{
		return 0.0f;
	}
	return Manager->Age - BirthTime;
}

void AtomCollection::CalculateDrawPos(const CalculateDrawPosInfo* parent_info)
{
	for (AtomCore* atom = Atoms.First; atom != NULL; atom = atom->Next)
	{
		atom->CalculateDrawPos(parent_info);
	}
}
