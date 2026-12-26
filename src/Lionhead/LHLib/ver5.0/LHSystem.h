#ifndef BW1_DECOMP_LH_SYSTEM_INCLUDED_H
#define BW1_DECOMP_LH_SYSTEM_INCLUDED_H

#include <stdint.h> /* For uint32_t */
#include <stddef.h> /* For offsetof */
#include <chlasm/LHKeyBoard.h>

#include <re_common.h> /* For bool32_t (Win32 types come from <windows.h> in the includer) */

#include <assert.h>   /* For static_assert */
#include <wchar.h>    /* For wchar_t */
#include <commctrl.h> /* For TRACKMOUSEEVENT (comctl32's _TrackMouseEvent, pre-NT4 SDK) */

#include <Lionhead/LH3DLib/development/LHColor.h> /* For struct LHColor */

#include "LHConvert.h" /* For class LHConvert */
#include "LHJoypad.h"  /* For struct LHJoypads */
#include "LHMouse.h"   /* For struct LHMouse */
#include "LHDraw.h"    /* For struct LHDraw */
#include "LHScreen.h"  /* For struct LHScreen */
#include "LHScript.h"  /* For class LHScriptX */
#include "LHMem.h"     /* For class LHMem */
#include "LHText.h"    /* For struct LHText */

#define LH_KEYBOARD_CHAR_BUFFER_SIZE 16

#define LH_WM_USER_FIRST (WM_USER + 0x100)
#define LH_WM_USER_END   (WM_USER + 0x200)

// Commands LHMSWindowProc leaves in LHSystem::LastCommand; menu commands use the values above these.
enum LH_COMMAND
{
	LH_COMMAND_CREATED = 0x8001,
	LH_COMMAND_MINIMISED = 0x8002,
	LH_COMMAND_RESIZED = 0x8003,
	LH_COMMAND_MOVED = 0x8004,
	LH_COMMAND_ACTIVATED = 0x8008,
};

struct LHKeyEvent
{
	LH_KEY  Key;
	uint8_t Mod;
	uint8_t _pad[3];
};

// BW1W120 00e8c118 BW1M119 01369178 (LHCombined Release)
extern CRITICAL_SECTION KeyboardControl;

struct LHKeyboard
{
	void(__cdecl* Callback)(unsigned short, LH_KEY, unsigned short, unsigned short, void*);
	void*        CallbackContext;
	uint8_t      KeyState[0x100];
	LH_KEY       CurrentKey;
	uint8_t      ModifierFlags;
	uint8_t      StringBuffer[0x1F];
	LHKeyEvent   KeyEventRing[29];
	uint8_t      _pad214[0x8];
	unsigned int RingRead;
	unsigned int RingWrite;
	unsigned int StringMax;
	unsigned int StringLen;
	LH_KEY       StringEndKey;
	int          StringActive;
	int          CharBuffer[LH_KEYBOARD_CHAR_BUFFER_SIZE];
	int          CharBufferHead;
	int          CharBufferTail;

	// BW1W120 inlined BW1M119 0115dd00 (LHCombined Release)
	LHKeyboard();
	// BW1W120 007dcad0 BW1M119 0113f060 (LHCombined Release)
	unsigned char LHKeyToAscii(LH_KEY key, bool32_t shift);
	// BW1W120 inlined BW1M119 015039b0
	uint8_t IsKeyDown(LH_KEY key) { return KeyState[key]; }
	// BW1W120 007dcaf0 BW1M119 0113ed60 (LHCombined Release)
	void ProcessKeyboard(unsigned short msg, long key_data);
	// BW1W120 007dcc30 BW1M119 0113eca0 (LHCombined Release)
	void StartString(unsigned long max_length, LH_KEY end_key);
	// BW1W120 007dcc90 BW1M119 0113ebc0 (LHCombined Release)
	void StringCollect(LH_KEY key);
	// BW1W120 007dcd10 BW1M119 0113eb80 (LHCombined Release)
	void StopString();
	// BW1W120 007dcd20 BW1M119 0113eb40 (LHCombined Release)
	void RestartString();
	// BW1W120 007dcd30 BW1M119 0113ea90 (LHCombined Release)
	int GetKeyValue(LH_KEY& key, unsigned char& mod);
	// BW1W120 007dcda0 BW1M119 0113e9f0 (LHCombined Release)
	void SetKeyValue();
	// fabricated
	// BW1W120 inlined BW1M119 inlined
	void ClearKey() { CurrentKey = KB_NONE; }
	// BW1W120 inlined BW1M119 0115fd60 (LHCombined Release)
	int GetNumCharsInBuf()
	{
		int used = CharBufferHead - CharBufferTail;
		if (used < 0)
			used += LH_KEYBOARD_CHAR_BUFFER_SIZE;
		return used;
	}
	// BW1W120 inlined BW1M119 inlined
	void ClearCharBuf()
	{
		CharBufferTail = 0;
		CharBufferHead = 0;
	}
	// BW1W120 inlined BW1M119 inlined
	int GetCharFromBuf()
	{
		if (CharBufferHead == CharBufferTail)
			return 0;
		int c = CharBuffer[CharBufferTail];
		CharBufferTail = (CharBufferTail + 1) & (LH_KEYBOARD_CHAR_BUFFER_SIZE - 1);
		return c;
	}
};

enum LH_KEY_SCAN_CODE
{
	LH_KEY_SCAN_LSHIFT = 42,
	LH_KEY_SCAN_RSHIFT = 54,
	LH_KEY_SCAN_EXTENDED_OFFSET = 0x80,
	LH_KEY_SCAN_LCTRL = 29,
	LH_KEY_SCAN_RCTRL = 157,
	LH_KEY_SCAN_LALT = 56,
	LH_KEY_SCAN_RALT = 184
};

enum LH_KEY_MODIFIER
{
	LH_KEY_MODIFIER_SHIFT = 0x10,
	LH_KEY_MODIFIER_CTRL = 0x20,
	LH_KEY_MODIFIER_ALT = 0x40
};

static const unsigned int LH_KEY_DATA_EXTENDED = 0x01000000;
static const unsigned int LH_KEY_DATA_RELEASED = 0x80000000;
static_assert(sizeof(LHKeyboard) == 0x27c, "LHKeyboard is the wrong size");

namespace slim
{
struct TbIMEData;

// The IME helper, constructed on window creation (LHWin.cpp).
struct TbIME
{
	// BW1W120 00e8c104 BW1M119 null
	static TbIME* Instance;

	TbIMEData* Data;

	// Constructors

	// BW1W120 007f3b80 BW1M119 01172120 (LHCombined Release)
	TbIME();
	// BW1W120 007f3c10 BW1M119 011720b0 (LHCombined Release)
	~TbIME();

	// Static methods

	// BW1W120 007f42b0 BW1M119 01171cb0 (LHCombined Release)
	static wchar_t ConvertCHAR8toCHAR16(char c);
	// BW1W120 007f4300 BW1M119 01171c70 (LHCombined Release)
	static void DisableDefaultIme(void* window);

	// Non-virtual methods

	// BW1W120 007f3d00 BW1M119 01172070 (LHCombined Release)
	void Activate(void* window);
	// BW1W120 007f3d10 BW1M119 01172030 (LHCombined Release)
	void UnActivate();
	// Returns a byte (callers test al, not eax).
	// BW1W120 007f3d20 BW1M119 01171fe0 (LHCombined Release)
	bool ProcessMessage(HWND wnd, UINT& msg, WPARAM& w, LPARAM& l, LRESULT& result);
	// BW1W120 007f3d50 BW1M119 01171fa0 (LHCombined Release)
	wchar_t* Composition_Get();
	// BW1W120 007f3d60 BW1M119 01171f50 (LHCombined Release)
	void Composition_SetMaxLength(unsigned int length);
	// BW1W120 007f3d70 BW1M119 01171eb0 (LHCombined Release)
	wchar_t* CandidateList_GetItem(unsigned int index);
	// BW1W120 007f3dc0 BW1M119 01171e60 (LHCombined Release)
	int CandidateList_GetSelectIdx();
	// BW1W120 007f3de0 BW1M119 01171e10 (LHCombined Release)
	void CandidateList_SetViewWindow(unsigned int first, unsigned int last, unsigned int selected);
	// BW1W120 007f3e20 BW1M119 01171dc0 (LHCombined Release)
	void CandidateList_SelectCandidate(unsigned int index);
	// BW1W120 007f3e40 BW1M119 01171d70 (LHCombined Release)
	bool CandidateList_HasContentsChanged();
	// BW1W120 007f40c0 BW1M119 01171f00 (LHCombined Release)
	int CandidateList_GetSize();
	// BW1W120 007f42a0 BW1M119 01171d30 (LHCombined Release)
	wchar_t* GetIMEDescription() const;
};
} // namespace slim

#ifdef VERSION_BW1W130
class CP5DLL;
// BW1W120 null BW1M119 null
extern CP5DLL Glove;
#endif

struct LHSystem;
// BW1W120 00e85040 BW1M119 01380f98 (LHCombined Release)
extern LHSystem LHSys;

struct LHSystem
{
	HINSTANCE  HInstance; /* 0x0  application instance */
	int        CmdShow;   /* 0x4  WinMain's nCmdShow */
	uint32_t   field_0x8; /* 0x8 */
	uint32_t   Terminate; /* 0xc  set once SetTerminate() has run */
	LHScreen   screen;    /* 0x10 */
	LHMouse    mouse;     /* 0x1c4 */
	LHKeyboard keyboard;  /* 0x32c */
#ifndef VERSION_BW1W100
	LHJoypads joypads; /* 0x5a8 */
#endif
	LHDraw             draw;                                             /* 0x82c */
	LHConvert          convert;                                          /* 0x834 */
	LHScriptX<char>    script;                                           /* 0x8c4 */
	LHScriptX<wchar_t> wscript;                                          /* 0x8f4 */
	LHMem              mem;                                              /* 0x924 */
	LHText             text;                                             /* 0x7044 */
	unsigned int       LastCommand;                                      /* 0x706c */
	unsigned int       LastCommandParam;                                 /* 0x7070 */
	void(__cdecl* CommandCallback)(void* context, unsigned int command); /* 0x7074 */
	void* CommandCallbackContext;                                        /* 0x7078 */

#ifdef VERSION_BW1W130
	// Static members

	// BW1W120 null BW1M119 null
	static bool32_t GloveActive;
#endif

	// Non-virtual methods

	// BW1W120 007db8a0 BW1M119 0115d9b0 (LHCombined Release)
	void SetTerminate();
#ifdef VERSION_BW1W130
	// BW1W120 null BW1M119 null
	void InitialiseGlove();
	// BW1W120 null BW1M119 null
	void CloseGlove();
#endif
	// BW1W120 inlined BW1M119 inlined
	uint32_t GetTerminate() const { return Terminate; }
	// BW1W120 inlined BW1M119 inlined
	static LHScreen& GetScreen() { return LHSys.screen; }
	// BW1W120 inlined BW1M119 inlined
	static LHMouse& GetMouse() { return LHSys.mouse; }
	// BW1W120 inlined BW1M119 inlined
	static LHKeyboard& GetKeyboard() { return LHSys.keyboard; }
	// BW1W120 inlined BW1M119 inlined
	static LHDraw& GetDraw() { return LHSys.draw; }
	// BW1W120 inlined BW1M119 inlined
	static LHConvert& GetConvert() { return LHSys.convert; }
	// BW1W120 inlined BW1M119 inlined
	static LHText& GetText() { return LHSys.text; }
};
#ifdef VERSION_BW1W100
static_assert(sizeof(LHSystem) == 0x6df8, "Data type is of wrong size");
#else
static_assert(sizeof(LHSystem) == 0x707c, "Data type is of wrong size");
#endif

// BW1W120 00e8c0f4 BW1M119 0138804c (LHCombined Release)
extern HWND LHMSWindowHandle;
// BW1W120 00e8c0f8 BW1M119 01388058 (LHCombined Release)
extern bool ignore_mouse_thread;
// BW1W120 00e8c0f9 BW1M119 01388059 (LHCombined Release)
extern bool ignore_special_mouse_moves;
// BW1W120 00e8c0fa BW1M119 0138805a (LHCombined Release)
extern bool turn_off_mouse_move_flag;
// BW1W120 00e8c0fc BW1M119 01388054 (LHCombined Release)
extern int bAppMinimized;
// BW1W120 00e8c100 BW1M119 01388050 (LHCombined Release)
extern int bAppResizing;
// BW1W120 00e8c10c BW1M119 0138803c (LHCombined Release)
extern void(__stdcall* UserMessageCallback)(unsigned long, unsigned long, unsigned long);

// BW1W120 007db910 BW1M119 0115fde0 (LHCombined Release)
bool AreMessagesWaitingForOurWindow();
// BW1W120 007db940 BW1M119 0115fdb0 (LHCombined Release)
void ProcessWindowMessages();
// BW1W120 007dbed0 BW1M119 null
void LHTerminate();
// BW1W120 007db8e0 BW1M119 0115fe80 (LHCombined Release)
int TurnOffMenu();
// BW1W120 007db8f0 BW1M119 0115fe20 (LHCombined Release)
int TurnOnMenu();
// BW1W120 007dc9a0 BW1M119 0115f290 (LHCombined Release)
int LHResetMSWindow(unsigned short width, unsigned short height);
// BW1W120 007dcab0 BW1M119 0113f0c0 (LHCombined Release)
void LHResetKeyboard();

inline void LHPixel16::Set(LHColor color)
{
	value =
		((uint8_t)(color.GetB() >> LHSystem::GetScreen().GetBlueScale()) << LHSystem::GetScreen().GetBlueShift()) +
		((uint8_t)(color.GetG() >> LHSystem::GetScreen().GetGreenScale()) << LHSystem::GetScreen().GetGreenShift()) +
		((uint8_t)(color.GetR() >> LHSystem::GetScreen().GetRedScale()) << LHSystem::GetScreen().GetRedShift());
}

inline void LHPixel16::Set(LHColor* color)
{
	value = ((color->GetB() >> LHSystem::GetScreen().GetBlueScale()) << LHSystem::GetScreen().GetBlueShift()) +
	        ((color->GetG() >> LHSystem::GetScreen().GetGreenScale()) << LHSystem::GetScreen().GetGreenShift()) +
	        ((color->GetR() >> LHSystem::GetScreen().GetRedScale()) << LHSystem::GetScreen().GetRedShift());
}

inline LHPixel16::LHPixel16(LHColor color)
{
	Set(color);
}

inline uint8_t LHPixel16::GetR()
{
	return (value & LHSys.screen.RedMask) >> LHSys.screen.GetRedShift();
}

inline uint8_t LHPixel16::GetG()
{
	return (value & LHSys.screen.GreenMask) >> LHSys.screen.GetGreenShift();
}

inline uint8_t LHPixel16::GetB()
{
	return (value & LHSys.screen.BlueMask) >> LHSys.screen.GetBlueShift();
}

inline uint32_t LHPixel16::GetRShifted()
{
	return (uint8_t)(value & LHSystem::GetScreen().RedMask);
}

inline uint32_t LHPixel16::GetGShifted()
{
	return (uint8_t)(value & LHSystem::GetScreen().GreenMask);
}

inline uint32_t LHPixel16::GetBShifted()
{
	return (uint8_t)(value & LHSystem::GetScreen().BlueMask);
}

inline void LHPixel16::Fade(LHPixel16 color)
{
	uint32_t red = GetRShifted() - color.GetRShifted() > 0 ? GetRShifted() - color.GetRShifted() : 0;
	uint32_t green = GetGShifted() - color.GetGShifted() > 0 ? GetGShifted() - color.GetGShifted() : 0;
	uint32_t blue = GetBShifted() - color.GetBShifted() > 0 ? GetBShifted() - color.GetBShifted() : 0;
	value = red + green + blue;
}

inline void LHPixel16::Brighten(LHPixel16 color)
{
	value = (color.GetRShifted() + GetRShifted() < LHSystem::GetScreen().RedMask ? color.GetRShifted() + GetRShifted()
	                                                                             : LHSystem::GetScreen().RedMask) +
	        (color.GetGShifted() + GetGShifted() < LHSystem::GetScreen().GreenMask ? color.GetGShifted() + GetGShifted()
	                                                                               : LHSystem::GetScreen().GreenMask) +
	        (color.GetBShifted() + GetBShifted() < LHSystem::GetScreen().BlueMask ? color.GetBShifted() + GetBShifted()
	                                                                              : LHSystem::GetScreen().BlueMask);
}

inline void LHPixel16::Glass(LHPixel16 color)
{
	value = ((value & LHSystem::GetScreen().ColorLSBMask) + (color.value & LHSystem::GetScreen().ColorLSBMask)) >> 1;
}

inline LH_RETURN LHDraw::Line(long x0, long y0, long x1, long y1, LHColor color, unsigned long mode,
                              uint32_t drawBuffer, unsigned long pixelPitch)
{
	if (LHSystem::GetScreen().depth == 16)
	{
		LHPixel16 pixel;
		pixel.Set(color);
		return Line16(x0, y0, x1, y1, pixel, mode, (LHPixel16*)drawBuffer, pixelPitch);
	}
	return Line24(x0, y0, x1, y1, color, mode, (LHColor*)drawBuffer, pixelPitch);
}

inline LH_RETURN LHDraw::Box(long left, long top, long right, long bottom, LHColor color)
{
	if (LHSystem::GetScreen().depth == 16)
	{
		return Box16(left, top, right, bottom, LHPixel16(color));
	}
	return Box24(left, top, right, bottom, color);
}

inline LH_RETURN LHDraw::Box(long left, long top, long right, long bottom, LHColor color, unsigned long style)
{
	if (LHSystem::GetScreen().depth == 16)
	{
		return Box16(left, top, right, bottom, LHPixel16(color), style);
	}
	return Box24(left, top, right, bottom, color, style);
}

inline LH_RETURN LHDraw::Box(LHRegion region, LHColor color)
{
	return Box(region.start.x, region.start.y, region.end.x, region.end.y, color);
}

inline LH_RETURN LHDraw::Box(LHRegion region, LHColor color, unsigned long style)
{
	return Box(region.start.x, region.start.y, region.end.x, region.end.y, color, style);
}

inline LH_RETURN LHDraw::Pixel(unsigned long x, unsigned long y, LHColor color, unsigned long mode)
{
	if (LHSystem::GetScreen().depth == 16)
	{
		LHPixel16 pixel;
		pixel.Set(color);
		return Pixel16(x, y, pixel, mode);
	}
	return Pixel24(x, y, color, mode);
}

inline LH_RETURN LHDraw::HVLine(long x0, long y0, long x1, long y1, const LHColor& color, unsigned long mode)
{
	if (LHSystem::GetScreen().depth == 16)
	{
		LHPixel16 pixel;
		pixel.Set(color);
		return HVLine16(x0, y0, x1, y1, pixel, mode);
	}
	return HVLine24(x0, y0, x1, y1, color, mode);
}

inline int LHDraw::Sprite(long x, long y, LHSprite* sprite)
{
	if (LHSystem::GetScreen().depth == 16)
		return Sprite16(x, y, sprite);
	return Sprite24(x, y, sprite);
}

inline LH_RETURN LHDraw::Sprite(long x, long y, LHSprite* sprite, unsigned long flags, uint32_t drawBuffer,
                                unsigned long pixelPitch)
{
	if (LHSystem::GetScreen().depth == 16)
		return Sprite16(x, y, sprite, flags, 0, (LHPixel16*)drawBuffer, pixelPitch);
	return Sprite24(x, y, sprite, flags, (LHColor*)drawBuffer, pixelPitch);
}

inline LH_RETURN LHDraw::OneColorSprite(long x, long y, LHSprite* sprite, LHColor color, unsigned long flags)
{
	if (LHSystem::GetScreen().depth == 16)
	{
		LHPixel16 pixel;
		pixel.Set(color);
		return OneColorSprite16(x, y, sprite, pixel, flags);
	}
	return OneColorSprite24(x, y, sprite, color, flags);
}

#endif /* BW1_DECOMP_LH_SYSTEM_INCLUDED_H */
