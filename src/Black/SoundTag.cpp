#include "GameTimeConstants.h"
#include "Audio.h"
#include "Game.h"
#include "GameThingWithPos.h"
#include "Global.h"
#include "Landscape.h"
#include "Rand.h"
#include "SoundTag.h"

void SoundTag::ProcessSoundTags()
{
	FOREACH_LH_LIST_HEAD_SAFE(SoundTag, tag, GGame::g_game->GameLists.SoundTags)
	{
		tag->Process();
	}
}

LH_AudioBank* SoundTag::GetBank() const
{
	if (IsAtmospheric)
	{
		return GGlobal::Global.audio->AtmosBanks[BankIndex];
	}
	return GGlobal::Global.audio->GetBank((AUDIO_SFX_BANK_TYPE)BankIndex);
}

void SoundTag::SetActive(bool32_t active)
{
	if (Active == true && !active)
	{
		GGlobal::Global.audio->StopPlayingSoundEffect(Sample, (unsigned long)this, (AUDIO_SFX_BANK_TYPE)BankIndex);
	}
	Active = active;
}

void SoundTag::Remove(GameThingWithPos* thing, unsigned long sample, AUDIO_SFX_BANK_TYPE bank_type)
{
	FOREACH_LH_LIST_HEAD_SAFE(SoundTag, tag, GGame::g_game->GameLists.SoundTags)
	{
		if (tag->Matches(thing, sample, bank_type))
		{
			tag->ToBeDeleted(false);
		}
	}
}

void SoundTag::Remove(GameThingWithPos* thing, unsigned long sample, AUDIO_SFX_BANK_TYPE bank_type,
                      bool32_t stop_playing)
{
	FOREACH_LH_LIST_HEAD_SAFE(SoundTag, tag, GGame::g_game->GameLists.SoundTags)
	{
		if (tag->Matches(thing, sample, bank_type))
		{
			if (stop_playing)
			{
				GGlobal::Global.audio->StopPlayingSoundEffect(sample, (unsigned long)tag,
				                                              (AUDIO_SFX_BANK_TYPE)tag->BankIndex);
			}
			tag->ToBeDeleted(false);
		}
	}
}

bool32_t SoundTag::Get3DSoundPos(LHPoint* pos)
{
	if (AttachedThing != NULL)
	{
		return AttachedThing->Get3DSoundPos(pos);
	}
	return true;
}

void SoundTag::ToBeDeleted(bool32_t delete_now)
{
	if (!CreateSoundTagForDeadObject())
	{
		Delete();
	}
}

bool32_t SoundTag::CreateSoundTagForDeadObject()
{
	AttachedThing = NULL;
	if (GGlobal::Global.audio->IsSampleLooped(this, Sample, GetBank()) &&
	    GGlobal::Global.audio->IsSamplePlaying(this, Sample, GetBank()))
	{
		GGlobal::Global.audio->ReleaseLoopOnSoundEffect(this, Sample, GetBank());
		return true;
	}
	return false;
}

LH_SAMPLE SoundTag::GetRandomSample(LH_SAMPLE first, unsigned long count)
{
	return (LH_SAMPLE)(first + GRand::LocalRand(count));
}

bool32_t SoundTag::Matches(GameThingWithPos* thing, unsigned long sample, AUDIO_SFX_BANK_TYPE bank_type) const
{
	return thing == AttachedThing && sample == Sample && BankIndex == bank_type;
}

SoundTag* SoundTag::Create(const MapCoords& coords, unsigned long sample, bool follow, unsigned long play_type,
                           unsigned long loop_count, bool32_t doppler, bool32_t positional,
                           AUDIO_SFX_BANK_TYPE bank_type, int delay)
{
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, pos);
	return Create(pos, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay);
}
