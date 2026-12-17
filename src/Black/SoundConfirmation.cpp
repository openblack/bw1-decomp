#include "SoundConfirmation.h"

#ifdef VERSION_BW1W130
#include <windows.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For LHSys::TheSystem */
#endif

#include <math.h>

#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For LH_SamplePlayOptions */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                  /* For NEW */
#include <chlasm/HelpTextEnums.h>

#include "Audio.h"
#include "Game.h"
#include "Global.h"
#include "HelpTextSamples.h"
#include "GloveHelpTextSamples.h"
#include "Rand.h"

const uint32_t GConfirmation::MinPlayTurns = 20;

GConfirmation::GConfirmation() {}

GConfirmation::~GConfirmation() {}

GConfirmation GConfirmation::Confirmation;

void GConfirmation::Init()
{
	Confirmation.PlayOptions = NEW(31) LH_SamplePlayOptions;
	Confirmation.PlayOptions->Volume = CONFIRMATION_SAMPLE_VOLUME;
	Confirmation.PlayOptions->Pan = CONFIRMATION_SAMPLE_PAN_CENTRE;
	Confirmation.PlayOptions->AttachedObject = NULL;
	Confirmation.Active = false;
	Confirmation.PlayOptions->Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_HELP_SPRITES);
	Confirmation.PlayOptions->Positional = false;
	Confirmation.PlayOptions->Follow = false;
	Confirmation.LastPlayTurn = 0;
	Confirmation.Value = NULL;
	Confirmation.LastSlowdownTurn = 0;
}

void GConfirmation::Close()
{
	delete Confirmation.PlayOptions;
}

void GConfirmation::Start(float* value, float range, int type)
{
	Confirmation.Value = value;
	Confirmation.Range = range;
	Confirmation.Active = true;
	Confirmation.LastPlayTurn = 0;
	Confirmation.LastSlowdownTurn = 0;
}

void GConfirmation::Stop()
{
	Confirmation.Active = false;
}

void GConfirmation::Process()
{
	if (Confirmation.Active)
	{
		float value = *Confirmation.Value / Confirmation.Range;
		value = fabs(value < -1.0f ? -1.0f : (value > 1.0f ? 1.0f : value));
		if (value == 1.0f)
		{
			if (GGame::g_game->data.GetGameTurn() - Confirmation.LastSlowdownTurn > CONFIRMATION_SLOWDOWN_TURNS)
			{
				Confirmation.PlaySlowdown();
				Confirmation.LastSlowdownTurn = GGame::g_game->data.GetGameTurn();
			}
		}
		else if (value > 0.0f)
		{
			Confirmation.PlayYes(value);
		}
		else if (value < 0.0f)
		{
			Confirmation.PlayNo(value);
		}
	}
}

bool32_t GConfirmation::PlayYes(float value)
{
	if (CanPlay(value))
	{
#ifdef VERSION_BW1W130
		if (LHSys::TheSystem.GloveActive)
		{
			uint32_t sampleRange = GloveHelpTextSamples[HELP_TEXT_ROTATION_YES_15].Sample -
			                       GloveHelpTextSamples[HELP_TEXT_ROTATION_YES_01].Sample;
			PlayOptions->SampleNumber =
				GRand::LocalRand(sampleRange) + GloveHelpTextSamples[HELP_TEXT_ROTATION_YES_01].Sample;
		}
		else
		{
			uint32_t sampleRange =
				HelpTextSamples[HELP_TEXT_ROTATION_YES_15].Sample - HelpTextSamples[HELP_TEXT_ROTATION_YES_01].Sample;
			PlayOptions->SampleNumber =
				GRand::LocalRand(sampleRange) + HelpTextSamples[HELP_TEXT_ROTATION_YES_01].Sample;
		}
#else
		uint32_t sampleRange =
			HelpTextSamples[HELP_TEXT_ROTATION_YES_15].Sample - HelpTextSamples[HELP_TEXT_ROTATION_YES_01].Sample;
		PlayOptions->SampleNumber = GRand::LocalRand(sampleRange) + HelpTextSamples[HELP_TEXT_ROTATION_YES_01].Sample;
#endif
		GGlobal::Global.audio->PlaySoundEffect(PlayOptions);
		LastPlayTurn = GGame::g_game->data.GetGameTurn();
		return true;
	}
	return false;
}

#ifndef VERSION_BW1W100
bool32_t GConfirmation::PlayBetter(float value)
{
	if (CanPlay(value))
	{
#ifdef VERSION_BW1W130
		if (LHSys::TheSystem.GloveActive)
		{
			uint32_t sampleRange = GloveHelpTextSamples[HELP_TEXT_ROTATION_BETTER_14].Sample -
			                       GloveHelpTextSamples[HELP_TEXT_ROTATION_BETTER_01].Sample;
			PlayOptions->SampleNumber =
				GRand::LocalRand(sampleRange) + GloveHelpTextSamples[HELP_TEXT_ROTATION_BETTER_01].Sample;
		}
		else
		{
			uint32_t sampleRange = HelpTextSamples[HELP_TEXT_ROTATION_BETTER_14].Sample -
			                       HelpTextSamples[HELP_TEXT_ROTATION_BETTER_01].Sample;
			PlayOptions->SampleNumber =
				GRand::LocalRand(sampleRange) + HelpTextSamples[HELP_TEXT_ROTATION_BETTER_01].Sample;
		}
#else
		uint32_t sampleRange =
			HelpTextSamples[HELP_TEXT_ROTATION_BETTER_14].Sample - HelpTextSamples[HELP_TEXT_ROTATION_BETTER_01].Sample;
		PlayOptions->SampleNumber =
			GRand::LocalRand(sampleRange) + HelpTextSamples[HELP_TEXT_ROTATION_BETTER_01].Sample;
#endif
		GGlobal::Global.audio->PlaySoundEffect(PlayOptions);
		LastPlayTurn = GGame::g_game->data.GetGameTurn();
		return true;
	}
	return false;
}
#endif

bool32_t GConfirmation::PlayNo(float value)
{
	if (CanPlay(value))
	{
#ifdef VERSION_BW1W130
		if (LHSys::TheSystem.GloveActive)
		{
			uint32_t sampleRange = GloveHelpTextSamples[HELP_TEXT_ROTATION_NO_15].Sample -
			                       GloveHelpTextSamples[HELP_TEXT_ROTATION_NO_01].Sample;
			PlayOptions->SampleNumber =
				GRand::LocalRand(sampleRange) + GloveHelpTextSamples[HELP_TEXT_ROTATION_NO_01].Sample;
		}
		else
		{
			uint32_t sampleRange =
				HelpTextSamples[HELP_TEXT_ROTATION_NO_15].Sample - HelpTextSamples[HELP_TEXT_ROTATION_NO_01].Sample;
			PlayOptions->SampleNumber =
				GRand::LocalRand(sampleRange) + HelpTextSamples[HELP_TEXT_ROTATION_NO_01].Sample;
		}
#else
		uint32_t sampleRange =
			HelpTextSamples[HELP_TEXT_ROTATION_NO_15].Sample - HelpTextSamples[HELP_TEXT_ROTATION_NO_01].Sample;
		PlayOptions->SampleNumber = GRand::LocalRand(sampleRange) + HelpTextSamples[HELP_TEXT_ROTATION_NO_01].Sample;
#endif
		GGlobal::Global.audio->PlaySoundEffect(PlayOptions);
		LastPlayTurn = GGame::g_game->data.GetGameTurn();
		return true;
	}
	return false;
}

bool32_t GConfirmation::PlaySlowdown()
{
#ifdef VERSION_BW1W130
	if (LHSys::TheSystem.GloveActive)
	{
		PlayOptions->SampleNumber = GloveHelpTextSamples[HELP_TEXT_ROTATION_BETTER_14].Sample;
	}
	else
	{
		PlayOptions->SampleNumber = HelpTextSamples[HELP_TEXT_ROTATION_BETTER_14].Sample;
	}
#else
	PlayOptions->SampleNumber = HelpTextSamples[HELP_TEXT_ROTATION_BETTER_14].Sample;
#endif
	GGlobal::Global.audio->PlaySoundEffect(PlayOptions);
	LastPlayTurn = GGame::g_game->data.GetGameTurn();
	return true;
}

#ifndef VERSION_BW1W100
bool32_t GConfirmation::PlayDone()
{
	if (CanPlay(1.0f))
	{
#ifdef VERSION_BW1W130
		if (LHSys::TheSystem.GloveActive)
		{
			uint32_t sampleRange = GloveHelpTextSamples[HELP_TEXT_ROTATION_DONE_02].Sample -
			                       GloveHelpTextSamples[HELP_TEXT_ROTATION_DONE_01].Sample;
			PlayOptions->SampleNumber =
				GRand::LocalRand(sampleRange) + GloveHelpTextSamples[HELP_TEXT_ROTATION_DONE_01].Sample;
		}
		else
		{
			uint32_t sampleRange =
				HelpTextSamples[HELP_TEXT_ROTATION_DONE_02].Sample - HelpTextSamples[HELP_TEXT_ROTATION_DONE_01].Sample;
			PlayOptions->SampleNumber =
				GRand::LocalRand(sampleRange) + HelpTextSamples[HELP_TEXT_ROTATION_DONE_01].Sample;
		}
#else
		uint32_t sampleRange =
			HelpTextSamples[HELP_TEXT_ROTATION_DONE_02].Sample - HelpTextSamples[HELP_TEXT_ROTATION_DONE_01].Sample;
		PlayOptions->SampleNumber = GRand::LocalRand(sampleRange) + HelpTextSamples[HELP_TEXT_ROTATION_DONE_01].Sample;
#endif
		GGlobal::Global.audio->PlaySoundEffect(PlayOptions);
		LastPlayTurn = GGame::g_game->data.GetGameTurn();
		return true;
	}
	return false;
}
#endif

bool32_t GConfirmation::CanPlay(float value)
{
	if (GGame::g_game->data.GetGameTurn() - Confirmation.LastPlayTurn > MinPlayTurns)
	{
		float chance = GRand::LocalFloatRand(1.0f);
		if (chance < fabs(value))
		{
			return true;
		}
	}
	return false;
}
