#include <math.h>   /* For fabs */
#include <stddef.h> /* For NULL */
#include <string.h> /* For memcpy */

#include <Black/ViscousLiquid.h>

#include "LH3DAtmos.h"     /* For LH3DAtmos */
#include "LH3DIsland.h"    /* For LH3DIsland */
#include "LH3DObject.h"    /* For LH3DObject */
#include "LH3DPrimitive.h" /* For LH3DPrimitive */
#include "LH3DRender.h"    /* For LH3DRender */
#include "LH3DSubMesh.h"   /* For LH3DSubMesh */
#include "LH3DTech.h"      /* For LH3DTech */
#include "SnowCover.h"     /* For SnowCover */

// BW1W120 00c371a8 BW1M119 011ceb04 (LHCombined Release)
int FragMesh::DoThickness = 1;
// BW1W120 00c371ac BW1M119 011ceb08 (LHCombined Release)
int FragMesh::DoBacks = 1;
// BW1W120 00c371b0 BW1M119 011ceb0c (LHCombined Release)
unsigned long FragPrimitive::g_color = 0xffffffff;
// BW1W120 00e9a0f8 BW1M119 011f7108 (LHCombined Release)
unsigned long FragPrimitive::g_color_spec;

// BW1W120 00e920e8 BW1M119 011f710c (LHCombined Release)
int is_melted;
// BW1W120 00e920ec BW1M119 011f7110 (LHCombined Release)
long num_in_old_primitive;
// BW1W120 00e920f0 BW1M119 011f7114 (LHCombined Release)
long num_in_new_primitive;
// BW1W120 00e920f4 BW1M119 011f7118 (LHCombined Release)
float TempUV[2048];
// BW1W120 00e940f4 BW1M119 011f9118 (LHCombined Release)
long TempTriangles[1024];
// BW1W120 00e950f4 BW1M119 011fa118 (LHCombined Release)
LH3DColor TempColors[2048];
// BW1W120 00e970f8 BW1M119 011fc118 (LHCombined Release)
LHPoint TempWorldPoints[1024];

void FragMesh::SetToZero()
{
	FractionRemaining = 0.0f;
	Color = 0xffffffff;
	Specular = 0;
	SnowLevel = 0;
	KeepSnowLevel = false;
	NoSnow = false;
}

FragMesh::FragMesh(LH3DObject* object)
{
	FractionRemaining = 1.0f;
	SnowLevel = object->SnowLevel;
	LHMatrix matrix;
	matrix._11 = object->matrix._11;
	matrix._12 = object->matrix._12;
	matrix._13 = object->matrix._13;
	matrix._21 = object->matrix._21;
	matrix._22 = object->matrix._22;
	matrix._23 = object->matrix._23;
	matrix._31 = object->matrix._31;
	matrix._32 = object->matrix._32;
	matrix._33 = object->matrix._33;
	matrix._41 = object->matrix._41;
	matrix._42 = object->matrix._42;
	matrix._43 = object->matrix._43;
	LastHitter = NULL;
	int submeshCount = object->GetMesh()->GetSubmeshCount();
	count = 0;
	LH3DSubMesh** submeshes = object->GetMesh()->GetListPtrSubmesh();
	LH3DSubMesh** submeshPtr = submeshes;
	for (int i = 0; i < submeshCount; i++)
	{
		LH3DSubMesh* submesh = *submeshPtr;
		if ((submesh->GetLod() & LH3D_MESH_LOD_NEAR) && submesh->GetStatus() == 0)
		{
			count += submesh->GetPrimitiveCount();
		}
		submeshPtr++;
	}
	primitives = new FragPrimitive*[count];
	TriangleCount = 0;
	is_melted = object->IsStaticMorphable();
	int primitiveCount = 0;
	submeshes = object->GetMesh()->GetListPtrSubmesh();
	for (int j = 0; j < submeshCount; j++)
	{
		LH3DSubMesh* submesh = submeshes[j];
		if ((submesh->GetLod() & LH3D_MESH_LOD_NEAR) && submesh->GetStatus() == 0)
		{
			LH3DPrimitive** list = submesh->primitives_;
			int             n = submesh->NumPrimitives;
			for (int k = 0; k < n; k++)
			{
				primitives[primitiveCount] = new FragPrimitive(*list, &matrix, j, k);
				TriangleCount += primitives[primitiveCount]->TriangleCount;
				primitiveCount++;
				list++;
			}
		}
	}
}

FragMesh::~FragMesh()
{
	for (int i = 0; i < count; i++)
	{
		FragPrimitive* primitive = primitives[i];
		if (primitive != NULL)
		{
			delete primitive;
		}
	}
	delete primitives;
}

// BW1W120 007f7120 BW1M119 null

bool32_t TriangleUsesVertex(int vertex_index, LH3DTriangle* triangle)
{
	if (vertex_index != triangle->A && vertex_index != triangle->B && vertex_index != triangle->C)
	{
		return false;
	}
	return true;
}

bool32_t triangle_shares_with(FragVertex* a, FragVertex* b, FragTriangle* triangle)
{
	int         matches = 0;
	FragVertex* vertex = triangle->vertices;
	for (int i = 0; i < 3; i++)
	{
		matches += fabs(a->Pos.x - vertex->Pos.x) < 0.01f && fabs(a->Pos.y - vertex->Pos.y) < 0.01f &&
		           fabs(a->Pos.z - vertex->Pos.z) < 0.01f;
		vertex++;
	}
	if (matches == 0)
	{
		return false;
	}
	vertex = triangle->vertices;
	for (int j = 0; j < 3; j++)
	{
		matches += fabs(b->Pos.x - vertex->Pos.x) < 0.01f && fabs(b->Pos.y - vertex->Pos.y) < 0.01f &&
		           fabs(b->Pos.z - vertex->Pos.z) < 0.01f;
		vertex++;
	}
	return matches == 2;
}

float FragMesh::WorkOutFractionRemaining()
{
	int remaining = 0;
	for (int i = 0; i < count; i++)
	{
		FragPrimitive* primitive = primitives[i];
		FragTriangle*  triangle = primitive->triangle;
		for (int j = 0; j < primitive->TriangleCount; j++)
		{
			if (triangle[j].Level == triangle[j].OriginalLevel)
			{
				remaining++;
			}
		}
	}
	float fraction = (float)remaining / TriangleCount;
	if (!(fraction >= 0.0f))
	{
		return 0.0f;
	}
	if (!(fraction <= 1.0f))
	{
		return 1.0f;
	}
	FractionRemaining = fraction;
	return fraction;
}

FragPrimitive::FragPrimitive(LH3DPrimitive* primitive, LHMatrix* matrix, long submesh_index, long primitive_index)
{
	TriangleCount = primitive->NumTriangles;
	triangle = new FragTriangle[TriangleCount];
	SubmeshIndex = submesh_index;
	PrimitiveIndex = primitive_index;
	Lh3dPrimitive = primitive;
	LH3DMapCoords coords(matrix->m[9], matrix->m[11]);
	float         originAltitude = LH3DIsland::GetAltitude(coords);
	for (int i = 0; i < TriangleCount; i++)
	{
		FragTriangle* tri = &triangle[i];
		tri->Level = 2;
		LH3DVertex& vertexA = primitive->Vertices[primitive->Triangles[i].GetA()];
		LHMATRIX_TRANSFORM_POINT(tri->vertices[0].Pos, vertexA.position, *matrix);
		tri->vertices[0].Uv.x = vertexA.uv.x;
		tri->vertices[0].Uv.y = vertexA.uv.y;
		LH3DVertex& vertexB = primitive->Vertices[primitive->Triangles[i].GetB()];
		LHMATRIX_TRANSFORM_POINT(tri->vertices[1].Pos, vertexB.position, *matrix);
		tri->vertices[1].Uv.x = vertexB.uv.x;
		tri->vertices[1].Uv.y = vertexB.uv.y;
		LH3DVertex& vertexC = primitive->Vertices[primitive->Triangles[i].GetC()];
		LHMATRIX_TRANSFORM_POINT(tri->vertices[2].Pos, vertexC.position, *matrix);
		tri->vertices[2].Uv.x = vertexC.uv.x;
		tri->vertices[2].Uv.y = vertexC.uv.y;
		if (is_melted)
		{
			for (int v = 0; v < 3; v++)
			{
				LH3DMapCoords vertexCoords(tri->vertices[v].Pos.x, tri->vertices[v].Pos.z);
				tri->vertices[v].Pos.y -= originAltitude - LH3DIsland::GetAltitude(vertexCoords);
			}
		}
		float minDist2 = 1000000.0f;
		for (int j = 0; j < 3; j++)
		{
			int   other = (j + 1) % 3;
			float dx = tri->vertices[j].Pos.x - tri->vertices[other].Pos.x;
			float dy = tri->vertices[j].Pos.y - tri->vertices[other].Pos.y;
			float dz = tri->vertices[j].Pos.z - tri->vertices[other].Pos.z;
			float dist2 = dx * dx + dy * dy + dz * dz;
			if (dist2 < minDist2)
			{
				minDist2 = dist2;
			}
		}
		if (minDist2 <= 32.0f)
		{
			if (minDist2 <= 8.0f)
			{
				if (minDist2 <= 2.0f)
				{
					tri->Level = 0;
				}
				else
				{
					tri->Level = 1;
				}
			}
			else
			{
				tri->Level = 2;
			}
		}
		else
		{
			tri->Level = 3;
		}
		tri->OriginalLevel = tri->Level;
		tri->neighbours[0] = -1;
		tri->neighbours[1] = -1;
		tri->neighbours[2] = -1;
	}
}

bool TwoTrisAreConnected(FragTriangle* a, FragTriangle* b)
{
	int         matches = 0;
	FragVertex* vertexA = a->vertices;
	for (int i = 0; i < 3; i++)
	{
		FragVertex* vertexB = b->vertices;
		for (int j = 0; j < 3; j++)
		{
			matches += fabs(vertexA->Pos.x - vertexB->Pos.x) < 0.01f && fabs(vertexA->Pos.y - vertexB->Pos.y) < 0.01f &&
			           fabs(vertexA->Pos.z - vertexB->Pos.z) < 0.01f;
			vertexB++;
		}
		vertexA++;
	}
	return matches > 1;
}

void FragTriangle::Fragment(FragTriangle* result)
{
	LHPoint edge20 = vertices[2].Pos - vertices[0].Pos;
	float   length20 = edge20 * edge20;
	LHPoint edge01 = vertices[0].Pos - vertices[1].Pos;
	float   length01 = edge01 * edge01;
	float   longestLength = length20;
	int     longestEdge = 2;
	if (length20 < length01)
	{
		longestEdge = 0;
		longestLength = length01;
	}
	LHPoint edge12 = vertices[1].Pos - vertices[2].Pos;
	if (longestLength < edge12 * edge12)
	{
		longestEdge = 1;
	}
	result[1].Index = result[0].Index = -1;
	int     nextVertex = (longestEdge + 1) % 3;
	int     otherVertex = (nextVertex + 1) % 3;
	LHPoint midpointPos = (vertices[longestEdge].Pos + vertices[nextVertex].Pos) * 0.5f;
	float   midpointU = (vertices[longestEdge].Uv.x + vertices[nextVertex].Uv.x) * 0.5f;
	float   midpointV = (vertices[longestEdge].Uv.y + vertices[nextVertex].Uv.y) * 0.5f;
	result[0].Level = Level - 1;
	result[0].OriginalLevel = OriginalLevel - 1;
	result[0].vertices[0] = vertices[longestEdge];
	result[0].neighbours[0] = neighbours[longestEdge];
	result[0].vertices[1].Pos = midpointPos;
	result[0].vertices[1].Uv.x = midpointU;
	result[0].vertices[1].Uv.y = midpointV;
	result[0].neighbours[1] = -1;
	result[0].vertices[2] = vertices[otherVertex];
	result[0].neighbours[2] = neighbours[otherVertex];
	result[1].Level = Level - 1;
	result[1].vertices[0].Pos = midpointPos;
	result[1].vertices[0].Uv.x = midpointU;
	result[1].vertices[0].Uv.y = midpointV;
	result[1].OriginalLevel = OriginalLevel - 1;
	result[1].neighbours[0] = neighbours[longestEdge];
	result[1].vertices[1] = vertices[nextVertex];
	result[1].neighbours[1] = neighbours[nextVertex];
	result[1].vertices[2] = vertices[otherVertex];
	result[1].neighbours[2] = -1;
}

FragPrimitive::~FragPrimitive()
{
	delete triangle;
}

void FragMesh::Draw(LHMatrix* matrix, LHPoint& pos)
{
	FragPrimitive::g_color = Color;
	FragPrimitive::g_color_spec = Specular;
	FragPrimitive** primitive = primitives;
	for (int i = 0; i < count; i++)
	{
		(*primitive)->Draw(matrix, pos, false);
		primitive++;
	}
	int oldSnowLevel = SnowLevel;
	if (NoSnow)
	{
		SnowLevel = 0;
	}
	else
	{
		if (!KeepSnowLevel)
		{
			int depth = (int)LH3DAtmos::scv->GetDepth(pos) - 20;
			CLAMP(depth, 0, LH3D_OBJECT_MAX_SNOW_LEVEL);
			SnowLevel = depth;
		}
		int step = LH3DTech::GetGameTimeInc() >> 4;
		if (SnowLevel > oldSnowLevel + step)
		{
			SnowLevel = oldSnowLevel + step;
		}
		if (SnowLevel < oldSnowLevel - step)
		{
			SnowLevel = oldSnowLevel - step;
		}
	}
	if (SnowLevel > LH3D_OBJECT_MIN_SNOW_LEVEL && LH3DAtmos::snowmat != NULL)
	{
		unsigned long zWriteEnable;
		LH3DRender::GetRenderState(D3DRENDERSTATE_ZWRITEENABLE, zWriteEnable);
		LH3DRender::g_b_active_g_alpha_ref = true;
		LH3DRender::g_alpha_ref = LH3D_OBJECT_MAX_SNOW_LEVEL - SnowLevel;
		LH3DRender::SetMaterial(LH3DAtmos::snowmat, 0);
		unsigned long alphaBlendEnable;
		unsigned long alphaBlendEnable2;
		unsigned long srcBlend;
		unsigned long destBlend;
		unsigned long alphaTestEnable;
		unsigned long zFunc;
		LH3DRender::GetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, alphaBlendEnable);
		LH3DRender::GetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, alphaBlendEnable2);
		LH3DRender::GetRenderState(D3DRENDERSTATE_SRCBLEND, srcBlend);
		LH3DRender::GetRenderState(D3DRENDERSTATE_DESTBLEND, destBlend);
		LH3DRender::GetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, alphaTestEnable);
		LH3DRender::GetRenderState(D3DRENDERSTATE_ZFUNC, zFunc);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, true);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, true);
		LH3DRender::SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ONE);
		LH3DRender::SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ZERO);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_EQUAL);
		primitive = primitives;
		for (int j = 0; j < count; j++)
		{
			(*primitive)->Draw(matrix, pos, true);
			primitive++;
		}
		LH3DRender::SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, alphaBlendEnable);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, alphaBlendEnable2);
		LH3DRender::SetRenderState(D3DRENDERSTATE_SRCBLEND, srcBlend);
		LH3DRender::SetRenderState(D3DRENDERSTATE_DESTBLEND, destBlend);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, alphaTestEnable);
		LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, zFunc);
		LH3DRender::g_b_active_g_alpha_ref = false;
		LH3DRender::g_current_active_material = NULL;
	}
}

void FragMesh::Impact(LHPoint* pos, LHPoint* velocity, float radius, Object* object)
{
	FragPrimitive*  fragments[256];
	int             fragmentCount = 0;
	FragPrimitive** primitive = primitives;
	for (int i = 0; i < count; i++)
	{
		fragmentCount += (*primitive)->Impact(pos, velocity, radius, &fragments[fragmentCount], object);
		delete *primitive;
		primitive++;
	}
	delete primitives;
	count = fragmentCount;
	primitives = new FragPrimitive*[count];
	memcpy(primitives, fragments, count * sizeof(FragPrimitive*));
	LHPoint zero;
	zero.x = 0.0f;
	zero.y = 0.0f;
	zero.z = 0.0f;
	SplitUnconnectedGroups(true, object, zero);
}

void FragMesh::MarkTrianglesNeighbours(FragTriangle* triangle, long group, int* counts)
{
	FragPrimitive** primitive = primitives;
	for (int i = 0; i < count; i++)
	{
		FragPrimitive* prim = *primitive;
		FragTriangle*  tri = prim->triangle;
		for (int j = 0; j < prim->TriangleCount; j++)
		{
			if (tri->Group == -1 && TwoTrisAreConnected(triangle, tri))
			{
				tri->Group = group;
				counts[group]++;
				MarkTrianglesNeighbours(tri, group, counts);
			}
			tri++;
		}
		primitive++;
	}
}

void FragPrimitive::FixAttachedEdges()
{
	for (int i = 0; i < TriangleCount; i++)
	{
		for (int edge = 0; edge < 3; edge++)
		{
			triangle[i].neighbours[edge] = -1;
		}
	}
	FragTriangle* tri = triangle;
	for (int triIndex = 0; triIndex < TriangleCount; triIndex++)
	{
		FragTriangle* other = triangle;
		for (int otherIndex = 0; otherIndex < TriangleCount; otherIndex++)
		{
			if (otherIndex != triIndex)
			{
				if (triangle_shares_with(&tri->vertices[0], &tri->vertices[1], other))
				{
					tri->neighbours[0] = otherIndex;
				}
				if (triangle_shares_with(&tri->vertices[1], &tri->vertices[2], other))
				{
					tri->neighbours[1] = otherIndex;
				}
				if (triangle_shares_with(&tri->vertices[2], &tri->vertices[0], other))
				{
					tri->neighbours[2] = otherIndex;
				}
			}
			other++;
		}
		tri++;
	}
}

void FragTriangle::AddToPrimitive(LHPoint* pos, LHPoint* velocity, float radius, long depth,
                                  FragTriangle* old_triangles, FragTriangle* new_triangles)
{
	FragTriangle triangles[2];
	int          numHit = GetNumberHit(pos, velocity, radius);
	if (Level == 0)
	{
		switch (numHit)
		{
		case 1:
			numHit = 0;
			break;
		case 2:
			numHit = 3;
			break;
		}
	}
	switch (numHit)
	{
	case 0:
		if (num_in_old_primitive < 2048)
		{
			old_triangles[num_in_old_primitive] = *this;
			num_in_old_primitive++;
		}
		break;
	case 1:
	case 2:
		Fragment(triangles);
		triangles[0].AddToPrimitive(pos, velocity, radius, depth + 1, old_triangles, new_triangles);
		triangles[1].AddToPrimitive(pos, velocity, radius, depth + 1, old_triangles, new_triangles);
		break;
	case 3:
		if (num_in_new_primitive < 2048)
		{
			new_triangles[num_in_new_primitive] = *this;
			num_in_new_primitive++;
		}
		break;
	}
}

FragPrimitive::FragPrimitive(FragTriangle* triangles, long triangle_count, LH3DMaterial* material, long submesh_index,
                             long primitive_index)
{
	SubmeshIndex = submesh_index;
	PrimitiveIndex = primitive_index;
	TriangleCount = triangle_count;
	triangle = new FragTriangle[triangle_count];
	memcpy(triangle, triangles, triangle_count * sizeof(FragTriangle));
	Lh3dPrimitive = (LH3DPrimitive*)material;
}

int FragTriangle::GetNumberHit(LHPoint* pos, LHPoint* velocity, float radius)
{
	int     hits = 0;
	LHPoint direction = *velocity;
	direction.SetLength(1.0f);
	for (int i = 0; i < 3; i++)
	{
		LHPoint toVertex = vertices[i].Pos - *pos;
		float   along = toVertex * direction;
		LHPoint closest = *pos + direction * along;
		LHPoint diff = closest - vertices[i].Pos;
		if (sqrtf(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z) < radius)
		{
			hits++;
		}
	}
	return hits;
}
