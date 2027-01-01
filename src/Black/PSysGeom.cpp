#include "PSysGeom.h"
#include <math.h>                                         /* For log, pow, sinf, sqrt */
#include <string>                                         /* For std::string */
#include <Lionhead/LH3DLib/development/LH3DBoundingBox.h> /* For struct LH3DBoundingBox */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>      /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>   /* For struct LH3DMapCoords */
#include <Lionhead/LH3DLib/development/LH3DMath.h>        /* For TWO_PI, PI_F */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>    /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DRender.h>      /* For LH3DRender::CreateMaterial */
#include <Lionhead/LH3DLib/development/LHMatrix.h>        /* For struct LHMatrix */
#include <Lionhead/LH3DLib/development/LHPlane.h>         /* For struct LHPlane */
#include "GJMesh.h"                                       /* For class GJMesh */
#include "GJPrimitive.h"                                  /* For class GJPrimitive, struct UVCoord */
#include "GJUtils.h"                                      /* For GJUtils, boundf */
#include "Player.h"                                       /* For class GPlayer */
#ifndef VERSION_BW1WCI
#include "ParticleConstants.h"
#include "GameTimeConstants.h"
#endif
#include "HalfLifeConstants.h"
#include "PSysAtomCore.h" /* For class AtomCore, class AtomCollection */
#include "PSysManager.h"  /* For class PSysManager */
#include "PSysPCreator.h" /* For class RenderParticleGJMeshRotatingUV */
#include "PSysRules.h"    /* For class ZR_SurfRevol, class UR_RingSpin */

#define SURF_REVOL_TEXTURE_SIZE 256.0f

// BW1W120 inlined BW1M119 inlined
static inline float InterpolateInRange(float value, float low, float high, float value_at_low, float value_at_high)
{
	if (value >= low && value <= high)
	{
		return value_at_low + (value - low) * (value_at_high - value_at_low) / (high - low);
	}
	else if (value < low)
	{
		return value_at_low;
	}
	else
	{
		return value_at_high;
	}
}

void TestDisk::Eval(float value, float* x, float* y) const
{
	*x = value;
	*y = 0.0f;
}

void CreateSurfaceRevolution(GJMesh* mesh, long num_u, long num_v, const FuncT& profile, bool fade_alphas,
                             float fade_in, float fade_out, bool change_specular, const LH3DColor& specular)
{
	float vStep = 1.0f / ((float)num_v - 1.0f);
	float uStep = 1.0f / ((float)num_u - 1.0f);

	mesh->SubMeshes.SetSize(1);
	mesh->SubMeshes[0].Primitives.SetSize(1);
	GJPrimitive& primitive = mesh->SubMeshes[0].Primitives[0];

	long numVertices = num_u * num_v;
	primitive.Positions.SetSize(numVertices);
	primitive.UVs.SetSize(numVertices);
	primitive.Colours.SetSize(numVertices);
	primitive.Speculars.SetSize(numVertices);

	for (long row = 0; row < num_v; row++)
	{
		float   v = row * vStep;
		LHPoint point;
		point.z = 0.0f;
		profile.Eval(v, &point.x, &point.y);

		uint32_t  rowSpecular = 0;
		LH3DColor rowColour;
		if (fade_alphas)
		{
			float brightness = 1.0f;
			float alpha = 1.0f;
			if (v < fade_in)
			{
				brightness = InterpolateInRange(v, 0.0f, fade_in, 0.0f, 1.0f);
				alpha = 1.0f;
			}
			else if (v > 1.0f - fade_out)
			{
				alpha = InterpolateInRange(v, 1.0f - fade_out, 1.0f, 1.0f, 0.0f);
				brightness = 1.0f;
			}
			uint8_t grey = (uint8_t)(brightness * 255.0f);
			rowColour = LH3DColor(grey, grey, grey, (uint8_t)(alpha * 255.0f));
			uint8_t darkness = (uint8_t)((1.0f - brightness) * 255.0f);
			if (change_specular)
			{
				rowSpecular = LH3D_SCALE_COLOR(*(const uint32_t*)&specular, darkness);
			}
		}
		else
		{
			rowColour = LH3DColor(255, 255, 255, 255);
		}

		for (long column = 0; column < num_u; column++)
		{
			long     index = row * num_u + column;
			float    u = column * uStep;
			LHMatrix matrix;
			matrix.SetRotationY(u * TWO_PI);
			primitive.Positions[index] = matrix * point;
			primitive.UVs[index] = UVCoord(u, v);
			primitive.Colours[index] = rowColour;
			primitive.Speculars[index] = LH3DColor(rowSpecular);
		}
	}

	primitive.Triangles.SetSize((num_u - 1) * 2 * (num_v - 1));
	long triangle = 0;
	for (long strip = 0; strip < num_v - 1; strip++)
	{
		for (long column = 0; column < num_u - 1; column++)
		{
			long           corner = strip * num_u + column;
			long           above = (strip + 1) * num_u + column;
			SLONGTriangle& first = primitive.Triangles[triangle++];
			first.A = above;
			first.B = corner;
			first.C = above + 1;
			SLONGTriangle& second = primitive.Triangles[triangle++];
			second.A = above + 1;
			second.B = corner;
			second.C = corner + 1;
		}
	}
}

void ScaleUVs(GJVector<UVCoord>* uvs, float scale_u, float scale_v)
{
	for (long i = 0; i < uvs->Size; i++)
	{
		uvs->Data[i].U = scale_u * uvs->Data[i].U;
		uvs->Data[i].V = scale_v * uvs->Data[i].V;
	}
}

void ZR_SurfRevol::OffsetUVs(const GJVector<UVCoord>& base_uvs, long num_u, long num_v, GJVector<UVCoord>* uvs,
                             float phase) const
{
	long row;
	long column;
	long index = 0;
	for (row = 0; row < num_v; row++)
	{
		float remaining = 1.0f - (float)row / ((float)num_v - 1.0f);
		float shift = remaining * remaining;
		for (column = 0; column < num_u; column++)
		{
			uvs->Data[index].U = shift * MaxUVChange * phase + base_uvs.Data[index].U;
			index++;
		}
	}
}

void ZR_SurfRevol::OffsetVertices(const GJVector<LHPoint>& base_positions, long num_u, long num_v,
                                  GJVector<LHPoint>* positions, float phase) const
{
	long index = 0;
	for (long row = 0; row < num_v; row++)
	{
		LHMatrix matrix;
		matrix.SetIdentity();
		float v = (float)row / ((float)num_v - 1.0f);
		matrix.PostRotateY(v * MaxVertexChange * phase);
		for (long column = 0; column < num_u; column++)
		{
			positions->Data[index] = base_positions.Data[index];
			matrix.TransformVector(positions->Data[index]);
			index++;
		}
	}
}

ZR_SurfRevol::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	Material = NULL;
	Particle = NULL;
	NumV = 0;
	NumU = 0;
	field_0x5c = 0.0f;
	FirstUpdate = true;
}

ZR_SurfRevol::CollectionData::~CollectionData()
{
	if (Material != NULL)
	{
		Material->Release();
	}
}

ZR_SurfRevol::ZR_SurfRevol(PersistentOwner* owner) : AtomCreateRule(owner)
{
	UseAdditiveAlpha = false;
	MaterialUpdateZBuffer = false;
	MaterialSetDoubleSided = true;
	MaterialApplyToMesh = true;
	MaterialUseTextureAlpha = true;
	FunctionIndex = 0;
	ColorA = ColorR = ColorG = ColorB = 255;
	SpecColorR = SpecColorG = SpecColorB = 0;
	UseLighting = true;
	TextureHeight = 256;
	TextureWidth = 256;
	SpeedU = 0.1f;
	SpeedV = 0.1f;
	NumU = 10;
	NumV = 10;
	UseSphere = true;
	FadeAlphas = false;
	ChangeSpecColor = true;
	MaxUVChange = 1.0f;
	MaxVertexChange = 1.0f;
	ChangeFrequency = 1.0f;
	AlphaFadeIn = 0.4f;
	AlphaFadeOut = 0.4f;
	field_0x80 = 10.0f;
	Scale = 1.0f;
	ClampToLandscape = false;
	DoRaiseAboveLandscape = false;
	HeightAboveLandscape = 0.0f;
	RaiseAboveLandscapeRadius = 0.0f;
}

ZR_SurfRevol::~ZR_SurfRevol() {}

bool ZR_SurfRevol::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);

	if (data->FirstUpdate)
	{
		data->NumU = NumU;
		data->NumV = NumV;
		data->Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ,
		                                            GJUtils::CreateSharedTexture(TextureFileName.c_str()));
		MaterialProperties props;
		props.Additive = UseAdditiveAlpha;
		props.AlphaBlend = MaterialUpdateZBuffer;
		props.cull = MaterialSetDoubleSided;
		props.ApplyToMesh = MaterialApplyToMesh;
		props.Transparent = MaterialUseTextureAlpha;
		GJUtils::SetMaterialProperties(data->Material, props);

		AtomCore*                       atom = AtomCore::Create();
		RenderParticleGJMeshRotatingUV* particle = NEW(776) RenderParticleGJMeshRotatingUV;
		particle->FollowLandscape = ClampToLandscape;
		data->Particle = particle;
		atom->Particle = particle;
		collection->InitNewAtom(atom, NextGroups);
		atom->Colour = LH3DColor((uint8_t)ColorR, (uint8_t)ColorG, (uint8_t)ColorB, (uint8_t)ColorA);
		atom->Specular = (((SpecColorR << 8) | SpecColorG) << 8) | SpecColorB;
		float baseScale = atom->BaseScale;
		atom->BaseScale = baseScale * Scale;

		FuncT* profile;
		switch (FunctionIndex)
		{
		case 0:
			profile = NEW(793) TestDisk;
			break;
		case 1:
			profile = NEW(796) TestFunnel;
			break;
		case 2:
			profile = NEW(799) TestFunnelSpout;
			break;
		case 3:
			profile = NEW(802) TestFunnelParab;
			break;
		default:
			profile = NEW(806) TestDisk;
			break;
		}

		LH3DColor specular(255, 255, 255, 255);
		if (ChangeSpecColor)
		{
			GPlayer* player = collection->Manager->GetPlayer();
			if (player != NULL)
			{
				specular = player->GetPlayer3DColor();
			}
		}
		CreateSurfaceRevolution(&data->Particle->Mesh, data->NumU, data->NumV, *profile, FadeAlphas, AlphaFadeIn,
		                        AlphaFadeOut, ChangeSpecColor, specular);
		if (UseLighting)
		{
			data->Particle->Mesh.ComputeNormalsFromTriangles();
		}
		data->Particle->Mesh.SubMeshes[0].Primitives[0].Material = data->Material;
		ScaleUVs(&data->Particle->Mesh.SubMeshes[0].Primitives[0].UVs, TextureHeight / SURF_REVOL_TEXTURE_SIZE,
		         TextureWidth / SURF_REVOL_TEXTURE_SIZE);
		data->BaseUVs = data->Particle->Mesh.SubMeshes[0].Primitives[0].UVs;
		data->BasePositions = data->Particle->Mesh.SubMeshes[0].Primitives[0].Positions;
		data->Particle->WrapU = TextureWidth / SURF_REVOL_TEXTURE_SIZE;
		data->Particle->WrapV = TextureHeight / SURF_REVOL_TEXTURE_SIZE;
		data->field_0x5c = 0.0f;

		if (DoRaiseAboveLandscape)
		{
			if (MaxVertexChange != 0.0f)
			{
				OffsetVertices(data->BasePositions, data->NumU, data->NumV,
				               &data->Particle->Mesh.SubMeshes[0].Primitives[0].Positions, 1.0f);
			}
			if (MaxUVChange != 0.0f)
			{
				OffsetUVs(data->BaseUVs, data->NumU, data->NumV, &data->Particle->Mesh.SubMeshes[0].Primitives[0].UVs,
				          1.0f);
			}
			LHMatrix matrix;
			atom->CalculateGlobalPos(&matrix);
			SplitTrianglesByLandscapeTriangles(matrix, &data->Particle->Mesh);
		}
	}

	if (!DoRaiseAboveLandscape)
	{
		float phase = sinf(fmod(collection->GetAge() * ChangeFrequency, TWO_PI));
		if (MaxVertexChange != 0.0f)
		{
			OffsetVertices(data->BasePositions, data->NumU, data->NumV,
			               &data->Particle->Mesh.SubMeshes[0].Primitives[0].Positions, phase);
		}
		if (MaxUVChange != 0.0f)
		{
			OffsetUVs(data->BaseUVs, data->NumU, data->NumV, &data->Particle->Mesh.SubMeshes[0].Primitives[0].UVs,
			          phase);
		}
	}

	RenderParticleGJMeshRotatingUV* meshParticle = data->Particle;
	meshParticle->NextU += PSysManager::TimeStep * SpeedU;
	meshParticle->NextV += PSysManager::TimeStep * SpeedV;
	for (GJDoubleLinkList<AtomCore>::Iterator it(collection->Atoms); !it.IsFinished(); it++)
	{
	}
	data->FirstUpdate = false;
	return true;
}

void TestFunnel::Eval(float value, float* x, float* y) const
{
	// BW1W120 00936654 BW1M119 0164eca4
	static const float Height = 3.0f;

	*x = value;
	*y = (float)sqrt(value) - 1.0f;
	*y *= Height;
}

void TestFunnelParab::Eval(float value, float* x, float* y) const
{
	// BW1W120 00936658 BW1M119 0164eca4
	static const float Height = 3.0f;

	*x = value;
	*y = value * value - 1.0f;
	*y *= Height;
}

void TestFunnelSpout::Eval(float value, float* x, float* y) const
{
	// BW1W120 0093665c BW1M119 0164eca4
	static const float Height = 3.0f;
	// BW1W120 00936660 BW1M119 0164ec6c
	static const float Steepness = 2.0f;
	// BW1W120 00936664 BW1M119 0164eca8
	static const float Width = 1.5f;

	*x = Width * value;
	*y = (float)sqrt(Steepness * value) - 1.0f;
	*y *= Height;
}

void SplitTrianglesByLandscapeTriangles(const LHMatrix& matrix, GJMesh* mesh)
{
	mesh->TransformAllPoints(matrix);
	if (mesh->SubMeshes.GetSize() > 0)
	{
		LH3DBoundingBox box;
		mesh->GetBoundingBox(&box);
		if (mesh->SubMeshes[0].Primitives.GetSize() > 0)
		{
			GJPrimitive* primitive = &mesh->SubMeshes[0].Primitives[0];
			float        minX = box.centre.X() - box.size.X();
			float        minZ = box.centre.Z() - box.size.Z();
			float        maxX = box.centre.X() + box.size.X();
			float        maxZ = box.centre.Z() + box.size.Z();
			long         firstX = -1 - (long)(minX / -MAP_COORDS_METRES_PER_CELL);
			long         lastX = 1 - (long)(maxX / -MAP_COORDS_METRES_PER_CELL);
			long         firstZ = -1 - (long)(minZ / -MAP_COORDS_METRES_PER_CELL);
			long         lastZ = 1 - (long)(maxZ / -MAP_COORDS_METRES_PER_CELL);

			long i;
			for (i = firstX; i <= lastX; i++)
			{
				LHPoint normal(1.0f, 0.0f, 0.0f);
				LHPoint point(i * MAP_COORDS_METRES_PER_CELL, 0.0f, 0.0f);
				LHPlane plane(normal, -normal.DotProduct(point));
				SplitByPlane(primitive, plane);
			}
			for (i = firstZ; i <= lastZ; i++)
			{
				LHPoint normal(0.0f, 0.0f, 1.0f);
				LHPoint point(0.0f, 0.0f, i * MAP_COORDS_METRES_PER_CELL);
				LHPlane plane(normal, -normal.DotProduct(point));
				SplitByPlane(primitive, plane);
			}

			long    numZ = lastZ - firstZ;
			float   diagonal = 1.0f / (float)sqrt(2.0);
			LHPoint normal(diagonal, 0.0f, diagonal);
			for (i = firstX - numZ; i <= lastX; i++)
			{
				LHPoint point(i * MAP_COORDS_METRES_PER_CELL, 0.0f, lastZ * MAP_COORDS_METRES_PER_CELL);
				LHPlane plane(normal, -normal.DotProduct(point));
				SplitByPlane(primitive, plane);
			}
			normal.Set(diagonal, 0.0f, diagonal * -1.0f);
			for (i = firstX; i <= lastX + numZ; i++)
			{
				LHPoint point(i * MAP_COORDS_METRES_PER_CELL, 0.0f, lastZ * MAP_COORDS_METRES_PER_CELL);
				LHPlane plane(normal, -normal.DotProduct(point));
				SplitByPlane(primitive, plane);
			}

			LH3DMapCoords origin(matrix.GetPos().X(), matrix.GetPos().Z());
			float         originAltitude = LH3DIsland::GetAltitude(origin);
			for (i = 0; i < primitive->Positions.GetSize(); i++)
			{
				LHPoint& position = primitive->Positions[i];
				position.Add(0.0f, LH3DIsland::GetAltitude(position) - originAltitude, 0.0f);
			}
		}
	}

	LHMatrix inverse;
	inverse.SetInverse(matrix);
	mesh->TransformAllPoints(inverse);
}

void SplitByPlane(GJPrimitive* primitive, LHPlane& plane)
{
	bool hasNormals = primitive->Positions.GetSize() == primitive->Normals.GetSize();
	bool hasColours = primitive->Positions.GetSize() == primitive->Colours.GetSize();
	bool hasSpeculars = primitive->Positions.GetSize() == primitive->Speculars.GetSize();

	static GJVector<float> distances;
	distances.SetSize(primitive->Positions.GetSize());
	for (long vertex = 0; vertex < primitive->Positions.GetSize(); vertex++)
	{
		distances[vertex] = primitive->Positions[vertex].DotProductInline(plane.Normal) + plane.Distance;
	}

	long numTriangles = primitive->Triangles.GetSize();
	for (long triangleIndex = 0; triangleIndex < numTriangles; triangleIndex++)
	{
		long* corners = &primitive->Triangles[triangleIndex].A;
		long  original[3];
		original[0] = corners[0];
		original[1] = corners[1];
		original[2] = corners[2];
		if ((distances[corners[0]] > 0.0f) != (distances[corners[1]] > 0.0f) ||
		    (distances[corners[1]] > 0.0f) != (distances[corners[2]] > 0.0f))
		{
			long i;
			long sides[3];
			for (i = 0; i < 3; i++)
			{
				sides[i] = distances[corners[i]] > 0.0f ? 1 : -1;
			}
			long product = 1;
			for (i = 0; i < 3; i++)
			{
				product *= sides[i];
			}
			long alone = 0;
			for (i = 0; i < 3; i++)
			{
				if (sides[i] == product)
				{
					alone = i;
					break;
				}
			}

			LHPoint   newPositions[2];
			LHPoint   newNormals[2];
			UVCoord   newUVs[2];
			LH3DColor newColours[2];
			LH3DColor newSpeculars[2];
			for (i = 0; i < 2; i++)
			{
				long  from = corners[alone];
				long  to = corners[(alone + 1 + i) % 3];
				float distance = distances[from];
				float t = -distance / (distances[to] - distance);
				GJUtils::Linterp(primitive->Positions[from], primitive->Positions[to], t, &newPositions[i]);
				GJUtils::Linterp(primitive->UVs[from], primitive->UVs[to], t, &newUVs[i]);
				if (hasNormals)
				{
					GJUtils::Linterp(primitive->Normals[from], primitive->Normals[to], t, &newNormals[i]);
				}
				if (hasColours)
				{
					uint32_t toColour = primitive->Colours[to].GetColor();
					uint32_t fromColour = primitive->Colours[from].GetColor();
					uint8_t  amount = (uint8_t)(t * 255.0f);
					newColours[i] = LH3DColor(LH3D_BLEND_COLOR_AND_ALPHA(fromColour, toColour, amount));
				}
				if (hasSpeculars)
				{
					uint32_t toColour = primitive->Speculars[to].GetColor();
					uint32_t fromColour = primitive->Speculars[from].GetColor();
					uint8_t  amount = (uint8_t)(t * 255.0f);
					newSpeculars[i] = LH3DColor(LH3D_BLEND_COLOR_AND_ALPHA(fromColour, toColour, amount));
				}
			}

			long firstNew = primitive->Positions.GetSize();
			long next = original[(alone + 1) % 3];
			long last = original[(alone + 2) % 3];
			corners[0] = original[alone];
			corners[1] = firstNew;
			corners[2] = firstNew + 1;
			SLONGTriangle triangle;
			triangle.A = next;
			triangle.B = last;
			triangle.C = firstNew + 1;
			primitive->Triangles.PushBack(triangle);
			triangle.A = next;
			triangle.B = firstNew + 1;
			triangle.C = firstNew;
			primitive->Triangles.PushBack(triangle);

			primitive->Positions.PushBack(newPositions[0]);
			primitive->Positions.PushBack(newPositions[1]);
			primitive->UVs.PushBack(newUVs[0]);
			primitive->UVs.PushBack(newUVs[1]);
			if (hasNormals)
			{
				primitive->Normals.PushBack(newNormals[0]);
				primitive->Normals.PushBack(newNormals[1]);
			}
			if (hasColours)
			{
				primitive->Colours.PushBack(newColours[0]);
				primitive->Colours.PushBack(newColours[1]);
			}
			if (hasSpeculars)
			{
				primitive->Speculars.PushBack(newSpeculars[0]);
				primitive->Speculars.PushBack(newSpeculars[1]);
			}
		}
	}
}

// BW1W120 inlined BW1M119 inlined
static inline float Bias(float t, float bias)
{
	return pow(t, logf(bias) * OneOverLogHalf);
}

// BW1W120 inlined BW1M119 inlined
static inline float Gain(float t, float gain)
{
	return t < 0.5f ? Bias(t * 2.0f, 1.0f - gain) * 0.5f : 1.0f - Bias(2.0f - t * 2.0f, 1.0f - gain) * 0.5f;
}

bool UR_RingSpin::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);

	long numAtoms = collection->Atoms.GetCount();
	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
		float step = 1.0f / (float)numAtoms;
		long  index = 0;
		for (AtomCore* atom = collection->Atoms.Head(); atom != NULL; atom = atom->Next)
		{
			LHMatrix matrix;
			matrix.SetIdentity();
			matrix.PostRotateY(index * step * PI_F);
			atom->SetRotationMatrix(matrix);
			index++;
		}
	}

	float indexScale = 1.0f / ((float)numAtoms - 1.0f);
	float period = NRevols * AngularVelocity;
	float phase = fmod(collection->GetAge(), period);
	float amount = boundf(0.0f, PercentToUse * 0.01f, 1.0f);
	phase /= period;

	long index = 0;
	for (AtomCore* atom = collection->Atoms.Head(); atom != NULL; atom = atom->Next)
	{
		LHMatrix matrix;
		matrix.SetIdentity();
		float gain = (index * amount * indexScale + 1.0f) * 0.5f;
		matrix.PostRotateY(NRevols * Gain(phase, gain) * TWO_PI);
		atom->SetRotationMatrix(matrix);
		index++;
	}
	return true;
}

UR_RingSpin::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	FirstUpdate = true;
}
