#ifndef BW1_DECOMP_LH_SYSTEM_INCLUDED_H
#define BW1_DECOMP_LH_SYSTEM_INCLUDED_H

#include <stdint.h> /* For uint32_t */
#include <stddef.h> /* For offsetof */
#include <chlasm/LHKeyBoard.h>

#include <re_common.h> /* For bool32_t (Win32 types come from <windows.h> in the includer) */

struct LHSystem
{
	HINSTANCE HInstance; /* 0x0  application instance */
	uint32_t  field_0x4; /* 0x4  set from WinMain's 4th arg */
	uint32_t  field_0x8; /* 0x8 */
	uint32_t  Terminate; /* 0xc  set once SetTerminate() has run */

	// Non-virtual methods

	// BW1W120 007db8a0 BW1M119 0115d9b0 (LHCombined Release)
	LRESULT SetTerminate();
};

// The full LHSys aggregate: the file-scope global `LHSys::TheSystem` (0xE85040), built
// by this TU's single static-init constructor. It embeds system/screen/mouse/keyboard/
// joypads/convert/script/text; the fixed-address "globals" other TUs reference are
// members of it and are reached through the static inline accessors below.
// Fixed-width field types keep this layout stable across include contexts.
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

struct LHKeyEvent
{
	int     Key;
	uint8_t Mod;
	uint8_t _pad[3];
};

struct LHKeyboard
{
	// Same lock formerly named gKeyboardCritSec in LHWin.cpp.
	// BW1W120 00e8c118
	static CRITICAL_SECTION CriticalSection;

	void(__cdecl* Callback)(unsigned short, LH_KEY, unsigned short, unsigned short, void*);
	void*        CallbackContext;
	uint8_t      KeyState[0x100];
	int          CurrentKey;
	uint8_t      ModifierFlags;
	uint8_t      StringBuffer[0x1F];
	LHKeyEvent   KeyEventRing[29];
	uint8_t      _pad214[0x8];
	unsigned int RingRead;
	unsigned int RingWrite;
	unsigned int StringMax;
	unsigned int StringLen;
	int          StringEndKey;
	int          StringActive;

	// BW1W120 inlined BW1M119 0115dd00 (LHCombined Release)
	LHKeyboard();
	// BW1W120 007dcad0 BW1M119 0113f060 (LHCombined Release)
	unsigned char LHKeyToAscii(LH_KEY key, bool32_t shift);
	// BW1W120 inlined BW1M119 015039b0
	uint8_t IsKeyDown(LH_KEY key) { return KeyState[key]; }
	// BW1W120 007dcaf0 BW1M119 0113ed60 (LHCombined Release)
	void ProcessKeyboard(unsigned int msg, int key_data);
	// BW1W120 007dcc90 BW1M119 0113ebc0 (LHCombined Release)
	void StringCollect(int key);
	// BW1W120 007dcd10 BW1M119 0113eb80 (LHCombined Release)
	void StopString();
	// BW1W120 007dcd20 BW1M119 0113eb40 (LHCombined Release)
	void RestartString();
	// BW1W120 007dcd30 BW1M119 0113ea90 (LHCombined Release)
	int GetKeyValue(int& key, unsigned char& mod);
	// BW1W120 007dcda0 BW1M119 0113e9f0 (LHCombined Release)
	int SetKeyValue();
	// fabricated
	// BW1W120 inlined BW1M119 inlined
	void ClearKey() { CurrentKey = 0; }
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
static_assert(sizeof(LHKeyboard) == 0x234, "LHKeyboard is the wrong size");

// The typed-character ring fed by WM_CHAR / WM_USER+0x10 and drained by the front end.
// One object (Buffer and the cursors may alias) — separate globals change the codegen.
struct CharRing
{
	int Buffer[16]; /* 0x00 */
	int Head;       /* 0x40 */
	int Tail;       /* 0x44 */

	// The Mac declares this on LHKeyboard, which suggests the ring is really the tail of that class.
	// BW1W120 inlined BW1M119 0115fd60 (LHCombined Release)
	int GetNumCharsInBuf()
	{
		int used = Head - Tail;
		if (used < 0)
			used += 0x10;
		return used;
	}
	// fabricated
	// BW1W120 inlined BW1M119 inlined
	void Clear()
	{
		Tail = 0;
		Head = 0;
	}
	// fabricated
	// BW1W120 inlined BW1M119 inlined
	int GetCharFromBuf()
	{
		if (Head == Tail)
			return 0;
		int c = Buffer[Tail];
		Tail = (Tail + 1) & 0xF;
		return c;
	}
};

namespace slim
{
struct TbIMEData;

// The IME helper, constructed on window creation (LHWin.cpp).
struct TbIME
{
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

struct LHSys
{
	LHSystem   system;   /* 0x0 */
	LHScreen   screen;   /* 0x10 */
	LHMouse    mouse;    /* 0x1c4 */
	LHKeyboard keyboard; /* 0x32c */
	CharRing   charRing; /* 0x560 */
#ifndef VERSION_BW1W100
	LHJoypads joypads; /* 0x5a8 */
#endif
	LHDraw             draw;             /* 0x82c */
	LHConvert          convert;          /* 0x834 */
	LHScriptX<char>    script;           /* 0x8c4 */
	LHScriptX<wchar_t> wscript;          /* 0x8f4 */
	LHMem              mem;              /* 0x924 */
	LHText             text;             /* 0x7044 */
	unsigned int       LastCommand;      /* 0x706c */
	unsigned int       LastCommandParam; /* 0x7070 */
#ifdef VERSION_BW1W100
	uint8_t field_0x6df0[0x10];
#else
	uint8_t field_0x7074[0xC];
#endif
#if defined(VERSION_BW1W130)
	bool32_t GloveActive; /* 0x7080 */
	uint8_t  field_0x7084[4];
#endif
	int          LastMouseMsgTime;        /* 0x7080 */
	unsigned int QueryCancelAutoPlayMsg;  /* 0x7084 registered "QueryCancelAutoPlay" message */
	uint8_t      QueryCancelAutoPlayInit; /* 0x7088 bit 0 = message registered */
	uint8_t      _pad7089[3];
#if defined(VERSION_BW1W130)
	uint8_t field_0x7094[4];
#endif
	HANDLE  AppEvent;    /* 0x708c signalled on WM_MOUSEMOVE, waited on by the mouse thread */
	HCURSOR ArrowCursor; /* 0x7090 */
	HCURSOR AppCursor;   /* 0x7094 */
#if defined(VERSION_BW1W130)
	uint8_t field_0x70a4[4];
#endif
	TRACKMOUSEEVENT TrackMouseEventInfo; /* 0x7098 */
	HACCEL          Accel;               /* 0x70a8 */
	uint8_t         field_0x70ac[4];
	HMENU           Menu;         /* 0x70b0 */
	HWND            Window;       /* 0x70b4 the game's top-level window */
	uint8_t         field_0x70b8; /* 256-colour failure marker (byte store in LHScreen::ChangeMode) */
	uint8_t         field_0x70b9;
	bool            TurnOffMouseMove;   /* 0x70ba */
	uint8_t         AltTabPending;      /* 0x70bb */
	int             AppMinimized;       /* 0x70bc */
	int             AppMinimizedByUs;   /* 0x70c0 */
	slim::TbIME*    TbIME;              /* 0x70c4 */
	uint8_t         MouseThreadRunning; /* 0x70c8 */
	uint8_t         TerminateRequested; /* 0x70c9 */
	uint8_t         _pad70ca[2];
	void(__stdcall* MessageHook)(unsigned long, unsigned long, unsigned long); /* 0x70cc; Mac UserMessageCallback */
	int     LastKey;                                                           /* 0x70d0 */
	uint8_t field_0x70d4[4];

	// Constructors

	// BW1W120 007db800 BW1M119 inlined
	LHSys();

	// The one instance, at 0xE85040, built by LHWin.cpp's static-init constructor.
	static LHSys TheSystem;

	// Static inline accessors — the binary has no getters (neighbour TUs compile to
	// direct absolute loads), so these are source-level style only and must inline.
	// NB /Ob0 TUs (LHScript.cpp) must use TheSystem.<member> directly instead.
	static LHSys&      Get() { return TheSystem; }
	static LHSystem&   GetSystem() { return TheSystem.system; }
	static LHScreen&   GetScreen() { return TheSystem.screen; }
	static LHMouse&    GetMouse() { return TheSystem.mouse; }
	static LHKeyboard& GetKeyboard() { return TheSystem.keyboard; }
	static LHDraw&     GetDraw() { return TheSystem.draw; }
	static LHConvert&  GetConvert() { return TheSystem.convert; }
	static LHText&     GetText() { return TheSystem.text; }
	static HINSTANCE   GetInstance() { return TheSystem.system.HInstance; }
	static HWND        GetWindow() { return TheSystem.Window; }
};
#if defined(VERSION_BW1W100)
static_assert(sizeof(LHSys) == 0x6E58, "LHSys is the wrong size");
#elif defined(VERSION_BW1W130)
static_assert(sizeof(LHSys) == 0x70E8, "LHSys is the wrong size");
#else
static_assert(sizeof(LHSys) == 0x70D8, "LHSys is the wrong size");
#endif
static_assert(offsetof(LHSys, keyboard) == 0x32c, "LHSys keyboard offset changed");
static_assert(offsetof(LHSys, charRing) == 0x560, "LHSys charRing offset changed");
#if defined(VERSION_BW1W100)
static_assert(offsetof(LHSys, draw) == 0x5a8, "LHSys draw offset changed");
static_assert(offsetof(LHSys, mem) == 0x6a0, "LHSys mem offset changed");
static_assert(offsetof(LHSys, text) == 0x6dc0, "LHSys text offset changed");
static_assert(offsetof(LHSys, Window) == 0x6e34, "LHSys Window offset changed");
static_assert(offsetof(LHSys, LastKey) == 0x6e50, "LHSys LastKey offset changed");
#else
static_assert(offsetof(LHSys, draw) == 0x82c, "LHSys draw offset changed");
static_assert(offsetof(LHSys, mem) == 0x924, "LHSys mem offset changed");
static_assert(offsetof(LHSys, text) == 0x7044, "LHSys text offset changed");
#if defined(VERSION_BW1W130)
static_assert(offsetof(LHSys, Window) == 0x70c4, "LHSys Window offset changed");
static_assert(offsetof(LHSys, LastKey) == 0x70e0, "LHSys LastKey offset changed");
#else
static_assert(offsetof(LHSys, Window) == 0x70b4, "LHSys Window offset changed");
static_assert(offsetof(LHSys, LastKey) == 0x70d0, "LHSys LastKey offset changed");
#endif
#endif

// BW1W120 007db910
bool AnyWindowMessages();
// BW1W120 007db940 BW1M119 0115fdb0 (LHCombined Release)
void ProcessWindowMessages();
// BW1W120 007dbed0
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
	value = ((uint8_t)(color.GetB() >> LHSys::GetScreen().GetBlueScale()) << LHSys::GetScreen().GetBlueShift()) +
	        ((uint8_t)(color.GetG() >> LHSys::GetScreen().GetGreenScale()) << LHSys::GetScreen().GetGreenShift()) +
	        ((uint8_t)(color.GetR() >> LHSys::GetScreen().GetRedScale()) << LHSys::GetScreen().GetRedShift());
}

inline void LHPixel16::Set(LHColor* color)
{
	value = ((color->GetB() >> LHSys::GetScreen().GetBlueScale()) << LHSys::GetScreen().GetBlueShift()) +
	        ((color->GetG() >> LHSys::GetScreen().GetGreenScale()) << LHSys::GetScreen().GetGreenShift()) +
	        ((color->GetR() >> LHSys::GetScreen().GetRedScale()) << LHSys::GetScreen().GetRedShift());
}

inline LHPixel16::LHPixel16(LHColor color)
{
	Set(color);
}

inline uint8_t LHPixel16::GetR()
{
	return (value & LHSys::GetScreen().RedMask) >> LHSys::GetScreen().RedShift;
}

inline uint8_t LHPixel16::GetG()
{
	return (value & LHSys::GetScreen().GreenMask) >> LHSys::GetScreen().GreenShift;
}

inline uint8_t LHPixel16::GetB()
{
	return (value & LHSys::GetScreen().BlueMask) >> LHSys::GetScreen().BlueShift;
}

inline uint32_t LHPixel16::GetRShifted()
{
	return (uint8_t)(value & LHSys::GetScreen().RedMask);
}

inline uint32_t LHPixel16::GetGShifted()
{
	return (uint8_t)(value & LHSys::GetScreen().GreenMask);
}

inline uint32_t LHPixel16::GetBShifted()
{
	return (uint8_t)(value & LHSys::GetScreen().BlueMask);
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
	value = (color.GetRShifted() + GetRShifted() < LHSys::GetScreen().RedMask ? color.GetRShifted() + GetRShifted()
	                                                                          : LHSys::GetScreen().RedMask) +
	        (color.GetGShifted() + GetGShifted() < LHSys::GetScreen().GreenMask ? color.GetGShifted() + GetGShifted()
	                                                                            : LHSys::GetScreen().GreenMask) +
	        (color.GetBShifted() + GetBShifted() < LHSys::GetScreen().BlueMask ? color.GetBShifted() + GetBShifted()
	                                                                           : LHSys::GetScreen().BlueMask);
}

inline void LHPixel16::Glass(LHPixel16 color)
{
	value = ((value & LHSys::GetScreen().ColorLSBMask) + (color.value & LHSys::GetScreen().ColorLSBMask)) >> 1;
}

inline LH_RETURN LHDraw::Line(long x0, long y0, long x1, long y1, LHColor color, unsigned long mode,
                              uint32_t drawBuffer, unsigned long pixelPitch)
{
	if (LHSys::GetScreen().depth == 16)
	{
		LHPixel16 pixel;
		pixel.Set(color);
		return Line16(x0, y0, x1, y1, pixel, mode, (LHPixel16*)drawBuffer, pixelPitch);
	}
	return Line24(x0, y0, x1, y1, color, mode, (LHColor*)drawBuffer, pixelPitch);
}

inline LH_RETURN LHDraw::Box(long left, long top, long right, long bottom, LHColor color)
{
	if (LHSys::GetScreen().depth == 16)
	{
		return Box16(left, top, right, bottom, LHPixel16(color));
	}
	return Box24(left, top, right, bottom, color);
}

inline LH_RETURN LHDraw::Box(long left, long top, long right, long bottom, LHColor color, unsigned long style)
{
	if (LHSys::GetScreen().depth == 16)
	{
		return Box16(left, top, right, bottom, LHPixel16(color), style);
	}
	return Box24(left, top, right, bottom, color, style);
}

inline LH_RETURN LHDraw::Box(const LHRegion& region, LHColor color)
{
	return Box(region.start.x, region.start.y, region.end.x, region.end.y, color);
}

inline LH_RETURN LHDraw::Box(const LHRegion& region, LHColor color, unsigned long style)
{
	return Box(region.start.x, region.start.y, region.end.x, region.end.y, color, style);
}

inline LH_RETURN LHDraw::Pixel(unsigned long x, unsigned long y, LHColor color, unsigned long mode)
{
	if (LHSys::GetScreen().depth == 16)
	{
		LHPixel16 pixel;
		pixel.Set(color);
		return Pixel16(x, y, pixel, mode);
	}
	return Pixel24(x, y, color, mode);
}

inline LH_RETURN LHDraw::HVLine(long x0, long y0, long x1, long y1, const LHColor& color, unsigned long mode)
{
	if (LHSys::GetScreen().depth == 16)
	{
		LHPixel16 pixel;
		pixel.Set(color);
		return HVLine16(x0, y0, x1, y1, pixel, mode);
	}
	return HVLine24(x0, y0, x1, y1, color, mode);
}

inline int LHDraw::Sprite(long x, long y, LHSprite* sprite)
{
	if (LHSys::GetScreen().depth == 16)
		return Sprite16(x, y, sprite);
	return Sprite24(x, y, sprite);
}

inline LH_RETURN LHDraw::Sprite(long x, long y, LHSprite* sprite, unsigned long flags, uint32_t drawBuffer,
                                unsigned long pixelPitch)
{
	if (LHSys::GetScreen().depth == 16)
		return Sprite16(x, y, sprite, flags, 0, (LHPixel16*)drawBuffer, pixelPitch);
	return Sprite24(x, y, sprite, flags, (LHColor*)drawBuffer, pixelPitch);
}

inline LH_RETURN LHDraw::Sprite24Col(long x, long y, LHSprite* sprite, unsigned long flags, uint32_t drawBuffer,
                                     unsigned long pixelPitch)
{
	if (LHSys::GetScreen().depth == LH_SCREEN_DEPTH_16)
		return Sprite24To16(x, y, sprite, flags, (LHPixel16*)drawBuffer, pixelPitch);
	return Sprite24(x, y, sprite, flags, (LHColor*)drawBuffer, pixelPitch);
}

inline LH_RETURN LHDraw::ScaledSpriteCol(long x, long y, unsigned long destWidth, unsigned long destHeight,
                                         LHSprite* sprite, unsigned long flags)
{
	if (LHSys::GetScreen().depth == LH_SCREEN_DEPTH_16)
		return ScaledSprite16(x, y, destWidth, destHeight, sprite, flags);
	return ScaledSprite24(x, y, destWidth, destHeight, sprite, flags);
}

inline LH_RETURN LHDraw::ScaledSprite24Col(long x, long y, unsigned long destWidth, unsigned long destHeight,
                                           LHSprite* sprite, unsigned long flags)
{
	if (LHSys::GetScreen().depth == LH_SCREEN_DEPTH_16)
		return ScaledSprite24To16(x, y, destWidth, destHeight, sprite, flags);
	return ScaledSprite24(x, y, destWidth, destHeight, sprite, flags);
}

inline LH_RETURN LHDraw::OneColorSprite(long x, long y, LHSprite* sprite, LHColor color, unsigned long flags)
{
	if (LHSys::GetScreen().depth == 16)
	{
		LHPixel16 pixel;
		pixel.Set(color);
		return OneColorSprite16(x, y, sprite, pixel, flags);
	}
	return OneColorSprite24(x, y, sprite, color, flags);
}

#endif /* BW1_DECOMP_LH_SYSTEM_INCLUDED_H */
