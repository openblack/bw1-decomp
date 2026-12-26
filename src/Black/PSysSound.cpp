#include "GameTimeConstants.h"
#include "PSysSound.h"
#include "PSysAtomCore.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LHAudio/ver7.0/LH_AudioSystem.h>

#include "Audio.h"
#include "Camera.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "Global.h"

// BW1W120 0093a460 BW1M119 null
static const float SoundMaxDistance = 1200.0f;

// BW1W120 00d4ee70 BW1M119 01b42b70
static PSysSounds Sounds;
// BW1W120 00d4ee68 BW1M119 null
static uint32_t UnusedStatic;
// BW1W120 00d4ee7c BW1M119 null
static uint32_t UnusedStatic2 = 0;
// BW1W120 00d4ee80 BW1M119 01b42b6c
static long PSysSoundCount = 0;

void PSysSoundsInterface::Process()
{
	Sounds.Process();
}

void PSysSoundsInterface::OnClearMap()
{
	Sounds.OnClearMap();
}

void PSysSound::AddToList()
{
	SoundDelay = 0.0f;
	PSysSoundCount++;
	Sounds.InsertIntoList(this);
}

PSysSound::PSysSound() : Previous(NULL), Next(NULL)
{
	AddToList();
}

PSysSound::PSysSound(AtomCore* core, const PSysSoundAction& action)
	: Previous(NULL), Next(NULL), SoundAction(action), SampleStarted(false)
{
	AddToList();
	Core = core;
}

PSysSound::~PSysSound()
{
	PSysSoundCount--;
	Sounds.RemoveFromList(this);
	Flags |= GAME_THING_FLAG_UNAVAILABLE | GAME_THING_FLAG_DEAD;
}

bool32_t PSysSound::Get3DSoundPos(LHPoint* pos)
{
	if (Core != NULL)
	{
		pos->Set(Core->LastDrawPosInfo.Transform.GetPos());
		if (SoundAction.AtLandAltitude)
		{
			pos->y = LH3DIsland::GetAltitude(*pos);
		}
	}
	return true;
}

bool PSysSound::IsActive() const
{
	if (SoundAction.Looping && Core != NULL)
	{
		return true;
	}
	return GGlobal::Global.audio->IsSamplePlaying((Base*)this, AUDIO_SFX_BANK_TYPE_SPELL) ? true : false;
}

PSysSounds::PSysSounds()
{
	Count = 0;
	First = NULL;
}

PSysSounds::~PSysSounds()
{
	ClearAll();
}

void PSysSounds::InsertIntoList(PSysSound* sound)
{
	if (sound != NULL)
	{
		Node* node = new Node;
		if (node != NULL)
		{
			Node* first = First;
			node->Sound = sound;
			node->Next = first;
			First = node;
			Count++;
		}
	}
}

void PSysSounds::RemoveFromList(PSysSound* sound)
{
	Node* previous = NULL;
	Node* node = First;
	while (node != NULL)
	{
		Node* next = node->Next;
		if (node->Sound == sound)
		{
			if (node == First)
			{
				First = next;
			}
			else
			{
				previous->Next = next;
			}
			Count--;
			delete node;
		}
		else
		{
			previous = node;
		}
		node = next;
	}
}

void PSysSounds::ClearAll()
{
	while (First != NULL)
	{
		Node* node = First;
		node->Sound->Core = NULL;
		delete node->Sound;
	}
}

void PSysSounds::OnClearMap()
{
	ClearAll();
}

void PSysSounds::Process()
{
	LH_AudioSystem* audioSystem = GGlobal::Global.audio->AudioSystem;
	float           seconds = GGameInfo::Info.MillisecondsPerGameTurn * 0.001f;
	Node*           node = First;
	while (node != NULL)
	{
		PSysSound* sound = node->Sound;
		Node*      next = node->Next;
		if (sound->Core == NULL)
		{
			LH_SampleInfo* info = NULL;
			audioSystem->LHSampleIsPlaying(GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_SPELL),
			                               (unsigned long)sound, &info);
			if (info != NULL)
			{
				if (sound->SoundAction.FadeStep != 0)
				{
					long volume = info->Volume - sound->SoundAction.FadeStep;
					audioSystem->LHSampleSetVolume(info, max(0, volume));
				}
				if (!sound->SampleStarted)
				{
					long key[SOUND_KEY_LENGTH] = {sound->SoundAction.Level, sound->SoundAction.Alignment, 1,
					                              sound->SoundAction.SurfaceType, sound->SoundAction.Action};
					GGlobal::Global.audio->SamplePlayAnimEffect(
						sound, 0.0f, key, sound->SoundAction.SoftRelease ? 2 : 1,
						GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_SPELL), true, 0.0f, 0.0f);
					sound->SampleStarted = true;
				}
			}
			else
			{
				next = node->Next;
#ifdef VERSION_BW1WCI
				sound->ToBeDeleted(false);
#else
				delete sound;
#endif
			}
		}
		else if (sound->SoundAction.Looping || (sound->SoundAction.TravelsAtSpeedOfSound && sound->SoundDelay > 0.0f &&
		                                        (sound->SoundDelay -= seconds) < 0.0f))
		{
			LHPoint pos;
			sound->Get3DSoundPos(&pos);
			float distanceSq = GGame::g_game->GetCamera()->GetDistanceSq(pos);
			if (distanceSq < SoundMaxDistance * SoundMaxDistance)
			{
				long key[SOUND_KEY_LENGTH] = {sound->SoundAction.Level, sound->SoundAction.Alignment, 1,
				                              sound->SoundAction.SurfaceType, sound->SoundAction.Action};
				GGlobal::Global.audio->SamplePlayAnimEffect(sound, sqrt(distanceSq), key, 0,
				                                            GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_SPELL),
				                                            true, 0.0f, 0.0f);
			}
		}
		node = next;
	}
}

bool32_t PSysSound::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		LoadIt(file, PSysSoundCount);
		file.ReadSafe(SoundAction);
		LoadIt(file, SoundDelay);
		LoadSafe(file, (PSysBase*&)Core);
		LoadIt(file, SampleStarted);
		return true;
	}
	return false;
}

bool32_t PSysSound::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		SaveIt(file, PSysSoundCount);
		file.WriteSafe(SoundAction);
		SaveIt(file, SoundDelay);
		SaveSafe(file, (PSysBase*&)Core);
		SaveIt(file, SampleStarted);
		return true;
	}
	return false;
}
