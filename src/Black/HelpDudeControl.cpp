#include "HelpDudeControl.h"

#include <math.h> /* For exp, fabs */

#include <windows.h>

#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For LH3DTech::g_delta_time */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */
#include <Lionhead/LHFile/ver3.0/LHReleasedFile.h>          /* For LHReleasedFile */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For LHSys::TheSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */
#include <chlasm/HelpTextEnums.h>                           /* For HELP_TEXT_LAST */

#include "Game.h"                 /* For GGame */
#include "GloveHelpTextSamples.h" /* For GloveHelpTextSamples */
#include "HelpSpirit.h"           /* For HelpSpirit */
#include "HelpTextSamples.h"      /* For HelpTextSamples */
#include "Rand.h"                 /* For GRand */

int HelpDudeControl::Init(const char* good_file, const char* evil_file, LH_AudioSystem* audio_system)
{
	memset(this, 0, sizeof(*this));
	AudioSystem = audio_system;
	Dudes[HELPDUDE_GOOD] = NEW(35) HelpDude(false);
	Dudes[HELPDUDE_EVIL] = NEW(36) HelpDude(true);
	LHReleasedFile goodFile(good_file);
	LHReleasedFile evilFile(evil_file);
	if (goodFile.Open(LH_FILE_READ_ONLY) != LH_FILE_RESULT_OK)
	{
		return -1;
	}
	Dudes[HELPDUDE_GOOD]->Load(&goodFile, audio_system);
	goodFile.Close();
	if (evilFile.Open(LH_FILE_READ_ONLY) != LH_FILE_RESULT_OK)
	{
		return -1;
	}
	Dudes[HELPDUDE_EVIL]->Load(&evilFile, audio_system);
	evilFile.Close();
	Dudes[HELPDUDE_GOOD]->TalkDepth *= HELPDUDE_TALK_DEPTH_SCALE;
	Dudes[HELPDUDE_EVIL]->TalkDepth *= HELPDUDE_TALK_DEPTH_SCALE;
	LH3DRender::RegisterFinishFrameCallback(HELPDUDE_DRAW_PRIORITY, false, DrawTrailCallbackStub, this);
	LH3DRender::RegisterFinishFrameCallback(HELPDUDE_DRAW_PRIORITY, true, DrawCallbackStub, this);
	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		States[i] = HELPDUDE_CONTROL_STATE_HOME;
		StateTimes[i] = 0.0f;
		Dudes[i]->SetPos(GetHomePos((HELPDUDE_ENUM)i));
		Dudes[i]->Object->EnvMap = LH3DObject::ENV_MAP_TYPE_DEFAULT;
	}
	ActiveDude = 0;
	return 0;
}

void __stdcall HelpDudeControl::DrawCallbackStub(void* data)
{
	HelpDudeControl* control = (HelpDudeControl*)data;
	if (control != NULL && control->Updated)
	{
		control->DoDraw();
	}
}

void __stdcall HelpDudeControl::DrawTrailCallbackStub(void* data)
{
	HelpDudeControl* control = (HelpDudeControl*)data;
	if (control != NULL)
	{
		control->DoDrawTrail();
	}
}

void HelpDudeControl::Uninit()
{
	LH3DRender::RemoveFinishFrameCallback(DrawCallbackStub, this);
	LH3DRender::RemoveFinishFrameCallback(DrawTrailCallbackStub, this);
	delete Dudes[HELPDUDE_EVIL];
	delete Dudes[HELPDUDE_GOOD];
	Dudes[HELPDUDE_EVIL] = NULL;
	Dudes[HELPDUDE_GOOD] = NULL;
}

LHCoord HelpDudeControl::GetHomePos(HELPDUDE_ENUM dude)
{
	int     width = LHSys::TheSystem.screen.width;
	int     height = LHSys::TheSystem.screen.height;
	int     bestDistance = HELPDUDE_HOME_FAR_RADIUS * HELPDUDE_HOME_FAR_RADIUS;
	LHCoord best;
	LHCoord pos;
	pos.x = (int)GetPosX(dude);
	pos.y = (int)GetPosY(dude);
	for (int i = 0; i < HELPDUDE_HOME_EDGES; i++)
	{
		LHCoord home = HelpDude::GetHomeIdx(i);
		int     dy = home.y - pos.y;
		int     dx = home.x - pos.x;
		int     distance = dx * dx + dy * dy;
		if (i == 0 || distance < bestDistance)
		{
			bestDistance = distance;
			best = home;
		}
	}
	if (bestDistance < HELPDUDE_HOME_NEAR_RADIUS * HELPDUDE_HOME_NEAR_RADIUS)
	{
		best = LHCoord(dude != HELPDUDE_GOOD ? -(width / 2) : width * 3 / 2, -(height / 2));
	}
	return best;
}

void HelpDudeControl::ClingDude(HELPDUDE_ENUM dude, float x, float y)
{
	bool jump = false;
	Dudes[dude]->TargetVisibility = 1.0f;
	if (States[dude] != HELPDUDE_CONTROL_STATE_CLINGING)
	{
		if (States[dude] == HELPDUDE_CONTROL_STATE_HOME)
		{
			jump = true;
		}
		States[dude] = HELPDUDE_CONTROL_STATE_CLINGING;
		StateTimes[dude] = 0.0f;
		Dudes[dude]->SetEmotion(0, 1.0f);
	}
	float halfWidth = LHSys::TheSystem.screen.width / 2;
	if (x == 0.0f && y == 0.0f)
	{
		y = 0.0f;
		if (dude == HELPDUDE_GOOD)
		{
			x = 1.0f;
		}
		else
		{
			x = -1.0f;
		}
	}
	else
	{
		x = x / halfWidth - 1.0f;
		y = (y - LHSys::TheSystem.screen.height / 2) / halfWidth;
	}
	Dudes[dude]->SetCling(x, y, jump);
}

#ifndef VERSION_BW1W100
void HelpDudeControl::GetPos(HELPDUDE_ENUM dude, float* x, float* y)
{
	float halfWidth = LHSys::TheSystem.screen.width / 2;
	*x = Dudes[dude]->HoverX.GetCurrentValue() * halfWidth + LHSys::TheSystem.screen.width / 2;
	*y = Dudes[dude]->HoverY.GetCurrentValue() * halfWidth + LHSys::TheSystem.screen.height / 2;
}
#endif

float HelpDudeControl::GetPosX(HELPDUDE_ENUM dude)
{
	float halfWidth = LHSys::TheSystem.screen.width / 2;
	return Dudes[dude]->HoverX.GetCurrentValue() * halfWidth + LHSys::TheSystem.screen.width / 2;
}

float HelpDudeControl::GetPosY(HELPDUDE_ENUM dude)
{
	float halfWidth = LHSys::TheSystem.screen.width / 2;
	return Dudes[dude]->HoverY.GetCurrentValue() * halfWidth + LHSys::TheSystem.screen.height / 2;
}

void HelpDudeControl::PlayAnimAtPos(HELPDUDE_ENUM dude, float x, float y, ANIMLIST anim, float speed)
{
	if (States[dude] == HELPDUDE_CONTROL_STATE_HOME)
	{
		return;
	}
	if (anim == ANIM_STAND)
	{
		if (Dudes[dude]->IsAnimPlaying())
		{
			Dudes[dude]->SetState(HELPDUDESTATE_HOVER, false);
		}
		return;
	}
	float halfWidth = LHSys::TheSystem.screen.width / 2;
	float px = (x - LHSys::TheSystem.screen.width / 2) / halfWidth;
	float py = (y - LHSys::TheSystem.screen.height / 2) / halfWidth;
	Dudes[dude]->PlayAnimAtPos(px, py, anim, speed);
}

void HelpDudeControl::FlyToPos(HELPDUDE_ENUM dude, float x, float y)
{
	if (States[dude] != HELPDUDE_CONTROL_STATE_HOME)
	{
		Dudes[dude]->FlyTo2D(LHCoord((int)x, (int)y), 1.0f, true);
	}
}

bool32_t HelpDudeControl::IsHome(HELPDUDE_ENUM dude)
{
	return States[dude] == HELPDUDE_CONTROL_STATE_HOME || States[dude] == HELPDUDE_CONTROL_STATE_LEAVING;
}

void HelpDudeControl::EmitDude(HELPDUDE_ENUM dude)
{
	int width = LHSys::TheSystem.screen.width;
	int height = LHSys::TheSystem.screen.height;
	Dudes[dude]->TargetVisibility = 1.0f;
	if (States[dude] == HELPDUDE_CONTROL_STATE_HOME || States[dude] == HELPDUDE_CONTROL_STATE_LEAVING)
	{
		States[dude] = HELPDUDE_CONTROL_STATE_ACTIVE;
		StateTimes[dude] = 0.0f;
		Dudes[dude]->SetPos(GetHomePos(dude));
		Dudes[dude]->FlyTo2D(
			LHCoord(GRand::LocalRand(width / 2) + width / 4, GRand::LocalRand(height / 2) + height / 4), 1.0f, true);
		Dudes[dude]->SetEmotion(0, 1.0f);
	}
	else if (States[dude] == HELPDUDE_CONTROL_STATE_CLINGING)
	{
		Dudes[dude]->FlyTo2D(
			LHCoord(GRand::LocalRand(width / 3) + width / 3, GRand::LocalRand(height / 3) + height / 3), 1.0f, true);
		Dudes[dude]->SetEmotion(0, 1.0f);
	}
	Dudes[dude]->ResetTrail();
}

void HelpDudeControl::MakeAppear(HELPDUDE_ENUM dude)
{
	int     width = LHSys::TheSystem.screen.width;
	int     height = LHSys::TheSystem.screen.height;
	LHCoord pos = dude == HELPDUDE_GOOD ? LHCoord(width / 4, height / 2) : LHCoord(width * 3 / 4, height / 2);
	if (States[dude] == HELPDUDE_CONTROL_STATE_HOME || States[dude] == HELPDUDE_CONTROL_STATE_LEAVING)
	{
		States[dude] = HELPDUDE_CONTROL_STATE_ACTIVE;
		StateTimes[dude] = 0.0f;
		Dudes[dude]->SetPos(pos);
		Dudes[dude]->Visibility = 0.0f;
		Dudes[dude]->TriggerSmoke();
		Dudes[dude]->TargetVisibility = 1.0f;
		Dudes[dude]->SetEmotion(0, 1.0f);
		Dudes[dude]->PointBlend = 0.0f;
		Dudes[dude]->FlyToPoint = 0.0f;
	}
	else if (States[dude] == HELPDUDE_CONTROL_STATE_CLINGING)
	{
		Dudes[dude]->FlyTo2D(pos, 1.0f, true);
		Dudes[dude]->SetEmotion(0, 1.0f);
		Dudes[dude]->PointBlend = 0.0f;
		Dudes[dude]->FlyToPoint = 0.0f;
	}
	Dudes[dude]->ResetTrail();
}

void HelpDudeControl::MakeDisappear(HELPDUDE_ENUM dude)
{
	if (States[dude] != HELPDUDE_CONTROL_STATE_HOME && States[dude] != HELPDUDE_CONTROL_STATE_LEAVING)
	{
		ClearPoint(dude);
		ClearLookPoint(dude);
		Dudes[dude]->TriggerSmoke();
		Dudes[dude]->TargetVisibility = 0.0f;
		States[dude] = HELPDUDE_CONTROL_STATE_LEAVING;
		StateTimes[dude] = 0.0f;
	}
}

void HelpDudeControl::SendHome(HELPDUDE_ENUM dude)
{
	if (States[dude] != HELPDUDE_CONTROL_STATE_HOME && States[dude] != HELPDUDE_CONTROL_STATE_LEAVING)
	{
		ClearPoint(dude);
		ClearLookPoint(dude);
		Dudes[dude]->FlyTo2D(GetHomePos(dude), 1.0f, false);
		States[dude] = HELPDUDE_CONTROL_STATE_LEAVING;
		StateTimes[dude] = 0.0f;
	}
}

#ifndef VERSION_BW1WCI
#ifndef VERSION_BW1W100
void HelpDudeControl::SetSoundBank(HELPDUDE_ENUM dude, char* name)
{
	if (AudioSystem != NULL && name != NULL)
	{
		Dudes[dude]->SetSentenceBank(AudioSystem, name);
	}
}

void HelpDudeControl::SetSoundBank(char* good_name, char* evil_name)
{
	SetSoundBank(HELPDUDE_GOOD, good_name);
	SetSoundBank(HELPDUDE_EVIL, evil_name);
}
#endif

void HelpDudeControl::SetSoundBank(HELPDUDE_ENUM dude, const LH_AudioBank* bank)
{
	if (AudioSystem != NULL && bank != NULL)
	{
		Dudes[dude]->SetSentenceBank(AudioSystem, (LH_AudioBank*)bank);
	}
}

void HelpDudeControl::SetSoundBank(const LH_AudioBank* good_bank, const LH_AudioBank* evil_bank)
{
	SetSoundBank(HELPDUDE_GOOD, good_bank);
	SetSoundBank(HELPDUDE_EVIL, evil_bank);
}

#ifndef VERSION_BW1W100

void HelpDudeControl::FreeSoundBank(HELPDUDE_ENUM dude)
{
	if (AudioSystem != NULL)
	{
		Dudes[dude]->FreeSentenceBank();
	}
}

void HelpDudeControl::FreeSoundBanks()
{
	FreeSoundBank(HELPDUDE_GOOD);
	FreeSoundBank(HELPDUDE_EVIL);
}
#endif
#endif

#ifdef VERSION_BW1WCI
void HelpDudeControl::Talk(HELPDUDE_ENUM dude, unsigned long sample, bool32_t dont_interrupt)
#else
void HelpDudeControl::Talk(HELPDUDE_ENUM dude, int sample, bool32_t dont_interrupt)
#endif
{
	HelpDude* helpDude = Dudes[dude];
	float     delay = fabs(helpDude->HoverX.GetCurrentValue()) - 0.95f;
	if (delay < 0.0f)
	{
		delay = 0.0f;
	}
	else
	{
		delay = (delay + 1.0f) * 250.0f;
		if (delay > 500.0f)
		{
			delay = 500.0f;
		}
	}
	helpDude->SaySentence(sample, dont_interrupt, (int)delay);
	Talking[dude] = true;
}

void HelpDudeControl::DontTalk(HELPDUDE_ENUM dude)
{
	Dudes[dude]->StopSentence();
	InterruptCough[dude] = false;
	Talking[dude] = false;
}

HELP_SPIRIT_TYPE HelpDudeControl::GetSpiritType(HELPDUDE_ENUM dude)
{
	return (HELP_SPIRIT_TYPE)(dude + 1);
}

void HelpDudeControl::InterruptTalking(HELPDUDE_ENUM dude, bool32_t cough)
{
	if (Talking[dude] && Dudes[dude]->IsTalking() && !InterruptCough[dude])
	{
		HELP_SPIRIT_TYPE type = GetSpiritType(dude);
		uint32_t         text;
		bool32_t         coughing;
		if (!cough && GRand::LocalRand(2) == 0)
		{
			text = HelpSpirit::GetBitterInterruptComment(type);
			coughing = false;
		}
		else
		{
			text = HelpSpirit::GetInterruptCough(type);
			coughing = true;
		}
		if (text >= HELP_TEXT_LAST)
		{
			text = HELP_TEXT_NONE;
		}
#ifdef VERSION_BW1W130
		int sample;
		if (LHSys::TheSystem.GloveActive)
		{
			sample = GloveHelpTextSamples[text].Sample;
		}
		else
		{
			sample = HelpTextSamples[text].Sample;
		}
#else
		int sample = HelpTextSamples[text].Sample;
#endif
		DontTalk(dude);
		if (GGame::g_game->ViewMode != GAME_VIEW_MODE_INSIDE_CITADEL && Dudes[dude]->GetTalkedPercentage() < 0.9)
		{
			Talk(dude, sample, false);
			InterruptCough[dude] = coughing;
		}
	}
}

void HelpDudeControl::DoDrawTrail()
{
	static LH3DTexture*  s_TrailTexture = NULL;
	static LH3DMaterial* s_TrailMaterial = NULL;
	if (s_TrailMaterial == NULL)
	{
		s_TrailTexture = LH3DTexture::Create("data\\textures\\rainbow.raw",
		                                     LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
		s_TrailMaterial =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_CHROMA_ALPHA, s_TrailTexture);
		s_TrailMaterial->AlphaReference = 5;
		s_TrailMaterial->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
	}
	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		Dudes[i]->Trail.Update(LHPoint(Dudes[i]->HoverX.GetCurrentValue(), Dudes[i]->HoverY.GetCurrentValue(),
		                               Dudes[i]->HoverZ.GetCurrentValue()),
		                       LH3DTech::g_delta_time * 0.01f);
		if (States[i] != HELPDUDE_CONTROL_STATE_HOME && Dudes[i]->PointBlend == 0.0f)
		{
			Dudes[i]->Trail.Draw(Dudes[i], s_TrailMaterial);
		}
	}
}

void HelpDudeControl::DoDraw()
{
	Updated = false;
	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		if (States[i] != HELPDUDE_CONTROL_STATE_HOME && Dudes[i]->PointBlend < HELPDUDE_FRONT_POINT_BLEND)
		{
			Dudes[i]->Draw(false);
		}
	}
}

void HelpDudeControl::SetPoint(HELPDUDE_ENUM dude, const LHPoint& point, bool32_t fly_to, float side_offset,
                               float height_offset)
{
	PointMode[dude] = HELPDUDE_POINT_MODE_3D;
	PointTarget[dude] = point;
	FlyToPoint[dude] = fly_to == true;
	PointSideOffset[dude] = side_offset;
	PointHeightOffset[dude] = height_offset;
}

void HelpDudeControl::SetPoint(HELPDUDE_ENUM dude, const LHCoord& coord)
{
	PointMode[dude] = HELPDUDE_POINT_MODE_2D;
	PointTarget[dude].x = (float)coord.x;
	PointTarget[dude].y = (float)coord.y;
	FlyToPoint[dude] = false;
}

void HelpDudeControl::ClearPoint(HELPDUDE_ENUM dude)
{
	PointMode[dude] = HELPDUDE_POINT_MODE_NONE;
}

void HelpDudeControl::SetLookPoint(HELPDUDE_ENUM dude, const LHPoint& point)
{
	HasLookPoint[dude] = true;
	LookPoint[dude] = point;
}

void HelpDudeControl::ClearLookPoint(HELPDUDE_ENUM dude)
{
	HasLookPoint[dude] = false;
}

#ifdef VERSION_BW1WCI
void HelpDudeControl::PlayAnimAtPosFlyIn(HELPDUDE_ENUM dude, const LHPoint& pos, ANIMLIST anim, float speed)
{
	if (States[dude] == HELPDUDE_CONTROL_STATE_HOME)
	{
		return;
	}
	if (anim == ANIM_STAND)
	{
		if (Dudes[dude]->IsAnimPlaying())
		{
			Dudes[dude]->SetState(HELPDUDESTATE_HOVER, false);
		}
		return;
	}
	Dudes[dude]->PlayAnimAtPosFlyIn(pos, anim, speed);
	PointMode[dude] = HELPDUDE_POINT_MODE_NONE;
	FlyToPoint[dude] = true;
	PointSideOffset[dude] = 0.0f;
	PointHeightOffset[dude] = 0.0f;
}

void HelpDudeControl::StopAnimAtPosFlyIn(HELPDUDE_ENUM dude)
{
	Dudes[dude]->StopAnimAtPosFlyIn();
	FlyToPoint[dude] = false;
}
#endif

void HelpDudeControl::Update(float time_inc, float alignment)
{
	ActiveDude = 0;
	if (PointMode[HELPDUDE_GOOD] != HELPDUDE_POINT_MODE_NONE)
	{
		ActiveDude |= 1 << HELPDUDE_GOOD;
	}
	if (PointMode[HELPDUDE_EVIL] != HELPDUDE_POINT_MODE_NONE)
	{
		ActiveDude |= 1 << HELPDUDE_EVIL;
	}
	if (Dudes[HELPDUDE_GOOD]->IsTalkingWithDelay())
	{
		ActiveDude |= 1 << HELPDUDE_GOOD;
	}
	if (Dudes[HELPDUDE_EVIL]->IsTalkingWithDelay())
	{
		ActiveDude |= 1 << HELPDUDE_EVIL;
	}
	if (ActiveDude != 0 && ActiveDude != ((1 << HELPDUDE_GOOD) | (1 << HELPDUDE_EVIL)))
	{
		ActiveDude = ActiveDude - 1;
	}
	else
	{
		ActiveDude = alignment < 0.5f ? HELPDUDE_GOOD : HELPDUDE_EVIL;
	}

	float balance = alignment - 0.5f;
	Dudes[HELPDUDE_GOOD]->SizeScale = exp(balance * -0.5f) * 0.8f;
	Dudes[HELPDUDE_EVIL]->SizeScale = exp(balance * 0.5f) * 0.8f;

	for (int i = 0; i < HELPDUDE_LAST; i++)
	{
		StateTimes[i] += time_inc;
		switch (States[i])
		{
		case HELPDUDE_CONTROL_STATE_LEAVING:
			if (StateTimes[i] > 1.0f && !Dudes[i]->Smoking)
			{
				States[i] = HELPDUDE_CONTROL_STATE_HOME;
				Dudes[i]->SetPos(GetHomePos((HELPDUDE_ENUM)i));
				Dudes[i]->ResetLipSyncAnimList();
			}
			else if (!Dudes[i]->Smoking)
			{
				Dudes[i]->FlyTo2D(GetHomePos((HELPDUDE_ENUM)i), 1.0f, false);
			}
			break;
		}
		if (States[i] != HELPDUDE_CONTROL_STATE_HOME)
		{
			if (PointMode[i] == HELPDUDE_POINT_MODE_3D)
			{
				Dudes[i]->PointAt3D(PointTarget[i], FlyToPoint[i], PointSideOffset[i], PointHeightOffset[i]);
			}
			else if (PointMode[i] == HELPDUDE_POINT_MODE_2D)
			{
				Dudes[i]->PointAt2D(LHCoord((int)PointTarget[i].x, (int)PointTarget[i].y));
			}
			else if ((Dudes[i]->State & HELPDUDESTATE_POINT) && !(Dudes[i]->NextState & HELPDUDESTATE_CLING))
			{
				Dudes[i]->SetState(HELPDUDESTATE_HOVER, false);
			}
			float hoverX = -0.66f;
			if (i == HELPDUDE_GOOD)
			{
				hoverX = 0.66f;
			}
			Dudes[i]->SetHoverArea(hoverX, 0.0f, 0.4f, 0.6f, 2.0f, 0);
			Dudes[i]->OtherGuy = Dudes[i == HELPDUDE_GOOD];
			bool32_t talking = Talking[i] && Dudes[i]->IsTalking();
			Dudes[i]->Update1(time_inc, ActiveDude == i, 0.0f, true, true);
		}
		else if (Dudes[i]->State != HELPDUDESTATE_HOVER)
		{
			Dudes[i]->Update(time_inc, ActiveDude == i, 0.0f, true, true);
		}
		else
		{
			Dudes[i]->UpdateSaySentence();
		}
	}

	for (int j = 0; j < HELPDUDE_LAST; j++)
	{
		if (States[j] != HELPDUDE_CONTROL_STATE_HOME)
		{
			bool32_t talking = Talking[j] && Dudes[j]->IsTalking();
			LHPoint* look = HasLookPoint[j] ? &LookPoint[j] : NULL;
			Dudes[j]->ProcessLookAt(time_inc, (ActiveDude == j && PointMode[j] != HELPDUDE_POINT_MODE_NONE) || talking,
			                        States[HELPDUDE_LAST - 1 - j] != HELPDUDE_CONTROL_STATE_HOME,
			                        talking || PointMode[j] != HELPDUDE_POINT_MODE_NONE, look);
			Dudes[j]->Update2(time_inc, ActiveDude == j, 0.0f, true, true);
		}
	}
}

// BW1W120 00d15abc BW1M119 null
static uint32_t UnusedStatic = 0;
// BW1W120 00d15ac0 BW1M119 null
static uint32_t UnusedStatic2 = 0;
