#include "ZeroPointConstants.h"

#include "GameTimeConstants.h"

#include "HalfLifeConstants.h"

#include <string>

#include "PSysPCreator.h"

#include "Alignment.h"
#include "Chain.h"
#include "Game.h"
#include "GJBaseUtils.h"
#include "GJUtils.h"
#include "Particle3DAnim.h"
#include "Particle3DAnimWithCamera.h"
#include "Particle3DObj.h"
#include "Particle3DObjAnimTextured.h"
#include "Particle3DPnt.h"
#include "Particle3DSprite.h"
#include "ParticleChainJoint.h"
#include "ParticleCreator.h"
#include "ParticleLightMap.h"
#include "ParticlePlayerSymbol.h"
#include "Player.h"
#include "PSysAtomCore.h"
#include "PSysLightMaps.h"
#include "PSysManager.h"
#include "Rand.h"
#include "SpriteBank.h"
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DCamera.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DMist.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

GJVector<LH3DSprite*> SpriteBank::Pool;

void SpriteBank::Reset()
{
	for (long i = 0; i < Pool.GetSize(); i++)
	{
		if (Pool[i] != NULL)
		{
			Pool[i]->Release();
			Pool[i] = NULL;
		}
	}
	Pool.Clear();
}

LH3DSprite* SpriteBank::CreateSprite(bool32_t use_material)
{
	if (Pool.GetSize() != 0)
	{
		LH3DSprite* sprite;
		Pool.Pop(&sprite);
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

void SpriteBank::ReleaseSprite(LH3DSprite* sprite)
{
	if (Pool.GetSize() >= SPRITE_BANK_MAX_POOLED_SPRITES)
	{
		sprite->Release();
	}
	else
	{
		Pool.PushBack(sprite);
	}
}

void ParticleCreator::InitAtomColour(AtomCore* core)
{
	if (core == NULL)
	{
		return;
	}
	core->Colour = LH3DColor((uint8_t)ColorR, (uint8_t)ColorG, (uint8_t)ColorB, (uint8_t)ColorA);
	if (UsePlayerColor)
	{
		GPlayer* player = core->Collection->Manager->GetPlayer();
		if (player != NULL)
		{
			unsigned long colour = player->GetPlayerColour() | LH3D_COLOR_ALPHA_MASK;
			if (colour == LH3D_COLOR_BLACK)
			{
				colour = LH3D_COLOR_WHITE;
			}
			if (UsePlayerColorBlend != 1.0f)
			{
				long blend = (long)(UsePlayerColorBlend * 255.0f);
				colour = LH3DBlendColor(LH3D_COLOR_WHITE, colour, (uint8_t)blend);
			}
			core->Colour = GJUtils::ModulateColor(core->Colour.GetColor(), colour);
		}
	}
	core->Specular = (((SpecColorR << 8) | SpecColorG) << 8) | SpecColorB;
	float scale = InitialScale;
	core->BaseScale = scale;
}

RenderParticle* ParticlePointCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);
	return NEW(132) Particle3DPnt();
}

ParticleBaseMeshCreator::ParticleBaseMeshCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	MeshFileName = "";
	MeshEnum = MSH_INVALID;
	FaceCameraSprite = false;
	FaceCamera = false;
	HeightStretch = 1.0f;
	UseScriptHightlightPulse = false;
}

void ParticleCreator::PreLoadData() {}

ParticleMeshCreator::ParticleMeshCreator(PersistentOwner* owner) : ParticleBaseMeshCreator(owner)
{
	MaterialProps.Additive = false;
	MaterialProps.AlphaBlend = false;
	MaterialProps.cull = true;
	MaterialProps.ApplyToMesh = true;
	MaterialProps.Transparent = true;
	UseGlobalAlpha = false;
	Mesh = NULL;
	CastShadow = false;
	NeverClip = false;
	UseDynamicLighting = false;
	CastHumanShadow = false;
	DrawWithLandscapeColor = false;
	DrawCutByPlane = false;
}

ParticleMeshCreator::~ParticleMeshCreator()
{
	if (Mesh != NULL)
	{
		Mesh = NULL;
	}
}

void ParticleMeshCreator::PreLoadData()
{
	ForceMeshLoad();
}

void ParticleMeshCreator::ForceMeshLoad()
{
	if (MeshEnum != MSH_INVALID)
	{
		Mesh = LH3DMesh::GetPackedMesh(MeshEnum);
		if (MaterialProps.ApplyToMesh)
		{
			GJUtils::SetMaterialProperties(Mesh, MaterialProps);
		}
	}
	else
	{
		Mesh = GJUtils::GetSharedMesh(MeshFileName.c_str(), MaterialProps);
	}
}

LH3DObject* ParticleMeshCreator::CreateLH3DObject()
{
	LH3DObject* object = LH3DObject::Create(LH3DObject::STATIC);
	object->SetMesh(Mesh, NULL, NULL);
	object->SetDynamicLighting(UseDynamicLighting);
	object->SetCastDynamicShadow(CastShadow);
	object->SetShadowOnTexture(CastShadow);
	object->SetDisappear(!NeverClip);
	return object;
}

RenderParticle* ParticleMeshCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);
	Particle3DObj* particle = NEW(215) Particle3DObj();
	if (Mesh == NULL)
	{
		ForceMeshLoad();
	}
	if (Mesh != NULL)
	{
		particle->Object3D = CreateLH3DObject();
		particle->Creator = this;
		if (CastHumanShadow)
		{
			particle->Shadow = NEW(226) PSysShadow();
		}
		particle->DrawWithLandscapeColor = DrawWithLandscapeColor;
		particle->DrawCutByPlane = DrawCutByPlane;
	}
	return particle;
}

ParticleMeshCreatorAnimTextured::ParticleMeshCreatorAnimTextured(PersistentOwner* owner)
	: ParticleBaseMeshCreator(owner)
{
	MaterialProps.Additive = false;
	MaterialProps.AlphaBlend = false;
	MaterialProps.cull = true;
	MaterialProps.ApplyToMesh = true;
	MaterialProps.Transparent = true;
	UseGlobalAlpha = false;
	Mesh = NULL;
	CastShadow = false;
	SlideU = false;
	SlideV = false;
	RandomiseInitFrame = false;
	RandomiseFrameRate = false;
	InitialOffsetFrac = 0.0f;
	UseDynamicLighting = false;
	DrawMelted = false;
	DrawWithLandscapeColor = false;
	FrameRate = 1.0f;
	TextureHeight = PARTICLE_ANIM_DEFAULT_FRAME_SIZE;
	TextureWidth = PARTICLE_ANIM_DEFAULT_FRAME_SIZE;
	FrameRateMax = 10.0f;
	NumFrames = 1;
	StretchY = 1.0f;
}

ParticleMeshCreatorAnimTextured::~ParticleMeshCreatorAnimTextured()
{
	if (Mesh != NULL)
	{
		Mesh = NULL;
	}
}

void ParticleMeshCreatorAnimTextured::PreLoadData()
{
	ForceMeshLoad();
}

void ParticleMeshCreatorAnimTextured::ForceMeshLoad()
{
	if (MeshEnum != MSH_INVALID)
	{
		Mesh = LH3DMesh::GetPackedMesh(MeshEnum);
		if (MaterialProps.ApplyToMesh)
		{
			GJUtils::SetMaterialProperties(Mesh, MaterialProps);
		}
	}
	else
	{
		Mesh = GJUtils::GetSharedMesh(MeshFileName.c_str(), MaterialProps);
	}
}

LH3DObject* ParticleMeshCreatorAnimTextured::CreateLH3DObject()
{
	LH3DObject* object = LH3DObject::Create(DrawMelted ? LH3DObject::MORPHABLE : LH3DObject::STATIC);
	object->SetNeedTilling(true);
	object->SetMesh(Mesh, NULL, NULL);
	object->SetDynamicLighting(UseDynamicLighting);
	object->SetCastDynamicShadow(CastShadow);
	object->SetShadowOnTexture(CastShadow);
	object->SetDisappear(!NeverClip);
	return object;
}

RenderParticle* ParticleMeshCreatorAnimTextured::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);
	if (core == NULL)
	{
		return NULL;
	}
	Particle3DObjAnimTextured* particle = NEW(316) Particle3DObjAnimTextured();
	ForceMeshLoad();
	if (Mesh != NULL)
	{
		particle->Object3D = CreateLH3DObject();
		particle->Creator = this;
		if (UseGlobalAlpha)
		{
			particle->UseGlobalAlpha = UseGlobalAlpha;
		}
		float frameRate;
		if (RandomiseFrameRate)
		{
			frameRate = FrameRate;
			if (FrameRateMax != FrameRate)
			{
				frameRate += PSysManager::PSysFloatRand(FrameRateMax - FrameRate);
			}
		}
		else
		{
			frameRate = FrameRate;
		}
		PSysAnimInfo animInfo;
		long         numFrames;
		if (SlideU || SlideV)
		{
			animInfo.FrameRate = frameRate * (float)PARTICLE_SLIDE_FRAMES;
			numFrames = PARTICLE_SLIDE_FRAMES;
			particle->NumFrames = numFrames;
			if (InitialOffsetFrac != 0.0f)
			{
				core->SetFrame((long)boundf(0.0f, InitialOffsetFrac * (float)PARTICLE_SLIDE_FRAMES,
				                            (float)(PARTICLE_SLIDE_FRAMES - 1)));
			}
		}
		else
		{
			animInfo.FrameRate = frameRate;
			numFrames = NumFrames;
			particle->NumFrames = numFrames;
		}
		animInfo.FrameCount = numFrames;
		animInfo.Loop = PlayAnim;
		animInfo.LoopAnim = LoopAnim;
		if (RandomiseInitFrame)
		{
			core->SetFrame(PSysManager::PSysRand(numFrames));
		}
		particle->TextureHeight = TextureHeight;
		particle->TextureWidth = TextureWidth;
		particle->SlideU = SlideU;
		particle->SlideV = SlideV;
		particle->DrawWithLandscapeColor = DrawWithLandscapeColor;
		core->AnimInfo = animInfo;
		core->SetStretchHeight(StretchY);
	}
	return particle;
}

ParticleGJMeshCreator::ParticleGJMeshCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	MaterialProps.Additive = false;
	MaterialProps.AlphaBlend = false;
	MaterialProps.cull = true;
	MaterialProps.ApplyToMesh = true;
	MaterialProps.Transparent = true;
	Mesh = NULL;
	MeshFileName = "";
}

ParticleGJMeshCreator::~ParticleGJMeshCreator()
{
	if (Mesh != NULL)
	{
		Mesh = NULL;
	}
}

void ParticleGJMeshCreator::ForceMeshLoad()
{
	Mesh = GJUtils::GetSharedMesh(MeshFileName.c_str(), MaterialProps);
}

RenderParticle* ParticleGJMeshCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);
	RenderParticleGJMesh* particle = NEW(410) RenderParticleGJMesh();
	if (Mesh == NULL)
	{
		ForceMeshLoad();
	}
	if (Mesh != NULL)
	{
		particle->Mesh.CopyFromLH3DMesh(Mesh, false, true);
	}
	return particle;
}

ParticleAnimCreator::ParticleAnimCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	MaterialProps.Additive = false;
	MaterialProps.AlphaBlend = false;
	MaterialProps.cull = true;
	MaterialProps.ApplyToMesh = true;
	MaterialProps.Transparent = true;
	Mesh = Mesh1 = Mesh2 = NULL;
	Anim = NULL;
	MeshFileName = MeshFileName1 = MeshFileName2 = "";
	MeshEnum = MSH_INVALID;
	AnimEnum = ANM_INVALID;
	SpeedUpFactor = 1.0f;
	PlayAnim = false;
	RandomiseInitFrame = false;
	NeverClip = false;
	UseDynamicLighting = true;
	UseGlobalAlpha = true;
	FrameToStartBlend = 0.0f;
	FrameToEndBlend = PARTICLE_3D_ANIM_DEFAULT_FRAME_TO_END_BLEND;
	UseSuperSortedPolys = false;
}

ParticleAnimCreator::~ParticleAnimCreator()
{
	if (Mesh != NULL)
	{
		Mesh = NULL;
	}
	if (Mesh1 != NULL)
	{
		Mesh1 = NULL;
	}
	if (Mesh2 != NULL)
	{
		Mesh2 = NULL;
	}
	if (Anim != NULL)
	{
		Anim->Release();
		Anim = NULL;
	}
}

void ParticleAnimCreator::PreLoadData()
{
	ForceAnimLoad();
	ForceMeshLoad();
}

void ParticleAnimCreator::ForceAnimLoad()
{
	if (AnimEnum != ANM_INVALID)
	{
		Anim = LH3DAnim::GetPackedAnim(AnimEnum);
	}
	else
	{
		uint32_t length;
		if (LHFileLength(AnimFileName.c_str(), &length) == 0)
		{
			Anim = LH3DAnim::Load((char*)AnimFileName.c_str());
		}
	}
}

void ParticleAnimCreator::ForceMeshLoad()
{
	if (MeshEnum != MSH_INVALID)
	{
		Mesh = LH3DMesh::GetPackedMesh(MeshEnum);
		if (MaterialProps.ApplyToMesh)
		{
			GJUtils::SetMaterialProperties(Mesh, MaterialProps);
		}
	}
	else if (MeshFileName != "")
	{
		Mesh = GJUtils::LoadMeshFile(MeshFileName.c_str(), MaterialProps);
	}
	if (MeshFileName1 != "")
	{
		Mesh1 = GJUtils::GetSharedMesh(MeshFileName1.c_str(), MaterialProps);
	}
	if (MeshFileName2 != "")
	{
		Mesh2 = GJUtils::GetSharedMesh(MeshFileName2.c_str(), MaterialProps);
	}
}

LH3DObject* ParticleAnimCreator::CreateLH3DObject()
{
	if (Mesh == NULL)
	{
		ForceMeshLoad();
	}
	if (Anim == NULL)
	{
		ForceAnimLoad();
	}
	LH3DObject* object = LH3DObject::Create(LH3DObject::ANIMATED);
	object->SetMesh(Mesh, NULL, NULL);
	object->SetCurrentAnim(Anim);
	object->SetDynamicLighting(UseDynamicLighting);
	object->SetDisappear(!NeverClip);
	object->SetSuperSortedPolys(UseSuperSortedPolys);
	return object;
}

void ParticleAnimCreator::InitAnimParticle(Particle3DAnim* particle, AtomCore* core)
{
	if (Mesh == NULL)
	{
		ForceMeshLoad();
	}
	if (Anim == NULL)
	{
		ForceAnimLoad();
	}
	LH3DObject* object = CreateLH3DObject();
	particle->Object3D = object;
	particle->Creator = this;
	particle->FrameToStartBlend = FrameToStartBlend;
	particle->FrameToEndBlend = FrameToEndBlend;
	particle->UseGlobalAlpha = UseGlobalAlpha;
	if (core != NULL)
	{
		PSysAnimInfo animInfo;
		animInfo.Loop = PlayAnim;
		animInfo.FrameCount = PARTICLE_3D_ANIM_FRAMES_PER_CYCLE;
		animInfo.FrameRate =
			1000.0f / object->GetCurrentAnim()->Duration * SpeedUpFactor * (float)PARTICLE_3D_ANIM_FRAMES_PER_CYCLE;
		animInfo.LoopAnim = LoopAnim;
		core->AnimInfo = animInfo;
		if (RandomiseInitFrame)
		{
			core->SetFrame(PSysManager::PSysRand(PARTICLE_3D_ANIM_FRAMES_PER_CYCLE));
		}
	}
}

RenderParticle* ParticleAnimCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);
	Particle3DAnim* particle = NEW(589) Particle3DAnim();
	InitAnimParticle(particle, core);
	return particle;
}

ParticleAnimWithCameraCreator::ParticleAnimWithCameraCreator(PersistentOwner* owner) : ParticleAnimCreator(owner)
{
	Camera = NULL;
	PauseBeforePlay = PARTICLE_ANIM_CAMERA_DEFAULT_PAUSE;
}

ParticleAnimWithCameraCreator::~ParticleAnimWithCameraCreator()
{
	if (Camera != NULL)
	{
		Camera->Release();
	}
}

void ParticleAnimWithCameraCreator::PreLoadData()
{
	ParticleAnimCreator::PreLoadData();
	ForceCameraLoad();
}

void ParticleAnimWithCameraCreator::ForceCameraLoad()
{
	if (CameraFileName != "")
	{
		uint32_t length;
		LHFileLength(CameraFileName.c_str(), &length);
		if (length > 0)
		{
			void* data = LH3DMem::Alloc(length);
			LHLoadData((char*)CameraFileName.c_str(), data, length, NULL);
			Camera = LH3DCamera::Create(data);
			LH3DMem::Free(data);
		}
	}
}

LH3DObject* ParticleAnimWithCameraCreator::CreateLH3DObject()
{
	if (Camera == NULL)
	{
		ForceCameraLoad();
	}
	return ParticleAnimCreator::CreateLH3DObject();
}

RenderParticle* ParticleAnimWithCameraCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);
	Particle3DAnimWithCamera* particle = NEW(644) Particle3DAnimWithCamera();
	InitAnimParticle(particle, core);
	particle->Object3D = CreateLH3DObject();
	particle->CameraCreator = this;
	particle->PauseBeforePlay = PauseBeforePlay;
	return particle;
}

ParticleLightMapCreator::ParticleLightMapCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	TextureFileName = "";
	RandJitter = 0.0f;
	UseRandJitter = true;
	ShiftX = 0.0f;
	ShiftZ = 0.0f;
	NumFramesInUse = 1;
	NumFramesInFile = 1;
	Pitch = GJ_BITMAP_DEFAULT_WIDTH;
	FrameRate = 1.0f;
	PlayAnim = false;
}

ParticleLightMapCreator::~ParticleLightMapCreator() {}

RenderParticle* ParticleLightMapCreator::CreateParticle(AtomCore* core)
{
	return CreateParticleLightMap(core);
}

GJBitmap* ParticleLightMapCreator::GetBitmap()
{
	if (Bitmap.Data == NULL)
	{
		Bitmap.LoadBitmapFromFile((char*)TextureFileName.c_str(), Pitch, GJ_BITMAP_RGB_DEPTH, NumFramesInFile,
		                          NumFramesInUse);
		if (Bitmap.Data == NULL)
		{
			return NULL;
		}
	}
	return &Bitmap;
}

ParticleLightMap* ParticleLightMapCreator::CreateParticleLightMap(AtomCore* core)
{
	InitAtomColour(core);
	ParticleLightMap* particle = NEW(698) ParticleLightMap();
	particle->Creator = this;
	if (particle->LightMap.Bitmap == NULL)
	{
		particle->LightMap.Bitmap = GetBitmap();
	}
	particle->RandJitter = RandJitter;
	particle->UseRandJitter = UseRandJitter;
	particle->ShiftX = ShiftX;
	particle->ShiftZ = ShiftZ;
	if (core != NULL)
	{
		PSysAnimInfo animInfo;
		animInfo.FrameRate = FrameRate;
		animInfo.Loop = PlayAnim;
		animInfo.LoopAnim = LoopAnim;
		animInfo.FrameCount = NumFramesInUse;
		core->AnimInfo = animInfo;
	}
	return particle;
}

ParticleSpriteCreator::ParticleSpriteCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	MaterialProps.Additive = true;
	MaterialProps.AlphaBlend = false;
	MaterialProps.cull = true;
	MaterialProps.ApplyToMesh = true;
	MaterialProps.Transparent = true;
	UseLandscapeColor = false;
	FileOffset = 0;
	InitFrame = 0;
	Texture = NULL;
	Material = NULL;
	TextureFileName = "";
	FrameRate = 1.0f;
	StretchVertically = 1.0f;
	PlayAnim = false;
	RandomiseScale = false;
	RandomiseInitFrame = false;
	SetHorozontal = false;
	SetVertical = false;
	CentreAtBase = false;
	RandomiseFrameDirection = false;
	SpriteOriginX = SpriteOriginY = 0.0f;
	RandomiseAngleY = false;
	IgnoreRotation = false;
	NumFrames = 1;
	ScaleAlpha = LH3D_COLOR_OPAQUE;
	NumSpritesPerRow = LH3D_SPRITE_DEFAULT_FRAMES_PER_ROW;
}

ParticleSpriteCreator::~ParticleSpriteCreator() {}

RenderParticle* ParticleSpriteCreator::CreateParticle(AtomCore* core)
{
	return CreateParticle3DSprite(core);
}

void ParticleSpriteCreator::PreLoadData()
{
	ForceTextureLoad();
}

void ParticleSpriteCreator::ForceTextureLoad()
{
	if (Texture == NULL)
	{
		Texture = GJUtils::CreateSharedTexture(TextureFileName.c_str());
		Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ, Texture);
		GJUtils::SetMaterialProperties(Material, MaterialProps);
	}
}

LH3DSprite* ParticleSpriteCreator::CreateSprite()
{
	LH3DSprite* sprite = SpriteBank::CreateSprite(true);
	sprite->SetMaterial(Material);
	sprite->FramesPerRow = (uint8_t)NumSpritesPerRow;
	if (SetHorozontal)
	{
		sprite->Horizontal = true;
	}
	else if (SetVertical)
	{
		sprite->Horizontal = false;
	}
	float originX = SpriteOriginX;
	float originY = SpriteOriginY;
	sprite->OffsetX = originX * sprite->Size;
	sprite->OffsetY = sprite->Aspect * sprite->Size * originY;
	return sprite;
}

Particle3DSprite* ParticleSpriteCreator::CreateParticle3DSprite(AtomCore* core)
{
	InitAtomColour(core);
	Particle3DSprite* particle = NEW(816) Particle3DSprite();
	ForceTextureLoad();
	core->Specular = (((SpecColorR << 8) | SpecColorG) << 8) | SpecColorB;
	particle->Sprite = CreateSprite();
	particle->Creator = this;
	if (StretchVertically != 1.0f)
	{
		core->SetStretchHeight(StretchVertically);
		particle->StretchVertically = true;
	}
	particle->Alpha = (uint8_t)ScaleAlpha;
	particle->FrameOffset = (uint8_t)FileOffset;
	particle->CentreAtBase = CentreAtBase;
	particle->IgnoreRotation = IgnoreRotation;
	particle->UseLandscapeColor = UseLandscapeColor;
	if (core != NULL)
	{
		core->BaseScale = RandomiseScale ? (PSysManager::PSysFloatRand(0.7f) + 0.3f) * InitialScale : InitialScale;
		if (RandomiseInitFrame)
		{
			core->SetFrame(PSysManager::PSysRand(NumFrames));
		}
		else
		{
			core->SetFrame(InitFrame);
		}
		if (RandomiseAngleY)
		{
			core->SetAngleY(PSysManager::PSysFloatRand(TWO_PI));
		}
		PSysAnimInfo animInfo;
		animInfo.FrameRate = FrameRate;
		animInfo.FrameCount = (uint16_t)NumFrames;
		if (RandomiseFrameDirection && PSysManager::PSysRand(256) > 128)
		{
			animInfo.FrameRate *= -1.0f;
		}
		animInfo.Loop = PlayAnim;
		animInfo.LoopAnim = LoopAnim;
		core->AnimInfo = animInfo;
	}
	return particle;
}

ParticleSymbolSpriteCreator::ParticleSymbolSpriteCreator(PersistentOwner* owner) : ParticleCreator(owner) {}

ParticleSymbolSpriteCreator::~ParticleSymbolSpriteCreator() {}

RenderParticle* ParticleSymbolSpriteCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);
	GPlayer* player = NULL;
	if (core != NULL)
	{
		player = core->Collection->Manager->GetPlayer();
	}
	if (player == NULL)
	{
		player = GGame::g_game->GetNeutralPlayer();
	}
	return NEW(898) ParticlePlayerSymbol((uint8_t)player->GetPlayerNumber());
}

ParticleMistCreator::ParticleMistCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	RandomiseScale = false;
	TextureFileName = "";
	Ratio = 0.0f;
	NumFramesInUse = 1;
	NumFramesInFile = 1;
	IsShadowMap = true;
	LoadLightMap = true;
	Pitch = GJ_BITMAP_DEFAULT_WIDTH;
	InitialScaleMin = 1.0f;
	TakeRatioFromMatrix = false;
}

RenderParticle* ParticleMistCreator::CreateParticle(AtomCore* core)
{
	return CreateParticleMist(core);
}

GJBitmap* ParticleMistCreator::GetBitmap()
{
	if (Bitmap.Data == NULL && LoadLightMap)
	{
		uint8_t depth = IsShadowMap ? GJ_BITMAP_GREY_DEPTH : GJ_BITMAP_RGB_DEPTH;
		Bitmap.LoadBitmapFromFile((char*)TextureFileName.c_str(), Pitch, depth, NumFramesInFile, NumFramesInUse);
	}
	return &Bitmap;
}

LH3DMist* ParticleMistCreator::CreateLH3DMist()
{
	LH3DMist* mist = (LH3DMist*)LH3DObject::Create(LH3DObject::MIST);
	if (mist != NULL)
	{
		mist->SetColorSpecular(LH3D_COLOR_WHITE, 0);
		if (Ratio != 0.0f)
		{
			mist->Ratio = Ratio;
		}
		else
		{
			mist->Ratio = GRand::LocalFloatRand(2.5f) + 2.5f;
		}
		mist->Flags |= LH3D_MIST_FLAG_ANIMATED;
		mist->SetDynamicLighting(true);
	}
	return mist;
}

RenderParticleMist* ParticleMistCreator::CreateParticleMist(AtomCore* core)
{
	InitAtomColour(core);
	RenderParticleMist* particle = NEW(961) RenderParticleMist();
	particle->Mist = CreateLH3DMist();
	particle->Creator = this;
	particle->TakeRatioFromMatrix = TakeRatioFromMatrix;
	if (core != NULL)
	{
		float scale = RandomiseScale ? PSysManager::PSysFloatRand(InitialScaleMin, InitialScale) : InitialScale;
		particle->Ratio = InitialScale;
		core->BaseScale = scale;
		PSysAnimInfo animInfo;
		animInfo.FrameRate = 1.0f;
		animInfo.FrameCount = 1;
		animInfo.Loop = false;
		animInfo.LoopAnim = LoopAnim;
		core->AnimInfo = animInfo;
	}
	return particle;
}

ParticleChainCreator::ParticleChainCreator(PersistentOwner* owner) : ParticleBaseChainCreator(owner)
{
	MaterialProps.Additive = true;
	MaterialProps.AlphaBlend = false;
	MaterialProps.cull = true;
	MaterialProps.ApplyToMesh = true;
	MaterialProps.Transparent = true;
	Material = NULL;
	Texture = NULL;
	UseDynamicLighting = false;
	FileOffset = 0;
	FrameOfHead = 0;
	FrameOfTail = 0;
	FrameHeight = CHAIN_DEFAULT_FRAME_HEIGHT;
	FrameWidth = CHAIN_DEFAULT_FRAME_WIDTH;
	NumTexturesForWholeChain = PARTICLE_CHAIN_TEXTURE_PER_JOINT;
}

RenderParticle* ParticleBaseChainCreator::CreateParticle(AtomCore* core)
{
	return NULL;
}

ParticleBaseChainCreator* ParticleBaseChainCreator::IsParticleBaseChainCreator()
{
	return this;
}

ParticleChainCreator::~ParticleChainCreator() {}

void ParticleChainCreator::PreLoadData()
{
	ForceTextureLoad();
}

void ParticleChainCreator::ForceTextureLoad()
{
	if (Texture == NULL)
	{
		Texture = GJUtils::CreateSharedTexture(TextureFileName.c_str());
	}
	if (Material == NULL)
	{
		Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ, Texture);
		GJUtils::SetMaterialProperties(Material, MaterialProps);
		Material->Flags |= LH3DMaterial::FLAG_NEED_TILLING;
	}
}

LH3DMaterial* ParticleChainCreator::GetMaterial()
{
	if (Material == NULL)
	{
		ForceTextureLoad();
	}
	return Material;
}

Chain* ParticleChainCreator::CreateChain(long num_joints)
{
	if (Material == NULL)
	{
		ForceTextureLoad();
	}
	Chain* chain = NEW(1059) Chain((unsigned long)num_joints);
	chain->UseDynamicLighting = UseDynamicLighting;
	chain->FrameOfHead = FrameOfHead;
	chain->FrameOfTail = FrameOfTail;
	chain->FileOffset = FileOffset;
	chain->FrameHeight = FrameHeight;
	chain->FrameWidth = FrameWidth;
	chain->NumTexturesForWholeChain =
		NumTexturesForWholeChain == PARTICLE_CHAIN_TEXTURE_PER_JOINT ? num_joints - 1 : NumTexturesForWholeChain;
	chain->Creator = this;
	return chain;
}

RenderParticle* ParticleChainCreator::CreateChainParticle(AtomCore* core, Chain* chain, long index)
{
	if (chain == NULL)
	{
		return NULL;
	}
	InitAtomColour(core);
	return NEW(1076) ParticleChainJoint(chain, index);
}

ParticleGoodEvilCreator::ParticleGoodEvilCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	PCreatorEvil = NULL;
	PCreatorGood = NULL;
	AlignmentSwitch = -0.5f;
}

ParticleGoodEvilCreator::~ParticleGoodEvilCreator() {}

RenderParticle* ParticleGoodEvilCreator::CreateParticle(AtomCore* core)
{
	GPlayer* player = core->Collection->Manager->GetPlayer();
	if (player != NULL && player->GetAlignment()->GetValue() < AlignmentSwitch && PCreatorEvil != NULL)
	{
		return PCreatorEvil->CreateParticle(core);
	}
	return PCreatorGood->CreateParticle(core);
}

ParticleVolBlendMeshCreator::ParticleVolBlendMeshCreator(PersistentOwner* owner) : ParticleCreator(owner)
{
	MaterialProps.Additive = false;
	MaterialProps.AlphaBlend = false;
	MaterialProps.cull = true;
	MaterialProps.ApplyToMesh = true;
	MaterialProps.Transparent = true;
	Mesh1 = Mesh2 = NULL;
	MeshFileName1 = MeshFileName2 = "";
	FrameRate = 1.0f;
	PlayAnim = false;
	NumFrames = 1;
}

ParticleVolBlendMeshCreator::~ParticleVolBlendMeshCreator()
{
	if (Mesh1 != NULL)
	{
		Mesh1 = NULL;
	}
	if (Mesh2 != NULL)
	{
		Mesh2 = NULL;
	}
}

void ParticleVolBlendMeshCreator::ForceMeshLoad(std::string file_name, LH3DMesh** mesh)
{
	*mesh = GJUtils::GetSharedMesh(file_name.c_str(), MaterialProps);
}

RenderParticle* ParticleVolBlendMeshCreator::CreateParticle(AtomCore* core)
{
	InitAtomColour(core);
	RenderParticleVolBlendMesh* particle = NEW(1142) RenderParticleVolBlendMesh();
	if (Mesh1 == NULL)
	{
		ForceMeshLoad(MeshFileName1, &Mesh1);
	}
	if (Mesh2 == NULL)
	{
		ForceMeshLoad(MeshFileName2, &Mesh2);
	}
	if (Mesh1 != NULL && Mesh2 != NULL)
	{
		particle->Mesh1 = Mesh1;
		particle->Mesh2 = Mesh2;
		particle->BlendMesh = GJUtils::LoadMeshFile(MeshFileName1.c_str());
		GJUtils::SetMaterialProperties(particle->BlendMesh, MaterialProps);
		particle->Object3D = LH3DObject::Create(LH3DObject::STATIC);
		particle->Object3D->SetNeedTilling(true);
		particle->Object3D->SetAnimatedUV(0.0f, 0.0f);
		particle->Object3D->SetMesh(particle->BlendMesh, NULL, NULL);
		particle->Object3D->SetDynamicLighting(false);
		particle->NumFrames = NumFrames;
		PSysAnimInfo animInfo;
		animInfo.FrameRate = FrameRate;
		animInfo.Loop = PlayAnim;
		animInfo.LoopAnim = LoopAnim;
		animInfo.FrameCount = particle->NumFrames;
		core->AnimInfo = animInfo;
	}
	return particle;
}
