#ifndef BW1_DECOMP_MUSIC_MOOD_CONTROLLER_INCLUDED_H
#define BW1_DECOMP_MUSIC_MOOD_CONTROLLER_INCLUDED_H

struct MusicEmotion
{
	float Mood;
	float Fear;
	// Inliner IL size: 32
	// BW1W120 inlined BW1M119 01114130
	MusicEmotion() { Reset(); }
	// Inliner IL size: 31
	// BW1W120 inlined BW1M119 0101b410
	void Reset()
	{
		Fear = 0.0f;
		Mood = 0.0f;
	}
};

struct MusicMoodPacket
{
	unsigned int Track;
	unsigned int NumTracks;
	unsigned int MusicID;
	MusicEmotion Emotion;
	// Inliner IL size: 52
	// BW1W120 0054b910 BW1M119 0101b3a0
	MusicMoodPacket()
	{
		MusicID = 0;
		NumTracks = 0;
		Track = 0;
	}
};

class Archive;
#ifdef VERSION_BW1W100
class LH_AudioSystem;
#endif
struct MusicMood;

class MusicMoodController
{
public:
	// BW1W120 00d06438
#ifdef VERSION_BW1W100
	static bool CreatureMusicMoodEnabled;
#else
	static unsigned int CreatureMusicMoodEnabled;
#endif
#ifdef VERSION_BW1W100
	static void Init(LH_AudioSystem* audio_system);
#else
	// BW1W120 00634020 BW1M119 01114300
	static void Init();
#endif
	// BW1W120 00634040 BW1M119 011142a0
	static void Close();
	// BW1W120 00633ef0 BW1M119 01090dc0
	static void UpdateOnGameTurn(float delta_time, bool reset);
	// BW1W120 00634370 BW1M119 01113bf0
	static MusicEmotion* GetCurrentMusicEmotion();
	// BW1W120 00634230 BW1M119 01113d80
	static void WriteDatabase(Archive* archive);
#ifdef VERSION_BW1W100
	static void ReadDatabase(Archive* archive);
#else
	// BW1W120 006340e0 BW1M119 01113ef0
	static void ReadDatabase(Archive* archive, bool local_player);
#endif
	// BW1W120 00634300 BW1M119 01113c90
	static void CleanMem();
	// BW1W120 00634050 BW1M119 01114170
	static MusicMood* GetNewMood();
	// BW1W120 00633ec0 BW1M119 011143c0
	static void UpdateCallback();
	// BW1W120 00633e40 BW1M119 011144d0
	static void SendPacket();
	// BW1W120 00633e00 BW1M119 011145c0
	static void SetNullMood();
};

#endif /* BW1_DECOMP_MUSIC_MOOD_CONTROLLER_INCLUDED_H */
