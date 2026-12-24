#include "LightSheet.h"

#include <math.h>   /* For cos, exp, sin, sqrt, tan */
#include <string.h> /* For memmove, memset */

#include <Black/GJUtils.h>                   /* For GJUtils::Min2, GJUtils::Max2 */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHFileLength, LHLoadData */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>  /* For LHSys */

#include "Glow.h"             /* For AEChurchLight, GlowManager */
#include "LH3DAtmos.h"        /* For LH3DAtmos */
#include "LH3DBoundingBox.h"  /* For LH3DBoundingBox */
#include "LH3DColor.h"        /* For LH3DColor */
#include "LH3DGJAnimVolFX.h"  /* For LH3DGJAnimVolFX */
#include "LH3DMath.h"         /* For PI_F */
#include "LH3DMem.h"          /* For LH3DMem */
#include "LH3DMesh.h"         /* For LH3DMesh */
#include "LH3DObject.h"       /* For LH3DObject */
#include "LH3DOrientSprite.h" /* For LH3DOrientSprite */
#include "LH3DRender.h"       /* For LH3DRender */
#include "LH3DSprite.h"       /* For LH3DSprite */
#include "LH3DTech.h"         /* For LH3DTech */
#include "LH3DTechHelpers.h"  /* For SetClipFlags */
#include "LH3DZSorter.h"      /* For LH3DZSorter */
#include "LHMatrix.h"         /* For LHMatrix */

inline void AllocateChurchLight()
{
	new AEChurchLight[1];
}

LH3DOrientSprite* __fastcall LH3DOrientSprite::Create(long count, bool32_t use_material)
{
	LH3DOrientSprite* sprites = (LH3DOrientSprite*)LH3DMem::Alloc(count * sizeof(LH3DOrientSprite));
	for (long i = 0; i < count; i++)
	{
		sprites[i].pos.x = sprites[i].pos.y = sprites[i].pos.z = 0.0f;
		sprites[i].Size = sprites[i].Aspect = 1.0f;
		sprites[i].angle = 0.0f;
		sprites[i].colour = LH3DColor(LH3D_COLOR_WHITE);
		sprites[i].specular = LH3DColor(0);
		sprites[i].Flags = 0;
		sprites[i].FramesPerRow = LH3D_SPRITE_DEFAULT_FRAMES_PER_ROW;
		sprites[i].OffsetX = 0.0f;
		sprites[i].OffsetY = 0.0f;
		if (use_material)
		{
			sprites[i].Flags |= LH3D_ORIENT_SPRITE_FLAG_USE_MATERIAL;
		}
	}
	return sprites;
}

static inline void TransformOrientSpriteToClipping(Vertex3D* out, const LHPoint* in, const LHMatrix* matrix)
{
	out->x = in->x * matrix->_11 + (in->y * matrix->_21) + (in->z * matrix->_31) + matrix->_41;
	out->y = in->x * matrix->_12 + in->y * matrix->_22 + in->z * matrix->_32 + matrix->_42;
	out->rhw = in->x * matrix->_13 + in->y * matrix->_23 + in->z * matrix->_33 + matrix->_43;
}

void LH3DOrientSprite::Draw()
{
	if (!(Flags & LH3D_ORIENT_SPRITE_FLAG_USE_MATRIX))
	{
		((LH3DSprite*)this)->Draw();
		return;
	}

	LH3DTech::g_local_to_clipping.Set(matrix);
	LH3DTech::g_local_to_clipping.PostMultiply(LH3DTech::g_world_to_clipping);

	float   height = Size * Aspect;
	LHPoint corners[LH3D_SPRITE_CORNER_COUNT];
	corners[0].x = corners[3].x = -Size - OffsetX;
	corners[1].x = corners[2].x = Size - OffsetX;
	if (!(Flags & LH3D_ORIENT_SPRITE_FLAG_VERTICAL))
	{
		corners[0].y = corners[1].y = corners[2].y = corners[3].y = 0.0f;
		corners[0].z = corners[1].z = -height - OffsetY;
		corners[2].z = corners[3].z = height - OffsetY;
	}
	else
	{
		corners[0].z = corners[1].z = corners[2].z = corners[3].z = 0.0f;
		corners[0].y = corners[1].y = height - OffsetY;
		corners[2].y = corners[3].y = -height - OffsetY;
	}

	Vertex3D*      vertex = LH3DTech::g_cache_t_points;
	LHPoint*       corner = corners;
	unsigned long* clip = LH3DTech::g_cache_flags;
	float          framesPerRow = FramesPerRow;
	float          cornerScale = LH3D_SPRITE_DEFAULT_FRAMES_PER_ROW / framesPerRow;
	float          frameU = ((float)((Flags & LH3D_ORIENT_SPRITE_FLAG_FRAME_MASK) % FramesPerRow)) / framesPerRow;
	float          frameV = ((float)((Flags & LH3D_ORIENT_SPRITE_FLAG_FRAME_MASK) / FramesPerRow)) / framesPerRow;
	for (uint32_t i = 0; i < LH3D_SPRITE_CORNER_COUNT; i++)
	{
		TransformOrientSpriteToClipping(vertex, corner, &LH3DTech::g_local_to_clipping);
		SetClipFlags(clip, vertex);
		if (*clip == LH3DTech::CLIP_CODE_NONE)
		{
			vertex->rhw = 1.0f / vertex->rhw;
			vertex->x = (vertex->rhw * vertex->x + 1.0f) * LH3DTech::g_info_transform.HalfRes.x;
			vertex->y = (1.0f - vertex->rhw * vertex->y) * LH3DTech::g_info_transform.HalfRes.y;
			vertex->rhw = LH3DTech::g_info_transform.NearClip * vertex->rhw;
			vertex->z = 1.0f - vertex->rhw;
		}
		vertex->uv.x = utex[i] * cornerScale + frameU;
		vertex->uv.y = vtex[i] * cornerScale + frameV;
		vertex->color = colour.GetColor();
		vertex->specular = specular.GetColor();
		clip++;
		vertex++;
		corner++;
	}

	LH3DTech::g_index_count = 0;
	LH3DTech::g_points_count = LH3D_SPRITE_CORNER_COUNT;
	LH3DTech::g_clip_with_double_sided = true;
	if (LH3DTech::g_cache_flags[3] | LH3DTech::g_cache_flags[2] | LH3DTech::g_cache_flags[1] |
	    LH3DTech::g_cache_flags[0])
	{
		if (!(LH3DTech::g_cache_flags[3] & LH3DTech::g_cache_flags[2] & LH3DTech::g_cache_flags[1] &
		      LH3DTech::g_cache_flags[0]))
		{
			LH3DTech::ClipTriangle(0, 1, 2, LH3DTech::CLIP_CODE_NEAR);
			LH3DTech::ClipTriangle(0, 2, 3, LH3DTech::CLIP_CODE_NEAR);
		}
	}
	else
	{
		LH3DTech::g_list_indices[LH3DTech::g_index_count++] = 0;
		LH3DTech::g_list_indices[LH3DTech::g_index_count++] = 1;
		LH3DTech::g_list_indices[LH3DTech::g_index_count++] = 2;
		LH3DTech::g_list_indices[LH3DTech::g_index_count++] = 0;
		LH3DTech::g_list_indices[LH3DTech::g_index_count++] = 2;
		LH3DTech::g_list_indices[LH3DTech::g_index_count++] = 3;
	}

	if (LH3DTech::g_index_count != 0)
	{
		if (Flags & LH3D_ORIENT_SPRITE_FLAG_USE_MATERIAL)
		{
			LH3DRender::SetMaterial(material, 0);
		}
		LH3DRender::DrawTriangle(LH3DTech::g_cache_t_points, LH3DTech::g_points_count, LH3DTech::g_list_indices,
		                         LH3DTech::g_index_count);
	}
}

void AEChurchLight::FlipYs(float height)
{
	LHPoint* point = Points;
	for (int i = 0; i < NumVertexPairs; i++)
	{
		point[0].y = height - point[0].y;
		point[1].y = height - point[1].y;
		point += 2;
	}
}

void AEChurchLight::CalcLighting(float length, LHPoint* position)
{
	if (position != NULL)
	{
		Position = *position;
	}
	LHPoint* point = Points;
	if (length != 0.0f)
	{
		Length = length;
	}
	for (int i = 0; i < NumVertexPairs; i++)
	{
		float ratio = Length / (point[0] - Position).GetNorme();
		point[1] = point[0] + (point[0] - Position) * ratio;
		point += 2;
	}
}

void AEChurchLight::DrawLight()
{
	int remaining = NumVertices / 4;
	int done = 0;
	while (remaining != 0)
	{
		int count = remaining;
		if (count > QuadsPerBatch)
		{
			count = QuadsPerBatch;
		}
		LH3DTech::Draw3DWorldTriangle(count * 4, &Points[done * 4], &Colours[done * 4], &UVs[done * 8], count * 2,
		                              Indices, Material, false);
		done += count;
		remaining -= count;
	}
}

AEChurchLight::AEChurchLight()
{
	NumQuads = 0;
}

GlowManager::GlowManager()
{
	Sprite = LH3DOrientSprite::Create(1, true);
	Time = 0.0f;
	Sprite->SetSpecular(LH3DColor(0));
	Sprite->material = LH3DAtmos::mat1;
	Sprite->SetFrame(GLOW_SPRITE_FRAME);
	Data = NULL;
	NumGlows = 0;
	Colours = LH3DAtmos::v_col[LH3D_ATMOS_BUFFER_SHARED];
	Points = LH3DAtmos::v_pnt[LH3D_ATMOS_BUFFER_SHARED];
	UVs = LH3DAtmos::v_uv[LH3D_ATMOS_BUFFER_SHARED];
	Indices = LH3DAtmos::v_idx[LH3D_ATMOS_BUFFER_SHARED];
}

GlowManager::~GlowManager()
{
	((LH3DSprite*)Sprite)->Release();
	delete[] Data;
}

void GlowManager::Load(char* file_name)
{
	uint32_t length;
	LHFileLength(file_name, &length);
	delete[] Data;
	Data = new uint8_t[length];
	LHLoadData(file_name, Data, length, NULL);
	NumGlows = *(int*)(Data + length - sizeof(NumGlows));
}

int GlowManager::clip256(float channel)
{
	int value = (int)(channel * 128.0f);
	if (value > LH3D_COLOR_CHANNEL_MAX)
	{
		return LH3D_COLOR_CHANNEL_MAX;
	}
	return max(0, value);
}

float GlowManager::GetWibble(float phase)
{
	return sin(phase);
}

void GlowManager::DrawGlowAtPoint(LHPoint& point, LH3DColor& colour, float size)
{
	((LH3DSprite*)Sprite)->SetSize(size * GLOW_CORE_SIZE_FACTOR);
	Sprite->Flags &= ~LH3D_ORIENT_SPRITE_FLAG_USE_MATRIX;
	Sprite->colour = colour;
	Sprite->pos = point;
	Sprite->Draw();
}

void GlowManager::Draw(LH3DObject* object, float scale, bool volumetric)
{
	if (Data == NULL)
	{
		return;
	}
	Glow* glow = (Glow*)Data;

	NumVertices = GLOW_SHAFT_SIDES * 2;
	NumIndices = GLOW_SHAFT_SIDES * 6;
	for (int side = 0; side < GLOW_SHAFT_SIDES; side++)
	{
		int next = (side + 1) % GLOW_SHAFT_SIDES;
		Indices[side * 6] = side * 2;
		Indices[side * 6 + 1] = side * 2 + 1;
		Indices[side * 6 + 2] = next * 2 + 1;
		Indices[side * 6 + 3] = next * 2 + 1;
		Indices[side * 6 + 4] = next * 2;
		Indices[side * 6 + 5] = side * 2;
		UVs[side * 4] = 0.0625f;
		UVs[side * 4 + 1] = 0.0625f;
		UVs[side * 4 + 2] = 0.0625f;
		UVs[side * 4 + 3] = 0.0625f;
	}

	for (int i = 0; i < NumGlows; i++)
	{
		float   size = glow->Colour.GetNorme() * glow->Intensity * scale * 0.05f;
		LHPoint position = glow->Position;
		object->matrix.TransformPoint(Sprite->pos, position);
		((LH3DSprite*)Sprite)->SetSize(size * GLOW_CORE_SIZE_FACTOR);
		if (glow->Flags & GLOW_FLAG_ORIENTED)
		{
			Sprite->SetUseMatrix();
			LHMatrix orientation = glow->Orientation;
			orientation.PostMultiply(object->matrix);
			Sprite->SetMatrix(orientation);
		}
		else
		{
			Sprite->Flags &= ~LH3D_ORIENT_SPRITE_FLAG_USE_MATRIX;
		}

		unsigned long colour = LH3D_PACK_COLOR(clip256(glow->Colour.x), clip256(glow->Colour.y),
		                                       clip256(glow->Colour.z), LH3D_COLOR_OPAQUE);
		Sprite->SetColour(LH3DColor(colour));
		Sprite->Draw();
		Sprite->SetColour(LH3DColor(GLOW_HALO_COLOUR(colour)));
		((LH3DSprite*)Sprite)->SetSize(size * GLOW_HALO_SIZE_FACTOR);
		Sprite->Draw();

		if (glow->Type == GLOW_TYPE_SPOT && volumetric && (glow->Flags & GLOW_FLAG_SHAFT))
		{
			unsigned long shaftColour = LH3D_PACK_COLOR(clip256(glow->Colour.x * 0.5f), clip256(glow->Colour.y * 0.5f),
			                                            clip256(glow->Colour.z * 0.5f), LH3D_COLOR_OPAQUE);
			LH3DColor*    colours = Colours;
			LHPoint*      points = Points;
			float*        uvs = UVs;
			LHMatrix      orientation = glow->Orientation;
			orientation.PostMultiply(object->matrix);
			float radius = (float)tan(glow->ConeAngle / 360.0f * PI_F) * glow->ShaftLength;
			Time += (int)LH3DTech::g_game_time_inc * 0.001f;
			float phase = Time * 0.1f;
			for (int side = 0; side < GLOW_SHAFT_SIDES; side++)
			{
				float   angle = side * PI_F * 2.0f / GLOW_SHAFT_SIDES;
				float   s = sin(angle);
				float   c = cos(angle);
				LHPoint corner(s * radius, c * radius, -glow->ShaftLength);
				orientation.TransformPoint(*points++, corner);
				corner = LHPoint(s * size / 5.0f, c * size / 5.0f, 0.0f);
				orientation.TransformPoint(*points++, corner);
				*colours++ = LH3DColor(LH3D_COLOR_BLACK);
				*colours++ = LH3DColor(shaftColour);
				*uvs++ = (GetWibble(phase)) * 0.1f + 0.625f;
				*uvs++ = (GetWibble(23.0f - phase)) * 0.1f + 0.375f;
				*uvs++ = (GetWibble(52.0f - phase * 1.01f)) * 0.1f + 0.625f;
				*uvs++ = (GetWibble(phase * 0.99f + 63.0f)) * 0.1f + 0.375f;
				phase += QUARTER_PI_F;
			}
			LH3DTech::Draw3DWorldTriangle(NumVertices, Points, Colours, UVs, NumIndices / 3, Indices, LH3DAtmos::mat1,
			                              false);
		}
		glow = (Glow*)((uint8_t*)glow + glow->Size);
	}
}

void GlowManager::DrawWhiteScreen(unsigned long left_colour, unsigned long right_colour)
{
	NumVertices = 4;
	NumIndices = 6;
	long*      index = Indices;
	float*     uv = UVs;
	LH3DColor* colour = Colours;
	LHPoint*   points = Points;
	*index++ = 0;
	*index++ = 1;
	*index++ = 3;
	*index++ = 3;
	*index++ = 2;
	*index++ = 0;
	*colour++ = LH3DColor(left_colour);
	*colour++ = LH3DColor(right_colour);
	*colour++ = LH3DColor(left_colour);
	*colour++ = LH3DColor(right_colour);
	*colour++ = LH3DColor(left_colour);
	*colour++ = LH3DColor(right_colour);
	*colour++ = LH3DColor(left_colour);
	*colour++ = LH3DColor(right_colour);
	*uv++ = 0.5f;
	*uv++ = 0.25f;
	*uv++ = 0.75f;
	*uv++ = 0.25f;
	*uv++ = 0.5f;
	*uv++ = 0.5f;
	*uv++ = 0.75f;
	*uv++ = 0.5f;
	LH3DTech::Get3DPointFromScreen(LHCoord(0, 0), points[0], 10.0f);
	LH3DTech::Get3DPointFromScreen(LHCoord(LHSys.screen.Width(), 0), points[1], 10.0f);
	LH3DTech::Get3DPointFromScreen(LHCoord(0, LHSys.screen.Height()), points[2], 10.0f);
	LH3DTech::Get3DPointFromScreen(LHCoord(LHSys.screen.Width(), LHSys.screen.Height()), points[3], 10.0f);
	LH3DTech::Draw3DWorldTriangleSpecular(NumVertices, Points, Colours, UVs, NumIndices / 3, Indices, LH3DAtmos::mat1);
}

void GlowManager::DrawWhiteGlow(LHPoint start, LHPoint end, float start_height, float end_height, float start_radius,
                                float end_radius, unsigned long colour)
{
	float      phase = Time * 0.1f;
	long*      index = Indices;
	float*     uvs = UVs;
	LH3DColor* colours = Colours;
	LHPoint*   points = Points;
	NumVertices = WHITE_GLOW_QUADS * 4;
	NumIndices = WHITE_GLOW_QUADS * 6 + (WHITE_GLOW_QUADS / 2 - 1) * 18;

	LHPoint across = end - start;
	float   x = across.x;
	across.x = across.z;
	across.z = -x;
	across.SetLength(1.0f);

	for (int i = 0; i < WHITE_GLOW_QUADS; i++)
	{
		float offset = (i - WHITE_GLOW_QUADS / 2.0f) * 0.25f;
		*index++ = i * 4;
		*index++ = i * 4 + 1;
		*index++ = i * 4 + 3;
		*index++ = i * 4 + 3;
		*index++ = i * 4 + 2;
		*index++ = i * 4;
		*colours++ = LH3DColor(colour);
		*colours++ = LH3DColor(colour);
		*colours++ = LH3DColor(0);
		*colours++ = LH3DColor(0);
		*uvs++ = (GetWibble(phase)) * 0.1f + 0.625f;
		*uvs++ = (GetWibble(52.0f - phase * 1.01f)) * 0.1f + 0.375f;
		*uvs++ = (GetWibble(23.0f - phase)) * 0.1f + 0.625f;
		*uvs++ = (GetWibble(phase * 0.99f + 63.0f)) * 0.1f + 0.375f;
		phase += QUARTER_PI_F;
		*uvs++ = (GetWibble(phase)) * 0.1f + 0.625f;
		*uvs++ = (GetWibble(52.0f - phase * 1.01f)) * 0.1f + 0.375f;
		*uvs++ = (GetWibble(23.0f - phase)) * 0.1f + 0.625f;
		*uvs++ = (GetWibble(phase * 0.99f + 63.0f)) * 0.1f + 0.375f;
		phase += QUARTER_PI_F;

		points[0] = start + across * start_radius * offset;
		points[1] = points[0];
		points[1].y += start_height;
		points[2] = end + across * end_radius * offset;
		points[2].y -= (end_height - start_height) * 0.5f;
		points[3] = points[2];
		points[3].y += end_height;
		points += 4;
	}

	for (int j = 0; j < WHITE_GLOW_QUADS / 2 - 1; j++)
	{
		int left = j * 4;
		int right = (WHITE_GLOW_QUADS - j - 1) * 4;
		*index++ = left;
		*index++ = right;
		*index++ = right + 2;
		*index++ = right + 2;
		*index++ = left + 2;
		*index++ = left;
		*index++ = left + 1;
		*index++ = right + 1;
		*index++ = right + 3;
		*index++ = right + 3;
		*index++ = left + 3;
		*index++ = left + 1;
		*index++ = left;
		*index++ = left + 1;
		*index++ = right + 1;
		*index++ = right + 1;
		*index++ = right;
		*index++ = left;
	}
	LH3DTech::Draw3DWorldTriangle(NumVertices, Points, Colours, UVs, NumIndices / 3, Indices, LH3DAtmos::mat1, false);
}

void GlowManager::DrawFogLayer(LHPoint, LHPoint, int, int, float, unsigned long, LH3DMaterial*) {}

void LightSheet::Update(float time)
{
	WavePhase += time;
	SampleTimer += time;
	ScrollOffset -= time * ScrollSpeed;
	if (!ForceFieldMode)
	{
		while (SampleTimer > SampleInterval)
		{
			SampleTimer -= SampleInterval;
			memmove(Intensity + 1, Intensity, (NumPoints - 1) * sizeof(float));
			Intensity[0] = PulseLevel;
		}
		for (int i = 0; i < NumPoints; i++)
		{
			Heights[i] = (cos((float)i * 6.0f * PI_F / (NumPoints - 1) - WavePhase * 3.0f) * 0.3f + 0.8f) * WaveHeight;
		}
	}
	else
	{
		float rate = 1.0f - (float)exp(time * -1.0f);
		for (int i = 0; i < NumPoints; i++)
		{
			Intensity[i] += (PulseTarget - Intensity[i]) * rate;
		}
	}
}

void LightSheet::PulseForceField(LHPoint position, float radius)
{
	if (radius > 0.0f && ForceFieldMode)
	{
		for (int i = 0; i < NumPoints; i++)
		{
			float distance = sqrt((Points[i].z - position.z) * (Points[i].z - position.z) +
			                      (Points[i].x - position.x) * (Points[i].x - position.x));
			if (distance < radius)
			{
				Intensity[i] += 1.0f - distance / radius;
			}
		}
	}
}

LightSheet::LightSheet()
{
	Points = NULL;
	Intensity = NULL;
	Heights = NULL;
	Colours = NULL;
	Positions = NULL;
	Indices = NULL;
	UVs = NULL;
}

void LightSheet::Close()
{
	delete[] Points;
	Points = NULL;
	delete[] Intensity;
	Intensity = NULL;
	delete[] Heights;
	Heights = NULL;
	delete[] Colours;
	Colours = NULL;
	delete[] Positions;
	Positions = NULL;
	delete[] Indices;
	Indices = NULL;
	delete[] UVs;
	UVs = NULL;
}

void LightSheet::Init(int num_points)
{
	ScrollOffset = 0.0f;
	SampleTimer = 0.0f;
	PulseLevel = 0.0f;
	WavePhase = 0.0f;
	NumPoints = num_points;
	Points = new LHPoint[num_points];
	Intensity = new float[NumPoints];
	Heights = new float[NumPoints];
	memset(Intensity, 0, NumPoints * sizeof(float));
	memset(Heights, 0, NumPoints * sizeof(float));
	memset(Points, 0, NumPoints * sizeof(LHPoint));
	NumVertices = num_points * LIGHT_SHEET_VERTICES_PER_POINT;
	NumIndices = (num_points - 1) * LIGHT_SHEET_INDICES_PER_SEGMENT;
	UVs = new float[NumVertices * 2];
	Indices = new long[NumIndices];
	Positions = new LHPoint[NumVertices];
	Colours = new LH3DColor[NumVertices * 2];
	long* index = Indices;
	for (int i = 0; i < NumPoints - 1; i++)
	{
		int vertex = i * LIGHT_SHEET_VERTICES_PER_POINT;
		*index++ = vertex;
		*index++ = vertex + 1;
		*index++ = vertex + 3;
		*index++ = vertex + 1;
		*index++ = vertex + 4;
		*index++ = vertex + 3;
		*index++ = vertex + 1;
		*index++ = vertex + 2;
		*index++ = vertex + 4;
		*index++ = vertex + 2;
		*index++ = vertex + 5;
		*index++ = vertex + 4;
	}
	ForceFieldMode = false;
	AnimationTime = 0.0f;
	ScaleFac = 1.1f;
	WaveHeight = 10.0f;
	SampleInterval = 0.03f;
	ScrollSpeed = 1.0f;
}

void LightSheet::DoTheDrawing(LH3DMaterial* material)
{
	NumVertices = NumPoints * LIGHT_SHEET_VERTICES_PER_POINT;
	NumIndices = (NumPoints - 1) * LIGHT_SHEET_INDICES_PER_SEGMENT;
	if (NumPoints < 2)
	{
		return;
	}
	Centre = LHPoint(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < NumPoints; i++)
	{
		Centre += Points[i];
	}
	Centre *= 1.0f / NumPoints;
	if (ForceFieldMode)
	{
		ScrollOffset *= 0.2f;
	}
	ScrollOffset = ScrollOffset - (float)(int)ScrollOffset;
	const float speed = 0.3f;
	float       time = AnimationTime + speed / 1000.0f * LH3DTech::GetDeltaTime();
	if (ForceFieldMode)
	{
		const float intensitySteps = 50.0f;
		bool32_t    active = false;
		for (int i = 0; i < NumPoints; i++)
		{
			if (Intensity[i] > 1.0f / intensitySteps)
			{
				active = true;
			}
		}
		if (!active)
		{
			return;
		}
	}
	for (int pass = 0; pass < (ForceFieldMode != 0) + 1; pass++)
	{
		float     direction = 1.0f;
		float     distance = 0.0f;
		LHPoint*  position = Positions;
		uint32_t* colour = (uint32_t*)Colours;
		float*    uv = UVs;
		for (int i = 0; i < NumPoints; i++)
		{
			if (ForceFieldMode)
			{
				position[0] = Points[i];
				position[2] = (Points[i] - Centre) * ScaleFac + Centre;
				position[2].y += Heights[i];
				position[1] = position[0] + (position[2] - position[0]) * 0.5f;
				position += LIGHT_SHEET_VERTICES_PER_POINT;
				int alpha = (int)(Intensity[i] * LH3D_COLOR_CHANNEL_MAX);
				alpha = GJUtils::Min2(alpha, LH3D_COLOR_CHANNEL_MAX);
				alpha = GJUtils::Max2(0, alpha);
				uint32_t color = (Colour & LH3D_COLOR_RGB_MASK) + (alpha << 24);
				*colour++ = color;
				*colour++ = 0;
				*colour++ = color;
				*colour++ = LH3D_HALF_COLOR(color);
				*colour++ = color & LH3D_COLOR_RGB_MASK;
				*colour++ = 0;
				if (pass)
				{
					*uv++ = distance * 0.1f - ScrollOffset;
					*uv++ = 0.0f;
					*uv++ = distance * 0.1f - ScrollOffset;
					*uv++ = 0.5f;
					*uv++ = distance * 0.1f - ScrollOffset;
					*uv++ = 1.0f;
				}
				else
				{
					*uv++ = distance * 0.1f + ScrollOffset;
					*uv++ = 0.0f;
					*uv++ = distance * 0.1f + ScrollOffset;
					*uv++ = 0.5f;
					*uv++ = distance * 0.1f + ScrollOffset;
					*uv++ = 1.0f;
				}
			}
			else
			{
				position[0] = Points[i];
				position[2] = (Points[i] - Centre) * ScaleFac + Centre;
				float height = Heights[i] * Intensity[i];
				position[2].y += height;
				position[1] = position[0] + (position[2] - position[0]) * 0.25f;
				position += LIGHT_SHEET_VERTICES_PER_POINT;
				uint32_t alpha = (long)(height * 50.0f);
				alpha = min(LH3D_COLOR_CHANNEL_MAX, alpha);
				uint32_t color = LH3D_SCALE_COLOR(Colour, alpha);
				*colour++ = LH3D_COLOR_BLACK;
				*colour++ = 0;
				*colour++ = color | LH3D_COLOR_BLACK;
				*colour++ = LH3D_HALF_COLOR(color);
				*colour++ = LH3D_COLOR_BLACK;
				*colour++ = 0;
				*uv++ = distance;
				*uv++ = 1.0f - ScrollOffset;
				*uv++ = distance;
				*uv++ = 0.75f - ScrollOffset;
				*uv++ = distance;
				*uv++ = -ScrollOffset;
			}
			distance += (Points[i] - Points[(i + 1) % NumPoints]).GetNormSq() * direction * 0.1f;
			if (distance < 0.0f && direction < 0.0f)
			{
				direction = 1.0f;
			}
			if (distance > 1.0f && direction > 1.0f)
			{
				direction = -1.0f;
			}
		}
		AnimationTime = time;
		LH3DTech::Draw3DWorldTriangleSpecular(NumVertices, Positions, Colours, UVs, NumIndices / 3, Indices, material);
	}
}

#define LH3D_GJ_ANIM_VOL_FX_DISAPPEAR_DISTANCE 300.0f

bool    LH3DGJAnimVolFX::g_vol_fx_anim_uv = true;
float   LH3DGJAnimVolFX::g_vol_fx_texture_frac_u = 1.0f;
float   LH3DGJAnimVolFX::g_vol_fx_texture_frac_v = 0.2f;
float   LH3DGJAnimVolFX::g_vol_fx_xy_for_color_0 = 0.57f;
float   LH3DGJAnimVolFX::g_vol_fx_xy_for_color_255 = 2.0f;
float   LH3DGJAnimVolFX::g_vol_fx_zoom = 1.0f;
uint8_t LH3DGJAnimVolFX::g_vol_fx_go_by_norm = LH3D_GJ_ANIM_VOL_FX_U_BY_NORMAL_Y;

// BW1W120 00c390b8 BW1M119 011c2930 (LHCombined Release)
static float g_default_intensity = 0.5f;
// BW1W120 00c390bc BW1M119 011c2934 (LHCombined Release)
static float g_default_u_speed = 0.2f;
// BW1W120 00c390c0 BW1M119 011c2938 (LHCombined Release)
static float g_default_v_speed = 0.5f;
// BW1W120 00c390c4 BW1M119 011c293c (LHCombined Release)
static float g_default_texture_frac_u = 0.5f;
// BW1W120 00c390c8 BW1M119 011c2940 (LHCombined Release)
static float g_default_texture_frac_v = 0.2f;

float LH3DGJAnimVolFX::g_vol_fx_offset_u;
float LH3DGJAnimVolFX::g_vol_fx_offset_v;
float LH3DGJAnimVolFX::g_vol_fx_normal_offset_x;
float LH3DGJAnimVolFX::g_vol_fx_normal_offset_z;

LH3DGJAnimVolFX* LH3DGJAnimVolFX::Create(LH3DObject* object, LH3DMaterial* material)
{
	return new LH3DGJAnimVolFX(object, material);
}

void LH3DGJAnimVolFX::Release()
{
	delete this;
}

LH3DGJAnimVolFX::LH3DGJAnimVolFX(LH3DObject* object, LH3DMaterial* material)
{
	Color = LH3D_COLOR_WHITE;
	Specular = 0;
	Object = object;
	Material = material;
	Intensity = g_default_intensity;
	USpeed = g_default_u_speed;
	VSpeed = g_default_v_speed;
	TextureFracU = g_default_texture_frac_u;
	TextureFracV = g_default_texture_frac_v;
	U = 0.0f;
	V = 0.0f;
}

LH3DGJAnimVolFX::~LH3DGJAnimVolFX() {}

void LH3DGJAnimVolFX::SetColorSpecular(unsigned long color, unsigned long specular)
{
	Color = color;
	Specular = specular;
}

void LH3DGJAnimVolFX::AddDrawing()
{
	if (!Object->GetMesh()->GetBoundingBox().CheckRegionOnScreen(Object))
	{
		return;
	}
	if (Object->IsDisappear())
	{
		const LHPoint& pos = Object->matrix.GetPos();
		float          z = pos.z;
		float          y = pos.y;
		float          x = pos.x;
		float          distanceSq = (x - LH3DTech::g_camera.pos.x) * (x - LH3DTech::g_camera.pos.x) +
		                            (y - LH3DTech::g_camera.pos.y) * (y - LH3DTech::g_camera.pos.y) +
		                            (z - LH3DTech::g_camera.pos.z) * (z - LH3DTech::g_camera.pos.z);
		if (distanceSq > (Object->GetMesh()->GetBoundingBox().DiagonalLength * Object->scale *
		                  LH3D_GJ_ANIM_VOL_FX_DISAPPEAR_DISTANCE) *
		                     (Object->GetMesh()->GetBoundingBox().DiagonalLength * Object->scale *
		                      LH3D_GJ_ANIM_VOL_FX_DISAPPEAR_DISTANCE))
		{
			return;
		}
	}
	LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DGJAnimVolFX::Draw,
	                                  LH3DTech::GetValueForZSorter(Object->matrix.GetPos()), 0);
}

void LH3DGJAnimVolFX::Draw()
{
	g_vol_fx_offset_u = U;
	g_vol_fx_offset_v = V;
	g_vol_fx_texture_frac_u = TextureFracU;
	g_vol_fx_texture_frac_v = TextureFracV;
	g_vol_fx_zoom = Object->GetMesh()->BoundingBox.DiagonalLength * Intensity;
	Object->DrawVolLightGJ(Color, Specular, Material);
}

void LH3DGJAnimVolFX::Update(float delta_time)
{
	U = (float)fmod(delta_time * USpeed + U, 1.0);
	V = (float)fmod(delta_time * VSpeed + V, 1.0);
}
