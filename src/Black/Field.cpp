#include "GameTimeConstants.h"
#include "Field.h"

#include "Town.h"

#include "ColourConstants.h" /* For White */
#include "FieldTypeInfo.h"
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include "FieldInfo.h"
#include "Game.h"
#include "InterfaceStatus.h"
#include "LandFeature.h"
#include "PSysGlobal.h"

GFieldTypeInfo GFieldTypeInfo::Infos[FIELD_INFO_TYPE_LAST];

bool32_t GFieldTypeInfo::IsOkToCreateAtPos(const MapCoords& coords, float y_angle, float scale) const
{
	return coords.IsSuitableForFixed(GetMesh(), y_angle, scale) != false;
}

void Field::ToBeDeleted(bool32_t delete_now)
{
	Abode::ToBeDeleted(delete_now);
}

char* Field::GetDebugText()
{
	return "Field:";
}

float Field::GetMeshRadius() const
{
	return 5.0f;
}

MapCoords Field::GetDoorPos()
{
	return Pos;
}

float Field::Get2DRadius()
{
	return 5.0f;
}

MapCoords Field::GetArrivePos()
{
	return Pos;
}

uint32_t Field::GetSaveType()
{
	return GAME_THING_TYPE_FIELD;
}

bool Field::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t Field::CanBecomeAPhysicsObject()
{
	return false;
}

RESOURCE_TYPE Field::GetResourceType()
{
	return RESOURCE_TYPE_FOOD;
}

PlannedMultiMapFixed* Field::ConvertToPlanned()
{
	return NULL;
}

uint32_t Field::GetCreatureBeliefType()
{
	return CREATURE_BELIEF_TYPE_FIELD;
}

bool32_t Field::CanBePoodOn(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBePickedUpByCreature(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBeStompedOnByCreature(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBeGivenToVillager(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBePutInAStoragePit(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBeDestroyedByStoning(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBeExaminedByCreature(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBeEatenByCreature(Creature* param_1)
{
	return true;
}

bool32_t Field::CanBeSleptNextToByCreature(Creature* param_1)
{
	return false;
}

bool32_t Field::IsBeingBuilt(Creature* param_1)
{
	return false;
}

bool32_t Field::NeedsRepair(Creature* param_1)
{
	return false;
}

bool32_t Field::IsTuggable()
{
	return false;
}

bool32_t Field::IsLockedInInteract()
{
	return true;
}

bool32_t Field::CanBeHiddenIn()
{
	return false;
}

bool32_t Field::CanBeDestroyedBySpell(Spell* param_1)
{
	return false;
}

uint32_t Field::GetOverwriteInteractableToolTip()
{
	return HELP_TEXT_TOOLTIP_PICK_UP;
}

GPlayer* Field::GetPlayer()
{
	if (town.Get() != NULL)
	{
		return town.Get()->GetPlayer();
	}
	return NULL;
}

bool32_t Field::IsField(Creature* creature)
{
	return true;
}

int Field::IsField()
{
	return true;
}

Town* Field::GetTown()
{
	return town.Get();
}

GFieldInfo::~GFieldInfo() {}

bool32_t Field::BenefitsFromHavingWaterSprinkledOnIt(Creature* creature)
{
	return IsFieldWhichNeedsWatering(creature);
}

Field::~Field() {}

void Field::AddFarmer(Villager* farmer)
{
	if (Farmers.IsThisInList(farmer) || farmer == NULL)
		return;
	Farmers.Add(farmer);
}

void Field::GetFireGPHXDrawn(bool* draw_flames, bool* draw_smoke, bool* draw_steam, bool* draw_light)
{
	Object::GetFireGPHXDrawn(draw_flames, draw_smoke, draw_steam, draw_light);
	*draw_light = false;
}

bool32_t Field::IsEffectReceiver(EffectValues* effect)
{
	if (ValidForPlaceInHand(NULL))
		return true;
	return effect == NULL || effect->numbers.values[EFFECT_TYPE_BURN] <= 0.0f;
}

bool32_t Field::ValidForPlaceInHand(GInterfaceStatus* status)
{
	return Ripeness > 0.0f && FoodAmount > 0.0f;
}

bool32_t Field::PlantCrop(const MapCoords& coords)
{
	if (CropsPlanted < type_info->MaxCrops)
	{
		CropsPlanted++;
		return true;
	}
	return false;
}

bool32_t Field::GetPlantCropPos()
{
	return CropsPlanted < type_info->MaxCrops;
}

float Field::GetPercentFull()
{
	return CropsPlanted / type_info->MaxCrops;
}

float Field::GetFoodValue()
{
	if (Ripeness < type_info->RipenessForFood)
		return 0.0f;
	return FoodAmount;
}

bool32_t Field::IsUnripe()
{
	return Ripeness >= type_info->RipenessForFood;
}

bool32_t Field::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	return Ripeness > 0.0f && FoodAmount > 1.0f;
}

bool32_t Field::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info)
{
	return Ripeness > 0.0f && FoodAmount > 0.0f;
}

bool32_t Field::NetworkFriendlyEndLockedSelect(GInterfaceStatus* status)
{
	PSysGlobal::StopMultiPickup(status);
	return true;
}

uint32_t Field::GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager)
{
	if (status->GetPlayer() == villager->GetPlayer())
		return IsBuilt() == true ? VILLAGER_DISCIPLE_FARMER : VILLAGER_DISCIPLE_BUILDER;
	return VILLAGER_DISCIPLE_NONE;
}

float Field::GetPercentFullWithFood()
{
	return FoodAmount / type_info->MaxFood;
}

float Field::ReduceLife(float value, GPlayer* player)
{
	return GetLife();
}

bool32_t Field::Built()
{
	bool32_t built = Abode::Built();
	RequestChangeTexture(this);
	return built;
}
