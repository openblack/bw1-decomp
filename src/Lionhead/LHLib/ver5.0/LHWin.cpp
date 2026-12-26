#include <windows.h>
#include <commctrl.h> /* For _TrackMouseEvent */
#include <ddraw.h>    /* For struct IDirectDraw7 */
#include <zmouse.h>   /* For WM_MOUSEWHEEL */
#ifdef VERSION_BW1W130
#include <P5/P5dll.h>    /* For CP5DLL */
#include <P5/P5Motion.h> /* For nXPos, nYPos */
#endif

#include <Lionhead/LH3DLib/development/LHCoord.h>  /* For struct LHCoord */
#include <Lionhead/LH3DLib/development/LHRegion.h> /* For struct LHRegion */
#include <Lionhead/LHLib/ver5.0/LHMouse.h>         /* For struct LHMouse */
#include <Lionhead/LHLib/ver5.0/LHReturn.h>        /* For enum LH_RETURN */
#include <Lionhead/LHLib/ver5.0/LHScreen.h>        /* For struct LHScreen */
#include <Lionhead/LHLib/ver5.0/LHSurface.h>       /* For struct LHSurface */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>        /* For struct LHSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */
#include <Lionhead/LHLib/ver5.0/TbIME.h>           /* For TB_IME_WM_CHAR */
#include <Lionhead/LHLog/ver4.0/LHAssert.h>        /* For InAssertDialog, LHAssertBeforeForceCallback */
#include <Lionhead/LHLog/ver4.0/LHLogger.h>        /* For _lhbeginthread */

#ifdef VERSION_BW1W130
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 4)
#endif

#ifdef VERSION_BW1W130
// BW1W120 null BW1M119 null
static int UnusedStatic = 0;
#endif
// BW1W120 00e8c0cc BW1M119 null
static HANDLE AppEvent = NULL;
// BW1W120 00e8c0d0 BW1M119 011c2a5c (LHCombined Release)
static HCURSOR ArrowCursor = NULL;
// BW1W120 00e8c0d4 BW1M119 null
static HCURSOR AppCursor = NULL;
// BW1W120 00e8c0d8 BW1M119 null
static TRACKMOUSEEVENT TrackMouseEventInfo = {0};
// BW1W120 00e8c0e8 BW1M119 null
static HACCEL Accel = NULL;
// BW1W120 00e8c0ec BW1M119 01388044 (LHCombined Release)
HANDLE AltTabObject = NULL;
// BW1W120 00e8c0f0 BW1M119 01388048 (LHCombined Release)
HMENU LHMSWindowMenuHandle = NULL;
HWND  LHMSWindowHandle = NULL;
bool  ignore_mouse_thread = false;
bool  ignore_special_mouse_moves = false;
bool  turn_off_mouse_move_flag = false;
// BW1W120 00e8c0fb BW1M119 011c2a60 (LHCombined Release)
static bool  AltTabPending = false;
int          bAppMinimized = false;
int          bAppResizing = false;
slim::TbIME* slim::TbIME::Instance = NULL;
// BW1W120 00e8c108 BW1M119 01388040 (LHCombined Release)
bool QuitMousePoll = false;
// BW1W120 00e8c109 BW1M119 null
static bool TerminateRequested = false;
void(__stdcall* UserMessageCallback)(unsigned long, unsigned long, unsigned long) = NULL;

// BW1W120 00c311a4 BW1M119 011de844 (LHCombined Release)
bool special_wheel_flag = true;
// BW1W120 00c311a8 BW1M119 011de848 (LHCombined Release)
int bAppActivated = true;
// BW1W120 00c311ac BW1M119 null
static int gTrackingMouse = true;
#ifdef VERSION_BW1W130
// BW1W120 null BW1M119 null
static int UnusedStatic2 = 1;
#endif

// BW1W120 007dba00 BW1M119 null
int RegisterGameWindowClass(HINSTANCE inst, WNDPROC proc);
// BW1W120 007dba90 BW1M119 null
int CreateGameWindow(HINSTANCE inst, int cmd_show, int windowed);
// BW1W120 007dbc30 BW1M119 null
int __stdcall LHInitialise(HINSTANCE instance, HINSTANCE prev_instance, char* cmd_line, int cmd_show);
// BW1W120 007dbcf0 BW1M119 null
void LHAssertBeforeForce();
// BW1W120 007dbd00 BW1M119 null
void LHAssertAfterForce();
// BW1W120 007dbd10 BW1M119 null
void MouseInputThreadProc(void* arg);
// BW1W120 007dbeb0 BW1M119 null
int GetCursorPosClient(HWND wnd, POINT* point);
#ifndef VERSION_BW1W100
// BW1W120 007dbf20 BW1M119 null
void fn_007DBF20();
#endif
// BW1W120 007dbf30 BW1M119 0115f540 (LHCombined Release)
LRESULT CALLBACK LHMSWindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
// BW1W120 007dc920 BW1M119 0115f410 (LHCombined Release)
void LHProcessMouseMove(HWND wnd, long position, unsigned long time);

// BW1W120 inlined BW1M119 null
inline LHSurface* GetMouseSurface()
{
	return LHSystem::GetMouse().SaveSurface[LHSystem::GetMouse().BufferToggle];
}

int TurnOffMenu()
{
	return SetMenu(LHMSWindowHandle, NULL);
}

int TurnOnMenu()
{
	return SetMenu(LHMSWindowHandle, LHMSWindowMenuHandle);
}

bool AreMessagesWaitingForOurWindow()
{
	MSG msg;
#ifdef VERSION_BW1W100
	return PeekMessageA(&msg, LHMSWindowHandle, 0, 0, 0) != false;
#else
	return PeekMessageA(&msg, LHMSWindowHandle, 0, 0, 0) == true;
#endif
}

void ProcessWindowMessages()
{
	MSG msg;
	do
	{
		while (PeekMessageA(&msg, LHMSWindowHandle, 0, 0, 0))
		{
			GetMessageA(&msg, LHMSWindowHandle, 0, 0);
			if (!TranslateAcceleratorA(LHMSWindowHandle, Accel, &msg))
			{
				TranslateMessage(&msg);
				DispatchMessageA(&msg);
			}
		}
		if (AltTabPending)
		{
			AltTabPending = false;
			LHSystem::GetScreen().AltTabReactivate();
		}
	} while (g_b_inside_tab);
}

int RegisterGameWindowClass(HINSTANCE inst, WNDPROC proc)
{
	WNDCLASSA wc;
	wc.style = CS_VREDRAW | CS_HREDRAW | CS_DBLCLKS;
	wc.lpfnWndProc = proc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = inst;
	wc.hIcon = LoadIconA(inst, "AppIcon");
	wc.hCursor = NULL;
	wc.hbrBackground = NULL;
	wc.lpszMenuName = "AppMenu";
	wc.lpszClassName = "LIONHEAD";
	if (!RegisterClassA(&wc))
		return LH_FAIL;
	Accel = LoadAcceleratorsA(inst, "AppAccel");
	return LH_OK;
}

int CreateGameWindow(HINSTANCE inst, int cmd_show, int windowed)
{
	memset(LHSystem::GetKeyboard().KeyState, 0, sizeof(LHSystem::GetKeyboard().KeyState) - 1);
	LHSystem::GetKeyboard().ModifierFlags = 0;
	HWND window;
	if (windowed == true)
	{
		RECT rect;
		rect.left = 0;
		rect.top = 0;
		rect.bottom = GAME_WINDOW_HEIGHT;
		rect.right = GAME_WINDOW_WIDTH;
		AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, true);
		window = CreateWindowExA(0, "LIONHEAD", "LIONHEAD", WS_OVERLAPPEDWINDOW, GAME_WINDOW_X, GAME_WINDOW_Y,
		                         rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, inst, NULL);
	}
	else
	{
		window = CreateWindowExA(WS_EX_TOPMOST, "LIONHEAD", "LIONHEAD", WS_POPUP, GAME_WINDOW_X, GAME_WINDOW_Y,
		                         GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), NULL, NULL, inst, NULL);
	}
	LHMSWindowHandle = window;
	if (!window)
		return LH_FAIL;
	ShowWindow(window, SW_SHOWNORMAL);
	LHMSWindowMenuHandle = GetMenu(LHMSWindowHandle);
	TrackMouseEventInfo.cbSize = sizeof(TrackMouseEventInfo);
	TrackMouseEventInfo.dwFlags = TME_LEAVE;
	TrackMouseEventInfo.hwndTrack = LHMSWindowHandle;
	_TrackMouseEvent(&TrackMouseEventInfo);
	gTrackingMouse = true;
	if (LHSystem::GetMouse().AnimType == LH_ANIMATE_TYPE_ONCE)
		SendMessageA(LHMSWindowHandle, LH_WM_START_ANIMATION, 0, 0);
	TurnOnMenu();
	slim::TbIME::Instance = NEW(193) slim::TbIME();
	return LH_OK;
}

int __stdcall LHInitialise(HINSTANCE instance, HINSTANCE prev_instance, char* cmd_line, int cmd_show)
{
	LHAssertBeforeForceCallback = LHAssertBeforeForce;
	LHAssertAfterForceCallback = LHAssertAfterForce;
	LHSys.HInstance = instance;
	LHSys.CmdShow = cmd_show;
	LHSys.Terminate = false;
	AppCursor = LoadCursorA(instance, MAKEINTRESOURCEA(APP_CURSOR_ID));
	ArrowCursor = LoadCursorA(NULL, IDC_ARROW);
	AppEvent = CreateEventA(NULL, false, false, NULL);
	RegisterGameWindowClass(instance, LHMSWindowProc);
	CreateGameWindow(instance, cmd_show, LHSystem::GetScreen().windowed);
	while (!AreMessagesWaitingForOurWindow())
		;
	ProcessWindowMessages();
	_lhbeginthread("Mouse Input thread", MouseInputThreadProc, 0, NULL, MOUSE_THREAD_PRIORITY);
	return LH_OK;
}

void LHAssertBeforeForce()
{
	if (!LHSystem::GetScreen().windowed)
		LHSetCoopNormal();
}

void LHAssertAfterForce()
{
	if (!LHSystem::GetScreen().windowed)
		LHSetCoopExcl();
}

void MouseInputThreadProc(void* arg)
{
	while (!QuitMousePoll)
	{
		DWORD wait = WaitForSingleObject(AppEvent, MOUSE_THREAD_EVENT_TIMEOUT);
		if (QuitMousePoll)
			break;
		if (wait == WAIT_OBJECT_0)
			continue;
		while ((InAssertDialog || turn_off_mouse_move_flag || !bAppActivated || ignore_mouse_thread) && !QuitMousePoll)
			Sleep(MOUSE_THREAD_SLEEP_TIME);
		int left = GetAsyncKeyState(VK_LBUTTON);
		int right = GetAsyncKeyState(VK_RBUTTON);
		if (GetSystemMetrics(SM_SWAPBUTTON) == true)
		{
			int swap = left;
			left = right;
			right = swap;
		}
		int   middle = GetAsyncKeyState(VK_MBUTTON);
		int   shift = GetAsyncKeyState(VK_RSHIFT) || GetAsyncKeyState(VK_LSHIFT);
		int   ctrl = GetAsyncKeyState(VK_RCONTROL) || GetAsyncKeyState(VK_LCONTROL);
		POINT point;
		GetCursorPos(&point);
		uint16_t buttons = 0;
		if (left)
			buttons |= MK_LBUTTON;
		if (right)
			buttons |= MK_RBUTTON;
		if (middle)
			buttons |= MK_MBUTTON;
		if (shift)
			buttons |= MK_SHIFT;
		if (ctrl)
			buttons |= MK_CONTROL;
		RECT rect;
		GetWindowRect(LHMSWindowHandle, &rect);
		if (LHSystem::GetScreen().windowed)
			GetCursorPosClient(LHMSWindowHandle, &point);
		PostMessageA(LHMSWindowHandle, LH_WM_MOUSE_THREAD_MOVE, buttons, MAKELONG(point.x, point.y));
	}
	QuitMousePoll = false;
}

int GetCursorPosClient(HWND wnd, POINT* point)
{
	GetCursorPos(point);
	return ScreenToClient(LHMSWindowHandle, point);
}

void LHTerminate()
{
	if (!TerminateRequested)
	{
		TerminateRequested = true;
		while (QuitMousePoll)
			Sleep(MOUSE_THREAD_SLEEP_TIME);
	}
	EnterCriticalSection(&MouseControl);
	LHSys.SetTerminate();
}

#ifndef VERSION_BW1W100
void fn_007DBF20() {}
#endif

LRESULT CALLBACK LHMSWindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	LRESULT result;
	// BW1W120 00e8c0c4 BW1M119 null
	static UINT queryCancelAutoPlay = RegisterWindowMessageA("QueryCancelAutoPlay");

	if (slim::TbIME::Instance && !slim::TbIME::Instance->ProcessMessage(hWnd, msg, wParam, lParam, result))
		return result;

	if (msg >= LH_WM_USER_FIRST && msg < LH_WM_USER_END && UserMessageCallback)
		UserMessageCallback(msg - LH_WM_USER_FIRST, wParam, lParam);

	switch (msg)
	{
	case WM_MOVE:
		LHSystem::GetScreen().SetMSOffset();
		break;
	case WM_SIZE:
		if (wParam == SIZE_MINIMIZED)
		{
			bAppMinimized = true;
			LHSys.LastCommand = LH_COMMAND_MINIMISED;
		}
		else
		{
			if (wParam == SIZE_MAXIMIZED || wParam == SIZE_RESTORED)
			{
				bAppMinimized = false;
				bAppResizing = false;
			}
			else
			{
				bAppResizing = true;
			}
			LHSys.LastCommand = LH_COMMAND_RESIZED;
			LHSys.LastCommandParam = lParam;
		}
		break;
	case WM_CREATE:
		LHSys.LastCommand = LH_COMMAND_CREATED;
		break;
	case WM_DESTROY:
		EnterCriticalSection(&MouseControl);
		PostQuitMessage(0);
		break;
	case WM_ACTIVATEAPP:
		special_wheel_flag = true;
		if (bAppActivated == (int)wParam)
			break;
		bAppActivated = wParam;
		LHSys.LastCommand = LH_COMMAND_ACTIVATED;
	case WM_KILLFOCUS:
		memset(LHSystem::GetKeyboard().KeyState, 0, sizeof(LHSystem::GetKeyboard().KeyState) - 1);
		LHSystem::GetKeyboard().ModifierFlags = 0;
		LHSystem::GetMouse().SetButtons(LH_MOUSE_BUTTON_LEFT_UP);
		LHSystem::GetMouse().SetButtons(LH_MOUSE_BUTTON_RIGHT_UP);
		LHSystem::GetMouse().SetButtons(LH_MOUSE_BUTTON_MIDDLE_UP);
		LHSystem::GetMouse().AccumDelta.x = 0;
		LHSystem::GetMouse().AccumDelta.y = 0;
		LHSystem::GetMouse().MouseWheelAccum = 0;
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case LH_COMMAND_MOVED:
			LHSystem::GetScreen().SetMSOffset();
			break;
		default:
			LHSys.LastCommand = LOWORD(wParam);
			LHSys.LastCommandParam = wParam;
			break;
		}
		break;
	case WM_NCMOUSEMOVE:
		if (!gTrackingMouse)
		{
			_TrackMouseEvent(&TrackMouseEventInfo);
			gTrackingMouse = true;
		}
		if (!LHSystem::GetScreen().windowed)
			LHProcessMouseMove(hWnd, lParam, GetMessageTime());
		break;
	case WM_CHAR: {
		int c = slim::TbIME::ConvertCHAR8toCHAR16((char)wParam);
		if (c)
		{
			if (LHSystem::GetKeyboard().GetNumCharsInBuf() < LH_KEYBOARD_CHAR_BUFFER_SIZE - 1)
			{
				LHSystem::GetKeyboard().CharBuffer[LHSystem::GetKeyboard().CharBufferHead] = c;
				LHSystem::GetKeyboard().CharBufferHead =
					(LHSystem::GetKeyboard().CharBufferHead + 1) & (LH_KEYBOARD_CHAR_BUFFER_SIZE - 1);
			}
		}
		break;
	}
	case WM_KEYDOWN:
	case WM_KEYUP:
	case WM_SYSKEYDOWN:
	case WM_SYSKEYUP:
		LHSystem::GetKeyboard().ProcessKeyboard((unsigned short)msg, lParam);
		break;
	case WM_SETCURSOR:
		break;
	case WM_SYSCOMMAND:
		if (wParam == SC_CLOSE)
		{
			LHSys.SetTerminate();
			return 0;
		}
		if (wParam == SC_MAXIMIZE)
		{
			LHSys.LastCommand = APP_MENU_FULLSCREEN_ID;
			LHSys.LastCommandParam = SC_MAXIMIZE;
		}
		else if (wParam == SC_RESTORE)
		{
			AltTabPending = true;
		}
		break;
	case WM_RBUTTONDOWN:
		SetCapture(hWnd);
		LHSystem::GetMouse().SetButtons(LH_MOUSE_BUTTON_RIGHT_DOWN);
		LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_BUTTON);
		break;
	case WM_LBUTTONDBLCLK:
		LHSystem::GetMouse().SetButtons(LH_MOUSE_BUTTON_LEFT_DOUBLE_CLICK);
		break;
	case WM_LBUTTONDOWN:
		SetCapture(hWnd);
		LHSystem::GetMouse().SetButtons(LH_MOUSE_BUTTON_LEFT_DOWN);
		if (LHSystem::GetMouse().AnimType != LH_ANIMATE_TYPE_LOOP &&
		    LHSystem::GetMouse().AnimType != LH_ANIMATE_TYPE_PING_PONG)
		{
			LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_BUTTON);
			break;
		}
		KillTimer(hWnd, LH_MOUSE_TIMER_ID);
		SetTimer(hWnd, LH_MOUSE_TIMER_ID, (uint16_t)LHSystem::GetMouse().AnimParam, NULL);
		if (LHSystem::GetMouse().AnimType == LH_ANIMATE_TYPE_LOOP)
			LHSystem::GetMouse().SetCurrentCursorAnimFrame(0);
		LHSystem::GetMouse().AnimReverse = false;
	case WM_TIMER:
		LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_TIMER);
		break;
	case WM_LBUTTONUP:
		LHSystem::GetMouse().SetButtons(LH_MOUSE_BUTTON_LEFT_UP);
		LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_BUTTON);
		if (!(LHSystem::GetMouse().Buttons & (LH_MOUSE_BUTTON_RIGHT_DOWN | LH_MOUSE_BUTTON_MIDDLE_DOWN)))
			ReleaseCapture();
		break;
	case WM_RBUTTONUP:
		LHSystem::GetMouse().SetButtons(LH_MOUSE_BUTTON_RIGHT_UP);
		LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_BUTTON);
		if (!(LHSystem::GetMouse().Buttons & (LH_MOUSE_BUTTON_LEFT_DOWN | LH_MOUSE_BUTTON_MIDDLE_DOWN)))
			ReleaseCapture();
		break;
	case WM_MBUTTONDOWN:
		SetCapture(hWnd);
		LHSystem::GetMouse().SetButtons(LH_MOUSE_BUTTON_MIDDLE_DOWN);
		LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_BUTTON);
		break;
	case WM_MBUTTONDBLCLK:
		LHSystem::GetMouse().SetButtons(0);
		break;
	case WM_RBUTTONDBLCLK:
		LHSystem::GetMouse().SetButtons(LH_MOUSE_BUTTON_RIGHT_DOUBLE_CLICK);
		break;
	case WM_MBUTTONUP:
		LHSystem::GetMouse().SetButtons(LH_MOUSE_BUTTON_MIDDLE_UP);
		LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_BUTTON);
		if (!(LHSystem::GetMouse().Buttons & (LH_MOUSE_BUTTON_LEFT_DOWN | LH_MOUSE_BUTTON_RIGHT_DOWN)))
			ReleaseCapture();
		break;
	case WM_MOUSEWHEEL:
		break;
	case WM_MOUSELEAVE:
		if (!(LHSystem::GetMouse().Buttons &
		      (LH_MOUSE_BUTTON_LEFT_DOWN | LH_MOUSE_BUTTON_RIGHT_DOWN | LH_MOUSE_BUTTON_MIDDLE_DOWN)))
			ReleaseCapture();
		gTrackingMouse = false;
		if (LHSystem::GetScreen().windowed)
		{
			EnterCriticalSection(&MouseControl);
			if (LHSystem::GetMouse().DoubleBuffered)
			{
				EnterCriticalSection(&MouseControl);
				if (!LHSystem::GetMouse().Locked)
				{
					GetMouseSurface()->Blit(&LHSystem::GetMouse().PrevSavedRegion, &LHSystem::GetMouse().PrevDrawRegion,
					                        LH_SCREEN_BUFFER_0x1);
					LHSystem::GetMouse().Locked = true;
				}
				LeaveCriticalSection(&MouseControl);
				LHSystem::GetMouse().DoubleBuffered = false;
			}
			LeaveCriticalSection(&MouseControl);
		}
		break;
	case LH_WM_START_ANIMATION:
		KillTimer(hWnd, LH_MOUSE_TIMER_ID);
		SetTimer(hWnd, LH_MOUSE_TIMER_ID, (uint16_t)LHSystem::GetMouse().AnimParam, NULL);
		break;
	case TB_IME_WM_CHAR:
		if (wParam)
		{
			if (LHSystem::GetKeyboard().GetNumCharsInBuf() < LH_KEYBOARD_CHAR_BUFFER_SIZE - 1)
			{
				LHSystem::GetKeyboard().CharBuffer[LHSystem::GetKeyboard().CharBufferHead] = wParam;
				LHSystem::GetKeyboard().CharBufferHead =
					(LHSystem::GetKeyboard().CharBufferHead + 1) & (LH_KEYBOARD_CHAR_BUFFER_SIZE - 1);
			}
		}
		break;
	case LH_WM_SET_COOPERATIVE_LEVEL:
		((IDirectDraw7*)wParam)->SetCooperativeLevel(hWnd, lParam);
		break;
	case LH_WM_STOP_ANIMATION:
		KillTimer(hWnd, LH_MOUSE_TIMER_ID);
		break;
	case LH_WM_MOUSE_THREAD_MOVE:
		if (ignore_mouse_thread)
			break;
	case WM_MOUSEMOVE:
		if (msg == WM_MOUSEMOVE)
		{
			SetEvent(AppEvent);
#ifdef VERSION_BW1W130
			short x;
			short y;
			if (LHSystem::GloveActive)
			{
				x = nXPos;
				y = nYPos;
			}
			else
			{
				x = LOWORD(lParam);
				y = HIWORD(lParam);
			}
			lParam = MAKELONG(x, y);
#else
			lParam = MAKELONG(LOWORD(lParam), HIWORD(lParam));
#endif
		}
		if (!turn_off_mouse_move_flag)
		{
			if (!gTrackingMouse)
			{
				_TrackMouseEvent(&TrackMouseEventInfo);
				gTrackingMouse = true;
			}
			LHProcessMouseMove(hWnd, lParam, GetMessageTime());
		}
		break;
	case LH_WM_UPDATE_CURSOR:
		if (LHSystem::GetMouse().ImageMode == LH_MOUSE_IMAGE_TYPE_0x04)
			SetCursor(ArrowCursor);
		else if (LHSystem::GetMouse().ImageMode == LH_MOUSE_IMAGE_TYPE_ARROW)
			SetCursor(ArrowCursor);
		else
			SetCursor(NULL);
		break;
	default:
		if (msg && msg == queryCancelAutoPlay)
			return 1;
		break;
	}
	LHDoMSWindowsProcessing();
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

LH_RETURN LHSurface::Blit(LHRegion* region, LHRegion* position, LH_SCREEN_BUFFER buffer)
{
	LHCoord              coord = position->start;
	IDirectDrawSurface7* surface;
	if (buffer == LH_SCREEN_BUFFER_0x1)
	{
		coord.Add(LHSystem::GetScreen().GetMSWindowClientOffset().X(),
		          LHSystem::GetScreen().GetMSWindowClientOffset().Y());
		surface = LHSystem::GetScreen().PPrimarySurface;
	}
	else
	{
		surface = LHSystem::GetScreen().PBackSurface;
	}
	return CopySurface(region, &coord, surface, LH_COPY_DIRECTION_OUT, 0);
}

void LHProcessMouseMove(HWND wnd, long position, unsigned long time)
{
	// BW1W120 00e8c0c0 BW1M119 011c2a58 (LHCombined Release)
	static unsigned long lastTime;
	if (!lastTime)
		lastTime = time;
	LHSystem::GetMouse().CallbackArg2 = time - lastTime;
	lastTime = time;
#ifdef VERSION_BW1W130
	short x;
	short y;
	if (LHSystem::GloveActive)
	{
		x = nXPos;
		y = nYPos;
	}
	else
	{
		x = LOWORD(position);
		y = HIWORD(position);
	}
#else
	short x = LOWORD(position);
	short y = HIWORD(position);
#endif
	if (LHSystem::GetMouse().ImageMode == LH_MOUSE_IMAGE_TYPE_0x04)
		SetCursor(ArrowCursor);
	else if (LHSystem::GetMouse().ImageMode == LH_MOUSE_IMAGE_TYPE_ARROW)
		SetCursor(ArrowCursor);
	else
		SetCursor(NULL);
	LHSystem::GetMouse().UpdateCurrentPos(LHCoord(x, y));
	LHSystem::GetMouse().DoubleBuffered = true;
	LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_0x4);
}

int LHResetMSWindow(unsigned short width, unsigned short height)
{
	if (LHSystem::GetScreen().windowed)
	{
		ShowWindow(LHSystem::GetScreen().GetMSWindowHandle(), SW_SHOWNORMAL);
		RECT client;
		GetClientRect(LHSystem::GetScreen().GetMSWindowHandle(), &client);
		RECT rect;
		rect.left = 0;
		rect.top = 0;
		if (height && height <= LHSystem::GetScreen().height)
			rect.bottom = client.bottom - client.top;
		else
			rect.bottom = LHSystem::GetScreen().height;
		if (width && width <= LHSystem::GetScreen().width)
			rect.right = client.right - client.left;
		else
			rect.right = LHSystem::GetScreen().width;
		AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, true);
		GetWindowRect(LHSystem::GetScreen().GetMSWindowHandle(), &client);
		if (!MoveWindow(LHSystem::GetScreen().GetMSWindowHandle(), client.left, client.top, rect.right - rect.left,
		                rect.bottom - rect.top, true))
			return LH_FAIL;
	}
	return LH_OK;
}
