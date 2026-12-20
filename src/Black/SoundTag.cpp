#include "GameTimeConstants.h"
#include "Audio.h"
#include "Camera.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameThingWithPos.h"
#include "Global.h"
#include "Landscape.h"
#include "Rand.h"
#include "SoundTag.h"

#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

// BW1W120 00d9a948 BW1M119 null
static uint32_t UnusedStatic = 0;

const float SpeedOfSound = 347.0f;

SoundTag::SoundTag(GameThingWithPos* thing, const LHPoint& offset, unsigned long sample, bool follow,
                   unsigned long play_type, unsigned long loop_count, bool32_t doppler, bool32_t positional,
                   AUDIO_SFX_BANK_TYPE bank_type, bool32_t delay)
{
	GGame::g_game->GameLists.SoundTags.AddToFirst(this);
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(thing->Pos, pos);
	Set(thing, pos, offset, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay, false);
}

SoundTag::SoundTag(const LHPoint& pos, unsigned long sample, bool follow, unsigned long play_type,
                   unsigned long loop_count, bool32_t doppler, bool32_t positional, AUDIO_SFX_BANK_TYPE bank_type,
                   bool32_t delay)
{
	GGame::g_game->GameLists.SoundTags.AddToFirst(this);
	LHPoint noOffset(0.0f, 0.0f, 0.0f);
	Set(NULL, pos, noOffset, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay, false);
}

SoundTag::SoundTag(const LHPoint& pos, unsigned long sample, bool follow, unsigned long play_type,
                   unsigned long loop_count, bool32_t doppler, bool32_t positional, ATMOS_TYPE atmos_type,
                   bool32_t delay)
{
	GGame::g_game->GameLists.SoundTags.AddToFirst(this);
	LHPoint noOffset(0.0f, 0.0f, 0.0f);
	Set(NULL, pos, noOffset, sample, follow, play_type, loop_count, doppler, positional, atmos_type, delay, true);
}

void SoundTag::Set(GameThingWithPos* thing, const LHPoint& pos, const LHPoint& offset, unsigned long sample,
                   bool follow, unsigned long play_type, unsigned long loop_count, bool32_t doppler,
                   bool32_t positional, unsigned long bank_index, bool32_t delay, bool32_t is_atmospheric)
{
	Active = true;
	AttachedThing = thing;
	Pos = pos;
	Offset = offset;
	Sample = sample;
	PlayType = play_type;
	LoopCount = loop_count;
	Doppler = doppler;
	Positional = positional;
	BankIndex = bank_index;
	if (thing != NULL)
	{
		Follow = follow;
	}
	else
	{
		Follow = false;
	}
	IsAtmospheric = is_atmospheric;
	if (positional)
	{
		Delay = delay;
	}
	else
	{
		Delay = 0;
	}
	TurnsElapsed = 0;
}

SoundTag::~SoundTag()
{
	GGame::g_game->GameLists.SoundTags.Remove(this);
}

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

void SoundTag::Process()
{
	TurnsElapsed++;
	GameThingWithPos* thing = AttachedThing;
	if (thing != NULL)
	{
		if (thing->IsFunctional())
		{
			if (Active)
			{
				LHPoint pos;
				if (thing->Get3DSoundPos(&pos) == true)
				{
					GGlobal::Global.audio->PlaySoundEffect(this, pos, Offset, Sample, Follow, PlayType, LoopCount,
					                                       Doppler, Positional, GetBank());
				}
				else
				{
					ToBeDeleted(false);
				}
			}
		}
		else
		{
			ToBeDeleted(false);
		}
	}
	else if (Delay != 0)
	{
		CheckDelay();
	}
	else if (!GGlobal::Global.audio->IsSamplePlaying(this, Sample, GetBank()))
	{
		Delete();
	}
}

void SoundTag::CheckDelay()
{
	float seconds = (float)TurnsElapsed * (float)GGameInfo::Info.MillisecondsPerGameTurn * 0.001f;
	float cameraDistanceSq = GGame::g_game->GetCamera()->GetDistanceSq(Pos);
	float maxDistance = GGlobal::Global.audio->GetGSFXSampleMaxDistance(Sample, GetBank());
	float travelled = SpeedOfSound * seconds;
	if (travelled * travelled < cameraDistanceSq)
	{
		return;
	}
	if (cameraDistanceSq < maxDistance * maxDistance && Active)
	{
		GGlobal::Global.audio->PlaySoundEffect(this, Pos, Sample, PlayType, LoopCount, Doppler, Positional, GetBank());
	}
	Delay = 0;
}

SoundTag* SoundTag::Create(GameThingWithPos* thing, unsigned long sample, bool follow, unsigned long play_type,
                           unsigned long loop_count, bool32_t doppler, bool32_t positional,
                           AUDIO_SFX_BANK_TYPE bank_type, bool32_t delay)
{
	LHPoint offset(0.0f, 0.0f, 0.0f);
	return NEW(194)
		SoundTag(thing, offset, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay);
}

SoundTag* SoundTag::Create(GameThingWithPos* thing, const LHPoint& offset, unsigned long sample, bool follow,
                           unsigned long play_type, unsigned long loop_count, bool32_t doppler, bool32_t positional,
                           AUDIO_SFX_BANK_TYPE bank_type, bool32_t delay)
{
	return NEW(210)
		SoundTag(thing, offset, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay);
}

SoundTag* SoundTag::Create(const LHPoint& pos, unsigned long sample, bool follow, unsigned long play_type,
                           unsigned long loop_count, bool32_t doppler, bool32_t positional, ATMOS_TYPE atmos_type,
                           bool32_t delay)
{
	SoundTag* tag =
		NEW(226) SoundTag(pos, sample, follow, play_type, loop_count, doppler, positional, atmos_type, delay);
	if (tag != NULL && (!positional || delay == 0))
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AtmosBanks[atmos_type];
		options.SampleNumber = sample;
		options.XPos = pos.x;
		options.YPos = pos.y;
		options.ZPos = pos.z;
		options.LoopCount = loop_count;
		options.AttachedObject = tag;
		options.Positional = positional;
		options.PlayType = (LH_SAMPLE_PLAY_TYPE)play_type;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	return tag;
}

SoundTag* SoundTag::Create(const LHPoint& pos, unsigned long sample, bool follow, unsigned long play_type,
                           unsigned long loop_count, bool32_t doppler, bool32_t positional,
                           AUDIO_SFX_BANK_TYPE bank_type, bool32_t delay)
{
	SoundTag* tag =
		NEW(258) SoundTag(pos, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay);
	if (tag != NULL && (!positional || delay == 0))
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[bank_type];
		options.SampleNumber = sample;
		options.XPos = pos.x;
		options.YPos = pos.y;
		options.ZPos = pos.z;
		options.LoopCount = loop_count;
		options.AttachedObject = tag;
		options.Positional = positional;
		options.Follow = false;
		options.PlayType = (LH_SAMPLE_PLAY_TYPE)play_type;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	return tag;
}

SoundTag* SoundTag::Create(const MapCoords& coords, unsigned long sample, bool follow, unsigned long play_type,
                           unsigned long loop_count, bool32_t doppler, bool32_t positional,
                           AUDIO_SFX_BANK_TYPE bank_type, bool32_t delay)
{
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, pos);
	return Create(pos, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay);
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
