#ifndef BW1_DECOMP_LH_MATRIX_HELPERS_INCLUDED_H
#define BW1_DECOMP_LH_MATRIX_HELPERS_INCLUDED_H

#include <math.h> /* For atan2f, cos, sin, sqrt */

#include "LH3DMath.h" /* For LH3D_BLEND, LH3D_BLEND2 */
#include "LHMatrix.h" /* For struct LHMatrix */
#include "LHPoint.h"  /* For struct LHPoint */

// These can't live in LHMatrix.h: every game unit sees that header through BlackPCH.h, so declaring them there moves
// c2's symbol numbering and takes matched functions such as WorshipSite::SaveObject out of their matching windows.

// Inliner IL size: 77, plus the nested SetIdentity
// BW1W120 inlined BW1M119 inlined
inline void SetRotationZ(LHMatrix& matrix, float angle)
{
	matrix.SetIdentity();
	matrix.m[0] = matrix.m[4] = cos(angle);
	matrix.m[3] = sin(angle);
	matrix.m[1] = -matrix.m[3];
}

// Inliner IL size: 55
// BW1W120 inlined BW1M119 inlined
inline void PostTranslation(LHMatrix& matrix, float x, float y, float z)
{
	matrix.GetPos().x += x;
	matrix.GetPos().y += y;
	matrix.GetPos().z += z;
}

// Inliner IL size: 49
// BW1W120 inlined BW1M119 inlined
inline float TransformX(float x, float y, float z, const LHMatrix& matrix)
{
	return x * matrix._11 + y * matrix._21 + z * matrix._31 + matrix._41;
}

// Inliner IL size: 49
// BW1W120 inlined BW1M119 inlined
inline float TransformY(float x, float y, float z, const LHMatrix& matrix)
{
	return x * matrix._12 + y * matrix._22 + z * matrix._32 + matrix._42;
}

// Inliner IL size: 49
// BW1W120 inlined BW1M119 inlined
inline float TransformZ(float x, float y, float z, const LHMatrix& matrix)
{
	return x * matrix._13 + y * matrix._23 + z * matrix._33 + matrix._43;
}

// Inliner IL size: 56
// BW1W120 inlined BW1M119 inlined
inline float TransformX(const LHPoint& point, const LHMatrix& matrix)
{
	return point.x * matrix._11 + point.y * matrix._21 + point.z * matrix._31 + matrix._41;
}

// Inliner IL size: 56
// BW1W120 inlined BW1M119 inlined
inline float TransformY(const LHPoint& point, const LHMatrix& matrix)
{
	return point.x * matrix._12 + point.y * matrix._22 + point.z * matrix._32 + matrix._42;
}

// Inliner IL size: 56
// BW1W120 inlined BW1M119 inlined
inline float TransformZ(const LHPoint& point, const LHMatrix& matrix)
{
	return point.x * matrix._13 + point.y * matrix._23 + point.z * matrix._33 + matrix._43;
}

// Inliner IL size: 630
// BW1W120 inlined BW1M119 inlined
inline void SetBlend(LHMatrix& matrix, const LHMatrix& from, const LHMatrix& to_b, const LHMatrix& to_c, float t_b,
                     float t_c)
{
	matrix._11 = LH3D_BLEND2(from._11, to_b._11, to_c._11, t_b, t_c);
	matrix._12 = LH3D_BLEND2(from._12, to_b._12, to_c._12, t_b, t_c);
	matrix._13 = LH3D_BLEND2(from._13, to_b._13, to_c._13, t_b, t_c);
	matrix._21 = LH3D_BLEND2(from._21, to_b._21, to_c._21, t_b, t_c);
	matrix._22 = LH3D_BLEND2(from._22, to_b._22, to_c._22, t_b, t_c);
	matrix._23 = LH3D_BLEND2(from._23, to_b._23, to_c._23, t_b, t_c);
	matrix._31 = LH3D_BLEND2(from._31, to_b._31, to_c._31, t_b, t_c);
	matrix._32 = LH3D_BLEND2(from._32, to_b._32, to_c._32, t_b, t_c);
	matrix._33 = LH3D_BLEND2(from._33, to_b._33, to_c._33, t_b, t_c);
	matrix._41 = LH3D_BLEND2(from._41, to_b._41, to_c._41, t_b, t_c);
	matrix._42 = LH3D_BLEND2(from._42, to_b._42, to_c._42, t_b, t_c);
	matrix._43 = LH3D_BLEND2(from._43, to_b._43, to_c._43, t_b, t_c);
}

#define LHMATRIX_POST_SCALE_XZ(matrix, scale_x, scale_z)                                                               \
	(matrix).GetVectorX().x *= scale_x;                                                                                \
	(matrix).GetVectorX().z *= scale_z;                                                                                \
	(matrix).GetVectorY().x *= scale_x;                                                                                \
	(matrix).GetVectorY().z *= scale_z;                                                                                \
	(matrix).GetVectorZ().x *= scale_x;                                                                                \
	(matrix).GetVectorZ().z *= scale_z;                                                                                \
	(matrix).GetPos().x *= scale_x;                                                                                    \
	(matrix).GetPos().z *= scale_z

#define LHMATRIX_TRANSFORM_COMPONENT(point, matrix, axis)                                                              \
	((point).x * (matrix).GetVectorX().axis + (point).y * (matrix).GetVectorY().axis +                                 \
	 (point).z * (matrix).GetVectorZ().axis + (matrix).GetPos().axis)

#define LHMATRIX_SET_VECTORS(result, x_axis, y_axis, z_axis, position)                                                 \
	(result)._11 = (x_axis).x;                                                                                         \
	(result)._12 = (x_axis).y;                                                                                         \
	(result)._13 = (x_axis).z;                                                                                         \
	(result)._21 = (y_axis).x;                                                                                         \
	(result)._22 = (y_axis).y;                                                                                         \
	(result)._23 = (y_axis).z;                                                                                         \
	(result)._31 = (z_axis).x;                                                                                         \
	(result)._32 = (z_axis).y;                                                                                         \
	(result)._33 = (z_axis).z;                                                                                         \
	(result)._41 = (position).x;                                                                                       \
	(result)._42 = (position).y;                                                                                       \
	(result)._43 = (position).z

// Blends the rotation of from towards to by t into result; result keeps its translation.
#define LHMATRIX_BLEND_MATRIX_ONLY(result, from, to, t)                                                                \
	(result)._11 = ((to)._11 - (from)._11) * (t) + (from)._11;                                                         \
	(result)._12 = ((to)._12 - (from)._12) * (t) + (from)._12;                                                         \
	(result)._13 = ((to)._13 - (from)._13) * (t) + (from)._13;                                                         \
	(result)._21 = ((to)._21 - (from)._21) * (t) + (from)._21;                                                         \
	(result)._22 = ((to)._22 - (from)._22) * (t) + (from)._22;                                                         \
	(result)._23 = ((to)._23 - (from)._23) * (t) + (from)._23;                                                         \
	(result)._31 = ((to)._31 - (from)._31) * (t) + (from)._31;                                                         \
	(result)._32 = ((to)._32 - (from)._32) * (t) + (from)._32;                                                         \
	(result)._33 = ((to)._33 - (from)._33) * (t) + (from)._33

// Blends the rotation of from towards to_b by t_b and to_c by t_c into result; result keeps its translation.
#define LHMATRIX_BLEND2_MATRIX_ONLY(result, from, to_b, to_c, t_b, t_c)                                                \
	(result)._11 = LH3D_BLEND2((from)._11, (to_b)._11, (to_c)._11, t_b, t_c);                                          \
	(result)._12 = LH3D_BLEND2((from)._12, (to_b)._12, (to_c)._12, t_b, t_c);                                          \
	(result)._13 = LH3D_BLEND2((from)._13, (to_b)._13, (to_c)._13, t_b, t_c);                                          \
	(result)._21 = LH3D_BLEND2((from)._21, (to_b)._21, (to_c)._21, t_b, t_c);                                          \
	(result)._22 = LH3D_BLEND2((from)._22, (to_b)._22, (to_c)._22, t_b, t_c);                                          \
	(result)._23 = LH3D_BLEND2((from)._23, (to_b)._23, (to_c)._23, t_b, t_c);                                          \
	(result)._31 = LH3D_BLEND2((from)._31, (to_b)._31, (to_c)._31, t_b, t_c);                                          \
	(result)._32 = LH3D_BLEND2((from)._32, (to_b)._32, (to_c)._32, t_b, t_c);                                          \
	(result)._33 = LH3D_BLEND2((from)._33, (to_b)._33, (to_c)._33, t_b, t_c)

// Blends from towards to by t into result; result is evaluated once for every component.
#define LHPOINT_BLEND(result, from, to, t)                                                                             \
	(result).x = LH3D_BLEND((from).x, (to).x, t);                                                                      \
	(result).y = LH3D_BLEND((from).y, (to).y, t);                                                                      \
	(result).z = LH3D_BLEND((from).z, (to).z, t)

// Blends from towards to by t into result with one call to Set; result is evaluated once.
#define LHPOINT_BLEND_SET(result, from, to, t)                                                                         \
	(result).Set(LH3D_BLEND((from).x, (to).x, t), LH3D_BLEND((from).y, (to).y, t), LH3D_BLEND((from).z, (to).z, t))

// Blends from towards to by t and stores the blend less base in result; result is evaluated once for every component.
#define LHPOINT_BLEND_SUB(result, from, to, t, base)                                                                   \
	(result).x = LH3D_BLEND((from).x, (to).x, t) - (base).x;                                                           \
	(result).y = LH3D_BLEND((from).y, (to).y, t) - (base).y;                                                           \
	(result).z = LH3D_BLEND((from).z, (to).z, t) - (base).z

// Blends from towards to_b by t_b and to_c by t_c into result; result is evaluated once for every component.
#define LHPOINT_BLEND2(result, from, to_b, to_c, t_b, t_c)                                                             \
	(result).x = LH3D_BLEND2((from).x, (to_b).x, (to_c).x, t_b, t_c);                                                  \
	(result).y = LH3D_BLEND2((from).y, (to_b).y, (to_c).y, t_b, t_c);                                                  \
	(result).z = LH3D_BLEND2((from).z, (to_b).z, (to_c).z, t_b, t_c)

inline float LHPoint::GetElevation() const
{
	float horizontal = sqrt(x * x + z * z);
	return atan2f(y, horizontal);
}

// In LHMatrix either body drops WorshipSite::SaveObject (BW1W120) 100 -> 99.904, both also BuildAudioTags -> 99.988.
inline void __fastcall LHMatrix::PreTranslation(const LHPoint& translation)
{
	_41 += translation.x * _11 + translation.y * _21 + translation.z * _31;
	_42 += translation.x * _12 + translation.y * _22 + translation.z * _32;
	_43 += translation.x * _13 + translation.y * _23 + translation.z * _33;
}

inline void LHMatrix::PreTranslation(float x, float y, float z)
{
	_41 += x * _11 + y * _21 + z * _31;
	_42 += x * _12 + y * _22 + z * _32;
	_43 += x * _13 + y * _23 + z * _33;
}

#endif /* BW1_DECOMP_LH_MATRIX_HELPERS_INCLUDED_H */
