#ifndef BW1_DECOMP_LH_MATRIX_HELPERS_INCLUDED_H
#define BW1_DECOMP_LH_MATRIX_HELPERS_INCLUDED_H

#include <math.h> /* For cos, sin */

#include "LH3DMath.h" /* For LH3D_BLEND2 */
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

// Negate one row of matrix in place.
#define LHMATRIX_NEGATE_VECTOR_Y(matrix)                                                                               \
	(matrix).m[3] = -(matrix).m[3];                                                                                    \
	(matrix).m[4] = -(matrix).m[4];                                                                                    \
	(matrix).m[5] = -(matrix).m[5]

#define LHMATRIX_NEGATE_VECTOR_Z(matrix)                                                                               \
	(matrix).m[6] = -(matrix).m[6];                                                                                    \
	(matrix).m[7] = -(matrix).m[7];                                                                                    \
	(matrix).m[8] = -(matrix).m[8]

#endif /* BW1_DECOMP_LH_MATRIX_HELPERS_INCLUDED_H */
