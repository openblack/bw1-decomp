#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include "CreatureAttitudeConstants.h" /* For AttitudeFeedbackDecay */
#include "GameTimeConstants.h"
#endif
#include "CameraModeCtrInteract.h"

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include "ColourConstants.h" /* For White */
#endif

#include <Lionhead/LH3DLib/development/LHMatrix.h> /* For struct LHMatrix */
#include <Lionhead/LH3DLib/development/LHPoint.h>  /* For struct LHPoint */

#include "Camera.h"
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include "Creature.h"
#else
#include "Creature3D.h"
#endif
#include "CreatureStatsDisplay.h"
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include "CreatureMorph.h"
#include "CreaturePhysical.h"
#include "Game.h"
#include "Player.h"
#endif

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
CameraModeCtrInteract::CameraModeCtrInteract(GCamera* camera, Creature* creature) : CameraMode(camera)
{
	if (camera->CantExitCurrentMode() || (creature->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		delete this;
		return;
	}

	TheCreature3d = creature->physical->Creature3d;
	TheCreature = creature;
#else
CameraModeCtrInteract::CameraModeCtrInteract(GCamera* camera, LH3DCreature* creature3d) : CameraMode(camera)
{
	if (camera->CantExitCurrentMode())
	{
		delete this;
		return;
	}

	TheCreature3d = creature3d;
#endif

	CameraMode* currentMode =
		this->camera->ModeCurrentIndex < 0 ? NULL : this->camera->modes[this->camera->ModeCurrentIndex];
	if (dynamic_cast<CameraModeCtrInteract*>(currentMode))
	{
		delete this;
		return;
	}

	this->camera->SwitchToViewMode(this);

	CreatureStatsDisplay::HandValue = 0.0f;
	CreatureStatsDisplay::Exhaustion = 0.0f;
	CreatureStatsDisplay::EnergyLoss = 0.0f;
	CreatureStatsDisplay::LifeLoss = 0.0f;
}

void CameraModeCtrInteract::Update()
{
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	if (TheCreature == NULL)
	{
		return;
	}
	if (GGame::g_game->MyPlayer()->creature.Get() == NULL ||
	    (TheCreature->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		TheCreature = NULL;
		return;
	}

#endif
	LHPoint target = TheCreature3d->GetPos();
	target.y += 0.5f * TheCreature3d->GetStandingHeight();

	LHPoint offset(0.0f, (15.0f - (TheCreature3d->GetStandingHeight() * 0.7f)), -30.0f);
	offset.ScaleToSize(1.5f * TheCreature3d->GetStandingHeight());

	LHMatrix rotation;
	rotation.SetRotationY(TheCreature3d->GetEventualHeading());
	rotation.TransformPoint(offset);
	offset.Add(target);

	camera->CameraHeadingZoomer.SetDestinationWithTime(target, 0.7f);
	camera->CameraOriginZoomer.SetDestinationWithTime(offset, 0.7f);
}
