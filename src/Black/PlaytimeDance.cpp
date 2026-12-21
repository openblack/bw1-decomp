#include "GameTimeConstants.h"
#include "PlaytimeDance.h"
#include "CellSize.h"
#include "PlaytimeInfo.h"
#include "Playtime.h"
#include "Dance.h"
#include "MultiMapFixed.h"
#include "Villager.h"
#include "Abode.h"
#include "AbodeInfo.h"
#include "ObjectInfo.h"

GPlaytimeInfo GPlaytimeInfo::Infos[PLAYTIME_INFO_LAST];

Town* PlaytimeElement::GetTown()
{
	return town;
}

void Playtime::AddStructure(MultiMapFixed* structure)
{
	for (int i = 0; i < PLAYTIME_INFO_LAST; i++)
	{
		Elements[i].AddStructure(structure);
	}
}

void Playtime::RemoveStructure(MultiMapFixed* structure)
{
	for (int i = 0; i < PLAYTIME_INFO_LAST; i++)
	{
		Elements[i].RemoveStructure(structure);
	}
}

void PlaytimeElement::ToBeDeleted(bool32_t delete_now)
{
	if (CurrentDance != NULL)
	{
		CurrentDance->ToBeDeleted(false);
	}
	PlaytimeElement::ToBeDeleted(delete_now);
}

void PlaytimeElement::SetStructure(MultiMapFixed* structure)
{
	if (CurrentDance != NULL && structure != NULL)
	{
		CurrentDance->SetPos(structure->Pos);
	}
	Structure = structure;
}

bool32_t PlaytimeElement::IsFunctional()
{
	if (info->ObjectType != OBJECT_TYPE_INVALID)
	{
		if (GetStructure() == NULL)
		{
			return false;
		}
		if (!GetStructure()->IsFunctional())
		{
			return false;
		}
	}
	if (info->DanceType == PLAYTIME_INFO_NONE || CurrentDance != NULL)
	{
		return true;
	}
	return false;
}

bool32_t PlaytimeElement::AddPlaytimeVillager(Villager* villager)
{
	MultiMapFixed* structure = GetStructure();
	if (structure != NULL && structure->IsPlaytimeStructure() && structure->AddPlaytimeVillager(villager) == true)
	{
		return true;
	}
	if (CurrentDance == NULL || CurrentDance->FindDanceGroup(villager) != true)
	{
		return false;
	}
	MapCoords pos;
	villager->CalculateDancePosition(CurrentDance->Pos, &pos);
	villager->SetupMoveToPos(pos, VILLAGER_STATE_DANCE_BUT_NOT_WORSHIP);
	return true;
}

MultiMapFixed* PlaytimeElement::GetStructure()
{
	if (Structure != NULL && Structure->IsAvailable())
	{
		return Structure;
	}
	return NULL;
}

void PlaytimeElement::AddStructure(MultiMapFixed* structure)
{
	if (GetStructure() != NULL)
	{
		return;
	}
	if (info->ObjectType != structure->info->type)
	{
		return;
	}
	Abode* abode = dynamic_cast<Abode*>(structure);
	if (abode != NULL && abode->GetInfo()->AbodeNumber != info->AbodeNumber)
	{
		return;
	}
	SetStructure(structure);
}

void PlaytimeElement::RemoveStructure(MultiMapFixed* structure)
{
	if (GetStructure() == NULL || structure == GetStructure())
	{
		SetStructure(NULL);
	}
}

GBaseInfo* GPlaytimeInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = PLAYTIME_INFO_LAST;
	return Infos;
}
