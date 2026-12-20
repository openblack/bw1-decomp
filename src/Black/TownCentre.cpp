#include "GameTimeConstants.h"
#include "TownCentre.h"

#include "AbodeInfo.h"
#include "BuildingSite.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "PlannedTownCentre.h"
#include "Scaffold.h"
#include "Setup.h"
#include "SpellIconInfo.h"
#include "SpellSeedInfo.h"
#include "TotemStatue.h"
#include "Town.h"
#include "TownSpellIcon.h" /* For TownCentreSpellIcon */
#include "Villager.h"
#include "WorshipSite.h"

#ifdef VERSION_BW1W100
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 19)
#endif

TownCentre::TownCentre(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                       float food, int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	SetToZero();
	GGame::g_game->GameLists.TownCentres.Add(this);
}

TownCentre::~TownCentre()
{
	if (GameObject != NULL)
	{
		GameObject->Release();
		GameObject = NULL;
	}
}

void TownCentre::SetToZero()
{
	GameObject = NULL;
	psys = NULL;
	totem_statue = NULL;
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		icons[i] = NULL;
	}
}

void TownCentre::ToBeDeleted(bool32_t delete_now)
{
	DeletePSys();
	DeleteDependancys();
	if (totem_statue.Get() != NULL)
	{
		totem_statue->ToBeDeleted(delete_now);
	}
	GGame::g_game->GameLists.TownCentres.Remove(this);
	Abode::ToBeDeleted(delete_now);
}

bool TownCentre::InteractsWithPhysicsObjects()
{
	return true;
}

void TownCentre::SetPlayersCreature()
{
	if (totem_statue.Get() != NULL)
	{
		totem_statue->SetPlayersCreature();
	}
}

void TownCentre::DeleteDependancys()
{
	if (GetTown() != NULL)
	{
		Abode* replacement = NULL;
		if (GetTown()->town_centre == this)
		{
			for (replacement = GetTown()->AbodeList.Get(); replacement != NULL; replacement = replacement->next)
			{
				if (replacement->GetInfo()->AbodeType == ABODE_TYPE_TOWN_CENTRE && replacement->IsFunctional() &&
				    this != replacement)
				{
					break;
				}
			}
		}
		GetTown()->town_centre = (TownCentre*)replacement;
	}
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		TownCentreSpellIcon* icon = icons[i];
		if (icon != NULL)
		{
			icons[i] = NULL;
			icon->Centre = NULL;
			if ((icon->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
			{
				icon->ToBeDeleted(false);
			}
		}
	}
	Abode::DeleteDependancys();
}

bool TownCentre::CreateTotemIfNecessary()
{
	if (town.Get() != NULL && town.Get()->IsAvailable() && totem_statue.Get() == NULL && IsBuilt())
	{
		totem_statue = TotemStatue::Create(this);
	}
	return totem_statue.Get() != NULL;
}

uint32_t TownCentre::Process()
{
	Abode::Process();
	if (totem_statue.Get() != NULL)
	{
		totem_statue->Process();
	}
#ifndef VERSION_BW1W100
	Town* town = GetTown();
	if (town != NULL && town->ZeroBaseInfluence != 0)
	{
		if (building_site == NULL || building_site->ScaffoldList.GetHead() == NULL ||
		    building_site->ScaffoldList.GetHead()->ValidForPlaceInHand(NULL) != true)
		{
			town->ZeroBaseInfluence = 0;
			GGame::g_game->ForceNeedUpdateInfluence();
		}
	}
#endif
	return true;
}

void TownCentre::MakeFunctional()
{
	Abode::MakeFunctional();
	Town* owner = GetTown();
	if (owner == NULL)
	{
		return;
	}
	CreateTotemIfNecessary();
	if (owner->town_centre == NULL)
	{
		owner->town_centre = this;
	}
	for (int magic = MAGIC_TYPE_NONE; magic < MAGIC_TYPE_LAST; magic++)
	{
		if (owner->IsMagicTypeHeld((MAGIC_TYPE)magic))
		{
			SPELL_SEED_TYPE seed = GSpellSeedInfo::GetFirstSpellSeedForMagicType((MAGIC_TYPE)magic);
			AddSpell(seed);
			POWER_UP_TYPE powerUp = GSpellSeedInfo::GetInfo()[seed].GetPowerUpFromMagicType((MAGIC_TYPE)magic);
			if (powerUp != POWER_UP_TYPE_NONE)
			{
				AddPowerUp(seed, powerUp);
			}
		}
	}
	WorshipSite* worshipSite = owner->GetWorshipSite();
	if (worshipSite != NULL)
	{
		worshipSite->AddTownSpells(owner);
	}
	CreatePSys();
}

MapCoords TownCentre::GetTotemPos()
{
	MapCoords pos;
	pos.Clear();
	GetSpecialPos(TOWN_CENTRE_SPECIAL_POS_TOTEM, &pos);
	return pos;
}

TownCentreSpellIcon* TownCentre::FindSpellIcon(SPELL_SEED_TYPE type)
{
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		if (icons[i] != NULL && icons[i]->seed_info.Get() == &GSpellSeedInfo::Infos[type])
		{
			return icons[i];
		}
	}
	return NULL;
}

int TownCentre::GetSpellIconIndex(SpellIcon* icon)
{
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		if (icons[i] == icon)
		{
			return i;
		}
	}
	return 0;
}

void TownCentre::AddPowerUp(SPELL_SEED_TYPE seed_type, POWER_UP_TYPE power_up_type)
{
	TownCentreSpellIcon* icon = FindSpellIcon(seed_type);
	if (icon != NULL)
	{
		icon->SetPULevel(power_up_type, true);
	}
}

void TownCentre::RemovePowerUp(SPELL_SEED_TYPE seed_type, POWER_UP_TYPE power_up_type)
{
	TownCentreSpellIcon* icon = FindSpellIcon(seed_type);
	if (icon != NULL)
	{
		icon->SetPULevel(power_up_type, false);
	}
}

int TownCentre::GetNumberOfSpells()
{
	int count = 0;
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		if (icons[i] != NULL)
		{
			count++;
		}
	}
	return count;
}

uint32_t TownCentre::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char abodeText[100];
	char coordText[100];

	if (UnderConstruction)
	{
		return Abode::SaveObject(file, coords);
	}
	uint32_t saved = CheckAndSetSaved();
	if (saved == 1)
	{
		MapCoords    relative = (coords != NULL) ? (Pos - *coords) : Pos;
		int          townId = (GetTown() != NULL) ? GetTown()->ID : -1;
		TotemStatue* totem = totem_statue.Get();
		float        scale = GetScale();
		float        yAngle = GetYAngle();
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_TOWN_CENTRE), townId,
		        relative.ConvertToText(coordText), GetAbodeText(abodeText), (int)(yAngle * TOWN_CENTRE_SCRIPT_SCALE),
		        (int)(scale * TOWN_CENTRE_SCRIPT_SCALE), (int)(totem->WorshipSpeed * TOWN_CENTRE_SCRIPT_SCALE));
		GSetup::WriteToFile(this, file, text, strlen(text));
		return 1;
	}
	return saved;
}

void TownCentre::RemoveSpellFromArray(TownCentreSpellIcon* icon)
{
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		if (icon == icons[i])
		{
			icons[i] = NULL;
		}
	}
}

void TownCentre::RemoveSpell(SPELL_SEED_TYPE seed_type)
{
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		TownCentreSpellIcon* icon = icons[i];
		if (icon != NULL && icon->seed_info.Get() == &GSpellSeedInfo::Infos[seed_type])
		{
			icons[i] = NULL;
			icon->Centre = NULL;
			if ((icon->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
			{
				icon->ToBeDeleted(false);
			}
		}
	}
}

float TownCentre::IncreaseLife(float value)
{
	float result = 0.0f;
	if (GetLife() < 1.0f)
	{
		result = Abode::IncreaseLife(value);
		if (totem_statue.Get() != NULL)
		{
			totem_statue->SetLife(result);
		}
	}
	return result;
}

void TownCentre::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	Abode::ReactToPhysicsImpact(physics_object, transferred_damage);
}

void TownCentre::AddToPlayer()
{
	if (totem_statue.Get() != NULL)
	{
		totem_statue.Get()->AddToPlayer();
	}
}

PlannedMultiMapFixed* TownCentre::ConvertToPlanned()
{
	PlannedTownCentre* planned = NEW(471) PlannedTownCentre(this);
	if (planned != NULL)
	{
		planned->Init(GetTown());
		ToBeDeleted(false);
	}
	return planned;
}

PlannedTownCentre::PlannedTownCentre(TownCentre* town_centre)
	: PlannedAbode(town_centre->Pos, town_centre->GetInfo(), town_centre->GetTown(), town_centre->GetYAngle(),
                   town_centre->GetScale())
{
}

PlannedTownCentre::PlannedTownCentre(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
                                     float scale)
	: PlannedAbode(coords, info, town, y_angle, scale)
{
}

PlannedTownCentre* PlannedTownCentre::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
                                             float scale)
{
	PlannedTownCentre* planned = NEW(505) PlannedTownCentre(coords, info, town, y_angle, scale);
	planned->Init(town);
	return planned;
}

MultiMapFixed* PlannedTownCentre::CreatePlannedNoFixedCheck(float food)
{
	float       yAngle = YAngle;
	TownCentre* centre = TownCentre::Create(Pos, GetInfo(), GetTown(), yAngle, GetScale(), food, 1);
	if (centre != NULL)
	{
		PostCreatePlanned(*centre);
		ToBeDeleted(false);
		return centre;
	}
	return NULL;
}

float TownCentre::ReduceLife(float value, GPlayer* player)
{
	float result = Abode::ReduceLife(value, player);
	if (totem_statue.Get() != NULL)
	{
		totem_statue->SetLife(result);
	}
	return result;
}

void TownCentre::DrawAll()
{
	for (LHLinkedNode<TownCentre*>* node = GGame::g_game->GameLists.TownCentres.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		if (node->payload->IsAvailable() == true)
		{
			node->payload->ProcessPSys();
			node->payload->DrawPSys();
		}
	}
}

bool32_t TownCentre::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WritePtr((GameThing*)totem_statue.Get());
		file.WritePtrArray((GameThing**)icons, MAX_TOWN_CENTRE_SPELLS);
		return true;
	}
	return false;
}

bool32_t TownCentre::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadPtr((GameThing**)&totem_statue);
		file.ReadPtrArray((GameThing**)icons);
		return true;
	}
	return false;
}

void TownCentre::ResolveLoad()
{
	Object::ResolveLoad();
	if (IsFunctional())
	{
		CreatePSys();
	}
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}

uint32_t TownCentre::GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager)
{
	uint32_t state = Abode::GetDiscipleStateIfInteractedWith(status, villager);
	if (state != VILLAGER_DISCIPLE_MISSIONARY && state != VILLAGER_DISCIPLE_BUILDER)
	{
		if (GetTown() != villager->GetTown())
		{
			return GetTown()->IsSpaceForNewVillager() ? VILLAGER_DISCIPLE_CHANGE_HOUSE : VILLAGER_DISCIPLE_NONE;
		}
	}
	return state;
}

MapCoords TownCentre::GetDoorPos()
{
	LHPoint point(TOWN_CENTRE_DOOR_OFFSET_X, 0.0f, TOWN_CENTRE_DOOR_OFFSET_Z);
	Game3dObject->matrix.TransformPoint(point);
	MapCoords pos(point);
	return pos;
}

MapCoords TownCentre::GetArrivePos()
{
	return Pos;
}

void TownCentre::StopBeingFunctional(GPlayer* player)
{
	Abode::StopBeingFunctional(player);
	if (GetTown() != NULL)
	{
		GetTown()->SetWorshipPercentage(0.0f);
	}
}
