#include "FieldTypeInfo.h"
#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include "Field.h"

#include "ColourConstants.h"             /* For White */
#include <chlasm/HelpTextEnums.h>        /* For HELP_TEXT_* */
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "AbodeInfo.h"
#include "Climate.h"
#include "Creature.h"
#include "FireEffect.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "GJUtils.h"
#include "InterfaceStatus.h"
#include "Interface.h"
#include "LandFeature.h"
#include "MapCoords.h"
#include "MapCoordsMeters.h"
#include "MobileStatic.h"
#include "MobileStaticInfo.h"
#include "Player.h"
#include "Pot.h"
#include "PotInfo.h"
#include "PSysGlobal.h"
#include "Rand.h"
#include "Script.h"
#include "Setup.h"
#include "SpellWater.h"
#include "ToolTips.h"
#include "Town.h"
#include "Tree.h"
#include "TribeInfo.h"
#include "Utils.h"
#include "Villager.h"

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 3)
#endif

GFieldInfo     GFieldInfo::Infos[2];
GFieldTypeInfo GFieldTypeInfo::Infos[FIELD_INFO_TYPE_LAST];

Field::Field(const MapCoords& coords, const GFieldTypeInfo* type_info, const GAbodeInfo* abode_info, Town* town,
             float y_angle, float food, int wood)
	: Abode(coords, abode_info, town, y_angle, 1.0f, food, wood)
{
	this->type_info = type_info;
	GGame::g_game->GameLists.fields.AddToFirst(this);
	this->town = town;
	if (town != NULL)
	{
		town->FieldList.Add(this);
		this->town.Get()->SetTownArea(this);
	}
	ProcessOffset = GAME_RAND(64, 10);
	NumCrops = 0;
	Ripeness = 0.0f;
	FoodAmount = 0.0f;
	GrowthTarget = -1.0f;
	GrowthZoomer.SetPosition(-1.0f);
	CollideData = NULL;
}

PlannedMultiMapFixed* Field::ConvertToPlanned()
{
	return NULL;
}

uint32_t Field::GetCreatureBeliefType()
{
	return CREATURE_BELIEF_TYPE_FIELD;
}

bool32_t Field::IsField(Creature* creature)
{
	return true;
}

bool32_t Field::IsField()
{
	return true;
}

bool32_t Field::BenefitsFromHavingWaterSprinkledOnIt(Creature* creature)
{
	return IsFieldWhichNeedsWatering(creature);
}

bool32_t Field::CanBePoodOn(Creature* creature)
{
	return false;
}

bool32_t Field::CanBePickedUpByCreature(Creature* creature)
{
	return false;
}

bool32_t Field::CanBeStompedOnByCreature(Creature* creature)
{
	return false;
}

bool32_t Field::CanBeGivenToVillager(Creature* creature)
{
	return false;
}

bool32_t Field::CanBePutInAStoragePit(Creature* creature)
{
	return false;
}

bool32_t Field::CanBeDestroyedByStoning(Creature* creature)
{
	return false;
}

bool32_t Field::CanBeExaminedByCreature(Creature* creature)
{
	return false;
}

bool32_t Field::CanBeEatenByCreature(Creature* creature)
{
	return true;
}

bool32_t Field::CanBeSleptNextToByCreature(Creature* creature)
{
	return false;
}

bool32_t Field::IsBeingBuilt(Creature* creature)
{
	return false;
}

bool32_t Field::NeedsRepair(Creature* creature)
{
	return false;
}

RESOURCE_TYPE Field::GetResourceType()
{
	return RESOURCE_TYPE_FOOD;
}

bool Field::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t Field::CanBecomeAPhysicsObject()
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
#ifdef VERSION_BW1W100
	return IsFunctional();
#else
	return false;
#endif
}

uint32_t Field::GetSaveType()
{
	return GAME_THING_TYPE_FIELD;
}

char* Field::GetDebugText()
{
	return "Field:";
}

bool32_t Field::CreatureMustAvoid(Creature* creature)
{
	if (creature == NULL)
	{
		return false;
	}
	bool notScripted = ((uint16_t)~creature->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) != 0;
	return notScripted && IsOnFire();
}

void Field::ToBeDeleted(bool32_t delete_now)
{
	Abode::ToBeDeleted(delete_now);
}

void Field::DeleteDependancys()
{
	Villager* farmer = Farmers.FindNext(NULL);
	while (farmer != NULL)
	{
		Villager* nextFarmer = Farmers.FindNext(farmer);
		farmer->SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		farmer->InteractObject = NULL;
		farmer = nextFarmer;
	}
	if (town.Get() != NULL && town->FieldList.IsThisInList(this))
	{
		town->FieldList.Remove(this);
		town.Get()->SetTownArea();
	}
	if (IsObjectInMap())
	{
		RemoveMapObject();
	}
	if (CropsCreated)
	{
		DeleteCrops();
	}
	if (GGame::g_game->GameLists.fields.Find(this))
	{
		GGame::g_game->GameLists.fields.Remove(this);
	}
}

Field* Field::Create(const MapCoords& coords, const GFieldTypeInfo* type_info, Town* town, float y_angle, float food,
                     int wood)
{
	MapCoords         pos = coords;
	const GAbodeInfo* abodeInfo = &GAbodeInfo::AbodeInfos[ABODE_INFO_CELTIC_FIELD];
	if (town != NULL)
	{
		abodeInfo = GAbodeInfo::Find((TRIBE_TYPE)town->GetTribe()->type, ABODE_NUMBER_FIELD);
	}
	Field* field = NEW(157) Field(pos, type_info, abodeInfo, town, y_angle, food, wood);
	if (field != NULL)
	{
		field->Destroyed();
		field->CallVirtualFunctionsForCreation(pos);
		field->Init(0, 0, 0);
	}
	return field;
}

void Field::RemoveFarmer(Villager* villager)
{
	if (Farmers.IsThisInList(villager))
	{
		Farmers.Remove(villager);
	}
	villager->InteractObject = NULL;
}

void Field::AddFarmer(Villager* villager)
{
	if (!Farmers.IsThisInList(villager))
	{
		Farmers.Add(villager);
	}
}

static LH3DColor FieldRipeColor(0xaa, 0xd4, 0x43);
static LH3DColor FieldGrowingColor(0x79, 0x91, 0x19);
static LH3DColor FieldSproutedColor(0xff, 0xff, 0xff);

// BW1W120 005284c0 BW1M119 0101e260
uint32_t BlendColor(long amount, LH3DColor* from, LH3DColor* to);

uint32_t BlendColor(long amount, LH3DColor* from, LH3DColor* to)
{
	LH3DColor color(0, 0, 0);
	color.r = (from->r * (LH3D_COLOR_CHANNEL_MAX - amount) + to->r * amount) / LH3D_COLOR_CHANNEL_MAX;
	color.g = (from->g * (LH3D_COLOR_CHANNEL_MAX - amount) + to->g * amount) / LH3D_COLOR_CHANNEL_MAX;
	color.b = (from->b * (LH3D_COLOR_CHANNEL_MAX - amount) + to->b * amount) / LH3D_COLOR_CHANNEL_MAX;
	return color.GetColor();
}

void Field::Draw()
{
	if (Ripeness >= type_info->SproutedRipeness * 0.25f &&
	    FoodAmount >= (float)GPotInfo::GetInfo()[POT_INFO_HAND_FOOD].StartMultiPickupAmount)
	{
		LH3DColor color = FieldSproutedColor;
		bool32_t  swaying = false;
		float     savedX;
		float     savedZ;
		GrowthTarget = 0.0f;
		float blend = 1.0f - FoodAmount / type_info->MaxFood;
		GrowthTarget = -blend;
		if (Ripeness < type_info->SproutedRipeness)
		{
			color = BlendColor((long)(LH3D_COLOR_CHANNEL_MAX * blend), &FieldGrowingColor, &FieldRipeColor);
		}
		else if (Ripeness < type_info->RipeRipeness)
		{
			blend = (Ripeness - type_info->SproutedRipeness) / (type_info->RipeRipeness - type_info->SproutedRipeness);
			color = BlendColor((long)(LH3D_COLOR_CHANNEL_MAX * blend), &FieldGrowingColor, &FieldSproutedColor);
		}
		else
		{
			swaying = true;
		}
		if (swaying)
		{
			int angle = ((uint32_t)this >> 16) & (TREE_NUM_ANGLES - 1);
			savedX = Game3dObject->matrix.GetVectorY().X();
			savedZ = Game3dObject->matrix.GetVectorY().Z();
			float swayX = GetScale() * SwayX[angle] * 1.75f;
			Game3dObject->matrix.GetVectorY().x = swayX;
			float swayZ = GetScale() * SwayZ[angle] * 1.75f;
			Game3dObject->matrix.GetVectorY().z = swayZ;
		}
		GrowthZoomer.SetDestination(GrowthTarget, 1.0f);
		GrowthZoomer.Update(LH3DTech::GetGameTimeInc() / 1000.0f);
		float growth = GrowthZoomer.GetCurrentValue();
		float savedY = Game3dObject->matrix.GetPos().Y();
		if (growth < -0.8f)
		{
			Game3dObject->SetDrawWithGlobalAlpha(true);
			((LH3DColor*)&Game3dObject->color)->a =
				(uint8_t)(long)(((growth + 0.8f) * 2.0f + 1.0f) * LH3D_COLOR_CHANNEL_MAX);
			growth = -0.8f;
		}
		LH3DMesh* mesh = Game3dObject->GetMesh();
		float     scale = Game3dObject->scale;
		Game3dObject->matrix.GetPos().y += scale * mesh->GetBoundingBox().size.Y() * growth * 2.0f;
		Game3dObject->SnowLevelScale = 0x40;
		Game3dObject->MaxSnowLevel = 0x40;
		FireEffect* fire = fire_effect.Get();
		if (fire != NULL)
		{
			unsigned long charing = fire->GetFireEffectCharingColor();
			unsigned long specular = fire->GetFireEffectSpecularColor();
			Game3DObject* object = Game3dObject;
			object->CombineColorFromPos(GJUtils::ModulateColor(color.GetColor(), charing), specular);
			object->AddForDrawing(this);
			DrawFireEffect();
		}
		else
		{
			Game3DObject* object = Game3dObject;
			object->CombineColorFromPos(color.GetColor(), 0);
			object->AddForDrawing(this);
		}
		Game3dObject->matrix.GetPos().y = savedY;
		if (swaying)
		{
			Game3dObject->matrix.GetVectorY().x = savedX;
			Game3dObject->matrix.GetVectorY().z = savedZ;
		}
	}
}

void Field::GetFireGPHXDrawn(bool* draw_flames, bool* draw_smoke, bool* draw_steam, bool* draw_light)
{
	Object::GetFireGPHXDrawn(draw_flames, draw_smoke, draw_steam, draw_light);
	*draw_light = false;
}

bool32_t Field::IsEffectReceiver(EffectValues* values)
{
	if (!ValidForPlaceInHand(NULL) && values != NULL && values->numbers.values[EFFECT_TYPE_BURN] > 0.0f)
	{
		return false;
	}
	return true;
}

GPlayer* Field::GetPlayer()
{
	if (town.Get() != NULL)
	{
		return town.Get()->GetPlayer();
	}
	return NULL;
}

Town* Field::GetTown()
{
	return town.Get();
}

MapCoords Field::GetRandomFieldPos()
{
	MapCoords pos = Pos;
	float     dx = FIELD_RADIUS - GAME_FLOAT_RAND(356, FIELD_WIDTH);
	float     dz = FIELD_RADIUS - GAME_FLOAT_RAND(357, FIELD_WIDTH);
	pos.SetMetersX(pos.MetersX() + dx);
	pos.SetMetersZ(pos.MetersZ() + dz);
	return pos;
}

float Field::GetMeshRadius() const
{
	return FIELD_RADIUS;
}

void Field::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Game3dObject = Game3DObject::Create(LH3DObject::MORPHABLE);
	Game3dObject->SetCastDynamicShadow(true);
	Game3dObject->importance = 0.0f;
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetMesh()), NULL, NULL);
	Game3dObject->SetFootPrintOnTexture(true);
	Game3dObject->SetPosition(Pos, GetXAngle(), GetYAngle(), GetZAngle(), GetScale());
	Game3dObject->UpdateMelting();
	InitialiseIsFixedForMapList();
	AllocateMultiChild();
	if (!IsInMagicHand() && !IsUnavailableOrFlying())
	{
		InsertMapObject();
	}
	GrowthTarget = -1.0f;
	GrowthZoomer.SetPosition(-1.0f);
}

bool32_t Field::Destroyed()
{
	return true;
}

#ifndef VERSION_BW1W100
bool32_t Field::ToggleFieldCrop(const MapCoords& coords, const GMobileStaticInfo* info, float y_angle, float scale,
                                bool32_t dont_create)
{
	MobileStatic* crop;
	for (crop = dynamic_cast<MobileStatic*>(coords.FindType((OBJECT_TYPE)info->type, NULL)); crop != NULL;
	     crop = dynamic_cast<MobileStatic*>(coords.FindType((OBJECT_TYPE)info->type, crop)))
	{
		if (abs(crop->Pos.WholeX() - coords.WholeX()) < 0x1000 && abs(crop->Pos.WholeZ() - coords.WholeZ()) < 0x1000 &&
		    crop->info == info && crop->GetYAngle() == y_angle && crop->GetScale() == scale)
		{
			crop->ToBeDeleted(false);
			break;
		}
	}
	if (crop == NULL && !dont_create)
	{
		MobileStatic::Create(coords, info, this, GetPlayer(), y_angle, scale);
	}
	return true;
}
#endif

MapCoords Field::GetDoorPos()
{
	return Pos;
}

void Field::DeleteCrops() {}

#ifndef VERSION_BW1W100
bool32_t Field::IsFieldAtPos(const MapCoords& coords)
{
	return FindFieldAtPos(coords) != NULL;
}

Object* Field::FindFieldAtPos(const MapCoords& coords)
{
	return coords.FindType(OBJECT_TYPE_FIELD, NULL);
}
#endif

uint32_t Field::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char     coordText[100];
	char     text[200];
	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = coords != NULL ? Pos - *coords : Pos;
		int       townId = GetTown() != NULL ? GetTown()->ID : -1;
		if (townId == -1)
		{
			const GFieldTypeInfo* info = type_info;
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_FIELD),
			        relative.ConvertToText(coordText), info - GFieldTypeInfo::GetInfo(), GetYAngle());
		}
		else
		{
			const GFieldTypeInfo* info = type_info;
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_NEW_TOWN_FIELD), townId,
			        relative.ConvertToText(coordText), info - GFieldTypeInfo::GetInfo(), GetYAngle());
		}
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}

bool32_t GFieldTypeInfo::IsOkToCreateAtPos(const MapCoords& coords, float y_angle, float scale) const
{
	return coords.IsSuitableForFixed(GetMesh(), y_angle, scale) != false;
}

float Field::Get2DRadius()
{
	return FIELD_RADIUS;
}

#ifndef VERSION_BW1W100
bool32_t Field::GetWaterCropPos(Villager* villager, MapCoords& pos)
{
	return false;
}

bool32_t Field::WaterCrop(Villager* villager, const MapCoords& coords, float amount)
{
	return false;
}

int Field::GetWidthInMapCells()
{
	return (int)((MetresPerMapCell - 0.9999 + FIELD_WIDTH) / MetresPerMapCell);
}

int Field::GetDepthInMapCells()
{
	return (int)((MetresPerMapCell - 0.9999 + FIELD_WIDTH) / MetresPerMapCell);
}
#endif

bool32_t Field::ValidForPlaceInHand(GInterfaceStatus* status)
{
	return Ripeness > 0.0f && FoodAmount > 0.0f;
}

float Field::ApplyWaterSpell(SpellWater* spell)
{
	float result = Object::ApplyWaterSpell(spell);
	if (spell->GetPlayer() != NULL)
	{
		spell->GetPlayer()->ConsiderMakingCreatureMimicPlayer(
			spell->GetInterfaceStatus(), DETECTED_PLAYER_ACTION_CAST_WATER_ON_CROPS, this, MAGIC_TYPE_WATER);
	}
#ifdef VERSION_BW1WCI
	if (IsOnFire() || IsFunctional() != true)
#else
	if (IsOnFire())
#endif
	{
		return result;
	}
	if (NumCrops > type_info->MaxCrops)
	{
		if (Ripeness <= type_info->RipeRipeness)
		{
			float growth = type_info->WaterSpellGrowth;
			Ripeness += growth;
			IsUnripe();
			FoodAmount += growth * type_info->MaxFood / type_info->RipeRipeness;
		}
	}
	else
	{
		NumCrops = (uint8_t)(type_info->MaxCrops + 1.0f);
	}
	return result;
}

uint32_t Field::Process()
{
	Abode::Process();
	if ((GGame::g_game->GetGameTurn() + ProcessOffset) % 10 == 0 && IsOnFire() != true &&
#ifdef VERSION_BW1WCI
	    IsFunctional() == true &&
#endif
	    NumCrops >= type_info->MaxCrops && Ripeness <= type_info->RipeRipeness)
	{
		float growth = (Pos.GetAlignment() * 0.5f + 1.0f) * 2.0f;
		if (GClimate::IsRaining(Pos.GetLHPoint()))
		{
			if (Ripeness < type_info->SproutedRipeness)
			{
				growth *= type_info->RainGrowthRate;
			}
			else
			{
				growth *= type_info->RainRipeningRate;
			}
		}
		else if (Ripeness < type_info->SproutedRipeness)
		{
			growth *= type_info->GrowthRate;
		}
		else
		{
			growth *= type_info->RipeningRate;
		}
		Ripeness += growth;
		bool32_t wasRipe = IsUnripe();
		FoodAmount += growth * type_info->MaxFood / type_info->RipeRipeness;
		if (wasRipe && !IsUnripe() && GetTown() != NULL)
		{
			Town* town = GetTown();
			town->DesireDirty = true;
			town->DesireDirtyTimer = 0;
		}
	}
	return true;
}

bool32_t Field::PlantCrop(const MapCoords& coords)
{
	if (NumCrops < type_info->MaxCrops)
	{
		NumCrops++;
		return true;
	}
	return false;
}

#ifndef VERSION_BW1W100
bool32_t Field::IsInField(const MapCoords& coords)
{
	return IsTouching(coords) != false;
}
#endif

#ifdef VERSION_BW1W100
bool32_t Field::GetPlantCropPos(Villager* villager, MapCoords& pos)
#else
bool32_t Field::GetPlantCropPos()
#endif
{
	return NumCrops < type_info->MaxCrops;
}

bool32_t Field::GetHarvestCropPos(Villager* villager, MapCoords& pos)
{
	if (Ripeness >= type_info->RipeRipeness)
	{
		pos = GetRandomFieldPos();
		return true;
	}
	return false;
}

bool32_t Field::IsTouching(const MapCoords& coords)
{
	return coords.MetersX() >= Pos.MetersX() - FIELD_RADIUS && coords.MetersX() < Pos.MetersX() + FIELD_RADIUS &&
	       coords.MetersZ() >= Pos.MetersZ() - FIELD_RADIUS && coords.MetersZ() < Pos.MetersZ() + FIELD_RADIUS;
}

MapCoords Field::GetArrivePos()
{
	return Pos;
}

int Field::GetFieldActivity(int unused)
{
	if (GetPercentFull() < 1.0f)
	{
		return FIELD_ACTIVITY_PLANTING;
	}
	if (Ripeness >= type_info->SproutedRipeness)
	{
		return FIELD_ACTIVITY_HARVESTING;
	}
	return FIELD_ACTIVITY_GROWING;
}

float Field::GetDesireToBeFarmed()
{
	if (fire_effect.Get() == NULL && IsFunctional() == true)
	{
		float farmed = min((float)Farmers.count / type_info->Capacity, 1.0f);
		float desire = 1.0f - farmed;
		float full = min(GetPercentFull(), 1.0f);
		int   activity = GetFieldActivity(0);
		if (activity == FIELD_ACTIVITY_HARVESTING)
		{
			return Ripeness >= type_info->RipeRipeness ? desire : 0.0f;
		}
		if (activity == FIELD_ACTIVITY_PLANTING)
		{
			return (1.0f - full) * desire * desire * desire;
		}
	}
	return 0.0f;
}

#ifndef VERSION_BW1W100
Field* Field::FindNearestField(const MapCoords& coords, float max_dist)
{
	Field* nearest = NULL;
	for (Field* field = GGame::g_game->GameLists.fields.Get(); field != NULL; field = field->next.Get())
	{
		float dist = GUtils::GetDistanceInMetres(coords, field->Pos);
		if (dist < max_dist)
		{
			max_dist = dist;
			nearest = field;
		}
	}
	return nearest;
}
#endif

float Field::GetPercentFull()
{
	return NumCrops / type_info->MaxCrops;
}

bool32_t Field::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	uint32_t amount = (uint32_t)type_info->HandFoodAmount;
	Pot*     pot =
		Pot::Create(Pos, &GPotInfo::GetInfo()[POT_INFO_HAND_FOOD], amount, NULL, GetTown(), 0, 0.0f, 1.0f, false);
	if (pot != NULL)
	{
		status->PlaceObjectInMagicHand(pot);
	}
	RemoveFood((float)amount);
	return false;
}

int Field::RemoveFood(float amount)
{
	if (FoodAmount != 0.0f && NumCrops >= type_info->MaxCrops)
	{
		int      removed = (int)amount;
		uint32_t toRemove = (uint32_t)amount;
		if (Ripeness < type_info->RipeRipeness)
		{
			toRemove = (uint32_t)(amount * type_info->UnripeFoodScale + toRemove);
		}
		if (toRemove >= FoodAmount)
		{
			SetTemperature(0.0f, NULL);
			if (GetTown() != NULL)
			{
				Town* town = GetTown();
				town->DesireDirty = true;
				town->DesireDirtyTimer = 0;
			}
			if (Ripeness < type_info->RipeRipeness)
			{
				FoodAmount = 0.0f;
				return (int)(amount * type_info->UnripeFoodScale);
			}
			int remaining = (int)FoodAmount;
			FoodAmount = 0.0f;
			NumCrops = 0;
			Ripeness = 0.0f;
			return remaining;
		}
		FoodAmount -= toRemove;
		return removed;
	}
	return 0;
}

float Field::GetFoodValue()
{
	return Ripeness < type_info->RipeRipeness ? 0.0f : FoodAmount;
}

uint32_t Field::ProcessInInteract(GInterfaceStatus* status)
{
	Object* object = status->GetFirstObjectInCurrentHand();
	Pot*    pot = dynamic_cast<Pot*>(object);
	if (pot != NULL)
	{
		RESOURCE_TYPE   type = GetResourceType();
		const GPotInfo* handInfo = &GPotInfo::GetInfo()[POT_INFO_HAND_FOOD];
		int             amount = handInfo->GetAmountToPickUpDuringMultiPickup(status->GetMultiPickupTicks());
		amount = (int)min((float)amount, FoodAmount);
		PSysGlobal::SetMultiPickUpFraction(status, PSysGlobal::PICKUP_TYPE_FOOD,
		                                   handInfo->GetSoundFractionThroughMultiPickUp(status->GetMultiPickupTicks()));
		int room = pot->GetInfo()->MaxHandResource;
		if (room != 0)
		{
			room -= pot->GetResource(pot->GetResourceType());
			if (room < amount)
			{
				amount = room;
			}
		}
		if (IsUnripe())
		{
			amount /= 2;
		}
		if (amount > 0)
		{
			RemoveFood((float)amount);
			pot->AddResource(type, amount, NULL, false, NULL, 0);
			if (GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE)
			{
				PSysGlobal::StopMultiPickup(status);
			}
			GPlayer* player = GGame::g_game->MyPlayer();
			if (status->GetPlayer() == player)
			{
				ToolTips::ForceToolTips(HELP_TEXT_TOOLTIP_AMOUNT, (float)pot->ResourceAmount);
			}
			return true;
		}
		PSysGlobal::StopMultiPickup(status);
	}
	return false;
}

bool32_t Field::IsUnripe()
{
	return Ripeness >= type_info->RipeRipeness;
}

bool32_t Field::NetworkFriendlyStartLockedSelect(GInterfaceStatus* status)
{
	GetResourceType();
	const GPotInfo* handInfo = &GPotInfo::GetInfo()[POT_INFO_HAND_FOOD];
	uint32_t        amount = (uint32_t)min((float)handInfo->StartMultiPickupAmount, FoodAmount);
	if (IsUnripe())
	{
		amount /= 2;
	}
	if (amount > 0)
	{
		RemoveFood((float)amount);
		Pot* pot = Pot::Create(status->Pos, handInfo, amount, NULL, GetTown(), 0, 0.0f, 1.0f, false);
		if (pot != NULL)
		{
			status->PlaceObjectInMagicHand(pot);
			status->MultiPickupPlayer = Pos.CalculateMostInfluentialPlayer();
			PSysGlobal::StartMultiPickup(status, Pos, PSysGlobal::PICKUP_TYPE_FOOD);
			return true;
		}
	}
	return false;
}

bool32_t Field::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	return Ripeness > 0.0f && FoodAmount > 1.0f;
}

bool32_t Field::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info)
{
	return Ripeness > 0.0f && FoodAmount > 0.0f;
}

bool32_t Field::NetworkUnfriendlyEndLockedSelect()
{
	GPlayer* player = GGame::g_game->MyPlayer();
	if (GetPlayer() == player)
	{
		Object* object = GGame::g_game->MyInterface()->GetStatus()->GetFirstObjectInCurrentHand();
		Pot*    pot = dynamic_cast<Pot*>(object);
		if (pot != NULL)
		{
			ToolTips::ForceToolTips(HELP_TEXT_TOOLTIP_AMOUNT, (float)pot->ResourceAmount);
		}
	}
	return true;
}

bool32_t Field::NetworkFriendlyEndLockedSelect(GInterfaceStatus* status)
{
	PSysGlobal::StopMultiPickup(status);
	return true;
}

bool32_t Field::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WriteInfo(type_info);
		WRITE_SAFE(file, CropsCreated);
		WRITE_SAFE(file, (uint32_t&)FoodAmount);
		file.WritePtr(town.Get());
		WRITE_SAFE(file, ProcessOffset);
		WRITE_SAFE(file, NumCrops);
		WRITE_SAFE(file, (uint32_t&)Ripeness);
		WRITE_SAFE(file, Farmers);
		WRITE_SAFE(file, (uint8_t&)field_0xe0);
		return true;
	}
	return false;
}

bool32_t Field::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadInfo((const GBaseInfo**)&type_info);
		file.ReadSafe(CropsCreated);
		file.ReadSafe((uint32_t&)FoodAmount);
		file.ReadPtr((GameThing**)&town);
		file.ReadSafe(ProcessOffset);
		file.ReadSafe(NumCrops);
		file.ReadSafe((uint32_t&)Ripeness);
		file.ReadSafe(Farmers);
		file.ReadSafe((uint8_t&)field_0xe0);
		return true;
	}
	return false;
}

uint32_t Field::GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager)
{
	if (status->GetPlayer() == villager->GetPlayer())
	{
		return IsBuilt() == true ? VILLAGER_DISCIPLE_FARMER : VILLAGER_DISCIPLE_BUILDER;
	}
	return VILLAGER_DISCIPLE_NONE;
}

bool32_t Field::CanBeDestroyedBySpell(Spell* spell)
{
	return false;
}

uint32_t Field::GetOverwriteInteractableToolTip()
{
	return HELP_TEXT_TOOLTIP_PICK_UP;
}

uint32_t Field::DestroyedByEffect(GPlayer* player, float damage)
{
	ClearCrops();
	if (fire_effect.Get() != NULL)
	{
		fire_effect.Get()->ToBeDeleted(false);
	}
	return 1;
}

void Field::ClearCrops()
{
	NumCrops = 0;
	Ripeness = 0.0f;
	FoodAmount = 0.0f;
	SetTemperature(0.0f, NULL);
}

float Field::ReduceLifeDueToBurning(float damage, GPlayer* player)
{
	RemoveFood(damage * type_info->MaxFood);
#ifdef VERSION_BW1WCI
	return GetPercentFullWithFood();
#else
	return 1.0f;
#endif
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

#ifdef VERSION_BW1WCI
MESH_LIST Field::GetMesh() const
{
	return type_info->Mesh;
}

SCRIPT_OBJECT_TYPE Field::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_FIELD;
}

HELP_TEXT Field::GetQueryFirstEnumText()
{
	return type_info->HelpStartEnum;
}

HELP_TEXT Field::GetQueryLastEnumText()
{
	return type_info->HelpEndEnum;
}

void Field::SetHeight(float height)
{
	Ripeness = height * type_info->RipeRipeness;
	FoodAmount = height * type_info->MaxFood;
}

float Field::GetHeight()
{
	return Ripeness / type_info->RipeRipeness;
}
#endif
