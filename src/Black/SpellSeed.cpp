#include "GameTimeConstants.h"
#include "ParticleConstants.h"
#include "HalfLifeConstants.h"
#include "SpellSeed.h"

#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For LH3DMesh::GetPackedMesh */

#include "Alignment.h"
#include "Game3DObject.h"
#include "MagicInfo.h"
#include "Game.h"
#include "InterfaceStatus.h"
#include "SpellSeedInfo.h"
#include "WorshipSite.h"
#include "OneOffSpellSeed.h"
#include "SpellSeedGraphic.h"
#include "Audio.h"
#include "ControlHand.h"
#include "GameInfo.h"
#include "Global.h"
#include "HelpProfile.h"
#include "Influence.h"
#include "Interface.h"
#include "JPSysInterface.h"
#include "Landscape.h"
#include "MagicEffectInfo.h"
#include "MagicFireBall.h"
#include "MagicFlockFlyingInfo.h"
#include "ParticleContainer.h"
#include "Player.h"
#include "PSysHandFX.h"
#include "Spell.h"
#include "SpellDispenser.h"
#include "SpellSystemInfo.h"
#include "ToolTips.h"
#include "WorshipTotem.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DObjectInline.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include "GJUtils.h"
#include "GameOSFile.h"
#include "MobileObjectInfo.h"
#include "Setup.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 1000 ? 0 : 12))
#endif

// BW1W120 00981fb4 BW1M119 0169a4ac
const float OneOffSpellSeedFramesPerSecond = 18.0f;
// BW1W120 00981fb8 BW1M119 0169a4b4
const float OneOffSpellSeedFrameUVSize = 0.25f;

SpellSeed::SpellSeed() : SeedInfo(NULL), Icon(), SpellLink(), Status(NULL), Creator()
{
	SetToZero();
}

SpellSeed::SpellSeed(const MapCoords& coords, WorshipSpellIcon* icon, GInterfaceStatus* status, POWER_UP_TYPE power_up,
                     float scale)
	: Object(coords, icon->seed_info.Get()), SeedInfo(NULL), Icon(), SpellLink(), Status(NULL), Creator()
{
	SetToZero();
	PowerUp = power_up;
	DurationMultiplier = scale;
	if (icon != NULL)
	{
		Icon = icon;
		SeedInfo = icon->seed_info.Get();
		Status = status;
		icon->AddSpell(this);
		Creator = icon;
	}
	SetScale(icon->GetScale() * GetSpellSeedInfo()->DrawScale);
}

SpellSeed::SpellSeed(const MapCoords& coords, const GSpellSeedInfo* info, GInterfaceStatus* status,
                     POWER_UP_TYPE power_up, float scale)
	: Object(coords, info), SeedInfo(NULL), Icon(), SpellLink(), Status(NULL), Creator()
{
	SetToZero();
	PowerUp = power_up;
	DurationMultiplier = scale;
	Icon = NULL;
	SeedInfo = info;
	Status = status;
	Creator = status->GetPlayer();
	InitialAge = 0.0f;
	InitialChants = 0.0f;
	ChantStoreCopy = 0.0f;
	ChantStore = 0.0f;
	MaxObjectsToCreate = -1;
	SetScale(GetSpellSeedInfo()->DrawScale);
}

void SpellSeed::SetToZero()
{
	PowerUp = POWER_UP_TYPE_NONE;
	SpellCast = false;
	HasAlreadyBeenLearnedFrom = false;
	SpellSeedFlags = 0;
	SpellLink = NULL;
	PSysPower = 1.0f;
	DurationMultiplier = 1.0f;
	DrawnInHand = false;
	HandFrames = 0;
	CastMagicType = MAGIC_TYPE_NONE;
	IsOneShotSpell = false;
	InitialChants = 0.0f;
	ChantStoreCopy = 0.0f;
	ChantStore = 0.0f;
	MaxObjectsToCreate = 0;
	InitialAge = 0.0f;
}

void SpellSeed::SetSpell(Spell* spell)
{
	SpellLink = spell;
	if (spell != NULL)
	{
		SpellCast = true;
	}
}

void SpellSeed::RemoveFromSpellIcon()
{
	if (Icon.Get() != NULL)
	{
		Icon->RemoveSpell(this);
	}
}

void SpellSeed::ClearSpellIconLink()
{
	RemoveFromSpellIcon();
	Icon = NULL;
}

bool32_t SpellSeed::IsThisSeedDeletedOnceCast()
{
	return GetSpellSeedInfo()->DeletedOnceCast;
}

void SpellSeed::ClearSpellLink()
{
	Spell* spell = SpellLink.Get();
	if (spell != NULL)
	{
		GMagicInfo* magicInfo = spell->GetMagicInfo();
		if (magicInfo != NULL && magicInfo->StopImmersion &&
		    GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus())
		{
			IMMERSION_EFFECT_TYPE immersion = magicInfo->ImmersionEffectType;
			GGame::g_game->MyInterface()->StopImmersion(immersion);
		}
		SpellLink = NULL;
		if (spell->SpellSeedLink.Get() == this)
		{
			spell->ClearSpellSeedLink();
			spell->CloseDown();
		}
		else
		{
			spell->CloseParticleSystem();
		}
	}
}

void SpellSeed::ToBeDeleted(bool32_t delete_now)
{
	ClearSpellIconLink();
	ClearSpellLink();
	Object::ToBeDeleted(delete_now);
}

SpellSeed* SpellSeed::Create(const MapCoords& coords, WorshipSpellIcon* icon, GInterfaceStatus* status,
                             POWER_UP_TYPE power_up, float power)
{
	SpellSeed* seed = NEW(189) SpellSeed(coords, icon, status, power_up, power);
	if (seed != NULL)
	{
		seed->CallVirtualFunctionsForCreation(coords);
	}
	return seed;
}

SpellSeed* SpellSeed::Create(const MapCoords& coords, const GSpellSeedInfo* info, GInterfaceStatus* status,
                             POWER_UP_TYPE power_up, float power)
{
	SpellSeed* seed = NEW(202) SpellSeed(coords, info, status, power_up, power);
	if (seed != NULL)
	{
		seed->CallVirtualFunctionsForCreation(coords);
	}
	return seed;
}

void SpellSeed::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Create3DObject();
	InitialiseIsFixedForMapList();
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetDetailMesh(0)), LH3DMesh::GetPackedMesh(GetDetailMesh(1)),
	                      LH3DMesh::GetPackedMesh(GetDetailMesh(2)));
	SetXYZAnglesAndScale(GetXAngle(), GetYAngle(), GetZAngle(), GetScale());
	ReplaceMeshGivenSeedType(GetSeedType(), Game3dObject, GetPlayer());
}

void SpellSeed::ReplaceMeshGivenSeedType(SPELL_SEED_TYPE type, Game3DObject* object, GPlayer* player)
{
	switch (type)
	{
	case SPELL_SEED_TYPE_FOOD:
	case SPELL_SEED_TYPE_CREATURE_SPELL_FREEZE:
	case SPELL_SEED_TYPE_CREATURE_SPELL_SMALL:
	case SPELL_SEED_TYPE_CREATURE_SPELL_BIG:
	case SPELL_SEED_TYPE_CREATURE_SPELL_WEAK:
	case SPELL_SEED_TYPE_CREATURE_SPELL_STRONG:
	case SPELL_SEED_TYPE_CREATURE_SPELL_FAT:
	case SPELL_SEED_TYPE_CREATURE_SPELL_THIN:
	case SPELL_SEED_TYPE_CREATURE_SPELL_INVISIBLE:
	case SPELL_SEED_TYPE_CREATURE_SPELL_COMPASSION:
	case SPELL_SEED_TYPE_CREATURE_SPELL_ANGRY:
	case SPELL_SEED_TYPE_CREATURE_SPELL_HUNGRY:
	case SPELL_SEED_TYPE_CREATURE_SPELL_FRIGHTENE:
	case SPELL_SEED_TYPE_CREATURE_SPELL_TIRED:
	case SPELL_SEED_TYPE_CREATURE_SPELL_ILL:
	case SPELL_SEED_TYPE_CREATURE_SPELL_THIRSTY:
	case SPELL_SEED_TYPE_CREATURE_SPELL_ITCHY:
		object->SetEnvMap(LH3DObject::ENV_MAP_TYPE_DEFAULT);
		break;
	case SPELL_SEED_TYPE_BEAM_EXPLOSION: {
		MaterialProperties props;
		props.AlphaBlend = false;
		props.Transparent = true;
		props.ApplyToMesh = true;
		props.Additive = true;
		props.cull = false;
		GJUtils::SetMaterialProperties(object->GetMesh(), props);
		object->SetNeedSorting(true);
		break;
	}
	case SPELL_SEED_TYPE_FLOCK_FLYING: {
		GMagicFlockFlyingInfo* flockInfo =
			dynamic_cast<GMagicFlockFlyingInfo*>(GMagicInfo::Infos[MAGIC_TYPE_FLOCK_FLYING]);
		if (flockInfo != NULL)
		{
			float alignment;
			if (player != NULL)
			{
				alignment = player->GetAlignment()->Value;
			}
			else
			{
				alignment = 0.0f;
			}
			LH3DMesh* mesh = LH3DMesh::GetPackedMesh(flockInfo->GetMeshFromAlignment(alignment));
			object->SetMesh(mesh, NULL, NULL);
		}
		break;
	}
	}
}

bool SpellSeed::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t SpellSeed::ValidForPlaceInHand(GInterfaceStatus* status)
{
	if ((GGame::g_game->GameFlags & GAME_FLAG_ACTIVATE_CREATURE_DESIRES) && GetPlayer()->IsNeutral())
	{
		return true;
	}
	return GetPlayer() == status->GetPlayer() && IsAvailable();
}

PARTICLE_TYPE SpellSeed::GetInHandParticleType() const
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(PowerUp)->InHandParticleType;
}

bool SpellSeed::IsG3DObjectDrawnInHand()
{
	return GetMagicInfo()->SpellSeedDrawnInHand == true;
}

bool SpellSeed::IsDrawAtGraspPos()
{
	return ((const GSpellSeedInfo*)info)->DrawAtGraspPos == true;
}

float SpellSeed::GetHoldRadius()
{
	const GSpellSeedInfo* seedInfo = (const GSpellSeedInfo*)info;
	return seedInfo->HoldRadius * GetScale();
}

float SpellSeed::GetHoldLoweringMultiplier()
{
	return ((const GSpellSeedInfo*)info)->HoldLoweringMultiplier;
}

float SpellSeed::GetHoldYRotate()
{
	return ((const GSpellSeedInfo*)info)->HoldYRotate;
}

HOLD_TYPE SpellSeed::GetHoldType()
{
	if (!DrawnInHand)
	{
		return HOLD_TYPE_MAGIC;
	}
	return ((const GSpellSeedInfo*)info)->HoldType;
}

unsigned int SpellSeed::IsInterfacePowerUpWhenInHand() const
{
	return true;
}

uint32_t SpellSeed::ApplyOnlyAfterRecSystem()
{
	return GetSpellSeedInfo()->ThrownSpell == true;
}

uint32_t SpellSeed::ValidToApplyThisToObject(GInterfaceStatus* status, Object* object)
{
	if (!DrawnInHand)
	{
		return false;
	}
	if (object->IsScriptHighlight())
	{
		return false;
	}
	return CanCast(object, status->GetPlayer());
}

uint32_t SpellSeed::ValidToApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords)
{
	if (!DrawnInHand)
	{
		return false;
	}
	return CanCast(coords, status->GetPlayer());
}

uint32_t SpellSeed::ValidForLockedApplyProcess(GInterfaceStatus* status)
{
	return IsSpellCastInHand() != false;
}

bool32_t SpellSeed::ValidToRemoveFromHand(GInterfaceStatus* status, const MapCoords& coords)
{
	return coords.IsLand() != false;
}

bool32_t SpellSeed::StoreChantsAndAgeFromSpell()
{
	Spell* spell = SpellLink.Get();
	if (spell != NULL)
	{
		InitialChants = spell->Life;
		SetChantStore(InitialChants);
		InitialAge = spell->GetAge();
		MaxObjectsToCreate = spell->GetMaxObjectsToCreate();
		ClearSpellLink();
		SpellCast = false;
		return spell->HasEnoughChantsAndLifeForRecast() != false;
	}
	InitialChants = -1.0f;
	InitialAge = 0.0f;
	MaxObjectsToCreate = -1;
	return true;
}

bool32_t SpellSeed::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	SetPowerUp(PowerUp);
	if (status == GGame::g_game->MyInterface()->status)
	{
		if (SpellLink.Get() != NULL)
		{
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_13);
		}
		else
		{
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_12);
		}
	}
	if (!StoreChantsAndAgeFromSpell() || (SpellSeedFlags & SPELL_SEED_FLAG_DELETE_ON_PLACE_IN_HAND))
	{
		ToBeDeleted(false);
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	status->SetLastSpellGained(GetSeedType());
	SpellSeedFlags &= ~SPELL_SEED_FLAG_IN_SPELL_ICON_LIST;
	CastMagicType = MAGIC_TYPE_NONE;
	SpellCast = false;
	HandFrames = 0;
	DrawnInHand = true;
	ClearSpellLink();
	if (Icon.Get() != NULL)
	{
		SpellSeedFlags &= ~SPELL_SEED_FLAG_IN_SPELL_ICON_LIST;
		ClearSpellLink();
	}
	if (status == GGame::g_game->MyInterface()->status)
	{
		GJPSysInterface::LoadFileData(GetMagicInfo()->ParticleType);
		TRIBE_TYPE tribe = GetTribalPowerTribe();
		if (tribe != TRIBE_TYPE_NONE)
		{
			((PHandFX*)GGame::g_game->MyInterface()->GetRenderHand()->HandFx)->StartTribalPowerRing(tribe);
		}
	}
	return true;
}

bool32_t SpellSeed::InterfaceSetOutMagicHand(GInterfaceStatus* status)
{
	status->SetLastSpellGained(GetSeedType());
	if (Icon.Get() != NULL)
	{
		Icon->CancelCharge(status);
	}
	if (status == GGame::g_game->MyInterface()->status)
	{
		CHand* hand = GGame::g_game->MyInterface()->GetRenderHand();
		hand->SpellInHandStop();
		((PHandFX*)hand->HandFx)->SetPULevel(0, false);
		((PHandFX*)hand->HandFx)->StopTribalPowerRing();
	}
	return true;
}

uint32_t SpellSeed::ApplyToWorshipSite(WorshipSite* site)
{
	site->ChantStore += ChantStore;
	SetChantStore(0.0f);
	ToBeDeleted(false);
	return GAME_RETURNS_RESOURCE_TAKEN;
}

WorshipSite* SpellSeed::GetWorshipSite()
{
	if (Icon.Get() != NULL)
	{
		return Icon->GetWorshipSite();
	}
	return NULL;
}

bool32_t SpellSeed::ValidToApplyToMagicFireBall(GPlayer* player, Object* object) const
{
	return GetSeedType() == SPELL_SEED_TYPE_FIRE && object->IsMagicFireBall() != NULL;
}

bool32_t SpellSeed::ValidToApplyToWorshipSite(GPlayer* player, Object* object) const
{
	if (object->IsSpellSeedReturnPoint())
	{
		WorshipSite*  site;
		WorshipTotem* totem = dynamic_cast<WorshipTotem*>(object);
		if (totem != NULL)
		{
			site = totem->Site.Get();
		}
		else
		{
			SpellIcon* icon = dynamic_cast<SpellIcon*>(object);
			if (icon == NULL)
			{
				return false;
			}
			site = icon->GetWorshipSite();
		}
		if (site != NULL && site->GetSpellIconFromSpellSeedInfo(GetSpellSeedInfo()) != NULL)
		{
			return true;
		}
	}
	return false;
}

bool32_t SpellSeed::ApplyToMagicFireBall(GPlayer* player, Object* object)
{
	if (!ValidToApplyToMagicFireBall(player, object))
	{
		return false;
	}
	MagicFireBall* fireBall = dynamic_cast<MagicFireBall*>(object);
	return fireBall->DeleteAndPutIntoSpellSeed(this) != false;
}

uint32_t SpellSeed::ApplyToWorshipSite(GPlayer* player, Object* object)
{
	if (ValidToApplyToWorshipSite(player, object))
	{
		WorshipTotem* totem = dynamic_cast<WorshipTotem*>(object);
		if (totem != NULL)
		{
			if (totem->Site.Get() != NULL)
			{
				return ApplyToWorshipSite(totem->Site.Get());
			}
		}
		else
		{
			SpellIcon* icon = dynamic_cast<SpellIcon*>(object);
			if (icon != NULL)
			{
				bool         different = icon->seed_info.Get() != GetSpellSeedInfo();
				WorshipSite* site = icon->GetWorshipSite();
				if (site != NULL)
				{
					site->ChantStore += ChantStore;
				}
				SetChantStore(0.0f);
				ToBeDeleted(false);
				GInterfaceStatus* status = GetInterfaceStatus();
				status->ValidateHands();
				WorshipSpellIcon* worshipIcon = icon->GetWorshipSpellIcon();
				if (different && icon->GetPlayer() == GetPlayer() && worshipIcon != NULL &&
				    worshipIcon->ValidForPutFullyChargedPowerUpSeedInHand(status) == true)
				{
					worshipIcon->PutFullyChargedPowerUpSeedInHand(status);
				}
				return GAME_RETURNS_RESOURCE_TAKEN;
			}
		}
	}
	return GAME_RETURNS_NONE;
}

bool32_t SpellSeed::ValidToApplyToSpellDispenser(GPlayer* player, Object* object) const
{
	if (CastMagicType == MAGIC_TYPE_NONE && object->IsSpellDispenser())
	{
		return true;
	}
	return false;
}

bool32_t SpellSeed::ApplyToSpellDispenser(GPlayer* player, Object* object)
{
	if (!object->IsSpellDispenser())
	{
		return false;
	}
	MapCoords     pos = ((SpellDispenser*)object)->GetOneOffSpellSeedCreatePos();
	POWER_UP_TYPE powerUp = PowerUp;
	OneOffSpellSeed::Create(pos, GetSeedType(), powerUp, 1.0f);
	SetChantStore(0.0f);
	ToBeDeleted(false);
	GParticleContainer::CreateSpotVisual(pos, SPOT_VISUAL_OBJECT_APPEAR, 1.0f, NULL);
	return true;
}

uint32_t SpellSeed::ApplyThisToObject(GInterfaceStatus* status, Object* object, GestureSystemPacketData* packet)
{
	Spell*   spell = NULL;
	uint32_t result = CanCast(object, status->GetPlayer());
	if (!result)
	{
		return result;
	}
	if (object->IsSpellDispenser())
	{
		return ApplyToSpellDispenser(status->GetPlayer(), object);
	}
	if (ValidToApplyToWorshipSite(status->GetPlayer(), object))
	{
		return ApplyToWorshipSite(status->GetPlayer(), object);
	}
	if (ValidToApplyToMagicFireBall(status->GetPlayer(), object))
	{
		return ApplyToMagicFireBall(status->GetPlayer(), object);
	}
	result = Cast(object, &spell, packet);
	if (result)
	{
		if (spell != NULL && IsSpellKeptInHand())
		{
			return true;
		}
		GParticleContainer::CreateSpotVisual(object->Pos, SPOT_VISUAL_SPELL_SUCCEED_CAST, 1.0f, spell);
		result = GAME_RETURNS_REMOVE_FROM_HAND;
	}
	return result;
}

uint32_t SpellSeed::ApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords,
                                        GestureSystemPacketData* packet)
{
	Spell* spell = NULL;
	if (CanCast(coords, status->GetPlayer()) && Cast(coords, &spell, packet))
	{
		if (spell != NULL && IsSpellKeptInHand())
		{
			return true;
		}
		GParticleContainer::CreateSpotVisual(spell->Pos, SPOT_VISUAL_SPELL_SUCCEED_CAST, 1.0f, spell);
		return GAME_RETURNS_REMOVE_FROM_HAND;
	}
	return GAME_RETURNS_NONE;
}

uint32_t SpellSeed::ApplyUnlockProcess(GInterfaceStatus* status)
{
	if (IsThisSeedDeletedOnceCast())
	{
		ToBeDeleted(false);
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	if (!StoreChantsAndAgeFromSpell())
	{
		ToBeDeleted(false);
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	return true;
}

uint32_t SpellSeed::RemoveFromHand(GInterfaceStatus* status, const MapCoords& coords)
{
	WorshipSite* site = coords.FindWorshipSite();
	if (site != NULL)
	{
		return ApplyToWorshipSite(site);
	}
	return GAME_RETURNS_PLACE_ON_MAP;
}

void SpellSeed::InsertMapObject() {}

void SpellSeed::RemoveMapObject() {}

bool32_t SpellSeed::IsEffectReceiver(EffectValues* values)
{
	return false;
}

float SpellSeed::ApplyEffect(EffectValues& values)
{
	return 0.0f;
}

bool32_t SpellSeed::ProcessFromSpell()
{
	if (IsDrawFromSpell())
	{
		GPlayer* player = GetPlayer();
		if (Influence::CalculatePlayerInfluence(Pos, player, 0, INFL_CALC_TYPE_DEFAULT, true) <= 0.0f &&
		    SpellLink.Get() != NULL && !SpellLink->ClosedDown)
		{
			SpellLink->CloseDown();
		}
	}
	return true;
}

bool SpellSeed::IsDrawFromSpell()
{
	return !IsObjectInMap() && !IsSpellCastInHand() && !IsSpellKeptInHand() && GetSpellSeedInfo()->DrawFromSpell &&
	       (SpellLink.Get() == NULL || !SpellLink->ClosedDown) && Icon.Get() != NULL;
}

void SpellSeed::DrawFromSpell()
{
	if (IsDrawFromSpell() && SpellLink.Get() != NULL)
	{
		MapCoords pos = Pos;
		pos.SetAltitude(Pos.GetAltitudeOfHighestObjectExcluding(this, true));
		SpellLink->AdjustSpellSeedPos(&pos);
		Game3DObject* object = Game3dObject;
		LHPoint       point;
		GLandscape::ConvertAbsoluteMapCoordToLandscapePoint(pos, point);
		point.y += LH3DIsland::GetAltitudeAndSetColorSpecular(pos, (unsigned long*)&object->color,
		                                                      (unsigned long*)&object->specular);
		object->LH3DObject::SetPosition(point, 0.0f, 1.0f);
		object->AddForDrawing(this);
	}
}

GSpellSeedInfo* SpellSeed::GetSpellSeedInfo() const
{
	return (GSpellSeedInfo*)SeedInfo;
}

GMagicInfo* SpellSeed::GetMagicInfo() const
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(PowerUp);
}

GameThing* SpellSeed::GetCreator() const
{
	return Creator.Get();
}

bool32_t SpellSeed::CanCastAtPosition(const MapCoords& coords) const
{
	return GetMagicInfo()->IsCastRuleOKAtPos(coords, GetPlayer()) != false;
}

bool32_t SpellSeed::CanCast(const MapCoords& coords, GPlayer* player) const
{
	bool32_t result = false;
	if (CanCastAtPosition(coords))
	{
		result = GetMagicInfo()->CanCast(coords, GetCreator());
	}
	return result;
}

bool32_t SpellSeed::CanCast(Object* object, GPlayer* player) const
{
	bool32_t result = false;
#ifdef VERSION_BW1WCI
	if (object->IsImmuneToSpells())
	{
		return false;
	}
#endif
	if (object->GetPlayer() == player && object->IsSpellSeedReturnPoint())
	{
		if (object->IsSpellDispenser())
		{
			return ValidToApplyToSpellDispenser(player, object) != false;
		}
		return ValidToApplyToWorshipSite(player, object) != false;
	}
	if (object->IsMagicFireBall() != NULL)
	{
		return ValidToApplyToMagicFireBall(player, object) != false;
	}
#ifdef VERSION_BW1WCI
	if (GetMagicInfo()->AsMagicCreatureSpellInfo() != NULL && SpellCast)
	{
		return false;
	}
#endif
	if (GetSpellSeedInfo()->CastOnObject && CanCastAtPosition(object->Pos))
	{
		result = GetMagicInfo()->CanCast(object, GetCreator());
	}
	return result;
}

void SpellSeed::DoPostCastThings(const MapCoords& coords, Spell* spell)
{
	TRIBE_TYPE tribe = GetTribalPowerTribe();
	if (tribe != TRIBE_TYPE_NONE)
	{
		if (GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus())
		{
			((PHandFX*)GGame::g_game->MyInterface()->GetRenderHand()->HandFx)->ReleaseOrCreateTribalPowerRing(tribe);
		}
		else
		{
			LHPoint point;
			GLandscape::ConvertAbsoluteMapCoordToLandscapePoint(coords, point);
			PSysHandFX::CreateTribalPowerColumn(tribe, point, GetPlayer()->GetPlayerColour());
		}
		GGlobal::Global.audio->PlaySoundEffect(NULL, SPELL_DIALOGUE_SAMPLE_TRIBEPOWER_01 + tribe,
		                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
		                                       AUDIO_SFX_BANK_TYPE_SPELL_DIALOG);
	}
	if (Icon.Get() != NULL)
	{
		Icon->CancelCharge(GetInterfaceStatus());
	}
	if (spell != NULL)
	{
		spell->SetInterfaceCasting(GetInterfaceStatus());
		CastMagicType = spell->magic_type;
		if (InitialChants >= 0.0f)
		{
			spell->SetInitialChants(InitialChants);
			spell->SetInitialAge(InitialAge);
		}
		SetChantStore(0.0f);
		if (spell->GetMagicInfo()->AsMagicCreatureSpellInfo() != NULL)
		{
			if (GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus())
			{
				GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_10);
			}
		}
		else
		{
			if (GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus())
			{
				GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_9);
			}
		}
		if (!IsSpellCastInHand())
		{
			Pos = spell->SpellCastPos;
		}
		if (spell->SpellSeedLink.Get() == NULL)
		{
			spell->SpellSeedLink = this;
		}
		SetSpell(spell);
		IMMERSION_EFFECT_TYPE immersion = spell->GetMagicInfo()->ImmersionEffectType;
		GetInterfaceStatus()->GetInterface()->StartImmersion(immersion, IMM_EFFECT_DONT_CHANGE);
	}
}

void SpellSeed::DoPreCastThings(const GMagicInfo* info, PSysProcessInfo* process_info, SpellCastData* cast_data)
{
	SpellSeedFlags &= ~SPELL_SEED_FLAG_IN_SPELL_ICON_LIST;
	ClearSpellLink();
	if (Icon.Get() != NULL)
	{
		SpellSeedFlags &= ~SPELL_SEED_FLAG_IN_SPELL_ICON_LIST;
		ClearSpellLink();
	}
	GInterfaceStatus* status = GetInterfaceStatus();
	status->UpdateSpellInfo(NULL, process_info);
	HandPhysicsInfo& physics = status->GetHandPhysics();
	process_info->GesturePosition = physics.HandPos;
	process_info->HandVelocity = physics.ThrowVelocity;
	process_info->GestureAngularVelocity = physics.ThrowAngularVelocity.y;
	cast_data->Duration = info->GetTimerWhenPlayerCasting() * DurationMultiplier;
	cast_data->Life = info->GetMagicEffectInfo()->Life * DurationMultiplier;
	if (info->SpellSeedType == SPELL_SEED_TYPE_FIRE)
	{
		cast_data->Radius = 1.0f;
	}
}

bool32_t SpellSeed::Cast(const MapCoords& coords, Spell** spell, GestureSystemPacketData* packet)
{
	bool32_t          result = true;
	Spell*            link = SpellLink.Get();
	const GMagicInfo* info = CastMagicType != MAGIC_TYPE_NONE ? GMagicInfo::Infos[CastMagicType] : GetMagicInfo();
	if (link == NULL && SpellCast == true)
	{
		result = false;
	}
	else if (link == NULL || !IsSpellCastInHand())
	{
		PSysProcessInfo processInfo;
		SpellCastData   castData(packet, MaxObjectsToCreate);
		DoPreCastThings(info, &processInfo, &castData);
		result = info->Cast(coords, GetCreator(), &castData, &link, processInfo);
		if (result)
		{
			DoPostCastThings(coords, link);
		}
	}
	*spell = link;
	return result;
}

bool32_t SpellSeed::Cast(Object* object, Spell** spell, GestureSystemPacketData* packet)
{
	bool32_t          result = true;
	Spell*            link = SpellLink.Get();
	const GMagicInfo* info = CastMagicType != MAGIC_TYPE_NONE ? GMagicInfo::Infos[CastMagicType] : GetMagicInfo();
	if (link == NULL && SpellCast == true)
	{
		result = false;
	}
	else if (link == NULL || !IsSpellCastInHand())
	{
		PSysProcessInfo processInfo;
		SpellCastData   castData(packet, MaxObjectsToCreate);
		DoPreCastThings(info, &processInfo, &castData);
		result = info->Cast(object, GetCreator(), &castData, &link, processInfo);
		if (result)
		{
			DoPostCastThings(object->Pos, link);
		}
	}
	*spell = link;
	return result;
}

GPlayer* SpellSeed::GetPlayer() const
{
	if (Status != NULL)
	{
		return Status->GetPlayer();
	}
	return NULL;
}

GInterfaceStatus* SpellSeed::GetInterfaceStatus()
{
	return Status;
}

bool32_t SpellSeed::IsSpellCastInHand() const
{
	return GetSpellSeedInfo()->ThrownSpell == false;
}

bool32_t SpellSeed::IsSpellKeptInHand() const
{
	return GetSpellSeedInfo()->SpellKeptInHand;
}

MESH_LIST SpellSeed::GetMesh() const
{
	return GetSpellSeedInfo()->Mesh;
}

float SpellSeed::GetChantNeededForSpellSeed(POWER_UP_TYPE power_up)
{
	float store = ChantStore;
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(power_up)->GetChantsRequiredToCreate() - store;
}

float SpellSeed::GetChantRequiredForSpellSeed(POWER_UP_TYPE power_up)
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(power_up)->GetChantsRequiredToCreate();
}

float SpellSeed::GetPower() const
{
	float store = ChantStore;
	float power = store / GetSpellSeedInfo()->GetMagicInfoFromPULevel(PowerUp)->GetChantsRequiredToCreate();
	if (1.0f < power)
	{
		power = 1.0f;
	}
	return power;
}

float SpellSeed::GetPSysPower() const
{
	return PSysPower;
}

void SpellSeed::SetWaitBeforeActive(bool wait)
{
	if (wait)
	{
		HandFrames = 0;
		DrawnInHand = false;
	}
	else
	{
		DrawnInHand = true;
	}
}

uint32_t SpellSeed::ProcessInHand()
{
	if (HandFrames == 0 && GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus() &&
	    IsInterfacePowerUpWhenInHand())
	{
		GetInterfaceStatus()->GetInterface()->StartPowerUpSystem();
	}
	HandFrames++;
	if (!DrawnInHand && (float)HandFrames * GGameInfo::Info.MillisecondsPerGameTurn * 0.001f >
	                        GSpellSystemInfo::GetInfo()->SeedWaitBeforeActiveTime)
	{
		DrawnInHand = true;
		if (GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus())
		{
			GetInterfaceStatus()->GetInterface()->InterfaceActionForceToNormal();
		}
	}
	if (SpellLink.Get() != NULL && SpellLink->ClosedDown)
	{
		ToBeDeleted(false);
	}
	return Object::ProcessInHand();
}

float SpellSeed::AddToChantStore(float amount)
{
	return SetChantStore(GetChantStore() + amount);
}

float SpellSeed::SetChantStore(float amount)
{
	ChantStore = amount;
	ChantStoreCopy = amount;
	return amount;
}

SPELL_SEED_TYPE SpellSeed::GetSeedType() const
{
	return GSpellSeedInfo::GetTypeFromInfo(GetSpellSeedInfo());
}

uint32_t SpellSeed::ApplyToWorshipSite()
{
	WorshipSpellIcon* icon = Icon.Get();
	if (icon != NULL && icon->GetWorshipSite() != NULL)
	{
		return ApplyToWorshipSite(icon->GetWorshipSite());
	}
	ToBeDeleted(false);
	return GAME_RETURNS_RESOURCE_TAKEN;
}

GESTURE_TYPE SpellSeed::GetCastGesture() const
{
	return GetSpellSeedInfo()->CastGesture;
}

TRIBE_TYPE SpellSeed::GetTribalPowerTribe() const
{
	return GetMagicInfo()->GetMagicEffectInfo()->GetTribalPowerTribe(GetPlayer());
}

bool32_t SpellSeed::GestureWillCast(uint8_t gesture) const
{
	if (GetCastGesture() != GESTURE_TYPE_NONE)
	{
		return gesture == GetCastGesture();
	}
	return true;
}

void SpellSeed::SetPowerUp(POWER_UP_TYPE power_up)
{
	bool lower = power_up < PowerUp;
	PowerUp = power_up;
	float        chants = -GetChantNeededForSpellSeed(power_up);
	WorshipSite* site = GetWorshipSite();
	if (chants > 0.0f && site != NULL)
	{
		site->AddToChantStore(chants);
		SetChantStore(ChantStore - chants);
	}
	if (GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus())
	{
		ToolTips::ForceToolTips(GetMagicInfo()->GetMagicEffectInfo()->ToolTip, 0.0f);
		CHand* hand = GetPlayer()->GetRenderHand();
		hand->SpellInHandStart(this);
		((PHandFX*)hand->HandFx)->SetPULevel(PowerUp + 1, true);
		if (!lower)
		{
			((PHandFX*)hand->HandFx)->AddSpellToHandVisuals(false);
		}
		GJPSysInterface::LoadFileData(GetSpellSeedInfo()->GetMagicInfoFromPULevel(power_up)->ParticleType);
		PlayPowerUpSound(PowerUp);
	}
}

void SpellSeed::PlayPowerUpSound(POWER_UP_TYPE power_up)
{
	uint32_t sample;
	switch (power_up)
	{
	case POWER_UP_TYPE_NONE:
		sample = 0;
		break;
	case POWER_UP_TYPE_ONE:
		sample = SPELL_DIALOGUE_SAMPLE_ANNOUNCER_VOICE_POWERUP_01;
		break;
	case POWER_UP_TYPE_TWO:
		sample = SPELL_DIALOGUE_SAMPLE_ANNOUNCER_VOICE_POWERUP_02;
		break;
	case POWER_UP_TYPE_THREE:
		sample = SPELL_DIALOGUE_SAMPLE_ANNOUNCER_VOICE_POWERUP_03;
		break;
	default:
		sample = 0;
		break;
	}
	if (sample != 0)
	{
		GGlobal::Global.audio->PlaySoundEffect(NULL, sample, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
		                                       AUDIO_SFX_BANK_TYPE_SPELL_DIALOG);
	}
}

SCRIPT_OBJECT_TYPE SpellSeed::GetScriptObjectType()
{
	return IsOneShotSpell ? SCRIPT_OBJECT_TYPE_ONE_SHOT_SPELL : SCRIPT_OBJECT_TYPE_SPELL_SEED;
}

bool32_t SpellSeed::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WriteIt(PowerUp);
		file.WriteIt(SpellSeedFlags);
		file.WriteInfo(SeedInfo);
		file.WritePtr(Icon.Get());
		file.WritePtr(Creator.Get());
		file.WritePtr(SpellLink.Get());
		file.WritePtr(Status);
		file.WriteIt(SpellCast);
		file.WriteIt(HasAlreadyBeenLearnedFrom);
		file.WriteIt(ChantStore);
		file.WriteIt(ChantStoreCopy);
		file.WriteIt(InitialChants);
		file.WriteIt(InitialAge);
		file.WriteIt(MaxObjectsToCreate);
		file.WriteIt(PSysPower);
		file.WriteIt(DurationMultiplier);
		file.WriteIt(DrawnInHand);
		file.WriteIt(HandFrames);
		file.WriteIt(CastMagicType);
		file.WriteIt(IsOneShotSpell);
		return true;
	}
	return false;
}

bool32_t SpellSeed::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadIt(PowerUp);
		file.ReadIt(SpellSeedFlags);
		file.ReadInfo((const GBaseInfo**)&SeedInfo);
		file.ReadPtr((GameThing**)&Icon);
		file.ReadPtr((GameThing**)&Creator);
		file.ReadPtr((GameThing**)&SpellLink);
		file.ReadPtr((GameThing**)&Status);
		file.ReadIt(SpellCast);
		file.ReadIt(HasAlreadyBeenLearnedFrom);
		file.ReadIt(ChantStore);
		file.ReadIt(ChantStoreCopy);
		file.ReadIt(InitialChants);
		file.ReadIt(InitialAge);
		file.ReadIt(MaxObjectsToCreate);
		file.ReadIt(PSysPower);
		file.ReadIt(DurationMultiplier);
		file.ReadIt(DrawnInHand);
		file.ReadIt(HandFrames);
		file.ReadIt(CastMagicType);
		file.ReadIt(IsOneShotSpell);
		return true;
	}
	return false;
}

IMMERSION_EFFECT_TYPE SpellSeed::GetInHandImmersionTexture()
{
	return GetMagicInfo()->MagicType == MAGIC_TYPE_FIREBALL ? IMMERSION_EFFECT_TYPE_BURNING
	                                                        : IMMERSION_EFFECT_TYPE_NONE;
}

OneOffSpellSeed* OneOffSpellSeed::Create(const MapCoords& coords, SPELL_SEED_TYPE type, POWER_UP_TYPE power_up,
                                         float scale)
{
	if (type > SPELL_SEED_TYPE_NONE && type < SPELL_SEED_TYPE_LAST)
	{
		OneOffSpellSeed* seed = NEW(1516) OneOffSpellSeed(MapCoords(coords), type, power_up, scale, NULL, 0.0f, 1.0f);
		if (seed != NULL)
		{
			seed->CallVirtualFunctionsForCreation(MapCoords(coords));
		}
		return seed;
	}
	return NULL;
}

OneOffSpellSeed::OneOffSpellSeed(const MapCoords& coords, SPELL_SEED_TYPE type, POWER_UP_TYPE power_up,
                                 float duration_multiplier, Object* parent, float y_angle, float scale)
	: MobileObject(coords, &GMobileObjectInfo::GetInfo()[MOBILE_OBJECT_INFO_ONEOFF_SPELLSEED], parent, y_angle, scale)
{
	SetToZero();
	SeedType = type;
	DurationMultiplier = duration_multiplier;
	PowerUp = power_up;
}

void OneOffSpellSeed::SetToZero()
{
	FramePhase = 0.0f;
	DurationMultiplier = 1.0f;
	SeedType = SPELL_SEED_TYPE_NONE;
	PowerUp = POWER_UP_TYPE_NONE;
}

void OneOffSpellSeed::ToBeDeleted(bool32_t delete_now)
{
	if (Graphic.Get() != NULL)
	{
		Graphic->ToBeDeleted(false);
		Graphic = NULL;
	}
	MobileObject::ToBeDeleted(false);
}

void OneOffSpellSeed::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileObject::CallVirtualFunctionsForCreation(coords);
	MaterialProperties props;
	props.Transparent = true;
	props.Additive = true;
	props.AlphaBlend = true;
	props.cull = false;
	props.ApplyToMesh = true;
	Game3dObject->SetMesh(GJUtils::GetSharedMesh(ONE_OFF_SPELL_SEED_MESH_PATH, props), NULL, NULL);
	Game3dObject->SetNeedSorting(true);
	Game3dObject->SetCastDynamicShadow(false);
	Game3dObject->SetShadowOnTexture(false);
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		Graphic = SpellSeedGraphic::Create(coords, SeedType, GGame::g_game->GetNeutralPlayer(), 1.0f, PowerUp);
		if (Graphic.Get() != NULL)
		{
			Graphic->SetAutoUpdate(false);
		}
	}
}

bool32_t OneOffSpellSeed::IsEffectReceiver(EffectValues* values)
{
	return false;
}

bool32_t OneOffSpellSeed::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	status->GetPlayer()->SetMagicTypeEverBeenEnabled(
		GSpellSeedInfo::GetInfo()[SeedType].GetMagicTypeFromPULevel(PowerUp));
	return true;
}

void OneOffSpellSeed::UpdateFrame()
{
	FramePhase = fmod(FramePhase + (int)LH3DTech::g_game_time_inc * OneOffSpellSeedFramesPerSecond * 0.001f,
	                  ONE_OFF_SPELL_SEED_NUM_FRAMES);
	int frame = (int)FramePhase;
	Game3dObject->SetAnimatedUV(frame % ONE_OFF_SPELL_SEED_FRAMES_PER_ROW * OneOffSpellSeedFrameUVSize,
	                            frame / ONE_OFF_SPELL_SEED_FRAMES_PER_ROW * OneOffSpellSeedFrameUVSize);
}

const GSpellSeedInfo* OneOffSpellSeed::GetSeedInfo() const
{
	return &GSpellSeedInfo::Infos[SeedType];
}

GMagicInfo* OneOffSpellSeed::GetMagicInfo() const
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(PowerUp);
}

uint32_t OneOffSpellSeed::InterfaceValidToTap(GInterfaceStatus* status)
{
	return true;
}

uint32_t OneOffSpellSeed::InterfaceTap(GInterfaceStatus* status)
{
	SPELL_SEED_TYPE type = SeedType;
	if (CreateSpellIntoHand(status, type, PowerUp, DurationMultiplier) != NULL)
	{
		status->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_ONE_SHOT_SPELL_POP, IMM_EFFECT_DONT_CHANGE);
		LHPoint              pos = status->GetHandPos();
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.SampleNumber = LH_SAMPLE_G_SPELLBUBBLEPOP_04;
		options.AttachedObject = this;
		options.Positional = true;
		options.XPos = pos.x;
		options.YPos = pos.y;
		options.ZPos = pos.z;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
		ToBeDeleted(false);
		return 3;
	}
	return false;
}

OneOffSpellSeed* OneOffSpellSeed::CreateSpellIntoHand(GInterfaceStatus* status, SPELL_SEED_TYPE type,
                                                      POWER_UP_TYPE power_up, float scale)
{
	if (status->IsHandReadyForObject())
	{
		WorshipSpellIcon* icon = status->GetPlayer()->FindBestSpellIconForSpellSeed(status, type);
		MapCoords         coords;
		GLandscape::ConvertLandscapePointToMapCoord(status->ReportedHandPos, coords);
		SpellSeed* seed;
		if (icon != NULL)
		{
			seed = SpellSeed::Create(coords, icon, status, power_up, scale);
		}
		else
		{
			seed = SpellSeed::Create(coords, &GSpellSeedInfo::GetInfo()[type], status, power_up, scale);
		}
		if (seed != NULL)
		{
			status->GetPlayer()->SetMagicTypeEverBeenEnabled(
				GSpellSeedInfo::GetInfo()[type].GetMagicTypeFromPULevel(power_up));
			seed->IsOneShotSpell = true;
			seed->AddToChantStore(seed->GetChantNeededForSpellSeed(power_up));
			status->PlaceObjectInMagicHand(seed);
			seed->SetWaitBeforeActive(false);
		}
		return (OneOffSpellSeed*)seed;
	}
	return NULL;
}

void OneOffSpellSeed::GetSpellGraphicPos(LHMatrix* matrix, float* scale)
{
	matrix->Set(Game3dObject->matrix);
	Game3dObject->matrix.TransformPoint(matrix->GetPos(), Game3dObject->GetMesh()->GetBoundingBox().centre);
	*scale = Game3dObject->scale * 0.6f;
}

MESH_LIST OneOffSpellSeed::GetMesh() const
{
	return MSH_DUMMY;
}

PHYSICS_CONSTANTS_TYPE OneOffSpellSeed::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_ONE_OFF_SPELL;
}

bool32_t OneOffSpellSeed::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WriteSafe((uint32_t&)PowerUp);
		file.WriteSafe((uint32_t&)SeedType);
		file.WriteSafe((uint32_t&)DurationMultiplier);
		return true;
	}
	return false;
}

bool32_t OneOffSpellSeed::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadSafe((uint32_t&)PowerUp);
		file.ReadSafe((uint32_t&)SeedType);
		file.ReadSafe((uint32_t&)DurationMultiplier);
		return true;
	}
	return false;
}

bool32_t OneOffSpellSeed::IsOneOffSpellAggressive(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->OneOffSpellIsAggressive;
}

bool32_t OneOffSpellSeed::IsOneOffSpellCompassionate(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->OneOffSpellIsCompassionate;
}

bool32_t OneOffSpellSeed::IsOneOffSpellPlayful(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->OneOffSpellIsPlayful;
}

bool32_t OneOffSpellSeed::IsOneOffSpellToRestoreHealth(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->OneOffSpellIsToRestoreHealth;
}

uint32_t OneOffSpellSeed::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	const bool32_t shouldSave = CheckAndSetSaved();
	if (shouldSave)
	{
		char commandText[200];
		char coordText[100];

		MapCoords relativePos = (origin != NULL) ? (Pos - *origin) : Pos;
		sprintf(commandText, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_ONE_SHOT_SPELL_PU),
		        relativePos.ConvertToText(coordText), GetMagicInfo()->GetMagicInfoText());
		GSetup::WriteToFile(this, file, commandText, strlen(commandText));
	}
	return shouldSave;
}

uint32_t OneOffSpellSeed::GetOverwritePickUpToolTip()
{
	GMagicInfo* magicInfo = GetMagicInfo();
	if (magicInfo != NULL)
	{
		return magicInfo->GetMagicEffectInfo()->ToolTip;
	}
	return GSpellSeedInfo::GetInfo()[SeedType].PickUpToolTip;
}

uint32_t OneOffSpellSeed::GetOverwriteTapToolTip()
{
	return HELP_TEXT_TOOLTIP_133;
}

HELP_TEXT OneOffSpellSeed::GetQueryFirstEnumText()
{
	HELP_TEXT text = GetSeedInfo()->HelpStartEnum;
	if (text == HELP_TEXT_NONE)
	{
		return Object::GetQueryFirstEnumText();
	}
	return text;
}

HELP_TEXT OneOffSpellSeed::GetQueryLastEnumText()
{
	HELP_TEXT text = GetSeedInfo()->HelpEndEnum;
	if (text == HELP_TEXT_NONE)
	{
		return Object::GetQueryLastEnumText();
	}
	return text;
}

#ifdef VERSION_BW1WCI
SCRIPT_OBJECT_TYPE OneOffSpellSeed::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_ONE_SHOT_SPELL;
}
#endif

uint32_t SpellSeed::ThrowObjectFromHand(GInterfaceStatus* status, bool32_t dont_replant)
{
	if (dont_replant && ApplyToWorshipSite() == GAME_RETURNS_RESOURCE_TAKEN)
	{
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	return Object::ThrowObjectFromHand(status, dont_replant);
}
