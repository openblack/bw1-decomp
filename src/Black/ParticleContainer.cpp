#include "ParticleContainer.h"
#include "SpotVisualInfo.h"
#include "Game.h"
#include "PSysInterface.h"
#include "Reaction.h"

GBaseInfo* GSpotVisualInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = 0;
	return NULL;
}

void GParticleContainer::DrawParticleContainers()
{
	for (GParticleContainer* container = GGame::g_game->GameLists.ParticleContainers.head; container != NULL;
	     container = container->next)
	{
		container->Draw();
	}
}

void GParticleContainer::SetToZero()
{
	ParticleSystem = NULL;
	DeferredDrawing = false;
	ParticleStrength = 1.0f;
	thing = NULL;
}

void GParticleContainer::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.ParticleContainers.Remove(this);
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	if (ParticleSystem != NULL)
	{
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
	GameThingWithPos::ToBeDeleted(delete_now);
}

void GParticleContainer::CloseDown()
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->CloseDown();
	}
}

void GParticleContainer::AddTarget(const LHPoint& target)
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->AddTarget(target);
	}
}

void GParticleContainer::AddTarget(GameThing* target)
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->AddTarget(target);
	}
}

void GParticleContainer::SetPlayer(GPlayer* player)
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->SetPlayer(player);
	}
}

void GParticleContainer::SetParticleStrength(float strength)
{
	ParticleStrength = strength;
}

void GParticleContainer::SetScale(float scale)
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->SetMagnitude(scale);
	}
}

GParticleContainer* GParticleContainer::CreateSpotVisualWithSpecifiedDuration(const MapCoords& pos,
                                                                              SPOT_VISUAL_TYPE type, float scale,
                                                                              long duration, GameThingWithPos* thing)
{
	if (type >= SPOT_VISUAL_TYPE_LAST)
	{
		return NULL;
	}
	return Create(pos, thing, &GSpotVisualInfo::Infos[type], scale, duration);
}
