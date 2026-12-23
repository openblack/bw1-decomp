#include "LH3DSmoke.h"

#include "LH3DBoundingBox.h"                 /* For struct LH3DBoundingBox */
#include "LH3DIsland.h"                      /* For class LH3DIsland */
#include "LH3DMath.h"                        /* For InverseSquareRoot */
#include "LH3DMem.h"                         /* For class LH3DMem */
#include "LH3DMesh.h"                        /* For class LH3DMesh */
#include "LH3DMist.h"                        /* For class LH3DMist */
#include "LH3DObject.h"                      /* For class LH3DObject */
#include "LH3DPrimitive.h"                   /* For class LH3DPrimitive */
#include "LH3DRender.h"                      /* For class LH3DRender */
#include "LH3DSprite.h"                      /* For struct LH3DSprite */
#include "LH3DTech.h"                        /* For class LH3DTech */
#include "LH3DZSorter.h"                     /* For class LH3DZSorter */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHFileLength, LHLoadData */
#include "LHRandom.h"                        /* For Random */
#include <math.h>                            /* For fabsf */
#include <string.h>                          /* For memcpy, memset */

#define LH3D_SMOKE_PUFF_LIFETIME    900
#define LH3D_SMOKE_APPEAR_AGE       100
#define LH3D_SMOKE_FADE_AGE         225
#define LH3D_SMOKE_ALPHA            79
#define LH3D_SMOKE_FRAMES_PER_CYCLE 45
#define LH3D_SMOKE_HAND_RADIUS_SQ   225.0f
#define LH3D_SMOKE_MAX_FRAME_TIME   100.0f
#define LH3D_MIST_CYCLE_TIME        900
#define LH3D_MIST_MIN_LIGHT         210

// Inliner IL size: 92
// BW1W120 inlined BW1M119 inlined
inline float GetDistanceSq(const LHPoint& from, const LHPoint& to);

// BW1W120 00e9a124 BW1M119 012d35e8 (LHCombined Release)
float g_wind_hand_power;

// BW1W120 00e9a120 BW1M119 012d3604 (LHCombined Release)
LH3DMist* LH3DMist::g_first_mist;

// BW1W120 00e9a11c BW1M119 012d3608 (LHCombined Release)
LH3DMesh* LH3DMist::g_mesh_mist;

// BW1W120 00e9a110 BW1M119 012d35f8 (LHCombined Release)
LHPoint g_wind_hand(1.0f, 0.0f, 0.0f);
// BW1W120 00e9a100 BW1M119 012d35ec (LHCombined Release)
LHPoint g_pos_hand(-10000.0f, 0.0f, 0.0f);

void LH3DSmoke::SetAllInvisible()
{
	for (int i = 0; i < LH3D_SMOKE_PUFF_COUNT; i++)
	{
		Invisible[i] = true;
	}
}

LH3DSmoke* LH3DSmoke::Create(const LHPoint* position)
{
	LHPoint start;
	if (position != NULL)
	{
		start.Set(position);
	}
	else
	{
		start.SetNull();
	}

	LH3DSmoke* smoke = (LH3DSmoke*)LH3DMem::Alloc(sizeof(LH3DSmoke));
	if (smoke != NULL)
	{
		memset(smoke, 0, sizeof(LH3DSmoke));
	}
	smoke->color = LH3DColor(LH3D_COLOR_RGB_MASK);
	smoke->sprite = LH3DSprite::Create(LH3D_SMOKE_PUFF_COUNT, false);
	smoke->pos.Set(start.x, start.y, start.z);
	smoke->offset.Set(0.0f, 1.0f, 0.0f);
	smoke->Scale = 1.0f;
	for (int i = 0; i < LH3D_SMOKE_PUFF_COUNT; i++)
	{
		smoke->sprite[i].pos.Set(0.0f, i * 0.5f, 0.0f);
		smoke->sprite[i].pos += start;
		smoke->sprite[i].SetFrame(0);
		smoke->Invisible[i] = true;
		smoke->Age[i] = (int)(i * (float)LH3D_SMOKE_PUFF_LIFETIME / LH3D_SMOKE_PUFF_COUNT);
		smoke->Angle[i] = Random(0.0f, PI_F);
		smoke->SpinsForward[i] = (int)Random(1.0f, 100.0f) & 1;
		smoke->Velocity[i].Set(0.0f, 0.0f, 0.0f);
	}
	smoke->State = LH3D_SMOKE_STATE_EMITTING;
	smoke->SetMaterial(g_smoke_mat);
	return smoke;
}

void LH3DSmoke::Release()
{
	sprite->Release();
	LH3DMem::Free(this);
}

void LH3DSmoke::AddDrawing()
{
	if (State != LH3D_SMOKE_STATE_FINISHED)
	{
		float z = pos.z;
		float y = pos.y;
		float x = pos.x;
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DSmoke::Draw,
		                                  (((x - LH3DTech::g_camera.pos.x) * (x - LH3DTech::g_camera.pos.x)) +
		                                   ((y - LH3DTech::g_camera.pos.y) * (y - LH3DTech::g_camera.pos.y)) +
		                                   ((z - LH3DTech::g_camera.pos.z) * (z - LH3DTech::g_camera.pos.z))),
		                                  0);
	}
}

inline float GetDistanceSq(const LHPoint& from, const LHPoint& to)
{
	return (from.x - to.x) * (from.x - to.x) + (from.y - to.y) * (from.y - to.y) + (from.z - to.z) * (from.z - to.z);
}

void LH3DSmoke::Draw()
{
	LHPoint wind;
	if (IgnoreWind)
	{
		wind.SetNull();
	}
	else
	{
		if (GetDistanceSq(g_pos_hand, pos) < LH3D_SMOKE_HAND_RADIUS_SQ)
		{
			if (g_wind_hand_power > 1.0f)
			{
				wind.Set(g_wind_hand);
			}
			else
			{
				wind.Set(Random(-3.0f, 3.0f), 0.0f, Random(-3.0f, 3.0f));
			}
		}
		else
		{
			wind.Set(Random(-3.0f, 3.0f), 0.0f, Random(-3.0f, 3.0f));
		}
	}
	if (Turbulent)
	{
		wind.y -= 3.0f;
	}

	int   drawn = 0;
	bool  fading = State == LH3D_SMOKE_STATE_FADING;
	float elapsed = LH3DTech::GetGameTimeInc() / 1000.0f;
	if (elapsed > LH3D_SMOKE_MAX_FRAME_TIME)
	{
		elapsed = LH3D_SMOKE_MAX_FRAME_TIME;
	}
	float spin = elapsed * 0.765f;
	float step = elapsed * 255.0f;

	LH3DRender::SetMaterial(material, 0);

	for (int i = 0; i < LH3D_SMOKE_PUFF_COUNT; i++)
	{
		LH3DSprite* puff = &sprite[i];
		Age[i] += (int)step;
		if (SpinsForward[i])
		{
			Angle[i] += spin;
		}
		else
		{
			Angle[i] -= spin;
		}
		if (Age[i] > LH3D_SMOKE_PUFF_LIFETIME)
		{
			puff->pos.Set(pos);
			if (Age[i] > LH3D_SMOKE_PUFF_LIFETIME)
			{
				Age[i] %= LH3D_SMOKE_PUFF_LIFETIME;
			}
			Invisible[i] = fading;
			if (Turbulent)
			{
				Velocity[i].Set(Random(-4.0f, 4.0f), Random(3.0f, 4.0f), Random(-4.0f, 4.0f));
			}
			else
			{
				Velocity[i].Set(0.0f, 0.0f, 0.0f);
			}
			float   age = Age[i] * (1.0f / 255.0f);
			LHPoint velocity = Velocity[i];
			LHPoint delta = wind;
			delta *= age * 1.5f;
			velocity += delta;
			LHPoint position = puff->pos;
			delta.Set(Velocity[i]);
			delta += velocity;
			delta *= age * 0.5f;
			position += delta;
			Velocity[i].Set(velocity);
			puff->pos.Set(position);
			LHPoint rise = offset;
			rise *= age * 2.55f;
			puff->pos += rise;
		}
		else
		{
			LHPoint velocity = Velocity[i];
			LHPoint delta = wind;
			delta *= elapsed * 1.5f;
			velocity += delta;
			LHPoint position = puff->pos;
			delta.Set(Velocity[i]);
			delta += velocity;
			delta *= elapsed * 0.5f;
			position += delta;
			Velocity[i].Set(velocity);
			puff->pos.Set(position);
			LHPoint rise = offset;
			rise *= elapsed * 2.55f;
			puff->pos += rise;
		}

		puff->SetOffset((long)(float)(Age[i] * LH3D_SMOKE_FRAMES_PER_CYCLE / LH3D_SMOKE_PUFF_LIFETIME) & 0xf);
		puff->SetSize(GetScale(Age[i]));

		unsigned long colour;
		if (Age[i] > LH3D_SMOKE_FADE_AGE)
		{
			colour = ((LH3D_SMOKE_ALPHA - (Age[i] - LH3D_SMOKE_FADE_AGE) * LH3D_SMOKE_ALPHA /
			                                  (LH3D_SMOKE_PUFF_LIFETIME - LH3D_SMOKE_FADE_AGE))
			          << 24) |
			         color.GetColor();
		}
		else if (Turbulent && Age[i] < LH3D_SMOKE_APPEAR_AGE)
		{
			colour = ((Age[i] * LH3D_SMOKE_ALPHA / LH3D_SMOKE_APPEAR_AGE) << 24) | color.GetColor();
		}
		else
		{
			colour = (LH3D_SMOKE_ALPHA << 24) | color.GetColor();
		}
		puff->colour = LH3DColor(colour);
		puff->SetRotation(Angle[i]);
		if (!Invisible[i])
		{
			drawn++;
			puff->Draw();
		}
	}
	if (State == LH3D_SMOKE_STATE_FADING && drawn == 0)
	{
		State = LH3D_SMOKE_STATE_FINISHED;
	}
}

bool32_t LH3DMist::Close()
{
	if (g_mesh_mist != NULL)
	{
		g_mesh_mist->Release();
		g_mesh_mist = NULL;
	}
	return true;
}

LH3DMist::LH3DMist()
{
	if (g_mesh_mist == NULL)
	{
		uint32_t length;
		LHFileLength(LH3D_MIST_MESH_PATH, &length);
		void* buffer = LH3DMem::Alloc(length);
		LHLoadData(LH3D_MIST_MESH_PATH, buffer, length, NULL);
		g_mesh_mist = LH3DMesh::Create(buffer, true);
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
	SetMesh(g_mesh_mist, NULL, NULL);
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

void LH3DObject::SetNoSnow(bool32_t no_snow)
{
	Flags2 = (Flags2 & ~LH3D_OBJECT_FLAGS2_NOT_AFFECTED_BY_SNOW) | (no_snow & 1) << 5;
}

bool32_t LH3DObject::IsNoSnow()
{
	return (Flags2 & LH3D_OBJECT_FLAGS2_NOT_AFFECTED_BY_SNOW) != 0;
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

void LH3DObject::SetSnowlevel(int level)
{
	SnowLevel = level;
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

int LH3DObject::GetVisageId()
{
	return VisageId;
}

void LH3DObject::SetVisage(long visage_id)
{
	VisageId = visage_id;
}

bool32_t LH3DObject::IsHuman()
{
	return Human;
}

void LH3DObject::SetHuman()
{
	Human = true;
}

bool32_t LH3DObject::IsInBuild()
{
	return InBuild;
}

void LH3DObject::SetInBuild(bool32_t in_build)
{
	if (in_build)
	{
		InBuild = true;
	}
	else
	{
		InBuild = false;
	}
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

void LH3DObject::SetIsGlowing(bool32_t is_glowing)
{
	if (is_glowing)
	{
		Glowing = true;
	}
	else
	{
		Glowing = false;
	}
}

bool32_t LH3DObject::IsSuperSortedPolys()
{
	return SuperSortedPolys;
}

void LH3DObject::SetSuperSortedPolys(bool32_t super_sorted_polys)
{
	if (super_sorted_polys)
	{
		SuperSortedPolys = true;
	}
	else
	{
		SuperSortedPolys = false;
	}
}

bool32_t LH3DObject::IsFastBlending()
{
	return FastBlending;
}

void LH3DObject::SetFastBlending(float blend, LH3DMesh* mesh1, LH3DMesh* mesh2)
{
	CLAMP(blend, 0.0f, 1.0f);
	GetMesh()->Blend(mesh1, mesh2, blend, false);
	Alpha = (uint8_t)(blend * 255.0f);
	FastBlendingMesh = mesh2;
	if (blend * 255.0f != 0.0f)
	{
		FastBlending = true;
	}
}

void LH3DObject::SetNeedTilling(bool32_t need_tilling)
{
	if (need_tilling)
	{
		NeedTilling = true;
	}
	else
	{
		NeedTilling = false;
	}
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

bool32_t LH3DObject::IsAnimatedUV()
{
	return AnimatedUV;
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

void LH3DObject::SetHDO() {}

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

bool32_t LH3DObject::IsMorphWithLand()
{
	return false;
}

bool32_t LH3DObject::IsStaticMorphable() const
{
	return false;
}

bool32_t LH3DObject::IsTemple()
{
	return false;
}

bool32_t LH3DObject::IsChangedSize()
{
	return false;
}

void LH3DObject::SetTempleLife(float life) {}

LH3DMesh* LH3DObject::GetTempleEntrance()
{
	return NULL;
}

bool32_t LH3DObject::ProcessAlignement()
{
	return false;
}

void LH3DObject::SetStage(float stage) {}

long LH3DObject::GetStage(float scale)
{
	return 0x7f;
}

float LH3DObject::GetStage()
{
	return 0.5f;
}

void LH3DObject::SetNasty(float nasty) {}

float LH3DObject::GetNasty()
{
	return 0.5f;
}

void LH3DObject::InitTemple(LHPoint* point, float percent_built) {}

void LH3DObject::SetPaper(bool32_t paper) {}

bool32_t LH3DObject::IsPaper()
{
	return false;
}

void LH3DObject::DrawPartialyBuilt(float built) {}

void LH3DObject::DrawSpecialLight(float time, unsigned long special_color) {}

void LH3DObject::DrawExtraMetric() {}

void LH3DObject::DrawTextureShadow32x32(SubCollideDataRender* collide, SRTextured* rasterizer, TShadowInfo* shadow) {}

bool32_t LH3DObject::GetExtraPos(long index, LHMatrix* matrix)
{
	return false;
}

bool32_t LH3DObject::GetNewEP(long index, long type, LHMatrix* matrix)
{
	return false;
}

long LH3DObject::HowManyNewEp(long type)
{
	return 0;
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

void LH3DMist::Draw()
{
	LH3DRender::SetMaterial(g_smoke_mat, 0);
	LH3DMaterial::g_b_force_double_sided = true;
	LH3DRender::g_b_do_update_material = false;
	SetNeedClipping(true);
	memcpy(&matrix, &LH3DTech::g_mist, 9 * sizeof(float));
	matrix.GetPos().Set(matrix.GetPos());
	if (Flags & LH3D_MIST_FLAG_ANIMATED)
	{
		AnimTime += (int)(LH3DTech::GetGameTimeInc() / 1000.0f * 255.0f);
		if (AnimTime > LH3D_MIST_CYCLE_TIME)
		{
			AnimTime %= LH3D_MIST_CYCLE_TIME;
		}
		unsigned long frame = (long)(float)(AnimTime * LH3D_SMOKE_FRAMES_PER_CYCLE / LH3D_MIST_CYCLE_TIME) &
		                      (LH3D_MIST_ANIMATION_FRAMES - 1);
		SetAnimatedUV((frame & 7) * 0.125f, ((frame >> 3) & 7) * 0.125f + 0.25f);

		LHPoint toCamera = *LH3DTech::GetCameraPosition();
		toCamera -= matrix.GetPos();
		float stretch =
			(Scale /
		     (1.0f + ((1.0f - fabsf(InverseSquareRoot(toCamera.GetSquareNorm()) * toCamera.y)) * (Ratio - 1.0f))));
		matrix.PreScale(Scale, stretch, stretch);

		LHPoint sun = LH3DTech::GetSun();
		LH3DTech::SetSun(LHPoint(0.0f, 500000.0f, 0.0f));
		LH3DPrimitive::MIN_LIGHT = LH3D_MIST_MIN_LIGHT;
		LH3DStaticObject::Draw();
		LH3DPrimitive::MIN_LIGHT = 90;
		LH3DTech::SetSun(sun);
	}
	else
	{
		float scale = Scale;
		matrix.PreScale(scale, scale, scale);
		AnimTime += (int)(LH3DTech::GetGameTimeInc() / 1000.0f * 255.0f);
		if (AnimTime > LH3D_MIST_CYCLE_TIME)
		{
			AnimTime %= LH3D_MIST_CYCLE_TIME;
		}
		unsigned long frame = (long)(float)(AnimTime * LH3D_SMOKE_FRAMES_PER_CYCLE / LH3D_MIST_CYCLE_TIME) &
		                      (LH3D_MIST_ANIMATION_FRAMES - 1);
		SetAnimatedUV((frame & 7) * 0.125f, ((frame >> 3) & 7) * 0.125f);

		LH3DColor oldColor(color);
		LH3DColor light;
		LH3DIsland::GetColorAndSpecularWithFog(&matrix.GetPos(), (unsigned long*)&light, &specular);
		color =
			LH3DColor(oldColor.r * light.r / 255, oldColor.g * light.g / 255, oldColor.b * light.b / 255, oldColor.a)
				.GetColor();
		LH3DStaticObject::Draw();
		color = oldColor.GetColor();
	}
	LH3DMaterial::g_b_force_double_sided = false;
	LH3DRender::g_b_do_update_material = true;
}

void LH3DMist::AddDrawing()
{
	LH3DBoundingBox box;
	box.DiagonalLength = GetMesh()->BoundingBox.DiagonalLength * Scale * LH3D_MIST_BOUNDING_BOX_SCALE;
	box.centre.SetNull();
	if (box.CheckRegionOnScreen(this))
	{
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DObject::Draw,
		                                  LH3DTech::GetValueForZSorter(matrix.GetPos()), 0);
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
