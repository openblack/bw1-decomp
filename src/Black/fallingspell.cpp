#include "GameTimeConstants.h"
#include "WhiteColour.h"

#include "FallingSpell.h"

#include <Lionhead/LH3DLib/development/LH3DCamera.h>        /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DAtmos.h>         /* For LH3DAtmos, LH3D_ATMOS_BUFFER_SHARED */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For class LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For g_smoke_mat */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For angle_correct, TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For class LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>        /* For class LH3DSprite */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For class LH3DTech */
#include <Lionhead/LH3DLib/development/LHCoord.h>           /* For struct LHCoord */
#include <Lionhead/LH3DLib/development/LHPoint.h>           /* For struct LHPoint */
#include <Lionhead/LH3DLib/development/LHVideoPlayer.h>     /* For class LHVideoPlayer */
#include <Lionhead/LH3DLib/development/LH3DMem.h>           /* For LH3DMem::Alloc */
#include <Lionhead/LHAudio/ver7.0/LH_AudioSystem.h>         /* For LH_AudioSystem */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>   /* For LH_SamplePlayOptions */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>                /* For LHFileLength, LHLoadData */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For LHSys::TheSystem */

#include "Audio.h"                       /* For AUDIO_SFX_BANK_TYPE */
#include "Base.h"                        /* For class Base */
#include "CreatureAction.h"              /* For class CreatureFalling */
#include "Creature.h"                    /* For class Creature */
#include "Game.h"                        /* For GGame */
#include "GameVideo.h"                   /* For EnterVideoSection */
#include "Global.h"                      /* For GGlobal */
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include "PSysHandFX.h"                  /* For HandGlows */
#include "Rand.h"                        /* For GRand */
#include "Temple.h"                      /* For Temple */

#include <chlasm/LHSample.h>      /* For LH_SAMPLE_G_CREED_01 */
#include <chlasm/ScriptSfxEnum.h> /* For LH_SCRIPT_SAMPLE_SCREENRUMBLE */
#include <math.h>                 /* For fabs */

float WrapQuarter(float value)
{
	value = fabsf(value);
	return ((value - (int)value) * 0.25f) + 0.25f;
}

float WrapHalf(float value)
{
	value = fabsf(value);
	return (value - (int)value) * 0.25f + 0.5f;
}

inline CreatureFalling::CreatureFalling(LH3DCreature& other, const LHPoint& pos, void* data)
	: LH3DCreature(other, pos, data)
{
}

void LightBurst::Init()
{
	for (int i = 0; i < LIGHT_BURST_RAY_COUNT; i++)
	{
		Speed[i] = (GRand::LocalFloatRand(1.0f)) + 0.5f;
		Angle[i] = Random(0.0f, TWO_PI);
		Drift[i] = Random(2.0f, 20.0f);
		if (Random(0.0f, 1.0f) < 0.5f)
			Drift[i] = -Drift[i];
		Spin[i] = Random(-0.8f, 0.8f);
		if (GRand::LocalRand(16) < 2)
			Speed[i] *= 1.4f;
		if (GRand::LocalRand(16) < 1)
			Speed[i] *= 5.0f / 7.0f;
	}
}

void LightBurst::Draw(float x, float y, float depth, float size, float angle, float spin, const LH3DColor& colour)
{
	unsigned long fade = *(uint32_t*)&colour & LH3D_COLOR_ALPHA_MASK;
	LHPoint       point;

	LH3DTech::Get3DPointFromScreen(LHCoord((int)x, (int)y), point, depth);

	long*      indices = LH3DAtmos::v_idx[LH3D_ATMOS_BUFFER_SHARED];
	LHPoint*   points = LH3DAtmos::v_pnt[LH3D_ATMOS_BUFFER_SHARED];
	LH3DColor* colours = LH3DAtmos::v_col[LH3D_ATMOS_BUFFER_SHARED];
	float*     uvs = LH3DAtmos::v_uv[LH3D_ATMOS_BUFFER_SHARED];

	spin *= spin;
	float pulseRate = spin * QUARTER_PI_F;
	spin = 1.0f - spin;
	spin = CLAMPED(spin, 0.0f, 1.0f);

	for (int i = 0; i < LIGHT_BURST_RAY_COUNT;)
	{
		*indices++ = i * 2;
		*indices++ = i * 2 + 1;
		int next = i + 1;
		*indices++ = (next & (LIGHT_BURST_RAY_COUNT - 1)) * 2 + 1;

		*points++ = point;

		int   ray = i & (LIGHT_BURST_RAY_COUNT - 1);
		float radius = size * (Speed[ray] + sin(angle * Drift[ray] + Angle[ray]) * Spin[ray]);
		float pulse = fabs(sin(next * pulseRate));
		radius = (((pulse * pulse) * 4.0f) * radius) * spin + (1.0f - spin) * radius;

		float   rayAngle = (float)i * (2.0f * PI_F / LIGHT_BURST_RAY_COUNT) + angle;
		LHCoord coord((int)(sin(rayAngle) * radius + x), (int)(cos(rayAngle) * radius + y));
		LH3DTech::Get3DPointFromScreen(coord, *points, depth);
		points++;

		float u = (float)i / LIGHT_BURST_RAY_COUNT;
		*colours++ = colour;
		*colours++ = LH3DColor(fade);
		*uvs++ = WrapHalf(u);
		*uvs++ = WrapQuarter(angle * 0.4f);
		*uvs++ = WrapHalf(u);
		*uvs++ = WrapQuarter(angle * 0.4f + 1.0f);

		i = next;
	}

	LH3DTech::Draw3DWorldTriangle(LIGHT_BURST_RAY_COUNT * 2, LH3DAtmos::v_pnt[LH3D_ATMOS_BUFFER_SHARED],
	                              LH3DAtmos::v_col[LH3D_ATMOS_BUFFER_SHARED], LH3DAtmos::v_uv[LH3D_ATMOS_BUFFER_SHARED],
	                              LIGHT_BURST_RAY_COUNT, LH3DAtmos::v_idx[LH3D_ATMOS_BUFFER_SHARED], LH3DAtmos::mat1,
	                              false);
}

void FallingSpell::Init()
{
	if (Active)
		Close();

	LHPoint  position;
	LHPoint  focus;
	LHMatrix matrix;
	uint32_t length;
	LHFileLength(FALLING_SPELL_CAMERA_PATH, &length);
	void* data = LH3DMem::Alloc(length);
	LHLoadData(FALLING_SPELL_CAMERA_PATH, data, length, NULL);
	Camera = LH3DCamera::Create(data);

	LHPoint pos(0, 0, 0);
	Creature = NEW(148) CreatureFalling(*GGame::g_game->MyPlayer()->GetCreature()->GetCreature3D(), pos, NULL);
	LH3DCreature::SparklingCreature = Creature;
	Creature->position = pos;
	LH3DCreature* creature = Creature;
	creature->Heading = angle_correct(0.0f);
	Creature->UpdateTime(1);
	LastFrame = 100;
	Creature->IsAnimationTimeModified = true;
	Creature->ResetLook();
	Creature->StartIndividualAction(215, 0);
	Creature->Glows = HandGlows::Create();
	Creature->Glows->Start(HAND_GLOW_TYPE_LEFT_HAND);
	Creature->Glows->SetScalePowerTime(HAND_GLOW_TYPE_LEFT_HAND, 1.0f, 1.0f, 1.0f);
	Creature->Glows->Start(HAND_GLOW_TYPE_RIGHT_HAND);
	Creature->Glows->SetScalePowerTime(HAND_GLOW_TYPE_RIGHT_HAND, 1.0f, 1.0f, 1.0f);

	GGame::g_game->PlayIntro(FALLING_SPELL_VIDEO_PATH, NULL);
	EnterVideoSection();
	if (GGame::g_game->VideoPlayer)
	{
		if (GGame::g_game->VideoPlayer->FrameRate <= 0)
			GGame::g_game->VideoPlayer->FrameRate = 24;
		int frame = GGame::g_game->VideoPlayer->CurrentFrame * 1000 / GGame::g_game->VideoPlayer->FrameRate;
		Camera->GetCamera(NULL, frame, &position, &focus, &matrix);
		position *= 0.8f;
		focus *= 0.8f;
		LH3DTech::UpdateCamera(position, focus, matrix);
		GGame::g_game->VideoFadeStartFrame = GGame::g_game->VideoFadeEndFrame;
	}
	LeaveVideoSection();
	Active = true;
	SavedSun = LH3DTech::GetSun();
	Sprites = LH3DSprite::Create(FALLING_SPELL_SPRITE_COUNT, true);
	Particles = NEW(190) FallingSpellParticle[FALLING_SPELL_SPRITE_COUNT];
	ParticlesOn = false;
	Stage = FALLING_SPELL_STAGE_WAITING;
	SoundStage = FALLING_SPELL_SOUND_STAGE_SILENT;
	Burst = NEW(195) LightBurst;
	Burst->Init();
	GlowFade = 0;
	GlowSize = 1.0f;
	GlowTime = 0;
	LH3DRender::RegisterFinishFrameCallback(0, false, glowcb, this);
}

void FallingSpell::glowcb(void* data)
{
	if (data)
		((FallingSpell*)data)->DrawGlow();
}

float CreatureFalling::GetAltitude(const LHPoint& pos)
{
	return 0.0f;
}

void FallingSpell::Close()
{
	if (!Active)
		return;

	LH3DRender::RemoveFinishFrameCallback(glowcb, this);
	Active = false;
	LH3DCreature::SparklingCreature = NULL;
	if (Creature)
		delete Creature;
	Creature = NULL;
	Camera->Release();
	Camera = NULL;
	LH3DTech::SetSun(SavedSun);
	delete Particles;
	Sprites->Release();
	Sprites = NULL;
	Particles = NULL;
	delete Burst;
	Burst = NULL;
}

void FallingSpell::DrawGlow()
{
	if (Stage < FALLING_SPELL_STAGE_GLOWING)
		return;

	float   dt = (float)LH3DTech::g_delta_time * 0.001f;
	LHPoint centre;
	LHPoint lip;
	centre = Creature->GetAnusPos();
	Creature->GetLipPoint(&lip);
	centre = (centre + lip) * 0.5f;
	int screen_x;
	int screen_y;
	if (!LH3DTech::ProjectPoint(&centre, &screen_x, &screen_y))
		return;

	dt *= 0.7f;
	GlowTime += dt * 0.1f;
	int alpha = (int)(GlowTime * 255.0f);
	alpha = min(LH3D_COLOR_CHANNEL_MAX, alpha);
	GlowFade += dt * 0.25f;
	if (GlowFade > 0.5f)
		GlowSize += dt * 5.0f;

	float depth = LH3DTech::g_info_transform.NearClip * 1.1f;
	Burst->Draw((float)screen_x, (float)screen_y, depth, GlowSize * GlowSize * GlowSize * 10.0f, GlowTime, GlowFade,
	            LH3DColor(0x20, 0xff, 0x40, alpha));
	Burst->Draw((float)screen_x, (float)screen_y, depth, GlowSize * 25.0f, -GlowTime, GlowFade,
	            LH3DColor(0xff, 0x40, 0xff, alpha));
	Burst->Draw((float)screen_x, (float)screen_y, depth, GlowSize * 50.0f, GlowTime * -2.0f, GlowFade,
	            LH3DColor(0x40, 0x80, 0xff, alpha));
	Burst->Draw((float)screen_x, (float)screen_y, depth, GlowSize * GlowSize * 75.0f, GlowTime + GlowTime, GlowFade,
	            LH3DColor(0xff, 0x40, 0x40, alpha));
}

void FallingSpell::Draw()
{
	if (!Active)
		return;

	EnterVideoSection();
	if (GGame::g_game->VideoPlayer)
	{
		if (LHSys::TheSystem.keyboard.IsKeyDown(KB_1))
		{
			LH3DCreature* creature = Creature;
			creature->Heading = angle_correct(0.0f);
		}
		if (LHSys::TheSystem.keyboard.IsKeyDown(KB_2))
		{
			LH3DCreature* creature = Creature;
			creature->Heading = angle_correct(HALF_PI_F);
		}
		if (LHSys::TheSystem.keyboard.IsKeyDown(KB_3))
		{
			LH3DCreature* creature = Creature;
			creature->Heading = angle_correct(PI_F);
		}
		if (LHSys::TheSystem.keyboard.IsKeyDown(KB_4))
		{
			LH3DCreature* creature = Creature;
			creature->Heading = angle_correct(PI_F + HALF_PI_F);
		}

		LH3DTech::SetSun(LHPoint(0, 0, 1000));
		LHVideoPlayer::thedraw(NULL);
		Creature->PrepareForDrawing();

		if (GGame::g_game->VideoPlayer->FrameRate <= 0)
			GGame::g_game->VideoPlayer->FrameRate = 24;
		int frame = GGame::g_game->VideoPlayer->CurrentFrame * 1000 / GGame::g_game->VideoPlayer->FrameRate;

		if (frame >= FALLING_SPELL_SPARKLE_START_FRAME && frame <= FALLING_SPELL_SPARKLE_END_FRAME)
		{
			LH3DCreature::SparklingCreature = Creature + 1;
		}
		else
		{
			LH3DCreature::SparklingCreature = Creature;
			int alpha;
			if (frame < FALLING_SPELL_FADE_IN_END_FRAME)
				alpha = frame * 255 / FALLING_SPELL_FADE_IN_END_FRAME;
			else if (frame < FALLING_SPELL_SPARKLE_END_FRAME)
				alpha = (frame - FALLING_SPELL_FADE_IN_END_FRAME) * 255 /
				        (FALLING_SPELL_SPARKLE_END_FRAME - FALLING_SPELL_FADE_IN_END_FRAME);
			else
				alpha = 0;
			alpha = CLAMPED(alpha, 0, LH3D_COLOR_CHANNEL_MAX);
			uint32_t colour = LH3D_PACK_COLOR(GRand::LocalRand(32) + 0x20, GRand::LocalRand(8) + 8, GRand::LocalRand(4),
			                                  LH3D_COLOR_OPAQUE);
			Creature->DynamicShadow->SetColorSpecular(LH3D_BLEND_COLOR(LH3D_COLOR_WHITE, 0xff804000, alpha),
			                                          LH3D_SCALE_COLOR(colour, alpha));

			Creature->DrawNow();

			float power = 0.0f;
			if (frame >= FALLING_SPELL_HAND_GLOW_1_START_FRAME && frame < FALLING_SPELL_HAND_GLOW_1_PEAK_FRAME)
				power = (float)(frame - FALLING_SPELL_HAND_GLOW_1_START_FRAME);
			if (frame >= FALLING_SPELL_HAND_GLOW_1_PEAK_FRAME && frame < FALLING_SPELL_HAND_GLOW_1_END_FRAME)
				power = (float)(1000 - (frame - FALLING_SPELL_HAND_GLOW_1_PEAK_FRAME) / 2);
			if (frame >= FALLING_SPELL_HAND_GLOW_2_START_FRAME && frame < FALLING_SPELL_HAND_GLOW_2_PEAK_FRAME)
				power = (float)(frame - FALLING_SPELL_HAND_GLOW_2_START_FRAME);
			if (power != 0.0f)
			{
				power /= 1000.0f;
				power = CLAMPED(power, 0.0f, 1.0f);
				Creature->Glows->SetScalePowerTime(HAND_GLOW_TYPE_LEFT_HAND, 1.0f, power * 2.0f + 1.0f, 1.0f);
			}

			power = 0.0f;
			if (frame >= FALLING_SPELL_HAND_GLOW_3_START_FRAME && frame < FALLING_SPELL_HAND_GLOW_3_PEAK_FRAME)
				power = (float)(frame - FALLING_SPELL_HAND_GLOW_3_START_FRAME);
			if (frame >= FALLING_SPELL_HAND_GLOW_3_PEAK_FRAME && frame < FALLING_SPELL_HAND_GLOW_3_END_FRAME)
				power = (float)(1000 - (frame - FALLING_SPELL_HAND_GLOW_3_PEAK_FRAME) / 2);
			if (frame >= FALLING_SPELL_HAND_GLOW_4_START_FRAME && frame < FALLING_SPELL_HAND_GLOW_4_PEAK_FRAME)
				power = (float)(frame - FALLING_SPELL_HAND_GLOW_4_START_FRAME);
			if (power != 0.0f)
			{
				power /= 1000.0f;
				power = CLAMPED(power, 0.0f, 1.0f);
				Creature->Glows->SetScalePowerTime(HAND_GLOW_TYPE_RIGHT_HAND, 1.0f, power * 2.0f + 1.0f, 1.0f);
			}
		}

		if (ParticlesOn)
		{
			bool32_t drawn = false;
			float    dt = (float)LH3DTech::g_delta_time * 0.0013f;
			for (int i = 0; i < FALLING_SPELL_SPRITE_COUNT; i++)
			{
				int alpha = (int)(255.0f - Particles[i].Life * 32.0f);
				Particles[i].Life += dt;
				if (alpha > 0)
				{
					alpha = min(alpha, LH3D_COLOR_CHANNEL_MAX);
					Sprites[i].colour = LH3DColor(Particles[i].Colour + (alpha << 24));
					drawn = true;
					Sprites[i].SetSize((Particles[i].Size - Particles[i].Fade * Particles[i].Life * 0.5f + 1.0f) *
					                   0.75f);
					Sprites[i].SetRotation(Particles[i].Speed * Particles[i].Life + i);
					Sprites[i].SetOffset((int)(Particles[i].Life * 8.0f) & 0xf);
					LHCoord coord((int)(LHSys::TheSystem.screen.width * Particles[i].Pos.x),
					              (int)(LHSys::TheSystem.screen.height * Particles[i].Pos.y));
					LH3DTech::Get3DPointFromScreen(coord, Sprites[i].pos, Particles[i].Depth);
					Particles[i].Pos.y += (Particles[i].Speed + 1.0f) * (1.0f - Particles[i].Pos.y) * dt * 0.1f;
					Sprites[i].SetMaterial(g_smoke_mat);
					Sprites[i].AddDrawing();
				}
			}
			ParticlesOn = drawn;
		}
	}
#ifndef VERSION_BW1WCI
	if (GGame::g_game->VideoPlayer && GGame::g_game->VideoPlayer->Bink)
		BinkService(GGame::g_game->VideoPlayer->Bink);
#endif
	LeaveVideoSection();
}

void FallingSpell::Update()
{
	EnterVideoSection();
	if (Active && !GGame::g_game->VideoPlayer)
		Stage++;
	if (Active && GGame::g_game->VideoPlayer)
	{
		if (GGame::g_game->VideoPlayer->FrameRate <= 0)
			GGame::g_game->VideoPlayer->FrameRate = 24;
		int frame = GGame::g_game->VideoPlayer->CurrentFrame * 1000 / GGame::g_game->VideoPlayer->FrameRate;
		if (frame - LastFrame > 0)
			Creature->UpdateTime(frame - LastFrame);
		LastFrame = frame;
		LHPoint  position;
		LHPoint  focus;
		LHMatrix matrix;
		Camera->GetCamera(NULL, frame, &position, &focus, &matrix);
		LH3DTech::ChangeFov(QUARTER_PI_F);
		position *= 0.8f;
		focus *= 0.8f;
		LH3DTech::UpdateCamera(position, focus, matrix);

		if (SoundStage == FALLING_SPELL_SOUND_STAGE_SILENT && frame > FALLING_SPELL_RUMBLE_START_FRAME)
		{
			SoundStage = FALLING_SPELL_SOUND_STAGE_RUMBLE;
			LH_SamplePlayOptions options;
			options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_SCRIPT_SFX];
			options.SampleNumber = LH_SCRIPT_SAMPLE_SCREENRUMBLE;
			options.AttachedObject = NULL;
			options.Positional = false;
			GGlobal::Global.audio->PlaySoundEffect(&options);
		}
		if (SoundStage == FALLING_SPELL_SOUND_STAGE_RUMBLE && frame > FALLING_SPELL_SPELL_SOUND_FRAME)
		{
			SoundStage = FALLING_SPELL_SOUND_STAGE_SPELL;
			LH_SamplePlayOptions options;
			options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_SPELL];
			options.SampleNumber = FALLING_SPELL_SPELL_SAMPLE_1;
			options.AttachedObject = NULL;
			options.Positional = false;
			GGlobal::Global.audio->PlaySoundEffect(&options);
			GGlobal::Global.audio->AudioSystem->LHSampleStop(
				GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME], 1, LH_SAMPLE_G_VOLCANO_02);
		}
		if (SoundStage == FALLING_SPELL_SOUND_STAGE_SPELL && frame > FALLING_SPELL_CREED_SOUND_FRAME)
		{
			SoundStage = FALLING_SPELL_SOUND_STAGE_CREED;
			LH_SamplePlayOptions options;
			options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
			options.SampleNumber = LH_SAMPLE_G_CREED_01;
			options.AttachedObject = NULL;
			options.Positional = false;
			GGlobal::Global.audio->PlaySoundEffect(&options);
		}
		if (Stage == FALLING_SPELL_STAGE_WAITING && frame > FALLING_SPELL_FALL_START_FRAME)
		{
			ParticlesOn = true;
			Stage = FALLING_SPELL_STAGE_FALLING;
			LH_SamplePlayOptions options;
			options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
			options.SampleNumber = LH_SAMPLE_G_CITADELEXPLODE_01;
			options.AttachedObject = NULL;
			options.Positional = false;
			GGlobal::Global.audio->PlaySoundEffect(&options);
			options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
			options.SampleNumber = LH_SAMPLE_G_VOLCANO_02;
			options.AttachedObject = (Base*)1;
			options.Positional = false;
			GGlobal::Global.audio->PlaySoundEffect(&options);
		}
		if (Stage == FALLING_SPELL_STAGE_FALLING && frame > FALLING_SPELL_GLOW_START_FRAME)
		{
			Stage = FALLING_SPELL_STAGE_GLOWING;
			LH_SamplePlayOptions options;
			options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_SPELL];
			options.SampleNumber = FALLING_SPELL_SPELL_SAMPLE_2;
			options.AttachedObject = NULL;
			options.Positional = false;
			GGlobal::Global.audio->PlaySoundEffect(&options);
			options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
			options.SampleNumber = LH_SAMPLE_G_CREED_01;
			options.AttachedObject = (Base*)2;
			options.Pitch = 0x85;
			options.Positional = false;
			GGlobal::Global.audio->PlaySoundEffect(&options);
		}
		if (Stage == FALLING_SPELL_STAGE_GLOWING && frame > FALLING_SPELL_FADE_OUT_FRAME)
		{
			Temple::FadeColour = 0xFFFFFF;
			Temple::FadeTarget = 1.0f;
			Temple::FadeLevel = 0.0f;
			Temple::FadeCount = 0;
			GGlobal::Global.audio->AudioSystem->LHSampleStop(
				GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME], 0, LH_SAMPLE_G_CREED_01);
			GGlobal::Global.audio->AudioSystem->LHSampleStop(
				GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME], 2, LH_SAMPLE_G_CREED_01);
			Stage++;
			GGlobal::Global.audio->AudioSystem->LHMusicStop(true);
			LH_SamplePlayOptions options;
			options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
			options.SampleNumber = LH_SAMPLE_G_CITADELEXPLODE_01;
			options.AttachedObject = NULL;
			options.Positional = false;
			GGlobal::Global.audio->PlaySoundEffect(&options);
		}
		if (Stage == FALLING_SPELL_STAGE_FADING_OUT && Temple::FadeCount != 0)
		{
			Stage = FALLING_SPELL_STAGE_FINISHED;
			Temple::FadeColour = 0xFFFFFF;
			Temple::FadeTarget = 0.0f;
			Temple::FadeLevel = 1.0f;
			Temple::FadeCount = 0;
		}
	}
	LeaveVideoSection();
}

FallingSpell::FallingSpell()
{
	Active = false;
	Creature = NULL;
}

FallingSpell::~FallingSpell()
{
	if (Active)
		Close();
}
