#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "ZeroPointConstants.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */
#include "HalfLifeConstants.h"
#include "MapShieldInfo.h"
#include "SpellShield.h"

#include <math.h>

#include <Lionhead/LH3DLib/development/LH3DMath.h>

#include "Creature.h"
#include "EffectValues.h"
#include "GJUtils.h"
#include "Game3DObject.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "Influence.h"
#include "JPSysInterface.h"
#include "Landscape.h"
#include "MagicShield.h"
#include "MagicHealInfo.h"
#include "MagicShieldInfo.h"
#include "MagicStormAndTornadoInfo.h"
#include "MapCoords.h"
#include "PhysicalShield.h"
#include "PhysicsObject.h"
#include "PhysicsConstantsType.h" /* For PHYSICS_CONSTANTS_TYPE_SPELL_SHIELD */
#include "PSysProcessInfo.h"
#include "Reaction.h"
#include "SpellEventInfo.h"
#include "SpellHeal.h"
#include "SpellStormAndTornado.h"
#include "Town.h"
#include "Utils.h"
#include "Villager.h"

const float MagicShieldScalePerRadius = 0.017f;
const float PhysicalShieldMaxAngularVelocity = 3.0f;
const float PhysicalShieldAngularVelocityScale = 1.0f;
const float PhysicalShieldFadeInTime = 0.5f;
const float PhysicalShieldSpinDownTime = 6.0f;
const float PhysicalShieldGrowTime = 1.5f;
const float PhysicalShieldDyingDuration = 1.5f;
const float PhysicalShieldSpinSpeed = 0.15f;
const float PhysicalShieldBobSpeed = 1.3f;
const float PhysicalShieldConstant9 = 0.0f;

LHListHead<SpellShield> SpellShield::Shields;

void SpellShield::SetToZero()
{
	next = Shields.head;
	Shields.count++;
	Shields.head = this;
	StruckReaction = NULL;
	ShieldReaction = NULL;
	NearestTown = NULL;
}

SpellShield::SpellShield()
{
	SetToZero();
}

SpellShield* SpellShield::IsSpellShield()
{
	return this;
}

float SpellShield::Get2DRadius()
{
	return GetSpellMagnitude();
}

float SpellShield::GetRadius()
{
	return Get2DRadius();
}

uint32_t SpellShield::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_SHIELD;
}

char* SpellShield::GetDebugText()
{
	return "SpellShield:";
}

SpellShield::SpellShield(MAGIC_TYPE type, GameThing* creator) : SpellWithObjects(type, creator)
{
	SetToZero();
}

void SpellShield::ToBeDeleted(bool32_t delete_now)
{
	Shields.Remove(this);
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	ShieldReaction = NULL;
	SpellWithObjects::ToBeDeleted(delete_now);
	InfluenceRings.ToBeDeletedAll();
}

bool32_t SpellShield::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* data,
                                  const PSysProcessInfo& info)
{
	GMagicShieldInfo* magicInfo = GetMagicInfo();
	float             radius = data->Radius;
	radius = min(radius, magicInfo->MaxRadius);
	radius = max(radius, magicInfo->MinRadius);
	data->Radius = radius;
	bool32_t result = Spell::InitWithPos(creator, pos, data, info);
	ShieldReaction = Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_SHIELD, GetPlayer(), false);
	ShieldReaction->Radius = radius + SHIELD_REACTION_EXTRA_RADIUS;
	radius = GetSpellMagnitude();
	NearestTown = pos.GetNearestTown(SHIELD_NEAREST_TOWN_DISTANCE);
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		if (player != GetPlayer())
		{
			InfluenceRings.Add(InfluenceRing::Create(pos, player, radius, true));
		}
	}
	Objects.Add(MapShield::Create(pos, this, radius));
	return result;
}

uint32_t SpellShield::Process()
{
	if (StruckReaction != NULL && StruckReaction->IsAvailable() != true)
	{
		StruckReaction = NULL;
	}
	return SpellWithObjects::Process();
}

void SpellShield::UpdateStruckReaction()
{
	if (StruckReaction == NULL)
	{
		StruckReaction = Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_SHIELD_STRUCK, GetPlayer(), false);
	}
	else
	{
		StruckReaction->GameTurnStarted = GGame::g_game->GetGameTurn();
	}
}

void SpellShield::SetUpDestroyedReaction()
{
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(this, REACTION_REACT_TO_MAGIC_SHIELD);
	ShieldReaction = NULL;
	Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_SHIELD_DESTROYED, GetPlayer(), false);
}

float SpellShield::CalculateCostToMaintain()
{
	GMagicShieldInfo* magicInfo = GetMagicInfo();
	float             scale = GetSpellMagnitude() / magicInfo->NormalRadius;
	return Spell::CalculateCostToMaintain() * (scale * scale);
}

GMagicShieldInfo* SpellShield::GetMagicInfo() const
{
	return (GMagicShieldInfo*)GMagicInfo::Infos[magic_type];
}

float SpellShield::PayForDamage(float cost)
{
	return PayFor(cost, true);
}

void SpellShield::CloseDown()
{
	SpellWithObjects::CloseDown();
}

bool MagicShield::IsPointDefinietlyWithinShieldVolume(const MapCoords& pos)
{
	if (spell.Get() != NULL)
	{
		LHPoint point = pos.GetLHPoint();
		LHPoint centre = Pos.GetLHPoint();
		float   radius = spell.Get()->Get2DRadius();
		return (point - centre).GetNorm() < radius * radius;
	}
	return false;
}

bool PhysicalShield::IsPointDefinietlyWithinShieldVolume(const MapCoords& pos)
{
	LHPoint point = pos.GetLHPoint();
	LHPoint centre = Pos.GetLHPoint();
	float   radius = Get2DRadius();
	float   dx = point.x - centre.x;
	float   dz = point.z - centre.z;
	float   distanceSquared = dx * dx + dz * dz;
	if (distanceSquared < radius * radius)
	{
		float height = GetHeight();
		float distance = (float)sqrt(distanceSquared);
		if (pos.Altitude() < GJUtils::Linterp(height, 0.0f, distance / radius))
		{
			return true;
		}
	}
	return false;
}

bool SpellShield::IsThingShieldedFromReactionInitiator(GameThingWithPos* thing, GameThingWithPos* initiator)
{
	for (MapShield* shield = GGame::g_game->GameLists.MapShields.head; shield != NULL; shield = shield->next)
	{
		if (GUtils::GetDistanceInMetres(shield->Pos, thing->Pos) < shield->Get2DRadius() &&
		    !shield->IsPointDefinietlyWithinShieldVolume(initiator->Pos))
		{
			return true;
		}
	}
	return false;
}

Spell* SpellShield::IsPointInAShield(const MapCoords& pos, SHIELD_TYPE type)
{
	for (SpellShield* shield = Shields.head; shield != NULL; shield = shield->next)
	{
		if (shield->IsAvailable() == true)
		{
			int shieldType = 0;
			if (shield->magic_type == MAGIC_TYPE_SHIELD)
			{
				shieldType = SHIELD_TYPE_MAGIC;
			}
			else if (shield->magic_type == MAGIC_TYPE_PHYSICAL_SHIELD)
			{
				shieldType = SHIELD_TYPE_PHYSICAL;
			}
			if ((shieldType | type) != 0 &&
			    GUtils::GetDistanceInMetres(shield->InitialCastPos, pos) < shield->Get2DRadius())
			{
				return shield;
			}
		}
	}
	return NULL;
}

float SpellShield::GetImpressiveValue(Living* living, Reaction* reaction)
{
	REACTION type = reaction->type;
	if (living->IsVillager(NULL) && living->GetTown() != NULL)
	{
		Town*      town = living->GetTown();
		GameThing* attacker = town->LastAttackingPlayer;
		if (attacker == GetPlayer() &&
		    (type == REACTION_REACT_TO_MAGIC_SHIELD || type == REACTION_REACT_TO_MAGIC_SHIELD_STRUCK))
		{
			return 0.0f;
		}
	}
	float value = Spell::GetImpressiveValue(living, reaction);
	if (type == REACTION_REACT_TO_MAGIC_SHIELD_DESTROYED)
	{
		value *= SHIELD_DESTROYED_IMPRESSIVE_MULTIPLIER;
	}
	return value;
}

void SpellShield::AddVillagerToShieldReaction(Villager* villager)
{
	if (ShieldReaction != NULL)
	{
		ShieldReaction->ReactingLivings.Push(villager);
	}
}

bool32_t SpellShield::Load(GameOSFile& file)
{
	if (SpellWithObjects::Load(file))
	{
		file.ReadSafe(InfluenceRings);
		file.ReadPtr((GameThing**)&StruckReaction);
		file.ReadPtr((GameThing**)&ShieldReaction);
		return true;
	}
	return false;
}

bool32_t SpellShield::Save(GameOSFile& file)
{
	if (SpellWithObjects::Save(file))
	{
		file.WriteSafe(InfluenceRings);
		file.WritePtr(StruckReaction);
		file.WritePtr(ShieldReaction);
		return true;
	}
	return false;
}

bool32_t SpellShield::IsUnder(MapCoords& pos, float extra_distance)
{
	return GetRadius() - extra_distance > GUtils::GetDistanceInMetres(pos, SpellCastPos);
}

GMapShieldInfo GMapShieldInfo::Infos[MAP_SHIELD_INFO_LAST];

uint32_t PhysicalShield::GetSaveType()
{
	return GAME_THING_TYPE_PHYSICAL_SHIELD;
}

bool PhysicalShield::GetAlwaysRemainsInPhysicsInternalSystem()
{
	return true;
}

MapShield* MapShield::Create(const MapCoords& coords, SpellShield* shield, float radius)
{
	if (shield->magic_type == MAGIC_TYPE_SHIELD)
	{
		MagicShield* magicShield =
			NEW(351) MagicShield(coords, &GMapShieldInfo::Infos[MAP_SHIELD_INFO_MAGIC], shield, radius);
		if (magicShield != NULL)
		{
			magicShield->CallVirtualFunctionsForCreation(coords);
		}
		return magicShield;
	}
	if (shield->magic_type == MAGIC_TYPE_PHYSICAL_SHIELD)
	{
		PhysicalShield* physicalShield =
			NEW(360) PhysicalShield(coords, &GMapShieldInfo::Infos[MAP_SHIELD_INFO_PHYSICAL], shield, radius);
		if (physicalShield != NULL)
		{
			physicalShield->CallVirtualFunctionsForCreation(coords);
			physicalShield->DoPostCallVirtualFunctionThings(radius);
		}
		return physicalShield;
	}
	return NULL;
}

MapShield* MapShield::GetNextShieldAtPos(const MapCoords& pos, MapShield* previous)
{
	MapShield* shield;
	if (previous == NULL)
	{
		shield = GGame::g_game->GameLists.MapShields.head;
	}
	else
	{
		shield = previous->next;
	}
	for (; shield != NULL; shield = shield->next)
	{
		if (GUtils::GetDistanceInMetres(shield->Pos, pos) < shield->Get2DRadius())
		{
			return shield;
		}
	}
	return NULL;
}

void MapShield::DrawShields()
{
	FOREACH_LH_LIST_HEAD(MapShield, shield, GGame::g_game->GameLists.MapShields)
	{
		if (shield->IsAvailable() == true)
		{
			shield->DrawShield();
		}
	}
}

void MapShield::ProcessShields()
{
	FOREACH_LH_LIST_HEAD_SAFE(MapShield, shield, GGame::g_game->GameLists.MapShields)
	{
		if (shield->IsAvailable() == true)
		{
			shield->ProcessShield();
		}
	}
}

MapShield::MapShield()
{
	SetToZero();
}

bool32_t MapShield::ValidForPlaceInHand(GInterfaceStatus* status)
{
	return false;
}

bool32_t MapShield::HandShouldFeelWithMeshIntersect()
{
	return false;
}

uint32_t MapShield::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	return 0;
}

uint32_t MapShield::GetSaveType()
{
	return GAME_THING_TYPE_NONE;
}

char* MapShield::GetDebugText()
{
	return "MapShield";
}

MapShield::MapShield(const MapCoords& coords, GMapShieldInfo* info, SpellShield* spell)
	: SingleMapFixed(coords, info, 0.0f, 1.0f)
{
	SetToZero();
	LHListHead<MapShield>& shields = GGame::g_game->GameLists.MapShields;
	next = shields.head;
	shields.count++;
	shields.head = this;
	this->spell.Set(spell);
	SpellInfo.Set(spell->GetMagicInfo());
}

void MapShield::SetToZero()
{
	spell.Clear();
	SpellInfo.Clear();
}

void MapShield::ToBeDeleted(bool32_t delete_now)
{
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		GGame::g_game->GameLists.MapShields.Remove(this);
	}
	Object::ToBeDeleted(delete_now);
}

GPlayer* MapShield::GetPlayer()
{
	if (spell.Get() != NULL)
	{
		return spell.Get()->GetPlayer();
	}
	return GameThing::GetPlayer();
}

bool32_t MapShield::CreatureMustAvoid(Creature* creature)
{
	if (creature != NULL && !creature->IsControlledByScript() && creature->GetPlayer() != GetPlayer())
	{
		return true;
	}
	return false;
}

MESH_LIST MapShield::GetMesh() const
{
	return MSH_S_SOLID_SHIELD;
}

float MapShield::GetTopPos()
{
	return 0.0f;
}

bool32_t MapShield::CanBecomeAPhysicsObject()
{
	return false;
}

bool MapShield::ShouldPhysicsRaiseObjectUntilNotIntersectingThis(Object* object)
{
	return false;
}

MagicShield::MagicShield() {}

uint32_t MagicShield::GetSaveType()
{
	return GAME_THING_TYPE_MAGIC_SHIELD;
}

char* MagicShield::GetDebugText()
{
	return "MagicShield:";
}

MagicShield::MagicShield(const MapCoords& coords, GMapShieldInfo* info, SpellShield* spell, float radius)
	: MapShield(coords, info, spell)
{
	GMagicShieldInfo* magicInfo = this->spell.Get()->GetMagicInfo();
	SetScale(MagicShieldScalePerRadius * radius);
}

void MagicShield::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	SingleMapFixed::CallVirtualFunctionsForCreation(coords);
	Game3dObject->SetCastDynamicShadow(false);
	Game3dObject->SetShadowOnTexture(false);
	Game3dObject->SetFootPrintOnTexture(false);
}

void MagicShield::ProcessShield() {}

void MagicShield::DrawShield() {}

void MagicShield::Draw() {}

bool32_t MagicShield::IsEffectReceiver(EffectValues* values)
{
	return false;
}

bool32_t MagicShield::SetDying()
{
	ToBeDeleted(false);
	return 3;
}

bool MagicShield::InteractsWithPhysicsObjects()
{
	return false;
}

LH3DObject::ObjectType MagicShield::Get3DType()
{
	return Object::Get3DType();
}

bool32_t MapShield::Load(GameOSFile& file)
{
	if (Fixed::Load(file))
	{
		file.ReadPtr((GameThing**)&spell);
		file.ReadInfo((const GBaseInfo**)&SpellInfo);
		return true;
	}
	return false;
}

bool32_t MapShield::Save(GameOSFile& file)
{
	if (Fixed::Save(file))
	{
		file.WritePtr(spell.Get());
		file.WriteInfo(SpellInfo.Get());
		return true;
	}
	return false;
}

bool32_t MagicShield::Load(GameOSFile& file)
{
	return MapShield::Load(file) != false;
}

bool32_t MagicShield::Save(GameOSFile& file)
{
	return MapShield::Save(file) != false;
}

bool32_t PhysicalShield::Load(GameOSFile& file)
{
	if (MapShield::Load(file))
	{
		file.ReadIt(field_0x68);
		file.ReadIt(CreationTurn);
		file.ReadIt(Transform);
		file.ReadIt(LastTransform);
		file.ReadIt(StartScale);
		file.ReadIt(Scale);
		file.ReadIt(StartSpinSpeed);
		file.ReadIt(EndSpinSpeed);
		file.ReadIt(Angle);
		file.ReadIt(BobPhase);
		file.ReadIt(Dying);
		file.ReadIt(Alpha);
		file.ReadIt(DyingTime);
		file.ReadSafe((PSysBase*&)ParticleSystem);
		return true;
	}
	return false;
}

bool32_t PhysicalShield::Save(GameOSFile& file)
{
	if (MapShield::Save(file))
	{
		file.WriteIt(field_0x68);
		file.WriteIt(CreationTurn);
		file.WriteIt(Transform);
		file.WriteIt(LastTransform);
		file.WriteIt(StartScale);
		file.WriteIt(Scale);
		file.WriteIt(StartSpinSpeed);
		file.WriteIt(EndSpinSpeed);
		file.WriteIt(Angle);
		file.WriteIt(BobPhase);
		file.WriteIt(Dying);
		file.WriteIt(Alpha);
		file.WriteIt(DyingTime);
		file.WriteSafe((PSysBase*&)ParticleSystem);
		return true;
	}
	return false;
}

PhysicalShield::PhysicalShield(const MapCoords& coords, GMapShieldInfo* info, SpellShield* spell, float radius)
	: MapShield(coords, info, spell)
{
	SetToZero();
	CreationTurn = GGame::g_game->GetGameTurn();
	SetScale(Scale);
	Pos.SetAltitude(SpellInfo.Get()->PhysicalShieldHeightPerScale * Scale + SpellInfo.Get()->PhysicalShieldBaseHeight);
	float spin = spell->GetAngularVelocity() * PhysicalShieldAngularVelocityScale;
	spin = CLAMPED(spin, -PhysicalShieldMaxAngularVelocity, PhysicalShieldMaxAngularVelocity);
	float startSpin = spin;
	StartSpinSpeed = startSpin;
	EndSpinSpeed = (spin < 0.0f ? -1.0f : 1.0f) * PhysicalShieldSpinSpeed;
	float scale = MagicShieldScalePerRadius * radius;
	StartScale = scale * 0.01f;
	SetShieldScale(scale);
}

PhysicalShield::PhysicalShield()
{
	SetToZero();
}

void PhysicalShield::SetToZero()
{
	CreationTurn = 0;
	Dying = false;
	Alpha = LH3D_COLOR_OPAQUE;
	ParticleSystem = NULL;
	Angle = 0.0f;
	BobPhase = 0.0f;
	Scale = 1.0f;
	StartScale = 1.0f;
	EndSpinSpeed = 1.0f;
	StartSpinSpeed = 1.0f;
	field_0x68 = 1.0f;
	DyingTime = 0.0f;
	Transform.Matrix.SetIdentity();
	Transform.Scale = 1.0f;
	LastTransform.Matrix.SetIdentity();
	LastTransform.Scale = 1.0f;
}

void PhysicalShield::ToBeDeleted(bool32_t delete_now)
{
	if (ParticleSystem != NULL)
	{
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
	MapShield::ToBeDeleted(delete_now);
}

bool32_t PhysicalShield::IsEffectReceiver(EffectValues* values)
{
	if (values == NULL || values->numbers.values[EFFECT_TYPE_BURN] == 0.0f)
	{
		return true;
	}
	return false;
}

void PhysicalShield::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	SingleMapFixed::CallVirtualFunctionsForCreation(coords);
	GJUtils::ChangeARenderMode(Game3dObject->GetMesh(), LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA,
	                           LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ);
	GJUtils::ChangeARenderMode(Game3dObject->GetMesh(), LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED,
	                           LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ);
	Game3dObject->SetCastDynamicShadow(false);
	Game3dObject->SetShadowOnTexture(false);
	Game3dObject->SetFootPrintOnTexture(false);
	Game3dObject->SetDisappear(false);
	Game3dObject->UpdateMelting();
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		PhysicsObject::InternalAddToSystem(this);
	}
}

void PhysicalShield::DoPostCallVirtualFunctionThings(float radius)
{
	LastTransform.Matrix = Game3dObject->matrix;
	Transform.Matrix = Game3dObject->matrix;
	Transform.Scale = LastTransform.Scale = (Game3dObject->scale);
	ProcessShield();
	ProcessShield();
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, pos);
	ParticleSystem = GJPSysInterface::Create(NULL, PARTICLE_TYPE_PHYSICAL_SHIELD_FX, pos, LHPoint(0.0f, 0.0f, 0.0f),
	                                         1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
	if (ParticleSystem != NULL && spell.Get() != NULL)
	{
		ParticleSystem->SetPlayer(GetPlayer());
		ParticleSystem->AddTarget(this);
		ParticleSystem->SetMagnitude(radius);
	}
}

void PhysicalShield::SetUpPhysOb(PhysOb* phys_ob)
{
	Game3dObject->UpdateMelting();
	Object::SetUpPhysOb(phys_ob);
}

void PhysicalShield::DrawShield()
{
	Game3dObject->scale =
		GJUtils::LinterpNoBoundsCheck(LastTransform.Scale, Transform.Scale, GGame::g_game->TurnFraction);
	Game3dObject->matrix.SetBlend(LastTransform.Matrix, Transform.Matrix, GGame::g_game->TurnFraction);
	Game3dObject->UpdateMelting();
	float age =
		(float)(GGame::g_game->GetGameTurn() - CreationTurn) * (GGameInfo::Info.MillisecondsPerGameTurn * 0.001f);
	if (spell.Get() != NULL)
	{
		float strength = spell.Get()->GetSpellStrength();
		Alpha = (uint8_t)(min(1.0f, strength) * 255.0f);
		Alpha = Alpha < PHYSICAL_SHIELD_MIN_ALPHA ? PHYSICAL_SHIELD_MIN_ALPHA : Alpha;
	}
	uint8_t alpha = Alpha;
	if (age > PhysicalShieldFadeInTime)
	{
		Game3dObject->SetDrawWithGlobalAlpha(true);
		Game3DObject* object = Game3dObject;
		object->CombineColorFromPos(LH3D_COLOR_WHITE, 0);
		object->AddForDrawing(NULL);
	}
	if (ParticleSystem != NULL)
	{
		if (Dying)
		{
			alpha = (uint8_t)(alpha * CLAMPED(DyingTime / PhysicalShieldDyingDuration, 1.0f, 0.0f));
		}
		ParticleSystem->manager->Alpha = alpha;
		ParticleSystem->Draw(true);
	}
}

bool32_t PhysicalShield::SetDying()
{
	Dying = true;
	spell.Clear();
	return true;
}

void PhysicalShield::ProcessShield()
{
	float dt = GGameInfo::Info.MillisecondsPerGameTurn * 0.001f;
	float age = (float)(GGame::g_game->GetGameTurn() - CreationTurn) * dt;
	float scaleFraction;
	if (age < PhysicalShieldFadeInTime)
	{
		scaleFraction = 1.0f - age / PhysicalShieldFadeInTime;
	}
	else
	{
		age -= PhysicalShieldFadeInTime;
		if (age >= PhysicalShieldGrowTime)
		{
			scaleFraction = 1.0f;
		}
		else
		{
			float t = age / PhysicalShieldGrowTime;
			scaleFraction = ((1.0f - t) * t + 1.0f) * t;
		}
		float spinFraction;
		if (age >= PhysicalShieldSpinDownTime)
		{
			spinFraction = 1.0f;
		}
		else
		{
			float t = age / PhysicalShieldSpinDownTime;
			spinFraction = ((1.0f - t) * t + 1.0f) * t;
		}
		float angle = fmodf(Angle + GJUtils::Linterp(StartSpinSpeed, EndSpinSpeed, spinFraction) * dt, TWO_PI);
		if (angle < 0.0f)
		{
			angle += TWO_PI;
		}
		Angle = angle;
	}
	if (Dying)
	{
		DyingTime += dt;
		if (DyingTime > PhysicalShieldDyingDuration * PHYSICAL_SHIELD_DELETE_TIME_SCALE)
		{
			ToBeDeleted(false);
			return;
		}
		scaleFraction =
			GJUtils::Linterp(scaleFraction, 0.0f, CLAMPED(DyingTime / PhysicalShieldDyingDuration, 0.0f, 1.0f));
	}
	float scale = GJUtils::Linterp(StartScale, Scale, scaleFraction);
	float phase = fmodf(BobPhase + PhysicalShieldBobSpeed * dt, TWO_PI);
	if (phase < 0.0f)
	{
		phase += TWO_PI;
	}
	BobPhase = phase;
	LastTransform = Transform;
	GMagicShieldInfo* info = SpellInfo.Get();
	Pos.SetAltitude((sinf(BobPhase) + 1.0f) * info->PhysicalShieldBobHeightPerScale * scale * 0.5f +
	                (info->PhysicalShieldHeightPerScale * Scale + info->PhysicalShieldBaseHeight));
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, pos);
	Transform.Scale = scale;
	if (Transform.Scale != LastTransform.Scale &&
	    fabs(Transform.Scale - GetScale()) > PHYSICAL_SHIELD_RESCALE_THRESHOLD)
	{
		SetScale(Transform.Scale);
	}
	Transform.Matrix.SetIdentity();
	Transform.Matrix.ScaleMatrixOnly(scale);
	Transform.Matrix.PostTranslation(pos);
	Transform.Matrix.RotateY(Angle);
	Game3dObject->scale = Transform.Scale;
	Game3dObject->matrix = Transform.Matrix;
	if (ParticleSystem != NULL)
	{
		PSysProcessInfo info;
		info.Strength = 1.0f;
		ParticleSystem->Process(info);
	}
}

void PhysicalShield::SetShieldScale(float scale)
{
	Scale = scale;
	SetScale(scale);
}

float PhysicalShield::GetImpressiveValue(Living* living, Reaction* reaction)
{
	if (living->IsVillager(NULL) && living->GetTown() != NULL)
	{
		Town*      town = living->GetTown();
		GameThing* attacker = town->LastAttackingPlayer;
		if (attacker == GetPlayer() && reaction->type == REACTION_REACT_TO_MAGIC_SHIELD)
		{
			return 0.0f;
		}
	}
	return Object::GetImpressiveValue(living, reaction);
}

LH3DObject::ObjectType PhysicalShield::Get3DType()
{
	return LH3DObject::MORPHABLE;
}

float PhysicalShield::ApplyEffect(EffectValues& values, int param_2)
{
	return Object::ApplyEffect(values, param_2);
}

uint32_t PhysicalShield::DestroyedByEffect(GPlayer* player, float damage)
{
	return Object::DestroyedByEffect(player, damage);
}

void PhysicalShield::Draw() {}

bool PhysicalShield::InteractsWithPhysicsObjects()
{
	return true;
}

void PhysicalShield::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	Object* hitter = physics_object->GetGameObjectWhoHitMe();
	if (hitter != NULL && hitter->IsAvailable() == true && hitter->PhysicallyDestroysAbodes() && spell.Get() != NULL &&
	    spell.Get()->GetSpellStrength() > 0.0f)
	{
		LHPoint pos;
		pos.x = hitter->Pos.WholeX() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
		pos.z = hitter->Pos.WholeZ() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
		pos.y = hitter->Pos.Altitude();
		SpellEventInfo info(SPELL_EVENT_TYPE_HEAL, pos);
		spell.Get()->SpellEvent(info);
		PhysOb& physics = physics_object->WhoHitMe->Physics;
		float   damage = physics.Velocity.GetNorme() * physics.Mass;
		damage = damage * spell.Get()->GetMagicInfo()->PhysicalShieldImpactCost * PHYSICAL_SHIELD_IMPACT_COST_SCALE;
		spell.Get()->PayForDamage(damage);
		if (spell.Get()->NearestTown != NULL)
		{
			EffectValues values(EFFECT_TYPE_HIT, 0.0f, hitter, 1.0f,
			                    PhysicsObject::SearchForPhysicsObject(hitter)->GetPlayer());
			spell.Get()->NearestTown->UpdateAggressor(values, 0.0f);
		}
		if (spell.Get()->GetSpellStrength() > 0.0f)
		{
			spell.Get()->UpdateStruckReaction();
		}
		else
		{
			spell.Get()->SetUpDestroyedReaction();
		}
	}
	Object::ReactToPhysicsImpact(physics_object, transferred_damage);
}

PHYSICS_CONSTANTS_TYPE PhysicalShield::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_SPELL_SHIELD;
}

char* PhysicalShield::GetDebugText()
{
	return "PhysicalShield:";
}

GMagicHealInfo* SpellHeal::GetMagicInfo() const
{
	return (GMagicHealInfo*)Spell::GetMagicInfo();
}

bool32_t SpellHeal::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                                const PSysProcessInfo& process_info)
{
	bool32_t result = Spell::InitWithPos(creator, pos, cast_data, process_info);
	if (result == true)
	{
		GetMagicInfo()->FindTargets(pos, this);
	}
	return result;
}

LHListHead<SpellStormAndTornado> SpellStormAndTornado::StormsAndTornados;

SpellStormAndTornado::SpellStormAndTornado()
{
	SetToZero();
	next = StormsAndTornados.head;
	StormsAndTornados.count++;
	StormsAndTornados.head = this;
}

SpellStormAndTornado* SpellStormAndTornado::IsSpellStormAndTornado()
{
	return this;
}

float SpellStormAndTornado::Get2DRadius()
{
	return GetSpellMagnitude();
}

float SpellStormAndTornado::GetRadius()
{
	return Get2DRadius();
}

uint32_t SpellStormAndTornado::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_STORM_AND_TORNADO;
}

char* SpellStormAndTornado::GetDebugText()
{
	return "SpellStormAndTornado:";
}

SpellStormAndTornado::SpellStormAndTornado(MAGIC_TYPE type, GameThing* creator) : Spell(type, creator)
{
	SetToZero();
	next = StormsAndTornados.head;
	StormsAndTornados.count++;
	StormsAndTornados.head = this;
}

void SpellStormAndTornado::SetToZero()
{
	ParticleSystem = NULL;
	PuttingOutFireReaction = NULL;
}

void SpellStormAndTornado::ToBeDeleted(bool32_t delete_now)
{
	StormsAndTornados.Remove(this);
	Spell::ToBeDeleted(false);
	if (ParticleSystem != NULL)
	{
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
}

bool32_t SpellStormAndTornado::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                                           const PSysProcessInfo& process_info)
{
	GMagicStormAndTornadoInfo* magicInfo = GetMagicInfo();
	float                      radius = cast_data->Radius;
	radius = min(radius, magicInfo->MaxRadius);
	radius = max(radius, magicInfo->MinRadius);
	cast_data->Radius = radius;
	bool32_t result = Spell::InitWithPos(creator, pos, cast_data, process_info);
	ParticleSystem = GJPSysInterface::Create(NULL, PARTICLE_TYPE_STORM_CAST, pos.GetLHPoint(),
	                                         process_info.HandVelocity, 1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
	if (ParticleSystem != NULL)
	{
		ParticleSystem->SetMagnitude(GetSpellMagnitude());
	}
	return result;
}

float SpellStormAndTornado::CalculateCostToMaintain()
{
	GMagicStormAndTornadoInfo* magicInfo = GetMagicInfo();
	float                      scale = GetSpellMagnitude() / magicInfo->NormalRadius;
	return Spell::CalculateCostToMaintain() * (scale * scale);
}

GMagicStormAndTornadoInfo* SpellStormAndTornado::GetMagicInfo() const
{
	return (GMagicStormAndTornadoInfo*)GMagicInfo::Infos[magic_type];
}

uint32_t SpellStormAndTornado::Process()
{
	if (PuttingOutFireReaction != NULL && PuttingOutFireReaction->IsAvailable() != true)
	{
		PuttingOutFireReaction = NULL;
	}
	if (ParticleSystem != NULL)
	{
		PSysProcessInfo info;
		if (creator.Get() != NULL)
		{
			creator->UpdateSpellInfo(this, &info);
		}
		info.Strength = 1.0f;
		if (creator.Get() == NULL || ParticleSystem->Process(info) == PSysInterface::PROCESS_FINISHED)
		{
			delete ParticleSystem;
			ParticleSystem = NULL;
		}
	}
	return Spell::Process();
}

void SpellStormAndTornado::Draw()
{
	Spell::Draw();
	if (ParticleSystem != NULL)
	{
		ParticleSystem->Draw(true);
	}
}

void SpellStormAndTornado::CreatePuttingOutFireReactionAtPosIfNecessary(MapCoords& pos)
{
	FOREACH_LH_LIST_HEAD(SpellStormAndTornado, storm, StormsAndTornados)
	{
		if (storm->PuttingOutFireReaction == NULL && pos.GetDistance(storm->Pos) < storm->Get2DRadius())
		{
			storm->PuttingOutFireReaction = Reaction::CreateReaction(
				storm, REACTION_REACT_TO_MAGIC_WATER_PUTTING_OUT_FIRE, storm->GetPlayer(), true);
			return;
		}
	}
}
