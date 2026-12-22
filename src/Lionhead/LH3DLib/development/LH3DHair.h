#ifndef BW1_DECOMP_LH3D_HAIR_INCLUDED_H
#define BW1_DECOMP_LH3D_HAIR_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint16_t, uint32_t */

#include "LH3DColor.h"     /* For struct LH3DColor */
#include "LHPoint.h"       /* For struct LHPoint */
#include "MeshIntersect.h" /* For struct MeshIntersect */

#define HAIR_GROUP_NUM_SETTINGS 3

#define HAIR_GROUP_DEFAULT_NUM_SEGMENTS 6
#define HAIR_GROUP_MIN_NUM_SEGMENTS     2
#define HAIR_GROUP_MAX_NUM_SEGMENTS     11
#define HAIR_GROUP_DEFAULT_COLOR        128
#define HAIR_GROUP_DEFAULT_LENGTH       0.5f
#define HAIR_GROUP_DEFAULT_STIFFNESS    0.5f
#define HAIR_GROUP_DEFAULT_DAMPING      0.125f
#define HAIR_GROUP_DEFAULT_THICKNESS    0.05f
#define HAIR_GROUP_MAX_DAMPING          0.25f
#define HAIR_GROUP_FILE_VERSION         0
#define HAIR_GROUP_MAPPING_TEXTURED     1

#define LH3D_HAIR_POINT_SETS 3

#define HAIR_GROUP_ALIGNMENT_THRESHOLD 0.95

// Forward Declares

struct HairGroup;
struct LH3DMaterial;
struct LH3DMesh;
class LHFile;

enum HAIR_GROUP_ALIGNMENT
{
	HAIR_GROUP_ALIGNMENT_NEUTRAL = 0,
	HAIR_GROUP_ALIGNMENT_EVIL = 1,
	HAIR_GROUP_ALIGNMENT_GOOD = 2,
};

enum LH3D_HAIR_FLAG
{
	LH3D_HAIR_FLAG_SWEEP = 0x1,
	LH3D_HAIR_FLAG_SELECTED = 0x2,
};

struct LH3DHair
{
	float         SweepX[HAIR_GROUP_NUM_SETTINGS]; /* 0x0 */
	float         SweepY[HAIR_GROUP_NUM_SETTINGS]; /* 0xc */
	float         SweepZ[HAIR_GROUP_NUM_SETTINGS]; /* 0x18 */
	uint32_t      Flags;                           /* 0x24 */
	LHPoint       field_0x28;
	LHPoint*      Points; /* 0x34 */
	MeshIntersect Intersect;
	HairGroup*    Group; /* 0x60 */

	// Constructors

	// BW1W120 00846680 BW1M119 01042800 (LHCombined Release)
	LH3DHair();

	// Destructor

	// BW1W120 00845b90 BW1M119 011381c0 (LHCombined Release)
	~LH3DHair()
	{
		if (Points != NULL)
		{
			delete[] Points;
		}
	}

	// Non-virtual methods

	// BW1W120 008466b0 BW1M119 010427c0 (LHCombined Release)
	bool32_t UsingSweep();
	// BW1W120 008466c0 BW1M119 01042780 (LHCombined Release)
	void ToggleSweep();
	// BW1W120 008466d0 BW1M119 01042740 (LHCombined Release)
	void SelectOn();
	// BW1W120 008466e0 BW1M119 010426f0 (LHCombined Release)
	void SelectOff();
	// BW1W120 008466f0 BW1M119 01042660 (LHCombined Release)
	float FloatInterp(float* values);
	// BW1W120 00846750 BW1M119 01042420 (LHCombined Release)
	void Init(MeshIntersect* intersect, HairGroup* group);
	// BW1W120 008467c0 BW1M119 01041b60 (LHCombined Release)
	void Update(float time);
	// BW1W120 00847060 BW1M119 01040df0 (LHCombined Release)
	void Draw();
	// BW1W120 00847770 BW1M119 01040d80 (LHCombined Release)
	void SetSweepX(float sweep);
	// BW1W120 008477d0 BW1M119 01040d10 (LHCombined Release)
	void SetSweepY(float sweep);
	// BW1W120 00847830 BW1M119 01040ca0 (LHCombined Release)
	void SetSweepZ(float sweep);
	// BW1W120 00847890 BW1M119 01040b30 (LHCombined Release)
	void ReadBinary(LHFile* file, long version, long num_segments, HairGroup* group);
	// BW1W120 00847960 BW1M119 01040a40 (LHCombined Release)
	void WriteBinary(LHFile* file);
};
static_assert(sizeof(LH3DHair) == 0x64, "Data type is of wrong size");

struct HairGroup
{
	bool32_t             Visible;                            /* 0x0 */
	long                 HairCount;                          /* 0x4 */
	long                 Red[HAIR_GROUP_NUM_SETTINGS];       /* 0x8 */
	long                 Green[HAIR_GROUP_NUM_SETTINGS];     /* 0x14 */
	long                 Blue[HAIR_GROUP_NUM_SETTINGS];      /* 0x20 */
	float                Length[HAIR_GROUP_NUM_SETTINGS];    /* 0x2c */
	float                Damping[HAIR_GROUP_NUM_SETTINGS];   /* 0x38 */
	float                Stiffness[HAIR_GROUP_NUM_SETTINGS]; /* 0x44 */
	float                Thickness[HAIR_GROUP_NUM_SETTINGS]; /* 0x50 */
	long                 NumSegments;                        /* 0x5c */
	long                 MappingIndex;                       /* 0x60 */
	float                Alignment;                          /* 0x64 */
	float                Scale;                              /* 0x68 */
	HAIR_GROUP_ALIGNMENT AlignmentType;                      /* 0x6c */
	LH3DMesh*            Mesh;                               /* 0x70 */
	LH3DHair*            Hairs;                              /* 0x74 */
	LH3DMaterial*        Material;                           /* 0x78 */

	// BW1W120 inlined BW1M119 inlined
	~HairGroup()
	{
		if (Hairs != NULL)
		{
			delete[] Hairs;
		}
	}

	// Non-virtual methods

	// BW1W120 00847010 BW1M119 01041ad0 (LHCombined Release)
	float FloatInterp(float* values);
	// BW1W120 00847710 BW1M119 inlined
	long FloatInterp(long* values);
	// BW1W120 inlined BW1M119 inlined
	float GetLength() { return FloatInterp(Length); }
	// BW1W120 inlined BW1M119 inlined
	float GetStiffness() { return FloatInterp(Stiffness); }
	// BW1W120 inlined BW1M119 inlined
	float GetDamping() { return FloatInterp(Damping); }
	// BW1W120 inlined BW1M119 inlined
	float GetThickness() { return FloatInterp(Thickness); }
	// BW1W120 inlined BW1M119 010419d0 (LHCombined Release)
	long GetBlue() { return FloatInterp(Blue); }
	// BW1W120 inlined BW1M119 010418d0 (LHCombined Release)
	long GetGreen() { return FloatInterp(Green); }
	// BW1W120 inlined BW1M119 010417d0 (LHCombined Release)
	long GetRed() { return FloatInterp(Red); }
	// BW1W120 008479e0 BW1M119 01040980 (LHCombined Release)
	void Init(long count);
	// BW1W120 00847a40 BW1M119 01040840 (LHCombined Release)
	void AddHair(MeshIntersect* intersect);
	// BW1W120 00847b50 BW1M119 01040650 (LHCombined Release)
	void DeleteHair(long index);
	// BW1W120 00847c90 BW1M119 01040580 (LHCombined Release)
	void Update(LH3DMesh* mesh, float time, float scale, LH3DMaterial* material);
	// BW1W120 00847ce0 BW1M119 010404d0 (LHCombined Release)
	void Draw();
	// BW1W120 00847d20 BW1M119 010403f0 (LHCombined Release)
	void Redo();
	// BW1W120 00847d80 BW1M119 010403b0 (LHCombined Release)
	void SetMappingIndex(long mapping_index);
	// BW1W120 00847d90 BW1M119 010402b0 (LHCombined Release)
	void SetNumSegments(long num_segments);
	// BW1W120 00847db0 BW1M119 01040240 (LHCombined Release)
	void SetStiffness(float stiffness);
	// BW1W120 00847e00 BW1M119 010401d0 (LHCombined Release)
	void SetThickness(float thickness);
	// BW1W120 00847e50 BW1M119 01040160 (LHCombined Release)
	void SetLength(float length);
	// BW1W120 00847ea0 BW1M119 010400f0 (LHCombined Release)
	void SetDamping(float damping);
	// BW1W120 00847ef0 BW1M119 01040070 (LHCombined Release)
	void SetRed(float red);
	// BW1W120 00847f60 BW1M119 0103fff0 (LHCombined Release)
	void SetGreen(float green);
	// BW1W120 00847fd0 BW1M119 0103ff70 (LHCombined Release)
	void SetBlue(float blue);
	// BW1W120 00848040 BW1M119 011399c0 (LHCombined Release)
	void WriteBinary(LHFile* file);
	// BW1W120 00848180 BW1M119 01138420 (LHCombined Release)
	void ReadBinary(LHFile* file);
};
static_assert(sizeof(HairGroup) == 0x7c, "Data type is of wrong size");

// BW1W120 00ef7524 BW1M119 011ff12c (LHCombined Release)
extern LH3DMaterial* AMat;
// BW1W120 00ef752c BW1M119 011ff138 (LHCombined Release)
extern LH3DColor caca_color_hair;
// BW1W120 00ef7528 BW1M119 011ff134 (LHCombined Release)
extern LH3DColor caca_specular_hair;

#endif /* BW1_DECOMP_LH3D_HAIR_INCLUDED_H */
