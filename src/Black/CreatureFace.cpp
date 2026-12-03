#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#ifndef VERSION_BW1W100
#include "MaxFloat.h"
#endif
#include "CreatureFace.h"

#include "ColourConstants.h" /* For White */

#include <chlasm/CreatureSpec.h> /* For C_FACE_SMILE */

#include "Creature.h"
#include "Creature3D.h"
#include "CreatureMental.h"
#include "CreaturePhysical.h"
#include "Rand.h"

#ifndef VERSION_BW1W100
inline float GetMaxFloat()
{
	return MaxFloat;
}
#endif

CreatureFaceState::CreatureFaceState()
{
	TimeSinceFace = -1;
	FaceInterval = 4.0f;
	RandomOffset = 0;
}

void Creature::SetFaceForMoodFrightened()
{
	switch (mind->FaceState.RandomOffset & 1)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_SCARED, CREATURE_FACE_TIME_LONG);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_OOH, CREATURE_FACE_TIME_SHORT);
		break;
	}
}

void Creature::SetFaceForMoodInPain()
{
	switch (mind->FaceState.RandomOffset & 1)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_GROWL, CREATURE_FACE_TIME_LONG);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_GRIMACE, CREATURE_FACE_TIME_MEDIUM);
		break;
	}
}

void Creature::SetFaceForMoodSad()
{
	physical->Creature3d->StartFacialAction(C_FACE_SAD, CREATURE_FACE_TIME_LONG);
}

void Creature::SetFaceForMoodIrritable()
{
	switch (mind->FaceState.RandomOffset & 1)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_GROWL, CREATURE_FACE_TIME_LONG);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_GRIMACE, CREATURE_FACE_TIME_MEDIUM);
		break;
	}
}

void Creature::SetFaceForMoodLonely()
{
	physical->Creature3d->StartFacialAction(C_FACE_SAD, CREATURE_FACE_TIME_LONG);
}

void Creature::SetFaceForMoodExhausted()
{
	physical->Creature3d->StartFacialAction(C_FACE_GRIMACE, CREATURE_FACE_TIME_MEDIUM);
}

void Creature::SetFaceForMoodHappy()
{
	physical->Creature3d->StartFacialAction(C_FACE_SMILE, CREATURE_FACE_TIME_LONG);
}

void Creature::SetFaceForActionReflectAttitudeToPlayer()
{
	if (mind->AttitudeToPlayer.HowNicePlayerHasBeenToMe >= 0.0f)
	{
		physical->Creature3d->StartFacialAction(C_FACE_SMILE, CREATURE_FACE_TIME_LONG);
	}
	else
	{
		physical->Creature3d->StartFacialAction(C_FACE_SAD, CREATURE_FACE_TIME_LONG);
	}
}

void Creature::SetFaceForActionCuriosity()
{
	switch (mind->FaceState.RandomOffset % 3)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_PUZZLED, CREATURE_FACE_TIME_MEDIUM);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_AMAZED, CREATURE_FACE_TIME_MEDIUM);
		break;
	case 2:
		physical->Creature3d->StartFacialAction(C_FACE_AAH, CREATURE_FACE_TIME_CURIOUS);
		break;
	}
}

void Creature::SetFaceForActionAnger()
{
	switch (mind->FaceState.RandomOffset & 1)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_GROWL, CREATURE_FACE_TIME_LONG);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_GRIMACE, CREATURE_FACE_TIME_MEDIUM);
		break;
	}
}

void Creature::SetFaceForActionFear()
{
	SetFaceForMoodFrightened();
}

void Creature::SetFaceForActionCompassion()
{
	switch (mind->FaceState.RandomOffset & 1)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_SMILE, CREATURE_FACE_TIME_LONG);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_AAH, CREATURE_FACE_TIME_MEDIUM);
		break;
	}
}

void Creature::SetFaceForActionPlayfulness()
{
	switch (mind->FaceState.RandomOffset & 1)
	{
	case 0:
		physical->Creature3d->StartFacialAction(C_FACE_SMILE, CREATURE_FACE_TIME_MEDIUM);
		break;
	case 1:
		physical->Creature3d->StartFacialAction(C_FACE_PUZZLED, CREATURE_FACE_TIME_MEDIUM);
		break;
	}
}

void Creature::SetFaceForActionSmile()
{
	physical->Creature3d->StartFacialAction(C_FACE_SMILE, CREATURE_FACE_TIME_LONG);
}

void Creature::SetFaceForActionGrimace()
{
	physical->Creature3d->StartFacialAction(C_FACE_GRIMACE, CREATURE_FACE_TIME_LONG);
}

#ifndef VERSION_BW1W100
void Creature::SetFaceForActionGrowl()
{
	physical->Creature3d->StartFacialAction(C_FACE_GROWL, CREATURE_FACE_TIME_LONG);
}
#endif

void Creature::SetFaceForActionAmazed()
{
	physical->Creature3d->StartFacialAction(C_FACE_AMAZED, CREATURE_FACE_TIME_AMAZED);
}

void Creature::SetFaceForActionPuzzled()
{
	physical->Creature3d->StartFacialAction(C_FACE_PUZZLED, CREATURE_FACE_TIME_AMAZED);
}

void Creature::SetFaceForActionIdle()
{
	LH3DCreature* creature3d = physical->Creature3d;
	creature3d->StartFacialAction(C_FACE_SMILE + GAME_RAND(197, 10), CREATURE_FACE_TIME_AMAZED);
}
