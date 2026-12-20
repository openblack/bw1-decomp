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

inline JustWholeMapXZ Villager::GetScriptDestinationPos()
{
	return ScriptWanderCentre;
}

#ifndef VERSION_BW1WCI
inline uint32_t Villager::GetScriptULData2()
{
	return WanderArea.z;
}
#endif

// BW1W120 00768630 BW1M119 0159e900
bool32_t Villager::IsReadyForNewScriptAction()
{
	return GetTopState() == VILLAGER_STATE_IN_SCRIPT;
}

// BW1W120 00768640 BW1M119 0159e860
// TODO: 93.9% — blocked on a shared-header return-type decision (dispatcher). The target treats
// IsStateExitFunctionSameAs (Living vtable slot 0x96c) as INT-returning at the call site
// (`test eax,eax`, then reuses the clean eax=0 for the false `return 0`), but Living.h declares it
// `virtual bool` (`_N`), so our build emits `test al,al` + an extra `xor eax,eax`. Confirmed with a
// wibo toy: a bool virtual gives `test al`+`xor`, an int virtual gives `test eax`+reuse (byte-exact
// to target). The fix is declaring the state-predicate virtuals (0x964/0x968/0x96c:
// IsScriptInterruptableState/IsStateForInterface/IsStateExitFunctionSameAs) as bool32_t in Living.h,
// but their definitions are `_N` in symbols.txt and Villager overrides them as bool — a coordinated
// cross-hierarchy change out of a single unit's scope.
bool32_t Living::CannotExitState(unsigned char state)
{
	return IsStateExitFunctionSameAs((VILLAGER_STATES)state) || state == VILLAGER_STATE_IN_HAND ||
	       state == VILLAGER_STATE_FLYING;
}

// BW1W120 00768680 BW1M119 0159e750
// TODO: 90.9% — one-instruction scheduler tie-break. Semantics + regalloc all match; the only diff
// is the `and eax,0xffff` (max_turns 16-bit mask) floats one slot: target does `and ecx (min); lea
// edx,[ecx+1]; and eax (max); cmp`, ours does `and ecx; and eax; lea edx; cmp`. max_turns is loaded
// early but the target defers its mask to just before the cmp; no source form (ternary, if-max,
// min+1-first local) reproduces the deferral (all mask both operands before the lea).
bool32_t Villager::SetupScriptWanderToPos(const MapCoords& pos, float radius, unsigned short min_turns,
                                          unsigned short max_turns)
{
	ScriptWanderCentre.Init(pos);
	ScriptWanderRadius = radius;
	unsigned int max_wander_turns = (min_turns + 1 > max_turns) ? (min_turns + 1) : max_turns;
	WanderArea.x = min_turns;
	WanderArea.z = max_wander_turns;
	return SetupNewScriptWander();
}

bool32_t Villager::SetupNewScriptWander()
{
	MapCoords destination(GetScriptDestinationPos());
	float     angle = GAME_FLOAT_RAND(60, TWO_PI);
	float     distance = GAME_FLOAT_RAND(61, ScriptWanderRadius);
	GUtils::AddDistanceFromAngle(&destination, angle, distance);
	SetupMoveToWithHug(destination, VILLAGER_STATE_SCRIPT_WANDER_AROUND_POSITION);
	int minTurns = WanderArea.x;
	int turns = minTurns + GAME_RAND(65, WanderArea.z - minTurns);
	TurnsUntilNextStateChange = turns;
	return turns;
}

// BW1W120 00768780 BW1M119 inlined
// TODO: 88.6% — same shared-header bool-return-width blocker as CannotExitState: the three state
// predicates at vtable 0x964/0x968/0x96c are declared `bool` (`_N`) so we emit `test al,al` + a
// trailing `xor eax,eax`, but the target uses `test eax,eax` and reuses eax=0 (int-returning form).
// Also a minor vtable-load schedule diff (target does `mov eax,[esi]` before `and edi,0xff`, ours
// after). Both are dispatcher-owned (return-type + scheduler tie-break).
bool32_t Living::ExitNoChangeState(uint8_t state)
{
	if (!IsScriptInterruptableState((VILLAGER_STATES)(state & VILLAGER_STATE_LAST_STATE)) &&
	    !IsStateForInterface((VILLAGER_STATES)(state & VILLAGER_STATE_LAST_STATE)) &&
	    !IsStateExitFunctionSameAs((VILLAGER_STATES)(state & VILLAGER_STATE_LAST_STATE)))
	{
		return 0;
	}
	return 1;
}

// BW1W120 007687d0 BW1M119 inlined
bool32_t Living::EnterScriptWander(uint8_t param_1, uint8_t param_2)
{
	return EnterInScript(param_1, param_2);
}

// BW1W120 007687f0 BW1M119 0159e440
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
	return 1;
}

// BW1W120 00768830 BW1M119 inlined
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

// BW1W120 007689c0 BW1M119 inlined
bool32_t Living::ExitPlayAnim(uint8_t state)
{
	return ExitInScript(state);
}

#ifndef VERSION_BW1WCI
// BW1W120 007689d0 BW1M119 0100cac0
bool32_t Villager::IsScriptAnimationComplete()
{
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
}
#endif

// BW1W120 00768a00 BW1M119 0159dfa0
// TODO: returns the raw dword at the WanderArea union (0x11c); the semantic union member is a guess.
uint32_t Villager::ScriptAnimation()
{
	return WanderArea.x;
}

// BW1W120 00768a10 BW1M119 0159df60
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
