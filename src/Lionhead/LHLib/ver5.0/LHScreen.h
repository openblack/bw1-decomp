#ifndef BW1_DECOMP_LH_SCREEN_INCLUDED_H
#define BW1_DECOMP_LH_SCREEN_INCLUDED_H

#include <assert.h> /* For static_assert */

enum LH_SCREEN_BUFFER
{
	LH_SCREEN_BUFFER_0x0 = 0x0,
	LH_SCREEN_BUFFER_0x1 = 0x1,
	_LH_SCREEN_BUFFER_COUNT = 0x2
};
#include <ddraw.h>  /* For IDirectDraw7, IDirectDrawClipper, IDirectDrawSurface7 */
#include <stdint.h> /* For int32_t, uint16_t, uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LHCoord.h>  /* For struct LHCoord */
#include <Lionhead/LH3DLib/development/LHRegion.h> /* For struct LHRegion */
#include <re_common.h>                             /* For HWND */

// Forward Declares

struct LHDDEnum;
struct OpaqueWindowPtr;
struct LHColor;

struct LHScreen
{
	LHDDEnum*            DeviceInfoArray; /* 0x0  one record per DirectDraw device */
	int                  opened;          /* 0x4  Open() sets 1, Close() clears */
	uint16_t             width;           /* 0x8  current mode width */
	uint16_t             height;          /* 0xa  current mode height */
	int                  frontPitchBytes; /* 0xc  front surface lPitch (bytes) */
	int                  FrontPixelPitch; /* 0x10 8*lPitch/depth, swapped on flip */
	uint8_t              depth;           /* 0x14 bits per pixel */
	uint8_t              _pad0x15[0x3];
	int                  isLocked;        /* 0x18 Lock() sets 1, Unlock() clears */
	uint32_t             FrontAddress;    /* 0x1c front lpSurface, swapped on flip */
	uint32_t             DrawAddress;     /* 0x20 FrontAddress + windowed client offset */
	uint32_t             backAddress;     /* 0x24 back lpSurface, swapped on flip */
	HWND                 MsWindowHandle;  /* 0x28 windowed-mode HWND */
	IDirectDraw7*        PDirectDraw;     /* 0x2c */
	IDirectDrawSurface7* PPrimarySurface; /* 0x30 */
	IDirectDrawSurface7* PBackSurface;    /* 0x34 */
	LHRegion             GraphicsWindow;  /* 0x38 3D/graphics viewport rect */
	LHRegion             TextWindow;      /* 0x48 text/UI viewport rect */
	LHCoord              MsClientOffset;  /* 0x58 screen position of windowed client area */
	IDirectDrawClipper*  PClipper;        /* 0x60 windowed-mode clipper */
	int                  windowed;        /* 0x64 1 = run in window, 0 = fullscreen */
	uint32_t             RedMask;         /* 0x68 pixel-format R bit mask */
	uint32_t             GreenMask;       /* 0x6c pixel-format G bit mask */
	uint32_t             BlueMask;        /* 0x70 pixel-format B bit mask */
	uint32_t             ColorLSBMask;    /* 0x74 clears each channel's LSB */
	uint8_t              maxRed;          /* 0x78 2^popcount(RedMask)-1 */
	uint8_t              MaxGreen;        /* 0x79 */
	uint8_t              MaxBlue;         /* 0x7a */
	uint8_t              redScale;        /* 0x7b 8 - popcount(RedMask) */
	uint8_t              GreenScale;      /* 0x7c */
	uint8_t              BlueScale;       /* 0x7d */
	uint8_t              RedShift;        /* 0x7e up-shift to channel bit position */
	uint8_t              GreenShift;      /* 0x7f */
	uint8_t              BlueShift;       /* 0x80 */
	uint8_t              _pad0x81[0x3];
	uint32_t             flipFlags;      /* 0x84 Flip dwFlags (VSync setting) */
	int                  backPitchBytes; /* 0x88 back surface lPitch (bytes) */
	int                  backPixelPitch; /* 0x8c 8*lPitch/depth = back pixels/row */
	int                  flipCount;      /* 0x90 incremented every Flip() */
	uint16_t             FrameAccum;     /* 0x94 frames counted since last FPS sample */
	uint16_t             _pad0x96;
	uint8_t              fpsTimer[0x100];      /* 0x98 inline LHTimer blob (reserved) */
	uint32_t             frameTimerTick;       /* 0x198 GetTickCount() reference */
	int                  FrameTimerAccum;      /* 0x19c accumulated scaled ticks */
	float                frameTimerSpeed;      /* 0x1a0 time-scale factor (ctor = 1.0) */
	float                FrameTimerSavedSpeed; /* 0x1a4 saved speed */
	float                MeasuredFPS;          /* 0x1a8 FPS over a ~2000ms window */
	int                  ShowTimingStats;      /* 0x1ac if set, Flip draws FPS overlay */
	float                TargetPercent;        /* 0x1b0 reference % for the Flip FPS format */

	// Constructors

	// BW1W120 007dce20 BW1M119 0114f160 (LHCombined Release)
	LHScreen();

	// Non-virtual methods

	// BW1W120 inlined BW1M119 01008340
	uint16_t Width() { return width; }
	// BW1W120 inlined BW1M119 01008310
	uint16_t Height() { return height; }
	// BW1W120 inlined BW1M119 01145130 (LHCombined Release)
	LHCoord GetMSWindowClientOffset() { return MsClientOffset; }
	// BW1W120 inlined BW1M119 inlined
	HWND GetMSWindowHandle() { return MsWindowHandle; }
	// BW1W120 inlined BW1M119 01145880 (LHCombined Release)
	IDirectDrawSurface7* GetPrimarySurface() { return PPrimarySurface; }
	// BW1W120 inlined BW1M119 01145840 (LHCombined Release)
	IDirectDrawSurface7* GetBackSurface() { return PBackSurface; }
	// BW1W120 inlined BW1M119 0115bb00 (LHCombined Release)
	uint32_t BackAddress() { return backAddress; }
	// BW1W120 inlined BW1M119 0115bb40 (LHCombined Release)
	int BackPixelPitch() { return backPixelPitch; }
	// BW1W120 inlined BW1M119 01131f10 (LHCombined Release)
	LHRegion GetGraphicsWindow() { return GraphicsWindow; }
	// BW1W120 inlined BW1M119 0115ed90 (LHCombined Release)
	LHRegion GetTextWindow() { return TextWindow; }
	// BW1W120 inlined BW1M119 0113fb70 (LHCombined Release)
	uint32_t GetRedMask() { return RedMask; }
	// BW1W120 inlined BW1M119 0113fae0 (LHCombined Release)
	uint32_t GetGreenMask() { return GreenMask; }
	// BW1W120 inlined BW1M119 0113fc00 (LHCombined Release)
	uint32_t GetBlueMask() { return BlueMask; }
	// BW1W120 inlined BW1M119 0113fc90 (LHCombined Release)
	uint32_t GetColorLSBMask() { return ColorLSBMask; }
	// BW1W120 inlined BW1M119 01131c70 (LHCombined Release)
	uint8_t GetMaxRed() { return maxRed; }
	// BW1W120 inlined BW1M119 01131ce0 (LHCombined Release)
	uint8_t GetMaxGreen() { return MaxGreen; }
	// BW1W120 inlined BW1M119 01131d50 (LHCombined Release)
	uint8_t GetMaxBlue() { return MaxBlue; }
	// BW1W120 007e8a30 BW1M119 01132c20 (LHCombined Release)
	uint8_t GetRedShift() { return RedShift; }
	// BW1W120 007e8a40 BW1M119 01132ba0 (LHCombined Release)
	uint8_t GetGreenShift() { return GreenShift; }
	// BW1W120 007e8a50 BW1M119 01132ca0 (LHCombined Release)
	uint8_t GetBlueShift() { return BlueShift; }
	// BW1W120 007e8a60 BW1M119 01132c60 (LHCombined Release)
	uint8_t GetRedScale() { return redScale; }
	// BW1W120 007e8a70 BW1M119 01132be0 (LHCombined Release)
	uint8_t GetGreenScale() { return GreenScale; }
	// BW1W120 007e8a80 BW1M119 01132ce0 (LHCombined Release)
	uint8_t GetBlueScale() { return BlueScale; }

	// BW1W120 007dd850 BW1M119 0114e610 (LHCombined Release)
	void Destructor();
	// BW1W120 007dd8f0 BW1M119 0114e510 (LHCombined Release)
	~LHScreen();
	// BW1W120 007dd020 BW1M119 0114f130 (LHCombined Release)
	void ResetDisplay();
	// BW1W120 007dd0d0 BW1M119 0114f080 (LHCombined Release)
	void SetFullscreenMode(int mode);
	// BW1W120 007dd130 BW1M119 0114f000 (LHCombined Release)
	int DDrawInitialise();
	// BW1W120 007dd360 BW1M119 0114ea10 (LHCombined Release)
	int DDrawInitialiseDevices();
	// BW1W120 007dd930 BW1M119 0114e4a0 (LHCombined Release)
	int SetMSTitle(char* title);
	// BW1W120 007dd960 BW1M119 0114e380 (LHCombined Release)
	int DirectDrawReleaseSurface();
	// BW1W120 007dd9c0 BW1M119 0114e310 (LHCombined Release)
	int Lock(unsigned long flags);
	// BW1W120 007dda90 BW1M119 0114e250 (LHCombined Release)
	int Unlock();
	// BW1W120 007ddad0 BW1M119 0114e1c0 (LHCombined Release)
	int Close();
	// BW1W120 007ddb10 BW1M119 0114e080 (LHCombined Release)
	void SetRGBInfo(_DDPIXELFORMAT* pixel_format);
	// BW1W120 007ddc40 BW1M119 0114de50 (LHCombined Release)
	int Open(uint16_t width, uint16_t height, uint8_t depth);
	// BW1W120 007ddcb0 BW1M119 0114d850 (LHCombined Release)
	int ChangeMode(uint16_t width, uint16_t height, uint8_t depth);
	// BW1W120 007de090 BW1M119 0114d6c0 (LHCombined Release)
	int Flip(bool32_t clear);
	// BW1W120 007de200 BW1M119 0114d500 (LHCombined Release)
	int Clear(LHColor* colour, LHRegion* region);
	// BW1W120 007de2f0 BW1M119 0114d470 (LHCombined Release)
	void SetMSWindowHandle(OpaqueWindowPtr* window);
	// BW1W120 007de320 BW1M119 01009bf0 (LHCombined Release)
	uint16_t SetTimingStats();
	// BW1W120 007de580 BW1M119 0114d2f0 (LHCombined Release)
	int LHFlip(bool32_t clear);
	// BW1W120 007de630 BW1M119 0114d1d0 (LHCombined Release)
	int BlitToMSWindow(LHRegion* region, LHCoord* coord, int param_3);
	// BW1W120 007de6c0 BW1M119 0114d180 (LHCombined Release)
	int GetMSDesktopParams(uint16_t* width, uint16_t* height, uint8_t* depth);
	// BW1W120 007de6d0 BW1M119 0114d100 (LHCombined Release)
	void AltTabDeactivate();
	// BW1W120 007de6f0 BW1M119 0114d050 (LHCombined Release)
	void AltTabReactivate();
	// BW1W120 007de730 BW1M119 0114cef0 (LHCombined Release)
	int RunInMSWindow(int in_window);
	// BW1W120 007de820 BW1M119 0114ce00 (LHCombined Release)
	int SetMSOffset();
	// BW1W120 007de930 BW1M119 0114cc60 (LHCombined Release)
	int SaveBitmap();
	// BW1W120 007dec80 BW1M119 0114c650 (LHCombined Release)
	int GetAvailableVidMem();
	// BW1W120 007decc0 BW1M119 0114c5d0 (LHCombined Release)
	int WaitForVerticalBlank();
	// BW1W120 007ded40 BW1M119 0114c4a0 (LHCombined Release)
	void SetDriver(unsigned long driver);
	// BW1W120 007ded50 BW1M119 0103d180 (LHCombined Release)
	int IsAppMinimized();
	// BW1W120 007e8a20 BW1M119 01145980 (LHCombined Release)
	uint8_t Depth() { return depth; }
	// BW1W120 007e9df0 BW1M119 inlined
	uint8_t MaxDepth() { return 32; }

	// Static members

	// BW1W120 00e8c5d4 BW1M119 0136d644 (LHCombined Release)
	static GUID* lpPreferedDDGUID;
};
static_assert(sizeof(LHScreen) == 0x1b4, "Data type is of wrong size");

// BW1W120 00e8c5b8 BW1M119 0136d650 (LHCombined Release)
extern LHRegion LH_FULL_SCREEN;
// BW1W120 00e8c5cc BW1M119 0136d64c (LHCombined Release)
extern void (*WindowedNotifyCallBackFunction)(int in_window);
// BW1W120 00e8c5d0 BW1M119 0136d648 (LHCombined Release)
extern void (*WindowedNotifyAltTabCallbackFunction)(int active);
// Set while the player is switched away from the game.
// BW1W120 00e8c5e0 BW1M119 0136d1c8 (LHCombined Release)
extern int g_b_inside_tab;

#define LH_SCREEN_DEPTH_16 16

// Asks the window's thread to set the cooperative level of the IDirectDraw7 in wParam.
#define LH_WM_SET_COOPERATIVE_LEVEL (WM_USER + 1)

// BW1W120 007dece0 BW1M119 0114c550 (LHCombined Release)
void LHSetCoopNormal();
// BW1W120 007ded10 BW1M119 0114c4d0 (LHCombined Release)
void LHSetCoopExcl();
// BW1W120 007de8d0 BW1M119 0103f380 (LHCombined Release)
void LHDoMSWindowsProcessing();
// fabricated name
// BW1W120 007dee00
void LHResetFPU();
// fabricated name
// BW1W120 007dee20
void LHSetFPUExceptions(unsigned int mask);

#endif /* BW1_DECOMP_LH_SCREEN_INCLUDED_H */
