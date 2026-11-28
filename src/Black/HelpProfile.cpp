#include "HelpProfile.h"

#include <string.h>  /* For strcat */
#include <windows.h> /* For HINSTANCE in LHSystem.h */

#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHLoadData, LHSaveData */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>  /* For LHSys */

#include "Camera.h"         /* For GCamera */
#include "CameraModeNew3.h" /* For CameraModeNew3 */
#include "Game.h"           /* For GGame, GAME_MILLISECONDS_PER_TURN */
#include "Global.h"         /* For GGlobal */
#include "HelpSystem.h"     /* For HelpSystem */
#include "alexmfc.h"        /* For SetupBox */
#include "camerahelp.h"     /* For CameraHelp */

static char* HelpEventNames[_HELP_EVENT_TYPE_COUNT] = {
	"Dummy",                    //
	"Hand Move",                //
	"Pick up",                  //
	"Catch",                    //
	"Throw",                    //
	"Give",                     //
	"Supply",                   //
	"Sacrifice",                //
	"Tap",                      //
	"Cast spell",               //
	"Cast Creature Spell",      //
	"Cast All",                 //
	"Get Spell",                //
	"Stop spell",               //
	"Repeat Gesture",           //
	"Select Gesture",           //
	"Stage Gesture",            //
	"Get spell Gesture",        //
	"Power up Gesture",         //
	"Gesture Creature Special", //
	"Gesture Cancel Power up",  //
	"Gesture Cancel Select",    //
	"Gesture Cancel Held",      //
	"Gesture On Cast",          //
	"Gesture Total",            //
	"Rotate",                   //
	"Rotate CW",                //
	"Rotate CCW",               //
	"Pitch",                    //
	"Zoom",                     //
	"Double Click Pos",         //
	"Double Click Object",      //
	"Zoom To Citadel",          //
	"Drag",                     //
	"Reminder",                 //
	"Script Activate",          //
	"Fight Block",              //
	"Fight Attack",             //
	"Fight Spell",              //
	"Fight Step",               //
	"Attach Leash",             //
	"Detach Leash",             //
	"Help Query",               //
	"All Interface",            //
	"Look at land",             //
	"Look at land To Close",    //
	"Look at Sky",              //
	"Focus Leash",              //
	"All Events",               //
};

const float LandTooCloseDistance = 15.0f;
const float LandTooClosePitch = 0.55f;
const float LookAtSkyPitch = -0.3f;

HelpProfile* HelpProfile::Create()
{
	return NEW(70) HelpProfile;
}

void HelpProfile::Reset()
{
	SetToZero();
}

void HelpProfile::ProcessSpecialTriggers()
{
	CameraModeNew3* mode = dynamic_cast<CameraModeNew3*>(GGame::g_game->GetCamera()->GetCurrentMode());
	if (mode == NULL)
		return;

	if (mode->ScreenCentreHit)
	{
		Trigger(HELP_EVENT_TYPE_44);
		if (mode->HeadingDistance < LandTooCloseDistance &&
		    GGame::g_game->GetCamera()->CalculatePitch() > LandTooClosePitch)
			Trigger(HELP_EVENT_TYPE_45);
	}
	else if (GGame::g_game->GetCamera()->CalculatePitch() < LookAtSkyPitch)
		Trigger(HELP_EVENT_TYPE_46);
}

void HelpProfile::Process()
{
	if (GGame::g_game->GameFlags & GAME_FLAG_PAUSED)
		return;
	if (GGame::g_game->help_system->IsInScriptWideScreen())
		return;
	if (SetupBox::Showing)
		return;

	ProcessSpecialTriggers();
	for (int i = 0; i < _HELP_EVENT_TYPE_COUNT; i++)
	{
		CameraHelpAccumulator& accumulator = accumulators[i];
		float blend = accumulator.TriggeredThisFrame ? CAMERA_HELP_SMOOTHED_RATE_RISE : CAMERA_HELP_SMOOTHED_RATE_FALL;
		accumulator.SmoothedRate += (accumulator.TriggeredThisFrame - accumulator.SmoothedRate) * blend;
		accumulator.TriggeredThisFrame = 0;
	}
	AccumulatedTime += GAME_MILLISECONDS_PER_TURN;
	CameraHelp::ResetTriggers();
}

void HelpProfile::Trigger(HELP_EVENT_TYPE type)
{
	if (GGame::g_game->GameFlags & GAME_FLAG_PAUSED)
		return;
	if (GGame::g_game->help_system->IsInScriptWideScreen())
		return;

	accumulators[type].Trigger();
	if (type >= HELP_EVENT_TYPE_14 && type <= HELP_EVENT_TYPE_23)
		accumulators[HELP_EVENT_TYPE_24].Trigger();
	if (type >= HELP_EVENT_TYPE_1 && type <= HELP_EVENT_TYPE_42)
		accumulators[HELP_EVENT_TYPE_43].Trigger();
	if (type >= HELP_EVENT_TYPE_9 && type <= HELP_EVENT_TYPE_11)
		accumulators[HELP_EVENT_TYPE_11].Trigger();
	accumulators[HELP_EVENT_TYPE_48].Trigger();
}

void HelpProfile::SetToZero()
{
	for (int i = 0; i < _HELP_EVENT_TYPE_COUNT; i++)
		accumulators[i].Reset();
	CameraHelp::ResetStats(false);
}

void HelpProfile::Draw()
{
	int y = HELP_PROFILE_STATS_Y;
	if (GGlobal::Global.debug.CategoryEnabled[9])
	{
		for (int i = 0; i < ARRAY_SIZE(HelpEventNames); i++)
		{
			accumulators[i].Draw(HelpEventNames[i], HELP_PROFILE_STATS_X, y);
			y += accumulators[i].GetRowHeight();
		}
		CameraHelp::DrawStats(HELP_PROFILE_STATS_X, y);
	}
}

int HelpProfile::GetMouseType()
{
	if (LHSys::TheSystem.mouse.IsWheelPresent)
		return 2;
	return LHSys::TheSystem.mouse.NumButtons > 2;
}

bool32_t HelpProfile::Save(GameOSFile& file)
{
	SaveToProfile();
	return true;
}

bool32_t HelpProfile::Load(GameOSFile& file)
{
	LoadFromProfile();
	return true;
}

void HelpProfile::LoadFromProfile()
{
	GGame::g_game->path_creator.UpdateCurrentProfile();
	GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	char path[1024];
	GGame::g_game->path_creator.GetCurrentUserPath(path);
	strcat(path, "\\helpstats.dat");
	LHLoadData(path, accumulators, sizeof(accumulators), NULL);
}

void HelpProfile::SaveToProfile()
{
	GGame::g_game->path_creator.UpdateCurrentProfile();
	GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	char path[1024];
	GGame::g_game->path_creator.GetCurrentUserPath(path);
	strcat(path, "\\helpstats.dat");
	LHSaveData(path, accumulators, sizeof(accumulators), NULL);
}
