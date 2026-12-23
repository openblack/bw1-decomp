#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

static LHPoint OriginVector(0.0f, 0.0f, 0.0f);

static double UnusedValue;

enum PERSISTENT_PADDING
{
	PERSISTENT_PADDING_0,
	PERSISTENT_PADDING_1,
	PERSISTENT_PADDING_2,
	PERSISTENT_PADDING_3,
	PERSISTENT_PADDING_4,
	PERSISTENT_PADDING_5,
	PERSISTENT_PADDING_6,
	PERSISTENT_PADDING_7,
#if defined(VERSION_BW1W100)
	PERSISTENT_PADDING_8,
	PERSISTENT_PADDING_9,
	PERSISTENT_PADDING_10,
	PERSISTENT_PADDING_11,
	PERSISTENT_PADDING_12,
	PERSISTENT_PADDING_13,
	PERSISTENT_PADDING_14,
	PERSISTENT_PADDING_15,
	PERSISTENT_PADDING_16,
	PERSISTENT_PADDING_17,
	PERSISTENT_PADDING_18,
	PERSISTENT_PADDING_19,
	PERSISTENT_PADDING_20,
	PERSISTENT_PADDING_21,
	PERSISTENT_PADDING_22,
	PERSISTENT_PADDING_23,
	PERSISTENT_PADDING_24,
	PERSISTENT_PADDING_25,
	PERSISTENT_PADDING_26,
	PERSISTENT_PADDING_27,
	PERSISTENT_PADDING_28,
	PERSISTENT_PADDING_29,
	PERSISTENT_PADDING_30,
	PERSISTENT_PADDING_31,
	PERSISTENT_PADDING_32,
	PERSISTENT_PADDING_33,
	PERSISTENT_PADDING_34,
#elif defined(VERSION_BW1W130)
	PERSISTENT_PADDING_8,
	PERSISTENT_PADDING_9,
	PERSISTENT_PADDING_10,
	PERSISTENT_PADDING_11,
	PERSISTENT_PADDING_12,
	PERSISTENT_PADDING_13,
	PERSISTENT_PADDING_14,
	PERSISTENT_PADDING_15,
	PERSISTENT_PADDING_16,
	PERSISTENT_PADDING_17,
	PERSISTENT_PADDING_18,
	PERSISTENT_PADDING_19,
	PERSISTENT_PADDING_20,
	PERSISTENT_PADDING_21,
	PERSISTENT_PADDING_22,
	PERSISTENT_PADDING_23,
	PERSISTENT_PADDING_24,
	PERSISTENT_PADDING_25,
	PERSISTENT_PADDING_26,
	PERSISTENT_PADDING_27,
	PERSISTENT_PADDING_28,
	PERSISTENT_PADDING_29,
	PERSISTENT_PADDING_30,
	PERSISTENT_PADDING_31,
	PERSISTENT_PADDING_32,
	PERSISTENT_PADDING_33,
	PERSISTENT_PADDING_34,
	PERSISTENT_PADDING_35,
	PERSISTENT_PADDING_36,
	PERSISTENT_PADDING_37,
	PERSISTENT_PADDING_38,
#endif
};

#include "Persistent.h"

#include <string>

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
	SetOwner(owner);
}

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
