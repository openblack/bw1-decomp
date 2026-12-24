#include "HalfLifeConstants.h"

#include "GJBaseUtils.h"
#include "GJUtils.h"
#include "MapCoords.h"
#include "PlayerSymbol.h"
#include "Rand.h"

#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DVertex.h>
#include <Lionhead/LH3DLib/development/LHMatrix.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>

// BW1W120 00d066cc BW1M119 null
static int Unused = 0;

#define SPLINE_NATURAL_BOUNDARY 0.99e30

// BW1W120 005900f0 BW1M119 null
void spline(const GJArray<float>& x, const GJArray<float>& y, long count, float firstSlope, float lastSlope,
            GJArray<float>& secondDerivatives);
// BW1W120 005902f0 BW1M119 null
void splint(const GJArray<float>& keys, const GJArray<float>& values, const GJArray<float>& secondDerivatives,
            long count, float x, float* y);

float GJUtils::Spline(float t, int count, float* keys)
{
	int   last = count - 3;
	float position = boundf(0.0f, t, 1.0f) * last;
	int   index = (int)position;
	if (index >= last)
	{
		index = last - 1;
	}
	float fraction = position - index;
	float p0 = keys[index];
	float p1 = keys[index + 1];
	float p2 = keys[index + 2];
	float p3 = keys[index + 3];
	float constant = p1;
	float linear = p2 * 0.5f - p0 * 0.5f;
	float quadratic = p2 * 2.0f - p3 * 0.5f - p1 * 2.5f + p0;
	float cubic = p3 * 0.5f - p2 * 1.5f + p1 * 1.5f - p0 * 0.5f;
	return fraction * (linear + fraction * (quadratic + fraction * cubic)) + constant;
}

void spline(const GJArray<float>& x, const GJArray<float>& y, long count, float firstSlope, float lastSlope,
            GJArray<float>& secondDerivatives)
{
	GJArray<float> work;
	work.SetSize(count - 1);
	if (firstSlope > SPLINE_NATURAL_BOUNDARY)
	{
		secondDerivatives.Entry(0) = work.Entry(0) = 0.0f;
	}
	else
	{
		secondDerivatives.Entry(0) = -0.5f;
		work.Entry(0) =
			(3.0f / (x.Entry(1) - x.Entry(0))) * ((y.Entry(1) - y.Entry(0)) / (x.Entry(1) - x.Entry(0)) - firstSlope);
	}
	for (long i = 1; i < count - 1; i++)
	{
		float ratio = (x.Entry(i) - x.Entry(i - 1)) / (x.Entry(i + 1) - x.Entry(i - 1));
		float pivot = ratio * secondDerivatives.Entry(i - 1) + 2.0f;
		secondDerivatives.Entry(i) = (ratio - 1.0f) / pivot;
		work.Entry(i) = (y.Entry(i + 1) - y.Entry(i)) / (x.Entry(i + 1) - x.Entry(i)) -
		                (y.Entry(i) - y.Entry(i - 1)) / (x.Entry(i) - x.Entry(i - 1));
		work.Entry(i) = (6.0f * work.Entry(i) / (x.Entry(i + 1) - x.Entry(i - 1)) - ratio * work.Entry(i - 1)) / pivot;
	}
	float endWeight;
	float endValue;
	if (lastSlope > SPLINE_NATURAL_BOUNDARY)
	{
		endWeight = endValue = 0.0f;
	}
	else
	{
		endWeight = 0.5f;
		endValue = (3.0f / (x.Entry(count - 1) - x.Entry(count - 2))) *
		           (lastSlope - (y.Entry(count - 1) - y.Entry(count - 2)) / (x.Entry(count - 1) - x.Entry(count - 2)));
	}
	secondDerivatives.Entry(count - 1) =
		(endValue - endWeight * work.Entry(count - 2)) / (endWeight * secondDerivatives.Entry(count - 2) + 1.0f);
	for (long k = count - 2; k >= 0; k--)
	{
		secondDerivatives.Entry(k) = secondDerivatives.Entry(k) * secondDerivatives.Entry(k + 1) + work.Entry(k);
	}
}

void splint(const GJArray<float>& keys, const GJArray<float>& values, const GJArray<float>& secondDerivatives,
            long count, float x, float* y)
{
	long lower = 0;
	long upper = count - 1;
	while (upper - lower > 1)
	{
		long k = (upper + lower) / 2;
		if (keys.Entry(k) > x)
		{
			upper = k;
		}
		else
		{
			lower = k;
		}
	}
	float interval = keys.Entry(upper) - keys.Entry(lower);
	if (interval == 0.0)
	{
		return;
	}
	float a = (keys.Entry(upper) - x) / interval;
	float b = (x - keys.Entry(lower)) / interval;
	*y = ((a * a * a - a) * secondDerivatives.Entry(lower) + (b * b * b - b) * secondDerivatives.Entry(upper)) *
	         (interval * interval) * (1.0f / 6.0f) +
	     a * values.Entry(lower) + b * values.Entry(upper);
}

void GJUtils::Linterp(const MapCoords& from, const MapCoords& to, float t, MapCoords* result)
{
	result->SetWholeX(FloatToInt((to.WholeX() - from.WholeX()) * t) + from.WholeX());
	result->SetWholeZ(FloatToInt((to.WholeZ() - from.WholeZ()) * t) + from.WholeZ());
	result->SetAltitude(from.Altitude() + (to.Altitude() - from.Altitude()) * t);
}

LH3DMaterial* GlobalTextures2::GetPlayerSymbolMaterial()
{
	static LH3DMaterial* material = NULL;
	if (!material)
	{
		material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
		                                      PlayerSymbol::SymbolsTexture);
	}
	return material;
}

LH3DMaterial* GlobalTextures2::GetPlayerSymbolMaterialMultiplicative()
{
	static LH3DMaterial* material = NULL;
	if (!material)
	{
		material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ,
		                                      PlayerSymbol::SymbolsTexture);
	}
	return material;
}

void GJUtils::GetRandomLocalSurfacePos(LH3DMesh* mesh, LHPoint* pos, LHPoint* normal)
{
	if (mesh)
	{
		long       triangleCount = mesh->GetTriangleCountDrawable();
		LH3DVertex a;
		LH3DVertex b;
		LH3DVertex c;
		mesh->GetTriangleDrawable(GRand::LocalRand(triangleCount), &a, &b, &c);
		float u = GRand::LocalFloatRand(1.0f);
		float v = GRand::LocalFloatRand(1.0f);
		if (u + v > 1.0f)
		{
			u = 1.0f - u;
			v = 1.0f - v;
		}
		if (normal)
		{
			*normal = a.normal + (b.normal - a.normal) * u + (c.normal - a.normal) * v;
		}
		*pos = a.position + (b.position - a.position) * u + (c.position - a.position) * v;
	}
}

void GJUtils::GetRandomSurfacePos(LH3DMesh* mesh, LHMatrix& matrix, LHPoint* pos, LHPoint* normal)
{
	GetRandomLocalSurfacePos(mesh, pos, normal);
	matrix.TransformPoint(*pos);
	if (normal)
	{
		matrix.TransformVector(*normal);
		float inverseLength = InverseSquareRoot(normal->x * normal->x + normal->y * normal->y + normal->z * normal->z);
		normal->x *= inverseLength;
		normal->y *= inverseLength;
		normal->z *= inverseLength;
	}
}

// BW1W120 00d066c4 BW1M119 null
static int Unused2;
