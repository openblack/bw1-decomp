#ifndef BW1_DECOMP_HELP_DUDE_CONTROL_INCLUDED_H
#define BW1_DECOMP_HELP_DUDE_CONTROL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

#include "HelpDude.h" /* For struct HelpDude */

// Forward Declares

class LH_AudioBank;
class LH_AudioSystem;

#define HELPDUDE_FRONT_POINT_BLEND 0.5f

enum HELPDUDE_ENUM
{
	HELPDUDE_GOOD = 0,
	HELPDUDE_EVIL = 1,
	HELPDUDE_LAST = 2,
};

enum HELPDUDE_POINT_MODE
{
	HELPDUDE_POINT_MODE_NONE = 0,
	HELPDUDE_POINT_MODE_3D = 1,
	HELPDUDE_POINT_MODE_2D = 2,
};

enum HELPDUDE_STATE
{
	HELPDUDE_STATE_HOME = 0,
	HELPDUDE_STATE_GOING_HOME = 1,
	HELPDUDE_STATE_OUT = 2,
	HELPDUDE_STATE_CLINGING = 3,
};

struct HelpDudeControl
{
	LH_AudioSystem*     AudioSystem;
	HelpDude*           Dudes[HELPDUDE_LAST];
	HELPDUDE_STATE      State[HELPDUDE_LAST];
	float               StateTime[HELPDUDE_LAST];
	float               PointSideOffset[HELPDUDE_LAST];
	float               PointHeightOffset[HELPDUDE_LAST];
	bool                FlyToPoint[HELPDUDE_LAST];
	uint32_t            field_0x30;
	LHPoint             PointTarget[HELPDUDE_LAST];
	HELPDUDE_POINT_MODE PointMode[HELPDUDE_LAST];
	LHPoint             LookPoint[HELPDUDE_LAST];
	bool32_t            HasLookPoint[HELPDUDE_LAST];
	bool32_t            Talking[HELPDUDE_LAST];
	bool32_t            InterruptCough[HELPDUDE_LAST];
	bool32_t            Updated;

	// BW1W120 inlined BW1M119 inlined
	void AddDrawing()
	{
		Updated = true;
		for (int i = 0; i < HELPDUDE_LAST; i++)
		{
			if (State[i] != HELPDUDE_STATE_HOME && Dudes[i]->PointBlend >= HELPDUDE_FRONT_POINT_BLEND)
			{
				Dudes[i]->AddDrawing();
			}
		}
	}
	// BW1W120 005c2a40 BW1M119 01352670
	int Init(const char* good_file, const char* evil_file, LH_AudioSystem* audio_system);
	// BW1W120 005c2e10 BW1M119 010181f0
	static void __stdcall DrawCallbackStub(void* control);
	// BW1W120 005c2e30 BW1M119 01021040
	static void __stdcall DrawTrailCallbackStub(void* control);
	// BW1W120 005c2e40 BW1M119 013524f0
	void Uninit();
	// BW1W120 005c2e90 BW1M119 01352390
	LHCoord GetHomePos(HELPDUDE_ENUM dude);
	// BW1W120 005c32a0 BW1M119 01351e70
	bool32_t IsHome(HELPDUDE_ENUM dude);
	// BW1W120 005c32c0 BW1M119 01351ca0
	void EmitDude(HELPDUDE_ENUM dude);
	// BW1W120 005c3590 BW1M119 01351950
	void SendHome(HELPDUDE_ENUM dude);
#ifdef VERSION_BW1WCI
	// BW1WCI 005d8c00 BW1MCI119 01374210
	void Talk(HELPDUDE_ENUM dude, unsigned long text, int delay);
#else
	// BW1W120 005c3640 BW1M119 null
	void SetBank(HELPDUDE_ENUM dude, const LH_AudioBank* bank);
	// BW1W120 005c3660 BW1M119 01351880
	void SetSoundBank(const LH_AudioBank* good_bank, const LH_AudioBank* evil_bank);
	// BW1W120 005c36d0 BW1M119 013517a0
	void Talk(HELPDUDE_ENUM dude, int sample, int delay);
#endif
	// BW1W120 005c3750 BW1M119 01351710
	void DontTalk(HELPDUDE_ENUM dude);
	// BW1W120 005c3850 BW1M119 01085d50
	void DoDrawTrail();
	// BW1W120 005c3920 BW1M119 inlined
	void DoDraw();
	// BW1W120 005c3960 BW1M119 01351400
	void SetPoint(HELPDUDE_ENUM dude, const LHPoint& point, bool32_t fly_to, float side_offset, float height_offset);
	// BW1W120 005c39b0 BW1M119 01351340
	void SetPoint(HELPDUDE_ENUM dude, const LHCoord& coord);
	// BW1W120 005c39e0 BW1M119 013512e0
	void ClearPoint(HELPDUDE_ENUM dude);
	// BW1W120 005c39f0 BW1M119 01351260
	void SetLookPoint(HELPDUDE_ENUM dude, const LHPoint& point);
	// BW1W120 005c3a20 BW1M119 01351200
	void ClearLookPoint(HELPDUDE_ENUM dude);
	// BW1W120 005c3a30 BW1M119 01018450
	void Update(float time_inc, float fade_speed);
};
static_assert(sizeof(HelpDudeControl) == 0x88, "HelpDudeControl size is incorrect");

#endif /* BW1_DECOMP_HELP_DUDE_CONTROL_INCLUDED_H */
