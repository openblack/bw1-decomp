#ifndef BW1_DECOMP_P_SYS_SOUND_ACTION_INCLUDED_H
#define BW1_DECOMP_P_SYS_SOUND_ACTION_INCLUDED_H

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#define PSYS_SOUND_ACTION_NONE -1

class PSysSoundAction
{
public:
	PSysSoundAction() : Action(PSYS_SOUND_ACTION_NONE), SurfaceType(1), Level(2), Alignment(2), FadeStep(0)
	{
		Looping = 0;
		TravelsAtSpeedOfSound = 0;
		SoftRelease = 0;
		UseSurface = 0;
		Flag4 = 0;
		AtLandAltitude = 0;
	}

	long     Action;
	uint32_t SurfaceType;
	uint32_t Level;
	uint32_t Alignment;
	long     FadeStep;
	uint8_t  Looping : 1;
	uint8_t  TravelsAtSpeedOfSound : 1;
	uint8_t  SoftRelease : 1;
	uint8_t  UseSurface : 1;
	uint8_t  Flag4 : 1;
	uint8_t  AtLandAltitude : 1;
};

static_assert(sizeof(PSysSoundAction) == 0x18, "PSysSoundAction size is incorrect");

#endif /* BW1_DECOMP_P_SYS_SOUND_ACTION_INCLUDED_H */
