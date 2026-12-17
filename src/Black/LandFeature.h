#ifndef BW1_DECOMP_LAND_FEATURE_INCLUDED_H
#define BW1_DECOMP_LAND_FEATURE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

#include <re_common.h> /* For bool32_t */

class LH3DObject;
struct LHPoint;
class Object;

#define ENUM_BIG_SQUARE_COUNT     32
#define ENUM_BIG_SQUARE_CELLS     16
#define ENUM_BIG_SQUARE_BORDER    4
#define ENUM_BIG_SQUARE_SPAN      (ENUM_BIG_SQUARE_CELLS + ENUM_BIG_SQUARE_BORDER * 2)
#define ENUM_BIG_SQUARE_LAST_CELL 0x1ff

enum ENUM_BIG_SQUARE_STATE
{
	ENUM_BIG_SQUARE_STATE_FIRST_FIXED,
	ENUM_BIG_SQUARE_STATE_FIXED,
	ENUM_BIG_SQUARE_STATE_MOBILE,
	ENUM_BIG_SQUARE_STATE_FINISHED,
	ENUM_BIG_SQUARE_STATE_LAST,
};

class EnumLH3DObjectOnBigSquare
{
public:
	// BW1W120 005e2a90 BW1M119 01380900
	static void __fastcall Init(unsigned long x, unsigned long z);
	// BW1W120 005e2c30 BW1M119 013805f0
	static LH3DObject* GetNext();
	// BW1W120 005e2ba0 BW1M119 013807c0
	static void GetNextMapCell();
};

#define LAND_FEATURE_NEAR_CLIPPING_FORCED     0.1f
#define LAND_FEATURE_NEAR_CLIPPING_MIN        0.3f
#define LAND_FEATURE_NEAR_CLIPPING_MAX        3.5f
#define LAND_FEATURE_NEAR_CLIPPING_MAX_HEIGHT 20.0f
#define LAND_FEATURE_NEAR_CLIPPING_RANGE      3.2f

struct LandFeature
{
	uint8_t field_0x0[0x1];

	// BW1W120 005e2d10 BW1M119 01030de0
	static void __fastcall DrawWorm(LHPoint* pos);
	// BW1W120 005e2f30 BW1M119 01024990
	static float GetNearClipping();
};

#define LAND_FEATURE_UNSET_LAND_NUMBER     74
#define LAND_FEATURE_WATERFALL_LAND_NUMBER 3
#define LAND_FEATURE_ARCH_LAND_NUMBER      4
#define LAND_FEATURE_COAST_FIX_LAND_NUMBER 10

#define LAND_FEATURE_MISC_PATH           "Data\\MISC\\"
#define LAND_FEATURE_WATERFALL_MESH_PATH LAND_FEATURE_MISC_PATH "waterfall3.l3d"
#define LAND_FEATURE_ARCH_MESH_PATH      LAND_FEATURE_MISC_PATH "arche.l3d"
#define LAND_FEATURE_DINOSAUR_MESH_PATH  LAND_FEATURE_MISC_PATH "dinosaur.l3d"

#define LAND_FEATURE_MILLISECONDS_PER_SECOND 1000.0f
#define LAND_FEATURE_WATERFALL_ANIM_SPEED    0.5f
#define LAND_FEATURE_WATERFALL_CIRCLE_FRAME  0x30

// BW1W120 005e2ff0 BW1M119 01380310
void RequestChangeTexture(Object* object);
// BW1W120 005e3770 BW1M119 01019300
void DesignedWaterFall();

// BW1W120 005e3260 BW1M119 0137fcc0
void RequestChangeTexture(LH3DObject* object);

// BW1W120 00d1a2f8
extern bool32_t ForceMinimumNearClipping;
// BW1W120 00bf34d4 BW1M119 01979acc
extern float CameraFieldOfView;

#endif /* BW1_DECOMP_LAND_FEATURE_INCLUDED_H */
