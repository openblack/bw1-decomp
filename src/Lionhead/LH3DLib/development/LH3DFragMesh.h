#ifndef BW1_DECOMP_LH3D_FRAG_MESH_INCLUDED_H
#define BW1_DECOMP_LH3D_FRAG_MESH_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <math.h>   /* For fabs */
#include <stdint.h> /* For uint32_t */

#include "LH3DColor.h" /* For struct LH3DColor */
#include "LHPoint.h"   /* For struct LHPoint */

#include <re_common.h> /* For bool32_t */

// Forward Declares

class GameOSFile;
class LH3DObject;
class Object;
struct LH3DMaterial;
struct LH3DMesh;
struct LH3DPrimitive;
struct LH3DTriangle;
struct LHMatrix;

#define FRAG_TRIANGLE_NONE        -1
#define FRAG_MAX_SORTED_TRIANGLES 2048
#define FRAG_DRAW_BATCH_SIZE      256
#define FRAG_TRIANGLE_VERTICES    3
#define FRAG_POINTS_PER_TRIANGLE  (2 * FRAG_TRIANGLE_VERTICES)
#define FRAG_TEMP_POINTS          1024
#define FRAG_TEMP_INDICES         1024
#define FRAG_POINT_FLOATS         3
#define FRAG_UV_FLOATS            2
#define FRAG_COLOURS_PER_POINT    2
#define FRAG_SAME_POINT_DISTANCE  0.01f
#define FRAG_MAX_GROUPS           64
#define FRAG_GROUND_TOLERANCE     0.1f

struct FragVertex
{
	LHPoint Pos;
	float   U;
	float   V;

	// Constructors

	// BW1W120 0076d970 BW1M119 01063470 (LHCombined Release)
	FragVertex() {}

	// Non-virtual methods

	// BW1W120 inlined BW1M119 inlined
	bool32_t IsSamePoint(const FragVertex& other) const
	{
		return fabs(Pos.x - other.Pos.x) < FRAG_SAME_POINT_DISTANCE &&
		       fabs(Pos.y - other.Pos.y) < FRAG_SAME_POINT_DISTANCE &&
		       fabs(Pos.z - other.Pos.z) < FRAG_SAME_POINT_DISTANCE;
	}
};
static_assert(sizeof(FragVertex) == 0x14, "Data type is of wrong size");

struct FragTriangle
{
	long       Group;
	FragVertex Vertices[FRAG_TRIANGLE_VERTICES];
	long       Neighbours[FRAG_TRIANGLE_VERTICES];
	long       Index;
	long       Level;
	long       StartLevel;

	// Non-virtual methods

	// BW1W120 007f7710 BW1M119 011010e0 (LHCombined Release)
	void Fragment(FragTriangle* pieces);
	// BW1W120 007f8810 BW1M119 010d7ca0 (LHCombined Release)
	void AddToPrimitive(LHPoint* pos, LHPoint* direction, float radius, long depth, FragTriangle* old_triangles,
	                    FragTriangle* new_triangles);
	// BW1W120 007f8a20 BW1M119 010a1310 (LHCombined Release)
	int GetNumberHit(LHPoint* pos, LHPoint* direction, float radius);
};
static_assert(sizeof(FragTriangle) == 0x58, "Data type is of wrong size");

struct FragPrimitive
{
	LH3DMaterial* Material;
	int           NumTriangles;
	uint32_t      SubMesh;
	uint32_t      Primitive;
	FragTriangle* Triangles;

	// BW1W120 00c371b0 BW1M119 011ceb0c (LHCombined Release)
	static unsigned long g_color;
	// BW1W120 00e9a0f8 BW1M119 011f7108 (LHCombined Release)
	static unsigned long g_color_spec;

	// Constructors

	// BW1W120 007f72b0 BW1M119 011016f0 (LHCombined Release)
	FragPrimitive(LH3DPrimitive* primitive, LHMatrix* matrix, long sub_mesh, long index);
	// BW1W120 007f8970 BW1M119 010ed8f0 (LHCombined Release)
	FragPrimitive(FragTriangle* triangles, long count, LH3DMaterial* material, long sub_mesh, long index);
	// BW1W120 0076d7a0 BW1M119 01165fa0
	FragPrimitive(GameOSFile& file, LH3DMesh* mesh);

	// Destructors

	// BW1W120 007f7950 BW1M119 01064910 (LHCombined Release)
	~FragPrimitive();

	// Non-virtual methods

	// BW1W120 007f7ed0 BW1M119 0112e760 (LHCombined Release)
	void Draw(LHMatrix* matrix, LHPoint& pos, bool shadow);
	// BW1W120 007f8740 BW1M119 0111c2d0 (LHCombined Release)
	void FixAttachedEdges();
	// BW1W120 0076d980 BW1M119 01165c50
	void WriteToFile(GameOSFile& file);
	// BW1W120 0076dae0 BW1M119 01165a70
	bool GetRandomSurfacePos(LHPoint* pos, float (*rand_func)(float));
	// BW1W120 0076e2d0 BW1M119 011646b0
	int Impact(LHPoint* pos, LHPoint* velocity, float radius, FragPrimitive** pieces, Object* object);
};
static_assert(sizeof(FragPrimitive) == 0x14, "Data type is of wrong size");

struct FragMesh
{
	Object*         LastHitter;
	int             NumPrimitives;
	int             NumTriangles;
	FragPrimitive** Primitives;
	uint32_t        Color;
	uint32_t        Specular;
	float           FractionRemaining;
	int             SnowLevel;
	bool32_t        NoSnow;
	bool32_t        KeepSnowLevel;

	// BW1W120 00c371a8 BW1M119 011ceb04 (LHCombined Release)
	static bool32_t DoThickness;
	// BW1W120 00c371ac BW1M119 011ceb08 (LHCombined Release)
	static bool32_t DoBacks;

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	FragMesh() { SetToZero(); }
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
	// BW1W120 0076d4c0 BW1M119 01166790
	bool GetRandomSurfacePos(LHPoint* pos, float (*rand_func)(float));
	// BW1W120 0076d680 BW1M119 011663a0
	void WriteToFile(GameOSFile& file);
	// BW1W120 0076dc30 BW1M119 01165010
	void SplitUnconnectedGroups(bool split, Object* object, LHPoint& pos);
	// BW1W120 007f7960 BW1M119 010c1510 (LHCombined Release)
	void Draw(LHMatrix* matrix, LHPoint& pos);
	// BW1W120 007f7d40 BW1M119 01162ea0
	void Impact(LHPoint* pos, LHPoint* velocity, float radius, Object* object);
	// BW1W120 007f7e30 BW1M119 011298d0 (LHCombined Release)
	void MarkTrianglesNeighbours(FragTriangle* triangle, long group, int* counts);
	// BW1W120 007f7230 BW1M119 010ffb80 (LHCombined Release)
	float WorkOutFractionRemaining();
};
static_assert(sizeof(FragMesh) == 0x28, "Data type is of wrong size");

// BW1W120 007f7120 BW1M119 null
bool32_t TriangleUsesVertex(int index, LH3DTriangle* triangle);
// BW1W120 007f7150 BW1M119 010fea20 (LHCombined Release)
bool32_t triangle_shares_with(FragVertex* a, FragVertex* b, FragTriangle* triangle);
// BW1W120 007f7680 BW1M119 010ed540 (LHCombined Release)
bool TwoTrisAreConnected(FragTriangle* a, FragTriangle* b);

// BW1W120 00e920e8 BW1M119 011f710c (LHCombined Release)
extern bool32_t is_melted;
// BW1W120 00e920ec BW1M119 011f7110 (LHCombined Release)
extern long num_in_old_primitive;
// BW1W120 00e920f0 BW1M119 011f7114 (LHCombined Release)
extern long num_in_new_primitive;

#endif /* BW1_DECOMP_LH3D_FRAG_MESH_INCLUDED_H */
