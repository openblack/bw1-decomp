#include <re_common.h>

#include "GameTimeConstants.h"
#include "Workshop.h"

LH3DObject::ObjectType Workshop::Get3DType()
{
	return LH3DObject::MORPHABLE;
}

bool32_t Workshop::IsWorkshop()
{
	return true;
}

bool32_t Workshop::IsWorkshop(Creature* creature)
{
	return true;
}

bool32_t Workshop::CanActAsAContainer(Creature* param_1)
{
	return false;
}

bool32_t Workshop::IsStoragePit(Creature* param_1)
{
	return false;
}

uint32_t Workshop::GetSaveType()
{
	return GAME_THING_TYPE_WORKSHOP;
}

char* Workshop::GetDebugText()
{
	return "WorkShop:";
}

uint32_t Workshop::GetScaffoldCount()
{
	return ScaffoldCount;
}

unsigned long Workshop::GetNextScaffoldIndex()
{
	for (unsigned long i = 0; i < ARRAY_SIZE(ScaffoldSlots); i++)
	{
		if (ScaffoldSlots[i] == WORKSHOP_SCAFFOLD_SLOT_EMPTY)
		{
			return i;
		}
	}
	return 0;
}

int Workshop::GetSpaceInStore()
{
	return ARRAY_SIZE(ScaffoldSlots) - (ProductionTimeLeft != 0) - GetScaffoldCount();
}

bool32_t Workshop::DeleteObjectAndTakeResource(Object* object, GInterfaceStatus* status)
{
	DoDeleteObjectAndTakeResource(object, status);
	return true;
}

void Workshop::ResolveLoad()
{
	Object::ResolveLoad();
}
