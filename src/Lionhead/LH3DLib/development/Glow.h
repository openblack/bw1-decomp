#ifndef BW1_DECOMP_GLOW_INCLUDED_H
#define BW1_DECOMP_GLOW_INCLUDED_H

#include <stdint.h> /* For uint32_t, uint8_t */

#include "LH3DMaterial.h" /* For struct LH3DMaterial */
#include "LHMatrix.h"     /* For struct LHMatrix */
#include "LHPoint.h"      /* For struct LHPoint */

// Forward Declares

class LH3DObject;
struct LH3DColor;
struct LH3DOrientSprite;

#define GLOW_SPRITE_FRAME        22
#define GLOW_CORE_SIZE_FACTOR    2.0f
#define GLOW_HALO_SIZE_FACTOR    1.2f
#define GLOW_SHAFT_SIDES         8
#define GLOW_HALO_COLOUR(colour) ((((colour) >> 1) & 0x7f7f7f) + 0xff808080)
#define WHITE_GLOW_QUADS         8

enum GLOW_TYPE
{
	GLOW_TYPE_SPOT = 1,
};

enum GLOW_FLAG
{
	GLOW_FLAG_SHAFT = 0x1,
	GLOW_FLAG_ORIENTED = 0x8,
};

struct Glow
{
	uint32_t Size; /* 0x0 */
	int      Type;
	LHPoint  Colour;
	LHPoint  Position; /* 0x14 */
	uint8_t  field_0x20[0x18];
	LHMatrix Orientation; /* 0x38 */
	float    ShaftLength; /* 0x68 */
	uint32_t Flags;
	float    ConeAngle; /* 0x70 */
	uint8_t  field_0x74[0x4c];
	float    Intensity; /* 0xc0 */
};
static_assert(sizeof(Glow) == 0xc4, "Data type is of wrong size");

class GlowManager
{
public:
	LH3DColor*        Colours; /* 0x0 */
	LHPoint*          Points;
	long*             Indices;
	float*            UVs;
	long              NumVertices; /* 0x10 */
	long              NumIndices;
	LH3DOrientSprite* Sprite; /* 0x18 */
	int               NumGlows;
	uint8_t*          Data; /* 0x20 */
	float             Time;

	// Constructors

	// BW1W120 0083d750 BW1M119 010cf0d0 (LHCombined Release)
	GlowManager();
	// BW1W120 0083d7b0 BW1M119 010cf040 (LHCombined Release)
	~GlowManager();

	// Non-virtual methods

	// BW1W120 0083d7d0 BW1M119 010cedf0 (LHCombined Release)
	void Load(char* file_name);
	// BW1W120 0083d820 BW1M119 010ced90 (LHCombined Release)
	int clip256(float channel);
	// BW1W120 0083d850 BW1M119 010ced30 (LHCombined Release)
	static float GetWibble(float phase);
	// BW1W120 0083d860 BW1M119 010cec40 (LHCombined Release)
	void DrawGlowAtPoint(LHPoint& point, LH3DColor& colour, float size);
	// BW1W120 0083d8d0 BW1M119 010ce370 (LHCombined Release)
	void Draw(LH3DObject* object, float scale, bool volumetric);
	// BW1W120 0083de50 BW1M119 010ce130 (LHCombined Release)
	void DrawWhiteScreen(unsigned long left_colour, unsigned long right_colour);
	// BW1W120 0083dfe0 BW1M119 010cdc10 (LHCombined Release)
	void DrawWhiteGlow(LHPoint start, LHPoint end, float start_height, float end_height, float start_radius,
	                   float end_radius, unsigned long colour);
	// BW1W120 0083e4e0 BW1M119 010cdbb0 (LHCombined Release)
	void DrawFogLayer(LHPoint, LHPoint, int, int, float, unsigned long, LH3DMaterial*);
};

struct AEChurchLight
{
	int           NumQuads; /* 0x0 */
	LHPoint       Position;
	float         Length; /* 0x10 */
	LH3DMaterial* Material;
	int           QuadsPerBatch;
	LH3DColor*    Colours;
	LHPoint*      Points; /* 0x20 */
	long*         Indices;
	float*        UVs;
	int           NumVertices;
	int           NumIndices; /* 0x30 */
	int           NumVertexPairs;

	// Constructors

	// BW1W120 0083d740 BW1M119 010cf560 (LHCombined Release)
	AEChurchLight();
	// BW1W120 0083c8d0 BW1M119 010cf420 (LHCombined Release)
	~AEChurchLight()
	{
		delete[] Colours;
		delete[] Points;
		delete[] Indices;
		delete[] UVs;
		delete Material;
	}

	// Non-virtual methods

	// BW1W120 inlined BW1M119 015444d0
	void Draw() { DrawLight(); }
	// BW1W120 0083d380 BW1M119 010cf820 (LHCombined Release)
	void FlipYs(float height);
	// BW1W120 0083d3c0 BW1M119 010cf6c0 (LHCombined Release)
	void CalcLighting(float length, LHPoint* position);
	// BW1W120 0083d4b0 BW1M119 010cf5d0 (LHCombined Release)
	void DrawLight();
};

class VolLightManager
{
public:
	int            NumLights; /* 0x0 */
	AEChurchLight* Lights;

	// Non-virtual methods

	// BW1W120 inlined BW1M119 inlined
	void Draw()
	{
		for (int i = 0; i < NumLights; i++)
		{
			Lights[i].Draw();
		}
	}
};

#endif /* BW1_DECOMP_GLOW_INCLUDED_H */
