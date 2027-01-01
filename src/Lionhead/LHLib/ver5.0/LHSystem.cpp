#include <windows.h>
#ifdef VERSION_BW1W130
#include <P5/P5dll.h>    /* For CP5DLL */
#include <P5/P5Bend.h>   /* For P5Bend_Init */
#include <P5/P5Motion.h> /* For P5Motion_Init, P5Motion_InvertMouse, P5Motion_SetClipRegion */
#endif

#include <Lionhead/LHLib/ver5.0/LHSystem.h>       /* For struct LHSystem */
#include <Lionhead/LHLib/ver5.0/LHSystemInline.h> /* For LHKeyboard::LHKeyboard */

LHSystem LHSys;

#ifdef VERSION_BW1W100
// BW1W120 null BW1M119 null
static int UnusedStatic = 0;
// BW1W120 null BW1M119 null
static int UnusedStatic2 = 0;
#endif

#ifdef VERSION_BW1W130
CP5DLL Glove;
// BW1W120 null BW1M119 null
static int UnusedStatic = 0;
bool32_t   LHSystem::GloveActive = false;

// BW1W120 null BW1M119 null
void P5Motion_SetMode(int mode);
#endif

void LHSystem::SetTerminate()
{
	if (!Terminate)
	{
		Terminate = true;
		if (IsWindow(LHSystem::GetScreen().GetMSWindowHandle()))
			SendMessageA(LHSystem::GetScreen().GetMSWindowHandle(), WM_SYSCOMMAND, SC_CLOSE, 0);
	}
}

#ifdef VERSION_BW1W130
void LHSystem::InitialiseGlove()
{
	GloveActive = Glove.P5_Init();
	if (GloveActive)
	{
		Glove.P5_SetMouseState(0, false);
		P5Bend_Init(&Glove, 0);
		P5Motion_Init(&Glove, 0);
		P5Motion_SetClipRegion(0, GetScreen().width, 0, GetScreen().height, 0, GetScreen().height);
		P5Motion_InvertMouse(P5MOTION_INVERTAXIS, P5MOTION_NORMALAXIS, P5MOTION_NORMALAXIS);
		P5Motion_SetMode(2);
	}
}

void LHSystem::CloseGlove()
{
	if (GloveActive)
		Glove.P5_SetMouseState(0, true);
}
#endif
