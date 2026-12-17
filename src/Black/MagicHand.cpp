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
	HasObjectInHand = 0;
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
	if (HasObjectInHand < ARRAY_SIZE(Objects))
	{
		Objects[HasObjectInHand] = object;
		++HasObjectInHand;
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
	if (HasObjectInHand > 0)
	{
		return Objects[HasObjectInHand - 1];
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
	if (HasObjectInHand > 0)
	{
		Object* object = Objects[--HasObjectInHand];
		ReleaseFromMagicHand(object, status);
		return object;
	}
	return NULL;
}

bool32_t GMagicHand::RemoveFromHand(Object* object, GInterfaceStatus* status)
{
	for (int i = 0; i < HasObjectInHand; ++i)
	{
		if (object == Objects[i])
		{
			for (; i < HasObjectInHand - 1; ++i)
			{
				Objects[i] = Objects[i + 1];
			}
			--HasObjectInHand;
			ReleaseFromMagicHand(object, status);
			return true;
		}
	}
	return false;
}

bool32_t GMagicHand::Validate(GInterfaceStatus* status)
{
	for (int i = 0; i < HasObjectInHand; ++i)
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
	for (int i = 0; i < HasObjectInHand; ++i)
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
	for (int i = HasObjectInHand; i < capacity; ++i)
	{
		Objects[i] = NULL;
	}
}

bool32_t GMagicHand::Save(GameOSFile& file)
{
	CleanUpForSerialisation();
	file.WriteSafe(HasObjectInHand);
	file.WritePtrArray((GameThing**)Objects, ARRAY_SIZE(Objects));
	return true;
}

bool32_t GMagicHand::Load(GameOSFile& file)
{
	file.ReadSafe(HasObjectInHand);
	file.ReadPtrArray((GameThing**)Objects);
	return true;
}
