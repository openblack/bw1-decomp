#include "Lionhead/LH3DLib/development/LH3DRender.h"
#include <Lionhead/LHLib/ver5.0/LHScreen.h>

#include <stddef.h> /* For size_t */
#include <string.h> /* For memcmp, memset, strcpy, strlen, strstr */
#include <ctype.h>  /* For tolower */
#include <stdio.h>  /* For sprintf */
#include <windows.h>
#include <ddraw.h>

#include <Lionhead/LH3DLib/development/LHRegionF.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>     /* For struct LH3DMem */
#include <Lionhead/LH3DLib/development/LH3DTech.h>    /* For g_b_any_voodoo */
#include <Lionhead/LH3DLib/development/LH3DTexture.h> /* For g_b_banshee, g_b_voodoo2 */
#include <Lionhead/LH3DLib/development/LH3DVRAMTex.h> /* For struct LH3DVRAMTex */
#include <Lionhead/LH3DLib/development/LHColor.h>     /* For struct LHColor */
#include <Lionhead/LH3DLib/development/LHDDEnum.h>    /* For struct LHDDEnum */
#include <Lionhead/LH3DLib/development/LHIlib.h>      /* For class LHIlib */
#include <Lionhead/LHFile/ver3.0/BitmapInfo.h>        /* For class BitmapInfo */
#include <Lionhead/LHLib/ver5.0/LHTimer.h>            /* For struct LHTimer */
#include <Lionhead/LHLib/ver5.0/LHMouse.h>            /* For LHMouse::Draw */
#include <Lionhead/LHLib/ver5.0/LHSurface.h>          /* For struct LHSurface */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>           /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>              /* For operator new(size_t, const char*, uint32_t) */
#include <Lionhead/LHLog/ver4.0/LHRegistry.h>         /* For RegistryRetrieveULong */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>          /* For LHSPrintf */

// BW1W120 0081bbd0 BW1M119 010bd5b0 (LHCombined Release)
void Report3D(const char* fmt, ...);

// LHGetBits(mask, &scale, &shift): scale = 8 - popcount(mask),
// shift = bitpos - popcount, returns max = 2^popcount - 1.
// BW1W120 007ddba0 BW1M119 0114df70 (LHCombined Release)
int LHGetBits(unsigned long mask, unsigned char* scale, unsigned char* shift);

__declspec(dllimport) int LHAssertIgnoreAllAsserts;
void                      sub_FC1285(uint32_t backAddress);

uint32_t LHDDEnum::g_count = 0;
LHRegion LH_FULL_SCREEN;
void (*WindowedNotifyCallBackFunction)(int in_window) = NULL;
void (*WindowedNotifyAltTabCallbackFunction)(int active) = NULL;
GUID* LHScreen::lpPreferedDDGUID = NULL;

// BW1W120 007dce20 BW1M119 0114f160 (LHCombined Release)
LHScreen::LHScreen()
{
	frameTimerSpeed = 1.0f;
	FrameTimerSavedSpeed = 0.0f;
	DWORD tick = GetTickCount();
	float speed = frameTimerSpeed;
	frameTimerTick = tick;
	FrameTimerAccum = 0;
	if (speed != 0.0f)
	{
		FrameTimerSavedSpeed = frameTimerSpeed;
		DWORD   delta = GetTickCount() - frameTimerTick;
		__int64 acc = (unsigned int)FrameTimerAccum;
		FrameTimerAccum = (int)((double)delta * frameTimerSpeed + (double)(int)acc);
		frameTimerTick = GetTickCount();
		frameTimerSpeed = 0.0f;
	}
	if (frameTimerSpeed != 0.0f)
	{
		FrameTimerSavedSpeed = frameTimerSpeed;
		DWORD   delta = GetTickCount() - frameTimerTick;
		__int64 acc = (unsigned int)FrameTimerAccum;
		FrameTimerAccum = (int)((double)delta * frameTimerSpeed + (double)(int)acc);
		frameTimerTick = GetTickCount();
		frameTimerSpeed = 0.0f;
	}

	opened = 0;
	PBackSurface = NULL;
	PPrimarySurface = NULL;

	DeviceInfoArray = NEW(43) LHDDEnum[LHDD_ENUM_MAX_DEVICES];

	SetFullscreenMode(0);

	ShowTimingStats = 0;
	TargetPercent = 0.0f;
	isLocked = 0;

	// VSync: registry read miss => 1 (wait); VSync value != 0 => 1; == 0 => 8 (no-vsync).
	unsigned long vsync;
	if (!RegistryRetrieveULong("Software\\Lionhead Studios Ltd\\Black & White\\BWSetup", "VSync", &vsync))
		flipFlags = vsync != 0 ? 1 : 8;
	else
		flipFlags = 1;

	DirectDrawCreateEx(NULL, (LPVOID*)&PDirectDraw, IID_IDirectDraw7, NULL);
}

void LHScreen::Destructor()
{
	if (!LH3DMem::g_open)
	{
		Report3D("Not Open!\n");
	}
	else if (LH3DMem::g_current_count || LH3DMem::g_current_amount)
	{
		Report3D("LH3DMem: Bad release: %d allocations, %d mem!\n", LH3DMem::g_current_count,
		         LH3DMem::g_current_amount);
	}
	LHIlib::LH3DRenderClose();
	if (PClipper)
	{
		PClipper->Release();
		PClipper = NULL;
	}
	if (PDirectDraw)
	{
		PDirectDraw->RestoreDisplayMode();
		if (IsWindow(MsWindowHandle))
			LHSetCoopNormal();
	}
	DirectDrawReleaseSurface();
	if (PDirectDraw)
	{
		PDirectDraw->Release();
		PDirectDraw = NULL;
	}
}

LHScreen::~LHScreen()
{
	Destructor();
	delete[] DeviceInfoArray;
	DeviceInfoArray = NULL;
}

// BW1W120 007dd020 BW1M119 0114f130 (LHCombined Release)
void LHScreen::ResetDisplay()
{
	DEVMODEA dm;
	dm.dmSize = 148;
	dm.dmDriverExtra = 0;
	if (EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &dm))
	{
		int width = dm.dmPelsWidth;
		int height = dm.dmPelsHeight;
		dm.dmSize = 148;
		dm.dmDriverExtra = 0;
		dm.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;
		dm.dmPelsWidth = 800;
		dm.dmPelsHeight = 600;
		ChangeDisplaySettingsA(&dm, 0x40000000);
		dm.dmSize = 148;
		dm.dmDriverExtra = 0;
		dm.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;
		dm.dmPelsWidth = width;
		dm.dmPelsHeight = height;
		ChangeDisplaySettingsA(&dm, 0x40000000);
	}
}

// BW1W120 007dd0d0 BW1M119 0114f080 (LHCombined Release)
void LHScreen::SetFullscreenMode(int mode)
{
	if (mode)
	{
		LHAssertIgnoreAllAsserts = 1;
		windowed = 0;
		SetWindowLongA(LHSystem::GetScreen().GetMSWindowHandle(), GWL_STYLE, WS_POPUP);
		SetWindowLongA(LHSystem::GetScreen().GetMSWindowHandle(), GWL_EXSTYLE, WS_EX_TOPMOST);
		TurnOffMenu();
	}
	else
	{
		windowed = 1;
	}
}

// BW1W120 007dd130 BW1M119 0114f000 (LHCombined Release)
int LHScreen::DDrawInitialise()
{
	int result = DDrawInitialiseDevices();
	PDirectDraw->CreateClipper(0, &PClipper, NULL);
	return result;
}

// BW1W120 007dd160 BW1M119 0114eef0 (LHCombined Release)
int CheckDescForVoodoo(char* deviceIdentifier)
{
	char buf[1024];
	strcpy(buf, deviceIdentifier);
	for (unsigned int i = 0; i < strlen(buf); i++)
		buf[i] = tolower(buf[i]);
	if (strstr(buf, "3dfx") || strstr(buf, "voodoo"))
		return 1;
	return 0;
}

// BW1W120 007dd210 BW1M119 0114ee10 (LHCombined Release)
int CheckDescForBanshee(char* deviceIdentifier)
{
	char buf[1024];
	strcpy(buf, deviceIdentifier);
	for (unsigned int i = 0; i < strlen(buf); i++)
		buf[i] = tolower(buf[i]);
	return strstr(buf, "banshee") != 0;
}

// BW1W120 007dd2a0 BW1M119 0114ecf0 (LHCombined Release)
int CheckDescForPowerVRKYRO(char* deviceIdentifier)
{
	char buf[1024];
	strcpy(buf, deviceIdentifier);
	for (unsigned int i = 0; i < strlen(buf); i++)
		buf[i] = tolower(buf[i]);
	if (strstr(buf, "kyro") || strstr(buf, "PowerVR"))
		return 1;
	Report3D("NOT A KYRO\n");
	return 0;
}

// BW1W120 007dd5c0 BW1M119 0114e730 (LHCombined Release)
int __stdcall DDEnumCallback(GUID* guid, char* driver_desc, char* driver_name, void* context)
{
	Report3D("   /------------------------------------------------------------\n");
	Report3D("   | DD Driver : %s\n", driver_desc);
	Report3D("   |             %s\n", driver_name);

	LHDDEnum* devices = (LHDDEnum*)context;
	uint32_t  index = LHDDEnum::g_count;
	if (guid)
	{
		devices[index].DriverGUIDStorage = *guid;
		devices[index].DriverGUID = &devices[index].DriverGUIDStorage;
		Report3D("   | this is an added display.\n");
		devices[index].IsSecondary = true;
	}
	else
	{
		Report3D("   | this is the primary display.\n");
		devices[index].DriverGUID = NULL;
		memset(&devices[index].DriverGUIDStorage, 0, sizeof(GUID));
		devices[index].IsSecondary = false;
	}
	devices[index].IsVoodoo = devices[index].IsSecondary;
#ifndef VERSION_BW1W100
	devices[index].IsBanshee = false;
#endif
	memset(&devices[index].DeviceGUID, 0, sizeof(GUID));
	strncpy(devices[index].Description, driver_desc, sizeof(devices[index].Description) - 1);

	IDirectDraw* directDraw;
	DirectDrawCreate(guid, &directDraw, NULL);
	IDirectDraw7* directDraw7 = NULL;
	if (directDraw->QueryInterface(IID_IDirectDraw7, (void**)&directDraw7) == DD_OK && directDraw7)
	{
		DDDEVICEIDENTIFIER2 identifier;
		if (directDraw7->GetDeviceIdentifier(&identifier, 0) == DD_OK)
		{
			devices[index].DeviceGUID = identifier.guidDeviceIdentifier;
			strncpy(devices[index].Description, identifier.szDescription, sizeof(devices[index].Description) - 1);
			Report3D("   | Driver Version %s\n", identifier.szDriver);
		}
		if (directDraw7)
			directDraw7->Release();
	}

	devices[index].IsVoodoo |= CheckDescForVoodoo(devices[index].Description);
#ifndef VERSION_BW1W100
	devices[index].IsBanshee |= CheckDescForBanshee(devices[index].Description);
#endif

	DDCAPS caps;
	DDCAPS helCaps;
	memset(&caps, 0, sizeof(caps));
	memset(&helCaps, 0, sizeof(helCaps));
	caps.dwSize = sizeof(caps);
	helCaps.dwSize = sizeof(helCaps);
	directDraw->GetCaps(&caps, &helCaps);
	if (caps.dwCaps & DDCAPS_3D)
	{
		Report3D("   | 3D hardware capabilities.\n");
		LHDDEnum::g_count++;
	}
	else
	{
		Report3D("   | No 3D hardware capabilities.\n");
	}
	directDraw->Release();
	Report3D("   \\------------------------------------------------------------\n");
	return DDENUMRET_OK;
}

// BW1W120 007dd360 BW1M119 0114ea10 (LHCombined Release)
int LHScreen::DDrawInitialiseDevices()
{
	LHDDEnum::g_count = 0;
	DirectDrawEnumerateA((LPDDENUMCALLBACKA)DDEnumCallback, DeviceInfoArray);
	uint32_t selected = 0;
	if (LHDDEnum::g_count != 0)
	{
		if (PDirectDraw)
		{
			PDirectDraw->Release();
			PDirectDraw = NULL;
		}

		DDDEVICEIDENTIFIER2 identifier;
		if (lpPreferedDDGUID)
		{
			for (uint32_t i = 0; i < LHDDEnum::g_count; i++)
			{
				if (IsEqualGUID(DeviceInfoArray[i].DeviceGUID, *lpPreferedDDGUID))
				{
					DirectDrawCreateEx(&DeviceInfoArray[i].DriverGUIDStorage, (LPVOID*)&PDirectDraw, IID_IDirectDraw7,
					                   NULL);
					selected = i;
					if (DeviceInfoArray[i].IsSecondary)
						g_b_voodoo2 = true;
					if (DeviceInfoArray[i].IsVoodoo)
						g_b_any_voodoo = true;
#ifndef VERSION_BW1W100
					if (DeviceInfoArray[i].IsBanshee)
						g_b_banshee = true;
#endif
					PDirectDraw->GetDeviceIdentifier(&identifier, 0);
					g_b_any_kyro |= CheckDescForPowerVRKYRO(identifier.szDescription);
					g_b_any_kyro |= CheckDescForPowerVRKYRO(identifier.szDriver);
					goto created;
				}
			}
		}
		DirectDrawCreateEx(NULL, (LPVOID*)&PDirectDraw, IID_IDirectDraw7, NULL);
		PDirectDraw->GetDeviceIdentifier(&identifier, 0);
		g_b_any_voodoo |= CheckDescForVoodoo(identifier.szDescription);
		g_b_any_voodoo |= CheckDescForVoodoo(identifier.szDriver);
		g_b_banshee |= CheckDescForBanshee(identifier.szDescription);
		g_b_banshee |= CheckDescForBanshee(identifier.szDriver);
		g_b_any_kyro |= CheckDescForPowerVRKYRO(identifier.szDescription);
		g_b_any_kyro |= CheckDescForPowerVRKYRO(identifier.szDriver);

	created:
		if (g_b_voodoo2)
			LHSystem::GetScreen().SetFullscreenMode(1);
		Report3D("Display selected: %s.\n", DeviceInfoArray[selected].Description);
		return 0;
	}
	return 2;
}

// BW1W120 007dd930 BW1M119 0114e4a0 (LHCombined Release)
int LHScreen::SetMSTitle(char* title)
{
	int result = 0;
	if (!SetWindowTextA(MsWindowHandle, title))
		result = 2;
	return result;
}

// BW1W120 007dd960 BW1M119 0114e380 (LHCombined Release)
int LHScreen::DirectDrawReleaseSurface()
{
	if (PBackSurface)
	{
		int refs = PBackSurface->AddRef();
		if (refs > 0)
		{
			int i = refs;
			do
				PBackSurface->Release();
			while (--i);
		}
		PBackSurface = NULL;
	}
	if (PPrimarySurface)
	{
		int refs = PPrimarySurface->AddRef();
		if (refs > 0)
		{
			int i = refs;
			do
				PPrimarySurface->Release();
			while (--i);
		}
		PPrimarySurface = NULL;
	}
	return 0;
}

// BW1W120 007dd9c0 BW1M119 0114e310 (LHCombined Release)
int LHScreen::Lock(unsigned long flags)
{
	if (isLocked)
	{
		static int dummy = 0;
		dummy = 0;
		return 2;
	}

	DDSURFACEDESC2 desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = 124;
	HRESULT hr = PBackSurface->Lock(NULL, &desc, 0x820, NULL);
	if (hr)
		return (hr != 0x8876021C) + 2; // soft (2) unless surface lost -> hard (3)

	uint32_t newBackAddr = (uint32_t)desc.lpSurface;
	bool     same = (backAddress == newBackAddr);
	isLocked = 1;
	if (!same)
	{
		backAddress = newBackAddr;
		backPixelPitch = 8 * desc.lPitch / depth;
		sub_FC1285(newBackAddr);
	}
	uint32_t addr = backAddress;
	int      pitch = backPixelPitch;
	LHSystem::GetDraw().pixelPitch = pitch;
	LHSystem::GetDraw().drawAddress = addr;
	return 0;
}

// BW1W120 007dda90 BW1M119 0114e250 (LHCombined Release)
int LHScreen::Unlock()
{
	if (!isLocked)
	{
		static int dummy = 0;
		dummy = 0;
		return 2;
	}
	if (PBackSurface->Unlock(NULL))
		return 2;
	isLocked = 0;
	return 0;
}

// BW1W120 007ddad0 BW1M119 0114e1c0 (LHCombined Release)
int LHScreen::Close()
{
	if (opened)
	{
		if (PDirectDraw)
		{
			PDirectDraw->RestoreDisplayMode();
			LHSetCoopNormal();
		}
		DirectDrawReleaseSurface();
		opened = 0;
	}
	return 0;
}

// BW1W120 007ddb00 BW1M119 0114e170 (LHCombined Release)
// DirectDraw mode-enumeration callback; always continue (DDENUMRET_OK).
long __stdcall EnumModesCallback(DDSURFACEDESC2* desc, void* ctx)
{
	return 1;
}

// BW1W120 007ddb10 BW1M119 0114e080 (LHCombined Release)
void LHScreen::SetRGBInfo(_DDPIXELFORMAT* pixel_format)
{
	RedMask = pixel_format->dwRBitMask;
	GreenMask = pixel_format->dwGBitMask;
	BlueMask = pixel_format->dwBBitMask;
	maxRed = LHGetBits(RedMask, &redScale, &RedShift);
	MaxGreen = LHGetBits(GreenMask, &GreenScale, &GreenShift);
	MaxBlue = LHGetBits(BlueMask, &BlueScale, &BlueShift);
	// Clears the least-significant bit of each RGB channel.
	ColorLSBMask = ~((1 << GreenShift) + (1 << RedShift) + (1 << BlueShift));
}

// BW1W120 007ddba0 BW1M119 0114df70 (LHCombined Release)
// Scans the 32 bits of a channel mask: counts set bits (n), records the run-edge
// positions, then writes *scale = 8 - n, *shift = <start pos> - n, and returns
// the maximum channel value 2^n - 1.
int LHGetBits(unsigned long mask, unsigned char* scale, unsigned char* shift)
{
	unsigned short positions[10];
	int            pos = 0;
	int            idx = 0;
	int            prev = 0;
	int            n = 0;
	int            p = 0;
	unsigned short i = 0;

	do
	{
		int bit = mask & 1;
		if (bit)
			++n;
		if ((unsigned short)prev != bit)
		{
			positions[(unsigned short)idx] = (unsigned short)(bit ? pos : pos - 1);
			++idx;
			p = i;
			prev = bit;
		}
		++pos;
		++i;
		mask >>= 1;
	} while (i < 32);

	if (scale)
		*scale = 8 - n;
	if (shift)
		*shift = (unsigned char)(p - n);
	return (2 << (n - 1)) - 1;
}

// BW1W120 007ddc40 BW1M119 0114de50 (LHCombined Release)
int LHScreen::Open(uint16_t width, uint16_t height, uint8_t depth)
{
	static bool32_t firstOpen = true;
	if (firstOpen)
	{
		firstOpen = false;
		int result = DDrawInitialise();
		if (result)
			return result;
		SetMSWindowHandle((OpaqueWindowPtr*)LHMSWindowHandle);
		LHMouse::InitDirectInput();
	}
	LHIlib::LH3DRenderClose();
	int result = ChangeMode(width, height, depth);
	if (result == 3)
		return result;
	opened = 1;
	LHIlib::LH3DRenderOpen();
	return result;
}

// BW1W120 007ddcb0 BW1M119 0114d850 (LHCombined Release)
int LHScreen::ChangeMode(uint16_t width, uint16_t height, uint8_t depth)
{
	if (LH3DRender::b_open)
	{
		LH3DVRAMTex::ReleaseAll();
		LH3DRender::CloseD3D();
	}
	if (PDirectDraw)
	{
		PDirectDraw->RestoreDisplayMode();
		LHSetCoopNormal();
	}
	DirectDrawReleaseSurface();

	this->width = width;
	this->height = height;
	this->depth = depth;

	if (windowed)
	{
		LHResetMSWindow(0, 0);
	}
	else
	{
		LHSetCoopExcl();
		PDirectDraw->SetDisplayMode(width, height, depth, 0, 0);
	}

	if (!windowed)
	{
		LHSetCoopExcl();
		SetWindowLongA(LHSystem::GetScreen().MsWindowHandle, GWL_STYLE, WS_POPUP);
		int desktopHeight = GetSystemMetrics(SM_CYSCREEN);
		SetWindowPos(LHSystem::GetScreen().MsWindowHandle, HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN),
		             desktopHeight, SWP_NOACTIVATE);
		TurnOffMenu();
	}
	else
	{
		SetWindowLongA(LHSystem::GetScreen().MsWindowHandle, GWL_STYLE, WS_OVERLAPPEDWINDOW); // 0x00CF0000
		SetWindowLongA(LHSystem::GetScreen().MsWindowHandle, GWL_EXSTYLE, 0);
		LHSetCoopNormal();
		TurnOnMenu();
	}

	DDSURFACEDESC2 desc;
	if (windowed)
	{
		memset(&desc, 0, sizeof(desc));
		desc.dwSize = 124;
		desc.dwFlags = DDSD_CAPS;
		desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE; // 0x200
		PDirectDraw->CreateSurface(&desc, &PPrimarySurface, NULL);

		desc.dwHeight = height;
		desc.dwWidth = width;
		desc.dwSize = 124;
		desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;                                   // 7
		desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE | DDSCAPS_VIDEOMEMORY; // 0x6040
		if (PDirectDraw->CreateSurface(&desc, &PBackSurface, NULL))
		{
			ignore_mouse_thread = true;
			MessageBoxA(0, "In Screen Settings, please increase the number of colours to more than 256",
			            "Screen Depth Problem", MB_ICONHAND);
			return 3;
		}
		PPrimarySurface->SetClipper(PClipper);
	}
	else
	{
		LHSetCoopExcl();
		memset(&desc, 0, sizeof(desc));
		desc.dwSize = 124;
		// 0x2218: complex flip primary + 3D device.
		desc.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT; // 0x21
		desc.ddsCaps.dwCaps = DDSCAPS_COMPLEX | DDSCAPS_FLIP | DDSCAPS_PRIMARYSURFACE | DDSCAPS_3DDEVICE;
		desc.dwBackBufferCount = 1;
		PDirectDraw->CreateSurface(&desc, &PPrimarySurface, NULL);

		DDSCAPS2 caps;
		memset(&caps, 0, sizeof(caps));
		caps.dwCaps = DDSCAPS_BACKBUFFER; // 4
		PPrimarySurface->GetAttachedSurface(&caps, &PBackSurface);
	}

	// Read the primary surface pitch/depth/address.
	PPrimarySurface->Lock(NULL, &desc, DDLOCK_WAIT, NULL);
	frontPitchBytes = desc.lPitch;
	this->depth = (uint8_t)desc.ddpfPixelFormat.dwRGBBitCount;
	FrontPixelPitch = 8 * frontPitchBytes / (unsigned int)this->depth;
	FrontAddress = (uint32_t)desc.lpSurface;
	PPrimarySurface->Unlock(NULL);

	if (windowed)
	{
		LHResetMSWindow(0, 0);
		if (windowed)
		{
			RECT dst;
			dst.left = MsClientOffset.x;
			int v20 = MsClientOffset.y + this->height;
			dst.top = MsClientOffset.y;
			dst.bottom = v20;
			dst.right = dst.left + this->width;
			PPrimarySurface->Blt(&dst, PBackSurface, NULL, DDBLT_WAIT, NULL);
		}
	}

	if (LH3DRender::b_open)
	{
		LH3DRender::OpenD3D();
		LH3DVRAMTex::AllocAllVRAM();
	}

	LHFlip(true);
	LHFlip(true);

	// Read the back surface pitch/address + pixel format.
	PBackSurface->Lock(NULL, &desc, DDLOCK_WAIT, NULL);
	backPitchBytes = desc.lPitch;
	backAddress = (uint32_t)desc.lpSurface;
	backPixelPitch = 8 * backPitchBytes / this->depth;
	PBackSurface->Unlock(NULL);
	SetRGBInfo(&desc.ddpfPixelFormat);

	int right = this->width - 1;
	LH_FULL_SCREEN.end.y = this->height - 1;
	LH_FULL_SCREEN.end.x = right;
	LH_FULL_SCREEN.start.x = 0;
	LH_FULL_SCREEN.start.y = 0;

	TextWindow.start.x = 0;
	TextWindow.start.y = 0;
	TextWindow.end.y = this->height - 2; // bottom before right
	TextWindow.end.x = this->width - 2;

	GraphicsWindow.start.x = 0;
	GraphicsWindow.start.y = 0;
	GraphicsWindow.end.x = this->width - 2;
	GraphicsWindow.end.y = this->height - 2;
	return 0;
}

// BW1W120 007de090 BW1M119 0114d6c0 (LHCombined Release)
int LHScreen::Flip(bool32_t clear)
{
	++flipCount;
	if (ShowTimingStats)
	{
		static LHSPrintf fps;
		if (SetTimingStats())
		{
			if (TargetPercent != 0.0f)
				fps.SetString("%5.1f<%d%%> fps", MeasuredFPS, (int)TargetPercent);
			else
				fps.SetString("%5.1f fps", MeasuredFPS);
		}
		LHColor white(0xff, 0xff, 0xff);
		LHSys.text.DrawSimple(width - 7 * strlen(fps.Text), 0, fps.Text, &white, 0);
	}

	EnterCriticalSection(&MouseControl);
	EnterCriticalSection(&MouseControl);
	LHSystem::GetMouse().Locked = true;
	LeaveCriticalSection(&MouseControl);
	LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x0, LH_MOUSE_EVENT_TYPE_0x1);
	int flipResult = LHFlip(clear);
	LeaveCriticalSection(&MouseControl);

	if (AreMessagesWaitingForOurWindow())
		ProcessWindowMessages();
	return flipResult;
}

// BW1W120 007de200 BW1M119 0114d500 (LHCombined Release)
int LHScreen::Clear(LHColor* colour, LHRegion* region)
{
	if (LHIlib::LH3DRenderIsInit())
	{
		LHIlib::LH3DRenderCleanScreen();
		return 0;
	}

	static LHColor default_colour;
	static RECT    clear_rect;
	static DDBLTFX blt_fx;
	RECT*          rect = region ? &clear_rect : NULL;
	if (!colour)
		colour = &default_colour;
	blt_fx.dwSize = sizeof(blt_fx);
	if (region)
		region->GetRect(&clear_rect);

	if (depth == LH_SCREEN_DEPTH_16)
	{
		blt_fx.dwFillColor = LHPixel16(*colour).value;
	}
	else
	{
		blt_fx.dwFillColor = RGB(colour->GetB(), colour->GetG(), colour->GetR());
	}

	PBackSurface->Blt(rect, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &blt_fx);
	return 0;
}

// BW1W120 007de2f0 BW1M119 0114d470 (LHCombined Release)
void LHScreen::SetMSWindowHandle(OpaqueWindowPtr* window)
{
	IDirectDrawClipper* clipper = PClipper;
	MsWindowHandle = (HWND)window;
	clipper->SetHWnd(0, (HWND)window);
	SetMSOffset();
}

// BW1W120 007de320 BW1M119 01009bf0 (LHCombined Release)
uint16_t LHScreen::SetTimingStats()
{
	if (frameTimerSpeed == 0.0f)
	{
		LHTimer* t = (LHTimer*)fpsTimer;
		DWORD    tick = GetTickCount();
		float    speed = t->SpeedUpFactor;
		t->TickCount = tick;
		t->ElapsedTime = 0;
		if (speed != 0.0f)
		{
			t->SpeedUpFactor2 = t->SpeedUpFactor;
			t->SetSpeedUpFactor(0.0f);
		}
		float saved = t->SpeedUpFactor2;
		t->SpeedUpFactor = 0.0000099999997f;
		t->ElapsedTime = (int)((double)(GetTickCount() - t->TickCount) * t->SpeedUpFactor + t->ElapsedTime);
		t->TickCount = GetTickCount();
		t->SpeedUpFactor = saved;
	}

	++FrameAccum;
	if ((unsigned int)(int)((double)(GetTickCount() - frameTimerTick) * frameTimerSpeed + FrameTimerAccum) <= 0x7D0)
		return 0;

	DWORD   now = GetTickCount();
	double  v7 = (double)FrameAccum * 1000.0;
	__int64 ms = (unsigned int)(int)((double)(now - frameTimerTick) * frameTimerSpeed + FrameTimerAccum);
	FrameAccum = 0;
	MeasuredFPS = (float)(v7 / (double)ms);

	DWORD tick = GetTickCount();
	float speed = frameTimerSpeed;
	frameTimerTick = tick;
	FrameTimerAccum = 0;
	if (speed != 0.0f)
	{
		FrameTimerSavedSpeed = frameTimerSpeed;
		FrameTimerAccum = (int)((double)(GetTickCount() - frameTimerTick) * frameTimerSpeed + FrameTimerAccum);
		frameTimerTick = GetTickCount();
		frameTimerSpeed = 0.0f;
	}
	float saved = FrameTimerSavedSpeed;
	frameTimerSpeed = 0.0000099999997f;
	FrameTimerAccum = (int)((double)(GetTickCount() - frameTimerTick) * frameTimerSpeed + FrameTimerAccum);
	frameTimerTick = GetTickCount();
	frameTimerSpeed = saved;
	return 1;
}

// BW1W120 007de580 BW1M119 0114d2f0 (LHCombined Release)
int LHScreen::LHFlip(bool32_t clear)
{
	if (windowed)
	{
		RECT dst;
		dst.left = MsClientOffset.x;
		dst.right = MsClientOffset.x + width;
		dst.top = MsClientOffset.y;
		dst.bottom = MsClientOffset.y + height;
		PPrimarySurface->Blt(&dst, PBackSurface, NULL, DDBLT_WAIT, NULL);
	}
	else
	{
		PPrimarySurface->Flip(NULL, flipFlags);
	}

	if (clear)
	{
		if (!windowed)
		{
			uint32_t oldFront = FrontAddress;
			int      oldBackPixelPitch = backPixelPitch;
			FrontAddress = backAddress;
			int oldFrontPixelPitch = FrontPixelPitch;
			backAddress = oldFront;
			FrontPixelPitch = oldBackPixelPitch;
			backPixelPitch = oldFrontPixelPitch;
			sub_FC1285(oldFront);
		}
		Clear(NULL, NULL);
	}
	return 0;
}

// BW1W120 007de630 BW1M119 0114d1d0 (LHCombined Release)
int LHScreen::BlitToMSWindow(LHRegion* region, LHCoord* coord, int param_3)
{
	RECT src;
	region->GetRect(&src);
	RECT dst;
	dst.left = MsClientOffset.x + coord->x;
	dst.top = MsClientOffset.y + coord->y;
	dst.right = dst.left - src.left + src.right;
	dst.bottom = dst.top - src.top + src.bottom;
	PPrimarySurface->Blt(&dst, PBackSurface, &src, DDBLT_WAIT, NULL);
	if (param_3)
		Clear(NULL, region);
	return 0;
}

// BW1W120 007de6c0 BW1M119 0114d180 (LHCombined Release)
int LHScreen::GetMSDesktopParams(uint16_t* width, uint16_t* height, uint8_t* depth)
{
	return 0;
}

int g_b_inside_tab = false;

// BW1W120 007de6d0 BW1M119 0114d100 (LHCombined Release)
void LHScreen::AltTabDeactivate()
{
	if (WindowedNotifyAltTabCallbackFunction)
		WindowedNotifyAltTabCallbackFunction(0);
	LH3DVRAMTex::ReleaseAll();
	g_b_inside_tab = true;
}

// BW1W120 007de6f0 BW1M119 0114d050 (LHCombined Release)
void LHScreen::AltTabReactivate()
{
	PPrimarySurface->Restore();
	PBackSurface->Restore();
	LH3DRender::ZBufferSurface->Restore();
	LH3DVRAMTex::AllocAllVRAM();
	if (WindowedNotifyAltTabCallbackFunction)
		WindowedNotifyAltTabCallbackFunction(1);
	g_b_inside_tab = false;
}

// BW1W120 007de730 BW1M119 0114cef0 (LHCombined Release)
int LHScreen::RunInMSWindow(int in_window)
{
	if (g_b_voodoo2)
		return 0;

	int         result = 0;
	static bool switching = false;
	if (!switching)
	{
		switching = true;
		EnterCriticalSection(&MouseControl);
		LeaveCriticalSection(&MouseControl);
		int wasOpened = opened;
		if (in_window == windowed)
			return 0;
		LHSurface::InvalidateAll();
		windowed = (windowed == 0);
		if (wasOpened == 1)
			result = ChangeMode(width, height, depth);
		EnterCriticalSection(&MouseControl);
		LHSurface::RestoreAll(1);
		LeaveCriticalSection(&MouseControl);
		SetMSOffset();
		if (WindowedNotifyCallBackFunction)
			WindowedNotifyCallBackFunction(in_window);
		switching = false;
	}
	return result;
}

// BW1W120 007de820 BW1M119 0114ce00 (LHCombined Release)
int LHScreen::SetMSOffset()
{
	POINT point;
	point.y = 0;
	point.x = 0;
	if (windowed)
	{
		if (ClientToScreen(MsWindowHandle, &point))
		{
			MsClientOffset.x = (int16_t)point.x;
			MsClientOffset.y = (int16_t)point.y;
			// Byte address of the window client origin within the primary surface.
			DrawAddress = FrontAddress + (((unsigned int)depth * (point.x + point.y * FrontPixelPitch)) >> 3);
			return 0;
		}
		return 2;
	}
	MsClientOffset.x = 0;
	MsClientOffset.y = 0;
	return 0;
}

void LHDoMSWindowsProcessing()
{
	unsigned int command;
	if (LHSys.LastCommand)
	{
		command = LHSys.LastCommand;
		if (command == LH_COMMAND_MINIMISED)
			LHSystem::GetScreen().AltTabDeactivate();
	}
	LHSys.LastCommand = command;
	if (LHSys.CommandCallback && command)
		LHSys.CommandCallback(LHSys.CommandCallbackContext, command);
	LHSys.LastCommand = 0;
}

int LHScreen::SaveBitmap()
{
	BitmapInfo bitmap;
	int        count = 1;
	CreateDirectoryA("Screen Shots", NULL);
	WIN32_FIND_DATAA findData;
	HANDLE           find = FindFirstFileA(".\\Screen Shots\\*.bmp", &findData);
	if (find != INVALID_HANDLE_VALUE)
	{
		count = 2;
		while (FindNextFileA(find, &findData))
			++count;
	}
	sprintf(bitmap.FileName, ".\\Screen Shots\\B&W Screen %i.bmp", count);
	bitmap.Width = width;
	bitmap.Height = height;
	bitmap.RedMask = RedMask;
	bitmap.GreenMask = GreenMask;
	bitmap.BlueMask = BlueMask;
	bitmap.field_0x11a = 0;
	bitmap.BitCount = 24;
	bitmap.Pitch = backPixelPitch;
	EnterCriticalSection(&MouseControl);
	LHSystem::GetMouse().Lock();
	LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x0, LH_MOUSE_EVENT_TYPE_0x1);
	LeaveCriticalSection(&MouseControl);
	return bitmap.WriteBitmap((void*)backAddress);
}

int LHRegion::CoordInRegion(const LHCoord& coord) const
{
	return coord.x >= start.x && coord.x <= end.x && coord.y >= start.y && coord.y <= end.y;
}

void LHRegion::CentreCoord(LHCoord* out) const
{
	out->Set(start.x + (end.X() - start.X() + 1) / 2, start.y + (end.Y() - start.Y() + 1) / 2);
}

void LHRegion::BoundWithRegion(LHRegion* other)
{
	long left = min(start.x, other->start.x);
	long right = max(end.x, other->end.x);
	long top = min(start.y, other->start.y);
	long bottom = max(end.y, other->end.y);
	start.Set(left, top);
	end.Set(right, bottom);
}

int LHRegionF::CoordInRegion(const LHCoordF& coord) const
{
	return coord.X() >= start.X() && coord.X() <= end.X() && coord.Y() >= start.Y() && coord.Y() <= end.Y();
}

void LHRegionF::CentreCoord(LHCoordF* out) const
{
	out->Set(start.x + (end.X() - start.X() + 1.0f) * 0.5f, start.y + (end.Y() - start.Y() + 1.0f) * 0.5f);
}

void LHRegionF::BoundWithRegion(LHRegionF* other)
{
	float left = min(start.x, other->start.x);
	float right = max(end.x, other->end.x);
	float top = min(start.y, other->start.y);
	float bottom = max(end.y, other->end.y);
	start.Set(left, top);
	end.Set(right, bottom);
}

// BW1W120 007dec80 BW1M119 0114c650 (LHCombined Release)
int LHScreen::GetAvailableVidMem()
{
	IDirectDraw2* dd2;
	LHSystem::GetScreen().PDirectDraw->QueryInterface(IID_IDirectDraw2, (void**)&dd2);
	DDSCAPS caps;
	caps.dwCaps = DDSCAPS_VIDEOMEMORY; // 0x4000
	DWORD total;
	DWORD freeMem;
	dd2->GetAvailableVidMem(&caps, &total, &freeMem);
	return freeMem;
}

// BW1W120 007decc0 BW1M119 0114c5d0 (LHCombined Release)
int LHScreen::WaitForVerticalBlank()
{
	return PDirectDraw->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, 0) != 0 ? 2 : 0;
}

void LHSetCoopNormal()
{
	if (IsWindow(LHSystem::GetScreen().GetMSWindowHandle()))
		SendMessageA(LHSystem::GetScreen().GetMSWindowHandle(), LH_WM_SET_COOPERATIVE_LEVEL,
		             (WPARAM)LHSystem::GetScreen().PDirectDraw, DDSCL_NORMAL);
}

void LHSetCoopExcl()
{
	if (IsWindow(LHSystem::GetScreen().GetMSWindowHandle()))
		SendMessageA(LHSystem::GetScreen().GetMSWindowHandle(), LH_WM_SET_COOPERATIVE_LEVEL,
		             (WPARAM)LHSystem::GetScreen().PDirectDraw, DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT | DDSCL_EXCLUSIVE);
}

void LHScreen::SetDriver(unsigned long driver) {}

// BW1W120 007ded50 BW1M119 0103d180 (LHCombined Release)
int LHScreen::IsAppMinimized()
{
	return bAppMinimized;
}

LHCoord::LHCoord(tagPOINT* point)
{
	x = point->x;
	y = point->y;
}

void LHRegion::GetRect(tagRECT* out)
{
	out->top = start.y;
	out->bottom = end.y + 1;
	out->left = start.x;
	out->right = end.x + 1;
}

void LHRegion::Set(tagRECT* rect)
{
	start.Set(rect->left, rect->top);
	end.Set(rect->right - 1, rect->bottom - 1);
}
