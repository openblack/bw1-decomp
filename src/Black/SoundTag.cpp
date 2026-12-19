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

// BW1W120 00980530 BW1M119 null
static const float SpeedOfSound = 347.0f;
// BW1W120 00d9a948 BW1M119 null
static uint32_t UnusedStatic = 0;

SoundTag::SoundTag(GameThingWithPos* thing, const LHPoint& offset, unsigned long sample, bool follow,
                   unsigned long play_type, unsigned long loop_count, bool32_t doppler, bool32_t positional,
                   AUDIO_SFX_BANK_TYPE bank_type, bool32_t delay)
{
	GGame::g_game->GameLists.SoundTags.AddToFirst(this);
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(thing->Pos, pos);
	Set(thing, pos, offset, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay, false);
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
		Delayed = delay;
	}
	else
	{
		Delayed = false;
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
	else if (Delayed)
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
	float time = (float)TurnsElapsed * GGameInfo::Info.MillisecondsPerGameTurn * SOUND_TAG_SECONDS_PER_MILLISECOND;
	float distanceSq = GGame::g_game->GetCamera()->GetDistanceSq(Pos);
	float maxDistance = GGlobal::Global.audio->GetGSFXSampleMaxDistance(Sample, GetBank());
	float travelled = SpeedOfSound * time;
	if (travelled * travelled >= distanceSq)
	{
		if (distanceSq < maxDistance * maxDistance && Active)
		{
			GGlobal::Global.audio->PlaySoundEffect(this, Pos, Sample, PlayType, LoopCount, Doppler, Positional,
			                                       GetBank());
		}
		Delayed = false;
	}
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
