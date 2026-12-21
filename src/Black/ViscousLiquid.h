#ifndef BW1_DECOMP_VISCOUS_LIQUID_INCLUDED_H
#define BW1_DECOMP_VISCOUS_LIQUID_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <re_common.h> /* For bool32_t */

#include <Lionhead/LH3DLib/development/LHCoordF.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>

// Forward Declares

class GameOSFile;
struct LH3DMaterial;
struct LH3DMesh;
struct LH3DPrimitive;
struct LHMatrix;
struct LHPoint;
class LH3DObject;
class Object;

struct FragVertex
{
	LHPoint  Pos;
	LHCoordF Uv;

	// Constructors

	// BW1W120 0076d970 BW1M119 011c39b8 (LHCombined Release)
	FragVertex();
};

struct FragTriangle
{
	int        Group;
	FragVertex vertices[0x3];
	int        Neighbours[0x3];
	int        Index;
	int        Level;
	int        OriginalLevel;

	// Non-virtual methods

	// BW1W120 007f7710 BW1M119 011010e0 (LHCombined Release)
	void Fragment(FragTriangle* result);
	// BW1W120 007f8810 BW1M119 010d7ca0 (LHCombined Release)
	void AddToPrimitive(LHPoint* pos, LHPoint* velocity, float radius, long depth, FragTriangle* old_triangles,
	                    FragTriangle* new_triangles);
	// BW1W120 007f8a20 BW1M119 010a1310 (LHCombined Release)
	int GetNumberHit(LHPoint* pos, LHPoint* velocity, float radius);
};

struct FragPrimitive
{
	LH3DPrimitive* Lh3dPrimitive; /* 0x0 */
	int            TriangleCount;
	uint32_t       SubmeshIndex;
	uint32_t       PrimitiveIndex;
	FragTriangle*  triangle; /* 0x10 */

	// Constructors

	// BW1W120 0076d7a0 BW1M119 01165fa0
	FragPrimitive(GameOSFile& file, LH3DMesh* mesh);
	// BW1W120 007f72b0 BW1M119 011016f0 (LHCombined Release)
	FragPrimitive(LH3DPrimitive* primitive, LHMatrix* matrix, long submesh_index, long primitive_index);
	// BW1W120 007f8970 BW1M119 010ed8f0 (LHCombined Release)
	FragPrimitive(FragTriangle* triangles, long triangle_count, LH3DMaterial* material, long submesh_index,
	              long primitive_index);

	// Destructors

	// BW1W120 007f7950 BW1M119 01064910 (LHCombined Release)
	~FragPrimitive();

	// Static data

	// BW1W120 00c371b0 BW1M119 011ceb0c (LHCombined Release)
	static unsigned long g_color;
	// BW1W120 00e9a0f8 BW1M119 011f7108 (LHCombined Release)
	static unsigned long g_color_spec;

	// Non-virtual methods

	// BW1W120 007f7ed0 BW1M119 0112e760 (LHCombined Release)
	void Draw(LHMatrix* matrix, LHPoint& pos, bool snow_pass);
	// BW1W120 007f8740 BW1M119 0111c2d0 (LHCombined Release)
	void FixAttachedEdges();
	// BW1W120 0076e2d0 BW1M119 011646b0
	int Impact(LHPoint* pos, LHPoint* velocity, float radius, FragPrimitive** fragments, Object* object);
	// BW1W120 0076dae0 BW1M119 01165a70
	bool GetRandomSurfacePos(LHPoint* pos, float (*rand_func)(float));
	// BW1W120 0076d980 BW1M119 01165c50
	void WriteToFile(GameOSFile& file);
};

struct FragMesh
{
	Object*         LastHitter;
	int             count;
	int             TriangleCount;
	FragPrimitive** primitives;
	uint32_t        Color;
	uint32_t        Specular;
	float           FractionRemaining;
	int             SnowLevel;
	bool32_t        NoSnow;
	bool32_t        KeepSnowLevel;

	// Static data

	// BW1W120 00c371a8 BW1M119 011ceb04 (LHCombined Release)
	static int DoThickness;
	// BW1W120 00c371ac BW1M119 011ceb08 (LHCombined Release)
	static int DoBacks;

	// Constructors

	// BW1W120 007f6f00 BW1M119 010fddf0 (LHCombined Release)
	FragMesh(LH3DObject* object);
	// BW1W120 0076d520 BW1M119 01166590
	FragMesh(GameOSFile& file, LH3DMesh* mesh);

	// Destructors

	// BW1W120 007f70e0 BW1M119 0110fa40 (LHCombined Release)
	~FragMesh();

	// Non-virtual methods

	// BW1W120 007f6ee0 BW1M119 011456e0 (LHCombined Release)
	void SetToZero();
	// BW1W120 007f70e0 BW1M119 0110fa40 (LHCombined Release)
	void _dt();
	// BW1W120 0076d4c0 BW1M119 01166790
	bool GetRandomSurfacePos(LHPoint* pos, float (*rand_func)(float));
	// BW1W120 0076d680 BW1M119 011663a0
	void WriteToFile(GameOSFile& file);
	// BW1W120 0076dc30 BW1M119 01165010
	void SplitUnconnectedGroups(bool flag, Object* object, LHPoint& centre);
	// BW1W120 007f7e30 BW1M119 011298d0 (LHCombined Release)
	void MarkTrianglesNeighbours(FragTriangle* triangle, long group, int* counts);
	// BW1W120 007f7960 BW1M119 010c1510 (LHCombined Release)
	void Draw(LHMatrix* matrix, LHPoint& pos);
	// BW1W120 007f7d40 BW1M119 01162ea0
	void Impact(LHPoint* pos, LHPoint* velocity, float radius, Object* object);
	// BW1W120 007f7230 BW1M119 010ffb80 (LHCombined Release)
	float WorkOutFractionRemaining();
};

#endif /* BW1_DECOMP_VISCOUS_LIQUID_INCLUDED_H */
