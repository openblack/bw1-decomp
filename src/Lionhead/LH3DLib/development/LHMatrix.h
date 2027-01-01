#ifndef BW1_DECOMP_LH_MATRIX_INCLUDED_H
#define BW1_DECOMP_LH_MATRIX_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <math.h>   /* For cos, sin */

#include "LHPoint.h" /* For struct LHPoint */

// Transforms point by matrix into result; point is evaluated once for every term.
#define LHMATRIX_TRANSFORM_POINT(result, point, matrix)                                                                \
	(result).x = (matrix).m[0] * (point).x + (matrix).m[3] * (point).y + (matrix).m[6] * (point).z + (matrix).m[9];    \
	(result).y = (matrix).m[1] * (point).x + (matrix).m[4] * (point).y + (matrix).m[7] * (point).z + (matrix).m[10];   \
	(result).z = (matrix).m[2] * (point).x + (matrix).m[5] * (point).y + (matrix).m[8] * (point).z + (matrix).m[11]

// Sets result to matrix followed by transform: each row of matrix goes through transform, the last as a point.
#define LHMATRIX_MULTIPLY(result, matrix, transform)                                                                   \
	(result).m[0] =                                                                                                    \
		(transform).m[0] * (matrix).m[0] + (transform).m[3] * (matrix).m[1] + (transform).m[6] * (matrix).m[2];        \
	(result).m[1] =                                                                                                    \
		(transform).m[1] * (matrix).m[0] + (transform).m[4] * (matrix).m[1] + (transform).m[7] * (matrix).m[2];        \
	(result).m[2] =                                                                                                    \
		(transform).m[2] * (matrix).m[0] + (transform).m[5] * (matrix).m[1] + (transform).m[8] * (matrix).m[2];        \
	(result).m[3] =                                                                                                    \
		(transform).m[0] * (matrix).m[3] + (transform).m[3] * (matrix).m[4] + (transform).m[6] * (matrix).m[5];        \
	(result).m[4] =                                                                                                    \
		(transform).m[1] * (matrix).m[3] + (transform).m[4] * (matrix).m[4] + (transform).m[7] * (matrix).m[5];        \
	(result).m[5] =                                                                                                    \
		(transform).m[2] * (matrix).m[3] + (transform).m[5] * (matrix).m[4] + (transform).m[8] * (matrix).m[5];        \
	(result).m[6] = (matrix).GetVectorZ().x * (transform).m[0] + (matrix).GetVectorZ().y * (transform).m[3] +          \
	                (matrix).GetVectorZ().z * (transform).m[6];                                                        \
	(result).m[7] = (matrix).GetVectorZ().x * (transform).m[1] + (matrix).GetVectorZ().y * (transform).m[4] +          \
	                (matrix).GetVectorZ().z * (transform).m[7];                                                        \
	(result).m[8] = (matrix).GetVectorZ().x * (transform).m[2] + (matrix).GetVectorZ().y * (transform).m[5] +          \
	                (matrix).GetVectorZ().z * (transform).m[8];                                                        \
	(result).m[9] = (matrix).GetPos().x * (transform).m[0] + (matrix).GetPos().y * (transform).m[3] +                  \
	                (matrix).GetPos().z * (transform).m[6] + (transform).m[9];                                         \
	(result).m[10] = (matrix).GetPos().x * (transform).m[1] + (matrix).GetPos().y * (transform).m[4] +                 \
	                 (matrix).GetPos().z * (transform).m[7] + (transform).m[10];                                       \
	(result).m[11] = (matrix).GetPos().x * (transform).m[2] + (matrix).GetPos().y * (transform).m[5] +                 \
	                 (matrix).GetPos().z * (transform).m[8] + (transform).m[11]

struct LHMatrix
{
	union {
		struct
		{
			float _11, _12, _13; /* 0x0 */
			float _21, _22, _23; /* 0xc */
			float _31, _32, _33; /* 0x18 */
			float _41, _42, _43; /* 0x24 */
		};
		float m[0xc]; /* 0x0 */
	};

	// Inliner IL size: 93
	// BW1W120 00403500 BW1M119 01044210
	void SetIdentity()
	{
		_41 = _42 = _43 = 0.0f;
		_32 = 0.0f;
		_31 = 0.0f;
		_23 = 0.0f;
		_21 = 0.0f;
		_13 = 0.0f;
		_12 = 0.0f;
		_11 = _22 = _33 = 1.0f;
	}
	// Inliner IL size: 105
	// BW1W120 00519320 BW1M119 inlined
	void SetScale(float scale)
	{
		_43 = 0.0f;
		_42 = 0.0f;
		_41 = 0.0f;
		_32 = 0.0f;
		_31 = 0.0f;
		_23 = 0.0f;
		_21 = 0.0f;
		_13 = 0.0f;
		_12 = 0.0f;
		_33 = scale;
		_22 = scale;
		_11 = scale;
	}
	// Inliner IL size: 62, plus the nested SetIdentity
	// BW1W120 00403530 BW1M119 inlined
	void __fastcall Translation(const LHPoint& translation)
	{
		SetIdentity();
		_41 = translation.x;
		_42 = translation.y;
		_43 = translation.z;
	}
	// Inliner IL size: 51
	// BW1W120 00403570 BW1M119 inlined
	void __fastcall PostTranslation(const LHPoint& translation)
	{
		_41 += translation.x;
		_42 += translation.y;
		_43 += translation.z;
	}
	// Inliner IL size: 141
	// BW1W120 inlined BW1M119 inlined
	void __fastcall PreTranslation(const LHPoint& translation);
	// Inliner IL size: 116
	// BW1W120 inlined BW1M119 inlined
	void PreTranslation(float x, float y, float z);
	// Inliner IL size: 60
	// BW1W120 004607b0 BW1M119 013eb4b0
	void __fastcall SetTranslateOnly(const LHPoint& translation)
	{
		m[9] = translation.x;
		m[10] = translation.y;
		m[11] = translation.z;
	}
	// Inliner IL size: 110
	// BW1W120 inlined BW1M119 013eb510
	void PreScale(float x, float y, float z)
	{
		m[0] *= x;
		m[1] *= x;
		m[2] *= x;
		m[3] *= y;
		m[4] *= y;
		m[5] *= y;
		m[6] *= z;
		m[7] *= z;
		m[8] *= z;
	}
	// Inliner IL size: 150
	// BW1W120 0086da50 BW1M119 inlined
	void __fastcall operator+=(const LHMatrix& other)
	{
		_11 += other._11;
		_12 += other._12;
		_13 += other._13;
		_21 += other._21;
		_22 += other._22;
		_23 += other._23;
		_31 += other._31;
		_32 += other._32;
		_33 += other._33;
		_41 += other._41;
		_42 += other._42;
		_43 += other._43;
	}
	// Inliner IL size: 81, plus the nested SetIdentity
	// BW1W120 inlined BW1M119 inlined
	void SetRotationY(float angle)
	{
		SetIdentity();
		m[0] = m[8] = cos(angle);
		m[2] = sin(angle);
		m[6] = -m[2];
	}
	// Inliner IL size: <= 40, always inlined and never charged
	// BW1W120 inlined BW1M119 01043dd0
	LHPoint& GetPos() const { return *(LHPoint*)&m[9]; }
	// BW1W120 inlined BW1M119 01099510
	LHPoint& GetVectorX() const { return *(LHPoint*)&m[0]; }
	// BW1W120 inlined BW1M119 010995c0
	LHPoint& GetVectorY() const { return *(LHPoint*)&m[3]; }
	// BW1W120 inlined BW1M119 01099540
	LHPoint& GetVectorZ() const { return *(LHPoint*)&m[6]; }
	// Inliner IL size: 187
	// BW1W120 005198f0 BW1M119 inlined
	void RotateY(float angle)
	{
		float c = cos(angle);
		float s = sin(angle);
		float t;
		t = _11 * s;
		_11 *= c;
		_11 += _31 * s;
		_31 *= c;
		_31 -= t;
		t = _12 * s;
		_12 *= c;
		_12 += _32 * s;
		_32 *= c;
		_32 -= t;
		t = _13 * s;
		_13 *= c;
		_13 += _33 * s;
		_33 *= c;
		_33 -= t;
	}
	// BW1W120 006a12f0 BW1M119 inlined
	void PostRotateX(float angle)
	{
		float c = cos(angle);
		float s = sin(angle);
		float t;
		t = _12 * s;
		_12 *= c;
		_12 += _13 * s;
		_13 *= c;
		_13 -= t;
		t = _22 * s;
		_22 *= c;
		_22 += _23 * s;
		_23 *= c;
		_23 -= t;
		t = _32 * s;
		_32 *= c;
		_32 += _33 * s;
		_33 *= c;
		_33 -= t;
		t = _42 * s;
		_42 *= c;
		_42 += _43 * s;
		_43 *= c;
		_43 -= t;
	}
	// BW1W120 0067a4a0 BW1M119 inlined
	void PostRotateY(float angle)
	{
		float c = cos(angle);
		float s = sin(angle);
		float t;
		t = _11 * s;
		_11 *= c;
		_11 -= _13 * s;
		_13 *= c;
		_13 += t;
		t = _21 * s;
		_21 *= c;
		_21 -= _23 * s;
		_23 *= c;
		_23 += t;
		t = _31 * s;
		_31 *= c;
		_31 -= _33 * s;
		_33 *= c;
		_33 += t;
		t = _41 * s;
		_41 *= c;
		_41 -= _43 * s;
		_43 *= c;
		_43 += t;
	}
	// BW1W120 006a24e0 BW1M119 inlined
	void PostRotateZ(float angle)
	{
		float c = cos(angle);
		float s = sin(angle);
		float t;
		t = _11 * s;
		_11 *= c;
		_11 += _12 * s;
		_12 *= c;
		_12 -= t;
		t = _21 * s;
		_21 *= c;
		_21 += _22 * s;
		_22 *= c;
		_22 -= t;
		t = _31 * s;
		_31 *= c;
		_31 += _32 * s;
		_32 *= c;
		_32 -= t;
		t = _41 * s;
		_41 *= c;
		_41 += _42 * s;
		_42 *= c;
		_42 -= t;
	}
	// BW1W120 inlined BW1M119 inlined
	void RotateX(float angle)
	{
		float c = cos(angle);
		float s = sin(angle);
		float t;
		t = _21 * s;
		_21 *= c;
		_21 -= _31 * s;
		_31 *= c;
		_31 += t;
		t = _22 * s;
		_22 *= c;
		_22 -= _32 * s;
		_32 *= c;
		_32 += t;
		t = _23 * s;
		_23 *= c;
		_23 -= _33 * s;
		_33 *= c;
		_33 += t;
	}
	// BW1W120 0086afa0 BW1M119 inlined
	void RotateZ(float angle)
	{
		float c = cos(angle);
		float s = sin(angle);
		float t;
		t = _11 * s;
		_11 *= c;
		_11 -= _21 * s;
		_21 *= c;
		_21 += t;
		t = _12 * s;
		_12 *= c;
		_12 -= _22 * s;
		_22 *= c;
		_22 += t;
		t = _13 * s;
		_13 *= c;
		_13 -= _23 * s;
		_23 *= c;
		_23 += t;
	}
	// BW1W120 00679c30 BW1M119 01055f60
	void __fastcall SetBlend(const LHMatrix& from, const LHMatrix& to, float fraction)
	{
		m[0] = (to.m[0] - from.m[0]) * fraction + from.m[0];
		m[1] = (to.m[1] - from.m[1]) * fraction + from.m[1];
		m[2] = (to.m[2] - from.m[2]) * fraction + from.m[2];
		m[3] = (to.m[3] - from.m[3]) * fraction + from.m[3];
		m[4] = (to.m[4] - from.m[4]) * fraction + from.m[4];
		m[5] = (to.m[5] - from.m[5]) * fraction + from.m[5];
		m[6] = (to.m[6] - from.m[6]) * fraction + from.m[6];
		m[7] = (to.m[7] - from.m[7]) * fraction + from.m[7];
		m[8] = (to.m[8] - from.m[8]) * fraction + from.m[8];
		m[9] = (to.m[9] - from.m[9]) * fraction + from.m[9];
		m[10] = (to.m[10] - from.m[10]) * fraction + from.m[10];
		m[11] = (to.m[11] - from.m[11]) * fraction + from.m[11];
	}
	// BW1W120 007fb290 BW1M119 0102fff0 (LHCombined Release)
	void __fastcall SetInverse(const LHMatrix& other);
	// BW1W120 007fae60 BW1M119 010305a0 (LHCombined Release)
	void __fastcall PreMultiply(const LHMatrix& other);
	// BW1W120 007fb3f0 BW1M119 010377a0 (LHCombined Release)
	void SetInverse();
	// BW1W120 007faff0 BW1M119 01028040 (LHCombined Release)
	void __fastcall PostMultiply(const LHMatrix& other);
	// BW1W120 005feda0 BW1M119 inlined
	void __fastcall Set(const LHMatrix& other)
	{
		m[0] = other.m[0];
		m[1] = other.m[1];
		m[2] = other.m[2];
		m[3] = other.m[3];
		m[4] = other.m[4];
		m[5] = other.m[5];
		m[6] = other.m[6];
		m[7] = other.m[7];
		m[8] = other.m[8];
		m[9] = other.m[9];
		m[10] = other.m[10];
		m[11] = other.m[11];
	}
	// BW1W120 005b5b90 BW1M119 0100c2e0 (LHCombined Release)
	void __fastcall SetMatrixOnly(const LHMatrix& other)
	{
		_11 = other._11;
		_12 = other._12;
		_13 = other._13;
		_21 = other._21;
		_22 = other._22;
		_23 = other._23;
		_31 = other._31;
		_32 = other._32;
		_33 = other._33;
	}
	// BW1W120 0046d9d0 BW1M119 inlined
	void __fastcall PostMultiplyMatrixOnly(const LHMatrix& other)
	{
		LHMatrix temp;
		temp.SetMatrixOnly(*this);
		_11 = temp._11 * other._11 + temp._12 * other._21 + temp._13 * other._31;
		_12 = temp._11 * other._12 + temp._12 * other._22 + temp._13 * other._32;
		_13 = temp._11 * other._13 + temp._12 * other._23 + temp._13 * other._33;
		_21 = temp._21 * other._11 + temp._22 * other._21 + temp._23 * other._31;
		_22 = temp._21 * other._12 + temp._22 * other._22 + temp._23 * other._32;
		_23 = temp._21 * other._13 + temp._22 * other._23 + temp._23 * other._33;
		_31 = temp._31 * other._11 + temp._32 * other._21 + temp._33 * other._31;
		_32 = temp._31 * other._12 + temp._32 * other._22 + temp._33 * other._32;
		_33 = temp._31 * other._13 + temp._32 * other._23 + temp._33 * other._33;
	}
	// BW1W120 007fb180 BW1M119 01037ff0 (LHCombined Release)
	void __fastcall SetFromVectorAndAngle(const LHPoint& vector, float angle);
	// BW1W120 007fb680 BW1M119 010d8980 (LHCombined Release)
	void Print();
	// BW1W120 007fab30 BW1M119 0100ee90 (LHCombined Release)
	void GetYXZ(float* y, float* x, float* z) const;
	// BW1W120 007fb5c0 BW1M119 01022550 (LHCombined Release)
	void NormaliseMatrixOnly();
	// BW1W120 007fac10 BW1M119 01032770 (LHCombined Release)
	void SetYXZMatrixOnly(float y, float x, float z);
	// BW1W120 007facc0 BW1M119 01021010 (LHCombined Release)
	void SetZXYMatrixOnly(float z, float x, float y);
	// Inliner IL size: 183
	// BW1W120 inlined BW1M119 inlined
	LHPoint operator*(const LHPoint& point) const
	{
		return LHPoint(point.x * m[0] + point.y * m[3] + point.z * m[6] + m[9],
		               point.x * m[1] + point.y * m[4] + point.z * m[7] + m[10],
		               point.x * m[2] + point.y * m[5] + point.z * m[8] + m[11]);
	}
	// Inliner IL size: 187
	// BW1W120 004607d0 BW1M119 inlined
	void __fastcall TransformPoint(LHPoint& result, const LHPoint& point) const
	{
		result.x = (point.x * m[0] + point.y * m[3] + point.z * m[6]) + m[9];
		result.y = (point.x * m[1] + point.y * m[4] + point.z * m[7]) + m[10];
		result.z = (point.x * m[2] + point.y * m[5] + point.z * m[8]) + m[11];
	}
	// Inliner IL size: 174
	// BW1W120 00418a50 BW1M119 0102a970
	void __fastcall TransformPoint(LHPoint& point) const
	{
		float x = point.x;
		float y = point.y;
		float z = point.z;
		point.x = m[0] * x + m[3] * y + m[6] * z + _41;
		point.y = m[1] * x + m[4] * y + m[7] * z + _42;
		point.z = m[2] * x + m[5] * y + m[8] * z + _43;
	}
	// Inliner IL size: 108
	// BW1W120 00518b90 BW1M119 inlined
	void ScaleMatrixOnly(float scale)
	{
		m[0] *= scale;
		m[1] *= scale;
		m[2] *= scale;
		m[3] *= scale;
		m[4] *= scale;
		m[5] *= scale;
		m[6] *= scale;
		m[7] *= scale;
		m[8] *= scale;
	}
	// Inliner IL size: 156
	// BW1W120 00518bf0 BW1M119 inlined
	void __fastcall TransformVector(LHPoint& point) const
	{
		float x = point.x;
		float y = point.y;
		float z = point.z;
		point.x = m[0] * x + m[3] * y + m[6] * z;
		point.y = m[1] * x + m[4] * y + m[7] * z;
		point.z = m[2] * x + m[5] * y + m[8] * z;
	}
	// Inliner IL size: 83, plus the nested SetIdentity
	// BW1W120 inlined BW1M119 inlined
	void SetRotationX(float angle)
	{
		SetIdentity();
		m[4] = m[8] = cos(angle);
		m[7] = sin(angle);
		m[5] = -m[7];
	}
};

#endif /* BW1_DECOMP_LH_MATRIX_INCLUDED_H */
