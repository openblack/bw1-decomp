#include "GJVnoise.h"

#include "GJUtils.h"
#include "Rand.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For FloatToInt */
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <math.h> /* For floor */

uint8_t Noise::PermTable[NOISE_TABLE_SIZE] = {
	225, 155, 210, 108, 175, 199, 221, 144, 203, 116, 70,  213, 69,  158, 33,  252, //
	5,   82,  173, 133, 222, 139, 174, 27,  9,   71,  90,  246, 75,  130, 91,  191, //
	169, 138, 2,   151, 194, 235, 81,  7,   25,  113, 228, 159, 205, 253, 134, 142, //
	248, 65,  224, 217, 22,  121, 229, 63,  89,  103, 96,  104, 156, 17,  201, 129, //
	36,  8,   165, 110, 237, 117, 231, 56,  132, 211, 152, 20,  181, 111, 239, 218, //
	170, 163, 51,  172, 157, 47,  80,  212, 176, 250, 87,  49,  99,  242, 136, 189, //
	162, 115, 44,  43,  124, 94,  150, 16,  141, 247, 32,  10,  198, 223, 255, 72,  //
	53,  131, 84,  57,  220, 197, 58,  50,  208, 11,  241, 28,  3,   192, 62,  202, //
	18,  215, 153, 24,  76,  41,  15,  179, 39,  46,  55,  6,   128, 167, 23,  188, //
	106, 34,  187, 140, 164, 73,  112, 182, 244, 195, 227, 13,  35,  77,  196, 185, //
	26,  200, 226, 119, 31,  123, 168, 125, 249, 68,  183, 230, 177, 135, 160, 180, //
	12,  1,   243, 148, 102, 166, 38,  238, 251, 37,  240, 126, 64,  74,  161, 40,  //
	184, 149, 171, 178, 101, 66,  29,  59,  146, 61,  254, 107, 42,  86,  154, 4,   //
	236, 232, 120, 21,  233, 209, 45,  98,  193, 114, 78,  19,  206, 14,  118, 127, //
	48,  79,  147, 85,  30,  207, 219, 54,  88,  234, 190, 122, 95,  67,  143, 109, //
	137, 214, 145, 93,  92,  100, 245, 0,   216, 186, 60,  83,  105, 97,  204, 52,  //
};

float Noise::ValueTab[NOISE_TABLE_SIZE];
bool  Noise::Initialised = false;

#ifndef VERSION_BW1W100
void Noise::VSNoise3to3(const LHPoint& point, LHPoint* result)
{
	result->x = VSNoise3To1(point.x, point.y, point.z);
	result->y = VSNoise3To1(point.y, point.z, point.x);
	result->z = VSNoise3To1(point.z, point.x, point.x);
}
#endif

void Noise::VLNoise3to2(const LHPoint& point, float* x, float* y)
{
	*x = VLNoise3To1(point.x, point.y, point.z);
	*y = VLNoise3To1(point.y, point.z, point.x);
}

#ifndef VERSION_BW1W100
void Noise::VSNoise3to2(const LHPoint& point, float* x, float* y)
{
	*x = VSNoise3To1(point.x, point.y, point.z);
	*y = VSNoise3To1(point.y, point.z, point.x);
}

void Noise::VLNoise3to3(const LHPoint& point, LHPoint* result)
{
	result->x = VLNoise3To1(point.x, point.y, point.z);
	result->y = VLNoise3To1(point.y, point.z, point.x);
	result->z = VLNoise3To1(point.z, point.x, point.x);
}

void Noise::VLNoise1to2(float x, float* a, float* b)
{
	*a = VLNoise1To1(x);
	*b = VLNoise1To1(x + NOISE_SECOND_CHANNEL_OFFSET);
}

float Noise::VSNoise3To1(float x, float y, float z)
{
	if (!Initialised)
	{
		return 0.0f;
	}
	int   ix = FloatToInt(floor(x));
	float fx = x - ix;
	int   iy = FloatToInt(floor(y));
	float fy = y - iy;
	int   iz = FloatToInt(floor(z));
	float fz = z - iz;
	float xknots[NOISE_SPLINE_KNOTS];
	float yknots[NOISE_SPLINE_KNOTS];
	float zknots[NOISE_SPLINE_KNOTS];
	for (int k = -1; k <= 2; k++)
	{
		for (int j = -1; j <= 2; j++)
		{
			for (int i = -1; i <= 2; i++)
			{
				xknots[i + 1] = VLattice(ix + i, iy + j, iz + k);
			}
			yknots[j + 1] = GJUtils::Spline(fx, NOISE_SPLINE_KNOTS, xknots);
		}
		zknots[k + 1] = GJUtils::Spline(fy, NOISE_SPLINE_KNOTS, yknots);
	}
	return GJUtils::Spline(fz, NOISE_SPLINE_KNOTS, zknots);
}

float Noise::VSNoise2To1(float x, float y)
{
	if (!Initialised)
	{
		return 0.0f;
	}
	int   ix = FloatToInt(floor(x));
	float fx = x - ix;
	int   iy = FloatToInt(floor(y));
	float fy = y - iy;
	float xknots[NOISE_SPLINE_KNOTS];
	float yknots[NOISE_SPLINE_KNOTS];
	for (int j = -1; j <= 2; j++)
	{
		for (int i = -1; i <= 2; i++)
		{
			xknots[i + 1] = VLattice(ix + i, iy + j);
		}
		yknots[j + 1] = GJUtils::Spline(fx, NOISE_SPLINE_KNOTS, xknots);
	}
	return GJUtils::Spline(fy, NOISE_SPLINE_KNOTS, yknots);
}
#endif

float Noise::VSNoise1To1(float x)
{
	if (!Initialised)
	{
		return 0.0f;
	}
	int   ix = FloatToInt(floor(x));
	float fx = x - ix;
	float xknots[NOISE_SPLINE_KNOTS];
	for (int i = -1; i <= 2; i++)
	{
		xknots[i + 1] = VLattice(ix + i);
	}
	return GJUtils::Spline(fx, NOISE_SPLINE_KNOTS, xknots);
}

float Noise::VLNoise1To1(float x)
{
	if (!Initialised)
	{
		return 0.0f;
	}
	int   ix = FloatToInt(floor(x));
	float from = VLattice(ix);
	float to = VLattice(ix + 1);
	return GJUtils::Linterp(from, to, x - ix);
}

float Noise::VLNoise3To1(float x, float y, float z)
{
	if (!Initialised)
	{
		return 0.0f;
	}
	int   ix = FloatToInt(floor(x));
	float fx = x - ix;
	int   iy = FloatToInt(floor(y));
	float fy = y - iy;
	int   iz = FloatToInt(floor(z));
	float fz = z - iz;
	float xknots[2];
	float yknots[2];
	float zknots[2];
	for (int k = 0; k <= 1; k++)
	{
		for (int j = 0; j <= 1; j++)
		{
			for (int i = 0; i <= 1; i++)
			{
				xknots[i] = VLattice(ix + i, iy + j, iz + k);
			}
			yknots[j] = GJUtils::Linterp(xknots[0], xknots[1], fx);
		}
		zknots[k] = GJUtils::Linterp(yknots[0], yknots[1], fy);
	}
	return GJUtils::Linterp(zknots[0], zknots[1], fz);
}

void Noise::ValueTabInit()
{
	float* value = ValueTab;
	for (int i = 0; i < NOISE_TABLE_SIZE; i++)
	{
		*value++ = 1.0f - GAME_FLOAT_RAND(253, 2.0f);
	}
	Initialised = true;
}

float Noise::VLattice(long x, long y, long z)
{
	return ValueTab[Perm(x + Perm(y + Perm(z)))];
}

#ifndef VERSION_BW1W100
float Noise::VLattice(long x, long y)
{
	return ValueTab[Perm(x + Perm(y))];
}
#endif

float Noise::VLattice(long index)
{
	return ValueTab[Perm(index)];
}
