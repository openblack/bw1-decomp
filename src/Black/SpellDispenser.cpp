#include "GameTimeConstants.h"
#include "SpellDispenser.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For LH3DTech::g_game_time_inc */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */
#include <stdio.h>                                   /* For sprintf */
#include <string.h>                                  /* For strlen */
#include "AbodeInfo.h"
#include "Game.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Interface.h"
#include "MagicInfo.h"
#include "OneOffSpellSeed.h"
#include "ParticleContainer.h"
#include "Player.h"
#ifdef VERSION_BW1WCI
#include "PlannedSpellDispenser.h"
#endif
#include "PSysInterface.h"
#include "PSysProcessInfo.h"
#include "Script.h"
#include "Setup.h"
#include "SpellSeedInfo.h"
#include "Town.h"

static int Unused = 0;

const float InvisibleCollisionRadiusScale = 1.5f;

SpellDispenser::SpellDispenser()
{
	SetToZero();
}

SpellDispenser::SpellDispenser(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                               float food, int wood)
	: Abode(coords, info, GetTownFromTown(town), y_angle, scale, food, wood)
{
	SetToZero();
	unsigned long produceEvery = (unsigned long)GetInfo()->TimeEachMobileObjectTakesToProduce;
	SetMagicTypeProduced(MAGIC_TYPE_NONE);
	SetProduceEvery(produceEvery);
}

void SpellDispenser::SetToZero()
{
	SpellSeed = NULL;
	ProduceCount = 0;
	DispensedMagicType = MAGIC_TYPE_NONE;
	Vortex = NULL;
}

void SpellDispenser::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Abode::CallVirtualFunctionsForCreation(coords);
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		LHPoint pos = coords.GetLHPoint();
		pos.y = LH3DIsland::GetAltitude(LH3DMapCoords(pos.x, pos.z));
		Vortex = PSysInterface::Create(NULL, PARTICLE_TYPE_SPELLDISPENSER_VORTEX, pos, LHPoint(0.0f, 0.0f, 0.0f), 1.0f,
		                               PSysInterface::NET_GAME_TYPE_LOCAL);
		if (Vortex != NULL)
		{
			Vortex->SetPlayer(GetPlayer());
		}
	}
}

void SpellDispenser::ToBeDeleted(bool32_t delete_now)
{
	if (Vortex != NULL)
	{
		delete Vortex;
		Vortex = NULL;
	}
	Abode::ToBeDeleted(delete_now);
}

SpellDispenser* SpellDispenser::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
                                       float scale, float food, int wood)
{
	SpellDispenser* dispenser = NEW(71) SpellDispenser(coords, info, town, y_angle, scale, food, wood);
	if (dispenser != NULL)
	{
		dispenser->CallVirtualFunctionsForCreation(coords);
		dispenser->MakeFunctional();
	}
	return dispenser;
}

void SpellDispenser::Draw()
{
	if (!IsDrawBuilding() || GetPercentForDrawBuilding() > 0.0f)
	{
		if (Vortex != NULL)
		{
			PSysProcessInfo info;
			info.Strength = 1.0f;
			Vortex->Process(info, LH3DTech::g_game_time_inc);
			Vortex->Draw(1.0f, true);
		}
		LHPoint pos = Pos.GetLHPoint();
		pos.y += GetHeight() * 0.8f;
		GInterface::SendInvisibleDrawCollision(this, &pos, Get2DRadius() * InvisibleCollisionRadiusScale);
	}
	MultiMapFixed::Draw();
}

uint32_t SpellDispenser::Process()
{
	Abode::Process();
	if (SpellSeed != NULL)
	{
		if (!SpellSeed->IsAvailable() || !IsTouching(SpellSeed, 0.001f))
		{
			SpellSeed = NULL;
			ProduceCount = 0;
		}
	}
	else if (IsActive() && DispensedMagicType != MAGIC_TYPE_NONE && IsBuilt() && IsRepaired())
	{
		if (++ProduceCount >= ProduceEvery)
		{
			CreateOneOffSpellSeed();
		}
	}
	return true;
}

GMagicInfo* SpellDispenser::GetMagicInfoProduced()
{
	return GMagicInfo::Infos[DispensedMagicType];
}

MapCoords SpellDispenser::GetOneOffSpellSeedCreatePos()
{
	MapCoords pos = Pos;
	float     height = GetHeight() * 1.2f;
	pos.altitude += height;
	return pos;
}

OneOffSpellSeed* SpellDispenser::CreateOneOffSpellSeed()
{
	GSpellSeedInfo* seedInfo = GetMagicInfoProduced()->GetSpellSeedInfo();
	SPELL_SEED_TYPE seedType = GSpellSeedInfo::GetTypeFromInfo(seedInfo);
	POWER_UP_TYPE   powerUp;
	seedInfo->GetGestureForMagic(DispensedMagicType, &powerUp);
	MapCoords pos = GetOneOffSpellSeedCreatePos();
	SpellSeed = OneOffSpellSeed::Create(pos, seedType, powerUp, 1.0f);
	if (SpellSeed != NULL)
	{
		GParticleContainer::CreateSpotVisual(pos, SPOT_VISUAL_MAGIC_OBJECT_CREATED, 1.0f, NULL);
		ProduceCount = 0;
		return SpellSeed;
	}
	return NULL;
}

uint32_t SpellDispenser::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char abodeText[200];
	char coordText[200];

	if (CheckAndSetSaved())
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
		int       townId = (GetTown() != NULL && coords == NULL) ? GetTown()->ID : -1;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_SPELL_DISPENSER), townId,
		        relative.ConvertToText(coordText), GetAbodeText(abodeText), GetMagicInfoProduced()->GetMagicInfoText(),
		        GetYAngle(), GetScale(), (float)ProduceEvery);
		GSetup::WriteToFile(this, file, text, strlen(text));
		return true;
	}
	return false;
}

bool32_t SpellDispenser::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WritePtr((GameThing*)SpellSeed);
		file.WriteIt(ProduceCount);
		file.WriteIt(ProduceEvery);
		file.WriteIt(Active);
		file.WriteIt(DispensedMagicType);
		return true;
	}
	return false;
}

bool32_t SpellDispenser::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadPtr((GameThing**)&SpellSeed);
		file.ReadIt(ProduceCount);
		file.ReadIt(ProduceEvery);
		file.ReadIt(Active);
		file.ReadIt(DispensedMagicType);
		return true;
	}
	return false;
}

char* SpellDispenser::GetDebugText()
{
	return (char*)info->DebugString;
}

SCRIPT_OBJECT_TYPE SpellDispenser::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_SPELL_DISPENSER;
}

void SpellDispenser::SetTown(Town* town)
{
	if (GetTown() != NULL)
	{
		GetTown()->RemoveStructureFromTown(this);
	}
	if (town != NULL)
	{
		town->AddStructureToTown(this);
		index = GetTown()->AbodeList.count - 1;
	}
	this->town = town;
}

Town* SpellDispenser::GetTownFromTown(Town* town)
{
	if (town == NULL)
	{
		town = GGame::g_game->GetPlayer(0)->towns.Get();
	}
	return town;
}

void SpellDispenser::SetActive(bool32_t active)
{
	Active = active;
	if (Active)
	{
		CreateOneOffSpellSeed();
	}
}

#ifdef VERSION_BW1WCI
PlannedMultiMapFixed* SpellDispenser::ConvertToPlanned()
{
	PlannedSpellDispenser* planned = NEW(274) PlannedSpellDispenser(this);
	if (planned != NULL)
	{
		ToBeDeleted(0);
	}
	return planned;
}

PlannedAbode* SpellDispenser::GetNewPlannedAbode(Abode* abode)
{
	return PlannedSpellDispenser::Create((SpellDispenser*)abode);
}

PlannedSpellDispenser::PlannedSpellDispenser(SpellDispenser* dispenser) : PlannedAbode(dispenser)
{
	ProduceEvery = dispenser->ProduceEvery;
	MagicTypeProduced = dispenser->DispensedMagicType;
	Active = dispenser->IsActive();
}

PlannedSpellDispenser::PlannedSpellDispenser(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
                                             float scale, unsigned long produce_every, MAGIC_TYPE magic_type,
                                             bool32_t active)
	: PlannedAbode(coords, info, town, y_angle, scale)
{
	ProduceEvery = produce_every;
	MagicTypeProduced = magic_type;
	Active = active;
}

PlannedSpellDispenser* PlannedSpellDispenser::CreateNoInit(const MapCoords& coords, const GAbodeInfo* info, Town* town,
                                                           float y_angle, float scale)
{
	return NEW(308)
		PlannedSpellDispenser(coords, info, town, y_angle, scale,
	                          (unsigned long)info->TimeEachMobileObjectTakesToProduce, MAGIC_TYPE_NONE, false);
}

PlannedSpellDispenser* PlannedSpellDispenser::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town,
                                                     float y_angle, float scale, unsigned long produce_every,
                                                     MAGIC_TYPE magic_type, bool32_t active)
{
	PlannedSpellDispenser* planned =
		NEW(314) PlannedSpellDispenser(coords, info, town, y_angle, scale, produce_every, magic_type, active);
	planned->Init(town);
	return planned;
}

PlannedSpellDispenser* PlannedSpellDispenser::Create(SpellDispenser* dispenser)
{
	PlannedSpellDispenser* planned = NEW(322) PlannedSpellDispenser(dispenser);
	planned->FootpathLink = dispenser->FootpathLink;
	dispenser->FootpathLink = NULL;
	planned->Init(dispenser->GetTown());
	return planned;
}

MultiMapFixed* PlannedSpellDispenser::CreatePlannedNoFixedCheck(float food)
{
	float           yAngle = YAngle;
	SpellDispenser* dispenser = SpellDispenser::Create(Pos, GetInfo(), GetTown(), yAngle, GetScale(), food, 0);
	if (dispenser != NULL)
	{
		unsigned long produceEvery = ProduceEvery;
		dispenser->SetMagicTypeProduced(MagicTypeProduced);
		dispenser->SetProduceEvery(produceEvery);
		dispenser->SetActive(Active);
		PostCreatePlanned(*dispenser);
		ToBeDeleted(0);
		return dispenser;
	}
	return NULL;
}

bool32_t PlannedSpellDispenser::Load(GameOSFile& file)
{
	if (PlannedAbode::Load(file))
	{
		file.ReadIt(ProduceEvery);
		file.ReadIt(MagicTypeProduced);
		file.ReadIt(Active);
		return true;
	}
	return false;
}

bool32_t PlannedSpellDispenser::Save(GameOSFile& file)
{
	if (PlannedAbode::Save(file))
	{
		file.WriteIt(ProduceEvery);
		file.WriteIt(MagicTypeProduced);
		file.WriteIt(Active);
		return true;
	}
	return false;
}
#endif
