#ifndef BW1_DECOMP_LH3D_HAIR_INCLUDED_H
#define BW1_DECOMP_LH3D_HAIR_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t */

#include "MeshIntersect.h" /* For struct MeshIntersect */
#include "LHPoint.h"       /* For struct LHPoint */

// Forward Declares

struct HairGroup;
class LHFile;

struct LH3DHair
{
	float         Sweep[3][3];
	uint32_t      Flags;
	uint32_t      field_0x28;
	uint32_t      field_0x2c;
	uint32_t      field_0x30;
	LHPoint*      Points;
	MeshIntersect intersect;
	HairGroup*    hair_group; /* 0x60 */

	// Constructors

	// BW1W120 00846680 BW1M119 inlined
	LH3DHair();
	// BW1W120 inlined BW1M119 011122d0
	~LH3DHair()
	{
		if (Points != NULL)
		{
			delete[] Points;
		}
	}

	// Non-virtual methods

	// BW1W120 008466b0 BW1M119 010427c0 (LHCombined Release)
	int UsingSweep();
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
	void Update(float time_step);
	// BW1W120 00847060 BW1M119 01040df0 (LHCombined Release)
	void Draw();
	// BW1W120 00847770 BW1M119 01040d80 (LHCombined Release)
	void SetSweepX(float value);
	// BW1W120 008477d0 BW1M119 01040d10 (LHCombined Release)
	void SetSweepY(float value);
	// BW1W120 00847830 BW1M119 01040ca0 (LHCombined Release)
	void SetSweepZ(float value);
	// BW1W120 00847890 BW1M119 01040b30 (LHCombined Release)
	void ReadBinary(LHFile* file, long reserved, long num_segments, HairGroup* group);
	// BW1W120 00847960 BW1M119 01040a40 (LHCombined Release)
	void WriteBinary(LHFile* file);
};

#endif /* BW1_DECOMP_LH3D_HAIR_INCLUDED_H */
