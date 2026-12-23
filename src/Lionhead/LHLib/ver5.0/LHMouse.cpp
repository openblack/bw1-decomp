#include <Lionhead/LHLib/ver5.0/LHMouse.h>

#include <limits.h>
#include <new>
#include <windows.h>

#define DIRECTINPUT_VERSION 0x0700
#include <dinput.h>

#ifndef SM_MOUSEWHEELPRESENT
#define SM_MOUSEWHEELPRESENT 75 /* absent from the MSVC 6.0 SDK headers */
#endif

#include <Lionhead/LH3DLib/development/LHColor.h>
#include <Lionhead/LH3DLib/development/LHCoord.h>
#include <Lionhead/LH3DLib/development/LHRegion.h>
#include <Lionhead/LHLib/ver5.0/LHDraw.h>
#include <Lionhead/LHLib/ver5.0/LHMem.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSpriteBank.h>
#include <Lionhead/LHLib/ver5.0/LHSurface.h>
#include <Lionhead/LHLib/ver5.0/LHText.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#if defined(VERSION_BW1W130)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 6)
#endif
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

CRITICAL_SECTION            LHScreen::CriticalSection;
static IDirectInputA*       gDirectInput;
static IDirectInputDeviceA* gMouseDevice;
// BW1W120 00c34188 BW1M119 null
static uint32_t UnusedStatic = 1;

static inline LH_RETURN BlitToScreen(LHSurface* source, LHRegion* region, LHRegion* position, LH_SCREEN_BUFFER buffer)
{
	LHCoord              coord = position->start;
	IDirectDrawSurface7* surface;
	if (buffer == LH_SCREEN_BUFFER_0x1)
	{
		coord.AddMSWindowOffset();
		surface = LHSys::GetScreen().PPrimarySurface;
	}
	else
	{
		surface = LHSys::GetScreen().PBackSurface;
	}
	return source->CopySurface(region, &coord, surface, LH_COPY_DIRECTION_OUT, 0);
}

static inline LH_RETURN BlitToScreen(LHSurface* source, LHRegion* region, LHCoord* position, LH_SCREEN_BUFFER buffer)
{
	LHCoord coord = *position;
	if (buffer == LH_SCREEN_BUFFER_0x1)
	{
		coord.Add(LHSys::GetScreen().GetMSWindowClientOffset().X(), LHSys::GetScreen().GetMSWindowClientOffset().Y());
	}
	IDirectDrawSurface7* surface =
		buffer == LH_SCREEN_BUFFER_0x1 ? LHSys::GetScreen().PPrimarySurface : LHSys::GetScreen().PBackSurface;
	return source->CopySurface(region, &coord, surface, LH_COPY_DIRECTION_OUT, 0);
}

inline LHCoord* LHRegion::GetStartCoord()
{
	return &start;
}

inline void LHMouse::UnDraw()
{
	if (!Locked)
	{
		LHSurface* surface = SaveSurface[BufferToggle];
		surface->Blit(&PrevSavedRegion, PrevDrawRegion.GetStartCoord(), LH_SCREEN_BUFFER_0x1);
		Locked = true;
	}
}

inline void LHMouse::Lock()
{
	EnterCriticalSection(&LHScreen::CriticalSection);
	UnDraw();
	LeaveCriticalSection(&LHScreen::CriticalSection);
}

inline void LHMouse::SetDoubleBuffered(bool32_t double_buffered)
{
	EnterCriticalSection(&LHScreen::CriticalSection);
	if (DoubleBuffered != double_buffered)
	{
		Lock();
		DoubleBuffered = double_buffered;
	}
	LeaveCriticalSection(&LHScreen::CriticalSection);
}

void LHMouse::UpdateDeltaPos()
{
	if (gMouseDevice)
	{
		DIMOUSESTATE state;
		HRESULT      result;
		do
		{
			result = gMouseDevice->GetDeviceState(sizeof(state), &state);
			if (result == DIERR_INPUTLOST || result == DIERR_NOTACQUIRED)
			{
				result = gMouseDevice->Acquire();
				if (FAILED(result))
					return;
			}
			else
				break;
		} while (result == DIERR_NOTACQUIRED);

		if (SUCCEEDED(result))
		{
			if (MouseWheelSkip)
				MouseWheelSkip = false;
			else
			{
				if ((int16_t)state.lZ < 2000)
					LHSys::GetMouse().MouseWheelAccum += (int16_t)state.lZ;
				if (state.lZ)
					IsWheelPresent = true;
			}
			AccumDelta.Add(state.lX, state.lY);
		}
	}
}

int LHMouse::InitDirectInput()
{
	if (FAILED(DirectInputCreateA(LHSys::GetInstance(), DIRECTINPUT_VERSION, &gDirectInput, NULL)))
		return LH_FAIL;
	if (FAILED(gDirectInput->CreateDevice(GUID_SysMouse, &gMouseDevice, NULL)))
		return LH_FAIL;
	if (FAILED(gMouseDevice->SetDataFormat(&c_dfDIMouse)))
		return LH_FAIL;
	HWND window = LHSys::GetScreen().MsWindowHandle;
	if (FAILED(gMouseDevice->SetCooperativeLevel(window, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND)))
		return LH_FAIL;
	return FAILED(gMouseDevice->Acquire()) ? LH_FAIL : LH_OK;
}

#if !defined(VERSION_BW1W100)
int LHMouse::ShutdownDirectInput()
{
	if (gMouseDevice)
	{
		gMouseDevice->Unacquire();
		gMouseDevice->Release();
		gMouseDevice = NULL;
	}
	if (gDirectInput)
	{
		gDirectInput->Release();
		gDirectInput = NULL;
	}
	return 0;
}
#endif

int LHMouse::UpdateCurrentPos(LHCoord coord)
{
	EffectivePos.XSet(
		(int)((float)coord.X() * LHSys::GetScreen().Width() / ((float)LHSys::GetScreen().Width() - 2 * Margin.X()) -
	          Margin.X()));
	EffectivePos.YSet(
		(int)((float)coord.Y() * LHSys::GetScreen().Height() / ((float)LHSys::GetScreen().Height() - 2 * Margin.Y()) -
	          Margin.Y()));
	if (UsePadding)
	{
		if (coord.X() < Margin.X())
			DefaultPos.XSet(0);
		else if (coord.X() > LHSys::GetScreen().Width() - Margin.X())
			DefaultPos.XSet(LHSys::GetScreen().Width());
		else
			DefaultPos.XSet((int)((float)coord.X() * LHSys::GetScreen().Width() /
			                          ((float)LHSys::GetScreen().Width() - 2 * Margin.X()) -
			                      Margin.X()));
		if (coord.Y() < Margin.Y())
			DefaultPos.YSet(0);
		else if (coord.Y() > LHSys::GetScreen().Height() - Margin.Y())
			DefaultPos.YSet(LHSys::GetScreen().Height());
		else
			DefaultPos.YSet((int)((float)coord.Y() * LHSys::GetScreen().Height() /
			                          ((float)LHSys::GetScreen().Height() - 2 * Margin.Y()) -
			                      Margin.Y()));
	}
	else
		DefaultPos = coord;
	CurrentPos = DefaultPos;
	return DefaultPos.y;
}

#if !defined(VERSION_BW1W100)
void LHMouse::SetMouseMargin(LHCoord margin)
{
	if (margin.x || margin.y)
	{
		Margin.x = margin.x;
		Margin.y = margin.y;
		UsePadding = true;
	}
	else
	{
		UsePadding = false;
	}
}
#endif

void LHMouse::SetButtons(uint8_t button)
{
	EnterCriticalSection(&LHScreen::CriticalSection);
	ButtonPressed |= button;
	Buttons |= button;
	switch (button)
	{
	case LH_MOUSE_BUTTON_RIGHT_DOWN:
		ButtonPos[1] = DefaultPos;
		ButtonPressed &= ~LH_MOUSE_BUTTON_RIGHT_UP;
		Buttons &= ~LH_MOUSE_BUTTON_RIGHT_UP;
		LeaveCriticalSection(&LHScreen::CriticalSection);
		break;
	case LH_MOUSE_BUTTON_RIGHT_UP:
		ButtonPos[4] = DefaultPos;
		Buttons &= ~LH_MOUSE_BUTTON_RIGHT_DOWN;
		LeaveCriticalSection(&LHScreen::CriticalSection);
		break;
	case LH_MOUSE_BUTTON_MIDDLE_DOWN:
		ButtonPos[2] = DefaultPos;
		ButtonPressed &= ~LH_MOUSE_BUTTON_MIDDLE_UP;
		Buttons &= ~LH_MOUSE_BUTTON_MIDDLE_UP;
		LeaveCriticalSection(&LHScreen::CriticalSection);
		break;
	case LH_MOUSE_BUTTON_MIDDLE_UP:
		ButtonPos[5] = DefaultPos;
		Buttons &= ~LH_MOUSE_BUTTON_MIDDLE_DOWN;
		LeaveCriticalSection(&LHScreen::CriticalSection);
		break;
	case LH_MOUSE_BUTTON_LEFT_DOWN:
		ButtonPos[0] = DefaultPos;
		ButtonPressed &= ~LH_MOUSE_BUTTON_LEFT_UP;
		Buttons &= ~LH_MOUSE_BUTTON_LEFT_UP;
		LeaveCriticalSection(&LHScreen::CriticalSection);
		break;
	case LH_MOUSE_BUTTON_LEFT_UP:
		ButtonPos[3] = DefaultPos;
		Buttons &= ~LH_MOUSE_BUTTON_LEFT_DOWN;
		LeaveCriticalSection(&LHScreen::CriticalSection);
		break;
	case LH_MOUSE_BUTTON_LEFT_DOUBLE_CLICK:
		ButtonPos[6] = DefaultPos;
		LeaveCriticalSection(&LHScreen::CriticalSection);
		break;
	case LH_MOUSE_BUTTON_RIGHT_DOUBLE_CLICK:
		ButtonPos[7] = DefaultPos;
		LeaveCriticalSection(&LHScreen::CriticalSection);
		break;
	case 0:
		ButtonPos[8] = DefaultPos;
		// fallthrough to the shared unlock
	default:
		LeaveCriticalSection(&LHScreen::CriticalSection);
		break;
	}
}

int LHMouse::SetPosition(LHCoord* position)
{
	if (LHSys::TheSystem.TurnOffMouseMove)
	{
		ImageMode = LH_MOUSE_IMAGE_TYPE_HIDDEN;
		PostMessageA(LHSys::GetScreen().MsWindowHandle, WM_APP + 7, 0, 0);
		LHSys::GetMouse().UpdateCurrentPos(*position);
		LHSys::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_0x4);
	}
	else
	{
		POINT point;
		point.x = position->x;
		point.y = position->y;
		ClientToScreen(LHSys::GetScreen().MsWindowHandle, &point);
		SetCursorPos(point.x, point.y);
	}
	return 0;
}

#if !defined(VERSION_BW1W100)
int LHMouse::SetPositionRel(LHCoord* delta)
{
	POINT point;
	point.x = delta->x + DefaultPos.x;
	point.y = delta->y + DefaultPos.y;
	ClientToScreen(LHSys::GetScreen().MsWindowHandle, &point);
	SetCursorPos(point.x, point.y);
	return 0;
}
#endif

LHMouse::LHMouse()
{
	InitializeCriticalSection(&LHScreen::CriticalSection);
	DefaultImageMode = LH_MOUSE_IMAGE_TYPE_ARROW;
	ImageMode = LH_MOUSE_IMAGE_TYPE_ARROW;
	DoubleBuffered = true;
	Pinned = false;
	Locked = true;
	AnimType = LH_ANIMATE_TYPE_STOP;
	FixedWorkingArea = false;
	EventMask = LH_MOUSE_EVENT_TYPE_DEFAULT_MASK;
	BufferToggle = 0;
	UsePadding = false;
	MouseWheelAccum = 0;
	NumButtons = GetSystemMetrics(SM_CMOUSEBUTTONS);
	IsWheelPresent = GetSystemMetrics(SM_MOUSEWHEELPRESENT);
	AccumDelta.x = 0;
	AccumDelta.y = 0;
}

int LHMouse::SetWorkingArea(uint16_t width, uint16_t height)
{
	EnterCriticalSection(&LHScreen::CriticalSection);
	Lock();

	if (width && height)
		FixedWorkingArea = true;
	else
		FixedWorkingArea = false;
	if (SingleSurface)
	{
		delete SingleSurface;
		SingleSurface = NULL;
	}
	if (FixedWorkingArea)
	{
		SingleSurface = ::new (LHSys::TheSystem.mem.Alloc(sizeof(LHSurface))) LHSurface(width, height);
	}
	else if (ImageMode == LH_MOUSE_IMAGE_TYPE_SPRITE)
	{
		SingleSurface = NEW(330) LHSurface(SingleSprite, 0);
	}

	if (SingleSurface)
	{
		SingleSurface->Initialise();
		if (SpriteFlags)
			SingleSurface->SetSpriteFlags(SpriteFlags & (LH_SPRITE_DRAW_FLIP_X | LH_SPRITE_DRAW_FLIP_Y));
		LHColor transparent;
		transparent.b = 0;
		transparent.g = 0;
		transparent.r = 0;
		SingleSurface->SetTransparentColor(&transparent);
	}

	if (SaveSurface[0])
	{
		delete SaveSurface[0];
		SaveSurface[0] = NULL;
		if (SaveSurface[1])
		{
			delete SaveSurface[1];
		}
		SaveSurface[1] = NULL;
	}
	if (ScratchSurface)
	{
		delete ScratchSurface;
		ScratchSurface = NULL;
	}

	if (!width || !height)
	{
		height = 0;
		width = 0;
		if (FrameSurfaces)
		{
			for (uint16_t i = 0; i < FrameCount16; ++i)
			{
				LHSurface* frame = FrameSurfaces[i];
				width = max(width, frame->GetWidth());
				height = max(height, frame->GetHeight());
			}
		}
		if (SingleSurface)
		{
			width = max(width, SingleSurface->GetWidth());
			height = max(height, SingleSurface->GetHeight());
		}
		if (SurfaceCursor)
		{
			width = max(width, SurfaceCursor->GetWidth());
			height = max(height, SurfaceCursor->GetHeight());
		}
	}

	if (width && height)
	{
		SaveSurface[0] = ::new (LHSys::TheSystem.mem.Alloc(sizeof(LHSurface))) LHSurface(width, height);
		SaveSurface[1] = ::new (LHSys::TheSystem.mem.Alloc(sizeof(LHSurface))) LHSurface(width, height);
		SaveSurface[0]->Initialise();
		SaveSurface[1]->Initialise();
		ScratchSurface = ::new (LHSys::TheSystem.mem.Alloc(sizeof(LHSurface))) LHSurface(width, height);
		ScratchSurface->Initialise();
	}

	BufferToggle = 0;
	LeaveCriticalSection(&LHScreen::CriticalSection);
	return 0;
}

LH_RETURN LHSurface::Blit(LHRegion* region, LHCoord* position, LH_SCREEN_BUFFER buffer)
{
	return BlitToScreen(this, region, position, buffer);
}

inline void* LHSurface::operator new(size_t size, const char* file_name, uint32_t line)
{
	return LHSys::TheSystem.mem.Alloc(size);
}

inline void LHSurface::operator delete(void* surface)
{
	LHSys::TheSystem.mem.Free(surface);
}

inline void LHSurface::operator delete(void* surface, const char* file_name, uint32_t line)
{
	LHSys::TheSystem.mem.Free(surface);
}

#if !defined(VERSION_BW1W100)
int LHMouse::SetSpriteFlags(unsigned long flags)
{
	EnterCriticalSection(&LHScreen::CriticalSection);
	SpriteFlags = flags;
	LH_RETURN result;
	if (SingleSurface)
		result = SingleSurface->SetSpriteFlags(SpriteFlags & (LH_SPRITE_DRAW_FLIP_X | LH_SPRITE_DRAW_FLIP_Y));
	if (FrameSurfaces)
	{
		for (uint16_t i = 0; i < FrameCount16; ++i)
			FrameSurfaces[i]->SetSpriteFlags(SpriteFlags & (LH_SPRITE_DRAW_FLIP_X | LH_SPRITE_DRAW_FLIP_Y));
	}
	Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_0x80);
	LeaveCriticalSection(&LHScreen::CriticalSection);
	return result;
}
#endif

int LHMouse::SetCursor(void* image, LH_MOUSE_IMAGE_TYPE image_type, bool32_t realloc_surface)
{
	EnterCriticalSection(&LHScreen::CriticalSection);
	LH_MOUSE_IMAGE_TYPE prevMode = ImageMode;
	DefaultImageMode = image_type;
	if (prevMode != LH_MOUSE_IMAGE_TYPE_ANIMATED)
		ImageMode = image_type;
	SingleSprite = NULL;
	SurfaceCursor = NULL;
	if (ImageMode == LH_MOUSE_IMAGE_TYPE_SPRITE)
		SingleSprite = (LHSprite*)image;
	if (ImageMode == LH_MOUSE_IMAGE_TYPE_SURFACE)
		SurfaceCursor = (LHSurface*)image;
	if (realloc_surface)
		SetWorkingArea(0, 0);
	if (ImageMode == LH_MOUSE_IMAGE_TYPE_SPRITE)
	{
		LHSurface* surface = SingleSurface;
		if (surface->Image != SingleSprite || surface->ImageType != LH_SURFACE_IMAGE_TYPE_SPRITE)
			surface->SetImage(SingleSprite, LH_SURFACE_IMAGE_TYPE_SPRITE);
	}
	LH_MOUSE_IMAGE_TYPE currentMode = ImageMode;
	if (currentMode != LH_MOUSE_IMAGE_TYPE_ANIMATED)
	{
		if ((currentMode & ~LH_MOUSE_IMAGE_TYPE_SYSTEM_MASK) == 0)
		{
			EnterCriticalSection(&LHScreen::CriticalSection);
			if (DoubleBuffered)
			{
				EnterCriticalSection(&LHScreen::CriticalSection);
				if (!Locked)
				{
#if defined(VERSION_BW1W100)
					SaveSurface[BufferToggle]->Blit(&PrevSavedRegion, &PrevDrawRegion.start, LH_SCREEN_BUFFER_0x1);
#else
					SaveSurface[BufferToggle]->Blit(&PrevSavedRegion, &PrevDrawRegion, LH_SCREEN_BUFFER_0x1);
#endif
					Locked = true;
				}
				LeaveCriticalSection(&LHScreen::CriticalSection);
				DoubleBuffered = false;
			}
			LeaveCriticalSection(&LHScreen::CriticalSection);
			PostMessageA(LHSys::GetScreen().MsWindowHandle, WM_APP + 7, 0, 0);
		}
		if ((ImageMode & ~LH_MOUSE_IMAGE_TYPE_SYSTEM_MASK) != 0)
		{
			Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_0x8);
			LeaveCriticalSection(&LHScreen::CriticalSection);
			return 0;
		}
		SetDoubleBuffered(false);
		PostMessageA(LHSys::GetScreen().MsWindowHandle, WM_APP + 7, 0, 0);
	}
	LeaveCriticalSection(&LHScreen::CriticalSection);
	return 0;
}

void LHMouse::PinImage(int16_t x, int16_t y)
{
	EnterCriticalSection(&LHScreen::CriticalSection);
	Pinned = true;
	if (x == SHRT_MIN)
	{
		PinPos = DefaultPos;
	}
	else
	{
		PinPos.x = x;
		PinPos.y = y;
	}
	LeaveCriticalSection(&LHScreen::CriticalSection);
}

static inline void OffsetRegion(LHRegion& region, long x, long y)
{
	LHCoord& start = region.start;
	LHCoord& end = region.end;
	start.Set(x + start.X(), y + start.Y());
	end.Set(x + end.X(), y + end.Y());
}

static inline LH_RETURN ClipToScreen(LHRegion& region)
{
	if (region.start.X() < 0)
		region.start.XSet(0);
	else if (region.start.X() >= LHSys::GetScreen().Width())
		return LH_FAIL;
	if (region.start.Y() < 0)
		region.start.YSet(0);
	else if (region.start.Y() >= LHSys::GetScreen().Height())
		return LH_FAIL;
	if (region.end.X() < 0)
		return LH_FAIL;
	if (region.end.X() >= LHSys::GetScreen().Width())
		region.end.XSet(LHSys::GetScreen().Width() - 1);
	if (region.end.Y() < 0)
		return LH_FAIL;
	if (region.end.Y() >= LHSys::GetScreen().Height())
		region.end.YSet(LHSys::GetScreen().Height() - 1);
	return LH_OK;
}

void LHMouse::UpdateDrawRegions(LHSurface* surface)
{
	const LH_MOUSE_IMAGE_TYPE mode = ImageMode;
	if ((mode & ~LH_MOUSE_IMAGE_TYPE_SYSTEM_MASK) == 0)
		return;
	if (!Pinned)
	{
		PinPos = DefaultPos;
	}
	LHCoord position;
	if (ImageMode == LH_MOUSE_IMAGE_TYPE_ANIMATED && !UsesSpriteList)
	{
		position.Set(PinPos.X() - Hotspot.X() - FramePartOffsets[CurrentFrame].X(),
		             PinPos.Y() - Hotspot.Y() - FramePartOffsets[CurrentFrame].Y());
	}
	else
	{
		position.Set(PinPos.X() - Hotspot.X(), PinPos.Y() - Hotspot.Y());
	}

	if (!surface)
	{
		switch (mode)
		{
		case LH_MOUSE_IMAGE_TYPE_SURFACE:
			surface = SurfaceCursor;
			break;
		case LH_MOUSE_IMAGE_TYPE_SPRITE:
			surface = SingleSurface;
			break;
		case LH_MOUSE_IMAGE_TYPE_ANIMATED:
			surface = FrameSurfaces[CurrentFrame];
			break;
		}
	}
	DrawRegion.Set(position.X(), position.Y(), surface->GetWidth(), surface->GetHeight());
	if (ClipToScreen(DrawRegion) == LH_OK)
	{
		SavedRegion = DrawRegion;
		OffsetRegion(SavedRegion, -position.X(), -position.Y());
	}
	else
	{
		SetDoubleBuffered(false);
	}
}

void LHMouse::Draw(LH_SCREEN_BUFFER buffer, LH_MOUSE_EVENT_TYPE event_type)
{
	if ((ImageMode & ~LH_MOUSE_IMAGE_TYPE_SYSTEM_MASK) == 0)
	{
		if (DrawCallback)
		{
			EnterCriticalSection(&LHScreen::CriticalSection);
			DrawCallback(CallbackArg1, event_type, CurrentFrame, CallbackArg2);
			LeaveCriticalSection(&LHScreen::CriticalSection);
		}
		return;
	}
	if ((EventMask & event_type) == 0)
		return;

	EnterCriticalSection(&LHScreen::CriticalSection);
	LHSprite* sprite = NULL;
	if (event_type == LH_MOUSE_EVENT_TYPE_TIMER && !AnimType)
	{
		LeaveCriticalSection(&LHScreen::CriticalSection);
		return;
	}
	bool32_t suppress;
	ScreenBuffer = buffer;
	if (DrawCallback && (event_type & LH_MOUSE_EVENT_TYPE_CALLBACK_MASK) != 0)
		suppress = DrawCallback(CallbackArg1, event_type, CurrentFrame, CallbackArg2);
	else
		suppress = (event_type & LH_MOUSE_EVENT_TYPE_REDRAW_MASK) == 0 &&
		           ((event_type & LH_MOUSE_EVENT_TYPE_TIMER) == 0 || !AnimType);

	LHSurface* image;
	switch (ImageMode)
	{
	case LH_MOUSE_IMAGE_TYPE_SURFACE:
		image = SurfaceCursor;
		break;
	case LH_MOUSE_IMAGE_TYPE_SPRITE:
		image = SingleSurface;
		sprite = SingleSprite;
		break;
	case LH_MOUSE_IMAGE_TYPE_ANIMATED:
		image = FrameSurfaces[CurrentFrame];
		if (UsesSpriteList == true)
			sprite = &((LHSprite*)FrameBank)[CurrentFrame];
		break;
	}
	UpdateDrawRegions(image);
	if (DoubleBuffered && LHSys::GetScreen().opened)
	{
		const LH_MOUSE_IMAGE_TYPE mode = ImageMode;
		if ((mode & ~LH_MOUSE_IMAGE_TYPE_SYSTEM_MASK) != 0 && !suppress)
		{
			if ((mode == LH_MOUSE_IMAGE_TYPE_SPRITE || mode == LH_MOUSE_IMAGE_TYPE_ANIMATED) &&
			    ((SpriteFlags & (LH_DRAW_STYLE_BLEND | LH_DRAW_STYLE_ADD | LH_DRAW_STYLE_SUBTRACT)) != 0 ||
			     SpriteColor16))
			{
				GetScreenUnderCursorNoSetup(ScratchSurface, 0);
				LHSurface* scratch = ScratchSurface;
				scratch->Lock();
				scratch->Unlock();
				LHSurface*    cur = ScratchSurface;
				unsigned long pitch = cur->PixelPitch;
				void*         pixels = cur->LockedAddress;
				unsigned long flags = SpriteFlags;
				if (LHSys::GetScreen().depth == 16)
					LHSys::GetDraw().Sprite16(0, 0, sprite, flags, SpriteColor16, (LHPixel16*)pixels, pitch);
				else
					LHSys::GetDraw().Sprite24(0, 0, sprite, flags, (LHColor*)pixels, pitch);
				image = ScratchSurface;
			}
			GetScreenUnderCursorNoSetup(SaveSurface[BufferToggle == 0], image);
			EnterCriticalSection(&LHScreen::CriticalSection);
			if (!Locked)
			{
				BlitToScreen(SaveSurface[BufferToggle], &PrevSavedRegion, &PrevDrawRegion, LH_SCREEN_BUFFER_0x1);
				Locked = true;
			}
			LeaveCriticalSection(&LHScreen::CriticalSection);
			BlitToScreen(image, &SavedRegion, &DrawRegion.start, buffer);
			Locked = false;
			PrevSavedRegion = SavedRegion;
			PrevDrawRegion = DrawRegion;
			BufferToggle = BufferToggle == 0;
			if (event_type == LH_MOUSE_EVENT_TYPE_TIMER)
				SetAnimFrame();
		}
	}
	LeaveCriticalSection(&LHScreen::CriticalSection);
}

void LHCoord::AddMSWindowOffset()
{
	Add(LHSys::GetScreen().GetMSWindowClientOffset().X(), LHSys::GetScreen().GetMSWindowClientOffset().Y());
}

void LHMouse::SetCurrentCursorAnimFrame(unsigned long frame)
{
	CurrentFrame = frame;
}

void LHMouse::SetAnimFrame()
{
	switch (AnimType)
	{
	case LH_ANIMATE_TYPE_LOOP:
		if ((unsigned int)CurrentFrame < (uint16_t)(FrameCount - 1))
			++CurrentFrame;
		else
		{
			CurrentFrame = 0;
			PostMessageA(LHSys::GetScreen().MsWindowHandle, WM_APP + 6, 0, 0);
		}
		break;
	case LH_ANIMATE_TYPE_PING_PONG:
		if (!AnimReverse)
		{
			if ((unsigned int)CurrentFrame < (uint16_t)(FrameCount - 1))
				++CurrentFrame;
			else if (!(Buttons & LH_MOUSE_BUTTON_LEFT_DOWN))
			{
				if (CurrentFrame)
					--CurrentFrame;
				AnimReverse = true;
			}
		}
		else if (CurrentFrame)
			--CurrentFrame;
		else
			PostMessageA(LHSys::GetScreen().MsWindowHandle, WM_APP + 6, 0, 0);
		break;
	case LH_ANIMATE_TYPE_ONCE:
		if (FrameCount16)
			CurrentFrame = ((unsigned int)CurrentFrame + 1) % FrameCount16;
		else
			CurrentFrame = ((unsigned int)CurrentFrame + 1) % (unsigned int)FrameCount;
		break;
	}
}

#if !defined(VERSION_BW1W100)
void LHMouse::SetAnimateImages(LH_ANIMATE_IMAGE_TYPE image_type, void* images, unsigned long index)
{
	EnterCriticalSection(&LHScreen::CriticalSection);
	if (FrameSurfaces)
	{
		for (uint16_t i = 0; i < FrameCount16; ++i)
		{
			LHSurface* frame = FrameSurfaces[i];
			if (frame)
			{
				delete frame;
			}
		}
		LHSys::TheSystem.mem.Free(FrameSurfaces);
		FrameSurfaces = NULL;
		FrameCount16 = 0;
	}
	if (FramePartOffsets)
	{
		::operator delete(FramePartOffsets);
		FramePartOffsets = NULL;
	}
	FrameBank = NULL;
	if (images)
	{
		switch (image_type)
		{
		case LH_ANIMATE_IMAGE_TYPE_0x1: {
			UsesSpriteList = true;
			LHSpriteList* spriteList = (LHSpriteList*)images;
			FrameBank = spriteList->Sprites;
			FrameCount16 = spriteList->Count;
			FrameSurfaces = (LHSurface**)LHSys::TheSystem.mem.Alloc(FrameCount16 * sizeof(*FrameSurfaces));
			for (uint16_t i = 0; i < FrameCount16; ++i)
			{
				FrameSurfaces[i] = NEW(673) LHSurface(&((LHSprite*)FrameBank)[i],
				                                      SpriteFlags & (LH_SPRITE_DRAW_FLIP_X | LH_SPRITE_DRAW_FLIP_Y));
			}
			break;
		}
		case LH_ANIMATE_IMAGE_TYPE_0x0: {
			UsesSpriteList = false;
			LHSpriteFrameBank* bank = &((LHMultiSpriteBank*)images)->Banks[index];
			FrameBank = bank;
			long count = bank->NoFrames;
			FrameCount16 = count;
			FramePartOffsets = (LHCoord*)LHSys::TheSystem.mem.Alloc((uint16_t)count * sizeof(*FramePartOffsets));
			FrameSurfaces = (LHSurface**)LHSys::TheSystem.mem.Alloc(FrameCount16 * sizeof(*FrameSurfaces));
			for (uint16_t i = 0; i < FrameCount16; ++i)
			{
				FrameSurfaces[i] = NEW(685) LHSurface(&((LHSpriteFrameBank*)FrameBank)->Frames[i],
				                                      SpriteFlags & (LH_SPRITE_DRAW_FLIP_X | LH_SPRITE_DRAW_FLIP_Y));
			}
			break;
		}
		}
		for (uint16_t j = 0; j < FrameCount16; ++j)
		{
			FrameSurfaces[j]->Initialise();
			if ((SpriteFlags & (LH_DRAW_STYLE_BLEND | LH_DRAW_STYLE_ADD | LH_DRAW_STYLE_SUBTRACT)) == 0 &&
			    !SpriteColor16)
			{
				LHColor transparent;
				transparent.b = 0;
				transparent.g = 0;
				transparent.r = 0;
				FrameSurfaces[j]->SetTransparentColor(&transparent);
			}
		}
	}
	else
	{
		Animate(LH_ANIMATE_TYPE_STOP, 0, 0xFFFFFFFF);
	}
	if (FixedWorkingArea)
		SetWorkingArea(SingleSurface->Width, SingleSurface->Height);
	else
		SetWorkingArea(0, 0);
	if (!AnimType || CurrentFrame >= (unsigned int)FrameCount16)
		CurrentFrame = 0;
	LeaveCriticalSection(&LHScreen::CriticalSection);
}

void LHMouse::Animate(LH_ANIMATE_TYPE anim_type, uint16_t param, unsigned long frame_count)
{
	EnterCriticalSection(&LHScreen::CriticalSection);
	AnimParam = param;
	AnimType = anim_type;
	switch (anim_type)
	{
	case LH_ANIMATE_TYPE_STOP: {
		PostMessageA(LHSys::GetScreen().MsWindowHandle, WM_APP + 6, 0, 0);
		LH_MOUSE_IMAGE_TYPE savedMode = DefaultImageMode;
		FrameCount = 0;
		CurrentFrame = 0;
		ImageMode = savedMode;
		if ((ImageMode & ~LH_MOUSE_IMAGE_TYPE_SYSTEM_MASK) != 0)
		{
			Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_0x200);
		}
		else
		{
			SetDoubleBuffered(false);
			PostMessageA(LHSys::GetScreen().MsWindowHandle, WM_APP + 7, 0, 0);
		}
		break;
	}
	case LH_ANIMATE_TYPE_LOOP:
	case LH_ANIMATE_TYPE_PING_PONG:
		PostMessageA(LHSys::GetScreen().MsWindowHandle, WM_APP + 6, 0, 0);
		if (FrameBank)
			ImageMode = LH_MOUSE_IMAGE_TYPE_ANIMATED;
		AnimReverse = false;
		FrameCount = FrameCount16 ? FrameCount16 : frame_count;
		CurrentFrame = 0;
		Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_0x100);
		break;
	case LH_ANIMATE_TYPE_ONCE:
		if (FrameBank)
			ImageMode = LH_MOUSE_IMAGE_TYPE_ANIMATED;
		AnimReverse = false;
		CurrentFrame = 0;
		FrameCount = FrameCount16 ? FrameCount16 : frame_count;
		Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_0x100);
		PostMessageA(LHSys::GetScreen().MsWindowHandle, WM_APP + 5, 0, 0);
		break;
	default:
		break;
	}
	LeaveCriticalSection(&LHScreen::CriticalSection);
}
#endif

static inline LH_RETURN ClipRegion(LHRegion& region, const LHRegion& draw)
{
	if (region.X1() < draw.X1())
		region.start.XSet(draw.X1());
	else if (region.X1() > draw.X2())
		return LH_FAIL;
	if (region.Y1() < draw.Y1())
		region.start.YSet(draw.Y1());
	else if (region.Y1() > draw.Y2())
		return LH_FAIL;
	if (region.X2() > draw.X2())
		region.end.XSet(draw.X2());
	else if (region.X2() < draw.X1())
		return LH_FAIL;
	if (region.Y2() > draw.Y2())
		region.end.YSet(draw.Y2());
	else if (region.Y2() < draw.Y1())
		return LH_FAIL;
	return LH_OK;
}

int LHMouse::GetScreenUnderCursorNoSetup(LHSurface* surface, LHSurface* prev_surface)
{
	EnterCriticalSection(&LHScreen::CriticalSection);
	LH_SCREEN_BUFFER buffer = ScreenBuffer;
	int              result = surface->GetScreenSurface(&DrawRegion, SavedRegion.GetStartCoord(), buffer);
	LHRegion         overlap = PrevDrawRegion;
	if (result == LH_OK && ClipRegion(overlap, DrawRegion) == LH_OK)
	{
		LHRegion cursorOverlap;
		cursorOverlap.start.Set(overlap.X1(), overlap.Y1());
		cursorOverlap.end.Set(overlap.X2(), overlap.Y2());
		LHCoord position(SavedRegion.X1() + (overlap.X1() - DrawRegion.X1()),
		                 SavedRegion.Y1() + (overlap.Y1() - DrawRegion.Y1()));
		OffsetRegion(overlap, PrevSavedRegion.X1() - PrevDrawRegion.X1(), PrevSavedRegion.Y1() - PrevDrawRegion.Y1());
		if (!Locked)
		{
			LHSurface* saved = SaveSurface[BufferToggle];
			result = surface->CopySurface(&overlap, &position, saved->Surface, LH_COPY_DIRECTION_IN,
			                              saved->HasTransparentColor);
		}
		if (result == LH_OK && prev_surface)
		{
			position.Set(PrevSavedRegion.X1() + (cursorOverlap.X1() - PrevDrawRegion.X1()),
			             PrevSavedRegion.Y1() + (cursorOverlap.Y1() - PrevDrawRegion.Y1()));
			OffsetRegion(cursorOverlap, SavedRegion.X1() - DrawRegion.X1(), SavedRegion.Y1() - DrawRegion.Y1());
			LHSurface* saved = SaveSurface[BufferToggle];
			result = saved->CopySurface(&cursorOverlap, &position, prev_surface->Surface, LH_COPY_DIRECTION_IN,
			                            prev_surface->HasTransparentColor);
		}
	}

	LeaveCriticalSection(&LHScreen::CriticalSection);
	return result;
}
