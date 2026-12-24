#ifndef BW1_DECOMP_PC_MAIN_INCLUDED_H
#define BW1_DECOMP_PC_MAIN_INCLUDED_H

#include <windows.h> /* For HINSTANCE */
#include <chlasm/LHKeyBoard.h>

#include <re_common.h> /* For bool32_t */

// BW1W120 00d019c5
extern bool AssertionKeyCapture;
// BW1W120 00d019c8
extern LH_KEY AssertionKey;

// BW1W120 00d46abe BW1M119 019c8baa
extern bool ARGS_FORCEINETCONN;
// BW1W120 00d46abf BW1M119 019c8ba9
extern bool ARGS_NOINETCONN;
// BW1W120 00d46ac1 BW1M119 019c8ba7
extern bool ARGS_CONVERT;
// BW1W120 00d46ac3 BW1M119 019c8ba5
extern bool ARGS_NOLOADMUSIC;
#ifdef VERSION_BW1WCI
// BW1WCI 00dc7e45 BW1MCI119 01a58bd0
extern bool ARGS_JOYPAD;
#endif
// BW1W120 00d46ac5 BW1M119 null
extern bool QuittingMultiplayerGame;
// BW1W120 00d46ab8 BW1M119 019c8bb0
extern bool CDFound;

// BW1W120 006418f0 BW1M119 null
bool32_t FindGameCD();
// BW1W120 006419f0 BW1M119 01370680
void stop_draw_sprite_to_screen();

// BW1W120 00641a10 BW1M119 010d9b70
bool IsACmdLineString(char* cmd_line, const char* cmd);
// BW1W120 00641aa0 BW1M119 01125700
void ScanParameters();
// BW1W120 00641c60 BW1M119 0115ab10
int pc_main(int argc, char* argv[]);
// BW1W120 007dee50 BW1M119 inlined
int __stdcall WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, char* lpCmdLine, int nShowCmd);
// BW1W120 00642610 BW1M119 0137a330
void Good_sleep_us(long us);
#ifdef VERSION_BW1WCI
// BW1WCI 00658af0 BW1MCI119 null
void ConvertLogoScanline(uint16_t* source, uint8_t* dest, int width);
#endif
// BW1W120 00642950 BW1M119 0153d320
void PlayLogoScreens();
// BW1W120 006426f0 BW1M119 0115e760
void PlayPreIntroVideo();

#define CD_RETRY_MS   1000
#define CD_TIMEOUT_MS 30000

#ifdef VERSION_BW1WCI
#define LOGO_CD_PATH       "%c:\\logo"
#define LOGO_PATH          ".\\data\\logo"
#define LOGO_MAX_WIDTH     1024
#define LOGO_PIXEL_BYTES   3
#define LOGO_FRACTION_BITS 16
#define LOGO_BLUE_MASK     0x1f
#define LOGO_CHANNEL_MASK  0xf8

#define GAME_CD_VOLUME    "BNWCI"
#define GAME_WINDOW_TITLE "Black & White Creature Isle"
#define BW_UNINSTALL_REGISTRY_KEY                                                                                      \
	"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\{E51B4CD9-A0A6-4324-B26A-31B3F2DE26CE}"
#define BW_EXE_PATH    "..\\runblack.exe"
#define BW_MESHES_PATH "..\\Data\\AllMeshes.g3d"
#else
#define LOGO_CD_PATH      "%c:\\logo.bik"
#define LOGO_PATH         ".\\data\\logo.bik"
#define GAME_CD_VOLUME    "BNW"
#define GAME_WINDOW_TITLE "Black & White"
#endif

#define START_SYSTEM_OUT_OF_MEMORY 3

// BW1W120 00642d80 BW1M119 015cd990
int start_system();
// BW1W120 00643420 BW1M119 011afad0
int free_system();

#endif /* BW1_DECOMP_PC_MAIN_INCLUDED_H */
