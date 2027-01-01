#ifndef BW1_DECOMP_LH3D_MESH_VERTICES_INCLUDED_H
#define BW1_DECOMP_LH3D_MESH_VERTICES_INCLUDED_H

#include "LH3DGroup.h"     /* For struct LH3DGroup */
#include "LH3DMesh.h"      /* For struct LH3DMesh */
#include "LH3DPrimitive.h" /* For struct LH3DPrimitive */
#include "LH3DSubMesh.h"   /* For struct LH3DSubMesh */

// In LH3DGroup.h, without LH3DP3.cpp's copy, this function drops 100 -> 0 in LH3DP3 (BW1W120).
inline int LH3DGroup::GetBoneIndex()
{
	return BoneIndex;
}

// In LH3DGroup.h, without LH3DP3.cpp's copy, this function drops 100 -> 0 in LH3DP3 (BW1W120).
inline int LH3DGroup::GetVertexCount()
{
	return vertex_count;
}

// In LH3DMesh.h, without LH3DP3.cpp's copy, this function drops 100 -> 0 in LH3DP3 (BW1W120).
inline LHMatrix* LH3DMesh::GetCurrentMatrix()
{
	return g_current_matrix;
}

// In LH3DMesh.h, Creature Isle's Object::SetUpPhysObAsATree drops 100 -> 98.763 and CreateFakeCreature -> 99.933.
inline bool32_t LH3DMesh::IsBoned() const
{
	return flags & LH3D_MESH_FLAGS_HAS_BONES;
}

// The two counts need all of LH3DSubMesh, whose header includes LH3DMesh.h.
inline long LH3DMesh::GetVerticesCount()
{
	long count = 0;
	for (int i = 0; i < SubmeshCount; i++)
	{
		count += submeshes[i]->GetVerticesCount();
	}
	return count;
}

inline long LH3DMesh::GetTriangleCount()
{
	long count = 0;
	for (int i = 0; i < SubmeshCount; i++)
	{
		count += submeshes[i]->GetTriangleCount();
	}
	return count;
}

#endif /* BW1_DECOMP_LH3D_MESH_VERTICES_INCLUDED_H */
