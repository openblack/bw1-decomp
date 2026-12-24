#include "LHMatrix.h"

#include <math.h> /* For atan, fabs */

#include "LH3DMath.h" /* For atan360 */
#include "LH3DTech.h" /* For Report3D */

#define HEADING_MIN_LENGTH_SQUARED 0.000001f
#define INVERSE_EPSILON            1.0e-10f

// BW1W120 007faaa0 BW1M119 010d9610 (LHCombined Release)
float __cdecl ang_diff_sq(float from, float to);

float __cdecl atan360(float x, float y)
{
	if (x >= y && -y <= x)
	{
		return atan(y / x);
	}
	if (y >= x && -x <= y)
	{
		return HALF_PI_F - atan(x / y);
	}
	if (-y >= x && x < y)
	{
		if (y >= 0.0f)
		{
			return atan(y / x) + PI_F;
		}
		return atan(y / x) - PI_F;
	}
	return -HALF_PI_F - atan(x / y);
}

float __cdecl heading_from_direction_vector(const LHPoint& direction)
{
	float z = direction.z;
	if (direction.x * direction.x + z * z > HEADING_MIN_LENGTH_SQUARED)
	{
		return atan360(-direction.z, direction.x);
	}
	return 0.0f;
}

float __cdecl ang_diff_sq(float from, float to)
{
	float difference = from - to;
	if (fabs(difference) >= PI_F)
	{
		if (from < 0.0f)
		{
			difference = from + TWO_PI - to;
		}
		else
		{
			difference += TWO_PI;
		}
	}
	return difference * difference;
}

float __cdecl angle_correct(float angle)
{
	if (angle > PI_F)
	{
		return angle - TWO_PI;
	}
	if (angle < -PI_F)
	{
		return angle + TWO_PI;
	}
	return angle;
}

void LHMatrix::GetYXZ(float* y, float* x, float* z) const
{
	LHMatrix m = *this;
	float    c = m._33;
	float    s = m._31;
	*y = atan360(c, -s);
	m.PostRotateY(-*y);
	c = m._33;
	s = m._32;
	*x = atan360(c, s);
	m.PostRotateX(-*x);
	c = m._11;
	s = m._12;
	*z = atan360(c, -s);
}

void LHMatrix::SetYXZMatrixOnly(float y, float x, float z)
{
	float cy = cos(y);
	float sy = sin(y);
	float cx = cos(x);
	float sx = sin(x);
	float cz = cos(z);
	float sz = sin(z);
	float cycz = cz * cy;
	float szsx = sz * sx;
	float czsy = cz * sy;
	_11 = cycz - szsx * sy;
	_12 = -(sz * cx);
	_13 = szsx * cy + czsy;
	_21 = czsy * sx + sz * cy;
	_22 = cz * cx;
	_23 = sz * sy - cycz * sx;
	_31 = -(cx * sy);
	_32 = sx;
	_33 = cx * cy;
}

void LHMatrix::SetZXYMatrixOnly(float z, float x, float y)
{
	SetRotationY(y);
	PostRotateX(x);
	PostRotateZ(z);
}

void __fastcall LHMatrix::PreMultiply(const LHMatrix& other)
{
	LHMatrix copy;
	copy.Set(*this);
	LHMATRIX_MULTIPLY(*this, other, copy);
}

void __fastcall LHMatrix::PostMultiply(const LHMatrix& other)
{
	LHMatrix copy;
	copy.Set(*this);
	LHMATRIX_MULTIPLY(*this, copy, other);
}

void __fastcall LHMatrix::SetFromVectorAndAngle(const LHPoint& vector, float angle)
{
	float c = cos(angle);
	float s = sin(angle);
	float xx = vector.x * vector.x;
	float yy = vector.y * vector.y;
	float zz = vector.z * vector.z;
	float xy = vector.x * vector.y;
	float xz = vector.x * vector.z;
	float zy = vector.z * vector.y;
	float sx = s * vector.x;
	float sy = s * vector.y;
	float sz = s * vector.z;
	_11 = (1.0f - xx) * c + xx;
	_21 = xy - xy * c + sz;
	_31 = xz - xz * c - sy;
	_12 = xy - xy * c - sz;
	_22 = (1.0f - yy) * c + yy;
	_32 = zy - zy * c + sx;
	_13 = xz - xz * c + sy;
	_23 = zy - zy * c - sx;
	_33 = (1.0f - zz) * c + zz;
	_43 = 0.0f;
	_42 = 0.0f;
	_41 = 0.0f;
}

// BW1W120 00c371d4 BW1M119 011d1830 (LHCombined Release)
static float MIN_INVERSE_MATRIX_DET = INVERSE_EPSILON;

#define LHMATRIX_INVERT(result, matrix)                                                                                \
	float det = (matrix)._11 * ((matrix)._22 * (matrix)._33 - (matrix)._32 * (matrix)._23) +                           \
	            (matrix)._21 * ((matrix)._32 * (matrix)._13 - (matrix)._12 * (matrix)._33) +                           \
	            (matrix)._31 * ((matrix)._12 * (matrix)._23 - (matrix)._22 * (matrix)._13);                            \
	if (fabs(det) < MIN_INVERSE_MATRIX_DET)                                                                            \
	{                                                                                                                  \
		det = det < 0.0f ? -MIN_INVERSE_MATRIX_DET : MIN_INVERSE_MATRIX_DET;                                           \
	}                                                                                                                  \
	float inverse = 1.0f / det;                                                                                        \
	(result)._11 = ((matrix)._22 * (matrix)._33 - (matrix)._32 * (matrix)._23) * inverse;                              \
	(result)._21 = ((matrix)._31 * (matrix)._23 - (matrix)._21 * (matrix)._33) * inverse;                              \
	(result)._31 = ((matrix)._21 * (matrix)._32 - (matrix)._31 * (matrix)._22) * inverse;                              \
	(result)._12 = ((matrix)._32 * (matrix)._13 - (matrix)._12 * (matrix)._33) * inverse;                              \
	(result)._22 = ((matrix)._11 * (matrix)._33 - (matrix)._31 * (matrix)._13) * inverse;                              \
	(result)._32 = ((matrix)._31 * (matrix)._12 - (matrix)._11 * (matrix)._32) * inverse;                              \
	(result)._13 = ((matrix)._12 * (matrix)._23 - (matrix)._22 * (matrix)._13) * inverse;                              \
	(result)._23 = ((matrix)._21 * (matrix)._13 - (matrix)._11 * (matrix)._23) * inverse;                              \
	(result)._33 = ((matrix)._11 * (matrix)._22 - (matrix)._21 * (matrix)._12) * inverse;                              \
	(result)._41 = -((matrix)._41 * (result)._11 + (matrix)._42 * (result)._21 + (matrix)._43 * (result)._31);         \
	(result)._42 = -((matrix)._41 * (result)._12 + (matrix)._42 * (result)._22 + (matrix)._43 * (result)._32);         \
	(result)._43 = -((matrix)._41 * (result)._13 + (matrix)._42 * (result)._23 + (matrix)._43 * (result)._33)

void __fastcall LHMatrix::SetInverse(const LHMatrix& other)
{
	LHMATRIX_INVERT(*this, other);
}

void LHMatrix::SetInverse()
{
	LHMatrix copy = *this;
	LHMATRIX_INVERT(*this, copy);
}

void LHMatrix::NormaliseMatrixOnly()
{
	float scale = (InverseSquareRoot(_11 * _11 + _12 * _12 + _13 * _13));
	_11 *= scale;
	_12 *= scale;
	_13 *= scale;
	scale = (InverseSquareRoot(_21 * _21 + _22 * _22 + _23 * _23));
	_21 *= scale;
	_22 *= scale;
	_23 *= scale;
	scale = (InverseSquareRoot(_31 * _31 + _32 * _32 + _33 * _33));
	_31 *= scale;
	_32 *= scale;
	_33 *= scale;
}

void LHMatrix::Print()
{
	Report3D("Matrix:%d\n", this);
	Report3D("   %5.5f, %5.5f, %5.5f\n", _11, _12, _13);
	Report3D("   %5.5f, %5.5f, %5.5f\n", _21, _22, _23);
	Report3D("   %5.5f, %5.5f, %5.5f\n", _31, _32, _33);
	Report3D("   %5.5f, %5.5f, %5.5f\n", _41, _42, _43);
}
