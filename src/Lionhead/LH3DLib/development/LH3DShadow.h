#ifndef BW1_DECOMP_LH3D_SHADOW_INCLUDED_H
#define BW1_DECOMP_LH3D_SHADOW_INCLUDED_H

#include "LHPoint.h" /* For struct LHPoint */

// Forward Declares

struct LH3DMaterial;
struct LH3DTexture;

#define LH3D_SIMPLE_SHADOW_CORNERS         4
#define LH3D_SIMPLE_SHADOW_TRIANGLES       2
#define LH3D_SIMPLE_SHADOW_TEXTURE_SIZE    32
#define LH3D_SIMPLE_SHADOW_HUMAN_HEIGHT    2.0f
#define LH3D_SIMPLE_SHADOW_HALF_WIDTH      0.5f
#define LH3D_SIMPLE_SHADOW_MIN_LENGTH      1.5f
#define LH3D_SIMPLE_SHADOW_GROUND_OFFSET   0.1f
#define LH3D_SIMPLE_SHADOW_MIN_HAND_HEIGHT 50.0f

class LH3DShadow
{
public:
	struct SimpleHumanShadow
	{
		LHPoint  Position;
		float    Height; /* 0xc */
		LHPoint* field_0x10;

		// BW1W120 00880a10 BW1M119 010adc00 (LHCombined Release)
		void __fastcall AddDrawing(LHPoint& position, float height, LHPoint* param_3);
		// BW1W120 00880a40 BW1M119 010ad630 (LHCombined Release)
		void Draw();
	};

	// BW1W120 00faa7dc BW1M119 012d3380 (LHCombined Release)
	static LH3DMaterial* g_handle_shadow_material;
	// BW1W120 00faa7d8 BW1M119 012d3384 (LHCombined Release)
	static LH3DTexture* g_shadow_texture;
	// BW1W120 00faa7d4 BW1M119 012d3388 (LHCombined Release)
	static SimpleHumanShadow* g_current_shadow;

	// BW1W120 00880870 BW1M119 010adca0 (LHCombined Release)
	static void InitSimpleShadow();
	// BW1W120 inlined BW1M119 010adbb0 (LHCombined Release)
	static inline LH3DMaterial* GetHandleShadowMaterial();
};

#endif /* BW1_DECOMP_LH3D_SHADOW_INCLUDED_H */
