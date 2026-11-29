#include "LH3DFragMesh.h"

#include <math.h>   /* For fabs, sqrt */
#include <string.h> /* For memcpy */

#include "LH3DAtmos.h"     /* For LH3DAtmos */
#include "LH3DIsland.h"    /* For LH3DIsland */
#include "LH3DMapCoords.h" /* For LH3DMapCoords */
#include "LH3DMath.h"      /* For FloatToInt, InverseSquareRoot, TransformPoint */
#include "LH3DMesh.h"      /* For LH3DMesh, LH3D_MESH_LOD_NEAR */
#include "LH3DObject.h"    /* For LH3DObject, LH3D_OBJECT_MAX_SNOW_LEVEL, LH3D_OBJECT_MIN_SNOW_LEVEL */
#include "LH3DPrimitive.h" /* For LH3DPrimitive, LH3D_LIGHT_MAX, TransformPointBy */
#include "LH3DRender.h"    /* For LH3DRender */
#include "LH3DSubMesh.h"   /* For LH3DSubMesh */
#include "LH3DTech.h"      /* For LH3DTech */
#include "LH3DTriangle.h"  /* For LH3DTriangle */
#include "LHMatrix.h"      /* For LHMatrix */
#include "SnowCover.h"     /* For SnowCover::GetDepth */

#define FRAG_SAME_POINT_DISTANCE 0.01f

#define FRAG_LEVEL_1_EDGE_SQ 2.0f
#define FRAG_LEVEL_2_EDGE_SQ 8.0f
#define FRAG_LEVEL_3_EDGE_SQ 32.0f

#define FRAG_EDGE_SQ_MAX 1000000.0f

#define FRAG_SNOW_DEPTH_OFFSET 20

#define FRAG_THICKNESS 0.45f

#define FRAG_SNOW_U_SLANT  0.1f
#define FRAG_SNOW_V_SLANT  0.3f
#define FRAG_SNOW_V_OFFSET 20.0f
#define FRAG_SNOW_UV_BIAS  2.5f
#define FRAG_SNOW_UV_SCALE 0.2f

bool32_t      FragMesh::DoThickness = true;
bool32_t      FragMesh::DoBacks = true;
unsigned long FragPrimitive::g_color = LH3D_COLOR_WHITE;

unsigned long FragPrimitive::g_color_spec;
LHPoint       TempWorldPoints[FRAG_TEMP_POINTS];
LH3DColor     TempColors[FRAG_TEMP_POINTS * FRAG_COLOURS_PER_POINT];
long          TempTriangles[FRAG_TEMP_INDICES];
float         TempUV[FRAG_TEMP_POINTS * FRAG_UV_FLOATS];
long          num_in_new_primitive;
long          num_in_old_primitive;
bool32_t      is_melted;

void FragMesh::SetToZero()
{
	FractionRemaining = 0.0f;
	Color = LH3D_COLOR_WHITE;
	Specular = 0;
	SnowLevel = 0;
	SnowLevelFixed = false;
	NoSnow = false;
}

FragMesh::FragMesh(LH3DObject* object)
{
	FractionRemaining = 1.0f;
	SnowLevel = object->SnowLevel;
	LHMatrix matrix;
	matrix.Set(object->matrix);
	LastHitter = NULL;
	long submeshCount = object->GetMesh()->GetSubmeshCount();
	NumPrimitives = 0;
	LH3DSubMesh** submesh = object->GetMesh()->GetListPtrSubmesh();
	for (int i = 0; i < submeshCount; i++, submesh++)
	{
		if (((*submesh)->GetLod() & LH3D_MESH_LOD_NEAR) && !(*submesh)->GetStatus())
		{
			NumPrimitives += (*submesh)->GetPrimitiveCount();
		}
	}
	Primitives = new FragPrimitive*[NumPrimitives];
	NumTriangles = 0;
	is_melted = object->IsStaticMorphable();
	LH3DSubMesh** submeshes = object->GetMesh()->GetListPtrSubmesh();
	int           index = 0;
	for (int s = 0; s < submeshCount; s++)
	{
		LH3DSubMesh* current = *submeshes;
		if ((current->GetLod() & LH3D_MESH_LOD_NEAR) && !current->GetStatus())
		{
			LH3DPrimitive** primitive = current->GetListPtrPrimitive();
			int             count = current->GetPrimitiveCount();
			for (int p = 0; p < count; p++)
			{
				Primitives[index] = new FragPrimitive(*primitive, &matrix, s, p);
				NumTriangles += Primitives[index++]->NumTriangles;
				primitive++;
			}
		}
		submeshes++;
	}
}

FragMesh::~FragMesh()
{
	for (int i = 0; i < NumPrimitives; i++)
	{
		delete Primitives[i];
	}
	delete[] Primitives;
}

bool32_t TriangleUsesVertex(int index, LH3DTriangle* triangle)
{
	if (index == triangle->A || index == triangle->B || index == triangle->C)
	{
		return true;
	}
	return false;
}

bool32_t triangle_shares_with(FragVertex* a, FragVertex* b, FragTriangle* triangle)
{
	int         shared = 0;
	FragVertex* vertex = triangle->Vertices;
	for (int i = 0; i < FRAG_TRIANGLE_VERTICES; i++, vertex++)
	{
		shared += fabs(a->Pos.x - vertex->Pos.x) < FRAG_SAME_POINT_DISTANCE &&
		          fabs(a->Pos.y - vertex->Pos.y) < FRAG_SAME_POINT_DISTANCE &&
		          fabs(a->Pos.z - vertex->Pos.z) < FRAG_SAME_POINT_DISTANCE;
	}
	if (shared == 0)
	{
		return false;
	}
	FragVertex* other = triangle->Vertices;
	for (int j = 0; j < FRAG_TRIANGLE_VERTICES; j++, other++)
	{
		shared += fabs(b->Pos.x - other->Pos.x) < FRAG_SAME_POINT_DISTANCE &&
		          fabs(b->Pos.y - other->Pos.y) < FRAG_SAME_POINT_DISTANCE &&
		          fabs(b->Pos.z - other->Pos.z) < FRAG_SAME_POINT_DISTANCE;
	}
	return shared == 2;
}

float FragMesh::WorkOutFractionRemaining()
{
	long remaining = 0;
	for (int i = 0; i < NumPrimitives; i++)
	{
		FragPrimitive* primitive = Primitives[i];
		FragTriangle*  triangle = primitive->Triangles;
		for (int j = 0; j < primitive->NumTriangles; j++, triangle++)
		{
			if (triangle->Level == triangle->StartLevel)
			{
				remaining++;
			}
		}
	}
	float fraction = (float)remaining / NumTriangles;
	if (fraction < 0.0f)
	{
		return 0.0f;
	}
	if (fraction > 1.0f)
	{
		return 1.0f;
	}
	FractionRemaining = fraction;
	return fraction;
}

FragPrimitive::FragPrimitive(LH3DPrimitive* primitive, LHMatrix* matrix, long sub_mesh, long index)
{
	NumTriangles = primitive->NumTriangles;
	Triangles = new FragTriangle[NumTriangles];
	FragTriangle* triangle = Triangles;
	SubMesh = sub_mesh;
	Primitive = index;
	Material = primitive->GetMaterial();
	LH3DVertex*   vertices = primitive->Vertices;
	LH3DTriangle* triangles = primitive->Triangles;
	float         altitude = LH3DIsland::GetAltitude(matrix->GetPos());
	for (int i = 0; i < NumTriangles; i++)
	{
		triangle->Level = 2;
		LH3DVertex* vertex = &vertices[triangles[i].A];
		TransformPoint(triangle->Vertices[0].Pos, vertex->position, *matrix);
		triangle->Vertices[0].U = vertex->uv.x;
		triangle->Vertices[0].V = vertex->uv.y;
		vertex = &vertices[triangles[i].B];
		TransformPoint(triangle->Vertices[1].Pos, vertex->position, *matrix);
		triangle->Vertices[1].U = vertex->uv.x;
		triangle->Vertices[1].V = vertex->uv.y;
		vertex = &vertices[triangles[i].C];
		TransformPoint(triangle->Vertices[2].Pos, vertex->position, *matrix);
		triangle->Vertices[2].U = vertex->uv.x;
		triangle->Vertices[2].V = vertex->uv.y;
		if (is_melted)
		{
			for (int k = 0; k < FRAG_TRIANGLE_VERTICES; k++)
			{
				float ground = LH3DIsland::GetAltitude(triangle->Vertices[k].Pos);
				triangle->Vertices[k].Pos.y -= altitude - ground;
			}
		}
		float shortest = FRAG_EDGE_SQ_MAX;
		for (int e = 0; e < FRAG_TRIANGLE_VERTICES; e++)
		{
			float length =
				(triangle->Vertices[e].Pos - triangle->Vertices[(e + 1) % FRAG_TRIANGLE_VERTICES].Pos).GetNorm();
			shortest = min(length, shortest);
		}
		if (shortest > FRAG_LEVEL_3_EDGE_SQ)
		{
			triangle->Level = 3;
		}
		else if (shortest > FRAG_LEVEL_2_EDGE_SQ)
		{
			triangle->Level = 2;
		}
		else if (shortest > FRAG_LEVEL_1_EDGE_SQ)
		{
			triangle->Level = 1;
		}
		else
		{
			triangle->Level = 0;
		}
		triangle->StartLevel = triangle->Level;
		for (int n = 0; n < FRAG_TRIANGLE_VERTICES; n++)
		{
			triangle->Neighbours[n] = FRAG_TRIANGLE_NONE;
		}
		triangle++;
	}
}

bool TwoTrisAreConnected(FragTriangle* a, FragTriangle* b)
{
	int         shared = 0;
	FragVertex* vertexA = a->Vertices;
	for (int i = 0; i < FRAG_TRIANGLE_VERTICES; i++, vertexA++)
	{
		FragVertex* vertexB = b->Vertices;
		for (int j = 0; j < FRAG_TRIANGLE_VERTICES; j++, vertexB++)
		{
			shared += fabs(vertexA->Pos.x - vertexB->Pos.x) < FRAG_SAME_POINT_DISTANCE &&
			          fabs(vertexA->Pos.y - vertexB->Pos.y) < FRAG_SAME_POINT_DISTANCE &&
			          fabs(vertexA->Pos.z - vertexB->Pos.z) < FRAG_SAME_POINT_DISTANCE;
		}
	}
	return shared > 1;
}

void FragTriangle::Fragment(FragTriangle* pieces)
{
	int   longest = 2;
	float longestLength = (Vertices[2].Pos - Vertices[0].Pos).GetNorm();
	float length = (Vertices[0].Pos - Vertices[1].Pos).GetNorm();
	if (length > longestLength)
	{
		longestLength = length;
		longest = 0;
	}
	if ((Vertices[1].Pos - Vertices[2].Pos).GetNorm() > longestLength)
	{
		longest = 1;
	}
	FragVertex middle;
	pieces[1].field_0x4c = FRAG_TRIANGLE_NONE;
	pieces[0].field_0x4c = FRAG_TRIANGLE_NONE;
	int         next = (longest + 1) % FRAG_TRIANGLE_VERTICES;
	int         last = (next + 1) % FRAG_TRIANGLE_VERTICES;
	FragVertex* a = &Vertices[longest];
	FragVertex* b = &Vertices[next];
	FragVertex* c = &Vertices[last];
	middle.U = (a->U + b->U) * 0.5f;
	middle.V = (a->V + b->V) * 0.5f;
	middle.Pos = (a->Pos + b->Pos) * 0.5f;
	pieces[0].Level = Level - 1;
	pieces[0].StartLevel = StartLevel - 1;
	pieces[0].Vertices[0] = *a;
	pieces[0].Neighbours[0] = Neighbours[longest];
	pieces[0].Vertices[1] = middle;
	pieces[0].Neighbours[1] = FRAG_TRIANGLE_NONE;
	pieces[0].Vertices[2] = *c;
	pieces[0].Neighbours[2] = Neighbours[last];
	pieces[1].Level = Level - 1;
	pieces[1].StartLevel = StartLevel - 1;
	pieces[1].Vertices[0] = middle;
	pieces[1].Neighbours[0] = Neighbours[longest];
	pieces[1].Vertices[1] = *b;
	pieces[1].Neighbours[1] = Neighbours[next];
	pieces[1].Vertices[2] = *c;
	pieces[1].Neighbours[2] = FRAG_TRIANGLE_NONE;
}

FragPrimitive::~FragPrimitive()
{
	delete[] Triangles;
}

static inline void SetSnowMaterial(LH3DMaterial* material)
{
	LH3DRender::SetMaterial(material, 0);
}

void FragMesh::Draw(LHMatrix* matrix, LHPoint& pos)
{
	FragPrimitive** primitive = Primitives;
	FragPrimitive::g_color = Color;
	FragPrimitive::g_color_spec = Specular;
	for (int i = 0; i < NumPrimitives; i++)
	{
		(*primitive)->Draw(matrix, pos, false);
		primitive++;
	}
	int lastSnowLevel = SnowLevel;
	if (NoSnow)
	{
		SnowLevel = 0;
	}
	else
	{
		if (!SnowLevelFixed)
		{
			int depth = (int)LH3DAtmos::scv->GetDepth(pos) - FRAG_SNOW_DEPTH_OFFSET;
			if (depth < 0)
			{
				depth = 0;
			}
			SnowLevel = depth > 0 ? min(depth, LH3D_OBJECT_MAX_SNOW_LEVEL) : 0;
		}
		int change = LH3DTech::GetGameTimeInc() >> 4;
		if (SnowLevel > lastSnowLevel + change)
		{
			SnowLevel = lastSnowLevel + change;
		}
		if (SnowLevel < lastSnowLevel - change)
		{
			SnowLevel = lastSnowLevel - change;
		}
	}
	if (SnowLevel > LH3D_OBJECT_MIN_SNOW_LEVEL && LH3DAtmos::snowmat != NULL)
	{
		unsigned long zWrite;
		LH3DRender::GetRenderState(D3DRENDERSTATE_ZWRITEENABLE, zWrite);
		LH3DRender::g_b_active_g_alpha_ref = true;
		LH3DRender::g_alpha_ref = LH3D_OBJECT_MAX_SNOW_LEVEL - SnowLevel;
		SetSnowMaterial(LH3DAtmos::snowmat);
		unsigned long alphaBlend;
		unsigned long alphaBlendEnable;
		unsigned long srcBlend;
		unsigned long destBlend;
		unsigned long alphaTest;
		unsigned long zFunc;
		LH3DRender::GetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, alphaBlend);
		LH3DRender::GetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, alphaBlendEnable);
		LH3DRender::GetRenderState(D3DRENDERSTATE_SRCBLEND, srcBlend);
		LH3DRender::GetRenderState(D3DRENDERSTATE_DESTBLEND, destBlend);
		LH3DRender::GetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, alphaTest);
		LH3DRender::GetRenderState(D3DRENDERSTATE_ZFUNC, zFunc);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, TRUE);
		LH3DRender::SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ONE);
		LH3DRender::SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ZERO);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_EQUAL);
		FragPrimitive** shadowPrimitive = Primitives;
		for (int j = 0; j < NumPrimitives; j++)
		{
			(*shadowPrimitive)->Draw(matrix, pos, true);
			shadowPrimitive++;
		}
		LH3DRender::SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, alphaBlend);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, alphaBlendEnable);
		LH3DRender::SetRenderState(D3DRENDERSTATE_SRCBLEND, srcBlend);
		LH3DRender::SetRenderState(D3DRENDERSTATE_DESTBLEND, destBlend);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, alphaTest);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, zFunc);
		LH3DRender::g_b_active_g_alpha_ref = false;
		LH3DRender::g_current_active_material = NULL;
	}
}

void FragMesh::Impact(LHPoint* pos, LHPoint* velocity, float radius, Object* object)
{
	FragPrimitive*  pieces[FRAG_DRAW_BATCH_SIZE];
	int             count = 0;
	FragPrimitive** primitive = Primitives;
	for (int i = 0; i < NumPrimitives; i++)
	{
		count += (*primitive)->Impact(pos, velocity, radius, &pieces[count], object);
		delete *primitive;
		primitive++;
	}
	delete[] Primitives;
	NumPrimitives = count;
	Primitives = new FragPrimitive*[count];
	memcpy(Primitives, pieces, NumPrimitives * sizeof(FragPrimitive*));
	LHPoint noVelocity(0.0f, 0.0f, 0.0f);
	SplitUnconnectedGroups(true, object, noVelocity);
}

void FragMesh::MarkTrianglesNeighbours(FragTriangle* triangle, long group, int* counts)
{
	FragPrimitive** primitives = Primitives;
	for (int i = 0; i < NumPrimitives; i++)
	{
		FragPrimitive* primitive = *primitives;
		FragTriangle*  other = primitive->Triangles;
		for (int j = 0; j < primitive->NumTriangles; j++)
		{
			if (other->Group == FRAG_TRIANGLE_NONE && TwoTrisAreConnected(triangle, other))
			{
				other->Group = group;
				counts[group]++;
				MarkTrianglesNeighbours(other, group, counts);
			}
			other++;
		}
		primitives++;
	}
}

void FragPrimitive::Draw(LHMatrix* matrix, LHPoint& pos, bool snow)
{
	static bool useGlobalColor = true;

	LHPoint       diff = LH3DTech::GetSun() - pos;
	long          numPoints = 0;
	long          numTriangles = 0;
	float         norm = diff.GetNorm();
	LHPoint       light = diff * InverseSquareRoot(norm);
	unsigned long color;
	unsigned long specular;
	LH3DIsland::GetColorAndSpecular(&pos, &color, &specular);
	if (useGlobalColor)
	{
		unsigned long globalColor = g_color;
		unsigned long globalSpecular = g_color_spec;
		if (globalColor != LH3D_COLOR_WHITE || globalSpecular != 0)
		{
			color = ((((((color >> 8) & 0xff0000) * (g_color >> 24) & 0xff00ffff) |
			           ((color >> 8) & 0xff00) * ((g_color >> 16) & 0xff)) &
			              0xffff00ff |
			          ((color >> 8) & 0xff) * ((g_color >> 8) & 0xff)) &
			         0xffffff00) |
			        ((color & 0xff) * (g_color & 0xff) >> 8);
			unsigned long a = (g_color_spec >> 24) + (specular >> 24);
			unsigned long r =
				((g_color_spec >> 16) & LH3D_COLOR_CHANNEL_MAX) + ((specular >> 16) & LH3D_COLOR_CHANNEL_MAX);
			unsigned long g =
				((g_color_spec >> 8) & LH3D_COLOR_CHANNEL_MAX) + ((specular >> 8) & LH3D_COLOR_CHANNEL_MAX);
			unsigned long b = (g_color_spec & LH3D_COLOR_BLUE_MASK) + (specular & LH3D_COLOR_BLUE_MASK);
			if (a >= LH3D_COLOR_CHANNEL_MAX)
			{
				a = LH3D_COLOR_CHANNEL_MAX;
			}
			if (r >= LH3D_COLOR_CHANNEL_MAX)
			{
				r = LH3D_COLOR_CHANNEL_MAX;
			}
			if (g >= LH3D_COLOR_CHANNEL_MAX)
			{
				g = LH3D_COLOR_CHANNEL_MAX;
			}
			if (b >= LH3D_COLOR_CHANNEL_MAX)
			{
				b = LH3D_COLOR_CHANNEL_MAX;
			}
			specular = (((a << 8 | r) << 8 | g) << 8) | b;
		}
	}
	specular = LH3DIsland::GetFogValue(&pos, specular, &color);
	for (int i = 0; i < NumTriangles; i++)
	{
		FragTriangle* triangle = &Triangles[i];
		LHPoint       points[3];
		LHPoint       normal;
		if (matrix != NULL)
		{
			for (int k = 0; k < FRAG_TRIANGLE_VERTICES; k++)
			{
				TransformPointBy(&points[k], triangle->Vertices[k].Pos, matrix);
			}
			normal = (points[1] - points[0]) ^ (points[2] - points[0]);
			float norm = normal.GetNorm();
			normal *= InverseSquareRoot(norm);
		}
		else
		{
			normal = (triangle->Vertices[1].Pos - triangle->Vertices[0].Pos) ^
			         (triangle->Vertices[2].Pos - triangle->Vertices[0].Pos);
			float norm = normal.GetNorm();
			normal *= InverseSquareRoot(norm);
		}
		int brightness = FloatToInt(light.DotProductInline(normal) * (float)LH3D_LIGHT_MAX);
		int backBrightness = -brightness;
		int front;
		if (brightness < 0)
		{
			front = LH3DPrimitive::MIN_LIGHT;
		}
		else
		{
			front = LH3DPrimitive::MIN_LIGHT + ((brightness * (LH3D_LIGHT_MAX - LH3DPrimitive::MIN_LIGHT)) >> 8);
		}
		int back;
		if (backBrightness < 0)
		{
			back = LH3DPrimitive::MIN_LIGHT;
		}
		else
		{
			back = LH3DPrimitive::MIN_LIGHT + ((backBrightness * (LH3D_LIGHT_MAX - LH3DPrimitive::MIN_LIGHT)) >> 8);
		}
		unsigned long frontColor = LH3D_SCALE_COLOR(color, front);
		unsigned long backColor = LH3D_SCALE_COLOR(color, back);
		for (int v = 0; v < FRAG_TRIANGLE_VERTICES; v++)
		{
			float* worldPoint = &TempWorldPoints[numPoints + v].x;
			if (matrix != NULL)
			{
				worldPoint[0] = points[v].x;
				worldPoint[1] = points[v].y;
				worldPoint[2] = points[v].z;
				LHPoint backPoint = points[v] - normal * FRAG_THICKNESS;
				worldPoint[FRAG_TRIANGLE_VERTICES * FRAG_POINT_FLOATS] = backPoint.x;
				worldPoint[FRAG_TRIANGLE_VERTICES * FRAG_POINT_FLOATS + 1] = backPoint.y;
				worldPoint[FRAG_TRIANGLE_VERTICES * FRAG_POINT_FLOATS + 2] = backPoint.z;
			}
			else
			{
				worldPoint[0] = triangle->Vertices[v].Pos.x;
				worldPoint[1] = triangle->Vertices[v].Pos.y;
				worldPoint[2] = triangle->Vertices[v].Pos.z;
				LHPoint backPoint = triangle->Vertices[v].Pos - normal * FRAG_THICKNESS;
				worldPoint[FRAG_TRIANGLE_VERTICES * FRAG_POINT_FLOATS] = backPoint.x;
				worldPoint[FRAG_TRIANGLE_VERTICES * FRAG_POINT_FLOATS + 1] = backPoint.y;
				worldPoint[FRAG_TRIANGLE_VERTICES * FRAG_POINT_FLOATS + 2] = backPoint.z;
			}
			TempColors[(numPoints + v) * FRAG_COLOURS_PER_POINT] = LH3DColor(frontColor);
			TempColors[(numPoints + v + FRAG_TRIANGLE_VERTICES) * FRAG_COLOURS_PER_POINT] = LH3DColor(backColor);
			TempColors[(numPoints + v + FRAG_TRIANGLE_VERTICES) * FRAG_COLOURS_PER_POINT + 1] = LH3DColor(specular);
			TempColors[(numPoints + v) * FRAG_COLOURS_PER_POINT + 1] = LH3DColor(specular);
			if (snow)
			{
				float z = TempWorldPoints[numPoints + v].z;
				float t = TempWorldPoints[numPoints + v].y * FRAG_SNOW_V_SLANT + z + FRAG_SNOW_V_OFFSET;
				float s = z * FRAG_SNOW_U_SLANT + TempWorldPoints[numPoints + v].x;
				s -= (int)s + FRAG_SNOW_UV_BIAS;
				t -= (int)t + FRAG_SNOW_UV_BIAS;
				float snowV = (t - (int)t) * FRAG_SNOW_UV_SCALE + normal.x;
				TempUV[(numPoints + v) * FRAG_UV_FLOATS] = (s - (int)s) * FRAG_SNOW_UV_SCALE + normal.y;
				TempUV[(numPoints + v) * FRAG_UV_FLOATS + 1] = snowV;
				TempUV[(numPoints + v + FRAG_TRIANGLE_VERTICES) * FRAG_UV_FLOATS] = 0.0f;
				TempUV[(numPoints + v + FRAG_TRIANGLE_VERTICES) * FRAG_UV_FLOATS + 1] = snowV;
			}
			else
			{
				TempUV[(numPoints + v) * FRAG_UV_FLOATS] = triangle->Vertices[v].U;
				TempUV[(numPoints + v) * FRAG_UV_FLOATS + 1] = triangle->Vertices[v].V;
				TempUV[(numPoints + v + FRAG_TRIANGLE_VERTICES) * FRAG_UV_FLOATS] = triangle->Vertices[v].U;
				TempUV[(numPoints + v + FRAG_TRIANGLE_VERTICES) * FRAG_UV_FLOATS + 1] = triangle->Vertices[v].V;
			}
			TempTriangles[numTriangles * FRAG_TRIANGLE_VERTICES + v] = numPoints + v;
			if (FragMesh::DoBacks)
			{
				TempTriangles[(numTriangles + 1) * FRAG_TRIANGLE_VERTICES + v] =
					numPoints + FRAG_POINTS_PER_TRIANGLE - 1 - v;
			}
		}
		numPoints += FRAG_POINTS_PER_TRIANGLE;
		numTriangles += FragMesh::DoBacks + 1;
		if (FragMesh::DoThickness)
		{
			for (int e = 0; e < FRAG_TRIANGLE_VERTICES; e++)
			{
				if (triangle->Neighbours[e] == FRAG_TRIANGLE_NONE)
				{
					int next = (e + 1) % FRAG_TRIANGLE_VERTICES;
					TempTriangles[numTriangles * FRAG_TRIANGLE_VERTICES] = numPoints + e - FRAG_POINTS_PER_TRIANGLE;
					TempTriangles[numTriangles * FRAG_TRIANGLE_VERTICES + 1] = numPoints + e - FRAG_TRIANGLE_VERTICES;
					TempTriangles[numTriangles * FRAG_TRIANGLE_VERTICES + 2] =
						numPoints + next - FRAG_POINTS_PER_TRIANGLE;
					numTriangles++;
					TempTriangles[numTriangles * FRAG_TRIANGLE_VERTICES] = numPoints + next - FRAG_POINTS_PER_TRIANGLE;
					TempTriangles[numTriangles * FRAG_TRIANGLE_VERTICES + 1] = numPoints + e - FRAG_TRIANGLE_VERTICES;
					TempTriangles[numTriangles * FRAG_TRIANGLE_VERTICES + 2] =
						numPoints + next - FRAG_TRIANGLE_VERTICES;
					numTriangles++;
				}
			}
		}
		if (numPoints >= FRAG_DRAW_BATCH_SIZE || numTriangles >= FRAG_DRAW_BATCH_SIZE)
		{
			LH3DTech::Draw3DWorldTriangleSpecular(numPoints, TempWorldPoints, TempColors, TempUV, numTriangles,
			                                      TempTriangles, snow ? NULL : Material);
			numTriangles = 0;
			numPoints = 0;
		}
	}
	if (numTriangles != 0)
	{
		LH3DTech::Draw3DWorldTriangleSpecular(numPoints, TempWorldPoints, TempColors, TempUV, numTriangles,
		                                      TempTriangles, snow ? NULL : Material);
	}
}

void FragPrimitive::FixAttachedEdges()
{
	for (int i = 0; i < NumTriangles; i++)
	{
		for (int k = 0; k < FRAG_TRIANGLE_VERTICES; k++)
		{
			Triangles[i].Neighbours[k] = FRAG_TRIANGLE_NONE;
		}
	}
	FragTriangle* triangle = Triangles;
	for (int j = 0; j < NumTriangles; j++)
	{
		FragTriangle* other = Triangles;
		for (int o = 0; o < NumTriangles; o++)
		{
			if (o != j)
			{
				if (triangle_shares_with(&triangle->Vertices[0], &triangle->Vertices[1], other))
				{
					triangle->Neighbours[0] = o;
				}
				if (triangle_shares_with(&triangle->Vertices[1], &triangle->Vertices[2], other))
				{
					triangle->Neighbours[1] = o;
				}
				if (triangle_shares_with(&triangle->Vertices[2], &triangle->Vertices[0], other))
				{
					triangle->Neighbours[2] = o;
				}
			}
			other++;
		}
		triangle++;
	}
}

void FragTriangle::AddToPrimitive(LHPoint* pos, LHPoint* direction, float radius, long depth,
                                  FragTriangle* old_triangles, FragTriangle* new_triangles)
{
	FragTriangle pieces[2];
	int          hits = GetNumberHit(pos, direction, radius);
	if (Level == 0)
	{
		switch (hits)
		{
		case 1:
			hits = 0;
			break;
		case 2:
			hits = 3;
			break;
		}
	}
	switch (hits)
	{
	case 0:
		if (num_in_old_primitive < FRAG_MAX_SORTED_TRIANGLES)
		{
			old_triangles[num_in_old_primitive++] = *this;
		}
		break;
	case 1:
	case 2:
		Fragment(pieces);
		pieces[0].AddToPrimitive(pos, direction, radius, depth + 1, old_triangles, new_triangles);
		pieces[1].AddToPrimitive(pos, direction, radius, depth + 1, old_triangles, new_triangles);
		break;
	case 3:
		if (num_in_new_primitive < FRAG_MAX_SORTED_TRIANGLES)
		{
			new_triangles[num_in_new_primitive++] = *this;
		}
		break;
	}
}

FragPrimitive::FragPrimitive(FragTriangle* triangles, long count, LH3DMaterial* material, long sub_mesh, long index)
{
	SubMesh = sub_mesh;
	Primitive = index;
	NumTriangles = count;
	Triangles = new FragTriangle[count];
	memcpy(Triangles, triangles, count * sizeof(FragTriangle));
	Material = material;
}

int FragTriangle::GetNumberHit(LHPoint* pos, LHPoint* direction, float radius)
{
	int     hits = 0;
	LHPoint normal = *direction;
	normal.Normalize();
	for (int i = 0; i < FRAG_TRIANGLE_VERTICES; i++)
	{
		LHPoint closest = *pos + normal * ((Vertices[i].Pos - *pos) * normal);
		if ((closest - Vertices[i].Pos).GetNorme() < radius)
		{
			hits++;
		}
	}
	return hits;
}
