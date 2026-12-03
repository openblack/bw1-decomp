#include "GameTimeConstants.h"
#include "CitadelPart.h"

#include "Citadel.h"
#include "CitadelHeart.h"
#include "Game3DObject.h"
#include "MapCoords.h"
#include "CitadelPartInfo.h"
#include "PlannedCitadelPart.h"
#include "PlannedMultiMapFixed.h"
#include "GameOSFile.h"

CitadelPart::CitadelPart(const MapCoords& coords, const GCitadelPartInfo* info, Citadel* parent_citadel, float y_angle,
                         float scale, float food, int wood)
	: MultiMapFixed(coords, info, y_angle, scale, food, wood)
{
	citadel.Set(parent_citadel);
	SetLife(((const GCitadelPartInfo*)this->info)->life);
	Influence = ((const GCitadelPartInfo*)this->info)->influence;
	if (citadel.Get() != NULL)
	{
		citadel.Get()->PartList.AddToFirst(this);
	}
}

CitadelPart::~CitadelPart() {}

void CitadelPart::ToBeDeleted(bool32_t delete_now)
{
	if (GetCitadel() != NULL)
	{
		GetCitadel()->PartList.Remove(this);
	}
	MultiMapFixed::ToBeDeleted(delete_now);
}

uint32_t CitadelPart::DestroyedByEffect(GPlayer* player, float damage)
{
	return false;
}

bool32_t CitadelPart::CanBeDestroyedBySpell(Spell* spell)
{
	return false;
}

bool32_t GCitadelPartInfo::IsOkToCreateAtPos(const MapCoords& coords, float y_angle, float scale,
                                             Citadel* citadel) const
{
	return coords.IsSuitableForFixed(GetMesh(), y_angle, scale) != false;
}

PlannedCitadelPart::PlannedCitadelPart(const MapCoords& coords, const GCitadelPartInfo* info, Citadel* parent_citadel,
                                       float y_angle, float scale)
	: PlannedMultiMapFixed(coords, info, y_angle, scale)
{
	citadel.Set(parent_citadel);
	if (citadel.Get() != NULL)
	{
		citadel.Get()->PlannedPartList.AddToFirst(this);
	}
}

void PlannedCitadelPart::ToBeDeleted(bool32_t delete_now)
{
	if (citadel.Get() != NULL)
	{
		citadel->PlannedPartList.Remove(this);
	}
	PlannedMultiMapFixed::ToBeDeleted(delete_now);
}

bool32_t PlannedCitadelPart::Save(GameOSFile& file)
{
	if (PlannedMultiMapFixed::Save(file))
	{
		file.WritePtr(citadel.Get());
		return true;
	}
	return false;
}

bool32_t PlannedCitadelPart::Load(GameOSFile& file)
{
	if (PlannedMultiMapFixed::Load(file))
	{
		file.ReadPtr((GameThing**)&citadel);
		return true;
	}
	return false;
}

GPlayer* CitadelPart::GetPlayer()
{
	return citadel.Get()->owner.Get();
}

void CitadelPart::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MultiMapFixed::CallVirtualFunctionsForCreation(coords);
	Game3dObject->UpdateMelting();
}

void* CitadelPart::GetActualObjectToEffect(GPlayer* player, bool show_effect)
{
	Citadel* parent = GetCitadel();
	if (parent != NULL)
	{
		CitadelHeart* heart = parent->heart.Get();
		if (heart != NULL)
		{
			Object* target = (Object*)heart->GetActualObjectToEffect(player, show_effect);
			if (target == (Object*)heart)
			{
				if (GetLife() > 0.0f)
				{
					return this;
				}
			}
			return target;
		}
	}
	return Object::GetActualObjectToEffect(player, show_effect);
}

void CitadelPart::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	Citadel* parent = GetCitadel();
	if (parent != NULL)
	{
		CitadelHeart* heart = parent->heart.Get();
		if (heart != NULL)
		{
			heart->ReactToPhysicsImpact(physics_object, true);
			return;
		}
	}
	Object::ReactToPhysicsImpact(physics_object, transferred_damage);
}

bool32_t CitadelPart::Save(GameOSFile& file)
{
	if (MultiMapFixed::Save(file))
	{
		file.WriteIt(Influence);
		file.WritePtr(citadel.Get());
		file.WritePtr(field_0x88.Get());
		return true;
	}
	return false;
}

bool32_t CitadelPart::Load(GameOSFile& file)
{
	if (MultiMapFixed::Load(file))
	{
		file.ReadIt(Influence);
		file.ReadPtr((GameThing**)&citadel);
		file.ReadPtr((GameThing**)&field_0x88);
		return true;
	}
	return false;
}
