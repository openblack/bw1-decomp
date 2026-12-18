#include "SpellIconInfo.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include "SpellSeedGraphic.h"
#include "SpellSeedInfo.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameInfo.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "MagicInfo.h"
#include "WorshipSite.h"
#include "WorshipSpellIcon.h"
#include "Alignment.h"
#include "Audio.h"
#include "Global.h"
#include "GJUtils.h"
#include "GameOSFile.h"
#include "Landscape.h"
#include "MagicFlockFlyingInfo.h"
#include "MagicSysPhase.h"
#include "Player.h"
#include "PSysInterface.h"
#include "PSysProcessInfo.h"
#include "SpellSeed.h"
#include <chlasm/LHSample.h>
#include <d3dtypes.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DMeshVertices.h>
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>

const float          SpellIconSpellHeight = 1.0f;
const float          SpellIconPulsePhase = 0.1f;
const float          SpellIconPulseDuration = 1.0f;
const float          SpellIconPulseScale = 3.0f;
const float          SpellIconPulseInnerScale = 0.0f;
const float          SpellIconPulseOuterScale = 1.0f;
const float          SpellIconPulseOuterAlpha = 0.0f;
const float          SpellIconPulseInnerAlpha = 255.0f;
const float          SpellIconChargeRingWaveHeight = 6.0f;
const float          SpellIconChargeRingScale = 1.5f;
const float          SpellIconChargeRingRadius = 1.0f;
const float          SpellIconPulseHeightChange = 0.0f;
const float          SpellIconPulseHeight = 0.1f;
const float          SpellIconMinGlow = 0.1f;
const float          SpellIconMaxGlow = 0.6f;
const float          SpellIconChargingBoost = 0.2f;
const float          SpellIconFlashSpeed = 8.0f;
const float          SpellIconFlashDuration = 1.5f;
extern const uint8_t SpellIconMinFlash = 50;
extern const uint8_t SpellSeedGraphicBandAlpha = 60;

void* SpellSeedGraphic::operator new(size_t size, const char* file_name, uint32_t line)
{
	return operator new(size);
}

void* SpellSeedGraphic::operator new[](size_t size, const char* file_name, uint32_t line)
{
	return NULL;
}

void SpellSeedGraphic::operator delete(void* ptr, size_t size, const char* file_name, uint32_t line)
{
	operator delete(ptr, size);
}

void SpellSeedGraphic::operator delete[](void* ptr, size_t size, const char* file_name, uint32_t line) {}

// BW1W120 00d9d640
static int Unused = 0;

// BW1W120 00d9d3e8
GSpellIconInfo GSpellIconInfo::Infos[SPELL_ICON_INFO_LAST];

void SpellIcon::UpdateChargingData() {}

SpellIcon::SpellIcon(const MapCoords& coords, const GSpellIconInfo* icon_info, const GSpellSeedInfo* seed_info,
                     float y_angle, float scale, float percent_built, int under_construction)
	: MultiMapFixed(coords, icon_info, y_angle, scale, percent_built, under_construction)
{
	SetToZero();
	this->seed_info = seed_info;
	SpellCoords = Pos;
}

SpellIcon::~SpellIcon() {}

void SpellIcon::ToBeDeleted(bool32_t delete_now)
{
	if (IsObjectInMap())
	{
		RemoveMapObject();
	}
	if (graphic.Get() != NULL)
	{
		graphic.Get()->ToBeDeleted(false);
		graphic.Clear();
	}
	MultiMapFixed::ToBeDeleted(delete_now);
}

bool SpellIcon::InteractsWithPhysicsObjects()
{
	return false;
}

void SpellIcon::SetToZero()
{
	field_0x84 = 0;
	graphic.Clear();
	SpecularColor = 0;
	SpellCoords.x = 0;
	SpellCoords.z = 0;
	SpellCoords.altitude = 0;
}

int SpellIcon::GetSpellIconPlacementIndex()
{
	return 0;
}

bool SpellIcon::IsDrawSeedGraphic()
{
	return true;
}

void SpellIcon::GetSpellPos(MapCoords* pos)
{
	GetSpecialPos(0, pos);
	pos->altitude += SpellIconSpellHeight;
}

void SpellIcon::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MultiMapFixed::CallVirtualFunctionsForCreation(coords);
	LH3DMesh* mesh = Game3dObject->GetMesh();
	mesh->flags |= LH3D_MESH_FLAGS_UNKNOWN_15;
	Game3dObject->SetShadowOnTexture(true);
}

void SpellIcon::Create3DObject()
{
	const GObjectInfo* object_info = info;
	Game3dObject = Game3DObject::Create(Pos, LH3DObject::STATIC, object_info->GetMesh(), GetYAngle(), GetScale());
	if (Game3dObject != NULL)
	{
		Game3dObject->SetDynamicLighting(true);
		Game3dObject->SetCastDynamicShadow(true);
		Create3DSpellObject();
	}
}

void SpellIcon::Create3DSpellObject()
{
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		MapCoords pos;
		GetSpellPos(&pos);
		graphic = SpellSeedGraphic::Create(pos, GetSpellSeedType(), GetPlayer(), 1.0f, POWER_UP_TYPE_NONE);
		if (graphic.Get() != NULL)
		{
			graphic.Get()->SetAutoUpdate(false);
		}
	}
}

GMagicEffectInfo* SpellIcon::GetMagicEffectInfo(GESTURE_TYPE gesture)
{
	return GetMagicInfo(gesture)->GetMagicEffectInfo();
}

GMagicInfo* SpellIcon::GetMagicInfoFromPULevel(POWER_UP_TYPE power_up)
{
	return seed_info->GetMagicInfoFromPULevel(power_up);
}

GMagicInfo* SpellIcon::GetMagicInfo(GESTURE_TYPE gesture)
{
	return seed_info->GetMagicInfo(gesture);
}

bool32_t SpellIcon::GetInteract()
{
	return (Flags & GAME_THING_WITH_POS_FLAG_INTERACTING) && GGame::g_game->MyInterface()->GetInteractObject() == this;
}

bool32_t SpellIcon::IsSpellSeed(SPELL_SEED_TYPE type)
{
	uintptr_t address = reinterpret_cast<uintptr_t>(GSpellSeedInfo::GetInfo()) + type * sizeof(GSpellSeedInfo);
	const GSpellSeedInfo* info = reinterpret_cast<const GSpellSeedInfo*>(address);
	if (operator==(GetSpellSeedInfo(), info))
	{
		return true;
	}
	return false;
}

GSpellSeedInfo* SpellIcon::GetSpellSeedInfo() const
{
	return (GSpellSeedInfo*)seed_info.Get();
}

SPELL_SEED_TYPE SpellIcon::GetSpellSeedType()
{
	return (SPELL_SEED_TYPE)(seed_info.Get() - GSpellSeedInfo::GetInfo());
}

MAGIC_TYPE SpellIcon::GetMagicType()
{
	return seed_info->GetFirstMagicType();
}

bool32_t GSpellIconInfo::IsOkToCreateAtPos(const MapCoords& coords, float y_angle, float scale, Town* town) const
{
	return coords.IsSuitableForFixedAbodeInTown(GetMesh(), town, y_angle, scale) != false;
}

uint32_t SpellIcon::InterfaceValidToTap(GInterfaceStatus* status)
{
	if (IsFunctional())
	{
		if (GGame::g_game->Gathering && GetPlayer()->IsNeutral())
		{
			return true;
		}
		if (GetPlayer() == status->GetPlayer())
		{
			return true;
		}
	}
	return false;
}

uint32_t SpellIcon::GetOverwriteTapToolTip()
{
	return seed_info->PickUpToolTip;
}

uint32_t SpellIcon::InterfaceTap(GInterfaceStatus* status)
{
	WorshipSpellIcon* icon = GetWorshipSpellIcon();
	if (icon != NULL)
	{
		if (icon->ActualInterfaceTap(status) == true && status == GGame::g_game->MyInterfaceStatus())
		{
			PlayClickedOnSound(GetSpellIconPlacementIndex());
		}
		return true;
	}
	return false;
}

void SpellIcon::PlayClickedOnSound(long index)
{
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = LH_SAMPLE_G_CLICKONSPELL_01;
	options.AttachedObject = NULL;
	options.Positional = false;
	index = min(SPELL_ICON_CLICKED_ON_SOUND_MAX_INDEX, index);
	index = max(0, index);
	uint32_t pitchByPlacement[] = {100, 115, 130, 145, 155, 175, 190};
	options.Pitch = pitchByPlacement[index];
	GGlobal::Global.audio->PlaySoundEffect(&options);
}

GPlayer* SpellIcon::GetPlayer()
{
	if (GetWorshipSite() != NULL)
	{
		return GetWorshipSite()->GetPlayer();
	}
	return GameThing::GetPlayer();
}

void SpellIcon::SetPlayer(GPlayer* player)
{
	GameThing::SetPlayer(player);
	if (graphic.Get() != NULL)
	{
		graphic.Get()->SetPlayer(player);
	}
}

Dance* SpellIcon::GetDance()
{
	if (GetWorshipSite() != NULL)
	{
		return GetWorshipSite()->GetDance();
	}
	return NULL;
}

uint32_t SpellIcon::Process()
{
	return 1;
}

int SpellIcon::MoveMapObject(const MapCoords& coords)
{
	int result = Object::MoveMapObject(coords);
	if (Game3dObject != NULL)
	{
		SetPositionOnMap(Game3dObject, coords, GetYAngle(), GetScale());
	}
	if (graphic.Get() != NULL)
	{
		MapCoords pos;
		GetSpellPos(&pos);
		graphic.Get()->MoveMapObject(pos);
	}
	return result;
}

SpellIcon::TChargingData::TChargingData()
{
	PulseObject = NULL;
	SheetInitialised = false;
	field_0x74 = 0;
	field_0x70 = -1;
}

SpellIcon::TChargingData::~TChargingData()
{
	if (PulseObject != NULL)
	{
		PulseObject->Release();
	}
	if (SheetInitialised)
	{
		Sheet.Close();
	}
}

void SpellIcon::TChargingData::Init(SpellIcon* icon)
{
	PulseObject = LH3DObject::Create(LH3DObject::STATIC);
	if (PulseObject != NULL)
	{
		MaterialProperties props;
		props.ApplyToMesh = true;
		props.Transparent = true;
		props.Additive = true;
		props.cull = true;
		props.AlphaBlend = false;
		PulseObject->SetMesh(LH3DMesh::GetPackedMesh(MSH_S_PULSE_IN), NULL, NULL);
		GJUtils::SetMaterialProperties(PulseObject->GetMesh(), props);
		PulseObject->SetDynamicLighting(false);
		PulseObject->SetCastDynamicShadow(false);
		PulseObject->SetShadowOnTexture(false);
	}
	field_0x70 = -1;
	field_0x74 = 0;
}

void SpellIcon::TChargingData::Draw(SpellIcon* icon)
{
	unsigned long     colour = icon->GetPlayer()->GetPlayerColour();
	WorshipSpellIcon* worshipIcon = icon->GetWorshipSpellIcon();
	if (worshipIcon == NULL)
	{
		return;
	}
	if (PulseObject == NULL)
	{
		Init(icon);
	}
	if (PulseObject == NULL)
	{
		return;
	}

	float power = 0.0f;
	bool  fullyCharged = false;
	if (worshipIcon->GetHeldSpellSeed() != NULL)
	{
		power = 1.0f;
		fullyCharged = true;
	}
	else if (worshipIcon->GetChantStore() != 0.0f)
	{
		power = worshipIcon->GetPower();
		if (worshipIcon->GetChantNeededForSpellSeed() <= 0.0f)
		{
			fullyCharged = true;
		}
	}

	bool charging = worshipIcon->IsCharging(NULL);
	if (charging)
	{
		power = (SpellIconChargingBoost + power) / (SpellIconChargingBoost + 1.0f);
	}

	icon->SpecularColor = 0;
	if (fullyCharged)
	{
		const uint8_t& level = FloatToInt(
			(SpellIconMinGlow + (SpellIconMaxGlow - SpellIconMinGlow) *
		                            (((float)sin(MagicSysPhase::GetPhase() * 2.0f * TWO_PI) + 1.0f) * 0.5f)) *
			255.0f);
		icon->SpecularColor = ScaleColor(colour, level);
	}
	else if (charging)
	{
		long  chargingTurns = GGame::g_game->GetGameTurn() - worshipIcon->GetTurnChargingStarted();
		float chargingSeconds =
			(chargingTurns + GGame::g_game->TurnFraction) * GGameInfo::Info.MillisecondsPerGameTurn * 0.001f;
		float flash = 0.0f;
		if (chargingSeconds < SpellIconFlashDuration)
		{
			float wave = (1.0f - static_cast<float>(cos(SpellIconFlashSpeed * chargingSeconds))) * 0.5f;
			flash = wave * (1.0f - chargingSeconds / SpellIconFlashDuration);
			flash = boundf(0.0f, flash, 1.0f);
			const uint8_t& level = FloatToInt(flash * (255 - SpellIconMinFlash)) + SpellIconMinFlash;
			icon->SpecularColor = ScaleColor(colour, level);
		}
		else
		{
			icon->SpecularColor = ScaleColor(colour, SpellIconMinFlash);
		}
	}

	LightSheet* sheet = &Sheet;
	if (!SheetInitialised)
	{
		SheetInitialised = true;
		sheet->Init(SPELL_ICON_CHARGE_RING_POINTS);
		for (int i = 0; i < SPELL_ICON_CHARGE_RING_POINTS; i++)
		{
#ifdef VERSION_BW1W130
			float angle = (i * TWO_PI) * (1.0f / (SPELL_ICON_CHARGE_RING_POINTS - 1));
#else
			float angle = (i * TWO_PI) / (SPELL_ICON_CHARGE_RING_POINTS - 1);
#endif
			LHPoint point(cos(angle), 0.0f, sin(angle));
			point *= SpellIconChargeRingRadius;
			icon->Game3dObject->matrix.TransformPoint(point);
			Sheet.Points[i] = point;
		}
		sheet->SetWaveHeight(SpellIconChargeRingWaveHeight);
		sheet->SetScaleFac(SpellIconChargeRingScale);
	}

	sheet->Colour = colour & LH3D_COLOR_RGB_MASK;
	sheet->PulseLevel = power;
	sheet->Update((float)LH3DTech::GetGameTimeInc() * 0.001f);
	sheet->Material = GlobalTextures::GetLightSheetMaterial();
	if (LH3DRender::g_started_frame)
	{
		LH3DRender::g_zsorter->NewZObject(sheet, (LH3DZSorter::DrawCallback)&LightSheet::Draw,
		                                  LH3DTech::GetValueForZSorter(sheet->Centre), 0);
	}

	if (charging)
	{
		float pulseProgress = MagicSysPhase::GetTimeSincePhaseAt(SpellIconPulsePhase) / SpellIconPulseDuration;
		if (pulseProgress >= 0.0f && pulseProgress <= 1.0f)
		{
			float scale = GJUtils::Linterp(SpellIconPulseInnerScale, SpellIconPulseOuterScale, 1.0f - pulseProgress) *
			              SpellIconPulseScale;
			float height = icon->Game3dObject->GetMesh()->BoundingBox.size.y * 2.0f;
			PulseObject->matrix = icon->Game3dObject->matrix;
			LHMatrix& matrix = PulseObject->matrix;
			TransformPoint(
				matrix.GetPos(),
				LHPoint(0.0f, height * ((1.0f - pulseProgress) * SpellIconPulseHeightChange + SpellIconPulseHeight),
			            0.0f),
				matrix);
			PulseObject->matrix.ScaleMatrixOnly(scale);
			PulseObject->color = colour;
			PulseObject->color &= LH3D_COLOR_RGB_MASK;
			uint8_t alpha = GJUtils::Linterp(SpellIconPulseInnerAlpha, SpellIconPulseOuterAlpha, 1.0f - pulseProgress);
			PulseObject->color |= RGBA_MAKE(0, 0, 0, alpha);
			PulseObject->AddDrawing();
		}
	}
}

void SpellIcon::DrawMagicSystem()
{
	ChargingData.Draw(this);
}

void SpellIcon::DrawSpellSeedGraphic(uint8_t alpha)
{
	if (graphic.Get() != NULL && IsDrawSeedGraphic())
	{
		graphic.Get()->UpdateOnly(LH3DTech::g_game_time_inc);
		graphic.Get()->DrawSpellGraphic(this, false, true, alpha);
	}
}

LHListHead<SpellSeedGraphic> SpellSeedGraphic::SpellSeedGraphics;

SpellSeedGraphic::SpellSeedGraphic()
{
	SetToZero();
	SpellSeedGraphics.AddToFirst(this);
}

SpellSeedGraphic::SpellSeedGraphic(const MapCoords& coords, SPELL_SEED_TYPE type, GPlayer* player, float size,
                                   POWER_UP_TYPE effect)
{
	SetToZero();
	SeedType = type;
	power_up_type = effect;
	SpellSeedGraphics.AddToFirst(this);
	Size = size;
	PSys = NULL;
	Pos = coords;
	Player = player;
}

void SpellSeedGraphic::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		CreateGraphic();
	}
}

void SpellSeedGraphic::SetToZero()
{
	power_up_type = POWER_UP_TYPE_NONE;
	SeedType = SPELL_SEED_TYPE_NONE;
	bool& autoUpdate = InterpolateParticles;
	autoUpdate = true;
	Size = BandScale = 1.0f;
	PSys = NULL;
	Player.Clear();
	Game3dObject = NULL;
	PUBand = NULL;
	BandPos.x = BandPos.y = BandPos.z = 0.0f;
	UVFrame = PulsePhase = YAngle = BandSpinAngle = BandAngle = 0.0f;
	BandAlpha = SpellSeedGraphicBandAlpha;
}

SpellSeedGraphic* SpellSeedGraphic::Create(const MapCoords& coords, SPELL_SEED_TYPE type, GPlayer* player, float size,
                                           POWER_UP_TYPE effect)
{
	SpellSeedGraphic* graphic = NEW(623) SpellSeedGraphic(coords, type, player, size, effect);
	if (graphic != NULL)
	{
		graphic->CallVirtualFunctionsForCreation(MapCoords(coords));
	}
	return graphic;
}

void SpellSeedGraphic::ToBeDeleted(bool32_t delete_now)
{
	SpellSeedGraphics.Remove(this);
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
	if (PUBand != NULL)
	{
		PUBand->Release();
		PUBand = NULL;
	}
	if (PSys != NULL)
	{
		delete PSys;
		PSys = NULL;
	}
	GameThingWithPos::ToBeDeleted(false);
}

void SpellSeedGraphic::SetPowerUpType(POWER_UP_TYPE type)
{
	power_up_type = type;
	if (type != POWER_UP_TYPE_NONE)
	{
		CreatePUBand();
	}
}

void SpellSeedGraphic::CreatePUBand()
{
	if (PUBand == NULL)
	{
		PUBand = Game3DObject::Create(LH3DObject::STATIC);
		MaterialProperties props;
		props.ApplyToMesh = true;
		props.Transparent = true;
		props.Additive = true;
		props.cull = true;
		props.AlphaBlend = false;
		LH3DMesh* mesh = GJUtils::GetSharedMesh(SPELL_SEED_GRAPHIC_POWER_UP_BAND_MESH_PATH, props);
		PUBand->SetMesh(mesh, NULL, NULL);
	}
}

void SpellSeedGraphic::ConvertFromCentrePos(const MapCoords& centre, MapCoords* coords, LHPoint* point)
{
	BandPos = centre.GetLHPoint();
	*coords = centre;
	GLandscape::ConvertMapCoordToLandscapePoint(centre, *point);
	GSpellSeedInfo* info = GetSpellSeedInfo();
	coords->altitude += info->MapHeightOffset * Size;
	point->y += info->LandscapeHeightOffset * Size;
}

void SpellSeedGraphic::CreateGraphic()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
	LHPoint point;
	ConvertFromCentrePos(MapCoords(Pos), &Pos, &point);
	Game3dObject =
		Game3DObject::Create(Pos, Object::Get3DType(GetSpellSeedInfo()->Mesh), GetSpellSeedInfo()->Mesh, 0.0f, 1.0f);
	if (Game3dObject != NULL)
	{
		SpellSeed::ReplaceMeshGivenSeedType(SeedType, Game3dObject, GetPlayer());
		Game3dObject->SetDynamicLighting(true);
		Game3dObject->SetCastDynamicShadow(true);
		SetPositionOnMap(Game3dObject, Pos, 0.0f, Size);
	}
	PARTICLE_TYPE type = GetParticleType();
	if (type != PARTICLE_TYPE_NONE)
	{
		PSys = PSysInterface::Create(NULL, type, point, LHPoint(0.0f, 0.0f, 0.0f), Size,
		                             PSysInterface::NET_GAME_TYPE_LOCAL);
		if (PSys != NULL)
		{
			PSys->AddTarget(this);
			PSys->SetPlayer(GetPlayer());
		}
	}
	if (power_up_type != POWER_UP_TYPE_NONE)
	{
		CreatePUBand();
	}
}

float SpellSeedGraphic::GetScale()
{
	return Size;
}

void SpellSeedGraphic::ProcessSpellSeedGraphics()
{
	FOREACH_LH_LIST_HEAD(SpellSeedGraphic, graphic, SpellSeedGraphics)
	{
		graphic->ProcessSpellSeedGraphic();
	}
	if (GGame::g_game->GetGameTurn() % SPELL_SEED_GRAPHIC_CHANGE_MESH_INTERVAL == 0)
	{
		FOREACH_LH_LIST_HEAD(SpellSeedGraphic, graphic, SpellSeedGraphics)
		{
			graphic->ChangeMeshIfNeeded();
		}
	}
}

void SpellSeedGraphic::ProcessSpellSeedGraphic()
{
	if (InterpolateParticles && PSys != NULL)
	{
		PSysProcessInfo info;
		info.Strength = 1.0f;
		PSys->Process(info);
	}
}

void SpellSeedGraphic::ChangeMeshIfNeeded()
{
	if (Game3dObject != NULL && SeedType == SPELL_SEED_TYPE_FLOCK_FLYING)
	{
		GMagicFlockFlyingInfo* info = dynamic_cast<GMagicFlockFlyingInfo*>(GMagicInfo::Infos[MAGIC_TYPE_FLOCK_FLYING]);
		if (info != NULL)
		{
			float alignment = GetPlayer() != NULL ? GetPlayer()->alignment->Value : 0.0f;
			Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(info->GetMeshFromAlignment(alignment)), NULL, NULL);
		}
	}
}

void SpellSeedGraphic::Update(const LHPoint& point, float scale, long elapsed_milliseconds)
{
	if (PSys != NULL)
	{
		PSys->SetOrigin(point);
		PSys->SetMagnitude(scale);
		PSysProcessInfo info;
		info.Strength = 1.0f;
		PSys->Process(info, elapsed_milliseconds);
	}
}

void SpellSeedGraphic::UpdateOnly(long elapsed_milliseconds)
{
	if (PSys != NULL)
	{
		PSysProcessInfo info;
		info.Strength = 1.0f;
		PSys->Process(info, elapsed_milliseconds);
	}
}

void SpellSeedGraphic::DrawUpdateAtPos(const LHMatrix& matrix, float scale)
{
	Size = scale;
	LHPoint point;
	ConvertFromCentrePos(MapCoords(matrix.GetPos()), &Pos, &point);
	Update(point, scale, LH3DTech::g_game_time_inc);
}

void SpellSeedGraphic::SetAutoUpdate(bool auto_update)
{
	InterpolateParticles = false;
}

bool32_t SpellSeedGraphic::IsSpellG3DObjectDrawn()
{
	return GetSpellSeedInfo()->DrawsMesh;
}

GPlayer* SpellSeedGraphic::GetPlayer()
{
	return Player.Get();
}

void SpellSeedGraphic::SetPlayer(GPlayer* player)
{
	GameThing::SetPlayer(player);
	Player = player;
	if (PSys != NULL)
	{
		PSys->SetPlayer(player);
	}
}

PARTICLE_TYPE SpellSeedGraphic::GetParticleType()
{
	return GetSpellSeedInfo()->ParticleType;
}

Game3DObject* SpellSeedGraphic::GetGame3DObject()
{
	return Game3dObject;
}

GSpellSeedInfo* SpellSeedGraphic::GetSpellSeedInfo() const
{
	return GSpellSeedInfo::GetInfo() + SeedType;
}

int SpellSeedGraphic::MoveMapObject(const MapCoords& coords)
{
	Pos = coords;
	MapCoords raised = coords;
	raised.altitude = raised.GetAltitude() + 1.0f;
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(raised, point);
	PSys->SetOriginAndMoveAllAtoms(point);
	return true;
}

int SpellSeedGraphic::ForDrawFXGetNumVertices()
{
	if (Game3dObject != NULL)
	{
		return Game3dObject->GetMesh()->GetVerticesCount();
	}
	return 0;
}

bool SpellSeedGraphic::ForDrawFXGetVertexPos(int index, LHPoint* pos)
{
	if (Game3dObject == NULL)
	{
		return false;
	}
	LH3DMesh* mesh = Game3dObject->GetMesh();
	if (mesh == NULL || index > mesh->GetVerticesCount())
	{
		return false;
	}

	LH3DSubMesh** submesh = mesh->GetListPtrSubmesh();
	LH3DSubMesh** submeshEnd = submesh + mesh->GetSubmeshCount();
	for (; submesh < submeshEnd; submesh++)
	{
		LH3DPrimitive** primitive = (*submesh)->GetListPtrPrimitive();
		LH3DPrimitive** primitiveEnd = primitive + (*submesh)->GetPrimitiveCount();
		for (; primitive < primitiveEnd; primitive++)
		{
			int vertexCount = (*primitive)->GetVerticesCount();
			if (index < vertexCount)
			{
				LH3DVertex* vertex = (*primitive)->GetListVertex() + index;
				pos->Set(vertex->position);
				Game3dObject->matrix.TransformPoint(*pos);
				return true;
			}
			index -= vertexCount;
		}
	}
	return false;
}

bool32_t SpellIcon::Save(GameOSFile& file)
{
	if (MultiMapFixed::Save(file))
	{
		file.WriteInfo(seed_info.Get());
		file.WriteIt(SpellCoords);
		file.WriteIt(SpecularColor);
		return true;
	}
	return false;
}

bool32_t SpellIcon::Load(GameOSFile& file)
{
	if (MultiMapFixed::Load(file))
	{
		file.ReadInfo((const GBaseInfo**)&seed_info);
		file.ReadIt(SpellCoords);
		file.ReadIt(SpecularColor);
		return true;
	}
	return false;
}

bool32_t SpellSeedGraphic::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(BandAlpha);
		file.ReadIt(BandScale);
		file.ReadIt(BandPos);
		file.ReadIt(InterpolateParticles);
		file.ReadIt(SeedType);
		file.ReadPtr((GameThing**)&Player);
		file.ReadIt(Size);
		file.ReadIt(power_up_type);
		return true;
	}
	return false;
}

bool32_t SpellSeedGraphic::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(BandAlpha);
		file.WriteIt(BandScale);
		file.WriteIt(BandPos);
		file.WriteIt(InterpolateParticles);
		file.WriteIt(SeedType);
		file.WritePtr(Player.Get());
		file.WriteIt(Size);
		file.WriteIt(power_up_type);
		return true;
	}
	return false;
}

void SpellSeedGraphic::ResolveLoad()
{
	CallVirtualFunctionsForCreation(Pos);
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}
