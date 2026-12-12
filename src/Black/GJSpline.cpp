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

static int Unused = 0;

#define SPLINE_NATURAL_BOUNDARY 0.99e30

// BW1W120 005900f0 BW1M119 null
void spline(const GJArray<float>& x, const GJArray<float>& y, long n, float yp1, float ypn, GJArray<float>& y2);
// BW1W120 005902f0 BW1M119 null
void splint(const GJArray<float>& xa, const GJArray<float>& ya, const GJArray<float>& y2a, long n, float x, float* y);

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
	return fraction * (p2 * 0.5f - p0 * 0.5f +
	                   fraction * ((p2 * 2.0f - p3 * 0.5f - p1 * 2.5f + p0) +
	                               fraction * (p3 * 0.5f - p2 * 1.5f + p1 * 1.5f - p0 * 0.5f))) +
	       p1;
}

void spline(const GJArray<float>& x, const GJArray<float>& y, long n, float yp1, float ypn, GJArray<float>& y2)
{
	GJArray<float> u;
	u.SetSize(n - 1);
	if (yp1 > SPLINE_NATURAL_BOUNDARY)
	{
		y2.Entry(0) = u.Entry(0) = 0.0f;
	}
	else
	{
		y2.Entry(0) = -0.5f;
		u.Entry(0) = (3.0f / (x.Entry(1) - x.Entry(0))) * ((y.Entry(1) - y.Entry(0)) / (x.Entry(1) - x.Entry(0)) - yp1);
	}
	for (long i = 1; i < n - 1; i++)
	{
		float sig = (x.Entry(i) - x.Entry(i - 1)) / (x.Entry(i + 1) - x.Entry(i - 1));
		float p = sig * y2.Entry(i - 1) + 2.0f;
		y2.Entry(i) = (sig - 1.0f) / p;
		u.Entry(i) = (y.Entry(i + 1) - y.Entry(i)) / (x.Entry(i + 1) - x.Entry(i)) -
		             (y.Entry(i) - y.Entry(i - 1)) / (x.Entry(i) - x.Entry(i - 1));
		u.Entry(i) = (6.0f * u.Entry(i) / (x.Entry(i + 1) - x.Entry(i - 1)) - sig * u.Entry(i - 1)) / p;
	}
	float qn;
	float un;
	if (ypn > SPLINE_NATURAL_BOUNDARY)
	{
		qn = un = 0.0f;
	}
	else
	{
		qn = 0.5f;
		un = (3.0f / (x.Entry(n - 1) - x.Entry(n - 2))) *
		     (ypn - (y.Entry(n - 1) - y.Entry(n - 2)) / (x.Entry(n - 1) - x.Entry(n - 2)));
	}
	y2.Entry(n - 1) = (un - qn * u.Entry(n - 2)) / (qn * y2.Entry(n - 2) + 1.0f);
	for (long k = n - 2; k >= 0; k--)
	{
		y2.Entry(k) = y2.Entry(k) * y2.Entry(k + 1) + u.Entry(k);
	}
}

void splint(const GJArray<float>& xa, const GJArray<float>& ya, const GJArray<float>& y2a, long n, float x, float* y)
{
	long klo = 0;
	long khi = n - 1;
	while (khi - klo > 1)
	{
		long k = (khi + klo) / 2;
		if (xa.Entry(k) > x)
		{
			khi = k;
		}
		else
		{
			klo = k;
		}
	}
	float h = xa.Entry(khi) - xa.Entry(klo);
	if (h == 0.0)
	{
		return;
	}
	float a = (xa.Entry(khi) - x) / h;
	float b = (x - xa.Entry(klo)) / h;
	*y = ((a * a * a - a) * y2a.Entry(klo) + (b * b * b - b) * y2a.Entry(khi)) * (h * h) * (1.0f / 6.0f) +
	     a * ya.Entry(klo) + b * ya.Entry(khi);
}

void GJUtils::Linterp(const MapCoords& from, const MapCoords& to, float t, MapCoords* result)
{
	result->SetWholeX(FloatToInt((to.WholeX() - from.WholeX()) * t) + from.WholeX());
	result->SetWholeZ(FloatToInt((to.WholeZ() - from.WholeZ()) * t) + from.WholeZ());
	result->SetAltitude(from.altitude + (to.altitude - from.altitude) * t);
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
