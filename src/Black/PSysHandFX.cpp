#include "GameTimeConstants.h"
#include "PSysHandFX.h"

#include <Lionhead/LH3DLib/development/LH3DGJAnimVolFX.h> /* For LH3DGJAnimVolFX::Release */
#include <Lionhead/LH3DLib/development/LH3DObject.h>      /* For LH3DObject::Release */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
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
// BW1W120 00c028b0 BW1M119 0198a69c
static GlobalTextures::VOL_FX_MAT_TYPE HandGlowMaterialType = GlobalTextures::VOL_FX_MAT_TYPE_3;
// BW1W120 0068deb0 BW1M119 inlined
static wchar_t* GetTribePowerText(TRIBE_TYPE tribe);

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
	: BandMesh(NULL), TribalPowerRing(NULL), BandScale(HAND_FX_BAND_SCALE), field_0x10(HAND_FX_BAND_FIELD_0X10),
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
	return PermBands.Count;
}

void PHandFX::AddPermBand(float delay)
{
	Band* band = NEW(269) Band(BandMesh, PermBands.Count + 1, delay, true, BandDuration, PermBandStartAlpha,
	                           PermBandEndAlpha, false, 0, 0);
	PermBands.InsertIntoList(band);
}

void PHandFX::AddTempBand(float delay)
{
	Band* band = NEW(274)
		Band(BandMesh, Bands.Count, delay, false, BandDuration, TempBandStartAlpha, TempBandEndAlpha, false, 0, 0);
	Bands.InsertIntoList(band);
}

void PHandFX::AddChargeBand(float fraction)
{
	float duration = ChargeDurationWeak + (ChargeDurationFull - ChargeDurationWeak) * fraction;
	float startAlpha = ChargeStartAlphaWeak + (ChargeStartAlphaFull - ChargeStartAlphaWeak) * fraction;
	float endAlpha = ChargeEndAlphaWeak + (ChargeEndAlphaFull - ChargeEndAlphaWeak) * fraction;
	Band* band = NEW(283) Band(BandMesh, Bands.Count, 0.0f, false, duration, (uint8_t)(long)startAlpha,
	                           (uint8_t)(long)endAlpha, false, 0, 0);
	Bands.InsertIntoList(band);
}

void PHandFX::DoRemoveFromHandVisual()
{
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
	options.Positional = false;
	options.AttachedObject = (Base*)this;
	options.SampleNumber = HAND_FX_SHAKE_SAMPLE;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	Band* band = NEW(304) Band(BandMesh, Bands.Count, 0.0f, false, ChargeDurationFull, ChargeStartAlphaFull,
	                           ChargeEndAlphaFull, true, 0, 0);
	Bands.InsertIntoList(band);
}

void PHandFX::RemovePermBand()
{
	if (PermBands.Count != 0)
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
		if (fraction <= 0.0f)
		{
			fraction = 0.0f;
		}
		else if (fraction >= 1.0f)
		{
			fraction = 1.0f;
		}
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
		else if (GlowScrollSpeed < 0.0f)
		{
			GlowScroll = fmodf(scroll, wrap) + wrap;
		}

		long  frame = (long)FloatToInt(GlowScroll) % GlowFrameCount;
		float uOffset = (frame % HAND_FX_GLOW_FRAMES_PER_ROW) * HAND_FX_GLOW_FRAME_SIZE;
		float vOffset = (frame / HAND_FX_GLOW_FRAMES_PER_ROW) * HAND_FX_GLOW_FRAME_SIZE;

		LH3DComplexObject*       handObject = hand->DynamicShadow;
		LH3DMesh*                mesh = handObject->GetMesh();
		static GJVector<UVCoord> savedUVs;
		long                     vertexTotal = 0;
		for (int i = 0; i < mesh->SubmeshCount; i++)
		{
			LH3DSubMesh* submesh = mesh->submeshes[i];
			for (int j = 0; j < submesh->NumPrimitives; j++)
			{
				vertexTotal += submesh->primitives_[j]->NumVertices;
			}
		}
		savedUVs.SetSize(vertexTotal);

		long saved = 0;
		for (i = 0; i < mesh->SubmeshCount; i++)
		{
			LH3DSubMesh* submesh = mesh->submeshes[i];
			for (int j = 0; j < submesh->NumPrimitives; j++)
			{
				LH3DPrimitive* primitive = submesh->primitives_[j];
				for (int k = 0; k < primitive->NumVertices; k++)
				{
					LH3DVertex* vertex = &primitive->Vertices[k];
					savedUVs[saved].U = vertex->uv.x;
					savedUVs[saved].V = vertex->uv.y;
					saved++;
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
		for (i = 0; i < mesh->SubmeshCount; i++)
		{
			LH3DSubMesh* submesh = mesh->submeshes[i];
			for (int j = 0; j < submesh->NumPrimitives; j++)
			{
				LH3DPrimitive* primitive = submesh->primitives_[j];
				for (int k = 0; k < primitive->NumVertices; k++)
				{
					LH3DVertex* vertex = &primitive->Vertices[k];
					vertex->uv.x = savedUVs[saved].U;
					vertex->uv.y = savedUVs[saved].V;
					saved++;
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
	if (fraction <= 0.0f)
	{
		fraction = 0.0f;
	}
	else if (fraction >= 1.0f)
	{
		fraction = 1.0f;
	}

	long     blend = (long)(fraction * HAND_FX_BAND_COLOUR_SCALE);
	uint32_t specular = LH3D_BLEND_COLOR(StartColour, EndColour, (blend & 0xff));
	Object->color = GGame::g_game->MyPlayer()->GetPlayerColour();
	long alpha = (long)(((float)EndAlpha - (float)StartAlpha) * fraction + (float)StartAlpha);
	Object->color = ((alpha & 0xff) << 24) | (Object->color & LH3D_COLOR_RGB_MASK);
	Object->specular = specular;

	LHMatrix matrix;
	matrix.SetScale(fx->BandScale);
	matrix._43 = Index * fx->BandSpacing + fx->BandHeight;
	if (fraction >= 1.0f)
	{
		float cosine = cosf(Angle);
		float sine = sinf(Angle);
		for (int row = 0; row < HAND_FX_BAND_ROTATED_ROWS; row++)
		{
			float* axes = &matrix.m[row * 3];
			float  x = axes[0];
			float  y = axes[1];
			axes[0] = x * cosine + y * sine;
			axes[1] = y * cosine - x * sine;
		}
	}
	matrix.PostMultiply(hand);

	if (fraction < 1.0f)
	{
		LHMatrix start;
		start.SetScale(fx->BandStartScale);
		start._43 = max(fx->BandStartDistance, LH3DTech::g_info_transform.NearClip + HAND_FX_BAND_NEAR_CLIP_MARGIN);
		start.PostMultiply(LH3DTech::g_camera_to_world);
		if (Attached)
		{
			for (int i = 0; i < HAND_FX_MATRIX_ENTRIES; i++)
			{
				Object->matrix.m[i] = (matrix.m[i] - start.m[i]) * fraction + start.m[i];
			}
		}
		else
		{
			LHPoint startPosition(start._41, start._42, start._43);
			LHPoint endPosition(matrix._41, matrix._42, matrix._43);
			float   startScale = LHPoint(start._21, start._22, start._23).GetNorme();
			float   endScale = LHPoint(matrix._21, matrix._22, matrix._23).GetNorme();
			LHPoint position = startPosition + (endPosition - startPosition) * fraction;
			Object->matrix = start;
			Object->matrix.NormaliseMatrixOnly();
			Object->matrix.SetTranslateOnly(LHPoint(0.0f, 0.0f, 0.0f));
			Object->matrix.ScaleMatrixOnly((endScale - startScale) * fraction + startScale);
			Object->matrix.SetTranslateOnly(position);
		}
	}
	else
	{
		Object->matrix = matrix;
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
			if (PermBands.Count == HAND_FX_MAX_PU_LEVEL)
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
			if (PermBands.Count == 0)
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
		AddTempBand((band + 1) * HAND_FX_BAND_PULSE_SPACING + delay);
	}
	GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SPELLPOWERUPBAND, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false,
	                                       false, AUDIO_SFX_BANK_TYPE_IN_GAME);
}

float PSysHandFX::GetPUPulseDuration()
{
	return HAND_FX_PU_PULSE_DURATION;
}

float PSysHandFX::GetPUPulseDelay()
{
	return HAND_FX_PU_PULSE_DELAY;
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
	LHMatrix& objectMatrix = Object->matrix;
	objectMatrix.m[0] *= Scale;
	objectMatrix.m[1] *= Scale;
	objectMatrix.m[2] *= Scale;
	objectMatrix.m[3] *= Scale;
	objectMatrix.m[4] *= Scale;
	objectMatrix.m[5] *= Scale;
	objectMatrix.m[6] *= Scale;
	objectMatrix.m[7] *= Scale;
	objectMatrix.m[8] *= Scale;
	Object->scale = scale * Scale;
	if (VolFX != NULL)
	{
		VolFX->Intensity = HAND_GLOW_INTENSITY * Power;
		VolFX->USpeed = HAND_GLOW_U_SPEED;
		VolFX->VSpeed = HAND_GLOW_V_SPEED;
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
		case HAND_GLOW_BODY_PART_LEFT_HAND:
		case HAND_GLOW_BODY_PART_RIGHT_HAND:
			bone = type == HAND_GLOW_BODY_PART_LEFT_HAND ? creature->GetLeftHand() : creature->RightHand;
			LH3DAnim::GetGraspPoint(matrices, creature->GetMesh(), grasp, bone);
			break;
		case HAND_GLOW_BODY_PART_BELLY:
			bone = creature->BellyBone;
			break;
		case HAND_GLOW_BODY_PART_HEAD:
			bone = creature->HeadBone;
			break;
		}

		LHMatrix matrix = matrices[bone];
		matrix.NormaliseMatrixOnly();
		if (type == HAND_GLOW_BODY_PART_LEFT_HAND || type == HAND_GLOW_BODY_PART_RIGHT_HAND)
		{
			matrix._41 = grasp.x;
			matrix._42 = grasp.y;
			matrix._43 = grasp.z;
		}
		else if (type == HAND_GLOW_BODY_PART_HEAD)
		{
			glow->Time += (int)LH3DTech::g_game_time_inc * HAND_GLOW_HEAD_SPIN_SPEED * MILLISECONDS_TO_SECONDS;
			float spin = glow->Time;
			matrix._11 = cosf(spin);
			matrix._12 = 0.0f;
			matrix._13 = sinf(spin);
			matrix._21 = 0.0f;
			matrix._22 = 1.0f;
			matrix._23 = 0.0f;
			matrix._31 = -sinf(spin);
			matrix._32 = 0.0f;
			matrix._33 = cosf(spin);
			matrix._41 = creature->DynamicShadow->matrix._41;
			matrix._42 = creature->DynamicShadow->matrix._42;
			matrix._43 = creature->DynamicShadow->matrix._43;
			matrix._42 += HAND_GLOW_HEAD_HEIGHT * creature->Size1 * HAND_GLOW_HEAD_HEIGHT_PER_SIZE;
		}

		float scale = HAND_GLOW_SHADOW_SCALE * creature->DynamicShadow->scale;
		matrix._11 *= scale;
		matrix._12 *= scale;
		matrix._13 *= scale;
		matrix._21 *= scale;
		matrix._22 *= scale;
		matrix._23 *= scale;
		matrix._31 = matrix._31 * scale * HAND_GLOW_MIRROR;
		matrix._32 = matrix._32 * scale * HAND_GLOW_MIRROR;
		matrix._33 = matrix._33 * scale * HAND_GLOW_MIRROR;
		glow->DrawAt(matrix, scale);
	}
}

void LH3DCreature::UpdateHandGlows(LHSoundAction action)
{
	HAND_GLOW_TYPE type = HAND_GLOW_TYPE_0;
	switch (action)
	{
	case SOUND_ACTION_CREED_GLOW_LEFT_0:
	case SOUND_ACTION_CREED_GLOW_LEFT_25:
	case SOUND_ACTION_CREED_GLOW_LEFT_50:
	case SOUND_ACTION_CREED_GLOW_LEFT_75:
	case SOUND_ACTION_CREED_GLOW_LEFT_100:
		type = HAND_GLOW_TYPE_0;
		break;
	case SOUND_ACTION_CREED_GLOW_RIGHT_0:
	case SOUND_ACTION_CREED_GLOW_RIGHT_25:
	case SOUND_ACTION_CREED_GLOW_RIGHT_50:
	case SOUND_ACTION_CREED_GLOW_RIGHT_75:
	case SOUND_ACTION_CREED_GLOW_RIGHT_100:
		type = HAND_GLOW_TYPE_2;
		break;
	case SOUND_ACTION_CREED_GLOW_CENTRE_0:
	case SOUND_ACTION_CREED_GLOW_CENTRE_25:
	case SOUND_ACTION_CREED_GLOW_CENTRE_50:
	case SOUND_ACTION_CREED_GLOW_CENTRE_75:
	case SOUND_ACTION_CREED_GLOW_CENTRE_100:
		type = HAND_GLOW_TYPE_1;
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
