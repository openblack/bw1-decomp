#ifndef BW1_DECOMP_LOADING_SCREEN_INCLUDED_H
#define BW1_DECOMP_LOADING_SCREEN_INCLUDED_H

#ifdef VERSION_BW1WCI
#define LOADING_SCREEN_TIP_VIDEO_PATH ".\\data\\tips\\tips"
#else
#define LOADING_SCREEN_TIP_VIDEO_PATH ".\\data\\tips.bik"
#endif

#define LOADING_SCREEN_REGISTRY_KEY "Software\\Lionhead Studios Ltd\\Black & White"
#ifdef VERSION_BW1WCI
#define LOADING_SCREEN_GAME_VERSION_VALUE    "CIGameVersion"
#define LOADING_SCREEN_DEVELOPER_PATCH_VALUE "CIIsDeveloperPatch"
#define LOADING_SCREEN_PLAY_COUNT_VALUE      "CreatureIslePlaycount"
#else
#define LOADING_SCREEN_GAME_VERSION_VALUE    "GameVersion"
#define LOADING_SCREEN_DEVELOPER_PATCH_VALUE "IsDeveloperPatch"
#endif

enum LOADING_FRAME
{
	LOADING_FRAME_DISABLED = 0,
	LOADING_FRAME_ANIMATED = 1,
	LOADING_FRAME_STATIC = 2,
};

struct LoadingScreen
{
	// BW1W120 00bf3bac
	static bool Active;
	// BW1W120 00d318c8
	static int Time;
};

// BW1W120 005f3cc0 BW1M119 0110ba60
void ReinitLoadingScreen();
// BW1W120 005f3ce0 BW1M119 0110b940
void MakeTipVideo();
// BW1W120 005f3d90 BW1M119 0110b8d0
void ClearTipVideo();
// BW1W120 005f3dc0 BW1M119 0110a3e0
void DrawLoading(float fade, float progress);
// BW1W120 005f4c90 BW1M119 0110a150
void StartTipOfTheDayText();
// BW1W120 005f4e40 BW1M119 01109f80
void RenderLoadingFrame(bool flip);

#endif /* BW1_DECOMP_LOADING_SCREEN_INCLUDED_H */
