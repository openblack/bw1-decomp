#ifndef BW1_DECOMP_PARTICLE_CREATOR_INCLUDED_H
#define BW1_DECOMP_PARTICLE_CREATOR_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */
#include <xstring>  /* For std::string */

#include <chlasm/AllMeshes.h> /* For enum MESH_LIST */
#include <re_common.h>        /* For bool32_t */

#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct MaterialProperties */

#include "GJBitmap.h"   /* For class GJBitmap */
#include "Persistent.h" /* For class Persistent */

// Forward Declares

class ParticleBaseChainCreator;
class Particle3DAnim;
class Particle3DSprite;
class RenderParticleMist;
class ParticleLightMap;
class AtomCore;
class Chain;
class FloatProvider;
struct LH3DAnim;
struct LH3DCamera;
struct LH3DMesh;
class LH3DObject;
class LH3DMist;
struct LH3DSprite;
struct LH3DTexture;
class PropertyList;
class RenderParticle;

#define PARTICLE_ANIM_CAMERA_DEFAULT_PAUSE 4.0f
#define PARTICLE_SLIDE_FRAMES              1000
#define PARTICLE_CHAIN_TEXTURE_PER_JOINT   -1

class ParticleCreator : public Persistent
{
public:
	ParticleCreator(PersistentOwner* owner) : Persistent(owner)
	{
		UsePlayerColor = false;
		UsePlayerColorBlend = 1.0f;
		LoopAnim = true;
		ColorA = ColorR = ColorG = ColorB = 255;
		SpecColorR = SpecColorG = SpecColorB = 0;
		InitialScale = 1.0f;
	}

	// Override methods

	// The destructor is implicit: the derived destructors call ~Persistent directly.
	// Its scalar deleting destructor is BW1W120 006a9400 (BW1M119 013e7f60).
	// BW1W120 006b34c0 BW1M119 01460880
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 purecall BW1M119 purecall
	virtual RenderParticle* CreateParticle(AtomCore* core) = 0;
	// BW1W120 006a88e0 BW1M119 013e5f30
	virtual void PreLoadData();
	// BW1W120 00670ae0 BW1M119 013e7e80
	virtual LH3DSprite* CreateSprite() { return NULL; }
	// BW1W120 00670af0 BW1M119 013e7e40
	virtual LH3DObject* CreateLH3DObject() { return NULL; }
	// BW1W120 00670b00 BW1M119 013e7e00
	virtual GJBitmap* GetBitmap() { return NULL; }
	// BW1W120 006a88f0 BW1M119 013e7f10
	virtual ParticleBaseChainCreator* IsParticleBaseChainCreator() { return NULL; }

	// BW1W120 006a85e0 BW1M119 inlined
	void InitAtomColour(AtomCore* core);

	bool  LoopAnim;
	bool  UsePlayerColor;
	float UsePlayerColorBlend;
	long  ColorA;
	long  ColorR;
	long  ColorG;
	long  ColorB;
	long  SpecColorR;
	long  SpecColorG;
	long  SpecColorB;
	float InitialScale;
};
static_assert(sizeof(ParticleCreator) == 0x34, "Data type is of wrong size");

class ParticleBaseMeshCreator : public ParticleCreator
{
public:
	// BW1W120 006a87c0 BW1M119 inlined
	ParticleBaseMeshCreator(PersistentOwner* owner);

	// Override methods

	// BW1W120 006b37a0 BW1M119 01460250
	virtual void DefineProperties(PropertyList* list);

	std::string MeshFileName;
	MESH_LIST   MeshEnum;
	float       HeightStretch;
	bool        FaceCameraSprite;
	bool        FaceCamera;
	bool        UseScriptHightlightPulse;
	uint8_t     field_0x4f;
};
static_assert(sizeof(ParticleBaseMeshCreator) == 0x50, "Data type is of wrong size");

class ParticleBaseChainCreator : public ParticleCreator
{
public:
	// BW1W120 inlined BW1M119 inlined
	ParticleBaseChainCreator(PersistentOwner* owner) : ParticleCreator(owner) {}

	// Override methods

	// BW1W120 006aa760 BW1M119 01448f50
	virtual RenderParticle* CreateParticle(AtomCore* core);
	// BW1W120 006aa770 BW1M119 01448fa0
	virtual ParticleBaseChainCreator* IsParticleBaseChainCreator();
	// BW1W120 purecall BW1M119 purecall
	virtual Chain* CreateChain(long index) = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual RenderParticle* CreateChainParticle(AtomCore* core, Chain* chain, long index) = 0;
};
static_assert(sizeof(ParticleBaseChainCreator) == 0x34, "Data type is of wrong size");

class ParticlePointCreator : public ParticleCreator
{
public:
	ParticlePointCreator(PersistentOwner* owner) : ParticleCreator(owner) {}

	// BW1W120 006b35c0 BW1M119 014606f0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a8770 BW1M119 0109cff0
	virtual RenderParticle* CreateParticle(AtomCore* core);
};
static_assert(sizeof(ParticlePointCreator) == 0x34, "Data type is of wrong size");

class ParticleVolBlendMeshCreator : public ParticleCreator
{
public:
	// BW1W120 006aaa50 BW1M119 01443810
	ParticleVolBlendMeshCreator(PersistentOwner* owner);

	// BW1W120 006b35d0 BW1M119 01460470
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006aad00 BW1M119 014432c0
	virtual RenderParticle* CreateParticle(AtomCore* core);
	// BW1W120 006aac10 BW1M119 01443720
	virtual ~ParticleVolBlendMeshCreator();

	// BW1W120 006aacb0 BW1M119 01443650
	void ForceMeshLoad(std::string file_name, LH3DMesh** mesh);

	LH3DMesh*          Mesh1;
	LH3DMesh*          Mesh2;
	std::string        MeshFileName1;
	std::string        MeshFileName2;
	MaterialProperties MaterialProps;
	bool               PlayAnim;
	uint8_t            field_0x62;
	uint8_t            field_0x63;
	float              FrameRate;
	long               NumFrames;
};
static_assert(sizeof(ParticleVolBlendMeshCreator) == 0x6c, "Data type is of wrong size");

class ParticleMeshCreator : public ParticleBaseMeshCreator
{
public:
	// BW1W120 006a8960 BW1M119 01448b50
	ParticleMeshCreator(PersistentOwner* owner);

	// BW1W120 006b38b0 BW1M119 0145ff90
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a8b00 BW1M119 01448580
	virtual RenderParticle* CreateParticle(AtomCore* core);
	// BW1W120 006a8a30 BW1M119 014489a0
	virtual void PreLoadData();
	// BW1W120 006a8aa0 BW1M119 01448890
	virtual LH3DObject* CreateLH3DObject();
	// BW1W120 006a89d0 BW1M119 01448a70
	virtual ~ParticleMeshCreator();

	// BW1W120 006a8a40 BW1M119 inlined
	void ForceMeshLoad();

	LH3DMesh*          Mesh;
	bool               CastShadow;
	MaterialProperties MaterialProps;
	bool               UseGlobalAlpha;
	bool               NeverClip;
	bool               UseDynamicLighting;
	bool               CastHumanShadow;
	bool               DrawWithLandscapeColor;
	bool               DrawCutByPlane;
	uint32_t           field_0x60;
};
static_assert(sizeof(ParticleMeshCreator) == 0x64, "Data type is of wrong size");

class ParticleMeshCreatorAnimTextured : public ParticleBaseMeshCreator
{
public:
	// BW1W120 006a8bb0 BW1M119 01448320
	ParticleMeshCreatorAnimTextured(PersistentOwner* owner);

	// BW1W120 006b3970 BW1M119 0145fbe0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a8da0 BW1M119 01447bd0
	virtual RenderParticle* CreateParticle(AtomCore* core);
	// BW1W120 006a8cb0 BW1M119 01448160
	virtual void PreLoadData();
	// BW1W120 006a8d20 BW1M119 01448020
	virtual LH3DObject* CreateLH3DObject();
	// BW1W120 006a8c50 BW1M119 01448240
	virtual ~ParticleMeshCreatorAnimTextured();

	// BW1W120 006a8cc0 BW1M119 inlined
	void ForceMeshLoad();

	LH3DMesh*          Mesh;
	bool               CastShadow;
	MaterialProperties MaterialProps;
	bool               UseGlobalAlpha;
	uint8_t            field_0x5b;
	uint8_t            field_0x5c;
	bool               NeverClip;
	bool               PlayAnim;
	bool               UseDynamicLighting;
	float              FrameRate;
	long               NumFrames;
	long               TextureHeight;
	long               TextureWidth;
	bool               SlideU;
	bool               SlideV;
	bool               RandomiseInitFrame;
	bool               RandomiseFrameRate;
	bool               DrawMelted;
	float              FrameRateMax;
	float              InitialOffsetFrac;
	float              StretchY;
	bool               DrawWithLandscapeColor;
	uint8_t            field_0x85;
	uint8_t            field_0x86;
	uint8_t            field_0x87;
};
static_assert(sizeof(ParticleMeshCreatorAnimTextured) == 0x88, "Data type is of wrong size");

class ParticleGJMeshCreator : public ParticleCreator
{
public:
	// BW1W120 006a8f50 BW1M119 01447aa0
	ParticleGJMeshCreator(PersistentOwner* owner);

	// BW1W120 006b3b10 BW1M119 0145f9f0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a9120 BW1M119 01447750
	virtual RenderParticle* CreateParticle(AtomCore* core);

	// BW1W120 006a9090 BW1M119 014479d0
	virtual ~ParticleGJMeshCreator();

	// BW1W120 006a90f0 BW1M119 inlined
	void ForceMeshLoad();

	LH3DMesh*          Mesh;
	std::string        MeshFileName;
	MaterialProperties MaterialProps;
};
static_assert(sizeof(ParticleGJMeshCreator) == 0x50, "Data type is of wrong size");

class ParticleMistCreator : public ParticleCreator
{
public:
	// BW1W120 006aa380 BW1M119 01444980
	ParticleMistCreator(PersistentOwner* owner);

	// BW1W120 006b3c00 BW1M119 0145f770
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006aa530 BW1M119 01444910
	virtual RenderParticle* CreateParticle(AtomCore* core);
	// BW1W120 006aa540 BW1M119 01444860
	virtual GJBitmap* GetBitmap();

	// BW1W120 006aa5a0 BW1M119 01444760
	LH3DMist* CreateLH3DMist();

	GJBitmap    Bitmap;
	long        Pitch;
	long        NumFramesInFile;
	long        NumFramesInUse;
	std::string TextureFileName;
	float       InitialScaleMin;
	float       Ratio;
	bool        RandomiseScale;
	bool        IsShadowMap;
	bool        LoadLightMap;
	bool        TakeRatioFromMatrix;
	// BW1W120 006aa610 BW1M119 01444450
	RenderParticleMist* CreateParticleMist(AtomCore* core);
};
static_assert(sizeof(ParticleMistCreator) == 0x7c, "Data type is of wrong size");

class ParticleAnimCreator : public ParticleCreator
{
public:
	// BW1W120 006a9180 BW1M119 01447580
	ParticleAnimCreator(PersistentOwner* owner);

	// BW1W120 006b3d70 BW1M119 0145f420
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a98c0 BW1M119 01446a20
	virtual RenderParticle* CreateParticle(AtomCore* core);
	// BW1W120 006a9550 BW1M119 01447240
	virtual void PreLoadData();
	// BW1W120 006a9760 BW1M119 01446f80
	virtual LH3DObject* CreateLH3DObject();

	// BW1W120 006a9440 BW1M119 01447450
	virtual ~ParticleAnimCreator();

	// BW1W120 006a9570 BW1M119 inlined
	void ForceAnimLoad();
	// BW1W120 006a95e0 BW1M119 inlined
	void ForceMeshLoad();
	// BW1W120 006a97f0 BW1M119 01446c70
	void InitAnimParticle(Particle3DAnim* particle, AtomCore* core);

	LH3DMesh*          Mesh;
	LH3DMesh*          Mesh1;
	LH3DMesh*          Mesh2;
	LH3DAnim*          Anim;
	float              SpeedUpFactor;
	MESH_LIST          MeshEnum;
	std::string        MeshFileName;
	std::string        MeshFileName1;
	std::string        MeshFileName2;
	ANIM_LIST          AnimEnum;
	std::string        AnimFileName;
	MaterialProperties MaterialProps;
	float              FrameToStartBlend;
	float              FrameToEndBlend;
	bool               UseSuperSortedPolys;
	bool               PlayAnim;
	bool               RandomiseInitFrame;
	bool               NeverClip;
	bool               UseDynamicLighting;
	bool               UseGlobalAlpha;
	uint8_t            field_0xa6;
	uint8_t            field_0xa7;
};
static_assert(sizeof(ParticleAnimCreator) == 0xa8, "Data type is of wrong size");

class ParticleGoodEvilCreator : public ParticleCreator
{
public:
	// BW1W120 006aa970 BW1M119 01443b20
	ParticleGoodEvilCreator(PersistentOwner* owner);

	// BW1W120 006b40c0 BW1M119 0145f1b0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006aaa00 BW1M119 01443990
	virtual RenderParticle* CreateParticle(AtomCore* core);

	// BW1W120 006aa9f0 BW1M119 01443a80
	virtual ~ParticleGoodEvilCreator();

	ParticleCreator* PCreatorEvil;
	ParticleCreator* PCreatorGood;
	float            AlignmentSwitch;
};
static_assert(sizeof(ParticleGoodEvilCreator) == 0x40, "Data type is of wrong size");

class ParticleAnimWithCameraCreator : public ParticleAnimCreator
{
public:
	// BW1W120 006a9920 BW1M119 01446970
	ParticleAnimWithCameraCreator(PersistentOwner* owner);

	// BW1W120 006b42a0 BW1M119 0145f0c0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a9b00 BW1M119 01445ff0
	virtual RenderParticle* CreateParticle(AtomCore* core);
	// BW1W120 006a9a00 BW1M119 014465f0
	virtual void PreLoadData();
	// BW1W120 006a9ae0 BW1M119 01446270
	virtual LH3DObject* CreateLH3DObject();

	// BW1W120 006a9990 BW1M119 014468b0
	virtual ~ParticleAnimWithCameraCreator();

	// BW1W120 006a9a20 BW1M119 inlined
	void ForceCameraLoad();

	LH3DCamera* Camera;
	std::string CameraFileName;
	float       PauseBeforePlay;
};
static_assert(sizeof(ParticleAnimWithCameraCreator) == 0xc0, "Data type is of wrong size");

class ParticleSpriteCreator : public ParticleCreator
{
public:
	// BW1W120 006a9e30 BW1M119 01445830
	ParticleSpriteCreator(PersistentOwner* owner);

	// BW1W120 006b4380 BW1M119 0145ed60
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006aa010 BW1M119 0101e980
	virtual RenderParticle* CreateParticle(AtomCore* core);
	// BW1W120 006aa020 BW1M119 01445690
	virtual void PreLoadData();
	// BW1W120 006aa070 BW1M119 0101d0b0
	virtual LH3DSprite* CreateSprite();

	// BW1W120 006a9fc0 BW1M119 01445770
	virtual ~ParticleSpriteCreator();

	// BW1W120 006aa030 BW1M119 inlined
	void ForceTextureLoad();

	LH3DTexture*       Texture;
	LH3DMaterial*      Material;
	std::string        TextureFileName;
	long               NumFrames;
	MaterialProperties MaterialProps;
	float              FrameRate;
	float              StretchVertically;
	float              SpriteOriginX;
	float              SpriteOriginY;
	long               NumSpritesPerRow;
	long               ScaleAlpha;
	long               InitFrame;
	long               FileOffset;
	bool               PlayAnim;
	bool               UseLandscapeColor;
	bool               RandomiseScale;
	bool               RandomiseInitFrame;
	bool               SetHorozontal;
	bool               SetVertical;
	bool               CentreAtBase;
	bool               RandomiseFrameDirection;
	bool               RandomiseAngleY;
	bool               IgnoreRotation;
	uint8_t            field_0x82;
	uint8_t            field_0x83;
	// BW1W120 006aa0d0 BW1M119 0101e9f0
	Particle3DSprite* CreateParticle3DSprite(AtomCore* core);
};
static_assert(sizeof(ParticleSpriteCreator) == 0x84, "Data type is of wrong size");

class ParticleSymbolSpriteCreator : public ParticleCreator
{
public:
	// BW1W120 006aa280 BW1M119 01444e60
	ParticleSymbolSpriteCreator(PersistentOwner* owner);

	// BW1W120 006b45d0 BW1M119 0145ebc0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006aa300 BW1M119 01444b00
	virtual RenderParticle* CreateParticle(AtomCore* core);
	// BW1W120 006aa2f0 BW1M119 01444db0
	virtual ~ParticleSymbolSpriteCreator();
};
static_assert(sizeof(ParticleSymbolSpriteCreator) == 0x34, "Data type is of wrong size");

class ParticleLightMapCreator : public ParticleCreator
{
public:
	// BW1W120 006a9b60 BW1M119 01445e70
	ParticleLightMapCreator(PersistentOwner* owner);

	// BW1W120 006b45e0 BW1M119 0145e930
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a9d30 BW1M119 01445d40
	virtual RenderParticle* CreateParticle(AtomCore* core);
	// BW1W120 006a9d40 BW1M119 01445c90
	virtual GJBitmap* GetBitmap();
	// BW1W120 006a9cd0 BW1M119 01445db0
	virtual ~ParticleLightMapCreator();

	GJBitmap    Bitmap;
	std::string TextureFileName;
	long        Pitch;
	long        NumFramesInFile;
	long        NumFramesInUse;
	float       RandJitter;
	bool        UseRandJitter;
	uint8_t     field_0x75;
	uint8_t     field_0x76;
	uint8_t     field_0x77;
	float       FrameRate;
	bool        PlayAnim;
	uint8_t     field_0x7d;
	uint8_t     field_0x7e;
	uint8_t     field_0x7f;
	float       ShiftX;
	float       ShiftZ;
	// BW1W120 006a9d80 BW1M119 014459d0
	ParticleLightMap* CreateParticleLightMap(AtomCore* core);
};
static_assert(sizeof(ParticleLightMapCreator) == 0x88, "Data type is of wrong size");

class ParticleChainCreator : public ParticleBaseChainCreator
{
public:
	// BW1W120 006aa6c0 BW1M119 01444260
	ParticleChainCreator(PersistentOwner* owner);

	// BW1W120 006b4760 BW1M119 0145e6a0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006aa7f0 BW1M119 014440e0
	virtual void PreLoadData();
	// BW1W120 006aa880 BW1M119 01443e90
	virtual Chain* CreateChain(long index);
	// BW1W120 006aa900 BW1M119 01443c00
	virtual RenderParticle* CreateChainParticle(AtomCore* core, Chain* chain, long index);

	// BW1W120 006aa860 BW1M119 01444010
	LH3DMaterial* GetMaterial();

	// BW1W120 006aa7a0 BW1M119 014441a0
	virtual ~ParticleChainCreator();

	// BW1W120 006aa800 BW1M119 inlined
	void ForceTextureLoad();

	LH3DTexture*       Texture;
	LH3DMaterial*      Material;
	std::string        TextureFileName;
	MaterialProperties MaterialProps;
	bool               UseDynamicLighting;
	uint8_t            field_0x52;
	uint8_t            field_0x53;
	long               FileOffset;
	long               FrameOfHead;
	long               FrameOfTail;
	long               FrameHeight;
	long               FrameWidth;
	long               NumTexturesForWholeChain;
};
static_assert(sizeof(ParticleChainCreator) == 0x6c, "Data type is of wrong size");

#endif /* BW1_DECOMP_PARTICLE_CREATOR_INCLUDED_H */
