#include "SpotVisualAlex.h"

#ifdef VERSION_BW1WCI

#include <math.h>    /* For fabs, sin, sqrt */
#include <windows.h> /* For GetTickCount */

#include <Lionhead/LH3DLib/development/LH3DAtmos.h>    /* For LH3DAtmos::v_pnt */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>   /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DRender.h>   /* For LH3DRender::CreateMaterial */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>   /* For struct LH3DSprite */
#include <Lionhead/LH3DLib/development/LH3DTech.h>     /* For LH3DTech::Draw3DWorldTriangle */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>  /* For LH3DTexture::Create */
#include <Lionhead/LHLib/ver5.0/LHWin.h>               /* For NEW */

#include <re_common.h> /* For CLAMPED */

#include "Game.h"       /* For GGame::g_game */
#include "GameOSFile.h" /* For class GameOSFile */

#define SPOT_VISUAL_TEXTURE_PATH "data\\textures\\hula.raw"

#define FENCE_VIS_SEGMENTS_MAX        128
#define FENCE_VIS_SEGMENTS_DRAWN      120
#define FENCE_VIS_SEGMENT_LENGTH      40.0f
#define FENCE_VIS_TICKS_PER_TIME_UNIT 1024.0f
#define FENCE_VIS_SCROLL_PERIOD       5.0f
#define FENCE_VIS_TEXTURE_HEIGHT      0.125f

#define HULA_HOOP_VIS_FRAME            4
#define HULA_HOOP_VIS_FRAMES_PER_ROW   4
#define HULA_HOOP_VIS_CYCLE_TICKS      4096.0f
#define HULA_HOOP_VIS_SPIN_SPEED       -12.3f
#define HULA_HOOP_VIS_FADE_IN_END      0.25f
#define HULA_HOOP_VIS_FADE_OUT_START   0.5f
#define HULA_HOOP_VIS_WOBBLE_FREQUENCY 7.0f
#define HULA_HOOP_VIS_WOBBLE_SIZE      0.25

LH3DTexture*  SpotVisualAlex::Texture;
LH3DMaterial* SpotVisualAlex::Material;
LH3DSprite*   HulaHoopVis::Sprite;

static inline LH3DMaterial* GetSpotVisualMaterial()
{
	if (!SpotVisualAlex::Material)
	{
		SpotVisualAlex::Texture =
			LH3DTexture::Create(SPOT_VISUAL_TEXTURE_PATH, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
		SpotVisualAlex::Material = LH3DRender::CreateMaterial(
			LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, SpotVisualAlex::Texture);
		SpotVisualAlex::Material->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
		SpotVisualAlex::Material->Flags |= LH3DMaterial::FLAG_NEED_TILLING;
	}
	return SpotVisualAlex::Material;
}

void SpotVisualAlex::DrawAll()
{
	for (SpotVisualAlex* visual = GGame::g_game->GameLists.SpotVisualAlexes.Get(); visual != NULL;
	     visual = visual->next.Get())
	{
		visual->AddDrawing();
	}
}

bool32_t FenceVis::Save(GameOSFile& file)
{
	if (SpotVisualAlex::Save(file))
	{
		file.WriteIt(NumPoints);
		file.WriteIt(Radius);
		file.WriteIt(Colour);
		file.WriteIt(StreakSize);
		for (int i = 0; i < NumPoints; i++)
		{
			file.WriteIt(Points[i].x);
			file.WriteIt(Points[i].y);
			file.WriteIt(Points[i].z);
		}
		return true;
	}
	return false;
}

bool32_t FenceVis::Load(GameOSFile& file)
{
	if (SpotVisualAlex::Load(file))
	{
		file.ReadIt(NumPoints);
		file.ReadIt(Radius);
		file.ReadIt(Colour);
		file.ReadIt(StreakSize);
		Points = NEW(58) LHPoint[NumPoints];
		for (int i = 0; i < NumPoints; i++)
		{
			file.ReadIt(Points[i].x);
			file.ReadIt(Points[i].y);
			file.ReadIt(Points[i].z);
		}
		return true;
	}
	return false;
}

bool32_t HulaHoopVis::Save(GameOSFile& file)
{
	if (SpotVisualAlex::Save(file))
	{
		file.WriteIt(Point);
		file.WriteIt(Height);
		file.WriteIt(Radius);
		file.WriteIt(Density);
		file.WriteIt(Colour);
		return true;
	}
	return false;
}

bool32_t HulaHoopVis::Load(GameOSFile& file)
{
	if (SpotVisualAlex::Load(file))
	{
		file.ReadIt(Point);
		file.ReadIt(Height);
		file.ReadIt(Radius);
		file.ReadIt(Density);
		file.ReadIt(Colour);
		return true;
	}
	return false;
}

void HulaHoopVis::Draw()
{
	LH3DMaterial* material = GetSpotVisualMaterial();
	float         time = GetTickCount() / HULA_HOOP_VIS_CYCLE_TICKS;
	if (!Sprite)
	{
		Sprite = LH3DSprite::Create(1, true);
		Sprite->SetHorizontal();
		Sprite->SetMaterial(material);
		Sprite->FramesPerRow = HULA_HOOP_VIS_FRAMES_PER_ROW;
		Sprite->SetFrame(HULA_HOOP_VIS_FRAME);
	}
	float    fraction = fabs(time);
	uint32_t rgb = Colour.GetColor() & LH3D_COLOR_RGB_MASK;
	int      alpha = Colour.GetA();
	fraction -= (int)fraction;
	float step = 1.0f / Density;
	float spin = time * HULA_HOOP_VIS_SPIN_SPEED;
	for (int i = 0; i < Density; i++)
	{
		float height = fraction * Height;
		float fade = fraction < HULA_HOOP_VIS_FADE_IN_END ? fraction / HULA_HOOP_VIS_FADE_IN_END
		             : fraction > HULA_HOOP_VIS_FADE_OUT_START
		                 ? (1.0f - fraction) / (1.0f - HULA_HOOP_VIS_FADE_OUT_START)
		                 : 1.0f;
		Sprite->colour = LH3DColor(((int)(alpha * fade) << 24) + rgb);
		float angle = fraction * HULA_HOOP_VIS_WOBBLE_FREQUENCY + spin;
		float size = (sin(angle) * HULA_HOOP_VIS_WOBBLE_SIZE + (fraction + 1.0f)) * Radius;
		Sprite->SetSize(size);
		Sprite->pos = Point;
		Sprite->pos.y += height;
		Sprite->Draw();
		fraction += step;
		if (fraction > 1.0f)
		{
			fraction -= 1.0f;
		}
	}
}

void FenceVis::SetFromFile(LHFile* file, bool32_t fit_to_ground)
{
	if (file != NULL)
	{
		long  version;
		long  useExclusions;
		long  drawForceField;
		long  useMaxHeight;
		long  useMaxDistance;
		float maxHeight;
		float maxDistance;
		file->OpenSegment("cameraexc");
		file->GetSegmentData(&version, sizeof(version), -1);
		file->GetSegmentData(&useExclusions, sizeof(useExclusions), -1);
		file->GetSegmentData(&drawForceField, sizeof(drawForceField), -1);
		file->GetSegmentData(&useMaxHeight, sizeof(useMaxHeight), -1);
		file->GetSegmentData(&useMaxDistance, sizeof(useMaxDistance), -1);
		file->GetSegmentData(&maxHeight, sizeof(maxHeight), -1);
		file->GetSegmentData(&maxDistance, sizeof(maxDistance), -1);
		file->GetSegmentData(&NumPoints, sizeof(NumPoints), -1);
		LHPoint* points = NEW(151) LHPoint[NumPoints + 1];
		for (int i = 0; i < NumPoints; i++)
		{
			file->GetSegmentData(&points[i], sizeof(LHPoint), -1);
		}
		if (fit_to_ground)
		{
			int   gap = 0;
			float longest = 0.0f;
			for (int j = 0; j < NumPoints; j++)
			{
				float distance = (points[j] - points[(j + 1) % NumPoints]).GetNormeSq();
				if (distance > longest)
				{
					longest = distance;
					gap = j;
				}
			}
			Points = NEW(172) LHPoint[NumPoints - 1];
			int index = gap + 1;
			for (int k = 0; k < NumPoints - 1; k++)
			{
				index %= NumPoints;
				Points[k] = points[index];
				LHPoint& point = Points[k];
				point.y = LH3DIsland::GetAltitude(point);
				index++;
			}
			delete[] points;
			NumPoints--;
		}
		else
		{
			Points = points;
		}
	}
	else
	{
		NumPoints = 0;
		Points = NULL;
	}
}

void FenceVis::AddDrawing()
{
	LH3DMaterial* material = GetSpotVisualMaterial();
	DrawStreak(Points, NumPoints, Radius, GetTickCount() / FENCE_VIS_TICKS_PER_TIME_UNIT, StreakSize, Colour, material);
}

void FenceVis::DrawStreak(LHPoint* points, int num_points, float radius, float time, float streak_size,
                          LH3DColor& colour, LH3DMaterial* material)
{
	if (num_points < 2)
	{
		return;
	}
	long*      indices = LH3DAtmos::v_idx[LH3D_ATMOS_BUFFER_SHARED];
	LHPoint*   vertices = LH3DAtmos::v_pnt[LH3D_ATMOS_BUFFER_SHARED];
	LH3DColor* colours = LH3DAtmos::v_col[LH3D_ATMOS_BUFFER_SHARED];
	float*     uvs = LH3DAtmos::v_uv[LH3D_ATMOS_BUFFER_SHARED];
	float      u = time / FENCE_VIS_SCROLL_PERIOD;
	u = 1.0f - (u - (int)u);
	int count = 0;
	for (int i = 0; i < FENCE_VIS_SEGMENTS_MAX; i++)
	{
		*indices++ = i * 2;
		*indices++ = i * 2 + 1;
		*indices++ = i * 2 + 3;
		*indices++ = i * 2 + 3;
		*indices++ = i * 2 + 2;
		*indices++ = i * 2;
	}
	for (int j = 0; j < num_points; j++)
	{
		int     next = CLAMPED(j + 1, 0, num_points - 1);
		int     previous = CLAMPED(j - 1, 0, num_points - 1);
		LHPoint direction = points[next] - points[previous];
		float   length = direction.GetNorme();
		int     steps = (int)(length / FENCE_VIS_SEGMENT_LENGTH) + 1;
		if (length != 0.0f)
		{
			direction *= 1.0f / length;
		}
		LHPoint side(direction.z, 0.0f, -direction.x);
		side.Normalize();
		side *= radius;
		for (int k = 0; k < steps; k++)
		{
			LHPoint position = points[j] + (points[next] - points[j]) * ((float)k / steps);
			vertices[0] = position - side;
			vertices[0].y += radius;
			vertices[1] = position + side;
			vertices[1].y += radius;
			vertices += 2;
			uvs[0] = uvs[2] = u;
			uvs[1] = 0.0f;
			uvs[3] = FENCE_VIS_TEXTURE_HEIGHT;
			uvs += 4;
			colours[0] = colours[1] = colour.GetColor();
			colours += 2;
			u += length / streak_size / steps;
			count++;
		}
		if (count >= FENCE_VIS_SEGMENTS_DRAWN || j == num_points - 1)
		{
			LH3DTech::Draw3DWorldTriangle(count * 2, LH3DAtmos::v_pnt[LH3D_ATMOS_BUFFER_SHARED],
			                              LH3DAtmos::v_col[LH3D_ATMOS_BUFFER_SHARED],
			                              LH3DAtmos::v_uv[LH3D_ATMOS_BUFFER_SHARED], (count - 1) * 2,
			                              LH3DAtmos::v_idx[LH3D_ATMOS_BUFFER_SHARED], material, false);
			DrawStreak(points + j, num_points - j, radius, time, streak_size, colour, material);
			return;
		}
	}
}

#endif
