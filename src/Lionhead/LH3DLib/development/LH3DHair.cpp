#include "LH3DHair.h"

#include <math.h>   /* For pow, sin, sqrt */
#include <stdlib.h> /* For rand */
#include <string.h> /* For memcpy */

#include <Lionhead/LHFile/ver3.0/LHFile.h> /* For LHFile */

#include "LH3DIsland.h"        /* For LH3DIsland::GetAltitude */
#include "LH3DLevelOfDetail.h" /* For LH3DLevelOfDetail */
#include "LH3DMapCoords.h"     /* For struct LH3DMapCoords */
#include "LH3DMaterial.h"      /* For struct LH3DMaterial */
#include "LH3DMath.h"          /* For HALF_PI_F, InverseSquareRoot, TWO_PI */
#include "LH3DMesh.h"          /* For LH3DMesh::g_current_list_matrix */
#include "LH3DObjectHair.h"    /* For struct LH3DObjectHair */
#include "LH3DRender.h"        /* For LH3DRender */
#include "LH3DSprite.h"        /* For struct LH3DSprite */
#include "LH3DTech.h"          /* For LH3DTech */
#include "LH3DTexture.h"       /* For LH3DTexture */
#include "LH3DZSorter.h"       /* For LH3DZSorter */
#include "LHMatrix.h"          /* For struct LHMatrix */
#include "LiquidParticle.h"    /* For struct LiquidParticle, struct LiquidParticleGroup */

#define LIQUID_PARTICLE_DROP_LIFETIME       3.0f
#define LIQUID_PARTICLE_LIFETIME            2.0f
#define LIQUID_PARTICLE_PUFF_LIFETIME       1.0f
#define LIQUID_PARTICLE_GRAVITY             9.81f
#define LIQUID_PARTICLE_SPLASH_DAMPING      0.25
#define LIQUID_PARTICLE_SPLASH_SPEED        60.0f
#define LIQUID_PARTICLE_SPLASH_OFFSET       30.0f
#define LIQUID_PARTICLE_SPLASH_RANDOM       100
#define LIQUID_PARTICLE_SPLASH_RANDOM_SCALE 0.01f
#define LIQUID_PARTICLE_ALPHA_REFERENCE     200
#define LIQUID_PARTICLE_NUM_FRAMES          16
#define LIQUID_PARTICLE_DROP_FIRST_FRAME    32
#define LIQUID_PARTICLE_DROP_NUM_FRAMES     8
#define LIQUID_PARTICLE_SMOKE_FIRST_FRAME   16
#define LIQUID_PARTICLE_SMOKE_FRAME_RATE    -2.0f
#define LIQUID_PARTICLE_SMOKE_FADE_IN       0.125f
#define LIQUID_PARTICLE_SPARK_FRAME_RATE    -8.0f
#define LIQUID_PARTICLE_SPARK_FADE_IN       0.25f
#define LIQUID_PARTICLE_SPARK_FLICKER_SIZE  0.33f
#define LH3D_HAIR_MAX_DRAW_SEGMENTS         20
#define LH3D_HAIR_SPRING                    1000.0f
#define LH3D_HAIR_GRAVITY                   9.81f
#define LH3D_HAIR_MAX_SPEED                 100.0f
#define LH3D_HAIR_MIN_TIME                  0.000001f
#define LH3D_HAIR_FLASH_PERIOD              20
#define LH3D_HAIR_FLASH_ON                  10
#define LH3D_HAIR_TEXTURE_V                 0.25f
#define LH3D_HAIR_INDICES_PER_SEGMENT       6

#define LH3D_HAIR_CLAMP(value, low, high) ((value) > (low) ? min((value), (high)) : (low))

LiquidParticleGroup* LiquidParticleGroup::first;
LiquidParticleGroup* LiquidParticleGroup::system;
LH3DSprite*          LSprite;
static long          file_scope_flash;
LH3DColor caca_color_hair(LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_OPAQUE);
LH3DColor caca_specular_hair(0, 0, 0, LH3D_COLOR_OPAQUE);
LH3DMaterial* AMat;
LH3DMaterial* CMat;
LH3DMaterial* EMat;

inline void LiquidParticleGroup::AddDrawing()
{
	if (LH3DRender::g_started_frame)
	{
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LiquidParticleGroup::Draw,
		                                  LH3DTech::GetValueForZSorter(Position), 0);
	}
}

void InitialiseLiquidParticles()
{
	LiquidParticleGroup::InitialiseLiquidParticles();
}

void UninitialiseLiquidParticles()
{
	LiquidParticleGroup::UninitialiseLiquidParticles();
}

void AddLiquidParticle(LHPoint& position, LHPoint& velocity, unsigned long colour, float size, long type)
{
	LiquidParticleGroup::system->AddLiquidParticle(position, velocity, colour, size, type);
}

void DrawLiquidParticles()
{
	for (LiquidParticleGroup* group = LiquidParticleGroup::first; group != NULL; group = group->Next)
	{
		group->AddDrawing();
	}
}

void LiquidParticleGroup::Draw()
{
	DrawLiquidParticles_();
	if (NumParticles != 0 && SparkleCallback != NULL)
	{
		SparkleCallback(this, SparkleData);
	}
}

void UpdateLiquidParticles(float time)
{
	for (LiquidParticleGroup* group = LiquidParticleGroup::first; group != NULL; group = group->Next)
	{
		group->UpdateLiquidParticles_(time);
	}
}

void LiquidParticleGroup::AddLiquidParticle(LHPoint& position, LHPoint& velocity, unsigned long colour, float size,
                                            long type)
{
	if (LH3DLevelOfDetail::g_b_use_liquid_particle && NumParticles < LIQUID_PARTICLE_GROUP_MAX_PARTICLES)
	{
		Particles[NumParticles].Initialise(position, velocity, colour, size, type);
		NumParticles++;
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

void LiquidParticleGroup::InitialiseLiquidParticles()
{
	if (LSprite == NULL)
	{
		LH3DTexture* texture = LH3DTexture::Create("data\\blobs.raw", LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA,
		                                           LH3D_TEXTURE_ID_NONE, NULL);
		AMat = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
		                                  texture);
		AMat->AlphaReference = LIQUID_PARTICLE_ALPHA_REFERENCE;
		CMat = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_CHROMA, texture);
		CMat->AlphaReference = LIQUID_PARTICLE_ALPHA_REFERENCE;
		EMat = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ, texture);
		EMat->AlphaReference = LIQUID_PARTICLE_ALPHA_REFERENCE;
		LSprite = LH3DSprite::Create(1, false);
	}
	system = new LiquidParticleGroup;
}

void LiquidParticleGroup::DrawLiquidParticles_()
{
	if (LH3DLevelOfDetail::g_b_use_liquid_particle)
	{
		for (long i = 0; i < NumParticles; i++)
		{
			Particles[i].Draw();
		}
	}
}

void LiquidParticleGroup::UpdateLiquidParticles_(float time)
{
	for (long i = 0; i < NumParticles; i++)
	{
		if (Particles[i].Update(time))
		{
			NumParticles--;
			if (i < NumParticles)
			{
				Particles[i] = Particles[NumParticles];
				i--;
			}
		}
	}
}

void LiquidParticle::Initialise(LHPoint& position, LHPoint& velocity, unsigned long colour, float size, long type)
{
	Position = position;
	Velocity = velocity;
	Type = type;
	if (Type == LIQUID_PARTICLE_TYPE_DROP)
	{
		Frame = LIQUID_PARTICLE_STATE_FALLING;
	}
	else
	{
		Frame = rand() % LIQUID_PARTICLE_NUM_FRAMES;
	}
	Colour = colour;
	Age = 0.0f;
	Size = size;
}

bool32_t LiquidParticle::Update(float time)
{
	float lifetime;
	Age += time;
	switch (Type)
	{
	case LIQUID_PARTICLE_TYPE_DROP:
		lifetime = LIQUID_PARTICLE_DROP_LIFETIME;
		break;
	case LIQUID_PARTICLE_TYPE_PUFF:
		lifetime = LIQUID_PARTICLE_PUFF_LIFETIME;
		break;
	default:
		lifetime = LIQUID_PARTICLE_LIFETIME;
		break;
	}
	if (Age > lifetime)
	{
		return true;
	}
	if (Type == LIQUID_PARTICLE_TYPE_DROP)
	{
		switch (Frame)
		{
		case LIQUID_PARTICLE_STATE_SPLASHED: {
			Velocity *= (float)pow(LIQUID_PARTICLE_SPLASH_DAMPING, time);
			Position += Velocity * time;
			Position.y = LH3DIsland::GetAltitude(Position);
			break;
		}
		case LIQUID_PARTICLE_STATE_FALLING: {
			Velocity.y -= time * LIQUID_PARTICLE_GRAVITY;
			Position += Velocity * time;
			float altitude = LH3DIsland::GetAltitude(Position);
			if (Position.y <= altitude)
			{
				float spread = Size * LIQUID_PARTICLE_SPLASH_SPEED * LIQUID_PARTICLE_SPLASH_RANDOM_SCALE;
				float offset = Size * LIQUID_PARTICLE_SPLASH_OFFSET;
				Velocity.x = (rand() % LIQUID_PARTICLE_SPLASH_RANDOM) * spread - offset;
				Velocity.z = (rand() % LIQUID_PARTICLE_SPLASH_RANDOM) * spread - offset;
				Velocity.y = 0.0f;
				Position.y = altitude;
				Age = 0.0f;
				Frame = LIQUID_PARTICLE_STATE_SPLASHED;
			}
			break;
		}
		}
	}
	else
	{
		Position += Velocity * time;
	}
	return false;
}

static inline void SetSpriteSize(float size)
{
	LSprite->Size = size;
}

void LiquidParticle::Draw()
{
	LSprite->colour = Colour;
	LSprite->pos = Position;
	if (Type == LIQUID_PARTICLE_TYPE_DROP)
	{
		LSprite->SetFrameNumber(rand() % LIQUID_PARTICLE_DROP_NUM_FRAMES + LIQUID_PARTICLE_DROP_FIRST_FRAME);
		LH3DRender::SetMaterial(CMat, 0);
		SetSpriteSize(Size);
	}
	else if (Type == LIQUID_PARTICLE_TYPE_SMOKE || Type == LIQUID_PARTICLE_TYPE_PUFF)
	{
		LSprite->SetFrameNumber((Frame - (long)(Age * LIQUID_PARTICLE_SMOKE_FRAME_RATE)) % LIQUID_PARTICLE_NUM_FRAMES +
		                        LIQUID_PARTICLE_SMOKE_FIRST_FRAME);
		LH3DRender::SetMaterial(EMat, 0);
		float lifetime = LIQUID_PARTICLE_PUFF_LIFETIME;
		if (Type != LIQUID_PARTICLE_TYPE_PUFF)
		{
			lifetime = LIQUID_PARTICLE_LIFETIME;
		}
		float scale = (lifetime - Age) / lifetime;
		if (Age < lifetime * LIQUID_PARTICLE_SMOKE_FADE_IN)
		{
			scale *= Age / (lifetime * LIQUID_PARTICLE_SMOKE_FADE_IN);
		}
		SetSpriteSize(scale * Size);
	}
	else
	{
		long frame;
		if (Type == LIQUID_PARTICLE_TYPE_SPARK)
		{
			frame = (Frame - (long)(Age * LIQUID_PARTICLE_SPARK_FRAME_RATE)) % LIQUID_PARTICLE_NUM_FRAMES;
		}
		else
		{
			frame = LIQUID_PARTICLE_NUM_FRAMES - 1 -
			        (Frame - (long)(Age * LIQUID_PARTICLE_SPARK_FRAME_RATE)) % LIQUID_PARTICLE_NUM_FRAMES;
		}
		LSprite->SetFrameNumber(frame);
		LH3DRender::SetMaterial(AMat, 0);
		float scale = (LIQUID_PARTICLE_LIFETIME - Age) * 0.5f;
		if (Age < LIQUID_PARTICLE_SPARK_FADE_IN)
		{
			scale = scale * (Age / LIQUID_PARTICLE_SPARK_FADE_IN);
		}
		LSprite->Size = Size * scale * (LIQUID_PARTICLE_SPARK_FLICKER_SIZE * (2.0f + (float)sin(Age * TWO_PI)));
	}
	LSprite->Draw();
}

void DrawASparkle(unsigned long colour, LHPoint& position, float size, long frame)
{
	LSprite->colour = colour;
	LSprite->pos = position;
	LSprite->SetFrameNumber(frame);
	LH3DRender::SetMaterial(AMat, 0);
	LSprite->Size = size;
	LSprite->Draw();
}

LH3DHair::LH3DHair()
{
	Points = NULL;
	for (int i = 0; i < HAIR_GROUP_NUM_SETTINGS; i++)
	{
		SweepX[i] = SweepY[i] = SweepZ[i] = 0.0f;
	}
	Flags = 0;
}

bool32_t LH3DHair::UsingSweep()
{
	return Flags & LH3D_HAIR_FLAG_SWEEP;
}

void LH3DHair::ToggleSweep()
{
	Flags ^= LH3D_HAIR_FLAG_SWEEP;
}

void LH3DHair::SelectOn()
{
	Flags |= LH3D_HAIR_FLAG_SELECTED;
}

void LH3DHair::SelectOff()
{
	Flags &= (uint16_t)~LH3D_HAIR_FLAG_SELECTED;
}

float LH3DHair::FloatInterp(float* values)
{
	if (Group->Blend < 0.0f)
	{
		float t = -Group->Blend;
		return values[0] * (1.0f - t) + values[1] * t;
	}
	float t = 1.0f - Group->Blend;
	return values[2] * (1.0f - t) + values[0] * t;
}

void LH3DHair::Init(MeshIntersect* intersect, HairGroup* group)
{
	Group = group;
	Intersect = *intersect;
	long count = Group->NumSegments * LH3D_HAIR_POINT_SETS;
	Points = new LHPoint[count];
	for (long i = 0; i < count; i++)
	{
		Points[i].SetNull();
	}
}

void LH3DHair::Update(float time)
{
	if (!LH3DLevelOfDetail::g_b_use_hair)
	{
		return;
	}
	float   spring = Group->GetStiffness() * LH3D_HAIR_SPRING / Group->Scale / Group->GetLength();
	float   segmentLength = Group->GetLength() * Group->Scale / Group->NumSegments;
	float   damping = Group->GetDamping() * Group->GetLength();
	float   friction = damping * damping;
	float   offset = Group->GetThickness() * Group->Scale * 0.5f;
	LHPoint normal;
	LHPoint direction;
	if (UsingSweep())
	{
		LHMatrix matrix;
		Intersect.GetWorldPositionInwardNormalAndAverageMatrix(Group->Mesh, LH3DMesh::g_current_list_matrix, Points,
		                                                       &normal, &matrix);
		Points[0] += normal * offset;
		LHMatrix inverse;
		inverse.SetInverse(matrix);
		direction.Set(-normal.x, -normal.y, -normal.z);
		inverse.TransformVector(direction);
		float    sweepX = FloatInterp(SweepX);
		float    sweepY = FloatInterp(SweepY);
		LHMatrix sweep;
		sweep.SetYXZMatrixOnly(sweepY, sweepX, FloatInterp(SweepZ));
		sweep.TransformVector(direction);
		matrix.TransformVector(direction);
	}
	else
	{
		Intersect.GetWorldPositionAndInwardNormal(Group->Mesh, LH3DMesh::g_current_list_matrix, Points, &normal);
		Points[0] += normal * offset;
		direction.Set(-normal.x, -normal.y, -normal.z);
	}
	direction *= InverseSquareRoot(direction.GetNormeSq());
	LHPoint* oldPoints = &Points[Group->NumSegments];
	LHPoint* velocities = &oldPoints[Group->NumSegments];
	memcpy(&oldPoints[1], &Points[1], (Group->NumSegments - 1) * sizeof(LHPoint));
	long numSegments = Group->NumSegments;
	long i;
	for (i = 1; i < numSegments; i++)
	{
		LHPoint target = Points[i - 1] + direction * segmentLength;
		LHPoint force = (target - Points[i]) * spring;
		float   forceSq = force.GetNormeSq();
		if (forceSq > LH3D_HAIR_MAX_SPEED * LH3D_HAIR_MAX_SPEED)
		{
			force *= LH3D_HAIR_MAX_SPEED / (float)sqrt(forceSq);
		}
		force.y = force.y - LH3D_HAIR_GRAVITY;
		velocities[i] += force * time;
		float speedSq = velocities[i].GetNormeSq();
		if (speedSq > LH3D_HAIR_MAX_SPEED * LH3D_HAIR_MAX_SPEED)
		{
			velocities[i] *= LH3D_HAIR_MAX_SPEED / (float)sqrt(speedSq);
		}
		velocities[i] *= (float)pow(friction, time);
		direction = Points[i] - Points[i - 1];
		direction *= InverseSquareRoot(direction.GetNormeSq());
	}
	for (i = 1; i < numSegments; i++)
	{
		Points[i] += velocities[i] * time;
	}
	for (i = 1; i < numSegments; i++)
	{
		LHPoint segment = Points[i] - Points[i - 1];
		segment.SetSize(segmentLength);
		Points[i] = Points[i - 1] + segment;
	}
	if (time > LH3D_HAIR_MIN_TIME)
	{
		for (i = 1; i < Group->NumSegments; i++)
		{
			velocities[i] = (Points[i] - oldPoints[i]) * (1.0f / time);
		}
	}
}

float HairGroup::FloatInterp(float* values)
{
	if (Blend < 0.0f)
	{
		float t = -Blend;
		return values[0] * (1.0f - t) + values[1] * t;
	}
	float t = 1.0f - Blend;
	return values[2] * (1.0f - t) + values[0] * t;
}

void LH3DHair::Draw()
{
	if (!LH3DLevelOfDetail::g_b_use_hair)
	{
		return;
	}
	LHPoint   positions[LH3D_HAIR_MAX_DRAW_SEGMENTS * 2];
	LH3DColor colours[LH3D_HAIR_MAX_DRAW_SEGMENTS * 2];
	float     uvs[LH3D_HAIR_MAX_DRAW_SEGMENTS * 2 * 2];
	long      indices[(LH3D_HAIR_MAX_DRAW_SEGMENTS - 1) * LH3D_HAIR_INDICES_PER_SEGMENT];
	float     thickness = Group->GetThickness() * Group->Scale * 0.5f;
	LH3DColor colour(Group->GetRed(), Group->GetGreen(), Group->GetBlue(), LH3D_COLOR_OPAQUE);
	long      red = colour.GetR() * caca_color_hair.GetR() / LH3D_COLOR_CHANNEL_MAX + caca_specular_hair.GetR();
	long      green = colour.GetG() * caca_color_hair.GetG() / LH3D_COLOR_CHANNEL_MAX + caca_specular_hair.GetG();
	long      blue = colour.GetB() * caca_color_hair.GetB() / LH3D_COLOR_CHANNEL_MAX + caca_specular_hair.GetB();
	if (red > LH3D_COLOR_CHANNEL_MAX)
	{
		red = LH3D_COLOR_CHANNEL_MAX;
	}
	if (green > LH3D_COLOR_CHANNEL_MAX)
	{
		green = LH3D_COLOR_CHANNEL_MAX;
	}
	if (blue > LH3D_COLOR_CHANNEL_MAX)
	{
		blue = LH3D_COLOR_CHANNEL_MAX;
	}
	colour.Set(LH3D_COLOR_OPAQUE, red, green, blue);
	LHPoint toCamera = Points[0] - *LH3DTech::GetCameraPosition();
	LHPoint segment = Points[1] - Points[0];
	LHPoint side = segment ^ toCamera;
	side.SetSize(thickness);
	positions[0] = Points[0] + side;
	positions[1] = Points[0] - side;
	colours[0] = colour;
	colours[1] = colour;
	if (Group->MappingIndex == HAIR_GROUP_MAPPING_TEXTURED && Group->Material != NULL)
	{
		uvs[0] = 0.0f;
		uvs[1] = 0.0f;
		uvs[2] = 0.0f;
		uvs[3] = LH3D_HAIR_TEXTURE_V;
	}
	long* index = indices;
	long  i;
	for (i = 1; i < Group->NumSegments; i++)
	{
		toCamera = Points[i - 1] - *LH3DTech::GetCameraPosition();
		segment = Points[i] - Points[i - 1];
		side = segment ^ toCamera;
		side.SetSize(thickness);
		positions[i * 2] = Points[i] + side;
		positions[i * 2 + 1] = Points[i] - side;
		colours[i * 2] = colour;
		colours[i * 2 + 1] = colour;
		if (Group->MappingIndex == HAIR_GROUP_MAPPING_TEXTURED)
		{
			uvs[i * 4] = (float)i / (Group->NumSegments - 1);
			uvs[i * 4 + 1] = 0.0f;
			uvs[i * 4 + 2] = (float)i / (Group->NumSegments - 1);
			uvs[i * 4 + 3] = LH3D_HAIR_TEXTURE_V;
		}
		index[0] = i * 2;
		index[1] = (i - 1) * 2;
		index[2] = i * 2 + 1;
		index[3] = i * 2 + 1;
		index[4] = (i - 1) * 2;
		index[5] = (i - 1) * 2 + 1;
		index += LH3D_HAIR_INDICES_PER_SEGMENT;
	}
	if (Flags & LH3D_HAIR_FLAG_SELECTED)
	{
		file_scope_flash = (file_scope_flash + 1) % LH3D_HAIR_FLASH_PERIOD;
		if (file_scope_flash < LH3D_HAIR_FLASH_ON)
		{
			LH3DRender::SetRenderState(D3DRENDERSTATE_FILLMODE, D3DFILL_WIREFRAME);
		}
	}
	if (Group->MappingIndex == HAIR_GROUP_MAPPING_TEXTURED && Group->Material != NULL)
	{
		LH3DTech::g_local_to_clipping.Set(LH3DTech::g_world_to_clipping);
		LH3DTech::Draw3DWorldTriangle(i * 2, positions, colours, uvs, i * 2 - 2, indices, Group->Material, false);
	}
	else
	{
		LH3DTech::Draw3DWorldTriangle_(i * 2, positions, colours, i * 2 - 2, indices, true, NULL);
	}
	if ((Flags & LH3D_HAIR_FLAG_SELECTED) && file_scope_flash < LH3D_HAIR_FLASH_ON)
	{
		LH3DRender::SetRenderState(D3DRENDERSTATE_FILLMODE, D3DFILL_SOLID);
	}
}

long HairGroup::FloatInterp(long* values)
{
	if (Blend < 0.0f)
	{
		float t = -Blend;
		return values[0] * (1.0f - t) + values[1] * t;
	}
	float t = 1.0f - Blend;
	return values[2] * (1.0f - t) + values[0] * t;
}

void LH3DHair::SetSweepX(float sweep)
{
	SweepX[Group->CurrentSetting] = LH3D_HAIR_CLAMP(sweep, -HALF_PI_F, HALF_PI_F);
}

void LH3DHair::SetSweepY(float sweep)
{
	SweepY[Group->CurrentSetting] = LH3D_HAIR_CLAMP(sweep, -HALF_PI_F, HALF_PI_F);
}

void LH3DHair::SetSweepZ(float sweep)
{
	SweepZ[Group->CurrentSetting] = LH3D_HAIR_CLAMP(sweep, -HALF_PI_F, HALF_PI_F);
}

void LH3DHair::ReadBinary(LHFile* file, long version, long num_segments, HairGroup* group)
{
	Flags = file->ReadLong();
	Intersect.ReadBinary(file);
	for (int i = 0; i < HAIR_GROUP_NUM_SETTINGS; i++)
	{
		SweepX[i] = file->ReadFloat();
		SweepY[i] = file->ReadFloat();
		SweepZ[i] = file->ReadFloat();
	}
	Points = new LHPoint[num_segments * LH3D_HAIR_POINT_SETS];
	Group = group;
}

void LH3DHair::WriteBinary(LHFile* file)
{
	file->WriteLong(Flags);
	Intersect.WriteBinary(file);
	for (int i = 0; i < HAIR_GROUP_NUM_SETTINGS; i++)
	{
		file->WriteFloat(SweepX[i]);
		file->WriteFloat(SweepY[i]);
		file->WriteFloat(SweepZ[i]);
	}
}

void HairGroup::Init(long count)
{
	Hairs = NULL;
	HairCount = 0;
	Enabled = true;
	NumSegments = HAIR_GROUP_DEFAULT_NUM_SEGMENTS;
	MappingIndex = HAIR_GROUP_MAPPING_TEXTURED;
	for (int i = 0; i < HAIR_GROUP_NUM_SETTINGS; i++)
	{
		Red[i] = Green[i] = Blue[i] = HAIR_GROUP_DEFAULT_COLOR;
		Length[i] = HAIR_GROUP_DEFAULT_LENGTH;
		Stiffness[i] = HAIR_GROUP_DEFAULT_STIFFNESS;
		Damping[i] = HAIR_GROUP_DEFAULT_DAMPING;
		Thickness[i] = HAIR_GROUP_DEFAULT_THICKNESS;
	}
	CurrentSetting = 0;
	Blend = 0.0f;
}

void HairGroup::AddHair(MeshIntersect* intersect)
{
	LH3DHair* hairs = new LH3DHair[HairCount + 1];
	if (HairCount != 0)
	{
		memcpy(hairs, Hairs, HairCount * sizeof(LH3DHair));
		for (long i = 0; i < HairCount; i++)
		{
			Hairs[i].Points = NULL;
		}
		delete[] Hairs;
	}
	Hairs = hairs;
	Hairs[HairCount].Init(intersect, this);
	HairCount++;
}

void HairGroup::DeleteHair(long index)
{
	if (HairCount == 0)
	{
		return;
	}
	if (HairCount == 1)
	{
		delete[] Hairs;
		HairCount = 0;
		return;
	}
	LH3DHair* hairs = new LH3DHair[HairCount - 1];
	long      j = 0;
	for (long i = 0; i < HairCount; i++)
	{
		if (i != index)
		{
			hairs[j] = Hairs[i];
			Hairs[i].Points = NULL;
			j++;
		}
	}
	delete[] Hairs;
	Hairs = hairs;
	HairCount--;
}

void HairGroup::Update(LH3DMesh* mesh, float time, float scale, LH3DMaterial* material)
{
	Mesh = mesh;
	Scale = scale;
	Material = material;
	if (Enabled)
	{
		for (long i = 0; i < HairCount; i++)
		{
			Hairs[i].Update(time);
		}
	}
}

void HairGroup::Draw()
{
	if (Enabled && NumSegments != 0)
	{
		for (long i = 0; i < HairCount; i++)
		{
			Hairs[i].Draw();
		}
	}
}

void HairGroup::Redo()
{
	for (long i = 0; i < HairCount; i++)
	{
		delete[] Hairs[i].Points;
		Hairs[i].Points = new LHPoint[NumSegments * LH3D_HAIR_POINT_SETS];
	}
}

void HairGroup::SetMappingIndex(long mapping_index)
{
	if (mapping_index >= 0)
	{
		MappingIndex = mapping_index;
	}
}

void HairGroup::SetNumSegments(long num_segments)
{
	if (num_segments >= HAIR_GROUP_MIN_NUM_SEGMENTS && num_segments <= HAIR_GROUP_MAX_NUM_SEGMENTS)
	{
		NumSegments = num_segments;
	}
	Redo();
}

void HairGroup::SetStiffness(float stiffness)
{
	Stiffness[CurrentSetting] = LH3D_HAIR_CLAMP(stiffness, 0.0f, 1.0f);
}

void HairGroup::SetThickness(float thickness)
{
	Thickness[CurrentSetting] = LH3D_HAIR_CLAMP(thickness, 0.0f, 1.0f);
}

void HairGroup::SetLength(float length)
{
	Length[CurrentSetting] = LH3D_HAIR_CLAMP(length, 0.0f, 1.0f);
}

void HairGroup::SetDamping(float damping)
{
	Damping[CurrentSetting] = LH3D_HAIR_CLAMP(damping, 0.0f, HAIR_GROUP_MAX_DAMPING);
}

void HairGroup::SetRed(float red)
{
	Red[CurrentSetting] = (long)LH3D_HAIR_CLAMP(red, 0.0f, (float)LH3D_COLOR_CHANNEL_MAX);
}

void HairGroup::SetGreen(float green)
{
	Green[CurrentSetting] = (long)LH3D_HAIR_CLAMP(green, 0.0f, (float)LH3D_COLOR_CHANNEL_MAX);
}

void HairGroup::SetBlue(float blue)
{
	Blue[CurrentSetting] = (long)LH3D_HAIR_CLAMP(blue, 0.0f, (float)LH3D_COLOR_CHANNEL_MAX);
}

void HairGroup::WriteBinary(LHFile* file)
{
	file->WriteLong(HAIR_GROUP_FILE_VERSION);
	file->WriteLong(HairCount);
	file->WriteLong(NumSegments);
	file->WriteLong(MappingIndex);
	for (int i = 0; i < HAIR_GROUP_NUM_SETTINGS; i++)
	{
		file->WriteLong(Red[i]);
		file->WriteLong(Green[i]);
		file->WriteLong(Blue[i]);
		file->WriteFloat(Length[i]);
		file->WriteFloat(Damping[i]);
		file->WriteFloat(Stiffness[i]);
		file->WriteFloat(Thickness[i]);
	}
	for (long j = 0; j < HairCount; j++)
	{
		Hairs[j].WriteBinary(file);
	}
}

void HairGroup::ReadBinary(LHFile* file)
{
	long version = file->ReadLong();
	HairCount = file->ReadLong();
	NumSegments = file->ReadLong();
	MappingIndex = file->ReadLong();
	for (int i = 0; i < HAIR_GROUP_NUM_SETTINGS; i++)
	{
		Red[i] = file->ReadLong();
		Green[i] = file->ReadLong();
		Blue[i] = file->ReadLong();
		Length[i] = file->ReadFloat();
		Damping[i] = file->ReadFloat();
		Stiffness[i] = file->ReadFloat();
		Thickness[i] = file->ReadFloat();
	}
	Hairs = new LH3DHair[HairCount];
	for (long j = 0; j < HairCount; j++)
	{
		Hairs[j].ReadBinary(file, version, NumSegments, this);
	}
	Enabled = NumSegments != 0;
}

void LH3DObjectHair::Init(long count, HairGroup** hairs)
{
	HairCount = count;
	Hairs = hairs;
}

void LH3DObjectHair::Update(LH3DMesh* mesh, float time, float scale, LH3DMaterial* material)
{
	for (long i = 0; i < HairCount; i++)
	{
		Hairs[i]->Update(mesh, time, scale, material);
	}
}

void LH3DObjectHair::Draw() const
{
	for (long i = 0; i < HairCount; i++)
	{
		Hairs[i]->Draw();
	}
}
