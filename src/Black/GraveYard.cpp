#include "GameTimeConstants.h"
#include "GraveYard.h"
#include "AbodeInfo.h"
#include "Game3DObject.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Town.h"

// File-level constant: the original keeps it in this unit's .rdata.
const float GravesToStatus = 0.18f;

Graveyard::Graveyard(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                     float food, int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	NumGraves = 0;
}

void Graveyard::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	Abode::ToBeDeleted(delete_now);
}

bool Graveyard::InteractsWithPhysicsObjects()
{
	return false;
}

void Graveyard::DeleteDependancys()
{
	if (GetTown() != NULL)
	{
		Abode* replacement = NULL;
		Town*  town = GetTown();
		if (town->graveyard.Get() == this)
		{
			for (replacement = GetTown()->AbodeList.Get(); replacement != NULL; replacement = replacement->next)
			{
				if ((replacement->GetInfo()->AbodeType & ABODE_TYPE_GRAVEYARD) && replacement->IsFunctional() &&
				    this != replacement)
				{
					break;
				}
			}
		}
		GetTown()->SetGraveyard(NULL);
		GetTown()->SetGraveyard((Graveyard*)replacement);
	}
	Abode::DeleteDependancys();
}

Graveyard* Graveyard::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                             float food, int wood)
{
	Graveyard* graveyard = NEW(58) Graveyard(coords, info, town, y_angle, scale, food, wood);
	if (graveyard != NULL)
	{
		graveyard->CallVirtualFunctionsForCreation(coords);
	}
	return graveyard;
}

void Graveyard::CallVirtualFunctionsForCreation(const MapCoords& param_1)
{
	Abode::CallVirtualFunctionsForCreation(Pos);
	Game3dObject->UpdateMelting();
}

void Graveyard::MakeFunctional()
{
	Abode::MakeFunctional();
	if (GetTown() != NULL && !GetTown()->graveyard.Get())
	{
		GetTown()->SetGraveyard(this);
	}
	ProcessNewDeath();
}

void Graveyard::ProcessNewDeath()
{
	if (GetTown() != NULL && IsFunctional() && NumGraves < GRAVEYARD_MAX_NUM_GRAVES)
	{
		NumGraves++;
		int status = (int)(NumGraves * GravesToStatus);
		if (status == 0 && NumGraves != 0)
		{
			status++;
		}
		Game3dObject->SetStatus(status);
	}
}

bool32_t Graveyard::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadIt(NumGraves);
		return true;
	}
	return false;
}

bool32_t Graveyard::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WriteIt(NumGraves);
		return true;
	}
	return false;
}
