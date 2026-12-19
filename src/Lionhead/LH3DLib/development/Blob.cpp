#include <Lionhead/LH3DLib/development/Blob.h>
#include <stdlib.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>
#include "Black/LiquidParticle.h"

LH3DSprite* LSprite;

LiquidParticleGroup* LiquidParticleGroup::first;
LiquidParticleGroup* LiquidParticleGroup::system;

void InitialiseLiquidParticles()
{
	LiquidParticleGroup::InitialiseLiquidParticles();
}

void UninitialiseLiquidParticles()
{
	LiquidParticleGroup::UninitialiseLiquidParticles();
}

void AddLiquidParticle(LHPoint& pos, LHPoint& velocity, unsigned long colour, float size, long type)
{
	LiquidParticleGroup::system->AddLiquidParticle(pos, velocity, colour, size, type);
}

void DrawLiquidParticles()
{
	for (LiquidParticleGroup* group = LiquidParticleGroup::first; group != NULL; group = group->next)
	{
		if (LH3DRender::g_started_frame)
		{
			LH3DRender::g_zsorter->NewZObject(group, (LH3DZSorter::DrawCallback)&LiquidParticleGroup::Draw,
			                                  LH3DTech::GetValueForZSorter(group->point), 0);
		}
	}
}

void LiquidParticleGroup::Draw()
{
	DrawLiquidParticles_();
	if (ParticleCount != 0 && sparkle_func != NULL)
	{
		sparkle_func(this, (unsigned long)iface);
	}
}

void UpdateLiquidParticles(float time)
{
	for (LiquidParticleGroup* group = LiquidParticleGroup::first; group != NULL; group = group->next)
	{
		group->UpdateLiquidParticles_(time);
	}
}

void LiquidParticleGroup::UninitialiseLiquidParticles()
{
	if (LSprite != NULL)
	{
		LSprite->Release();
	}
	LSprite = NULL;
	while (first != NULL)
	{
		delete first;
	}
}

void LiquidParticle::Initialise(LHPoint& pos, LHPoint& velocity, unsigned long colour, float size, long type)
{
	Position = pos;
	Velocity = velocity;
	Type = type;
	if (type == LIQUID_PARTICLE_TYPE_SPLATTER)
	{
		Variant = 0;
	}
	else
	{
		Variant = rand() % LIQUID_PARTICLE_VARIANT_COUNT;
	}
	Colour = colour;
	Age = 0.0f;
	Size = size;
}
