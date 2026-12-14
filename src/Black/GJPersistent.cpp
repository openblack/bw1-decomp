#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>

#include "ZeroPointConstants.h"

#include <string>

#include "Persistent.h"

#include <sstream> /* For std::stringstream */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "JPSysInterface.h" /* For GJPSysInterface::GetOrCreatePSysFileData */
#include "PSysFileData.h"   /* For class PSysFileData */

Persistent::Persistent(PersistentOwner* owner)
{
	Name = NEW(33) std::string;
	{
		std::stringstream stream;
		stream << this;
		*Name = stream.str();
	}
	Owner = owner;
	if (owner)
	{
		owner->Objects.AddToEnd(this);
	}
}

void Persistent::VirtualFunc() {}

void Persistent::OnLoaded() {}

Persistent::~Persistent()
{
	delete Name;
}

bool32_t PersistentOwner::IsNameUsed(const char* name)
{
	bool32_t used = false;
	for (LHLinkedNode<Persistent*>* node = Objects.head.Get(); node != NULL && !used; node = node->next.Get())
	{
		if (*node->payload->Name == name)
		{
			used = true;
		}
	}
	return used;
}

const char* Persistent::GetName()
{
	return Name->c_str();
}

void Persistent::SetName(const char* name)
{
	*Name = name;
}

void Persistent::GetSaveID(Persistent* value, long* file_id, long* index)
{
	if (value == NULL)
	{
		*file_id = PARTICLE_TYPE_NONE;
		*index = 0;
	}
	else
	{
		PSysFileData* file = dynamic_cast<PSysFileData*>(value);
		if (file != NULL)
		{
			*index = PERSISTENT_SAVE_NO_INDEX;
		}
		else
		{
			file = dynamic_cast<PSysFileData*>(value->Owner);
			long                       position = 0;
			LHLinkedNode<Persistent*>* node = file->Objects.head.Get();
			while (node != NULL)
			{
				if (node->payload == value)
				{
					goto found;
				}
				node = node->next.Get();
				position++;
			}
			position = PERSISTENT_SAVE_NO_INDEX;
		found:
			*index = position;
		}
		*file_id = file->ParticleType;
	}
}

Persistent* Persistent::GetFromSaveID(long file_id, long index)
{
	Persistent* result = NULL;
	if (file_id != PARTICLE_TYPE_NONE)
	{
		PSysFileData* file = GJPSysInterface::GetOrCreatePSysFileData((PARTICLE_TYPE)file_id);
		if (index == PERSISTENT_SAVE_NO_INDEX)
		{
			result = file;
		}
		else
		{
			result = file->Objects.GetAtPosition(index);
		}
	}
	return result;
}
