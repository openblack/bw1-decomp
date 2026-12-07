#include "ParticleConstants.h"

#include "HalfLifeConstants.h"

#include "PSysEvents.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>

#include "Climate.h"
#include "LandscapeCollide.h"
#include "Map.h"
#include "MapCoords.h"
#include "Object.h"
#include "PSysAtomCore.h"
#include "PSysManager.h"
#include "SpellEventInfo.h"

void LandscapeCollide::ModifyAtomCore(AtomCore* core) const
{
	LHPoint position = core->GetLocalPos();
	core->LocalToGlobal(&position);

	const float altitude = LH3DIsland::GetAltitude(position);
	if (position.y < altitude)
	{
		if (SendEvent)
		{
			LHPoint movement;
			core->GetLastGlobalMovement(&movement);
			SpellEventInfo event(SPELL_EVENT_TYPE_LANDSCAPE_COLLIDE, position, movement);
			core->Collection->Manager->SpellEvent(event);
		}

		core->Collection->DeleteFromAtomList(core);
	}
}

bool EventConditionTrueOnCloseDown::ConditionTrueForCollection(AtomCollection* collection)
{
	const unsigned long state = PSYS_MANAGER_STATE_CLOSE_DOWN;
	const PSysManager&  manager = *collection->Manager;
	return manager.IsInState(state);
}

bool EventConditionTrueWhenEnabled::ConditionTrueForCollection(AtomCollection* collection)
{
	const unsigned long state = PSYS_MANAGER_STATE_ENABLED;
	const PSysManager&  manager = *collection->Manager;
	return manager.IsInState(state);
}

bool EC_CollectionShouldBeEmitting::ConditionTrueForCollection(AtomCollection* collection)
{
	return collection->ShouldBeEmitting;
}

bool EventConditionCollectionDelay::ConditionTrueForCollection(AtomCollection* collection)
{
	return collection->GetAge() > DelayTime;
}

bool EventConditionCollectionLimitedTime::ConditionTrueForCollection(AtomCollection* collection)
{
	return collection->GetAge() >= StartTime && collection->GetAge() < StopTime;
}

bool EventConditionAtomDelay::ConditionTrueForAtom(AtomCore* core)
{
	return core->GetAtomAge() > DelayTime;
}

bool EventConditionAtomNearVillagers::ConditionTrueForAtom(AtomCore* core)
{
	const LHPoint& position = core->GetLocalPos();
	const float    metresPerUnit = MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL;
	MapCoords      coords;
	coords.SetWholeX(static_cast<long>(position.x / metresPerUnit));
	coords.SetWholeZ(static_cast<long>(position.z / metresPerUnit));
	coords.SetAltitude(0.0f);

	if (coords.InBounds())
	{
		for (Object* object = coords.ToMap()->FindTypeOnMap(OBJECT_TYPE_ANY, NULL); object != NULL;
		     object = coords.ToMap()->FindTypeOnMap(OBJECT_TYPE_ANY, object))
		{
			if (object->IsVillager(NULL))
			{
				return true;
			}
		}
	}

	return false;
}

bool EventConditionAtomLimitedTime::ConditionTrueForAtom(AtomCore* core)
{
	const float age = core->GetAtomAge();
	return age >= StartTime && age < StopTime;
}

bool EventConditionRandom::ConditionTrueForCollection(AtomCollection*)
{
	const float random = PSysManager::PSysFloatRand(1.0f);
	return random < PSysManager::TimeStep * Freq;
}

bool EventConditionFrameTime::ConditionTrueForAtom(AtomCore* core)
{
	const long frame = core->GetFrame();
	if (StopFrame == PSYS_NO_FRAME_LIMIT)
	{
		return frame >= StartFrame;
	}
	if (StartFrame == PSYS_NO_FRAME_LIMIT)
	{
		return frame <= StopFrame;
	}
	return frame >= StartFrame && frame <= StopFrame;
}

bool EventConditionParentFrameTime::ConditionTrueForCollection(AtomCollection* collection)
{
	const AtomCore* parent = collection->GetParentAtom();
	if (parent == NULL)
	{
		return false;
	}

	const long frame = parent->GetFrame();
	if (StopFrame == PSYS_NO_FRAME_LIMIT)
	{
		return frame >= StartFrame;
	}
	if (StartFrame == PSYS_NO_FRAME_LIMIT)
	{
		return frame <= StopFrame;
	}
	return frame >= StartFrame && frame <= StopFrame;
}

bool EventConditionAtomBelowSpeed::ConditionTrueForAtom(AtomCore* core)
{
	const float x = core->Velocity.x;
	const float y = core->Velocity.y;
	const float z = core->Velocity.z;
	const float speed = sqrt(z * z + y * y + x * x);
	return speed < CutOffSpeed;
}

bool EC_DeflectionInAtomsHierarchy::ConditionTrueForAtom(AtomCore* core)
{
	for (AtomCore* atom = core; atom != NULL; atom = atom->GetParentAtom())
	{
		if (atom->HasBeenDeflected)
		{
			return true;
		}
	}
	return false;
}

bool EC_DeflectionInCollectionsHierarchy::ConditionTrueForCollection(AtomCollection* collection)
{
	for (AtomCore* atom = collection->GetParentAtom(); atom != NULL; atom = atom->GetParentAtom())
	{
		if (atom->HasBeenDeflected)
		{
			return true;
		}
	}
	return false;
}

bool EventConditionAtomInUse::ConditionTrueForAtom(AtomCore* core)
{
	return core->InUse;
}

bool EventConditionAtomHasBeenDeflected::ConditionTrueForAtom(AtomCore* core)
{
	return core->HasBeenDeflected;
}

bool EventConditionNever::ConditionTrueForCollection(AtomCollection*)
{
	return false;
}

bool EventConditionAtomBelowHeight::ConditionTrueForAtom(AtomCore* core)
{
	LHPoint position;
	core->LocalToGlobal(core->GetLocalPos(), &position);
	const float altitude = LH3DIsland::GetAltitude(position);
	return position.y - altitude - CutOffHeight < 0.0f;
}

bool EC_AtomAlphaAbove::ConditionTrueForAtom(AtomCore* core)
{
	return core->GetAlpha() > AlphaValue;
}

bool EventConditionAtomCloseWater::ConditionTrueForAtom(AtomCore* core)
{
	if (!core->HasBeenDeflected)
	{
		LHPoint position;
		core->LocalToGlobal(core->GetLocalPos(), &position);
		const float altitude = LH3DIsland::GetAltitude(position);
		if (position.y - altitude - CutOffHeight < 0.0f)
		{
			const long x = static_cast<long>(position.x / MAP_COORDS_METRES_PER_CELL);
			const long z = static_cast<long>(position.z / MAP_COORDS_METRES_PER_CELL);
			LandCell*  cell = LH3DIsland::GetCell(x, z);
			if (cell == NULL || cell->IsWater())
			{
				return true;
			}
		}
	}

	return false;
}

bool EventConditionFireBallSteam::ConditionTrueForAtom(AtomCore* core)
{
	if (!core->HasBeenDeflected)
	{
		LHPoint position = core->GetLocalPos();
		core->LocalToGlobal(&position);
		if (GClimate::GetMaxRainingOrSnowing(position) > 0.0f)
		{
			return true;
		}
	}

	return false;
}
