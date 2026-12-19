#include "LH3DSmoke.h"

#include "LH3DBoundingBox.h"                 /* For struct LH3DBoundingBox */
#include "LH3DMem.h"                         /* For class LH3DMem */
#include "LH3DMesh.h"                        /* For class LH3DMesh */
#include "LH3DMist.h"                        /* For class LH3DMist */
#include "LH3DObject.h"                      /* For class LH3DObject */
#include "LH3DRender.h"                      /* For class LH3DRender */
#include "LH3DSprite.h"                      /* For struct LH3DSprite */
#include "LH3DTech.h"                        /* For class LH3DTech */
#include "LH3DZSorter.h"                     /* For class LH3DZSorter */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHFileLength, LHLoadData */
#include "LHRandom.h"                        /* For Random */

LHPoint g_wind_hand(1.0f, 0.0f, 0.0f);
LHPoint g_pos_hand(-10000.0f, 0.0f, 0.0f);
float   g_wind_hand_power;

LH3DMist* LH3DMist::g_first_mist;

static LH3DMesh* g_mist_mesh;

static char g_mist_path[] = LH3D_MIST_MESH_PATH;

void LH3DSmoke::Release()
{
	sprite->Release();
	LH3DMem::Free(this);
}

bool32_t LH3DMist::Close()
{
	if (g_mist_mesh != NULL)
	{
		g_mist_mesh->Release();
		g_mist_mesh = NULL;
	}
	return true;
}

LH3DMist::LH3DMist()
{
	if (g_mist_mesh == NULL)
	{
		uint32_t length;
		LHFileLength(g_mist_path, &length);
		void* buffer = LH3DMem::Alloc(length);
		LHLoadData(g_mist_path, buffer, length, NULL);
		g_mist_mesh = LH3DMesh::Create(buffer, true);
		LH3DMem::Free(buffer);
	}
	field_0x98 = 0;
	Flags = 0;
	AnimTime = (int)Random(0.0f, LH3D_MIST_ANIMATION_FRAMES) & (LH3D_MIST_ANIMATION_FRAMES - 1);
	Scale = 1.0f;
	Ratio = LH3D_MIST_DEFAULT_RATIO;
	Alpha = LH3D_MIST_DEFAULT_ALPHA;
	next = g_first_mist;
	g_first_mist = this;
	SetMesh(g_mist_mesh, NULL, NULL);
	specular = 0;
	color = LH3D_PACK_COLOR(LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX,
	                        LH3D_MIST_DEFAULT_ALPHA);
}

bool32_t LH3DObject::IsPreSetup()
{
	return HumanShadowed | SuperSortedPolys | FastBlending | Human | VisageId;
}

float LH3DObject::GetU()
{
	return u;
}

float LH3DObject::GetV()
{
	return v;
}

void LH3DObject::SetPosition(float x, float y, float z)
{
	matrix.Translation(LHPoint(x, y, z));
}

void LH3DObject::SetColorSpecular(unsigned long color, unsigned long specular)
{
	this->color = color;
	this->specular = specular;
}

void LH3DObject::SetWindowColor(unsigned long color)
{
	WindowColor = *(LH3DColor*)&color;
}

void LH3DObject::SetNeedSorting(bool32_t value)
{
	if (value)
		Flags1 |= LH3D_OBJECT_FLAGS1_NEED_SORTING;
	else
		Flags1 &= ~LH3D_OBJECT_FLAGS1_NEED_SORTING;
}

bool32_t LH3DObject::IsNeedSorting()
{
	return NeedSorting;
}

bool32_t LH3DObject::IsDynamicLighting()
{
	return DynamicLighting;
}

void LH3DObject::SetEnumFlag(bool32_t flag)
{
	if (flag)
		Flags1 |= LH3D_OBJECT_FLAGS1_ENUM_FLAG;
	else
		Flags1 &= ~LH3D_OBJECT_FLAGS1_ENUM_FLAG;
}

bool32_t LH3DObject::GetEnumFlag()
{
	return EnumFlag;
}

void LH3DObject::SetSpecialLight(bool32_t special_light)
{
	if (special_light)
		Flags2 |= LH3D_OBJECT_FLAGS2_SPECIAL_LIGHT;
	else
		Flags2 &= ~LH3D_OBJECT_FLAGS2_SPECIAL_LIGHT;
}

bool32_t LH3DObject::GetSpecialLight()
{
	return (Flags2 & LH3D_OBJECT_FLAGS2_SPECIAL_LIGHT) != 0;
}

void LH3DObject::SetDontDraw(bool32_t dont_draw)
{
	if (dont_draw)
		Flags2 |= LH3D_OBJECT_FLAGS2_DONT_DRAW;
	else
		Flags2 &= ~LH3D_OBJECT_FLAGS2_DONT_DRAW;
}

bool32_t LH3DObject::GetDontDraw()
{
	return (Flags2 & LH3D_OBJECT_FLAGS2_DONT_DRAW) != 0;
}

bool32_t LH3DObject::IsCastDynamicShadow()
{
	return CastDynamicShadow;
}

void LH3DObject::SetShadowOnTexture(bool32_t shadow_on_texture)
{
	if (shadow_on_texture)
		Flags1 |= LH3D_OBJECT_FLAGS1_SHADOW_ON_TEXTURE;
	else
		Flags1 &= ~LH3D_OBJECT_FLAGS1_SHADOW_ON_TEXTURE;
}

bool32_t LH3DObject::IsShadowOnTexture()
{
	return ShadowOnTexture;
}

void LH3DObject::SetShadowOnTextureChroma(bool32_t shadow_on_texture_chroma)
{
	if (shadow_on_texture_chroma)
		Flags1 |= LH3D_OBJECT_FLAGS1_SHADOW_ON_TEXTURE_CHROMA;
	else
		Flags1 &= ~LH3D_OBJECT_FLAGS1_SHADOW_ON_TEXTURE_CHROMA;
}

bool32_t LH3DObject::IsShadowOnTextureChroma()
{
	return ShadowOnTextureChroma;
}

bool32_t LH3DObject::IsDisappear()
{
	return Disappear;
}

bool32_t LH3DObject::IsNeedClipping()
{
	return NeedClipping || (Flags2 & LH3D_OBJECT_FLAGS2_NEED_CLIPPING);
}

bool32_t LH3DObject::IsHuman()
{
	return Human;
}

void LH3DObject::SetHuman()
{
	Human = true;
}

bool32_t LH3DObject::IsHumanShadowed()
{
	return HumanShadowed;
}

void LH3DObject::SetHumanShadowed(bool32_t human_shadowed)
{
	if (human_shadowed)
		Flags1 |= LH3D_OBJECT_FLAGS1_HUMAN_SHADOWED;
	else
		Flags1 &= ~LH3D_OBJECT_FLAGS1_HUMAN_SHADOWED;
}

bool32_t LH3DObject::IsGlowing()
{
	return Glowing;
}

bool32_t LH3DObject::IsSuperSortedPolys()
{
	return SuperSortedPolys;
}

bool32_t LH3DObject::IsFastBlending()
{
	return FastBlending;
}

bool32_t LH3DObject::IsNeedTilling()
{
	return NeedTilling;
}

void LH3DObject::SetAnimatedUV(bool32_t animated)
{
	if (animated)
		Flags1 |= LH3D_OBJECT_FLAGS1_ANIMATED_UV;
	else
		Flags1 &= ~LH3D_OBJECT_FLAGS1_ANIMATED_UV;
}

void LH3DObject::SetAnimatedUV(float u_speed, float v_speed)
{
	if (u_speed == 0.0f && v_speed == 0.0f)
	{
		SetAnimatedUV(false);
		u = v = 0.0f;
	}
	else
	{
		u = u_speed;
		v = v_speed;
		SetAnimatedUV(true);
	}
}

bool32_t LH3DObject::IsComplex()
{
	return false;
}

bool32_t LH3DObject::IsAnimated()
{
	return false;
}

bool32_t LH3DObject::IsHDO()
{
	return false;
}

long LH3DObject::GetLod()
{
	return Lod;
}

void LH3DObject::SetStatus(long status)
{
	Status = status;
}

long LH3DObject::GetStatus()
{
	return Status;
}

bool32_t LH3DObject::IsStaticMorphable() const
{
	return false;
}

bool32_t LH3DObject::IsTemple()
{
	return false;
}

inline LH3DStaticObject::~LH3DStaticObject()
{
	g_count_static_object--;
}

bool32_t LH3DMist::IsFootPrintOnTexture()
{
	return false;
}

bool32_t LH3DMist::DrawWithClipping()
{
	LH3DBoundingBox box;
	box.DiagonalLength = GetMesh()->BoundingBox.DiagonalLength * Scale * LH3D_MIST_BOUNDING_BOX_SCALE;
	box.centre.SetNull();
	if (!box.CheckRegionOnScreen(this))
	{
		return false;
	}
	Draw();
	return true;
}

void LH3DMist::AddDrawing()
{
	LH3DBoundingBox box;
	box.DiagonalLength = GetMesh()->BoundingBox.DiagonalLength * Scale * LH3D_MIST_BOUNDING_BOX_SCALE;
	box.centre.SetNull();
	if (box.CheckRegionOnScreen(this))
	{
		float dz = matrix._43 - LH3DTech::g_camera.pos.z;
		float dy = matrix._42 - LH3DTech::g_camera.pos.y;
		float dx = matrix._41 - LH3DTech::g_camera.pos.x;
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DObject::Draw,
		                                  dx * dx + dy * dy + dz * dz, 0);
	}
}

LH3DMist::~LH3DMist()
{
	LH3DMist* previous = NULL;
	for (LH3DMist* mist = g_first_mist; mist != this; mist = mist->next)
	{
		previous = mist;
	}
	if (previous != NULL)
	{
		previous->next = next;
	}
	else
	{
		g_first_mist = next;
	}
}

void LH3DMist::Release()
{
	delete this;
}
