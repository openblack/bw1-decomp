#ifndef BW1_DECOMP_LH_MOUSE_INCLUDED_H
#define BW1_DECOMP_LH_MOUSE_INCLUDED_H

#include <assert.h>
#include <stdint.h>

#include <Lionhead/LH3DLib/development/LHCoord.h>
#include <Lionhead/LH3DLib/development/LHRegion.h>

#include "LHScreen.h"

#define LH_MOUSE_TIMER_ID 1

#define LH_WM_START_ANIMATION   (WM_APP + 5)
#define LH_WM_STOP_ANIMATION    (WM_APP + 6)
#define LH_WM_UPDATE_CURSOR     (WM_APP + 7)
#define LH_WM_MOUSE_THREAD_MOVE (WM_APP + 9)

enum LH_MOUSE_IMAGE_TYPE
{
	LH_MOUSE_IMAGE_TYPE_0x00 = 0x0,
	LH_MOUSE_IMAGE_TYPE_HIDDEN = 0x1,
	LH_MOUSE_IMAGE_TYPE_ARROW = 0x2,
	LH_MOUSE_IMAGE_TYPE_0x03 = 0x3,
	LH_MOUSE_IMAGE_TYPE_0x04 = 0x4,
	LH_MOUSE_IMAGE_TYPE_0x05 = 0x5,
	LH_MOUSE_IMAGE_TYPE_0x06 = 0x6,
	LH_MOUSE_IMAGE_TYPE_SYSTEM_MASK = LH_MOUSE_IMAGE_TYPE_HIDDEN | LH_MOUSE_IMAGE_TYPE_ARROW | LH_MOUSE_IMAGE_TYPE_0x04,
	LH_MOUSE_IMAGE_TYPE_SURFACE = 0x8,
	LH_MOUSE_IMAGE_TYPE_0x09 = 0x9,
	LH_MOUSE_IMAGE_TYPE_0x0a = 0xa,
	LH_MOUSE_IMAGE_TYPE_0x0b = 0xb,
	LH_MOUSE_IMAGE_TYPE_0x0c = 0xc,
	LH_MOUSE_IMAGE_TYPE_0x0d = 0xd,
	LH_MOUSE_IMAGE_TYPE_0x0e = 0xe,
	LH_MOUSE_IMAGE_TYPE_0x0f = 0xf,
	LH_MOUSE_IMAGE_TYPE_0x10 = 0x10,
	LH_MOUSE_IMAGE_TYPE_0x11 = 0x11,
	LH_MOUSE_IMAGE_TYPE_0x12 = 0x12,
	LH_MOUSE_IMAGE_TYPE_0x13 = 0x13,
	LH_MOUSE_IMAGE_TYPE_0x14 = 0x14,
	LH_MOUSE_IMAGE_TYPE_0x15 = 0x15,
	LH_MOUSE_IMAGE_TYPE_0x16 = 0x16,
	LH_MOUSE_IMAGE_TYPE_0x17 = 0x17,
	LH_MOUSE_IMAGE_TYPE_0x18 = 0x18,
	LH_MOUSE_IMAGE_TYPE_0x19 = 0x19,
	LH_MOUSE_IMAGE_TYPE_0x1a = 0x1a,
	LH_MOUSE_IMAGE_TYPE_0x1b = 0x1b,
	LH_MOUSE_IMAGE_TYPE_0x1c = 0x1c,
	LH_MOUSE_IMAGE_TYPE_0x1d = 0x1d,
	LH_MOUSE_IMAGE_TYPE_0x1e = 0x1e,
	LH_MOUSE_IMAGE_TYPE_0x1f = 0x1f,
	LH_MOUSE_IMAGE_TYPE_SPRITE = 0x20,
	LH_MOUSE_IMAGE_TYPE_0x21 = 0x21,
	LH_MOUSE_IMAGE_TYPE_0x22 = 0x22,
	LH_MOUSE_IMAGE_TYPE_0x23 = 0x23,
	LH_MOUSE_IMAGE_TYPE_0x24 = 0x24,
	LH_MOUSE_IMAGE_TYPE_0x25 = 0x25,
	LH_MOUSE_IMAGE_TYPE_0x26 = 0x26,
	LH_MOUSE_IMAGE_TYPE_0x27 = 0x27,
	LH_MOUSE_IMAGE_TYPE_0x28 = 0x28,
	LH_MOUSE_IMAGE_TYPE_0x29 = 0x29,
	LH_MOUSE_IMAGE_TYPE_0x2a = 0x2a,
	LH_MOUSE_IMAGE_TYPE_0x2b = 0x2b,
	LH_MOUSE_IMAGE_TYPE_0x2c = 0x2c,
	LH_MOUSE_IMAGE_TYPE_0x2d = 0x2d,
	LH_MOUSE_IMAGE_TYPE_0x2e = 0x2e,
	LH_MOUSE_IMAGE_TYPE_0x2f = 0x2f,
	LH_MOUSE_IMAGE_TYPE_0x30 = 0x30,
	LH_MOUSE_IMAGE_TYPE_0x31 = 0x31,
	LH_MOUSE_IMAGE_TYPE_0x32 = 0x32,
	LH_MOUSE_IMAGE_TYPE_0x33 = 0x33,
	LH_MOUSE_IMAGE_TYPE_0x34 = 0x34,
	LH_MOUSE_IMAGE_TYPE_0x35 = 0x35,
	LH_MOUSE_IMAGE_TYPE_0x36 = 0x36,
	LH_MOUSE_IMAGE_TYPE_0x37 = 0x37,
	LH_MOUSE_IMAGE_TYPE_0x38 = 0x38,
	LH_MOUSE_IMAGE_TYPE_0x39 = 0x39,
	LH_MOUSE_IMAGE_TYPE_0x3a = 0x3a,
	LH_MOUSE_IMAGE_TYPE_0x3b = 0x3b,
	LH_MOUSE_IMAGE_TYPE_0x3c = 0x3c,
	LH_MOUSE_IMAGE_TYPE_0x3d = 0x3d,
	LH_MOUSE_IMAGE_TYPE_0x3e = 0x3e,
	LH_MOUSE_IMAGE_TYPE_0x3f = 0x3f,
	LH_MOUSE_IMAGE_TYPE_ANIMATED = 0x40,
	_LH_MOUSE_IMAGE_TYPE_COUNT = 0x41
};

enum LH_MOUSE_EVENT_TYPE
{
	LH_MOUSE_EVENT_TYPE_0x1 = 0x1,
	LH_MOUSE_EVENT_TYPE_TIMER = 0x2,
	LH_MOUSE_EVENT_TYPE_MOVE = 0x4,
	LH_MOUSE_EVENT_TYPE_0x8 = 0x8,
	LH_MOUSE_EVENT_TYPE_BUTTON = 0x40,
	LH_MOUSE_EVENT_TYPE_0x80 = 0x80,
	LH_MOUSE_EVENT_TYPE_0x100 = 0x100,
	LH_MOUSE_EVENT_TYPE_0x200 = 0x200,
	LH_MOUSE_EVENT_TYPE_DEFAULT_MASK = LH_MOUSE_EVENT_TYPE_0x1 | LH_MOUSE_EVENT_TYPE_TIMER | LH_MOUSE_EVENT_TYPE_MOVE,
	LH_MOUSE_EVENT_TYPE_CALLBACK_MASK = LH_MOUSE_EVENT_TYPE_DEFAULT_MASK | LH_MOUSE_EVENT_TYPE_BUTTON,
	LH_MOUSE_EVENT_TYPE_REDRAW_MASK = 0x3FF & ~(LH_MOUSE_EVENT_TYPE_TIMER | LH_MOUSE_EVENT_TYPE_BUTTON),
};

// Playback mode passed to LHMouse::Animate.
enum LH_ANIMATE_TYPE
{
	LH_ANIMATE_TYPE_STOP = 0x0,      /* stop, restore the previous image */
	LH_ANIMATE_TYPE_LOOP = 0x1,      /* loop forward */
	LH_ANIMATE_TYPE_PING_PONG = 0x2, /* ping-pong */
	LH_ANIMATE_TYPE_ONCE = 0x3,      /* one shot */
};

// Source-image kind passed to LHMouse::SetAnimateImages.
enum LH_ANIMATE_IMAGE_TYPE
{
	LH_ANIMATE_IMAGE_TYPE_0x0 = 0x0, /* LHSpriteFrameBank (multi-part frames) */
	LH_ANIMATE_IMAGE_TYPE_0x1 = 0x1, /* LHSpriteList (single-part frames) */
};

// Bits of LHMouse::Buttons, set by LHMouse::SetButtons from the window's mouse messages.
// A *_DOWN bit stays set while the button is held and is cleared by the matching *_UP.
enum LH_MOUSE_BUTTON
{
	LH_MOUSE_BUTTON_LEFT_DOWN = 0x01,
	LH_MOUSE_BUTTON_RIGHT_DOWN = 0x02,
	LH_MOUSE_BUTTON_LEFT_UP = 0x04,
	LH_MOUSE_BUTTON_RIGHT_UP = 0x08,
	LH_MOUSE_BUTTON_LEFT_DOUBLE_CLICK = 0x10,
	LH_MOUSE_BUTTON_RIGHT_DOUBLE_CLICK = 0x20,
	LH_MOUSE_BUTTON_MIDDLE_DOWN = 0x40,
	LH_MOUSE_BUTTON_MIDDLE_UP = 0x80,
};

struct LHSprite;
struct LHSurface;

struct LHMouse
{
	LH_SCREEN_BUFFER ScreenBuffer;
	uint32_t(__cdecl* DrawCallback)(void*, LH_MOUSE_EVENT_TYPE, unsigned long, unsigned long);
	bool32_t            Locked;
	bool32_t            DoubleBuffered;
	bool32_t            FixedWorkingArea;
	LH_MOUSE_IMAGE_TYPE ImageMode;
	LH_MOUSE_IMAGE_TYPE DefaultImageMode;
	uint32_t            SpriteFlags;
	uint16_t            SpriteColor16;
	uint16_t            field_22;
	unsigned int        EventMask;
	uint8_t             BufferToggle;
	uint8_t             _pad0x29[3];
	LHSurface*          SaveSurface[2];
	LHSurface*          ScratchSurface;
	LHSprite*           SingleSprite;
	LHSurface*          SingleSurface;
	LHSurface*          SurfaceCursor;
	bool32_t            IsWheelPresent;
	uint32_t            NumButtons;
	bool32_t            UsesSpriteList;
	void*               FrameBank;
	LHCoord*            FramePartOffsets;
	LHSurface**         FrameSurfaces;
	uint16_t            FrameCount16;
	uint16_t            field_5e;
	int                 CurrentFrame;
	int                 FrameCount;
	uint16_t            AnimParam;
	uint16_t            field_6a;
	LH_ANIMATE_TYPE     AnimType;
	bool32_t            AnimReverse;
	LHRegion            SavedRegion;
	LHRegion            PrevSavedRegion;
	LHRegion            DrawRegion;
	LHRegion            PrevDrawRegion;
	LHCoord             Hotspot;
	LHCoord             DefaultPos;
	LHCoord             PinPos;
	bool32_t            Pinned;
	LHCoord             CurrentPos;
	LHCoord             field_d8;
	LHCoord             AccumDelta;
	LHCoord             EffectivePos;
	LHCoord             Margin;
	bool32_t            UsePadding;
	int                 MouseWheelAccum;
	uint8_t             Buttons;
	uint8_t             _pad0x101[3];
	LHCoord             ButtonPos[9];
	uint8_t             ButtonPressed;
	uint8_t             _pad0x14d[3];
	void*               CallbackArg1;
	uint8_t             gap_154[16];
	int                 CallbackArg2;

	// Constructors

	// BW1W120 007e4f20 BW1M119 01146690 (LHCombined Release)
	LHMouse();
	// BW1W120 inlined BW1M119 014f93b0
	bool32_t GetMouseWheelPresent() { return IsWheelPresent; }
	// BW1W120 inlined BW1M119 014f9300
	uint32_t GetNumberOfButtons() { return NumButtons; }

	// Non-virtual methods

	// BW1W120 inlined BW1M119 01001230 (LHCombined Release)
	LHCoord Pos() { return DefaultPos; }
	// BW1W120 inlined BW1M119 010621e0 (LHCombined Release)
	LHCoord LButtonPressedPos() { return ButtonPos[0]; }
	// BW1W120 inlined BW1M119 010141f0
	void ClearDeltaPos() { AccumDelta.Set(0, 0); }
	// BW1W120 inlined BW1M119 015e7b90
	LHCoord& GetDeltaPos() { return AccumDelta; }
	// BW1W120 inlined BW1M119 01093b90
	LHCoord DeltaPos()
	{
		UpdateDeltaPos();
		return AccumDelta;
	}

	// BW1W120 007e4810 BW1M119 0103ca00 (LHCombined Release)
	void UpdateDeltaPos();
	// BW1W120 007e48c0 BW1M119 01146b10 (LHCombined Release)
	static int InitDirectInput();
	// BW1W120 007e49a0 BW1M119 01007030 (LHCombined Release)
	int UpdateCurrentPos(LHCoord coord);
	// BW1W120 007e4b40 BW1M119 01146a60 (LHCombined Release)
	void SetMouseMargin(LHCoord margin);
	// BW1W120 007e4b80 BW1M119 0103fa00 (LHCombined Release)
	void SetButtons(uint8_t button);
	// BW1W120 007e4e40 BW1M119 01146850 (LHCombined Release)
	int SetPosition(LHCoord* position);
	// BW1W120 007e4ed0 BW1M119 01146790 (LHCombined Release)
	int SetPositionRel(LHCoord* delta);
	// Inliner IL size: 71
	// BW1W120 inlined BW1M119 01144f40 (LHCombined Release)
	void UnDraw();
	// Inliner IL size: 37
	// BW1W120 inlined BW1M119 01145180 (LHCombined Release)
	void Lock();
	// BW1W120 inlined BW1M119 01144f10 (LHCombined Release)
	void Unlock();
	// Inliner IL size: 62
	// BW1W120 inlined BW1M119 inlined
	void SetDoubleBuffered(bool32_t double_buffered);
	// BW1W120 007e4f90 BW1M119 011462b0 (LHCombined Release)
	int SetWorkingArea(uint16_t width, uint16_t height);
	// BW1W120 007e5330 BW1M119 011461d0 (LHCombined Release)
	int SetSpriteFlags(unsigned long flags);
	// BW1W120 007e53b0 BW1M119 01146000 (LHCombined Release)
	int SetCursor(void* image, LH_MOUSE_IMAGE_TYPE image_type, bool32_t realloc_surface);
	// BW1W120 007e5550 BW1M119 01145fa0 (LHCombined Release)
	void PinImage(int16_t x, int16_t y);
	// BW1W120 007e55c0 BW1M119 01145a30 (LHCombined Release)
	void UpdateDrawRegions(LHSurface* surface);
	// BW1W120 007e57c0 BW1M119 0103f460 (LHCombined Release)
	void Draw(LH_SCREEN_BUFFER buffer, LH_MOUSE_EVENT_TYPE event_type);
	// BW1W120 007e5b20 BW1M119 01145690 (LHCombined Release)
	void SetCurrentCursorAnimFrame(unsigned long frame);
	// BW1W120 007e5b30 BW1M119 011454e0 (LHCombined Release)
	void SetAnimFrame();
	// BW1W120 007e5bf0 BW1M119 011451b0 (LHCombined Release)
	void SetAnimateImages(LH_ANIMATE_IMAGE_TYPE image_type, void* images, unsigned long index);
	// BW1W120 007e5ea0 BW1M119 01144d10 (LHCombined Release)
	void Animate(LH_ANIMATE_TYPE anim_type, uint16_t param, unsigned long frame_count);
	// BW1W120 007e6070 BW1M119 01144740 (LHCombined Release)
	int GetScreenUnderCursorNoSetup(LHSurface* surface, LHSurface* prev_surface);

	// Static methods

	// BW1W120 007e4960 BW1M119 null
	static int ShutdownDirectInput();
};
static_assert(sizeof(LHMouse) == 360, "Data type is of wrong size");

// BW1W120 00c311a4 BW1M119 011de844 (LHCombined Release)
extern bool special_wheel_flag;
// BW1W120 00e90650 BW1M119 0136d1b0 (LHCombined Release)
extern CRITICAL_SECTION MouseControl;

#endif /* BW1_DECOMP_LH_MOUSE_INCLUDED_H */
