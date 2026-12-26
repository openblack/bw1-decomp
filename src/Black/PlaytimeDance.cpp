#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h> /* For EighthScale */
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>  /* For PI_OVER_2 */
#include "GameTimeConstants.h"
#include "PlaytimeDance.h"
#include "DanceInfo.h"
#include "Game.h"
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include "PlaytimeInfo.h"
#include "Playtime.h"
#include "Dance.h"
#include "MultiMapFixed.h"
#include "Villager.h"
#include "Abode.h"
#include "AbodeInfo.h"
#include "ObjectInfo.h"

GPlaytimeInfo GPlaytimeInfo::Infos[PLAYTIME_INFO_LAST];

Playtime::Playtime(Town* town)
{
	for (uint32_t i = 0; i < PLAYTIME_INFO_LAST; i++)
	{
		Elements[i].Init(town->Pos, &GPlaytimeInfo::Infos[i], town);
	}
}

Town* PlaytimeElement::GetTown()
{
	return town.Get();
}

void Playtime::Process()
{
	for (int i = 0; i < PLAYTIME_INFO_LAST; i++)
	{
		Elements[i].Process();
		if (Elements[i].IsFunctional() == true)
		{
			bool32_t found = false;
			for (LHOrderedLinkedListIterator<PlaytimeElement> it(FunctionalElements); it.MoreToDo(); it++)
			{
				if (&Elements[i] == it.Get())
				{
					found = true;
				}
			}
			if (!found)
			{
				FunctionalElements.Insert(&Elements[i]);
			}
		}
	}
}

void Playtime::OnConvertUnstartedAbodesToPlanned()
{
	for (int i = 0; i < PLAYTIME_INFO_LAST; i++)
	{
		Elements[i].OnConvertUnstartedAbodesToPlanned();
	}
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

bool32_t Playtime::AddPlaytimeVillager(Villager* villager)
{
	for (LHOrderedLinkedListIterator<PlaytimeElement> it(FunctionalElements); it.MoreToDo(); it++)
	{
		if (it.Get()->AddPlaytimeVillager(villager) == true)
		{
			return true;
		}
	}
	return false;
}

void PlaytimeElement::Init(const MapCoords& pos, const GPlaytimeInfo* playtime_info, Town* owner)
{
	town = owner;
	info = playtime_info;
	CurrentDance = NULL;
	Structure = NULL;
	CreateDance(pos);
}

void PlaytimeElement::ToBeDeleted(bool32_t delete_now)
{
	if (CurrentDance.Get() != NULL)
	{
		CurrentDance->ToBeDeleted(false);
	}
	PlaytimeElement::ToBeDeleted(delete_now);
}

bool32_t PlaytimeElement::Process()
{
	if (GetStructure() != NULL)
	{
		if (GetStructure()->IsPlaytimeStructure())
		{
			Structure->Process();
		}
		if (GetStructure()->IsPlaytimeStarted())
		{
			if (!Started)
			{
				StartTurn = GGame::g_game->GetGameTurn();
				NumTimesStarted++;
				Started = true;
			}
		}
		else if (Started)
		{
			EndTurn = GGame::g_game->GetGameTurn();
			Started = false;
		}
	}
	if (CurrentDance.Get() != NULL)
	{
		if (CurrentDance->HasDanceProperlyStarted())
		{
			if (!Started)
			{
				StartTurn = GGame::g_game->GetGameTurn();
				NumTimesStarted++;
				Started = true;
			}
		}
		else if (Started)
		{
			Started = false;
			EndTurn = GGame::g_game->GetGameTurn();
		}
	}
	return true;
}

void PlaytimeElement::SetState(uint32_t state)
{
	StateStartTurn = GGame::g_game->GetGameTurn();
	State = state;
}

void PlaytimeElement::SetStructure(MultiMapFixed* structure)
{
	if (CurrentDance.Get() != NULL && structure != NULL)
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
	return info->DanceType == DANCE_INFO_NONE || CurrentDance.Get() != NULL;
}

bool32_t PlaytimeElement::IsInProgress()
{
	return IsFunctional() && StartTurn != 0 && EndTurn == 0;
}

Dance* PlaytimeElement::CreateDance(const MapCoords& pos)
{
	CurrentDance = NULL;
	if (info->DanceType != DANCE_INFO_NONE)
	{
		CurrentDance = NEW(216) Dance(pos, &GDanceInfo::Infos[info->DanceType], GetTown(),
		                              GDanceInfo::Infos[info->DanceType].Duration, false, NULL);
	}
	return CurrentDance.Get();
}

bool32_t PlaytimeElement::AddPlaytimeVillager(Villager* villager)
{
	MultiMapFixed* structure = GetStructure();
	if (structure != NULL && structure->IsPlaytimeStructure() && structure->AddPlaytimeVillager(villager) == true)
	{
		return true;
	}
	if (CurrentDance.Get() == NULL || CurrentDance->FindDanceGroup(villager) != true)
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
	if (Structure.Get() != NULL && Structure->IsAvailable())
	{
		return Structure.Get();
	}
	return NULL;
}

float PlaytimeElement::GetPriority()
{
	if (IsFunctional())
	{
		return info->Priority / (NumTimesStarted + 1) / 10.0f;
	}
	return 0.0f;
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

bool32_t PlaytimeElement::OnConvertUnstartedAbodesToPlanned()
{
	return false;
}

GBaseInfo* GPlaytimeInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = PLAYTIME_INFO_LAST;
	return Infos;
}
