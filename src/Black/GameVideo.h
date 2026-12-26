#ifndef BW1_DECOMP_GAME_VIDEO_INCLUDED_H
#define BW1_DECOMP_GAME_VIDEO_INCLUDED_H

#define VIDEO_TIMER_DELAY       16
#define VIDEO_TIMER_RESOLUTION  5
#define VIDEO_WAIT_US           500
#define VIDEO_FADE_SECONDS      8
#define VIDEO_PRELOAD_TRIES     10
#define VIDEO_MUSIC_START_FRAME 2

// BW1W120 00844c80 BW1M119 01009d90 (LHCombined Release)
void EnterVideoSection();
// BW1W120 00844ca0 BW1M119 01009dc0 (LHCombined Release)
void LeaveVideoSection();
// BW1W120 0054a940 BW1M119 0149cdf0
void DeleteVideo(bool finished);
// BW1W120 0054aa40 BW1M119 010cf490
void VideoPoll(bool enter_section, bool leave_section);
// BW1W120 00642610 BW1M119 0137a330
void Good_sleep_us(long microseconds);
// BW1W120 0054ae20 BW1M119 015a07b0
void PauseGame(int pause);
// BW1W120 0054ab00 BW1M119 inlined
void StartVideoTimer();
// BW1W120 0054ab20 BW1M119 01507220
void LoadAndInitVideo(char* path, int fade_seconds);

// BW1W120 00d01984 BW1M119 019c9720
extern bool VideoUnskippable;

#endif /* BW1_DECOMP_GAME_VIDEO_INCLUDED_H */
