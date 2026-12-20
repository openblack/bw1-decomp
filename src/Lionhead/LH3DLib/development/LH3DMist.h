#ifndef BW1_DECOMP_LH3D_MIST_INCLUDED_H
#define BW1_DECOMP_LH3D_MIST_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "LH3DStaticObject.h" /* For struct LH3DStaticObject */

enum LH3D_MIST_FLAG
{
	LH3D_MIST_FLAG_VISIBLE = 0x1,
	LH3D_MIST_FLAG_ANIMATED = 0x2,
};
#define LH3D_MIST_MESH_PATH          ".\\data\\Landscape\\mist.l3d"
#define LH3D_MIST_ANIMATION_FRAMES   16
#define LH3D_MIST_DEFAULT_ALPHA      0x80
#define LH3D_MIST_DEFAULT_RATIO      3.0f
#define LH3D_MIST_BOUNDING_BOX_SCALE 0.55f

class LH3DMist : public LH3DStaticObject
{
public:
	uint32_t  Flags;
	int       AnimTime;
	float     Scale;
	float     Ratio;
	uint32_t  Alpha;
	LH3DMist* next;
	uint32_t  field_0x98;

	// BW1W120 00e9a120 BW1M119 012d3604 (LHCombined Release)
	static LH3DMist* g_first_mist;
	// BW1W120 00e9a11c BW1M119 012d3608 (LHCombined Release)
	static LH3DMesh* g_mesh_mist;

	// Constructors

	// BW1W120 007f9560 BW1M119 010b2e10 (LHCombined Release)
	LH3DMist();

	// Destructor

	// BW1W120 007fa890 BW1M119 010b2380 (LHCombined Release)
	~LH3DMist();

	// Static methods

	// BW1W120 007f9540 BW1M119 010b2f60 (LHCombined Release)
	static bool32_t Close();

	// Virtual methods

	// BW1W120 007fa960 BW1M119 010b2330 (LHCombined Release)
	virtual void Release();
	// BW1W120 007fa2f0 BW1M119 010b22f0 (LHCombined Release)
	virtual bool32_t IsFootPrintOnTexture();
	// BW1W120 007fa7f0 BW1M119 01026820 (LHCombined Release)
	virtual void AddDrawing();
	// BW1W120 007fa790 BW1M119 010b2680 (LHCombined Release)
	virtual bool32_t DrawWithClipping();
	// BW1W120 007fa300 BW1M119 01022740 (LHCombined Release)
	virtual void Draw();
};

#endif /* BW1_DECOMP_LH3D_MIST_INCLUDED_H */
