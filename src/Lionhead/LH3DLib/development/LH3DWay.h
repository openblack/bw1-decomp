#ifndef BW1_DECOMP_LH3D_WAY_INCLUDED_H
#define BW1_DECOMP_LH3D_WAY_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "LH3DColor.h" /* For struct LH3DColor */
#include "LHPoint.h"   /* For struct LHPoint */

// Entries in a way's arc length table, sampled evenly along one segment.
#define LH3D_WAY_TRANSFORM_SIZE 128

#define LH3D_WAY_MAKE_UNIT(point)                                                                                      \
	do                                                                                                                 \
	{                                                                                                                  \
		LHPoint& unit = (point);                                                                                       \
		unit *= InverseSquareRoot(((unit.x) * (unit.x)) + ((unit.y) * (unit.y)) + ((unit.z) * (unit.z)));              \
	} while (0)

class LH3DWay
{
public:
	struct Running
	{
		long     Segment;
		float    Transform[LH3D_WAY_TRANSFORM_SIZE];
		float    Fraction;
		LH3DWay* way;

		// Constructors

		// BW1W120 00843ed0 BW1M119 010d2c70 (LHCombined Release)
		Running(LH3DWay* way);

		// Non-virtual methods

		// BW1W120 00843f00 BW1M119 010d2890 (LHCombined Release)
		void ComputeTransform();
		// BW1W120 00844280 BW1M119 010d2480 (LHCombined Release)
		void GetPosAtTime(long time, LHPoint* point);
	};

	uint16_t Size; /* 0x0 */
	uint8_t  Type;
	uint8_t  field_0x3;
	long     NumPoints;
	float    Tension;
	float    Length;
	int32_t  NumFrames; /* 0x10 */
	LHPoint* Points;
	LHPoint* ListExtra;
	float*   Times;
	float*   Speeds; /* 0x20 */

	// BW1W120 00ef6554 BW1M119 01342384 (LHCombined Release)
	static LH3DColor g_color;
	// BW1W120 00ef6558 BW1M119 01342388 (LHCombined Release)
	static LHPoint* g_normal;

	// Static methods

	// BW1W120 00842e70 BW1M119 010d4160 (LHCombined Release)
	static LH3DWay* Create(long num_points);
	// BW1W120 00843450 BW1M119 010d39a0 (LHCombined Release)
	static void SetNormal(long index, LHPoint* normal);
	// BW1W120 inlined BW1M119 inlined
	static float GetDistance(const LHPoint* from, const LHPoint* to)
	{
		LHPoint offset;
		offset.Set(from);
		offset.Sub(to);
		return offset.GetNorme();
	}

	// Non-virtual methods

	// BW1W120 00842f30 BW1M119 010d4090 (LHCombined Release)
	void SetPointIndexed(long index, LHPoint* point);
	// BW1W120 00842f60 BW1M119 010d3f30 (LHCombined Release)
	void ComputeTangant(long index, LHPoint* tangent);
	// BW1W120 00843050 BW1M119 010d3b40 (LHCombined Release)
	void FinishSetup();
	// BW1W120 00843370 BW1M119 010d3aa0 (LHCombined Release)
	float GetMassSegment(long segment);
	// BW1W120 008433e0 BW1M119 010d3a00 (LHCombined Release)
	float GetLenghtSegment(long segment);
	// BW1W120 00843480 BW1M119 010d38f0 (LHCombined Release)
	void CreateNormal();
	// BW1W120 008434e0 BW1M119 010d3880 (LHCombined Release)
	void RealseNormal();

	// BW1W120 00842f10 BW1M119 010d4100 (LHCombined Release)
	void Release();
	// BW1W120 00843500 BW1M119 010d35c0 (LHCombined Release)
	void Draw();
	// BW1W120 00843b00 BW1M119 010d2cf0 (LHCombined Release)
	void DrawDisturb(long segment);
	// BW1W120 00844570 BW1M119 010d2200 (LHCombined Release)
	void AdjustPtr();
	// BW1W120 008437b0 BW1M119 010d32d0 (LHCombined Release)
	void GetPosAtTime(long time, LHPoint* point);
	// BW1W120 008439c0 BW1M119 010d3100 (LHCombined Release)
	void GetPosAtSegment(long segment, float t, LHPoint* point);
	// BW1W120 00843740 BW1M119 010d2850 (LHCombined Release)
	LHPoint* GetListExtra(long segment) { return &ListExtra[segment * 2]; }
};
static_assert(sizeof(LH3DWay) == 0x24, "Data type is of wrong size");
static_assert(sizeof(LH3DWay::Running) == 0x20c, "Data type is of wrong size");

#endif /* BW1_DECOMP_LH3D_WAY_INCLUDED_H */
