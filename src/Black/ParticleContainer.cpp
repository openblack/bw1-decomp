#include "ParticleContainer.h"
#include "SpotVisualInfo.h"
#include "Game.h"
#include "PSysInterface.h"
#include "Reaction.h"
#include "GameOSFile.h"

GSpotVisualInfo GSpotVisualInfo::Infos[SPOT_VISUAL_TYPE_LAST];

GBaseInfo* GSpotVisualInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = 0;
	return NULL;
}

void GParticleContainer::ProcessParticleContainers()
{
	GParticleContainer* next;
	for (GParticleContainer* container = GGame::g_game->GameLists.ParticleContainers.head; container != NULL;
	     container = next)
	{
		next = container->next;
		if (container->IsAvailable() == true && container->Process() == PSysInterface::PROCESS_FINISHED)
		{
			container->ToBeDeleted(false);
		}
	}
}

void GParticleContainer::DrawParticleContainers()
{
	for (GParticleContainer* container = GGame::g_game->GameLists.ParticleContainers.head; container != NULL;
	     container = container->next)
	{
		container->Draw();
	}
}

GParticleContainer::GParticleContainer(const MapCoords& coords, GameThingWithPos* thing, const GSpotVisualInfo* info,
                                       float scale)
	: GameThingWithPos(coords)
{
	SetToZero();
	this->thing = thing;
	GGame::g_game->GameLists.ParticleContainers.AddToFirst(this);
	if (info->Reaction != NUM_REACTION_FUNCTIONS)
	{
		GPlayer* player = thing != NULL ? thing->GetPlayer() : NULL;
		Reaction::CreateReaction(this, (uint8_t)info->Reaction, player, false);
	}
	DeferredDrawing = info->DeferredDrawing == true;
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

void GParticleContainer::Draw()
{
	if (ParticleSystem == NULL)
	{
		return;
	}
	if (DeferredDrawing)
	{
		ParticleSystem->AddDrawing(GGame::g_game->TurnFraction, *ParticleSystem->GetOrigin());
	}
	else
	{
		ParticleSystem->Draw(true);
	}
}

uint32_t GParticleContainer::Process()
{
	if (thing.Get() != NULL && !thing->IsAvailable())
	{
		thing = NULL;
		CloseDown();
	}
	if (TurnsRemaining >= 0 && --TurnsRemaining <= 0)
	{
		CloseDown();
	}
	if (ParticleSystem != NULL)
	{
		PSysProcessInfo info;
		info.Strength = ParticleStrength;
		ParticleSystem->SetOrigin(Pos.GetLHPoint());
		return ParticleSystem->Process(info);
	}
	return PSysInterface::PROCESS_FINISHED;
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

bool32_t GParticleContainer::Init(const MapCoords& coords, PARTICLE_TYPE type, float scale, long duration)
{
	LHPoint position;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, position);
	LHPoint velocity(0.0f, 0.0f, 0.0f);
	Pos = coords;
	TurnsRemaining = duration;
	ParticleSystem = PSysInterface::Create(NULL, type, position, velocity, scale, PSysInterface::NET_GAME_TYPE_GAME);
	return ParticleSystem != NULL;
}

GParticleContainer* GParticleContainer::Create(const MapCoords& coords, GameThingWithPos* thing,
                                               const GSpotVisualInfo* info, float scale, long duration)
{
	PARTICLE_TYPE       type = info->ParticleType;
	GParticleContainer* container = NULL;
	if (type != PARTICLE_TYPE_NONE)
	{
		container = NEW(225) GParticleContainer(coords, thing, info, scale);
		if (container != NULL)
		{
			if (container->Init(coords, type, scale, duration) != true)
			{
				container->ToBeDeleted(false);
				container = NULL;
			}
			else if (thing != NULL && info->AddsTarget)
			{
				container->AddTarget(thing);
			}
		}
	}
	return container;
}

GParticleContainer* GParticleContainer::CreateSpotVisual(const MapCoords& pos, SPOT_VISUAL_TYPE type, float scale,
                                                         GameThingWithPos* thing)
{
	const GSpotVisualInfo* info = &GSpotVisualInfo::Infos[type];
	if (type >= SPOT_VISUAL_TYPE_LAST)
	{
		return NULL;
	}
	return Create(pos, thing, info, scale, info->DefaultDuration);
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

bool32_t GParticleContainer::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(DeferredDrawing);
		file.WritePtr(thing.Get());
		file.WriteSafe((PSysBase*&)ParticleSystem);
		file.WriteIt(TurnsRemaining);
		file.WriteIt(ParticleStrength);
		return true;
	}
	return false;
}

bool32_t GParticleContainer::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(DeferredDrawing);
		file.ReadPtr((GameThing**)&thing);
		file.ReadSafe((PSysBase*&)ParticleSystem);
		file.ReadIt(TurnsRemaining);
		file.ReadIt(ParticleStrength);
		return true;
	}
	return false;
}
