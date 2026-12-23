#include "GameTimeConstants.h"
#include "Villager.h"

#include "ColourConstants.h" /* For White */
#include "MapCoords.h"
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "Rand.h"
#include "Utils.h"
#include "DataPath.h"
#include "ScriptedCamera.h"
#include "Landscape.h"
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include "Game3DObject.h"
#include <minmax.h>

// BW1W120 00db9e44 BW1M119 null
static uint32_t UnusedStatic;

inline JustWholeMapXZ Villager::GetScriptDestinationPos()
{
	return ScriptWanderCentre;
}

#ifndef VERSION_BW1WCI
inline uint32_t Villager::GetScriptULData1()
{
	return WanderArea.x;
}

inline uint32_t Villager::GetScriptULData2()
{
	return WanderArea.z;
}
#endif

bool32_t Villager::IsReadyForNewScriptAction()
{
	return GetTopState() == VILLAGER_STATE_IN_SCRIPT;
}

bool32_t Living::CannotExitState(unsigned char state)
{
	return IsStateExitFunctionSameAs((VILLAGER_STATES)state) || state == VILLAGER_STATE_IN_HAND ||
	       state == VILLAGER_STATE_FLYING;
}

void Villager::SetupScriptWanderToPos(const MapCoords& pos, float radius, unsigned short min_turns,
                                      unsigned short max_turns)
{
	ScriptWanderCentre.Init(pos);
	ScriptWanderRadius = radius;
	unsigned int max_wander_turns = max(min_turns + 1, max_turns);
	WanderArea.x = min_turns;
	WanderArea.z = max_wander_turns;
	SetupNewScriptWander();
}

void Villager::SetupNewScriptWander()
{
	MapCoords destination(GetScriptDestinationPos());
	float     angle = (GAME_FLOAT_RAND(60, TWO_PI));
	float     distance = ScriptWanderRadius;
	distance = (GAME_FLOAT_RAND(61, distance));
	GUtils::AddDistanceFromAngle(&destination, angle, distance);
	SetupMoveToWithHug(destination, VILLAGER_STATE_SCRIPT_WANDER_AROUND_POSITION);
	TurnsUntilNextStateChange = GetScriptULData1() + GAME_RAND(65, GetScriptULData2() - GetScriptULData1());
}

bool32_t Living::ExitNoChangeState(uint8_t state)
{
	return IsScriptInterruptableState((VILLAGER_STATES)(state & VILLAGER_STATE_LAST_STATE)) ||
	       IsStateForInterface((VILLAGER_STATES)(state & VILLAGER_STATE_LAST_STATE)) ||
	       IsStateExitFunctionSameAs((VILLAGER_STATES)(state & VILLAGER_STATE_LAST_STATE));
}

bool32_t Living::EnterScriptWander(uint8_t current, uint8_t destination)
{
	return EnterInScript(current, destination);
}

bool32_t Villager::ScriptWanderAroundPos()
{
	if (data_for_script_remind == NULL)
	{
		data_for_script_remind = DataForScriptRemind::Create();
	}
	int turns = (uint16_t)TurnsUntilNextStateChange;
	TurnsUntilNextStateChange = turns - 1;
	if ((int16_t)turns <= 0)
	{
		SetupNewScriptWander();
	}
	return true;
}

bool32_t Living::ExitScriptWander(uint8_t state)
{
	return ExitInScript(state);
}

bool32_t Living::EnterPlayAnim(uint8_t current, uint8_t destination)
{
	Villager* villager = dynamic_cast<Villager*>(this);
	if (villager == NULL || villager->IsStateEntryFunctionSameAs(current, destination) ||
	    data_for_script_remind == NULL || data_for_script_remind->OverrideState != destination)
	{
		return true;
	}
	data_for_script_remind->RememberMe(this);
	MapCoords coords;
	if (villager->goal != coords && !AreWeThere(0.0f))
	{
		data_for_script_remind->field_0x24 = 0;
		data_for_script_remind->OverrideState = 0;
		SetupMoveToPos(goal, destination);
		return LIVING_SET_STATE_REDIRECTED;
	}
	data_for_script_remind->OverrideState = 0;
	LH3DAnim* anim = LH3DAnim::GetPackedAnim(data_for_script_remind->OverrideAnim);
	if (anim != Game3dObject->GetCurrentAnim())
	{
		Game3dObject->SetCurrentAnim(anim);
		Game3dObject->SetCurrentCycleTime(0);
	}
	return true;
}

#ifndef VERSION_BW1WCI
bool32_t Villager::ScriptPlayAnim()
{
	uint32_t counter = WanderArea.z;
	if (counter > 0)
	{
		WanderArea.z = --counter;
		if (GetScriptULData2() > 0)
		{
			PlayAnimThenSetState(VILLAGER_STATE_SCRIPT_PLAY_ANIM, 1);
		}
		else
		{
			PlayAnimThenSetState(VILLAGER_STATE_IN_SCRIPT, 1);
		}
		if (data_for_script_remind == NULL)
		{
			data_for_script_remind = DataForScriptRemind::Create();
		}
	}
	return true;
}
#endif

bool32_t Living::ExitPlayAnim(uint8_t state)
{
	return ExitInScript(state);
}

#ifndef VERSION_BW1WCI
bool32_t Villager::IsScriptAnimationComplete()
{
#ifdef VERSION_BW1W100
	return WanderArea.z == 0 && GetTopState() != VILLAGER_STATE_WAIT_FOR_ANIMATION;
#else
	uint8_t state = GetTopState();
	if (state == VILLAGER_STATE_WAIT_FOR_ANIMATION)
	{
		return false;
	}
	if (state == VILLAGER_STATE_SCRIPT_PLAY_ANIM)
	{
		return WanderArea.z == 0;
	}
	return true;
#endif
}
#endif

uint32_t Villager::ScriptAnimation()
{
	return GetScriptULData1();
}

bool32_t Villager::WeakOnGround()
{
	return true;
}

bool32_t Villager::ScriptGoAndMoveAlongPath()
{
	if (AreWeThere(0.0f))
	{
		SetupMoveAlongPath((SCRIPT_PATH)data_path->TrackNo, VILLAGER_STATE_IN_SCRIPT, GetWalkPathPercentage(),
		                   data_path->EndPercentage, data_path->Reverse);
		return true;
	}
	LHPoint position;
	LHPoint focus;
	if (data_path->Reverse)
	{
		data_path->scripted_camera->GetPositionAndFocus((int)data_path->Frame, &focus, &position);
	}
	else
	{
		data_path->scripted_camera->GetPositionAndFocus(
			(int)(data_path->scripted_camera->GetDuration() - data_path->Frame), &focus, &position);
	}
	MapCoords coords;
	GLandscape::ConvertLandscapePointToMapCoord(position, coords);
	SetupMoveToPos(coords, VILLAGER_STATE_SCRIPT_GO_AND_MOVE_ALONG_PATH);
	return true;
}
