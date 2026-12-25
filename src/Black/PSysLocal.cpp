#include "ParticleConstants.h"

#include "HalfLifeConstants.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For HALF_PI_F */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>

#include "Game.h"
#include "Game3DObject.h"
#include "Object.h"
#include "PSysAtomCore.h"
#include "PSysBaseModifiers.h"
#include "PSysManager.h"
#include "ParticleCreator.h"
#include "PSysPCreator.h"
#include "PSysRules.h"

void UR_FollowLocalHand::ModifyAtomCore(AtomCore* core) const
{
	LHPoint pos;
	core->Collection->Manager->GetCurrentGesturePosn(&pos);
	core->GlobalToLocal(&pos);
	core->Velocity = (pos - core->GetLocalPos()) * PSysManager::OneOverTimeStep;
	core->SetLocalPos(pos);
}

void RenderHandScaleFloatProvider::UpdateParams(const PSysManager* manager)
{
	Value = manager->Magnitude * ScaleBy;
}

void RenderHandScaleTimesStrengthFloatProvider::UpdateParams(const PSysManager* manager)
{
	Value = manager->Magnitude * manager->ProcessInfo.Strength * ScaleBy;
}

void UR_OrientSpriteWithVelocity::ModifyAtomCore(AtomCore* core) const
{
	AtomData* data;
	core->GetModifierData(this, data);
	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
		data->Velocity.Init(core->Velocity, SmoothFactor);
	}
	data->Velocity.Update(PSysManager::TimeStep, core->Velocity);
	LHPoint up = LHPoint(0.0f, 1.0f, 0.0f) * ProportionDefault;
	LHPoint direction = up + data->Velocity.GetValue() * -1.0f;
	LH3DTech::g_world_to_camera.TransformVector(direction);
	core->SetAngleY(atan2f(-direction.y, direction.x) + HALF_PI_F);
}

bool UR_AtomsAtEPTarget::ModifyAtomCollection(AtomCollection* collection) const
{
	PSysManager*    manager = collection->Manager;
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->Target.Pointer == NULL && manager->Targets.GetNumObjects())
	{
		Object* object = dynamic_cast<Object*>(manager->Targets.TakeTargetObject());
		if (object)
		{
			data->Target = object;
			Game3DObject* object3d = data->Target.Get()->Get3DObjectForPSys();
			if (object3d == NULL)
			{
				return false;
			}
			LH3DMesh* mesh = object3d->GetMesh();
			long      count = mesh->ExtraDataCount;
			if (count == 0)
			{
				count = ATOMS_AT_EP_TARGET_DEFAULT_ATOM_COUNT;
			}
			for (long i = 0; i < count; i++)
			{
				AtomCore* core = AtomCore::Create();
				collection->InitNewAtom(core, NextGroups);
				core->Particle = PCreator->CreateParticle(core);
			}
		}
	}
	if (data->Target.Pointer != NULL)
	{
		if (!data->Target.IsValid())
		{
			while (AtomCore* core = collection->Atoms.Head())
			{
				collection->DeleteFromAtomList(core);
			}
		}
		else
		{
			Game3DObject* object3d = data->Target.Get()->Get3DObjectForPSys();
			if (object3d == NULL)
			{
				return false;
			}
			long index = 0;
			for (AtomCore* core = collection->Atoms.First; core; core = core->Next, index++)
			{
				LHPoint pos;
				if (!object3d->GetExtraPos(index, &pos))
				{
					pos = object3d->matrix.GetPos();
				}
				collection->GlobalToLocal(&pos);
				core->LocalPos = pos;
			}
		}
	}
	return true;
}
