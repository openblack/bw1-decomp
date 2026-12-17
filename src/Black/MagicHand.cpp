#include "MagicHand.h"

#include <re_common.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>

#include "FireEffect.h"
#include "Game.h"
#include "GameOSFile.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "Object.h"

GMagicHand::GMagicHand()
{
	SetToZero();
}

uint32_t GMagicHand::GetSaveType()
{
	return GAME_THING_TYPE_GMAGIC_HAND_1;
}

char* GMagicHand::GetDebugText()
{
	return "MagicHand:";
}

GMagicHand::~GMagicHand() {}

void GMagicHand::SetToZero()
{
	ObjectCount = 0;
	Objects[0] = NULL;
}

void GMagicHand::DrawContents() const
{
	Object* object = GetObjectFromHand();
	if (object != NULL && object->IsAvailable())
	{
		GInterfaceStatus* status = GGame::g_game->MyInterface()->GetStatus();
		object->DrawInHand(status);
	}
}

bool32_t GMagicHand::AddToHand(Object* object, GInterfaceStatus* status)
{
	if (ObjectCount < ARRAY_SIZE(Objects))
	{
		Objects[ObjectCount] = object;
		++ObjectCount;
		const LHPoint& pos = status->GetHandPos();
		GLandscape::ConvertLandscapePointToMapCoord(pos, object->Pos);
		object->Flags |= GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE;
		object->SetPlayer(status->GetPlayer());
		return true;
	}
	return false;
}

Object* GMagicHand::GetObjectFromHand() const
{
	if (ObjectCount > 0)
	{
		return Objects[ObjectCount - 1];
	}
	return NULL;
}

static inline void ReleaseFromMagicHand(Object* object, GInterfaceStatus* status)
{
	object->Flags &= ~GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE;
	object->InterfaceSetOutMagicHand(status);
	if (object->GetFireEffect() != NULL)
	{
		object->GetFireEffect()->SetOutMagicHand();
	}
}

Object* GMagicHand::RemoveFromHand(GInterfaceStatus* status)
{
	if (ObjectCount > 0)
	{
		Object* object = Objects[--ObjectCount];
		ReleaseFromMagicHand(object, status);
		return object;
	}
	return NULL;
}

bool32_t GMagicHand::RemoveFromHand(Object* object, GInterfaceStatus* status)
{
	for (int i = 0; i < ObjectCount; ++i)
	{
		if (object == Objects[i])
		{
			for (; i < ObjectCount - 1; ++i)
			{
				Objects[i] = Objects[i + 1];
			}
			--ObjectCount;
			ReleaseFromMagicHand(object, status);
			return true;
		}
	}
	return false;
}

bool32_t GMagicHand::Validate(GInterfaceStatus* status)
{
	for (int i = 0; i < ObjectCount; ++i)
	{
		Object* object = Objects[i];
		if (!object->IsInteractable())
		{
			RemoveFromHand(object, status);
			Validate(status);
			return true;
		}
	}
	return false;
}

bool32_t GMagicHand::Process(GInterfaceStatus* status)
{
	bool32_t changed = false;
	for (int i = 0; i < ObjectCount; ++i)
	{
		Object* object = Objects[i];
		if (object != NULL)
		{
			LHPoint pos = status->GetHandPos();
			GLandscape::ConvertLandscapePointToMapCoord(pos, object->Pos);
			const float height = pos.y - LH3DIsland::GetAltitude(pos);
			object->Pos.SetAltitude(height + object->Pos.GetAltitude());
			if (object->ProcessInHand() != true || object->IsAvailable() != true)
			{
				changed |= Validate(status);
			}
		}
	}
	return changed;
}

void GMagicHand::CleanUpForSerialisation()
{
	const int capacity = ARRAY_SIZE(Objects);
	for (int i = ObjectCount; i < capacity; ++i)
	{
		Objects[i] = NULL;
	}
}

bool32_t GMagicHand::Save(GameOSFile& file)
{
	CleanUpForSerialisation();
	file.WriteSafe(ObjectCount);
	file.WritePtrArray((GameThing**)Objects, ARRAY_SIZE(Objects));
	return true;
}

bool32_t GMagicHand::Load(GameOSFile& file)
{
	file.ReadSafe(ObjectCount);
	file.ReadPtrArray((GameThing**)Objects);
	return true;
}
