#include "GameTimeConstants.h"
#include "Audio.h"
#include "GameThingWithPos.h"
#include "Global.h"
#include "Landscape.h"
#include "Rand.h"
#include "SoundTag.h"

LH_AudioBank* SoundTag::GetBank() const
{
	if (IsAtmospheric)
	{
		return GGlobal::Global.audio->AtmosBanks[BankIndex];
	}
	return GGlobal::Global.audio->GetBank((AUDIO_SFX_BANK_TYPE)BankIndex);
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

SoundTag* SoundTag::Create(const MapCoords& coords, unsigned long sample, bool follow, unsigned long play_type,
                           unsigned long loop_count, bool32_t doppler, bool32_t positional,
                           AUDIO_SFX_BANK_TYPE bank_type, int delay)
{
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, pos);
	return Create(pos, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay);
}
