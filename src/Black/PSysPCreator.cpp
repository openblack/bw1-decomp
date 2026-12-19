#include "GameTimeConstants.h"
#include "PSysPCreator.h"

#include "ParticleCreator.h"
#include "ParticleLightMap.h"
#include "Particle3DSprite.h"
#include "Particle3DPnt.h"
#include "GJBaseUtils.h"
#include "SpriteBank.h"
#include <Lionhead/LH3DLib/development/LH3DSprite.h>

RenderParticle* ParticleLightMapCreator::CreateParticle(AtomCore* core)
{
	return CreateParticleLightMap(core);
}

RenderParticle* ParticleSpriteCreator::CreateParticle(AtomCore* core)
{
	return CreateParticle3DSprite(core);
}

RenderParticle* ParticleMistCreator::CreateParticle(AtomCore* core)
{
	return CreateParticleMist(core);
}

RenderParticle* ParticleBaseChainCreator::CreateParticle(AtomCore* core)
{
	return NULL;
}

// BW1W120 00d4ed60
static GJVector<LH3DSprite*> Pool;

LH3DSprite* SpriteBank::CreateSprite(bool32_t use_material)
{
	if (Pool.Size != 0)
	{
		LH3DSprite* sprite = Pool.Data[Pool.Size - 1];
		Pool.Size--;
		if (sprite != NULL)
		{
			sprite->SetToZero();
			if (use_material)
			{
				sprite->UseMaterial = true;
			}
		}
		return sprite;
	}
	return LH3DSprite::Create(1, use_material);
}

RenderParticle* ParticlePointCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);
	return NEW(132) Particle3DPnt();
}

void ParticleCreator::PreLoadData() {}

ParticleAnimWithCameraCreator::ParticleAnimWithCameraCreator(PersistentOwner* owner) : ParticleAnimCreator(owner)
{
	Camera = NULL;
	PauseBeforePlay = PARTICLE_ANIM_CAMERA_DEFAULT_PAUSE;
}
