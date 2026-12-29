#include "LH3DLandscape.h"

#include <string.h>  /* For memset */
#include <windows.h> /* For min, max */

#include <Lionhead/LHLib/ver5.0/LHScreen.h> /* For LHScreen */
#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHTimer.h>  /* For LHTimer */

#include "FootPrintBase.h"     /* For FootPrintBase */
#include "LH3DIsland.h"        /* For LH3DIsland, LandBlock, LowResTexture */
#include "LH3DJustFootPrint.h" /* For LH3DJustFootPrint */
#include "LH3DMapCoords.h"     /* For MAP_COORDS_METRES_PER_CELL */
#include "LH3DMath.h"          /* For FloatToInt */
#include "LH3DMem.h"           /* For LH3DMem */
#include "LH3DMesh.h"          /* For LH3DMesh */
#include "LH3DMeshFootprint.h" /* For LH3DMeshFootprintData */
#include "LH3DObject.h"        /* For LH3DObject */
#include "LH3DP3.h"            /* For LH3DP3 */
#include "LH3DTShadow.h"       /* For LH3D_T_SHADOW_SIZE */
#include "LH3DTech.h"          /* For LH3DTech */
#include "LH3DTexture.h"       /* For GLock, LH3DTexture */
#include "LH3DVRAMTex.h"       /* For LH3DVRAMTex */
#include "LH3DVertex.h"        /* For Vertex3D */
#include "SnowCover.h"         /* For SnowCover */
#include "SoftTri.h"           /* For SoftTri */
#include "TShadowInfo.h"       /* For TShadowInfo */

#define LH3D_LANDSCAPE_LOW_RES_CELL_TEXELS 8
#define LH3D_LANDSCAPE_LOW_RES_STEP        2
#define LH3D_LANDSCAPE_BLEND_SCALE         0x100

#define LH3D_LANDSCAPE_BLOCK_HALF_SIZE (LAND_MESH_LOD_0_CELLS * MAP_COORDS_METRES_PER_CELL / 2)

// BW1W120 009a3c0c BW1M119 null
static const float LH3D_LANDSCAPE_BUMP_SCALE = (255 - LH3D_LANDSCAPE_BUMP_MIN) / 255.0f;

#define DRAW_TRIANGLE_SIZE         256
#define DRAW_TRIANGLE_LOW_RES_SIZE 128

struct DrawTriangle
{
	struct ScanLine
	{
		bool32_t Used;
		long     Min;
		long     Max;
		float    MinU;
		float    MaxU;
		float    MinV;
		float    MaxV;
	};

	// BW1W120 00fa51f8 BW1M119 01203388 (LHCombined Release)
	static ScanLine g_list_scan_line[DRAW_TRIANGLE_SIZE];
	// BW1W120 00fa76c4 BW1M119 01203384 (LHCombined Release)
	static uint16_t* g_buffer;
	// BW1W120 00c3980c BW1M119 011cf54c (LHCombined Release)
	static int g_pitch;
	// BW1W120 00c39810 BW1M119 011cf554 (LHCombined Release)
	static int g_opac;

	// BW1W120 008728a0 BW1M119 01050770 (LHCombined Release)
	static void Draw();
	// BW1W120 00872ab0 BW1M119 01050470 (LHCombined Release)
	static void DrawAlpha();
	// BW1W120 00872d30 BW1M119 010503a0 (LHCombined Release)
	static void __fastcall AddPoint(long y, long x, float u, float v);
	// BW1W120 00872dc0 BW1M119 01050100 (LHCombined Release)
	static void __fastcall AddEdge(Vertex3D* a, Vertex3D* b);
};

// BW1W120 008711b0 BW1M119 010539d0 (LHCombined Release)
void __fastcall FuncDrawSubPixelNULL(uint16_t* dest, unsigned long pitch, unsigned long x, unsigned long z) {}

// BW1W120 00c397f4 BW1M119 011cf538 (LHCombined Release)
void(__fastcall* FuncDrawSubPixel)(uint16_t* dest, unsigned long pitch, unsigned long x,
                                   unsigned long z) = FuncDrawSubPixelNULL;
// BW1W120 00c397f8 BW1M119 011cf53c (LHCombined Release)
static uint8_t g_small_germe_3x3[3][3] = {{12, 17, 12}, {17, 25, 17}, {12, 17, 12}};
// BW1W120 00c39804 BW1M119 011cf548 (LHCombined Release)
static int g_fp_opacity = 0xff;
// BW1W120 00c39808 BW1M119 null
static int g_cadre_max_slope = 10;
int        DrawTriangle::g_pitch = DRAW_TRIANGLE_SIZE;
int        DrawTriangle::g_opac = 0xff000;

// BW1W120 00fa76cc BW1M119 01204f88 (LHCombined Release)
static bool32_t g_scan_lines_cleared;
// BW1W120 00fa76c8 BW1M119 01203380 (LHCombined Release)
FootPrintBase* g_current_footprint;
uint16_t*      DrawTriangle::g_buffer;
// BW1W120 00fa76c0 BW1M119 01204fc4 (LHCombined Release)
uint8_t* shadow_buffer;

LH3DLandscape::UpdateListElement* LH3DLandscape::g_updatelist;
unsigned long                     LH3DLandscape::g_filed_index;
unsigned long                     LH3DLandscape::g_town_index;
unsigned long                     LH3DLandscape::g_enum_l0;
unsigned long                     LH3DLandscape::g_enum_c0;
LH3DObject*                       LH3DLandscape::g_object_enum;
LH3DObject*(__cdecl* LH3DLandscape::g_get_next_func)();
void(__fastcall* LH3DLandscape::g_init_func)(unsigned long l0, unsigned long c0);
LH3DLandscape::Country*  LH3DLandscape::g_current_country;
uint8_t*                 LH3DLandscape::g_bump;
uint8_t*                 LH3DLandscape::g_noise_bitmap;
bool32_t                 LH3DLandscape::g_open;
unsigned long            LH3DLandscape::Material::g_offset_texture;
unsigned long            LH3DLandscape::Material::g_offset_noise;
LH3DLandscape::Country*  LH3DLandscape::g_list_country[LH3D_LANDSCAPE_MAX_COUNTRIES];
LH3DLandscape::Material* LH3DLandscape::g_list_material[LH3D_LANDSCAPE_MAX_MATERIALS];
unsigned long            LH3DLandscape::g_list_terrain_type[LH3D_LANDSCAPE_MAX_MATERIALS];
#ifdef VERSION_BW1W100
unsigned long LH3DLandscape::g_coeff[LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_CELL_TEXELS][4];
#endif
uint16_t LH3DLandscape::g_patch_3[LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_CELL_TEXELS];
uint16_t LH3DLandscape::g_patch_2[LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_CELL_TEXELS];
uint16_t LH3DLandscape::g_patch_1[LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_CELL_TEXELS];
// BW1W120 00fa6e00 BW1M119 01204f94 (LHCombined Release)
LHMatrix g_mat;
// BW1W120 00fa6dfc BW1M119 01204f90 (LHCombined Release)
float TransX0;
// BW1W120 00fa6df8 BW1M119 01204f8c (LHCombined Release)
float                  TransZ0;
DrawTriangle::ScanLine DrawTriangle::g_list_scan_line[DRAW_TRIANGLE_SIZE];

void LH3DLandscape::Create()
{
	memset(g_list_country, 0, sizeof(g_list_country));
	memset(g_list_material, 0, sizeof(g_list_material));
	if (!LH3DIsland::g_b_use_always_low_texture)
	{
		g_noise_bitmap = (uint8_t*)LH3DMem::Alloc(LH3D_LANDSCAPE_BITMAP_SIZE);
		g_bump = (uint8_t*)LH3DMem::Alloc(LH3D_LANDSCAPE_BITMAP_SIZE);
	}
	g_current_country = NULL;
	g_updatelist = NULL;
}

void LH3DLandscape::Release()
{
	if (g_noise_bitmap != NULL)
	{
		LH3DMem::Free(g_noise_bitmap);
		g_noise_bitmap = NULL;
	}
	if (g_bump != NULL)
	{
		LH3DMem::Free(g_bump);
		g_bump = NULL;
	}
	UpdateListElement* element = g_updatelist;
	while (element != NULL)
	{
		UpdateListElement* next = element->Next;
		delete element;
		element = next;
	}
	g_updatelist = NULL;
	int i;
	for (i = 0; i < LH3D_LANDSCAPE_MAX_MATERIALS; i++)
	{
		if (g_list_material[i] != NULL)
		{
			LH3DMem::Free(g_list_material[i]);
			g_list_material[i] = NULL;
		}
	}
	for (i = 0; i < LH3D_LANDSCAPE_MAX_COUNTRIES; i++)
	{
		if (g_list_country[i] != NULL)
		{
			LH3DMem::Free(g_list_country[i]);
		}
		g_list_country[i] = NULL;
	}
}

void __fastcall LH3DLandscape::SetBump(void* data)
{
	if (!LH3DIsland::g_b_use_always_low_texture)
	{
		uint8_t* bitmap = (uint8_t*)data;
		int      i;
		for (i = 0; i < LH3D_LANDSCAPE_TEXTURE_SIZE; i++)
		{
			uint8_t*      row = &bitmap[i * LH3D_LANDSCAPE_TEXTURE_SIZE];
			unsigned long average = (uint8_t)((row[0] + row[LH3D_LANDSCAPE_TEXTURE_SIZE - 1]) / 2);
			row[LH3D_LANDSCAPE_TEXTURE_SIZE - 1] = average;
			row[0] = average;
		}
		for (i = 0; i < LH3D_LANDSCAPE_TEXTURE_SIZE; i++)
		{
			uint8_t*      last = &bitmap[LH3D_LANDSCAPE_BITMAP_SIZE - LH3D_LANDSCAPE_TEXTURE_SIZE + i];
			unsigned long average = (uint8_t)((bitmap[i] + *last) / 2);
			*last = average;
			bitmap[i] = average;
		}
		unsigned long highest = 0;
		unsigned long lowest = 255;
		for (i = 0; i < LH3D_LANDSCAPE_BITMAP_SIZE; i++)
		{
			unsigned long value = bitmap[i];
			highest = max(value, highest);
			lowest = min(value, lowest);
		}
		for (i = 0; i < LH3D_LANDSCAPE_BITMAP_SIZE; i++)
		{
			g_bump[i] = (uint8_t)(bitmap[i] * LH3D_LANDSCAPE_BUMP_SCALE + LH3D_LANDSCAPE_BUMP_MIN);
		}
		if (LH3DTexture::g_b_use_low_res)
		{
			for (i = 0; i < LH3D_LANDSCAPE_TEXTURE_SIZE; i++)
			{
#ifdef VERSION_BW1WCI
				int row = i * LH3D_LANDSCAPE_TEXTURE_SIZE;
				g_bump[row + LH3D_LANDSCAPE_LOW_RES_EDGE] = g_bump[row];
				g_bump[i + LH3D_LANDSCAPE_LOW_RES_EDGE * LH3D_LANDSCAPE_TEXTURE_SIZE] = g_bump[i];
#else
				int edge = i * LH3D_LANDSCAPE_TEXTURE_SIZE + LH3D_LANDSCAPE_LOW_RES_EDGE;
				g_bump[edge] = g_bump[edge - LH3D_LANDSCAPE_LOW_RES_EDGE];
				g_bump[edge + LH3D_LANDSCAPE_LOW_RES_EDGE * LH3D_LANDSCAPE_TEXTURE_SIZE] = g_bump[i];
#endif
			}
		}
	}
}

void LH3DLandscape::Open()
{
	if (g_open)
	{
		Report3D("## LH3DLandscape Open: Already Open.\n");
		return;
	}
	g_open = true;
	BuildCoeff();
	Material::Open();
	g_current_country = NULL;
	g_init_func = InitEnum;
	g_get_next_func = GetNextEnum;
}

void LH3DLandscape::Close()
{
	if (!g_open)
	{
		Report3D("## LH3DLandscape Close: Already Close.\n");
		return;
	}
	g_open = false;
	Material::Close();
}

void __fastcall LH3DLandscape::InitEnum(unsigned long l0, unsigned long c0)
{
	g_enum_l0 = l0;
	g_enum_c0 = c0;
	g_object_enum = LH3DObject::g_first;
	while (g_object_enum != NULL)
	{
		g_object_enum->SetEnumFlag(false);
		g_object_enum = g_object_enum->next;
	}
	g_object_enum = LH3DObject::g_first;
}

LH3DObject* LH3DLandscape::GetNextEnum()
{
	while (g_object_enum != NULL)
	{
		float x = (float)(g_enum_l0 * 16 + 8) * MAP_COORDS_METRES_PER_CELL;
		float z = (float)(g_enum_c0 * 16 + 8) * MAP_COORDS_METRES_PER_CELL;
		if (fabs(x - g_object_enum->matrix.GetPos().x) <= 100.0 && fabs(z - g_object_enum->matrix.GetPos().z) <= 100.0)
		{
			LH3DObject* object = g_object_enum;
			g_object_enum = g_object_enum->next;
			return object;
		}
		g_object_enum = g_object_enum->next;
	}
	return g_object_enum;
}

void LH3DLandscape::BuildCoeff()
{
	for (int i = 0; i < LH3D_LANDSCAPE_CELL_TEXELS; i++)
	{
		for (int j = 0; j < LH3D_LANDSCAPE_CELL_TEXELS; j++)
		{
			LHPoint point(i, j, 0.0f);
			LHPoint offset;
			offset.Set(0.0f, 0.0f, 0.0f);
			offset -= point;
			float d0 = offset.GetNorme();
			offset.Set(0.0f, LH3D_LANDSCAPE_CELL_TEXELS, 0.0f);
			offset -= point;
			float d1 = offset.GetNorme();
			offset.Set(LH3D_LANDSCAPE_CELL_TEXELS, LH3D_LANDSCAPE_CELL_TEXELS, 0.0f);
			offset -= point;
			float d2 = offset.GetNorme();
			offset.Set(LH3D_LANDSCAPE_CELL_TEXELS, 0.0f, 0.0f);
			offset -= point;
			float d3 = offset.GetNorme();
			if (d0 > LH3D_LANDSCAPE_BLEND_RADIUS)
				d0 = 0.0f;
			else
				d0 = LH3D_LANDSCAPE_BLEND_RADIUS - d0;
			if (d1 > LH3D_LANDSCAPE_BLEND_RADIUS)
				d1 = 0.0f;
			else
				d1 = LH3D_LANDSCAPE_BLEND_RADIUS - d1;
			if (d2 > LH3D_LANDSCAPE_BLEND_RADIUS)
				d2 = 0.0f;
			else
				d2 = LH3D_LANDSCAPE_BLEND_RADIUS - d2;
			if (d3 > LH3D_LANDSCAPE_BLEND_RADIUS)
				d3 = 0.0f;
			else
				d3 = LH3D_LANDSCAPE_BLEND_RADIUS - d3;
			float scale = LH3D_LANDSCAPE_COEFF_TOTAL / (d3 + d2 + d1 + d0);
			float c0 = (unsigned long)(scale * d0);
			float c1 = (unsigned long)(scale * d1);
			float c2 = (unsigned long)(scale * d2);
			float c3 = (unsigned long)(scale * d3);
			while (c3 + c2 + c1 + c0 < LH3D_LANDSCAPE_COEFF_TOTAL)
			{
				if (c0 > c1)
				{
					if (c0 > c2)
					{
						if (c0 > c3)
							c0 += 1.0f;
						else
							c3 += 1.0f;
					}
					else
					{
						if (c2 > c3)
							c2 += 1.0f;
						else
							c3 += 1.0f;
					}
				}
				else
				{
					if (c1 > c2)
					{
						if (c1 > c3)
							c1 += 1.0f;
						else
							c3 += 1.0f;
					}
					else
					{
						if (c2 > c3)
							c2 += 1.0f;
						else
							c3 += 1.0f;
					}
				}
			}
			g_coeff[i * LH3D_LANDSCAPE_CELL_TEXELS + j][0] = (unsigned long)c0;
			g_coeff[i * LH3D_LANDSCAPE_CELL_TEXELS + j][1] = (unsigned long)c1;
			g_coeff[i * LH3D_LANDSCAPE_CELL_TEXELS + j][2] = (unsigned long)c2;
			g_coeff[i * LH3D_LANDSCAPE_CELL_TEXELS + j][3] = (unsigned long)c3;
		}
	}
}

void __fastcall LH3DLandscape::BlendCountry(uint16_t* dest, unsigned long dest_pitch, uint16_t* src1,
                                            unsigned long src1_pitch, uint16_t* src2, unsigned long src2_pitch,
                                            uint16_t* src3, unsigned long src3_pitch)
{
#ifndef VERSION_BW1W100
	if (LH3DTech::g_b_P3)
	{
		LH3DP3::BlendCountryWrapper(dest, dest_pitch, src1, src1_pitch, src2, src2_pitch, src3, src3_pitch);
		return;
	}
#endif
	for (int j = 0; j < LH3D_LANDSCAPE_CELL_TEXELS; j++)
	{
		for (unsigned long i = 0; i < LH3D_LANDSCAPE_CELL_TEXELS; i++)
		{
			unsigned long  p0 = dest[j * dest_pitch + i];
			unsigned long  p1 = src1[j * src1_pitch + i];
			unsigned long  p2 = src2[j * src2_pitch + i];
			unsigned long  p3 = src3[j * src3_pitch + i];
			unsigned long* coeff = g_coeff[j * LH3D_LANDSCAPE_CELL_TEXELS + i];
			unsigned long  alpha = ((coeff[0] * (p0 & 0xf000) + coeff[1] * (p1 & 0xf000) + coeff[2] * (p2 & 0xf000) +
			                         coeff[3] * (p3 & 0xf000)) /
			                        LH3D_LANDSCAPE_COEFF_MAX) &
			                       0xf000;
			unsigned long  red = ((coeff[0] * (p0 & 0x0f00) + coeff[1] * (p1 & 0x0f00) + coeff[2] * (p2 & 0x0f00) +
			                       coeff[3] * (p3 & 0x0f00)) /
			                      LH3D_LANDSCAPE_COEFF_MAX) &
			                     0x0f00;
			unsigned long  green = ((coeff[0] * (p0 & 0x00f0) + coeff[1] * (p1 & 0x00f0) + coeff[2] * (p2 & 0x00f0) +
			                         coeff[3] * (p3 & 0x00f0)) /
			                        LH3D_LANDSCAPE_COEFF_MAX) &
			                       0x00f0;
			unsigned long  blue = ((coeff[0] * (p0 & 0x000f) + coeff[1] * (p1 & 0x000f) + coeff[2] * (p2 & 0x000f) +
			                        coeff[3] * (p3 & 0x000f)) /
			                       LH3D_LANDSCAPE_COEFF_MAX) &
			                      0x000f;
			dest[j * dest_pitch + i] = alpha | red | green | blue;
		}
	}
}

bool32_t __fastcall LH3DLandscape::ProcessTextureCadre(uint16_t* dest, unsigned long pitch, void* data)
{
	LH3DIsland::g_current_block = LH3DIsland::g_ptr_blocks[(int)data];
	LandBlock* block = LH3DIsland::g_current_block;
	int        size = LH3DTexture::g_b_use_low_res ? LH3D_LANDSCAPE_CELL_TEXELS / 2 : LH3D_LANDSCAPE_CELL_TEXELS;
	for (int row = 0; row < LAND_MESH_LOD_0_CELLS; row++)
	{
		for (int column = 0; column < LAND_MESH_LOD_0_CELLS; column++)
		{
			LandCell* cell = &block->Cells[row][column];
			uint16_t  color;
			if (cell->IsWater())
			{
				color = LH3D_LANDSCAPE_CADRE_WATER;
			}
			else
			{
				color = cell->IsCoastal() ? LH3D_LANDSCAPE_CADRE_COAST : LH3D_LANDSCAPE_CADRE_LAND;
			}
			int highest = max(cell[0].altitude, cell[1].altitude);
			highest = max(highest, cell[LAND_BLOCK_SIDE_POINTS].altitude);
			highest = max(highest, cell[LAND_BLOCK_SIDE_POINTS + 1].altitude);
			int lowest = min(cell[0].altitude, cell[1].altitude);
			lowest = min(lowest, cell[LAND_BLOCK_SIDE_POINTS].altitude);
			lowest = min(lowest, cell[LAND_BLOCK_SIDE_POINTS + 1].altitude);
			if (highest - lowest > g_cadre_max_slope)
			{
				color = LH3D_LANDSCAPE_CADRE_STEEP;
			}
#ifdef VERSION_BW1WCI
			bool     canBuild = !(cell->Flags & LH3D_LANDSCAPE_CELL_NO_BUILD);
			uint16_t evenRowColor = color;
			if (!canBuild)
			{
				evenRowColor = LH3D_LANDSCAPE_CADRE_NO_BUILD;
			}
#endif
			for (int y = 0; y < size; y++)
			{
				for (int x = 0; x < size; x++)
				{
#ifdef VERSION_BW1WCI
					if (y & 1)
					{
						dest[(row * size + y) * pitch + column * size + x] = color;
					}
					else
					{
						dest[(row * size + y) * pitch + column * size + x] = evenRowColor;
					}
#else
					dest[(row * size + y) * pitch + column * size + x] = color;
#endif
				}
			}
		}
	}
	unsigned long i;
	for (i = 0; i < pitch; i++)
	{
		dest[i] = LH3D_LANDSCAPE_CADRE_LINE;
		dest[i * pitch] = LH3D_LANDSCAPE_CADRE_LINE;
		dest[i * pitch + pitch - 1] = LH3D_LANDSCAPE_CADRE_LINE;
	}
	for (i = 0; i < pitch; i++)
	{
		for (unsigned long j = size; j < pitch; j += size)
		{
			dest[j * pitch + i] = LH3D_LANDSCAPE_CADRE_LINE;
			dest[i * pitch + j] = LH3D_LANDSCAPE_CADRE_LINE;
		}
	}
	if (!LH3DTexture::g_b_use_low_res)
	{
		FuncDrawSubPixel(dest, pitch, LH3DIsland::g_current_block->GridX, LH3DIsland::g_current_block->GridZ);
	}
	LowResTexture::UpdateSmallTexture(LH3DIsland::g_current_block, dest, pitch);
	return true;
}

LH3DLandscape::UpdateListElement::~UpdateListElement()
{
	if (Surface != NULL)
	{
		Surface->Release();
	}
	Surface = NULL;
	Next = NULL;
}

uint16_t* LH3DLandscape::UpdateListElement::GetBuffer()
{
	if (Surface == NULL)
	{
		return NULL;
	}
	DDSURFACEDESC2 desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	GLock(Surface, NULL, &desc, LH3D_LANDSCAPE_LOCK_FLAGS, NULL);
	Pitch = desc.lPitch / 2;
	return (uint16_t*)desc.lpSurface;
}

void LH3DLandscape::UpdateListElement::ReleaseBuffer()
{
	if (Surface != NULL)
	{
		Surface->Unlock(NULL);
	}
}

void LH3DLandscape::UpdateListElement::SendTo3DCard()
{
	LH3DTexture* texture = LH3DIsland::g_ptr_blocks[BlockIndex]->Texture;
	if (texture->VRAMTex == NULL)
	{
		texture->VRAMTex = LH3DVRAMTex::AssignTexture(texture, 0);
#ifdef VERSION_BW1WCI
		texture->LastUsedTime =
			(unsigned long)((float)(GetTickCount() - LH3DTech::g_timer.TickCount) * LH3DTech::g_timer.SpeedUpFactor +
		                    (float)(uint32_t)LH3DTech::g_timer.ElapsedTime) +
			LH3D_LANDSCAPE_TEXTURE_ACTIVE_DELAY;
#endif
	}
	if (texture->VRAMTex != NULL)
	{
		texture->VRAMTex->LoadInVRAM(Surface);
		LH3DIsland::g_current_block->UseLowResTexture = false;
	}
	else
	{
		LH3DIsland::g_current_block->UseLowResTexture = false;
	}
}

void LH3DLandscape::UpdateListElement::Update()
{
	uint16_t* buffer = GetBuffer();
	if (buffer != NULL)
	{
		LH3DIsland::g_current_block = LH3DIsland::g_ptr_blocks[BlockIndex];
		if (Line < LH3D_LANDSCAPE_CELL_TEXELS)
		{
#ifndef VERSION_BW1W100
			if (IsP4Improvement())
			{
				for (int i = 0; i < LH3D_LANDSCAPE_CELL_TEXELS; i++)
				{
					ProcessTextureLine(Line, buffer, Pitch, (void*)BlockIndex);
					Line++;
				}
			}
			else
#endif
			{
				ProcessTextureLine(Line, buffer, Pitch, (void*)BlockIndex);
			}
		}
		if (Line == LH3D_LANDSCAPE_CELL_TEXELS)
		{
			LandBlock* block = LH3DIsland::g_current_block;
			DrawShadowOnTexture(buffer, Pitch, block->GridX, block->GridZ);
			LowResTexture::UpdateSmallTexture(LH3DIsland::g_current_block, buffer, Pitch);
		}
		ReleaseBuffer();
		Line++;
	}
}

void LH3DLandscape::TextureUpdateThread()
{
	int                count = LH3D_LANDSCAPE_UPDATES_PER_FRAME;
	LHPoint            camera = LH3DTech::g_camera.pos;
	UpdateListElement* element;
	for (element = g_updatelist; element != NULL; element = element->Next)
	{
		LHPoint position = element->Position;
		LHPoint offset = position - camera;
		element->Distance = offset.GetNorme();
	}
	bool32_t swapped;
	do
	{
		swapped = false;
		UpdateListElement* previous = NULL;
		for (element = g_updatelist; element != NULL; element = element->Next)
		{
			UpdateListElement* next = element->Next;
			if (next == NULL)
			{
				break;
			}
			if (element->Distance > next->Distance)
			{
				if (previous != NULL)
				{
					previous->Next = next;
				}
				else
				{
					g_updatelist = next;
				}
				UpdateListElement* after = element->Next->Next;
				element->Next->Next = element;
				element->Next = after;
				swapped = true;
			}
			previous = element;
		}
	} while (swapped);
	if (g_updatelist != NULL)
	{
		g_updatelist->Update();
	}
	UpdateListElement* previous = NULL;
	for (element = g_updatelist; element != NULL && count-- != 0;)
	{
		UpdateListElement* next = element->Next;
		element->Update();
		if (element->Line > LH3D_LANDSCAPE_CELL_TEXELS)
		{
			element->SendTo3DCard();
			if (previous == NULL)
			{
				g_updatelist = element->Next;
			}
			else
			{
				previous->Next = element->Next;
			}
			delete element;
			break;
		}
		previous = element;
		element = next;
	}
}

bool32_t __fastcall LH3DLandscape::ProcessTextureInBackground(uint16_t* dest, unsigned long pitch, void* data)
{
	int                index = (int)data;
	UpdateListElement* element = g_updatelist;
	while (element != NULL)
	{
		if (element->BlockIndex == index)
		{
			element->Line = 0;
			break;
		}
		element = element->Next;
	}
	if (element == NULL)
	{
		element = new UpdateListElement;
		element->Next = g_updatelist;
		element->BlockIndex = index;
		element->Line = 0;
		LandBlock* block = LH3DIsland::g_ptr_blocks[index];
		element->Position =
			LHPoint(block->X + LH3D_LANDSCAPE_BLOCK_HALF_SIZE, 0.0f, block->Z + LH3D_LANDSCAPE_BLOCK_HALF_SIZE);
		DDSURFACEDESC2 desc;
		memset(&desc, 0, sizeof(desc));
		desc.dwSize = sizeof(desc);
		desc.dwFlags |= LH3D_LANDSCAPE_SURFACE_FLAGS;
		if (LH3DTexture::g_b_use_low_res)
		{
			desc.dwHeight = desc.dwWidth = LH3D_LANDSCAPE_TEXTURE_SIZE / 2;
		}
		else
		{
			desc.dwHeight = desc.dwWidth = LH3D_LANDSCAPE_TEXTURE_SIZE;
		}
		desc.dwMipMapCount = 1;
		desc.ddsCaps.dwCaps = LH3D_LANDSCAPE_SURFACE_CAPS;
		desc.ddpfPixelFormat = LH3DVRAMTex::g_pixel_format[0].Format;
		LHSys.screen.PDirectDraw->CreateSurface(&desc, &element->Surface, NULL);
		g_updatelist = element;
	}
	LandBlock* block = LH3DIsland::g_ptr_blocks[index];
	if (block->Texture->VRAMTex == NULL)
	{
		block->UseLowResTexture = true;
	}
	return false;
}

#define LH3D_LANDSCAPE_BLOCK_SIZE (LAND_MESH_LOD_0_CELLS * MAP_COORDS_METRES_PER_CELL)

#define LH3D_LANDSCAPE_SHADOW_SIZE_LOW_RES 128
#define LH3D_LANDSCAPE_SHADOW_ALPHA_MAX    255

static void DrawFootPrint(FootPrintBase* footprint, uint16_t* dest, unsigned long grid_x, unsigned long grid_z,
                          bool32_t use_alpha);

// BW1W120 inlined BW1M119 inlined
inline void SetBounds(BBox2D& box, float min_x, float min_z, float max_x, float max_z)
{
	box.MinX = min_x;
	box.MinZ = min_z;
	box.MaxX = max_x;
	box.MaxZ = max_z;
}

void __fastcall LH3DLandscape::DrawShadowOnTexture(uint16_t* dest, unsigned long pitch, unsigned long grid_x,
                                                   unsigned long grid_z)
{
	int size = LH3DTexture::g_b_use_low_res ? LH3D_LANDSCAPE_SHADOW_SIZE_LOW_RES : LH3D_LANDSCAPE_TEXTURE_SIZE;
	if (shadow_buffer == NULL)
	{
		shadow_buffer = (uint8_t*)LH3DMem::Alloc((size + 1) * (size + 1));
	}
	TShadowInfo shadow;
	SoftTri::CLIPX = size * 4;
	SoftTri::CLIPY = size * 2;
	shadow.Light.Set(DEFAULT_SUN);
	shadow.MinX = grid_x * LH3D_LANDSCAPE_BLOCK_SIZE;
	shadow.MinZ = grid_z * LH3D_LANDSCAPE_BLOCK_SIZE;
	shadow.Direction.SetNull();
	shadow.MinDepth = LH3D_SHADOW_FAR;
	shadow.Color = 0;
	LHMatrix* savedMatrix = LH3DTech::g_current_matrix;
	shadow.MaxX = shadow.MinX + LH3D_LANDSCAPE_BLOCK_SIZE;
	shadow.MaxZ = shadow.MinZ + LH3D_LANDSCAPE_BLOCK_SIZE;
	bool32_t drawn = false;
	bool32_t cleared = false;
	g_init_func(grid_x, grid_z);
	LH3DObject* object = g_get_next_func();
	LH3DMesh::g_current_lod = 1;
	for (; object != NULL; object = g_get_next_func())
	{
		if ((object->IsShadowOnTexture() || object->IsFootPrintOnTexture()) && !object->GetEnumFlag())
		{
			object->SetEnumFlag(true);
			if (object->IsShadowOnTexture())
			{
				if (!cleared)
				{
					memset(shadow_buffer, 0, size * size);
					cleared = true;
				}
				if (object->IsShadowOnTextureChroma())
				{
					object->DrawTextureShadow(grid_x, grid_z);
				}
				else
				{
					LH3DObject::g_current_object_in_draw = object;
					LH3DTech::g_current_matrix = &object->matrix;
					shadow.GroundHeight = object->matrix.GetPos().y;
					object->GetMesh()->CalculateShadowOntoTexture(shadow_buffer, size, &shadow);
				}
				drawn = true;
			}
			if (object->GetMesh()->IsContainsLandscapeFeature())
			{
				LH3DMeshFootprintData* data = (LH3DMeshFootprintData*)object->GetMesh()->GetFootprintData();
				if (data != NULL && data->Count != 0)
				{
					g_mat = object->matrix;
					DrawFootPrint((FootPrintBase*)data->First, dest, grid_x, grid_z, 0);
				}
			}
		}
	}
	BBox2D block;
	SetBounds(block, LH3DIsland::g_current_block->X, LH3DIsland::g_current_block->Z,
	          LH3DIsland::g_current_block->X + LH3D_LANDSCAPE_BLOCK_SIZE,
	          LH3DIsland::g_current_block->Z + LH3D_LANDSCAPE_BLOCK_SIZE);
	for (LH3DJustFootPrint* footprint = LH3DJustFootPrint::g_first; footprint != NULL; footprint = footprint->Next)
	{
		if (block.MinX <= footprint->Max.x && block.MaxX >= footprint->Min.x && block.MinZ <= footprint->Max.y &&
		    block.MaxZ >= footprint->Min.y)
		{
			if (footprint->Mesh->IsContainsLandscapeFeature())
			{
				LH3DMeshFootprintData* data = (LH3DMeshFootprintData*)footprint->Mesh->GetFootprintData();
				if (data != NULL && data->Count != 0)
				{
					g_mat = footprint->Matrix;
					g_fp_opacity = footprint->Opacity;
					DrawFootPrint((FootPrintBase*)data->First, dest, grid_x, grid_z, footprint->UseAlpha);
				}
			}
		}
	}
	LH3DTech::g_current_matrix = savedMatrix;
	if (SnowCover::g_snowcover != NULL)
	{
		SnowCover::g_snowcover->DrawSnowLoc(grid_z, grid_x, dest, size);
	}
	uint16_t* texel = dest;
	if (drawn)
	{
		uint8_t* darkness = shadow_buffer;
		for (int i = size * size; i > 0; i--)
		{
			if (*darkness != 0)
			{
				int factor = LH3D_LANDSCAPE_SHADOW_ALPHA_MAX - (SoftTri::bit2char[*darkness] >> 1);
				*texel = ((((*texel & 0x0f00) * factor) >> 8) & 0x0f00) |
				         ((((*texel & 0x00f0) * factor) >> 8) & 0x00f0) |
				         ((((*texel & 0x000f) * factor) >> 8) & 0x000f) | (*texel & 0xf000);
			}
			darkness++;
			texel++;
		}
	}
}

inline uint8_t LH3DLandscape::Material::GetNoise(uint8_t* bitmap)
{
	return bitmap[g_offset_noise];
}

void LH3DLandscape::Material::Open()
{
	g_offset_noise = 0;
	g_offset_texture = 0;
}

void LH3DLandscape::Material::Close() {}

void __fastcall LH3DLandscape::SetCountries(void* data)
{
	unsigned long count = *(unsigned long*)data;
	Country*      source = (Country*)((unsigned long*)data + 2);
	for (uint16_t i = 0; i < count; i++)
	{
		g_list_country[i] = (Country*)LH3DMem::AllocClear(sizeof(Country));
		memcpy(g_list_country[i], source++, sizeof(Country));
	}
	LH3DIsland::g_max_index_country = count - 1;
}

void __fastcall LH3DLandscape::SetNoiseMaps(void* data)
{
	memcpy(g_noise_bitmap, data, LH3D_LANDSCAPE_BITMAP_SIZE);
	int i;
	for (i = 0; i < LH3D_LANDSCAPE_BITMAP_SIZE; i++)
	{
		g_noise_bitmap[i] = g_noise_bitmap[i] / 5;
	}
	if (LH3DTexture::g_b_use_low_res)
	{
		for (i = 0; i < LH3D_LANDSCAPE_TEXTURE_SIZE; i++)
		{
#ifdef VERSION_BW1WCI
			int row = i * LH3D_LANDSCAPE_TEXTURE_SIZE;
			g_noise_bitmap[row + LH3D_LANDSCAPE_LOW_RES_EDGE] = g_noise_bitmap[row];
			g_noise_bitmap[i + LH3D_LANDSCAPE_LOW_RES_EDGE * LH3D_LANDSCAPE_TEXTURE_SIZE] = g_noise_bitmap[i];
#else
			int edge = i * LH3D_LANDSCAPE_TEXTURE_SIZE + LH3D_LANDSCAPE_LOW_RES_EDGE;
			g_noise_bitmap[edge] = g_noise_bitmap[edge - LH3D_LANDSCAPE_LOW_RES_EDGE];
			g_noise_bitmap[edge + LH3D_LANDSCAPE_LOW_RES_EDGE * LH3D_LANDSCAPE_TEXTURE_SIZE] = g_noise_bitmap[i];
#endif
		}
	}
}

// BW1W120 00872720 BW1M119 01050cb0 (LHCombined Release)
unsigned long MERGE_555(unsigned long a, unsigned long b)
{
	return (((a & 0x7c00) + (b & 0x7c00)) & (0x7c00 << 1) | ((a & 0x03e0) + (b & 0x03e0)) & (0x03e0 << 1) |
	        ((a & 0x001f) + (b & 0x001f)) & (0x001f << 1)) >>
	       1;
}

void __fastcall LH3DLandscape::SetMaterials(void* data)
{
	uint16_t count = *(uint16_t*)data;
	uint8_t* source = (uint8_t*)data + sizeof(uint16_t);
	int      x;
	for (unsigned long i = 0; i < count; i++)
	{
		g_list_material[i] = (Material*)LH3DMem::AllocClear(sizeof(Material));
		memcpy(g_list_material[i], source, sizeof(Material));
		uint16_t* texture = g_list_material[i]->Texture;
		uint16_t* top = texture;
		uint16_t* row = texture;
		for (x = 0; x < LH3D_LANDSCAPE_TEXTURE_SIZE; x++)
		{
			unsigned long texel1 = *top;
			unsigned long texel2 = top[LH3D_LANDSCAPE_BITMAP_SIZE - LH3D_LANDSCAPE_TEXTURE_SIZE];
			*top = top[LH3D_LANDSCAPE_BITMAP_SIZE - LH3D_LANDSCAPE_TEXTURE_SIZE] = MERGE_555(texel1, texel2);
			texel1 = *row;
			texel2 = row[LH3D_LANDSCAPE_TEXTURE_SIZE - 1];
			*row = row[LH3D_LANDSCAPE_TEXTURE_SIZE - 1] = MERGE_555(texel1, texel2);
			top++;
			row += LH3D_LANDSCAPE_TEXTURE_SIZE;
		}
		if (LH3DTexture::g_b_use_low_res)
		{
			for (x = 0; x < LH3D_LANDSCAPE_TEXTURE_SIZE; x++)
			{
				int edge = x * LH3D_LANDSCAPE_TEXTURE_SIZE + LH3D_LANDSCAPE_LOW_RES_EDGE;
				texture[x * LH3D_LANDSCAPE_TEXTURE_SIZE + 1] = texture[edge] = texture[x * LH3D_LANDSCAPE_TEXTURE_SIZE];
#ifdef VERSION_BW1WCI
				texture[x + LH3D_LANDSCAPE_TEXTURE_SIZE] =
					texture[x + LH3D_LANDSCAPE_LOW_RES_EDGE * LH3D_LANDSCAPE_TEXTURE_SIZE] = texture[x];
#else
				texture[x + LH3D_LANDSCAPE_TEXTURE_SIZE] =
					texture[edge + LH3D_LANDSCAPE_LOW_RES_EDGE * LH3D_LANDSCAPE_TEXTURE_SIZE] = texture[x];
#endif
			}
		}
		source += sizeof(Material);
	}
}

void DrawTriangle::Draw()
{
	for (int line = 0; line < g_pitch; line++)
	{
		ScanLine& scan = g_list_scan_line[line];
		if (scan.Used)
		{
			float length = scan.Max - scan.Min;
			float du;
			float dv;
			if (length == 0.0f)
			{
				du = dv = 0.0f;
			}
			else
			{
				float inverse = 1.0f / length;
				du = (scan.MaxU - scan.MinU) * inverse;
				dv = (scan.MaxV - scan.MinV) * inverse;
			}
			float     u = scan.MinU;
			float     v = scan.MinV;
			int       minX = scan.Min;
			uint16_t* dest = &g_buffer[line * g_pitch + minX];
			int       end = scan.Max;
			if (end > g_pitch - 1)
			{
				end = g_pitch - 1;
			}
			for (int x = minX; x <= end; x++, dest++)
			{
				if (x >= 0)
				{
					int texU = FloatToInt(u);
					int texV = FloatToInt(v);
					if (texU < 0)
					{
						texU = 0;
					}
					else if (texU >= g_current_footprint->Width)
					{
						texU = g_current_footprint->Width - 1;
					}
					if (texV < 0)
					{
						texV = 0;
					}
					else if (texV >= g_current_footprint->Height)
					{
						texV = g_current_footprint->Height - 1;
					}
					unsigned long pixel = *dest;
					unsigned long texel = g_current_footprint->Pixels[texV * g_current_footprint->Width + texU];
					unsigned long alpha = (texel >> 8) & 0xf0;
					unsigned long inverseAlpha = 0xff - alpha;
					*dest = (uint16_t)((((pixel & 0x0f00) * inverseAlpha + (texel & 0x0f00) * alpha) / 0xff & 0x0f00) |
					                   (((pixel & 0x00f0) * inverseAlpha + (texel & 0x00f0) * alpha) / 0xff & 0x00f0) |
					                   (((pixel & 0x000f) * inverseAlpha + (texel & 0x000f) * alpha) / 0xff & 0x000f) |
					                   (pixel & 0xf000));
				}
				u += du;
				v += dv;
			}
			scan.Used = false;
		}
	}
}

void DrawTriangle::DrawAlpha()
{
	for (int line = 0; line < g_pitch; line++)
	{
		ScanLine& scan = g_list_scan_line[line];
		if (scan.Used)
		{
			float length = scan.Max - scan.Min;
			float du;
			float dv;
			if (length == 0.0f)
			{
				du = dv = 0.0f;
			}
			else
			{
				float inverse = 1.0f / length;
				du = (scan.MaxU - scan.MinU) * inverse;
				dv = (scan.MaxV - scan.MinV) * inverse;
			}
			float     u = scan.MinU;
			float     v = scan.MinV;
			int       minX = scan.Min;
			uint16_t* dest = &g_buffer[line * g_pitch + minX];
			int       end = scan.Max;
			if (end > g_pitch - 1)
			{
				end = g_pitch - 1;
			}
			int x;
			if (g_opac == 0xf000)
			{
				for (x = minX; x <= end; x++, dest++)
				{
					if (x >= 0)
					{
						int texU = FloatToInt(u);
						int texV = FloatToInt(v);
						if (texU < 0)
						{
							texU = 0;
						}
						else if (texU >= g_current_footprint->Width)
						{
							texU = g_current_footprint->Width - 1;
						}
						if (texV < 0)
						{
							texV = 0;
						}
						else if (texV >= g_current_footprint->Height)
						{
							texV = g_current_footprint->Height - 1;
						}
						unsigned long pixel = *dest;
						unsigned long texel = g_current_footprint->Pixels[texV * g_current_footprint->Width + texU];
						*dest = (uint16_t)((pixel & ~0xf000) | min(pixel & 0xf000, texel & 0xf000));
					}
					u += du;
					v += dv;
				}
			}
			else
			{
				for (x = minX; x <= end; x++, dest++)
				{
					if (x >= 0)
					{
						int texU = FloatToInt(u);
						int texV = FloatToInt(v);
						if (texU < 0)
						{
							texU = 0;
						}
						else if (texU >= g_current_footprint->Width)
						{
							texU = g_current_footprint->Width - 1;
						}
						if (texV < 0)
						{
							texV = 0;
						}
						else if (texV >= g_current_footprint->Height)
						{
							texV = g_current_footprint->Height - 1;
						}
						unsigned long pixel = *dest;
						unsigned long texel = g_current_footprint->Pixels[texV * g_current_footprint->Width + texU];
						unsigned long alpha = (texel & 0xf000) + g_opac;
						alpha = min(0xf000, alpha);
						alpha = min(pixel & 0xf000, alpha);
						*dest = (uint16_t)((pixel & ~0xf000) | alpha);
					}
					u += du;
					v += dv;
				}
			}
			scan.Used = false;
		}
	}
}

void __fastcall DrawTriangle::AddPoint(long y, long x, float u, float v)
{
	if (y >= 0 && y <= g_pitch - 1)
	{
		ScanLine& scan = g_list_scan_line[y];
		if (scan.Used)
		{
			if (scan.Min > x)
			{
				scan.Min = x;
				scan.MinU = u;
				scan.MinV = v;
			}
			else if (scan.Max < x)
			{
				scan.Max = x;
				scan.MaxU = u;
				scan.MaxV = v;
			}
		}
		else
		{
			scan.Min = scan.Max = x;
			scan.MinU = scan.MaxU = u;
			scan.MinV = scan.MaxV = v;
			scan.Used = true;
		}
	}
}

void __fastcall DrawTriangle::AddEdge(Vertex3D* a, Vertex3D* b)
{
	if (a->x > b->x)
	{
		Vertex3D* swap = a;
		a = b;
		b = swap;
	}
	int   y0 = FloatToInt(a->x);
	int   x0 = FloatToInt(a->z);
	int   y1 = FloatToInt(b->x);
	int   x1 = FloatToInt(b->z);
	int   y = y0;
	int   x = x0;
	int   deltaY = y1 - y;
	int   deltaX = x1 - x;
	float u = a->uv.x;
	float v = a->uv.y;
	long  stepY;
	long  stepX;
	if (deltaY < 0)
	{
		stepY = -1;
		deltaY = -deltaY;
	}
	else
	{
		stepY = 1;
	}
	if (deltaX < 0)
	{
		stepX = -1;
		deltaX = -deltaX;
	}
	else
	{
		stepX = 1;
	}
	float du;
	float dv;
	long  error = 0;
	AddPoint(y, x, u, v);
	if (deltaY < deltaX)
	{
		if (deltaX)
		{
			du = (b->uv.x - a->uv.x) / deltaX;
			dv = (b->uv.y - a->uv.y) / deltaX;
			for (int ideltaX = 0; ideltaX < deltaX; ideltaX++)
			{
				x += stepX;
				error += deltaY;
				v += dv;
				u += du;
				if (error > deltaX)
				{
					y += stepY;
					error -= deltaX;
				}
				AddPoint(y, x, u, v);
			}
		}
	}
	else
	{
		if (deltaY)
		{
			du = (b->uv.x - a->uv.x) / deltaY;
			dv = (b->uv.y - a->uv.y) / deltaY;
			for (int ideltaY = 0; ideltaY < deltaY; ideltaY++)
			{
				y += stepY;
				error += deltaX;
				u += du;
				v += dv;
				if (error > deltaY)
				{
					x += stepX;
					error -= deltaY;
				}
				AddPoint(y, x, u, v);
			}
		}
	}
}

static void DrawFootPrint(FootPrintBase* footprint, uint16_t* dest, unsigned long grid_x, unsigned long grid_z,
                          bool32_t use_alpha)
{
	float size = LH3D_T_SHADOW_SIZE / 2;
	if (!LH3DTexture::g_b_use_low_res)
	{
		size = LH3D_T_SHADOW_SIZE;
	}
	DrawTriangle::g_pitch = (int)size;
	if (!g_scan_lines_cleared)
	{
		g_scan_lines_cleared = true;
		for (DrawTriangle::ScanLine* scan = DrawTriangle::g_list_scan_line;
		     scan < DrawTriangle::g_list_scan_line + DRAW_TRIANGLE_SIZE; scan++)
		{
			scan->Used = false;
		}
	}
	DrawTriangle::g_buffer = dest;
	g_current_footprint = footprint;
	DrawTriangle::g_opac = (g_fp_opacity & 0xf0) << 8;
	TransX0 = grid_x * LH3D_T_SHADOW_TILE_SIZE;
	TransZ0 = grid_z * LH3D_T_SHADOW_TILE_SIZE;
	FootPrintTriangle* triangles = (FootPrintTriangle*)(footprint + 1);
	for (int i = 0; i < footprint->NumTriangles; i++)
	{
		FootPrintTriangle& triangle = triangles[i];
		LHPoint            point;
		Vertex3D           corner0;
		Vertex3D           corner1;
		Vertex3D           corner2;
		point.Set(triangle.Position[0].X(), 0.0f, triangle.Position[0].Y());
		g_mat.TransformPoint(point);
		corner0.x = (point.x - TransX0) * size * LH3D_T_SHADOW_SCALE;
		corner0.z = (point.z - TransZ0) * size * LH3D_T_SHADOW_SCALE;
		corner0.uv = triangle.UV[0];
		point.Set(triangle.Position[1].X(), 0.0f, triangle.Position[1].Y());
		g_mat.TransformPoint(point);
		corner1.x = (point.x - TransX0) * size * LH3D_T_SHADOW_SCALE;
		corner1.z = (point.z - TransZ0) * size * LH3D_T_SHADOW_SCALE;
		corner1.uv = triangle.UV[1];
		point.Set(triangle.Position[2].X(), 0.0f, triangle.Position[2].Y());
		g_mat.TransformPoint(point);
		corner2.x = (point.x - TransX0) * size * LH3D_T_SHADOW_SCALE;
		corner2.z = (point.z - TransZ0) * size * LH3D_T_SHADOW_SCALE;
		corner2.uv = triangle.UV[2];
		if (use_alpha)
		{
			DrawTriangle::AddEdge(&corner0, &corner1);
			DrawTriangle::AddEdge(&corner1, &corner2);
			DrawTriangle::AddEdge(&corner2, &corner0);
			DrawTriangle::DrawAlpha();
		}
		else
		{
			DrawTriangle::AddEdge(&corner0, &corner1);
			DrawTriangle::AddEdge(&corner1, &corner2);
			DrawTriangle::AddEdge(&corner2, &corner0);
			DrawTriangle::Draw();
		}
	}
	g_fp_opacity = 0xff;
}

void __fastcall LH3DLandscape::ProcessCell(uint16_t* dest, unsigned long pitch, unsigned long x, unsigned long z)
{
	static unsigned long alphaTable[LH3D_LANDSCAPE_ALPHA_MAX + 1] = {0x0000, 0x0000, 0x0000, 0x1000, 0x2000, 0x4000,
	                                                                 0x6000, 0x8000, 0x9000, 0xa000, 0xa000, 0xb000,
	                                                                 0xc000, 0xd000, 0xe000, 0xf000};

#ifndef VERSION_BW1W100
	if (LH3DTech::g_b_P3)
	{
		LH3DP3::ProcessCellWrapper(dest, pitch, x, z);
		return;
	}
#endif
	uint16_t*      pixel = dest;
	unsigned long* coeff = g_coeff[0];
	LandCell*      cell = &LH3DIsland::g_current_block->Cells[x][z];
	for (int j = 0; j < LH3D_LANDSCAPE_CELL_TEXELS; j++)
	{
		int i = 0;
		do
		{
			unsigned long coeff0 = coeff[0];
			unsigned long coeff1 = coeff[1];
			unsigned long coeff2 = coeff[2];
			unsigned long coeff3 = coeff[3];
			coeff += 4;
			unsigned long altitude = cell[0].altitude * coeff0 + cell[1].altitude * coeff1 +
			                         cell[LAND_BLOCK_SIDE_POINTS + 1].altitude * coeff2 +
			                         cell[LAND_BLOCK_SIDE_POINTS].altitude * coeff3;
			uint8_t       noise;
			unsigned long bump;
			unsigned long material1;
			unsigned long material2;
			unsigned long blend;
			unsigned long red;
			unsigned long green;
			unsigned long blue;
			if (altitude < LH3D_LANDSCAPE_SOLID_LEVEL)
			{
				if (altitude < LH3D_LANDSCAPE_SEA_LEVEL)
				{
					*pixel = 0;
				}
				else
				{
					noise = Material::GetNoise(g_noise_bitmap);
					int shore = altitude;
					altitude = (altitude >> 8) + noise;
					altitude = min(LH3D_LANDSCAPE_NB_ALTITUDES - 1, altitude);
					bump = Material::GetNoise(g_bump);
					material1 = g_current_country->Altitudes[altitude].Material1;
					material2 = g_current_country->Altitudes[altitude].Material2;
					blend = g_current_country->Altitudes[altitude].Coeff;
					if (material1 == material2)
					{
						unsigned long texel = g_list_material[material1]->Texture[Material::g_offset_texture];
						red = (texel & 0x7c00) * bump >> 10;
						green = (texel & 0x03e0) * bump >> 9;
						blue = (texel & 0x001f) * bump >> 8;
					}
					else
					{
						unsigned long texel1 = g_list_material[material1]->Texture[Material::g_offset_texture];
						unsigned long texel2 = g_list_material[material2]->Texture[Material::g_offset_texture];
						unsigned long inverse = LH3D_LANDSCAPE_BLEND_SCALE - blend;
						red = (((texel1 & 0x7c00) * blend + (texel2 & 0x7c00) * inverse) * bump) >> 18;
						green = (((texel1 & 0x03e0) * blend + (texel2 & 0x03e0) * inverse) * bump) >> 17;
						blue = (((texel1 & 0x001f) * blend + (texel2 & 0x001f) * inverse) * bump) >> 16;
					}
					red = red > 0x0f00 ? 0x0f00 : red & 0x0f00;
					green = green > 0x00f0 ? 0x00f0 : green & 0x00f0;
					blue = blue > 0x000f ? 0x000f : blue & 0x000f;
					shore += (int8_t)noise * 4;
					int index;
					if (shore < LH3D_LANDSCAPE_SHORE_START)
					{
						index = 0;
					}
					else if (shore > LH3D_LANDSCAPE_SHORE_END)
					{
						index = LH3D_LANDSCAPE_ALPHA_MAX;
					}
					else
					{
						index =
							LH3D_LANDSCAPE_ALPHA_MAX - ((LH3D_LANDSCAPE_SHORE_END - shore) * LH3D_LANDSCAPE_ALPHA_MAX) /
														   (LH3D_LANDSCAPE_SHORE_END - LH3D_LANDSCAPE_SHORE_START);
						index = min(LH3D_LANDSCAPE_ALPHA_MAX, index);
					}
					*pixel = alphaTable[index] | blue | red | green;
				}
			}
			else
			{
				noise = Material::GetNoise(g_noise_bitmap);
				altitude = (altitude >> 8) + noise;
				altitude = min(LH3D_LANDSCAPE_NB_ALTITUDES - 1, altitude);
				bump = Material::GetNoise(g_bump);
				material1 = g_current_country->Altitudes[altitude].Material1;
				material2 = g_current_country->Altitudes[altitude].Material2;
				blend = g_current_country->Altitudes[altitude].Coeff;
				if (material1 == material2)
				{
					unsigned long texel = g_list_material[material1]->Texture[Material::g_offset_texture];
					red = (texel & 0x7c00) * bump >> 10;
					green = (texel & 0x03e0) * bump >> 9;
					blue = (texel & 0x001f) * bump >> 8;
				}
				else
				{
					unsigned long inverse = LH3D_LANDSCAPE_BLEND_SCALE - blend;
					unsigned long texel1 = g_list_material[material1]->Texture[Material::g_offset_texture];
					unsigned long texel2 = g_list_material[material2]->Texture[Material::g_offset_texture];
					red = (((texel1 & 0x7c00) * blend + (texel2 & 0x7c00) * inverse) * bump) >> 18;
					green = (((texel1 & 0x03e0) * blend + (texel2 & 0x03e0) * inverse) * bump) >> 17;
					blue = (((texel1 & 0x001f) * blend + (texel2 & 0x001f) * inverse) * bump) >> 16;
				}
				red = red > 0x0f00 ? 0x0f00 : red & 0x0f00;
				green = green > 0x00f0 ? 0x00f0 : green & 0x00f0;
				blue = blue > 0x000f ? 0x000f : blue & 0x000f;
				*pixel = 0xf000 | blue | red | green;
			}
			pixel++;
			Material::g_offset_texture++;
			Material::g_offset_noise++;
			i++;
		} while (i < LH3D_LANDSCAPE_CELL_TEXELS);
		pixel += pitch - LH3D_LANDSCAPE_CELL_TEXELS;
		Material::g_offset_texture += LH3D_LANDSCAPE_TEXTURE_SIZE - LH3D_LANDSCAPE_CELL_TEXELS;
		Material::g_offset_noise += LH3D_LANDSCAPE_TEXTURE_SIZE - LH3D_LANDSCAPE_CELL_TEXELS;
	}
}

bool32_t __fastcall LH3DLandscape::ProcessTexture(uint16_t* dest, unsigned long pitch, void* data)
{
	LH3DIsland::g_current_block = LH3DIsland::g_ptr_blocks[(int)data];
	for (int line = 0; line < LH3D_LANDSCAPE_CELL_TEXELS; line++)
	{
		ProcessTextureLine(line, dest, pitch, data);
	}
	DrawShadowOnTexture(dest, pitch, LH3DIsland::g_current_block->GridX, LH3DIsland::g_current_block->GridZ);
	LowResTexture::UpdateSmallTexture(LH3DIsland::g_current_block, dest, pitch);
	return true;
}

unsigned long __fastcall LH3DLandscape::Country::GetMostInfluentMaterialType(unsigned long altitude)
{
	unsigned long material = Altitudes[altitude].Material2;
	if (g_list_material[material] != NULL)
	{
		return g_list_material[material]->Type;
	}
	return g_list_terrain_type[material];
}

#define LAND_PATCH_PITCH     LH3D_LANDSCAPE_CELL_TEXELS
#define LAND_CELL_TEXELS_128 (LH3D_LANDSCAPE_CELL_TEXELS / 2)

void __fastcall LH3DLandscape::ProcessTextureLine(unsigned long line, uint16_t* dest, unsigned long pitch, void* data)
{
	if (LH3DTexture::g_b_use_low_res)
	{
		ProcessTextureLine128(line, dest, pitch, data);
		return;
	}
	for (unsigned long cell = 0; cell < LH3D_LANDSCAPE_CELL_TEXELS; cell++)
	{
		Material::g_offset_texture =
			line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
		Material::g_offset_noise =
			line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
		LandBlock* block = LH3DIsland::g_current_block;
		LandCell&  landCell = block->Cells[line][cell];
		int        country = landCell.GetCountry();
		bool32_t   uniform = block->Cells[line][cell + 1].GetCountry() == country &&
		                     block->Cells[line + 1][cell].GetCountry() == country &&
		                     block->Cells[line + 1][cell + 1].GetCountry() == country;
		if (uniform || (landCell.Flags & LAND_CELL_SUBMERGED))
		{
			if (landCell.Flags & LAND_CELL_SUBMERGED)
			{
				uint16_t* row = (dest + (line * pitch + cell) * LH3D_LANDSCAPE_CELL_TEXELS);
				for (int y = 0; y < LH3D_LANDSCAPE_CELL_TEXELS; y++)
				{
					for (int x = 0; x < LH3D_LANDSCAPE_CELL_TEXELS; x++)
					{
						row[x] = 0;
					}
					row += pitch;
				}
				Material::g_offset_texture += LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_CELL_TEXELS;
				Material::g_offset_noise += LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_CELL_TEXELS;
			}
			else
			{
				g_current_country = g_list_country[landCell.GetCountry()];
				ProcessCell((dest + (line * pitch + cell) * LH3D_LANDSCAPE_CELL_TEXELS), pitch, line, cell);
			}
		}
		else
		{
			int country0 = LH3DIsland::g_current_block->Cells[line][cell].GetCountry();
			g_current_country = g_list_country[country0];

			uint16_t* cellDest = dest + (line * pitch + cell) * LH3D_LANDSCAPE_CELL_TEXELS;
			ProcessCell(cellDest, pitch, line, cell);
			uint16_t*     src1;
			unsigned long src1_pitch;
			uint16_t*     src2;
			unsigned long src2_pitch;
			uint16_t*     src3;
			unsigned long src3_pitch;
			int           country1 = LH3DIsland::g_current_block->Cells[line][cell + 1].GetCountry();
			if (country0 != country1)
			{
				Material::g_offset_texture =
					line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
				Material::g_offset_noise =
					line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
				g_current_country = g_list_country[country1];
				ProcessCell(g_patch_3, LAND_PATCH_PITCH, line, cell);
				src1 = g_patch_3;
				src1_pitch = LAND_PATCH_PITCH;
			}
			else
			{
				src1 = cellDest;
				src1_pitch = pitch;
			}
			int country3 = LH3DIsland::g_current_block->Cells[line + 1][cell + 1].GetCountry();
			if (country0 != country3 && country1 != country3)
			{
				Material::g_offset_texture =
					line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
				Material::g_offset_noise =
					line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
				g_current_country = g_list_country[country3];
				ProcessCell(g_patch_2, LAND_PATCH_PITCH, line, cell);
				src3 = g_patch_2;
				src3_pitch = LAND_PATCH_PITCH;
			}
			else if (country0 == country3)
			{
				src3 = cellDest;
				src3_pitch = pitch;
			}
			else
			{
				src3 = src1;
				src3_pitch = src1_pitch;
			}
			int country2 = LH3DIsland::g_current_block->Cells[line + 1][cell].GetCountry();
			if (country0 != country2 && country1 != country2 && country3 != country2)
			{
				Material::g_offset_texture =
					line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
				Material::g_offset_noise =
					line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
				g_current_country = g_list_country[country2];
				ProcessCell(g_patch_1, LAND_PATCH_PITCH, line, cell);
				src2 = g_patch_1;
				src2_pitch = LAND_PATCH_PITCH;
			}
			else if (country0 == country2)
			{
				src2 = cellDest;
				src2_pitch = pitch;
			}
			else if (country1 == country2)
			{
				src2 = src1;
				src2_pitch = src1_pitch;
			}
			else
			{
				src2 = src3;
				src2_pitch = src3_pitch;
			}
			BlendCountry(cellDest, pitch, src1, src1_pitch, src3, src3_pitch, src2, src2_pitch);
		}
	}
}

void __fastcall LH3DLandscape::ProcessTextureLine128(unsigned long line, uint16_t* dest, unsigned long pitch,
                                                     void* data)
{
	for (unsigned long cell = 0; cell < LH3D_LANDSCAPE_CELL_TEXELS; cell++)
	{
		Material::g_offset_texture =
			line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
		Material::g_offset_noise =
			line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
		LandBlock* block = LH3DIsland::g_current_block;
		LandCell&  landCell = block->Cells[line][cell];
		int        country = landCell.GetCountry();
		bool32_t   uniform = block->Cells[line][cell + 1].GetCountry() == country &&
		                     block->Cells[line + 1][cell].GetCountry() == country &&
		                     block->Cells[line + 1][cell + 1].GetCountry() == country;
		if (uniform || (landCell.Flags & LAND_CELL_SUBMERGED))
		{
			if (landCell.Flags & LAND_CELL_SUBMERGED)
			{
				uint16_t* row = (dest + (line * pitch + cell) * LAND_CELL_TEXELS_128);
				for (int y = 0; y < LAND_CELL_TEXELS_128; y++)
				{
					for (int x = 0; x < LAND_CELL_TEXELS_128; x++)
					{
						row[x] = 0;
					}
					row += pitch;
				}
			}
			else
			{
				g_current_country = g_list_country[landCell.GetCountry()];
				ProcessCell128((dest + (line * pitch + cell) * LAND_CELL_TEXELS_128), pitch, line, cell);
			}
		}
		else
		{
			int country0 = LH3DIsland::g_current_block->Cells[line][cell].GetCountry();
			g_current_country = g_list_country[country0];

			uint16_t* cellDest = dest + (line * pitch + cell) * LAND_CELL_TEXELS_128;
			ProcessCell128(cellDest, pitch, line, cell);
			uint16_t*     src1;
			unsigned long src1_pitch;
			uint16_t*     src2;
			unsigned long src2_pitch;
			uint16_t*     src3;
			unsigned long src3_pitch;
			int           country1 = LH3DIsland::g_current_block->Cells[line][cell + 1].GetCountry();
			if (country0 != country1)
			{
				Material::g_offset_texture =
					line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
				Material::g_offset_noise =
					line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
				g_current_country = g_list_country[country1];
				ProcessCell128(g_patch_3, LAND_PATCH_PITCH, line, cell);
				src1 = g_patch_3;
				src1_pitch = LAND_PATCH_PITCH;
			}
			else
			{
				src1 = cellDest;
				src1_pitch = pitch;
			}
			int country3 = LH3DIsland::g_current_block->Cells[line + 1][cell + 1].GetCountry();
			if (country0 != country3 && country1 != country3)
			{
				Material::g_offset_texture =
					line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
				Material::g_offset_noise =
					line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
				g_current_country = g_list_country[country3];
				ProcessCell128(g_patch_2, LAND_PATCH_PITCH, line, cell);
				src3 = g_patch_2;
				src3_pitch = LAND_PATCH_PITCH;
			}
			else if (country0 == country3)
			{
				src3 = cellDest;
				src3_pitch = pitch;
			}
			else
			{
				src3 = src1;
				src3_pitch = src1_pitch;
			}
			int country2 = LH3DIsland::g_current_block->Cells[line + 1][cell].GetCountry();
			if (country0 != country2 && country1 != country2 && country3 != country2)
			{
				Material::g_offset_texture =
					line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
				Material::g_offset_noise =
					line * LH3D_LANDSCAPE_CELL_TEXELS * LH3D_LANDSCAPE_TEXTURE_SIZE + cell * LH3D_LANDSCAPE_CELL_TEXELS;
				g_current_country = g_list_country[country2];
				ProcessCell128(g_patch_1, LAND_PATCH_PITCH, line, cell);
				src2 = g_patch_1;
				src2_pitch = LAND_PATCH_PITCH;
			}
			else if (country0 == country2)
			{
				src2 = cellDest;
				src2_pitch = pitch;
			}
			else if (country1 == country2)
			{
				src2 = src1;
				src2_pitch = src1_pitch;
			}
			else
			{
				src2 = src3;
				src2_pitch = src3_pitch;
			}
			BlendCountry128(cellDest, pitch, src1, src1_pitch, src3, src3_pitch, src2, src2_pitch);
		}
	}
}

void __fastcall LH3DLandscape::ProcessCell128(uint16_t* dest, unsigned long pitch, unsigned long x, unsigned long z)
{
	static unsigned long alphaTable[LH3D_LANDSCAPE_ALPHA_MAX + 1] = {0x0000, 0x0000, 0x0000, 0x1000, 0x2000, 0x4000,
	                                                                 0x6000, 0x8000, 0x9000, 0xa000, 0xa000, 0xb000,
	                                                                 0xc000, 0xd000, 0xe000, 0xf000};

	uint16_t*      pixel = dest;
	unsigned long* coeff = g_coeff[0];
	LandCell*      cell = &LH3DIsland::g_current_block->Cells[x][z];
	for (int j = 0; j < LH3D_LANDSCAPE_LOW_RES_CELL_TEXELS; j++)
	{
		int i = 0;
		do
		{
			unsigned long coeff0 = coeff[0];
			unsigned long coeff1 = coeff[1];
			unsigned long coeff2 = coeff[2];
			unsigned long coeff3 = coeff[3];
			coeff += 4 * LH3D_LANDSCAPE_LOW_RES_STEP;
			unsigned long altitude = cell[0].altitude * coeff0 + cell[1].altitude * coeff1 +
			                         cell[LAND_BLOCK_SIDE_POINTS + 1].altitude * coeff2 +
			                         cell[LAND_BLOCK_SIDE_POINTS].altitude * coeff3;
			uint8_t       noise;
			unsigned long bump;
			unsigned long material1;
			unsigned long material2;
			unsigned long blend;
			unsigned long red;
			unsigned long green;
			unsigned long blue;
			if (altitude < LH3D_LANDSCAPE_SOLID_LEVEL)
			{
				if (altitude < LH3D_LANDSCAPE_SEA_LEVEL)
				{
					*pixel = 0;
				}
				else
				{
					noise = Material::GetNoise(g_noise_bitmap);
					int shore = altitude;
					altitude = (altitude >> 8) + noise;
					altitude = min(LH3D_LANDSCAPE_NB_ALTITUDES - 1, altitude);
					bump = Material::GetNoise(g_bump);
					material1 = g_current_country->Altitudes[altitude].Material1;
					material2 = g_current_country->Altitudes[altitude].Material2;
					blend = g_current_country->Altitudes[altitude].Coeff;
					if (material1 == material2)
					{
						unsigned long texel = g_list_material[material1]->Texture[Material::g_offset_texture];
						red = (texel & 0x7c00) * bump >> 10;
						green = (texel & 0x03e0) * bump >> 9;
						blue = (texel & 0x001f) * bump >> 8;
					}
					else
					{
						unsigned long texel1 = g_list_material[material1]->Texture[Material::g_offset_texture];
						unsigned long texel2 = g_list_material[material2]->Texture[Material::g_offset_texture];
						unsigned long inverse = LH3D_LANDSCAPE_BLEND_SCALE - blend;
						red = (((texel1 & 0x7c00) * blend + (texel2 & 0x7c00) * inverse) * bump) >> 18;
						green = (((texel1 & 0x03e0) * blend + (texel2 & 0x03e0) * inverse) * bump) >> 17;
						blue = (((texel1 & 0x001f) * blend + (texel2 & 0x001f) * inverse) * bump) >> 16;
					}
					red = red > 0x0f00 ? 0x0f00 : red & 0x0f00;
					green = green > 0x00f0 ? 0x00f0 : green & 0x00f0;
					blue = blue > 0x000f ? 0x000f : blue & 0x000f;
					shore += (int8_t)noise * 4;
					int index;
					if (shore < LH3D_LANDSCAPE_SHORE_START)
					{
						index = 0;
					}
					else if (shore > LH3D_LANDSCAPE_SHORE_END)
					{
						index = LH3D_LANDSCAPE_ALPHA_MAX;
					}
					else
					{
						index =
							LH3D_LANDSCAPE_ALPHA_MAX - ((LH3D_LANDSCAPE_SHORE_END - shore) * LH3D_LANDSCAPE_ALPHA_MAX) /
														   (LH3D_LANDSCAPE_SHORE_END - LH3D_LANDSCAPE_SHORE_START);
						index = min(LH3D_LANDSCAPE_ALPHA_MAX, index);
					}
					*pixel = alphaTable[index] | blue | red | green;
				}
			}
			else
			{
				noise = Material::GetNoise(g_noise_bitmap);
				altitude = (altitude >> 8) + noise;
				altitude = min(LH3D_LANDSCAPE_NB_ALTITUDES - 1, altitude);
				bump = Material::GetNoise(g_bump);
				material1 = g_current_country->Altitudes[altitude].Material1;
				material2 = g_current_country->Altitudes[altitude].Material2;
				blend = g_current_country->Altitudes[altitude].Coeff;
				if (material1 == material2)
				{
					unsigned long texel = g_list_material[material1]->Texture[Material::g_offset_texture];
					red = (texel & 0x7c00) * bump >> 10;
					green = (texel & 0x03e0) * bump >> 9;
					blue = (texel & 0x001f) * bump >> 8;
				}
				else
				{
					unsigned long inverse = LH3D_LANDSCAPE_BLEND_SCALE - blend;
					unsigned long texel1 = g_list_material[material1]->Texture[Material::g_offset_texture];
					unsigned long texel2 = g_list_material[material2]->Texture[Material::g_offset_texture];
					red = (((texel1 & 0x7c00) * blend + (texel2 & 0x7c00) * inverse) * bump) >> 18;
					green = (((texel1 & 0x03e0) * blend + (texel2 & 0x03e0) * inverse) * bump) >> 17;
					blue = (((texel1 & 0x001f) * blend + (texel2 & 0x001f) * inverse) * bump) >> 16;
				}
				red = red > 0x0f00 ? 0x0f00 : red & 0x0f00;
				green = green > 0x00f0 ? 0x00f0 : green & 0x00f0;
				blue = blue > 0x000f ? 0x000f : blue & 0x000f;
				*pixel = 0xf000 | blue | red | green;
			}
			pixel++;
			Material::g_offset_texture += LH3D_LANDSCAPE_LOW_RES_STEP;
			Material::g_offset_noise += LH3D_LANDSCAPE_LOW_RES_STEP;
			i++;
		} while (i < LH3D_LANDSCAPE_LOW_RES_CELL_TEXELS);
		coeff += LH3D_LANDSCAPE_CELL_TEXELS * 4;
		pixel += pitch - LH3D_LANDSCAPE_LOW_RES_CELL_TEXELS;
		Material::g_offset_texture += LH3D_LANDSCAPE_TEXTURE_SIZE * LH3D_LANDSCAPE_LOW_RES_STEP -
		                              LH3D_LANDSCAPE_LOW_RES_CELL_TEXELS * LH3D_LANDSCAPE_LOW_RES_STEP;
		Material::g_offset_noise += LH3D_LANDSCAPE_TEXTURE_SIZE * LH3D_LANDSCAPE_LOW_RES_STEP -
		                            LH3D_LANDSCAPE_LOW_RES_CELL_TEXELS * LH3D_LANDSCAPE_LOW_RES_STEP;
	}
}

void __fastcall LH3DLandscape::BlendCountry128(uint16_t* dest, unsigned long dest_pitch, uint16_t* src1,
                                               unsigned long src1_pitch, uint16_t* src2, unsigned long src2_pitch,
                                               uint16_t* src3, unsigned long src3_pitch)
{
	for (int j = 0; j < LH3D_LANDSCAPE_CELL_TEXELS / 2; j++)
	{
		for (unsigned long i = 0; i < LH3D_LANDSCAPE_CELL_TEXELS / 2; i++)
		{
			unsigned long  p0 = dest[j * dest_pitch + i];
			unsigned long  p1 = src1[j * src1_pitch + i];
			unsigned long  p2 = src2[j * src2_pitch + i];
			unsigned long  p3 = src3[j * src3_pitch + i];
			unsigned long* coeff = g_coeff[j * LH3D_LANDSCAPE_CELL_TEXELS * 2 + i * 2];
			unsigned long  alpha = ((coeff[0] * (p0 & 0xf000) + coeff[1] * (p1 & 0xf000) + coeff[2] * (p2 & 0xf000) +
			                         coeff[3] * (p3 & 0xf000)) /
			                        LH3D_LANDSCAPE_COEFF_MAX) &
			                       0xf000;
			unsigned long  red = ((coeff[0] * (p0 & 0x0f00) + coeff[1] * (p1 & 0x0f00) + coeff[2] * (p2 & 0x0f00) +
			                       coeff[3] * (p3 & 0x0f00)) /
			                      LH3D_LANDSCAPE_COEFF_MAX) &
			                     0x0f00;
			unsigned long  green = ((coeff[0] * (p0 & 0x00f0) + coeff[1] * (p1 & 0x00f0) + coeff[2] * (p2 & 0x00f0) +
			                         coeff[3] * (p3 & 0x00f0)) /
			                        LH3D_LANDSCAPE_COEFF_MAX) &
			                       0x00f0;
			unsigned long  blue = ((coeff[0] * (p0 & 0x000f) + coeff[1] * (p1 & 0x000f) + coeff[2] * (p2 & 0x000f) +
			                        coeff[3] * (p3 & 0x000f)) /
			                       LH3D_LANDSCAPE_COEFF_MAX) &
			                      0x000f;
			dest[j * dest_pitch + i] = alpha | red | green | blue;
		}
	}
}
