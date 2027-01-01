#ifndef BW1_DECOMP_LH_WIN_INCLUDED_H
#define BW1_DECOMP_LH_WIN_INCLUDED_H

#include <stddef.h> /* For size_t */
#include <stdint.h> /* For uint32_t */

#define LH_KEY_TO_ASCII_TABLE_SIZE   0x100
#define LH_KEY_TO_ASCII_SHIFT_OFFSET 0x80

#define APP_CURSOR_ID          108
#define APP_MENU_FULLSCREEN_ID 40026

#define GAME_WINDOW_X      50
#define GAME_WINDOW_Y      50
#define GAME_WINDOW_WIDTH  800
#define GAME_WINDOW_HEIGHT 600

#define MOUSE_THREAD_PRIORITY      (-255)
#define MOUSE_THREAD_EVENT_TIMEOUT 40
#define MOUSE_THREAD_SLEEP_TIME    300

// BW1W120 00c3122c BW1M119 011db7a4 (LHCombined Release)
extern char LHKeyToAsciiTable[LH_KEY_TO_ASCII_TABLE_SIZE];

// BW1W120 007db5a0 BW1M119 011606d0 (LHCombined Release)
void LHSnapshotMemoryUsage(char* name);

// BW1W120 007db770 BW1M119 0101c0a0 (LHCombined Release)
float __cdecl LHFlArcTan(float x, float y);

// BW1W120 007db790 BW1M119 null
void* operator new(size_t size, const char* file_name, uint32_t line);

// BW1W120 007db7a0 BW1M119 null
void operator delete(void* block, const char* file_name, uint32_t line);

#ifndef ORIGINAL_LINE
#define ORIGINAL_LINE(line) (line)
#endif

#define NEW(line) new (__FILE__, ORIGINAL_LINE(line))

#endif /* BW1_DECOMP_LH_WIN_INCLUDED_H */
