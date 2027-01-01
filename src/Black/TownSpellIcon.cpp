#include <re_common.h> /* For ARRAY_SIZE */
#include <stdio.h>     /* For sprintf */

#include "GameTimeConstants.h"
#include "TownSpellIcon.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char*, uint32_t) */

#include "Game.h"             /* For class GGame */
#include "Game3DObject.h"     /* For class Game3DObject */
#include "GameOSFile.h"       /* For class GameOSFile */
#include "Landscape.h"        /* For GLandscape */
#include "SpellSeedGraphic.h" /* For class SpellSeedGraphic */
#include "SpellSeedInfo.h"    /* For GSpellSeedInfo */
#include "Town.h"             /* For class Town */
#include "TownCentre.h"       /* For class TownCentre */
#include "WorshipSite.h"      /* For class WorshipSite */

// BW1W120 00da39c4 BW1M119 null
static uint32_t UnusedStatic = 0;

#ifndef VERSION_BW1W100
// BW1W120 00748f60 BW1M119 null
void fn_00748F60();
#endif

TownSpellIcon::TownSpellIcon(const MapCoords& coords, const GSpellIconInfo* icon_info, const GSpellSeedInfo* seed_info,
                             Town* town, float y_angle, float scale, float percent_built, bool32_t under_construction)
	: SpellIcon(coords, icon_info, seed_info, y_angle, scale, percent_built, under_construction)
{
	this->town = town;
	if (town != NULL)
	{
		town->AddSpellIcon(this);
	}
}

TownSpellIcon::~TownSpellIcon() {}

void TownSpellIcon::ToBeDeleted(bool32_t delete_now)
{
	if (GetTown())
	{
		GetTown()->RemoveSpellIcon(this);
		town = NULL;
	}
	SpellIcon::ToBeDeleted(delete_now);
}

#ifndef VERSION_BW1W100
TownSpellIcon* TownSpellIcon::Create(const MapCoords& coords, const GSpellIconInfo* icon_info,
                                     const GSpellSeedInfo* seed_info, Town* town, float y_angle, float scale,
                                     float percent_built, bool32_t under_construction)
{
	TownSpellIcon* icon =
		NEW(54) TownSpellIcon(coords, icon_info, seed_info, town, y_angle, scale, percent_built, under_construction);
	if (icon != NULL)
	{
		icon->CallVirtualFunctionsForCreation(coords);
	}
	return icon;
}
#endif

GPlayer* TownSpellIcon::GetPlayer()
{
	if (GetTown())
	{
		return GetTown()->GetPlayer();
	}
	return NULL;
}

#ifndef VERSION_BW1W100
char* TownSpellIcon::GetInfoText(char* buffer)
{
	sprintf(buffer, "%s", seed_info->GetText());
	return buffer;
}
#endif

uint32_t TownSpellIcon::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	return true;
}

TownCentreSpellIcon::TownCentreSpellIcon(const MapCoords& coords, const GSpellIconInfo* icon_info,
                                         const GSpellSeedInfo* seed_info, TownCentre* town_centre, float y_angle,
                                         float scale, float percent_built, bool32_t under_construction)
	: TownSpellIcon(coords, icon_info, seed_info, town_centre->GetTown(), y_angle, scale, percent_built,
                    under_construction)
{
	SetToZero();
}

TownCentreSpellIcon::~TownCentreSpellIcon() {}

void TownCentreSpellIcon::SetToZero()
{
	for (int i = 0; i < POWER_UP_TYPE_LAST; i++)
	{
		PowerUpEnabled[i] = false;
	}
}

void TownCentreSpellIcon::ToBeDeleted(bool32_t delete_now)
{
	if (Centre.Get() != NULL)
	{
		Centre.Get()->RemoveSpellFromArray(this);
		Centre = NULL;
	}
	TownSpellIcon::ToBeDeleted(delete_now);
}

TownCentreSpellIcon* TownCentreSpellIcon::Create(const MapCoords& coords, const GSpellIconInfo* icon_info,
                                                 const GSpellSeedInfo* seed_info, TownCentre* town_centre,
                                                 float y_angle, float scale, float percent_built,
                                                 bool32_t under_construction)
{
	TownCentreSpellIcon* icon = NEW(139) TownCentreSpellIcon(coords, icon_info, seed_info, town_centre, y_angle, scale,
	                                                         percent_built, under_construction);
	if (icon != NULL)
	{
		icon->CallVirtualFunctionsForCreation(coords);
	}
	return icon;
}

void TownCentreSpellIcon::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::Create3DObject();
	InitialiseIsFixedForMapList();
	Game3dObject->SetShadowOnTexture(false);
	SetPositionOnMap(Game3dObject, Pos, GetYAngle(), GetScale());
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(SpellIcon::GetMesh()), NULL, NULL);
	Game3dObject->SetDynamicLighting(true);
	Create3DSpellObject();
	UpdateGraphicWithPULevels();
}

int TownCentreSpellIcon::GetSpellIconPlacementIndex()
{
	if (Centre.Get() != NULL)
	{
		return Centre.Get()->GetSpellIconIndex(this);
	}
	return 0;
}

void TownCentreSpellIcon::SetPULevel(POWER_UP_TYPE power_up_type, bool enabled)
{
	PowerUpEnabled[power_up_type] = enabled;
	UpdateGraphicWithPULevels();
}

void TownCentreSpellIcon::UpdateGraphicWithPULevels()
{
	POWER_UP_TYPE level = POWER_UP_TYPE_NONE;
	for (int i = 0; i < POWER_UP_TYPE_LAST; i++)
	{
		if (PowerUpEnabled[i])
		{
			level = (POWER_UP_TYPE)i;
		}
	}
	if (graphic.Get())
	{
		graphic.Get()->SetPowerUpType(level);
	}
}

WorshipSite* TownSpellIcon::GetWorshipSite()
{
	if (GetTown())
	{
		return GetTown()->GetWorshipSite();
	}
	return NULL;
}

WorshipSpellIcon* TownSpellIcon::GetWorshipSpellIcon()
{
	WorshipSpellIcon* icon = NULL;
	WorshipSite*      site = GetWorshipSite();
	if (site != NULL)
	{
		icon = site->GetSpellIconFromSpellSeedInfo(seed_info.Get());
	}
	return icon;
}

#ifndef VERSION_BW1W100
void fn_00748F60() {}
#endif

bool32_t TownSpellIcon::Save(GameOSFile& file)
{
	if (SpellIcon::Save(file))
	{
		file.WritePtr(town.Get());
		return true;
	}
	return false;
}

bool32_t TownSpellIcon::Load(GameOSFile& file)
{
	if (SpellIcon::Load(file))
	{
		file.ReadPtr((GameThing**)&town);
		return true;
	}
	return false;
}

bool32_t TownCentreSpellIcon::Save(GameOSFile& file)
{
	if (TownSpellIcon::Save(file))
	{
		file.WritePtr(Centre.Get());
		file.WriteArray(PowerUpEnabled, POWER_UP_TYPE_LAST);
		return true;
	}
	return false;
}

bool32_t TownCentreSpellIcon::Load(GameOSFile& file)
{
	if (TownSpellIcon::Load(file))
	{
		file.ReadPtr((GameThing**)&Centre);
		file.ReadArray(PowerUpEnabled);
		return true;
	}
	return false;
}
