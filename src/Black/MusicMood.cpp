#include <limits.h>
#include <string.h>
#include <windows.h>
#include <mmsystem.h>
#include <time.h>
#ifdef VERSION_BW1W100
#include "MusicMoodController.h"
bool MusicMoodController::CreatureMusicMoodEnabled;
#endif
#include "CreatureAttitudeConstants.h" /* For AttitudeFeedbackDecay */
#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "FrontEnd.h"
#include "GatheringBox.h"
#include "MusicMoodCallbacks.h"
#include "MusicMoodController.h"
#include "MusicMood.h"
#include "Serialise.h"
#ifdef VERSION_BW1W100
#include <Lionhead/LHAudio/ver7.0/LH_AudioSystem.h>
#endif

// BW1W120 00bfddf4
static uint32_t RedbookDiscIDKeys[] = {
	0xb16eade1, //
	0x471f295a, //
	0x38bca4d5, //
	0xe41926fc, //
};

// BW1W120 00d410e8
static unsigned long CurrentMusicID;
// BW1W120 00d410e4
static unsigned int CurrentTrack;
// BW1W120 00d410e0
static MusicMood* CurrentMood;
// BW1W120 00d410dc
static float UpdateTimer;
// BW1W120 00d410d8
static MusicMood* Moods;
// BW1W120 00d410d0
static MusicEmotion NullEmotion;
#ifdef VERSION_BW1W100
static LH_AudioSystem* AudioSystem;
#endif

// BW1W120 00633c20 BW1M119 null
unsigned int redbook_tracklength(unsigned int device_id, int track, unsigned int* start, unsigned int* end);
// BW1W120 00633ca0 BW1M119 null
unsigned int redbook_discid(unsigned int device_id);
#ifndef VERSION_BW1W100
// BW1W120 00634360 BW1M119 null
void fn_00634360();
// BW1W120 006343a0 BW1M119 null
void GetCurrentMusicTrack(unsigned long* music_id, unsigned int* track);
#endif

void(__stdcall* MusicMoodCallbacks::SendPacket)(MusicMoodPacket packet);
void(__stdcall* MusicMoodCallbacks::UpdateEmotion)(MusicEmotion& emotion);

bool redbook_status(unsigned int device_id)
{
	if (device_id != 0)
	{
		MCI_STATUS_PARMS status;
		status.dwItem = MCI_STATUS_MODE;
		mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&status);
		switch (status.dwReturn)
		{
		case MCI_MODE_STOP:
			return false;
		case MCI_MODE_PLAY:
			return true;
		}
	}
	return false;
}

unsigned int redbook_gettrack(unsigned int device_id)
{
	MCI_STATUS_PARMS status;
	status.dwItem = MCI_STATUS_CURRENT_TRACK;
	mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&status);
	return status.dwReturn;
}

bool redbook_play(unsigned int device_id, int track)
{
	if (device_id != 0)
	{
		MCI_STATUS_PARMS status;
		status.dwItem = MCI_STATUS_POSITION;
		status.dwTrack = track;
		mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD)&status);
		MCI_PLAY_PARMS play;
		play.dwFrom = status.dwReturn;
		play.dwTo = MUSIC_MOOD_CD_PLAY_TO_POSITION;
		mciSendCommand(device_id, MCI_PLAY, MCI_FROM, (DWORD)&play);
		return true;
	}
	return false;
}

bool redbook_stop(unsigned int device_id)
{
	if (device_id != 0)
		mciSendCommand(device_id, MCI_STOP, 0, 0);
	return true;
}

unsigned int redbook_numtracks(unsigned int device_id)
{
	MCI_STATUS_PARMS status;
	status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
	mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&status);
	return status.dwReturn;
}

unsigned int redbook_tracklength(unsigned int device_id, int track, unsigned int* start, unsigned int* end)
{
	MCI_STATUS_PARMS status;
	status.dwItem = MCI_STATUS_POSITION;
	status.dwTrack = track;
	mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD)&status);
	unsigned int position = status.dwReturn;
	if (start != NULL)
		*start = position;
	status.dwItem = MCI_STATUS_LENGTH;
	mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD)&status);
	unsigned int length = status.dwReturn;
	if (end != NULL)
		*end = position + length;
	return length;
}

unsigned int redbook_discid(unsigned int device_id)
{
	unsigned int numTracks = redbook_numtracks(device_id);
	unsigned int key = 1;
	unsigned int hash = RedbookDiscIDKeys[key] ^ numTracks;
	hash = (hash << 8) | (hash >> 24);
	for (unsigned int track = 0; track < numTracks; track++)
	{
		unsigned int start;
		unsigned int end;
		redbook_tracklength(device_id, track + 1, &start, &end);
		key++;
		hash ^= RedbookDiscIDKeys[key % ARRAY_SIZE(RedbookDiscIDKeys)] ^ start;
		hash = (hash << 8) | (hash >> 24);
		key++;
		hash ^= RedbookDiscIDKeys[key % ARRAY_SIZE(RedbookDiscIDKeys)] ^ end;
		hash = (hash << 8) | (hash >> 24);
	}
	return hash;
}

void MusicMood::SetNumTracks(int num_tracks)
{
	if (num_tracks != NumTracks)
	{
		MusicEmotion* emotions = NULL;
		if (num_tracks != 0)
		{
#ifdef VERSION_BW1W100
			emotions = NEW(150) MusicEmotion[num_tracks];
#else
			emotions = NEW(154) MusicEmotion[num_tracks];
#endif
			if (emotions != NULL)
			{
				if (Emotions != NULL)
					memcpy(emotions, Emotions, min(num_tracks, NumTracks) * sizeof(MusicEmotion));
			}
		}
		delete[] Emotions;
		Emotions = emotions;
		NumTracks = num_tracks;
	}
}

MusicMood::~MusicMood()
{
	delete[] Emotions;
}

MusicMood::MusicMood()
{
	Emotions = NULL;
	NumTracks = 0;
	MusicID = 0;
	LastPlayed = 0;
}

void MusicMoodController::SetNullMood()
{
	if (CurrentMood != NULL)
	{
		UpdateCallback();
		CurrentMood = NULL;
		CurrentTrack = 0;
		CurrentMusicID = 0;
		SendPacket();
	}
}

void MusicMoodController::SendPacket()
{
	MusicMoodPacket packet;
	packet.MusicID = CurrentMusicID;
	packet.Track = CurrentTrack;
	packet.NumTracks = CurrentMood != NULL ? CurrentMood->NumTracks : 0;
	packet.Emotion = GetCurrentMusicEmotion() != NULL ? *GetCurrentMusicEmotion() : NullEmotion;
	if (MusicMoodCallbacks::SendPacket != NULL)
		MusicMoodCallbacks::SendPacket(packet);
}

void MusicMoodController::UpdateCallback()
{
	if (CurrentMood != NULL && MusicMoodCallbacks::UpdateEmotion != NULL && GetCurrentMusicEmotion() != NULL)
		MusicMoodCallbacks::UpdateEmotion(*GetCurrentMusicEmotion());
}

#ifdef VERSION_BW1W100
void MusicMoodController::UpdateOnGameTurn(float delta_time, bool reset)
{
	if (!reset)
	{
		if (!CreatureMusicMoodEnabled)
			return;
	}
	else
		UpdateTimer = MUSIC_MOOD_RESET_TIME;
	UpdateTimer -= delta_time;
	if (UpdateTimer < 0.0f)
	{
		UpdateTimer = MUSIC_MOOD_INACTIVE_UPDATE_TIME;
		if (AudioSystem != NULL && AudioSystem->LHRedbookIsActive())
		{
			UpdateTimer = MUSIC_MOOD_ACTIVE_UPDATE_TIME;
			unsigned int device_id = AudioSystem->LHRedbookGetHandle();
			if (redbook_status(device_id))
			{
				unsigned int track = redbook_gettrack(device_id);
				unsigned int numTracks = redbook_numtracks(device_id);
				unsigned int discID = redbook_discid(device_id);
				if (numTracks != 0 && track != 0 && discID != 0)
				{
					if (discID != CurrentMusicID || track != CurrentTrack || CurrentMood == NULL ||
					    CurrentMood->NumTracks != numTracks)
					{
						UpdateCallback();
						CurrentMusicID = discID;
						CurrentTrack = track;
						for (CurrentMood = Moods; CurrentMood != NULL; CurrentMood = CurrentMood->Next)
						{
							if (CurrentMood->MusicID == discID)
								break;
						}
						if (CurrentMood == NULL)
						{
							CurrentMood = GetNewMood();
							CurrentMood->MusicID = CurrentMusicID;
						}
						CurrentMood->SetNumTracks(numTracks);
						time((time_t*)&CurrentMood->LastPlayed);
						SendPacket();
					}
					return;
				}
			}
			UpdateTimer = MUSIC_MOOD_NO_MUSIC_UPDATE_TIME;
			SetNullMood();
		}
		else
		{
			UpdateTimer = MUSIC_MOOD_INACTIVE_UPDATE_TIME;
			SetNullMood();
		}
	}
}
#else
void MusicMoodController::UpdateOnGameTurn(float delta_time, bool reset)
{
	if (reset)
		UpdateTimer = MUSIC_MOOD_RESET_TIME;
	UpdateTimer -= delta_time;
	if (UpdateTimer < 0.0f)
	{
		UpdateTimer = MUSIC_MOOD_INACTIVE_UPDATE_TIME;
		if (FrontEnd::GatheringDialog->MusicMoodActive())
		{
			bool found = false;
			UpdateTimer = MUSIC_MOOD_ACTIVE_UPDATE_TIME;
			unsigned long musicID = FrontEnd::GatheringDialog->GetMusicID();
			if (musicID != 0)
			{
				found = true;
				if (musicID != CurrentMusicID || CurrentTrack != 1 || CurrentMood == NULL ||
				    CurrentMood->NumTracks != 1)
				{
					UpdateCallback();
					CurrentMusicID = musicID;
					CurrentTrack = 1;
					for (CurrentMood = Moods; CurrentMood != NULL; CurrentMood = CurrentMood->Next)
					{
						if (CurrentMood->MusicID == musicID)
							break;
					}
					if (CurrentMood == NULL)
					{
						CurrentMood = GetNewMood();
						CurrentMood->MusicID = CurrentMusicID;
					}
					CurrentMood->SetNumTracks(1);
					time((time_t*)&CurrentMood->LastPlayed);
					SendPacket();
				}
			}
			if (!found)
			{
				UpdateTimer = MUSIC_MOOD_NO_MUSIC_UPDATE_TIME;
				SetNullMood();
			}
		}
		else
		{
			UpdateTimer = MUSIC_MOOD_INACTIVE_UPDATE_TIME;
			SetNullMood();
		}
	}
}
#endif

#ifdef VERSION_BW1W100
void MusicMoodController::Init(LH_AudioSystem* audio_system)
{
	AudioSystem = audio_system;
	ReadDatabase(NULL);
}
#else
void MusicMoodController::Init()
{
	ReadDatabase(NULL, false);
	CleanMem();
}
#endif

void MusicMoodController::Close()
{
	CleanMem();
}

MusicMood* MusicMoodController::GetNewMood()
{
	int           numMoods = 0;
	MusicMood*    oldest = NULL;
	unsigned long oldestTime = LONG_MAX;
	for (MusicMood* mood = Moods; mood != NULL; mood = mood->Next)
	{
		if (mood->LastPlayed < oldestTime || oldest == NULL)
		{
			oldestTime = mood->LastPlayed;
			oldest = mood;
		}
		numMoods++;
	}
	if (numMoods >= MUSIC_MOOD_MAX_MOODS && oldest != NULL)
	{
		oldest->SetNumTracks(0);
		return oldest;
	}
#ifdef VERSION_BW1W100
	MusicMood* newMood = NEW(300) MusicMood;
#else
	MusicMood* newMood = NEW(304) MusicMood;
#endif
	newMood->Next = Moods;
	Moods = newMood;
	return newMood;
}

#ifdef VERSION_BW1W100
void MusicMoodController::ReadDatabase(Archive* archive)
{
	UpdateCallback();
	CleanMem();
	if (archive != NULL)
	{
		for (;;)
		{
			unsigned long musicID;
			*archive >> musicID;
			if (musicID == 0)
				break;
			MusicMood* mood = GetNewMood();
			mood->MusicID = musicID;
			*archive >> mood->LastPlayed;
			int numTracks;
			*archive >> numTracks;
			mood->SetNumTracks(numTracks);
			int track;
			for (*archive >> track; track != 0; *archive >> track)
			{
				track--;
				*archive >> mood->Emotions[track].Mood;
				*archive >> mood->Emotions[track].Fear;
			}
		}
	}
	SendPacket();
}
#else
void MusicMoodController::ReadDatabase(Archive* archive, bool local_player)
{
	UpdateCallback();
	if (archive != NULL)
	{
		if (local_player)
			CleanMem();
		for (;;)
		{
			unsigned long musicID;
			*archive >> musicID;
			if (musicID == 0)
				break;
			if (local_player)
			{
				MusicMood* mood = GetNewMood();
				mood->MusicID = musicID;
				*archive >> mood->LastPlayed;
				int numTracks;
				*archive >> numTracks;
				mood->SetNumTracks(numTracks);
				int track;
				for (*archive >> track; track != 0; *archive >> track)
				{
					track--;
					*archive >> mood->Emotions[track].Mood;
					*archive >> mood->Emotions[track].Fear;
				}
			}
			else
			{
				unsigned long lastPlayed;
				*archive >> lastPlayed;
				int numTracks;
				*archive >> numTracks;
				int track;
				for (*archive >> track; track != 0; *archive >> track)
				{
					track--;
					float mood;
					*archive >> mood;
					float fear;
					*archive >> fear;
				}
			}
		}
	}
	SendPacket();
}
#endif

void MusicMoodController::WriteDatabase(Archive* archive)
{
	UpdateCallback();
	if (archive != NULL)
	{
		for (MusicMood* mood = Moods; mood != NULL; mood = mood->Next)
		{
			*archive << mood->MusicID;
			*archive << mood->LastPlayed;
			*archive << mood->NumTracks;
			for (int i = 0; i < mood->NumTracks; i++)
			{
				if (mood->Emotions[i].Mood != 0.0f || mood->Emotions[i].Fear != 0.0f)
				{
					*archive << i + 1;
					*archive << mood->Emotions[i].Mood;
					*archive << mood->Emotions[i].Fear;
				}
			}
			*archive << 0;
		}
		*archive << 0;
	}
}

void MusicMoodController::CleanMem()
{
	MusicMood* next;
	for (MusicMood* mood = Moods; mood != NULL; mood = next)
	{
		next = mood->Next;
		delete mood;
	}
	Moods = NULL;
	UpdateTimer = 0.0f;
	CurrentMood = NULL;
	CurrentMusicID = 0;
	CurrentTrack = 0;
}

#ifndef VERSION_BW1W100
void fn_00634360()
{
	if (CurrentMood != NULL)
		MusicMoodController::GetCurrentMusicEmotion();
}
#endif

MusicEmotion* MusicMoodController::GetCurrentMusicEmotion()
{
	if (CurrentMood != NULL)
	{
		if (CurrentTrack >= 1 && CurrentTrack <= CurrentMood->NumTracks)
			return &CurrentMood->Emotions[CurrentTrack - 1];
		return &NullEmotion;
	}
	return NULL;
}

#ifndef VERSION_BW1W100
void GetCurrentMusicTrack(unsigned long* music_id, unsigned int* track)
{
	if (music_id != NULL)
		*music_id = CurrentMusicID;
	if (track != NULL)
		*track = CurrentTrack;
}
#endif
