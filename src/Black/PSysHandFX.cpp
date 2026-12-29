#include "GameTimeConstants.h"
#include "PSysHandFX.h"

#include <Lionhead/LH3DLib/development/LH3DGJAnimVolFX.h> /* For LH3DGJAnimVolFX::Release */
#include <Lionhead/LH3DLib/development/LH3DObject.h>      /* For LH3DObject::Release */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include <Lionhead/LH3DLib/development/LH3DMeshVertices.h> /* For LH3DMesh::GetVerticesCount */
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::g_game_time_inc */

#include "ColourConstants.h" /* For White */
#include "Audio.h"
#include "ControlHand.h"
#include "Creature3D.h"
#include "Game.h"
#include "Global.h"
#include "GJPrimitive.h"
#include "HelpText.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "PowerSpin.h"
#include "PSysGlobal.h" /* For PSysGlobal */

#define MILLISECONDS_TO_SECONDS 0.001f

const float PUPulseDuration = 2.4f;
const float PUPulseDelay = 2.1f;
const float ReversedBandDuration = 1.0f;
const float ReversedBandSpacing = 0.1f;
const float TempBandSpacing = 0.1f;
const float HandGlowUSpeed = 2.0f;
const float HandGlowVSpeed = 0.2f;
const float HandGlowIntensity = 2.0f;
const float HandGlowHeadHeight = 1.3f;
const float HandGlowHeadSpinSpeed = 1.0f;
const float HandGlowShadowScale = 1.0f;

// BW1W120 00c028b0 BW1M119 0198a69c
static GlobalTextures::VOL_FX_MAT_TYPE HandGlowMaterialType = GlobalTextures::VOL_FX_MAT_TYPE_3;

// BW1W120 0068deb0 BW1M119 inlined
static wchar_t* GetTribePowerText(TRIBE_TYPE tribe)
{
	if (tribe <= -1 || tribe >= TRIBE_TYPE_LAST)
	{
		return NULL;
	}
	return HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TRIBEPOWER_01 + tribe);
}

HandFX* PSysHandFX::CreateHandFX()
{
	PHandFX* fx = NEW(147) PHandFX();
	fx->LoadBandMesh();
	return (HandFX*)fx;
}

void PHandFX::Release()
{
	if (this != NULL)
	{
		this->~PHandFX();
		operator delete(this);
	}
}

PHandFX::Band::Band(LH3DMesh* mesh, long index, float delay, bool attached, float duration, uint8_t start_alpha,
                    uint8_t end_alpha, bool reversed, unsigned long start_colour, unsigned long end_colour)
{
	Previous = NULL;
	Next = NULL;
	Index = index;
	Delay = delay;
	Attached = attached;
	Duration = duration;
	StartAlpha = start_alpha;
	EndAlpha = end_alpha;
	StartColour = start_colour;
	EndColour = end_colour;
	Reversed = reversed;
	Object = NULL;
	Angle = 0.0f;
	Age = 0.0f;
	Finished = false;
	field_0x45 = 0;
	Object = LH3DObject::Create(LH3DObject::STATIC);
	Object->SetMesh(mesh, NULL, NULL);
}

PHandFX::Band::~Band()
{
	if (Object != NULL)
	{
		Object->Release();
		Object = NULL;
	}
}

PHandFX::PHandFX()
	: BandMesh(NULL), TribalPowerRing(NULL), BandScale(HAND_FX_BAND_SCALE), field_0x10(100.0f),
	  BandSpinSpeed(HAND_FX_BAND_SPIN_SPEED), BandHeight(HAND_FX_BAND_HEIGHT), BandSpacing(HAND_FX_BAND_SPACING),
	  ChargeEndAlphaWeak(HAND_FX_CHARGE_END_ALPHA_WEAK), ChargeStartAlphaWeak(HAND_FX_CHARGE_START_ALPHA_WEAK),
	  ChargeEndAlphaFull(HAND_FX_CHARGE_END_ALPHA_FULL), ChargeStartAlphaFull(HAND_FX_CHARGE_START_ALPHA_FULL),
	  ChargeDurationWeak(HAND_FX_CHARGE_DURATION_WEAK), ChargeDurationFull(HAND_FX_CHARGE_DURATION_FULL),
	  ChargeIntervalWeak(HAND_FX_CHARGE_INTERVAL_WEAK), ChargeIntervalFull(HAND_FX_CHARGE_INTERVAL_FULL),
	  TempBandEndAlpha(HAND_FX_TEMP_BAND_END_ALPHA), TempBandStartAlpha(HAND_FX_TEMP_BAND_START_ALPHA),
	  PermBandEndAlpha(HAND_FX_PERM_BAND_END_ALPHA), PermBandStartAlpha(HAND_FX_PERM_BAND_START_ALPHA),
	  BandDuration(HAND_FX_BAND_DURATION), ChargeTimer(0.0f), WasCharging(false), IsCharging(false)
{
	GlowTexture = NULL;
	GlowMaterial = NULL;
	HandGlowAmount = 0.0f;
	GlowScroll = 0.0f;
	GlowFrameCount = HAND_FX_GLOW_FRAME_COUNT;
	GlowScrollSpeed = HAND_FX_GLOW_SCROLL_SPEED;
	BandStartDistance = HAND_FX_BAND_START_DISTANCE;
	BandStartScale = HAND_FX_BAND_START_SCALE;
}

PHandFX::~PHandFX()
{
	if (BandMesh != NULL)
	{
		BandMesh = NULL;
	}
	while (PermBands.First != NULL)
	{
		PermBands.DeleteFromList(PermBands.First);
	}
	while (Bands.First != NULL)
	{
		Bands.DeleteFromList(Bands.First);
	}
}

void PHandFX::LoadBandMesh()
{
	if (BandMesh == NULL)
	{
		MaterialProperties props;
		props.ApplyToMesh = true;
		props.Transparent = true;
		props.Additive = true;
		props.cull = true;
		props.AlphaBlend = false;
		BandMesh = GJUtils::GetSharedMesh(".\\data\\spells\\meshes\\Power_Up_Band.L3d", props);
	}
}

uint32_t PHandFX::GetPULevel()
{
	return PermBands.GetCount();
}

void PHandFX::AddPermBand(float delay)
{
	Band* band = NEW(269) Band(BandMesh, PermBands.GetCount() + 1, delay, true, BandDuration, PermBandStartAlpha,
	                           PermBandEndAlpha, false, 0, 0);
	PermBands.InsertIntoList(band);
}

void PHandFX::AddTempBand(float delay)
{
	Band* band = NEW(274)
		Band(BandMesh, Bands.GetCount(), delay, false, BandDuration, TempBandStartAlpha, TempBandEndAlpha, false, 0, 0);
	Bands.InsertIntoList(band);
}

void PHandFX::AddChargeBand(float fraction)
{
	float duration = ChargeDurationWeak + (ChargeDurationFull - ChargeDurationWeak) * fraction;
	float startAlpha = ChargeStartAlphaWeak + (ChargeStartAlphaFull - ChargeStartAlphaWeak) * fraction;
	float endAlpha = ChargeEndAlphaWeak + (ChargeEndAlphaFull - ChargeEndAlphaWeak) * fraction;
	Band* band = NEW(283) Band(BandMesh, Bands.GetCount(), 0.0f, false, duration, (uint8_t)(long)startAlpha,
	                           (uint8_t)(long)endAlpha, false, 0, 0);
	Bands.InsertIntoList(band);
}

void PHandFX::DoRemoveFromHandVisual()
{
	float                duration = ChargeDurationFull;
	uint8_t              startAlpha = ChargeStartAlphaFull;
	uint8_t              endAlpha = ChargeEndAlphaFull;
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
	options.SampleNumber = HAND_FX_SHAKE_SAMPLE;
	options.AttachedObject = (Base*)this;
	options.Positional = false;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	Band* band = NEW(304) Band(BandMesh, Bands.GetCount(), 0.0f, false, duration, startAlpha, endAlpha, true, 0, 0);
	Bands.InsertIntoList(band);
}

void PHandFX::AddReversedBands()
{
	float delay = 0.0f;
	for (int band = 0; band < HAND_FX_REVERSED_BAND_COUNT; band++)
	{
		Band* newBand =
			NEW(322) Band(BandMesh, Bands.GetCount() * HAND_FX_REVERSED_BAND_INDEX_STEP, delay, false,
		                  ReversedBandDuration, HAND_FX_REVERSED_BAND_START_ALPHA, HAND_FX_REVERSED_BAND_END_ALPHA,
		                  true, HAND_FX_REVERSED_BAND_COLOUR, HAND_FX_REVERSED_BAND_COLOUR);
		Bands.InsertIntoList(newBand);
		delay += ReversedBandSpacing;
	}
}

void PHandFX::RemovePermBand()
{
	if (PermBands.GetCount() != 0)
	{
		PermBands.DeleteFromList(PermBands.First);
	}
}

void PHandFX::RemoveAllPermBands()
{
	while (PermBands.First != NULL)
	{
		PermBands.DeleteFromList(PermBands.First);
	}
}

void PHandFX::Draw(float time)
{
	GInterface*       my_interface = GGame::g_game->MyInterface();
	GInterfaceStatus* status = my_interface->status;
	CHand*            hand = my_interface->hand.Get();
	GPlayer*          player = status->GetPlayer();
	LHMatrix          handMatrix = hand->TransformedMatrices[0];

	HandGlowAmount = 0.0f;
	if (status->HandHoldingSomething)
	{
		Object* object = status->GetFirstObjectInCurrentHand();
		if (object->info->type == OBJECT_TYPE_MAGIC || object->info->type == OBJECT_TYPE_MAGIC_LIVING ||
		    object->IsSpellSeed() != NULL)
		{
			HandGlowAmount = HAND_FX_HELD_OBJECT_GLOW;
		}
	}

	WasCharging = IsCharging;
	IsCharging = player->GetHasSpellCharging(status);
	bool startedCharging = false;
	if (!WasCharging && IsCharging)
	{
		startedCharging = true;
	}
	else if (WasCharging && !IsCharging)
	{
		my_interface->StopImmersion(IMMERSION_EFFECT_TYPE_MISC_HEART);
	}

	if (IsCharging)
	{
		ChargeTimer += time;
		float fraction = player->GetSpellChargingFraction(status);
		fraction = CLAMPED(fraction, 0.0f, 1.0f);
		if (startedCharging || (ChargeIntervalFull - ChargeIntervalWeak) * fraction + ChargeIntervalWeak < ChargeTimer)
		{
			ChargeTimer = 0.0f;
			AddChargeBand(fraction);
		}
		if (!my_interface->IsImmersionPlaying(IMMERSION_EFFECT_TYPE_MISC_HEART))
		{
			float heart = fraction - HAND_FX_HEART_THRESHOLD;
			if (heart < 0.0f)
			{
				heart = 0.0f;
			}
			my_interface->SetPeriodAndDurationKeepingRatio(IMMERSION_EFFECT_TYPE_MISC_HEART, heart);
			my_interface->StartImmersion(IMMERSION_EFFECT_TYPE_MISC_HEART, 1);
		}
	}

	if (HandGlowAmount > HAND_FX_GLOW_VISIBLE)
	{
		if (GlowMaterial == NULL)
		{
			GlowTexture = GJUtils::CreateSharedTexture(HAND_FX_GLOW_TEXTURE_PATH);
			GlowMaterial = LH3DRender::CreateMaterial(
				LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, GlowTexture);
		}

		float wrap = (float)(GlowFrameCount * 2);
		float scroll = time * GlowScrollSpeed + GlowScroll;
		GlowScroll = scroll;
		if (GlowScrollSpeed > 0.0f)
		{
			if (scroll > wrap)
			{
				GlowScroll = fmodf(scroll, wrap);
			}
		}
		else if (scroll < 0.0f)
		{
			GlowScroll = fmodf(scroll, wrap) + wrap;
		}

		long  frame = (long)FloatToInt(GlowScroll) % GlowFrameCount;
		float uOffset = (frame % HAND_FX_GLOW_FRAMES_PER_ROW) * HAND_FX_GLOW_FRAME_SIZE;
		float vOffset = (frame / HAND_FX_GLOW_FRAMES_PER_ROW) * HAND_FX_GLOW_FRAME_SIZE;

		LH3DComplexObject*       handObject = hand->DynamicShadow;
		LH3DMesh*                mesh = handObject->GetMesh();
		static GJVector<UVCoord> savedUVs;
		savedUVs.SetSize(mesh->GetVerticesCount());

		long         saved = 0;
		LH3DSubMesh* submesh = *mesh->GetListPtrSubmesh();
		LH3DSubMesh* submeshEnd = submesh + mesh->GetSubmeshCount();
		for (; submesh < submeshEnd; submesh++)
		{
			LH3DPrimitive* primitive = *submesh->GetListPtrPrimitive();
			LH3DPrimitive* primitiveEnd = primitive + submesh->GetPrimitiveCount();
			for (; primitive < primitiveEnd; primitive++)
			{
				LH3DVertex* vertex = primitive->GetListVertex();
				LH3DVertex* vertexEnd = vertex + primitive->GetVerticesCount();
				for (; vertex < vertexEnd; vertex++)
				{
					UVCoord& savedUV = savedUVs[saved++];
					savedUV.U = vertex->uv.x;
					savedUV.V = vertex->uv.y;
					vertex->uv.x = vertex->uv.x * HAND_FX_GLOW_FRAME_SIZE + uOffset;
					vertex->uv.y = vertex->uv.y * HAND_FX_GLOW_FRAME_SIZE + vOffset;
				}
			}
		}

		uint32_t savedColour = handObject->color;
		handObject->color = ((uint32_t)(long)(HandGlowAmount * HAND_FX_COLOUR_MAX) & 0xff) << 24 |
		                    (player->GetPlayerColour() & LH3D_COLOR_RGB_MASK);
		LH3DRender::SetMaterial(GlowMaterial, 0);
		LH3DRender::g_b_do_update_material = false;
		handObject->Draw();
		LH3DRender::g_b_do_update_material = true;
		handObject->color = savedColour;

		saved = 0;
		submesh = *mesh->GetListPtrSubmesh();
		submeshEnd = submesh + mesh->GetSubmeshCount();
		for (; submesh < submeshEnd; submesh++)
		{
			LH3DPrimitive* primitive = *submesh->GetListPtrPrimitive();
			LH3DPrimitive* primitiveEnd = primitive + submesh->GetPrimitiveCount();
			for (; primitive < primitiveEnd; primitive++)
			{
				LH3DVertex* vertex = primitive->GetListVertex();
				LH3DVertex* vertexEnd = vertex + primitive->GetVerticesCount();
				for (; vertex < vertexEnd; vertex++)
				{
					UVCoord& savedUV = savedUVs[saved++];
					vertex->uv.x = savedUV.U;
					vertex->uv.y = savedUV.V;
				}
			}
		}
	}

	if (BandMesh == NULL)
	{
		LoadBandMesh();
	}
	if (BandMesh != NULL)
	{
		for (Band* permBand = PermBands.First; permBand != NULL; permBand = permBand->Next)
		{
			permBand->Draw(this, time, handMatrix);
		}
		Band* band = Bands.First;
		while (band != NULL)
		{
			Band* next = band->Next;
			if (band->Finished == true)
			{
				Bands.DeleteFromList(band);
			}
			else
			{
				band->Draw(this, time, handMatrix);
			}
			band = next;
		}
	}
}

void PHandFX::Band::Draw(PHandFX* fx, float time, const LHMatrix& hand)
{
	Age += time;
	float elapsed = Age - Delay;
	if (elapsed <= 0.0f)
	{
		return;
	}

	Angle = fmodf((Index * HAND_FX_BAND_SPIN_STAGGER + 1.0f) * fx->BandSpinSpeed * time + Angle, TWO_PI);
	float fraction = elapsed / Duration;
	if (fraction > 1.0f)
	{
		Finished = true;
	}
	if (Reversed)
	{
		fraction = 1.0f - fraction;
	}
	fraction = CLAMPED(fraction, 0.0f, 1.0f);

	long     blend = (long)(fraction * HAND_FX_BAND_COLOUR_SCALE);
	uint32_t specular = LH3D_BLEND_COLOR(StartColour, EndColour, (blend & 0xff));
	Object->color = GGame::g_game->MyPlayer()->GetPlayerColour();
	long alpha = (long)(GJUtils::Linterp((float)StartAlpha, (float)EndAlpha, fraction));
	Object->color = ((alpha & 0xff) << 24) | (Object->color & LH3D_COLOR_RGB_MASK);
	Object->specular = specular;

	LHMatrix matrix;
	matrix.SetIdentity();
	matrix.ScaleMatrixOnly(fx->BandScale);
	matrix.GetPos().z += Index * fx->BandSpacing + fx->BandHeight;
	if (fraction >= 1.0f)
	{
		matrix.PostRotateZ(Angle);
	}
	matrix.PostMultiply(hand);

	if (fraction < 1.0f)
	{
		LHMatrix start;
		start.SetIdentity();
		start.GetPos().z +=
			max(fx->BandStartDistance, LH3DTech::g_info_transform.NearClip + HAND_FX_BAND_NEAR_CLIP_MARGIN);
		start.ScaleMatrixOnly(fx->BandStartScale);
		start.PostMultiply(LH3DTech::g_camera_to_world);
		if (Attached == true)
		{
			LHMatrix blended;
			blended.SetBlend(start, matrix, fraction);
			Object->matrix.Set(blended);
		}
		else
		{
			LHPoint startPosition(start.GetPos());
			LHPoint endPosition(matrix.GetPos());
			float   startScale = start.GetVectorY().GetNorme();
			float   endScale = matrix.GetVectorY().GetNorme();
			LHPoint position;
			GJUtils::Linterp(startPosition, endPosition, fraction, &position);
			LHMatrix scaled;
			scaled.Set(start);
			scaled.NormaliseMatrixOnly();
			scaled.SetTranslateOnly(LHPoint(0.0f, 0.0f, 0.0f));
			scaled.ScaleMatrixOnly(GJUtils::Linterp(startScale, endScale, fraction));
			scaled.SetTranslateOnly(position);
			Object->matrix.Set(scaled);
		}
	}
	else
	{
		Object->matrix.Set(matrix);
	}
	Object->DrawWithClipping();
}

void PHandFX::DrawHandFX()
{
	float time;
	if (GGame::g_game->GameFlags & GAME_FLAG_PAUSED)
	{
		time = 0.0f;
	}
	else
	{
		time = (int)LH3DTech::g_game_time_inc * MILLISECONDS_TO_SECONDS;
	}
	Draw(time);
}

void PHandFX::SetPULevel(long level, bool charging)
{
	long difference = level - GetPULevel();
	if (difference > 0)
	{
		for (long added = 0; added < difference; added++)
		{
			if (PermBands.GetCount() == HAND_FX_MAX_PU_LEVEL)
			{
				break;
			}
			AddPermBand(charging ? PSysHandFX::GetPUPulseDuration() : 0.0f);
		}
	}
	else if (difference < 0)
	{
		for (long removed = 0; removed < -difference; removed++)
		{
			if (PermBands.GetCount() == 0)
			{
				break;
			}
			RemovePermBand();
		}
	}
}

void PHandFX::AddSpellToHandVisuals(bool charging)
{
	float delay = charging ? PSysHandFX::GetPUPulseDuration() : 0.0f;
	for (int band = 0; band < HAND_FX_MAX_PU_LEVEL; band++)
	{
		AddTempBand((band + 1) * TempBandSpacing + delay);
	}
	GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SPELLPOWERUPBAND, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false,
	                                       false, AUDIO_SFX_BANK_TYPE_IN_GAME);
}

float PSysHandFX::GetPUPulseDuration()
{
	return PUPulseDuration;
}

float PSysHandFX::GetPUPulseDelay()
{
	return PUPulseDelay;
}

void PSysHandFX::CreateTribalPowerColumn(TRIBE_TYPE type, const LHPoint& position, unsigned long colour)
{
	PowerSpinRunner::Create(GetTribePowerText(type), position, LH3DColor(colour), false);
}

void PHandFX::StartTribalPowerRing(TRIBE_TYPE tribe)
{
	StopTribalPowerRing();
	LHPoint   position = LH3DTech::g_camera_to_world.GetPos();
	LH3DColor colour(GGame::g_game->MyPlayer()->GetPlayerColour() | HAND_FX_OPAQUE);
	TribalPowerRing = PowerSpinRunner::Create(GetTribePowerText(tribe), position, colour, true);
}

void PHandFX::StopTribalPowerRing()
{
	if (TribalPowerRing != NULL)
	{
		delete TribalPowerRing;
		TribalPowerRing = NULL;
	}
}

void PHandFX::ReleaseOrCreateTribalPowerRing(TRIBE_TYPE tribe)
{
	GInterface*      myInterface = GGame::g_game->MyInterface();
	LHPoint          handPosition = myInterface->hand.Get()->position;
	PowerSpinRunner* ring = TribalPowerRing;
	if (ring != NULL)
	{
		ring->Held = false;
		ring->Time = 0.0f;
		ring->Target = handPosition;
		TribalPowerRing = NULL;
		return;
	}
	PSysHandFX::CreateTribalPowerColumn(tribe, handPosition, GGame::g_game->MyPlayer()->GetPlayerColour());
}

HandGlow::HandGlow()
{
	Power = 1.0f;
	Scale = 1.0f;
	Time = 0.0f;
	Object = LH3DObject::Create(LH3DObject::STATIC);
	Object->SetMesh(LH3DMesh::GetPackedMesh(HAND_GLOW_MESH), NULL, NULL);
	Object->SetEnvMap(LH3DObject::ENV_MAP_TYPE_DEFAULT);
	VolFX = LH3DGJAnimVolFX::Create(Object, GlobalTextures::GetAnimVolFXMaterial(HandGlowMaterialType));
}

HandGlow::~HandGlow()
{
	if (Object != NULL)
	{
		Object->Release();
		Object = NULL;
	}
	if (VolFX != NULL)
	{
		VolFX->Release();
		VolFX = NULL;
	}
}

void HandGlow::DrawAt(const LHMatrix& matrix, float scale)
{
	Object->matrix = matrix;
	Object->matrix.ScaleMatrixOnly(Scale);
	Object->scale = scale * Scale;
	if (VolFX != NULL)
	{
		VolFX->Intensity = HandGlowIntensity * Power;
		VolFX->SetUSpeed(HandGlowUSpeed);
		VolFX->SetVSpeed(HandGlowVSpeed);
		VolFX->Material = GlobalTextures::GetAnimVolFXMaterial(HandGlowMaterialType);
		VolFX->Update(LH3DTech::g_delta_time * MILLISECONDS_TO_SECONDS);
		VolFX->AddDrawing();
	}
}

void HandGlow::SetPower(float power)
{
	Power = power;
}

void HandGlow::SetScale(float scale)
{
	Scale = scale;
}

float HandGlow::GetPower()
{
	return Power;
}

float HandGlow::GetScale()
{
	return Scale;
}

HandGlows* HandGlows::Create()
{
	return NEW(925) HandGlows();
}

void HandGlows::Release()
{
	if (this != NULL)
	{
		DeleteAll();
		operator delete(this);
	}
}

HandGlows::HandGlows()
{
	for (int type = 0; type < HAND_GLOW_TYPE_LAST; type++)
	{
		Glows[type] = NULL;
	}
}

void HandGlows::DeleteAll()
{
	for (int type = 0; type < HAND_GLOW_TYPE_LAST; type++)
	{
		if (Glows[type] != NULL)
		{
			delete Glows[type];
			Glows[type] = NULL;
		}
	}
}

void HandGlows::Stop(HAND_GLOW_TYPE type)
{
	if (Glows[type] != NULL)
	{
		delete Glows[type];
		Glows[type] = NULL;
	}
}

void HandGlows::Start(HAND_GLOW_TYPE type)
{
	if (Glows[type] == NULL)
	{
		Glows[type] = HandGlow::Create();
	}
}

void HandGlows::SetScalePowerTime(HAND_GLOW_TYPE type, float scale, float power, float time)
{
	if (power == 0.0f)
	{
		Stop(type);
		return;
	}
	if (Glows[type] == NULL)
	{
		Start(type);
	}
	Glows[type]->SetPower(power);
	Glows[type]->SetScale(scale);
}

void HandGlows::GetScalePower(HAND_GLOW_TYPE type, float* scale, float* power)
{
	if (type >= 0 && type < HAND_GLOW_TYPE_LAST && Glows[type] != NULL)
	{
		*scale = Glows[type]->GetScale();
		*power = Glows[type]->GetPower();
		return;
	}
	*power = 0.0f;
	*scale = 0.0f;
}

bool HandGlows::IsAnyActive()
{
	for (int type = 0; type < HAND_GLOW_TYPE_LAST; type++)
	{
		if (Glows[type] != NULL && Glows[type]->GetPower() > 0.0f)
		{
			return true;
		}
	}
	return false;
}

void HandGlows::Draw(LH3DCreature* creature)
{
	for (int type = 0; type < HAND_GLOW_TYPE_LAST; type++)
	{
		HandGlow* glow = Glows[type];
		if (glow == NULL)
		{
			continue;
		}

		LHMatrix* matrices = creature->TransformedMatrices;
		long      bone = 0;
		LHPoint   grasp;
		switch (type)
		{
		case HAND_GLOW_TYPE_LEFT_HAND:
		case HAND_GLOW_TYPE_RIGHT_HAND:
			bone = type == HAND_GLOW_TYPE_LEFT_HAND ? creature->GetLeftHand() : creature->RightHand;
			LH3DAnim::GetGraspPoint(matrices, creature->GetMesh(), grasp, bone);
			break;
		case HAND_GLOW_TYPE_BELLY:
			bone = creature->BellyBone;
			break;
		case HAND_GLOW_TYPE_HEAD:
			bone = creature->HeadBone;
			break;
		}

		LHMatrix matrix = matrices[bone];
		matrix.NormaliseMatrixOnly();
		if (type == HAND_GLOW_TYPE_LEFT_HAND || type == HAND_GLOW_TYPE_RIGHT_HAND)
		{
			matrix.SetTranslateOnly(grasp);
		}
		else if (type == HAND_GLOW_TYPE_HEAD)
		{
			glow->Time += (int)LH3DTech::g_game_time_inc * HandGlowHeadSpinSpeed * MILLISECONDS_TO_SECONDS;
			float spin = glow->Time;
			matrix.SetRotationY(spin);
			matrix.SetTranslateOnly(creature->DynamicShadow->matrix.GetPos());
			matrix.GetPos().y += HandGlowHeadHeight * creature->Size1 * HAND_GLOW_HEAD_HEIGHT_PER_SIZE;
		}

		float scale = HandGlowShadowScale * creature->DynamicShadow->scale;
		matrix.ScaleMatrixOnly(scale);
		matrix.PreScale(1.0f, 1.0f, HAND_GLOW_MIRROR);
		glow->DrawAt(matrix, scale);
	}
}

void LH3DCreature::UpdateHandGlows(LHSoundAction action)
{
	HAND_GLOW_TYPE type = HAND_GLOW_TYPE_LEFT_HAND;
	switch (action)
	{
	case SOUND_ACTION_CREED_GLOW_LEFT_0:
	case SOUND_ACTION_CREED_GLOW_LEFT_25:
	case SOUND_ACTION_CREED_GLOW_LEFT_50:
	case SOUND_ACTION_CREED_GLOW_LEFT_75:
	case SOUND_ACTION_CREED_GLOW_LEFT_100:
		type = HAND_GLOW_TYPE_LEFT_HAND;
		break;
	case SOUND_ACTION_CREED_GLOW_RIGHT_0:
	case SOUND_ACTION_CREED_GLOW_RIGHT_25:
	case SOUND_ACTION_CREED_GLOW_RIGHT_50:
	case SOUND_ACTION_CREED_GLOW_RIGHT_75:
	case SOUND_ACTION_CREED_GLOW_RIGHT_100:
		type = HAND_GLOW_TYPE_RIGHT_HAND;
		break;
	case SOUND_ACTION_CREED_GLOW_CENTRE_0:
	case SOUND_ACTION_CREED_GLOW_CENTRE_25:
	case SOUND_ACTION_CREED_GLOW_CENTRE_50:
	case SOUND_ACTION_CREED_GLOW_CENTRE_75:
	case SOUND_ACTION_CREED_GLOW_CENTRE_100:
		type = HAND_GLOW_TYPE_BELLY;
		break;
	}

	float level = 0.0f;
	switch (action)
	{
	case SOUND_ACTION_CREED_GLOW_LEFT_0:
	case SOUND_ACTION_CREED_GLOW_RIGHT_0:
	case SOUND_ACTION_CREED_GLOW_CENTRE_0:
		level = 0.0f;
		break;
	case SOUND_ACTION_CREED_GLOW_LEFT_25:
	case SOUND_ACTION_CREED_GLOW_RIGHT_25:
	case SOUND_ACTION_CREED_GLOW_CENTRE_25:
		level = 0.25f;
		break;
	case SOUND_ACTION_CREED_GLOW_LEFT_50:
	case SOUND_ACTION_CREED_GLOW_RIGHT_50:
	case SOUND_ACTION_CREED_GLOW_CENTRE_50:
		level = 0.5f;
		break;
	case SOUND_ACTION_CREED_GLOW_LEFT_75:
	case SOUND_ACTION_CREED_GLOW_RIGHT_75:
	case SOUND_ACTION_CREED_GLOW_CENTRE_75:
		level = 0.75f;
		break;
	case SOUND_ACTION_CREED_GLOW_LEFT_100:
	case SOUND_ACTION_CREED_GLOW_RIGHT_100:
	case SOUND_ACTION_CREED_GLOW_CENTRE_100:
		level = 1.0f;
		break;
	}

	if (Glows == NULL)
	{
		Glows = HandGlows::Create();
	}
	if (level == 0.0f)
	{
		Glows->Stop(type);
		return;
	}
	Glows->Start(type);
	Glows->SetScalePowerTime(type, HAND_GLOW_FULL_SCALE, level + level, HAND_GLOW_FULL_TIME);
}
