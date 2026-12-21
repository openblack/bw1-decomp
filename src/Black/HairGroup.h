#ifndef BW1_DECOMP_HAIR_GROUP_INCLUDED_H
#define BW1_DECOMP_HAIR_GROUP_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

// Forward Declares

struct LH3DHair;
struct MeshIntersect;
struct LH3DMaterial;
struct LH3DMesh;
class LHFile;

enum HAIR_GROUP_ALIGNMENT
{
	HAIR_GROUP_ALIGNMENT_NEUTRAL = 0,
	HAIR_GROUP_ALIGNMENT_EVIL = 1,
	HAIR_GROUP_ALIGNMENT_GOOD = 2,
};

#define HAIR_GROUP_ALIGNMENT_THRESHOLD 0.95

struct HairGroup
{
	bool32_t             Visible;
	int                  HairCount;
	uint32_t             Red[3];
	uint32_t             Green[3];
	uint32_t             Blue[3];
	float                Length[3];
	float                Damping[3];
	float                Stiffness[3];
	float                Thickness[3];
	long                 NumSegments;
	long                 MappingIndex;
	float                Alignment;
	float                Height;
	HAIR_GROUP_ALIGNMENT AlignmentType;
	LH3DMesh*            Mesh;
	LH3DHair*            hairs;
	LH3DMaterial*        Material;

	// Non-virtual methods

	// BW1W120 00847010 BW1M119 01041ad0 (LHCombined Release)
	float FloatInterp(float* values);
	// BW1W120 00847710 BW1M119 inlined
	long FloatInterp(long* values);
	// BW1W120 008479e0 BW1M119 01040980 (LHCombined Release)
	void Init(long hair_count);
	// BW1W120 00847a40 BW1M119 01040840 (LHCombined Release)
	void AddHair(MeshIntersect* intersect);
	// BW1W120 00847b50 BW1M119 01040650 (LHCombined Release)
	void DeleteHair(long index);
	// BW1W120 00847c90 BW1M119 01040580 (LHCombined Release)
	void Update(LH3DMesh* mesh, float time_step, float height, LH3DMaterial* material);
	// BW1W120 00847ce0 BW1M119 010404d0 (LHCombined Release)
	void Draw();
	// BW1W120 00847d20 BW1M119 010403f0 (LHCombined Release)
	void Redo();
	// BW1W120 00847d80 BW1M119 010403b0 (LHCombined Release)
	void SetMappingIndex(long mapping_index);
	// BW1W120 00847d90 BW1M119 010402b0 (LHCombined Release)
	void SetNumSegments(long num_segments);
	// BW1W120 00847db0 BW1M119 01040240 (LHCombined Release)
	void SetStiffness(float value);
	// BW1W120 00847e00 BW1M119 010401d0 (LHCombined Release)
	void SetThickness(float value);
	// BW1W120 00847e50 BW1M119 01040160 (LHCombined Release)
	void SetLength(float value);
	// BW1W120 00847ea0 BW1M119 010400f0 (LHCombined Release)
	void SetDamping(float value);
	// BW1W120 00847ef0 BW1M119 01040070 (LHCombined Release)
	void SetRed(float value);
	// BW1W120 00847f60 BW1M119 0103fff0 (LHCombined Release)
	void SetGreen(float value);
	// BW1W120 00847fd0 BW1M119 0103ff70 (LHCombined Release)
	void SetBlue(float value);
	// BW1W120 00848040 BW1M119 011399c0 (LHCombined Release)
	void WriteBinary(LHFile* file);
	// BW1W120 00848180 BW1M119 01138420 (LHCombined Release)
	void ReadBinary(LHFile* file);
};

#endif /* BW1_DECOMP_HAIR_GROUP_INCLUDED_H */
