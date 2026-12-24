#include <windows.h>
#include <commctrl.h>
#include <ddraw.h>

// Standard Win32 declarations are used below; import decorations are defined in symbols.txt.

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For offsetof */

#include <Lionhead/LHLib/ver5.0/LHSystem.h>       /* For struct LHSystem */
#include <Lionhead/LHLib/ver5.0/LHSystemInline.h> /* For LHKeyboard::LHKeyboard */

#include <Lionhead/LH3DLib/development/LHCoord.h>  /* For struct LHCoord */
#include <Lionhead/LH3DLib/development/LHRegion.h> /* For struct LHRegion */
#include <Lionhead/LHLib/ver5.0/LHMouse.h>         /* For struct LHMouse */
#include <Lionhead/LHLib/ver5.0/LHScreen.h>        /* For struct LHScreen */
#include <Lionhead/LHLib/ver5.0/LHSurface.h>       /* For struct LHSurface */
#include <Lionhead/LHLib/ver5.0/LHKey.h>           /* For LH_MOD_SHIFT, LH_MOD_CTRL, LH_MOD_ALT */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For operator new(size_t, const char*, uint32_t) */

#ifdef VERSION_BW1W130
#include <P5/P5dll.h>
#endif

// Imported from LHLogR (IAT 008a9338): nonzero while the assert dialog is up.
// BW1W120 10022db0
__declspec(dllimport) bool InAssertDialog;

LHSystem LHSys;

#ifdef VERSION_BW1W130
CP5DLL   LHSystem::Glove;
bool32_t LHSystem::GloveActive;
#endif

// BW1W120 00e8c0cc BW1M119 null
static HANDLE AppEvent;
// BW1W120 00e8c0d0 BW1M119 011c2a5c (LHCombined Release)
static HCURSOR ArrowCursor;
// BW1W120 00e8c0d4 BW1M119 null
static HCURSOR AppCursor;
// BW1W120 00e8c0d8 BW1M119 null
static TRACKMOUSEEVENT TrackMouseEventInfo;
// BW1W120 00e8c0e8 BW1M119 null
static HACCEL Accel;
// BW1W120 00e8c0ec BW1M119 01388044 (LHCombined Release)
HANDLE AltTabObject = NULL;
// BW1W120 00e8c0f0 BW1M119 01388048 (LHCombined Release)
HMENU LHMSWindowMenuHandle = NULL;
// BW1W120 00e8c0f4 BW1M119 0138804c (LHCombined Release)
HWND LHMSWindowHandle = NULL;
bool ignore_mouse_thread = false;
// BW1W120 00e8c0f9 BW1M119 01388059 (LHCombined Release)
bool ignore_special_mouse_moves = false;
// BW1W120 00e8c0fa BW1M119 0138805a (LHCombined Release)
bool turn_off_mouse_move_flag = false;
// BW1W120 00e8c0fb BW1M119 011c2a60 (LHCombined Release)
static bool AltTabPending = false;
// BW1W120 00e8c0fc BW1M119 01388054 (LHCombined Release)
int bAppMinimized = false;
// BW1W120 00e8c100 BW1M119 01388050 (LHCombined Release)
int          bAppResizing = false;
slim::TbIME* slim::TbIME::Instance = NULL;
// BW1W120 00e8c108 BW1M119 01388040 (LHCombined Release)
bool QuitMousePoll = false;
// BW1W120 00e8c109 BW1M119 null
static bool TerminateRequested = false;
void(__stdcall* UserMessageCallback)(unsigned long, unsigned long, unsigned long) = NULL;
// BW1W120 00e8c110 BW1M119 01369174 (LHCombined Release)
int              PublicInKey;
CRITICAL_SECTION KeyboardControl;

// BW1W120 00c311a4 BW1M119 011de844 (LHCombined Release)
bool special_wheel_flag = true;
// Whether the game window is the active application (WM_ACTIVATEAPP).
// BW1W120 00c311a8 BW1M119 011de848 (LHCombined Release)
int bAppActivated = 1;
// Whether a TrackMouseEvent request is armed (rearmed on WM_*MOUSEMOVE).
// BW1W120 00c311ac
static int gTrackingMouse = 1;
// UK-layout scancode -> ASCII; low half unshifted, high half shifted
// (0x9C = 'GBP'). Zero rows cover keypad/function/extended scancodes with no character.
// clang-format off
// BW1W120 00c3122c BW1M119 011db7a4 (LHCombined Release)
char LHKeyToAsciiTable[LH_KEY_TO_ASCII_TABLE_SIZE] = {
	0,    0,    '1',  '2',  '3',    '4',  '5',  '6',  '7',  '8',  '9',  '0',  '-',  '=',  '\b', '\t',
	'q',  'w',  'e',  'r',  't',    'y',  'u',  'i',  'o',  'p',  '[',  ']',  0,    0,    'a',  's',
	'd',  'f',  'g',  'h',  'j',    'k',  'l',  ';',  '\'', '`',  0,    '#',  'z',  'x',  'c',  'v',
	'b',  'n',  'm',  ',',  '.',    '/',  0,    '*',  0,    ' ',  0,    0,    0,    0,    0,    0,
	0,    0,    0,    0,    0,      0,    0,    0,    0,    0,    '-',  0,    0,    0,    '+',  0,
	0,    0,    0,    0,    0,      0,    '\\', 0,    0,    0,    0,    0,    0,    0,    0,    0,
	'/',  0,    0,    '(',  ')',    '/',  '*',  0,    0,    0,    0,    0,    0,    0,    0,    0,
	0,    '.',  0,    0,    0,      0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
	0,    0,    '!',  '"',  '\x9c', '$',  '%',  '^',  '&',  '*',  '(',  ')',  '_',  '+',  '\b', '\t',
	'Q',  'W',  'E',  'R',  'T',    'Y',  'U',  'I',  'O',  'P',  '{',  '}',  0,    0,    'A',  'S',
	'D',  'F',  'G',  'H',  'J',    'K',  'L',  ':',  '@',  '~',  0,    '~',  'Z',  'X',  'C',  'V',
	'B',  'N',  'M',  '<',  '>',    '?',  0,    '*',  0,    ' ',  0,    0,    0,    0,    0,    0,
	0,    0,    0,    0,    0,      0,    0,    0,    0,    0,    '-',  0,    0,    0,    '+',  0,
	0,    0,    0,    0,    0,      0,    '|',  0,    0,    0,    0,    0,    0,    0,    0,    0,
	'/',  0,    0,    '(',  ')',    '/',  '*',  0,    0,    0,    0,    0,    0,    0,    0,    0,
	0,    '.',  0,    0,    0,      0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
};
// clang-format on

// BW1W120 009a161c BW1M119 011b1500 (LHCombined Release)
const unsigned short LH_MOD_SHIFT = LHKEYMOD_SHIFT;
// BW1W120 009a161e BW1M119 011b1502 (LHCombined Release)
const unsigned short LH_MOD_CTRL = LHKEYMOD_CTRL;
// BW1W120 009a1620 BW1M119 011b1504 (LHCombined Release)
const unsigned short LH_MOD_ALT = LHKEYMOD_ALT;

// Assert force-callbacks, provided by LHLogR (imported).
// IAT 008a9358 / 008a93d0.
// BW1W120 10022da8
__declspec(dllimport) void(__cdecl* LHAssertBeforeForceCallback)();
// BW1W120 10022da4
__declspec(dllimport) void(__cdecl* LHAssertAfterForceCallback)();

// Imported from LHLogR: spawn a named worker thread.
// BW1W120 10003b00
__declspec(dllimport) unsigned long _lhbeginthread(char* name, void(__cdecl* proc)(void*), unsigned int stack,
                                                   void* arg, long priority);

// Functions defined further down / elsewhere in this TU, referenced by WinMain.
void LHAssertBeforeForce();                                        // 007dbcf0
void LHAssertAfterForce();                                         // 007dbd00
int  RegisterGameWindowClass(HINSTANCE inst, WNDPROC proc);        // 007dba00
int  CreateGameWindow(HINSTANCE inst, int cmd_show, int windowed); // 007dba90
void MouseInputThreadProc(void* arg);                              // 007dbd10
// BW1W120 007dbf30 BW1M119 0115f540 (LHCombined Release)
LRESULT CALLBACK LHMSWindowProc(HWND wnd, UINT msg, WPARAM w, LPARAM l);
// BW1W120 007dc920 BW1M119 0115f410 (LHCombined Release)
void LHProcessMouseMove(HWND wnd, long position, unsigned long time);

LRESULT LHSystem::SetTerminate()
{
	LRESULT result = Terminate;
	if (!result)
	{
		Terminate = 1;
		result = IsWindow(LHSystem::GetScreen().GetMSWindowHandle());
		if (result)
			result = SendMessageA(LHSystem::GetScreen().GetMSWindowHandle(), WM_SYSCOMMAND, SC_CLOSE, 0);
	}
	return result;
}

int TurnOffMenu()
{
	return SetMenu(LHMSWindowHandle, NULL);
}

int TurnOnMenu()
{
	return SetMenu(LHMSWindowHandle, LHMSWindowMenuHandle);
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
			AltTabPending = 0;
			LHSystem::GetScreen().AltTabReactivate();
		}
	} while (g_b_inside_tab);
}

unsigned char LHKeyboard::LHKeyToAscii(LH_KEY key, bool32_t shift)
{
	return LHKeyToAsciiTable[key | (shift != false ? 0x80 : 0)];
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
		AdjustWindowRect(&rect, 0xCF0000, TRUE);
		GetWindowRect(LHSystem::GetScreen().GetMSWindowHandle(), &client);
		if (!MoveWindow(LHSystem::GetScreen().GetMSWindowHandle(), client.left, client.top, rect.right - rect.left,
		                rect.bottom - rect.top, TRUE))
			return 2;
	}
	return 0;
}

void LHTerminate()
{
	if (!TerminateRequested)
	{
		TerminateRequested = true;
		while (QuitMousePoll)
			Sleep(300);
	}
	EnterCriticalSection(&MouseControl);
	LHSys.SetTerminate();
}

#ifndef VERSION_BW1W100
// BW1W120 007dbf20 BW1M119 null
void fn_007DBF20() {}
#endif

static int GetCursorPosClient(int hwnd, POINT* point);

// The mouse-input worker thread. When the WndProc hasn't fed us a
// mouse message (the event times out) it polls the async button/modifier state and the
// cursor position itself and posts a synthetic 0x8009 message to the window.
// TODO: 90% — logic faithful. Residual: MSVC hoists the GetAsyncKeyState import ptr into a
// different callee-saved reg + caches the "1" constant. Optimizer-level, not logic.
// BW1W120 007dbd10
void MouseInputThreadProc(void* arg)
{
	if (!QuitMousePoll)
	{
		while (true)
		{
			DWORD wait = WaitForSingleObject(AppEvent, 40);
			if (QuitMousePoll)
				break;
			if (wait)
			{
				while ((InAssertDialog || turn_off_mouse_move_flag || !bAppActivated || ignore_mouse_thread) &&
				       !QuitMousePoll)
					Sleep(300);
				int ctrl = 1;
				int left = GetAsyncKeyState(VK_LBUTTON);
				int right = GetAsyncKeyState(VK_RBUTTON);
				if (GetSystemMetrics(SM_SWAPBUTTON) == 1)
				{
					int swap = left;
					left = right;
					right = swap;
				}
				int middle = GetAsyncKeyState(VK_MBUTTON);
				int shift;
				if (GetAsyncKeyState(VK_RSHIFT) || (shift = 0, GetAsyncKeyState(VK_LSHIFT)))
					shift = 1;
				if (!GetAsyncKeyState(VK_RCONTROL) && !GetAsyncKeyState(VK_LCONTROL))
					ctrl = 0;
				POINT point;
				GetCursorPos(&point);
				unsigned short buttons = left != 0;
				if (right)
					buttons |= 2;
				if (middle)
					buttons |= 0x10;
				if (shift)
					buttons |= 4;
				if (ctrl)
					buttons |= 8;
				RECT rect;
				GetWindowRect(LHMSWindowHandle, &rect);
				if (LHSystem::GetScreen().windowed)
					GetCursorPosClient((int)LHMSWindowHandle, &point);
				PostMessageA(LHMSWindowHandle, 0x8009, buttons,
				             (unsigned short)point.x | ((unsigned short)point.y << 16));
				if (QuitMousePoll)
					break;
			}
		}
	}
	QuitMousePoll = 0;
}

// Handle a mouse-move: track the inter-move delta, pick the cursor,
// and forward the new position to the mouse.
void LHProcessMouseMove(HWND wnd, long position, unsigned long time)
{
	// BW1W120 00e8c0c0 BW1M119 011c2a58 (LHCombined Release)
	static unsigned long lastTime;
	if (!lastTime)
		lastTime = time;
	LHSystem::GetMouse().CallbackArg2 = time - lastTime;
	lastTime = time;
	short x = LOWORD(position);
	short y = HIWORD(position);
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

// Reset all key-down state and the modifier flags.
// BW1W120 007dcab0
void LHResetKeyboard()
{
	memset(LHSystem::GetKeyboard().KeyState, 0, 0xFF);
	LHSystem::GetKeyboard().ModifierFlags = 0;
}

// Process a raw WM_KEY* message: update the key-down state and the
// ctrl/alt/shift modifier bits, feed string-collection / the key-event ring, and invoke
// the registered key callback. `key_data` is the WM_KEY lParam (scan code + flags).
// BW1W120 007dcaf0 BW1M119 0113ed60 (LHCombined Release)
void LHKeyboard::ProcessKeyboard(unsigned short msg, long key_data)
{
	unsigned char scancode = (unsigned char)(key_data >> 16);
	if (key_data & LH_KEY_DATA_EXTENDED)
		scancode += LH_KEY_SCAN_EXTENDED_OFFSET;
	ModifierFlags = 0;
	if (key_data & LH_KEY_DATA_RELEASED)
	{
		KeyState[scancode] = 0;
		if (scancode == LH_KEY_SCAN_LSHIFT)
		{
			if (!KeyState[LH_KEY_SCAN_RSHIFT])
				goto check_shift;
		}
		else
		{
			if (scancode != LH_KEY_SCAN_RSHIFT)
				goto check_shift;
			if (!KeyState[LH_KEY_SCAN_LSHIFT])
				goto check_rshift;
		}
		KeyState[LH_KEY_SCAN_RSHIFT] = 0;
	check_shift:
		if (KeyState[LH_KEY_SCAN_LSHIFT])
		{
		set_shift:
			ModifierFlags |= LH_KEY_MODIFIER_SHIFT;
		check_ctrl_alt:
			if (KeyState[LH_KEY_SCAN_LCTRL] || KeyState[LH_KEY_SCAN_RCTRL])
				ModifierFlags |= LH_KEY_MODIFIER_CTRL;
			if (KeyState[LH_KEY_SCAN_LALT] || KeyState[LH_KEY_SCAN_RALT])
				ModifierFlags |= LH_KEY_MODIFIER_ALT;
			CurrentKey = KB_NONE;
			goto invoke;
		}
	check_rshift:
		if (!KeyState[LH_KEY_SCAN_RSHIFT])
			goto check_ctrl_alt;
		goto set_shift;
	}
	KeyState[scancode] = 1;
	if (KeyState[LH_KEY_SCAN_LSHIFT] || KeyState[LH_KEY_SCAN_RSHIFT])
		ModifierFlags |= LH_KEY_MODIFIER_SHIFT;
	if (KeyState[LH_KEY_SCAN_LCTRL] || KeyState[LH_KEY_SCAN_RCTRL])
		ModifierFlags |= LH_KEY_MODIFIER_CTRL;
	if (KeyState[LH_KEY_SCAN_LALT] || KeyState[LH_KEY_SCAN_RALT])
		ModifierFlags |= LH_KEY_MODIFIER_ALT;
	{
		int active = StringActive;
		CurrentKey = (LH_KEY)scancode;
		if (active)
			StringCollect((LH_KEY)scancode);
		SetKeyValue();
	}
invoke:
	PublicInKey = CurrentKey;
	if (Callback)
		Callback(msg, (LH_KEY)scancode, ModifierFlags, (unsigned short)(((unsigned int)key_data >> 30) & 1),
		         CallbackContext);
}

void LHKeyboard::StartString(unsigned long max_length, LH_KEY end_key)
{
	memset(StringBuffer, 0, sizeof(StringBuffer));
	if (max_length < sizeof(StringBuffer) - 1)
		StringMax = max_length;
	else
		StringMax = sizeof(StringBuffer) - 1;
	StringEndKey = end_key;
	StringActive = 1;
	StringLen = 0;
}

void LHKeyboard::StringCollect(LH_KEY key)
{
	if (key == StringEndKey)
	{
		StringActive = 0;
	}
	else if (key == KB_BACKSPACE && StringLen > 0)
	{
		--StringLen;
		StringBuffer[StringLen] = 0;
	}
	else if (StringLen < StringMax)
	{
		StringBuffer[StringLen] = LHKeyToAscii(key, false);
		++StringLen;
	}
}

// Stop the active string collection.
// BW1W120 007dcd10 BW1M119 0113eb80 (LHCombined Release)
void LHKeyboard::StopString()
{
	StringActive = 0;
}

// (re)start string collection.
// BW1W120 007dcd20 BW1M119 0113eb40 (LHCombined Release)
void LHKeyboard::RestartString()
{
	StringActive = 1;
}

// Pop the oldest key+modifiers off the key-event ring; returns 2 (and
// zeroes the outputs) when the ring is empty, else 0.
// BW1W120 007dcd30 BW1M119 0113ea90 (LHCombined Release)
int LHKeyboard::GetKeyValue(LH_KEY& key, unsigned char& mod)
{
	unsigned int read = RingRead;
	if (read != RingWrite)
	{
		key = KeyEventRing[read].Key;
		mod = KeyEventRing[RingRead].Mod;
		RingRead = (RingRead + 1) % 29;
		return 0;
	}
	key = KB_NONE;
	mod = 0;
	return 2;
}

// Push the current key+modifiers into the key-event ring; returns the
// read cursor, resetting the ring if it just filled up.
// BW1W120 007dcda0 BW1M119 0113e9f0 (LHCombined Release)
int LHKeyboard::SetKeyValue()
{
	KeyEventRing[RingWrite].Key = CurrentKey;
	KeyEventRing[RingWrite].Mod = ModifierFlags;
	unsigned int next = (RingWrite + 1) % 29;
	int          result = RingRead;
	RingWrite = next;
	if (next == (unsigned int)result)
	{
		result = 0;
		RingRead = 0;
		RingWrite = 0;
	}
	return result;
}

// The LH platform entry point (WinMain-shaped; called from _WinMain@16).
// Named for its raw address until its true name is recovered.
// BW1W120 007dbc30
int __stdcall jmp_addr_0x007dbc30(HINSTANCE hInstance, HINSTANCE prev_instance, char* cmd_line, int cmd_show)
{
	LHAssertBeforeForceCallback = (void(__cdecl*)())LHAssertBeforeForce;
	LHAssertAfterForceCallback = (void(__cdecl*)())LHAssertAfterForce;
	LHSys.HInstance = hInstance;
	LHSys.CmdShow = cmd_show;
	LHSys.Terminate = 0;
	AppCursor = LoadCursorA(hInstance, (LPCSTR)0x6C);
	ArrowCursor = LoadCursorA(NULL, (LPCSTR)0x7F00 /* IDC_ARROW */);
	AppEvent = CreateEventA(NULL, FALSE, FALSE, NULL);
	RegisterGameWindowClass(hInstance, LHMSWindowProc);
	CreateGameWindow(hInstance, cmd_show, LHSystem::GetScreen().windowed);
	while (!AreMessagesWaitingForOurWindow())
		;
	ProcessWindowMessages();
	_lhbeginthread("Mouse Input thread", MouseInputThreadProc, 0, NULL, -255);
	return 0;
}

bool AreMessagesWaitingForOurWindow()
{
	MSG msg;
	return PeekMessageA(&msg, LHMSWindowHandle, 0, 0, 0) == TRUE;
}

// Installed as the LHLog assert force-callbacks by WinMain.
// When running fullscreen (windowed == 0) they flip DirectDraw's cooperative level so the
// assert dialog can appear over/under the game.
// BW1W120 007dbcf0
void LHAssertBeforeForce()
{
	if (!LHSystem::GetScreen().windowed)
		LHSetCoopNormal();
}

// BW1W120 007dbd00
void LHAssertAfterForce()
{
	if (!LHSystem::GetScreen().windowed)
		LHSetCoopExcl();
}

// Register the game's top-level window class + load its accelerators.
// BW1W120 007dba00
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
		return 2;
	Accel = LoadAcceleratorsA(inst, "AppAccel");
	return 0;
}

// Create the game's top-level window (800x600 windowed, or a full-screen
// popup), start mouse-leave tracking, and construct the IME wrapper.
// TODO: 81% — the C++ EH frame (from `new slim::TbIME()`, needs /GX) and body now match;
// residual is MSVC caching the constant 1 in a register + a different callee-saved reg
// choice in the CreateWindowEx branch. Optimizer-level.
// BW1W120 007dba90
int CreateGameWindow(HINSTANCE inst, int cmd_show, int windowed)
{
	memset(LHSystem::GetKeyboard().KeyState, 0, 0xFF);
	LHSystem::GetKeyboard().ModifierFlags = 0;
	HWND window;
	if (windowed == 1)
	{
		RECT rect;
		rect.left = 0;
		rect.top = 0;
		rect.bottom = 600;
		rect.right = 800;
		AdjustWindowRect(&rect, 0xCF0000, TRUE);
		window = CreateWindowExA(0, "LIONHEAD", "LIONHEAD", 0xCF0000, 50, 50, rect.right - rect.left,
		                         rect.bottom - rect.top, NULL, NULL, inst, NULL);
	}
	else
	{
		int height = GetSystemMetrics(SM_CYSCREEN);
		int width = GetSystemMetrics(SM_CXSCREEN);
		window = CreateWindowExA(WS_EX_TOPMOST, "LIONHEAD", "LIONHEAD", WS_POPUP, 50, 50, width, height, NULL, NULL,
		                         inst, NULL);
	}
	LHMSWindowHandle = window;
	if (!window)
		return 2;
	ShowWindow(window, SW_SHOWNORMAL);
	LHMSWindowMenuHandle = GetMenu(LHMSWindowHandle);
	TrackMouseEventInfo.cbSize = 16;
	TrackMouseEventInfo.dwFlags = 2;
	TrackMouseEventInfo.hwndTrack = LHMSWindowHandle;
	_TrackMouseEvent(&TrackMouseEventInfo);
	gTrackingMouse = 1;
	if (LHSystem::GetMouse().AnimType == LH_ANIMATE_TYPE_ONCE)
		SendMessageA(LHMSWindowHandle, 0x8005, 0, 0);
	TurnOnMenu();
	slim::TbIME::Instance = NEW(193) slim::TbIME();
	return 0;
}

// The under-cursor save surface currently pointed at by the mouse's buffer toggle.
inline LHSurface* GetMouseSurface()
{
	return LHSystem::GetMouse().SaveSurface[LHSystem::GetMouse().BufferToggle];
}

LRESULT CALLBACK LHMSWindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	LRESULT result;
	// BW1W120 00e8c0c4 BW1M119 null
	static UINT queryCancelAutoPlay = RegisterWindowMessageA("QueryCancelAutoPlay");

	// Does the IME wrapper want to handle this message?
	if (slim::TbIME::Instance && !slim::TbIME::Instance->ProcessMessage(hWnd, msg, wParam, lParam, result))
		return result;

	if (msg >= 0x500 && msg < 0x600 && UserMessageCallback)
		UserMessageCallback(msg - 0x500, wParam, lParam);

	switch (msg)
	{
	case WM_MOVE:
		LHSystem::GetScreen().SetMSOffset();
		break;
	case WM_SIZE:
		if (wParam == 1)
		{
			bAppMinimized = 1;
			LHSys.LastCommand = LH_COMMAND_MINIMISED;
		}
		else
		{
			if (wParam == 2 || !wParam)
			{
				bAppMinimized = 0;
				bAppResizing = 0;
			}
			else
			{
				bAppResizing = 1;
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
		special_wheel_flag = 1;
		if (bAppActivated == (int)wParam)
			break;
		bAppActivated = wParam;
		LHSys.LastCommand = LH_COMMAND_ACTIVATED;
		// fall through to clearkbd
	case WM_KILLFOCUS:
		// TODO: order of the stosb instruction can't get right
		memset(LHSystem::GetKeyboard().KeyState, 0, 0xFF);
		LHSystem::GetKeyboard().ModifierFlags = 0;
		LHSystem::GetMouse().SetButtons(4);
		LHSystem::GetMouse().SetButtons(8);
		LHSystem::GetMouse().SetButtons(0x80);
		LHSystem::GetMouse().AccumDelta.x = 0;
		LHSystem::GetMouse().AccumDelta.y = 0;
		LHSystem::GetMouse().MouseWheelAccum = 0;
		break;
	case WM_COMMAND:
		// TODO: Nested switch is probably bullshit
		switch (LOWORD(wParam))
		{
		case 32772:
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
			gTrackingMouse = 1;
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
			LHSys.LastCommand = 40026;
			LHSys.LastCommandParam = 61488;
		}
		else if (wParam == SC_RESTORE)
		{
			AltTabPending = 1;
		}
		break;
	case WM_RBUTTONDOWN:
		SetCapture(hWnd);
		LHSystem::GetMouse().SetButtons(2);
		LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_BUTTON);
		break;
	case WM_LBUTTONDBLCLK:
		LHSystem::GetMouse().SetButtons(0x10);
		break;
	case WM_LBUTTONDOWN:
		SetCapture(hWnd);
		LHSystem::GetMouse().SetButtons(1);
		if (LHSystem::GetMouse().AnimType != LH_ANIMATE_TYPE_LOOP &&
		    LHSystem::GetMouse().AnimType != LH_ANIMATE_TYPE_PING_PONG)
		{
			LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_BUTTON);
			break;
		}
		KillTimer(hWnd, 1);
		SetTimer(hWnd, 1, (unsigned short)LHSystem::GetMouse().AnimParam, 0);
		if (LHSystem::GetMouse().AnimType == LH_ANIMATE_TYPE_LOOP)
			LHSystem::GetMouse().SetCurrentCursorAnimFrame(0);
		LHSystem::GetMouse().AnimReverse = false;
		// fall through to the shared Draw(1,2)
	case WM_TIMER:
		LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_TIMER);
		break;
	case WM_LBUTTONUP:
		LHSystem::GetMouse().SetButtons(4);
		LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_BUTTON);
		if ((LHSystem::GetMouse().Buttons & 0x42) == 0)
			ReleaseCapture();
		break;
	case WM_RBUTTONUP:
		LHSystem::GetMouse().SetButtons(8);
		LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_BUTTON);
		if ((LHSystem::GetMouse().Buttons & 0x41) == 0)
			ReleaseCapture();
		break;
	case WM_MBUTTONDOWN:
		SetCapture(hWnd);
		LHSystem::GetMouse().SetButtons(0x40);
		LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_BUTTON);
		break;
	case WM_MBUTTONDBLCLK:
		LHSystem::GetMouse().SetButtons(0);
		break;
	case WM_RBUTTONDBLCLK:
		LHSystem::GetMouse().SetButtons(0x20);
		break;
	case WM_MBUTTONUP:
		LHSystem::GetMouse().SetButtons(0x80);
		LHSystem::GetMouse().Draw(LH_SCREEN_BUFFER_0x1, LH_MOUSE_EVENT_TYPE_BUTTON);
		if ((LHSystem::GetMouse().Buttons & 3) == 0)
			ReleaseCapture();
		break;
	case 0x20A: // WM_MOUSEWHEEL (not defined at this WINVER)
		break;
	case 0x2A3: // WM_MOUSELEAVE (not defined at this WINVER)
		if ((LHSystem::GetMouse().Buttons & 0x43) == 0)
			ReleaseCapture();
		gTrackingMouse = 0;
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
	case WM_APP + 5:
		KillTimer(hWnd, 1);
		SetTimer(hWnd, 1, (unsigned short)LHSystem::GetMouse().AnimParam, 0);
		break;
	case WM_USER + 0x10:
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
	case WM_APP + 6:
		KillTimer(hWnd, 1);
		break;
	case WM_APP + 9:
		if (ignore_mouse_thread)
			break;
		// fall through
	case WM_MOUSEMOVE:
		if (msg == WM_MOUSEMOVE)
		{
			SetEvent(AppEvent);
			lParam = (unsigned short)lParam | (HIWORD(lParam) << 16);
		}
		if (!turn_off_mouse_move_flag)
		{
			if (!gTrackingMouse)
			{
				_TrackMouseEvent(&TrackMouseEventInfo);
				gTrackingMouse = 1;
			}
			LHProcessMouseMove(hWnd, lParam, GetMessageTime());
		}
		break;
	case WM_APP + 7:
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

static int GetCursorPosClient(int param_1, POINT* point)
{
	GetCursorPos(point);
	return ScreenToClient(LHMSWindowHandle, point);
}
