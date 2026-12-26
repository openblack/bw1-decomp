#include "TShadowInfo.h"
#include "LH3DShadow.h"

#include <ddraw.h>  /* For DDSURFACEDESC2, DDLOCK_* */
#include <math.h>   /* For sqrt */
#include <string.h> /* For memset */

#include <LHALL/Released/Headers/LHReleasedOSFile.h> /* For class LHReleasedOSFile */

#include "LH3DIsland.h"
#include "LH3DMaterial.h"
#include "LH3DMem.h"
#include "LH3DRender.h"
#include "LH3DTech.h"
#include "LH3DTechHelpers.h"
#include "LH3DTexture.h"
#include "LH3DVRAMTex.h"
#include "SoftTri.h"

#define LH3D_SHADOW_SURFACE_LOCK       (DDLOCK_WAIT | DDLOCK_WRITEONLY | DDLOCK_NOSYSLOCK)
#define LH3D_SHADOW_PIXEL_BYTES        2
#define LH3D_SHADOW_UV_SCALE           256.0f
#define LH3D_SHADOW_TEXEL_CENTER       0.5f
#define LH3D_SHADOW_UV_LIMIT           32.0f
#define LH3D_HUMAN_SHADOW_TEXTURE_PATH ".\\Data\\Textures\\human_shadow.raw"

TShadowInfo*                   TShadowInfo::g_first;
LH3DMaterial*                  LH3DShadow::g_handle_shadow_material;
LH3DTexture*                   LH3DShadow::g_shadow_texture;
LH3DShadow::SimpleHumanShadow* LH3DShadow::g_current_shadow;

// BW1W120 00c39ac8 BW1M119 011d1158 (LHCombined Release)
float oslu[LH3D_SIMPLE_SHADOW_CORNERS] = {0.0f, 0.125f, 0.0f, 0.125f};
// BW1W120 00c39ad8 BW1M119 011d1168 (LHCombined Release)
float oslv[LH3D_SIMPLE_SHADOW_CORNERS] = {0.0f, 0.0f, 0.125f, 0.125f};
// BW1W120 00c39ae8 BW1M119 011d1178 (LHCombined Release)
float slu[LH3D_SIMPLE_SHADOW_CORNERS] = {0.0f, 0.125f, 0.0f, 0.125f};
// BW1W120 00c39af8 BW1M119 011d1188 (LHCombined Release)
float slv[LH3D_SIMPLE_SHADOW_CORNERS] = {0.0f, 0.0f, 0.125f, 0.125f};

int SoftTri::CLIPX = 0x80;
int SoftTri::CLIPY = 0x40;

// BW1W120 00c39b10 BW1M119 011d11a0 (LHCombined Release)
static uint16_t g_corner_indices[LH3D_SIMPLE_SHADOW_TRIANGLES * 3] = {0, 1, 2, 2, 1, 3};
// BW1W120 00c39b1c BW1M119 011d11ac (LHCombined Release)
uint8_t bit_to_nb[9] = {0x00, 0x01, 0x03, 0x07, 0x0f, 0x1f, 0x3f, 0x7f, 0xff};

int      SoftTri::miny;
int      SoftTri::maxy;
int      SoftTri::left[SOFT_TRI_MAX_ROWS];
int      SoftTri::right[SOFT_TRI_MAX_ROWS];
uint16_t SoftTri::bit2col[SOFT_TRI_TABLE_SIZE];
uint8_t  SoftTri::bit2char[SOFT_TRI_TABLE_SIZE];
uint8_t  SoftTri::char2bit[SOFT_TRI_TABLE_SIZE];

TShadowInfo* TShadowInfo::Create()
{
	TextureFormat format(LH3D_TEXTURE_FORMAT_32X32_4444);

	TShadowInfo* shadow = (TShadowInfo*)LH3DMem::AllocClear(sizeof(TShadowInfo));
	shadow->Texture = LH3DTexture::Create(
		NULL, LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA | LH3D_TEXTURE_FLAGS_ALLOC_VRAM, 0xffffffff,
		&format);

	LH3DSurfDesc surface;
	shadow->Texture->Lock(&surface);
	if (surface.Surface != NULL)
	{
		for (unsigned y = 0; y < format.GetHeight(); y++)
		{
			for (unsigned x = 0; x < format.GetWidth(); x++)
			{
				((uint16_t*)surface.Surface)[(surface.Pitch * y / LH3D_SHADOW_PIXEL_BYTES) + x] = 0;
			}
		}
	}
	shadow->Texture->Unlock();

	shadow->Material =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ, shadow->Texture);

	LH3DVRAMTex* vram = shadow->Texture->VRAMTex;
	if (vram != NULL && vram->Alloc)
	{
		DDSURFACEDESC2 desc;
		memset(&desc, 0, sizeof(desc));
		desc.dwSize = sizeof(desc);
		GLock(vram->Surface, NULL, &desc, LH3D_SHADOW_SURFACE_LOCK, NULL);
		if (desc.lpSurface != NULL)
		{
			for (unsigned y = 0; y < desc.dwHeight; y++)
			{
				for (unsigned x = 0; x < desc.dwWidth; x++)
				{
					((uint16_t*)desc.lpSurface)[(desc.lPitch / LH3D_SHADOW_PIXEL_BYTES * y) + x] = 0;
				}
			}
		}
		vram->Surface->Unlock(NULL);
	}

	shadow->Next = g_first;
	shadow->BaseAlpha = LH3D_SHADOW_ALPHA_OPAQUE;
	shadow->Alpha = LH3D_SHADOW_ALPHA_OPAQUE;
	shadow->Enabled = true;
	shadow->DynamicShadow = false;
	shadow->Caster = NULL;
	g_first = shadow;
	return shadow;
}

void TShadowInfo::Release()
{
	TShadowInfo* previous = NULL;
	TShadowInfo* shadow = g_first;
	while (shadow != this)
	{
		previous = shadow;
		shadow = shadow->Next;
	}
	if (previous != NULL)
	{
		previous->Next = Next;
	}
	else
	{
		g_first = Next;
	}
	Texture->Release();
	delete Material;
	LH3DMem::Free(this);
}

void __fastcall SoftTri::addedge(float x1, int y1, float x2, int y2)
{
	int* edge;
	if (y1 == y2)
	{
		return;
	}
	if (y1 > y2)
	{
		float tempX = x1;
		int   tempY = y1;
		y1 = y2;
		y2 = tempY;
		x1 = x2;
		x2 = tempX;
		edge = left;
	}
	else
	{
		edge = right;
	}
	if (y1 >= CLIPY || y2 <= 0)
	{
		return;
	}
	float slope = (x2 - x1) / (y2 - y1);
	if (y2 > CLIPY)
	{
		y2 = CLIPY;
	}
	if (y1 < 0)
	{
		x1 = x1 - slope * y1;
		y1 = 0;
	}
	miny = min(y1, miny);
	maxy = max(y2, maxy);
	y2 -= y1;
	if (y2 > 0)
	{
		int* row = &edge[y1];
		int  step = (int)(slope * 65536.0f);
		int  position = (int)(x1 * 65536.0f);
		int  count = y2;
		while (count--)
		{
			*row++ = position >> 16;
			position += step;
		}
	}
}

void __fastcall SoftTri::rendertri(void* buffer, int pitch, int color)
{
	int rows = maxy - miny;
	int y = miny;
	pitch >>= 2;
	if (rows > 0)
	{
		int*      leftEdge = &left[y];
		int*      rightEdge = &right[y];
		uint32_t* row = (uint32_t*)buffer + (y >> 1) * pitch;
		for (; rows > 0; rows--, y++)
		{
			int start = *leftEdge++;
			if (start < 0)
			{
				start = 0;
			}
			int end = *rightEdge++;
			if (end > CLIPX)
			{
				end = CLIPX;
			}
			if (end > start && start < CLIPX && end > 0)
			{
				int       first = start >> 4;
				int       last = end >> 4;
				uint32_t* word = row + first;
				if (y & 1)
				{
					if (first == last)
					{
						*word |= leftmask_bottom[start & 0xf] & rightmask_bottom[end & 0xf];
					}
					else
					{
						*word++ |= leftmask_bottom[start & 0xf];
						for (first++; first < last; first++)
						{
							*word++ |= fullmask_bottom;
						}
						*word |= rightmask_bottom[end & 0xf];
					}
				}
				else if (color == 0)
				{
					if (first == last)
					{
						*word |= leftmask_top[start & 0xf] & rightmask_top[end & 0xf];
					}
					else
					{
						*word++ |= leftmask_top[start & 0xf];
						for (first++; first < last; first++)
						{
							*word++ |= fullmask_top;
						}
						*word |= rightmask_top[end & 0xf];
					}
				}
			}
			if (y & 1)
			{
				row += pitch;
			}
		}
	}
}

static inline void TranslateMatrix(LHMatrix& matrix, float x, float y, float z)
{
	matrix.GetPos().x = matrix.GetPos().x + x;
	matrix.GetPos().y = matrix.GetPos().y + y;
	matrix.GetPos().z = matrix.GetPos().z + z;
}

void TShadowInfo::Prepare()
{
	Projection.Set(LH3DTech::g_clipping_to_world);
	ScaleU = 1.0f / (MaxX - MinX);
	ScaleV = 1.0f / (MaxZ - MinZ);
	TranslateMatrix(Projection, -Light.x, -Light.y, -Light.z);
	Projection.GetVectorX().x *= ScaleU;
	Projection.GetVectorX().z *= ScaleV;
	Projection.GetVectorY().x *= ScaleU;
	Projection.GetVectorY().z *= ScaleV;
	Projection.GetVectorZ().x *= ScaleU;
	Projection.GetVectorZ().z *= ScaleV;
	Projection.GetPos().x *= ScaleU;
	Projection.GetPos().z *= ScaleV;
	LightUV.Set((Light.x - MinX) * ScaleU, GroundHeight - Light.y, (Light.z - MinZ) * ScaleV);
}

long TShadowInfo::CalcShadow_Clipping(LHPoint& point)
{
	float clipX = point.x * Projection._11 + point.y * Projection._21 + point.z * Projection._31 + Projection._41;
	float clipY = point.x * Projection._12 + point.y * Projection._22 + point.z * Projection._32 + Projection._42;
	float clipZ = point.x * Projection._13 + point.y * Projection._23 + point.z * Projection._33 + Projection._43;
	if ((clipZ / ScaleV + Light.z) * Direction.z + (clipX / ScaleU + Light.x) * Direction.x < MinDepth)
	{
		return 0;
	}
	float scale = LightUV.y / clipY;
	float u = (scale * clipX + LightUV.x) * LH3D_SHADOW_UV_SCALE - LH3D_SHADOW_TEXEL_CENTER;
	float v = (scale * clipZ + LightUV.z) * LH3D_SHADOW_UV_SCALE - LH3D_SHADOW_TEXEL_CENTER;
	if (u < 0.0f || v < 0.0f || u >= LH3D_SHADOW_UV_LIMIT || v >= LH3D_SHADOW_UV_LIMIT)
	{
		return 0;
	}
	int x = (int)u;
	int y = (int)v;
	int a = SoftTri::bit2char[Buffer[y * LH3D_SHADOW_SIZE + x]];
	int b = SoftTri::bit2char[Buffer[(y + 1) * LH3D_SHADOW_SIZE + x]];
	int c = SoftTri::bit2char[Buffer[y * LH3D_SHADOW_SIZE + x + 1]];
	int d = SoftTri::bit2char[Buffer[(y + 1) * LH3D_SHADOW_SIZE + x + 1]];
	int top = (int)((c - a) * (u - x) + a);
	int bottom = (int)((d - b) * (u - x) + b);
	return (int)((bottom - top) * (v - y) + top);
}

long TShadowInfo::CalcShadow_World(LHPoint& point)
{
	float z = point.z;
	if (z * Direction.z + point.x * Direction.x < MinDepth)
	{
		return 0;
	}
	float scale = LightUV.y / (point.y - Light.y);
	float lightX = (point.x - Light.x) * ScaleU;
	float lightZ = (point.z - Light.z) * ScaleV;
	float u = (lightX * scale + LightUV.x) * LH3D_SHADOW_UV_SCALE - LH3D_SHADOW_TEXEL_CENTER;
	if (u < 0.0f || u >= LH3D_SHADOW_UV_LIMIT)
	{
		return 0;
	}
	float v = (lightZ * scale + LightUV.z) * LH3D_SHADOW_UV_SCALE - LH3D_SHADOW_TEXEL_CENTER;
	if (v < 0.0f || v >= LH3D_SHADOW_UV_LIMIT)
	{
		return 0;
	}
	int x = (int)u;
	int y = (int)v;
	int a = SoftTri::bit2char[Buffer[y * LH3D_SHADOW_SIZE + x]];
	int b = SoftTri::bit2char[Buffer[(y + 1) * LH3D_SHADOW_SIZE + x]];
	int c = SoftTri::bit2char[Buffer[y * LH3D_SHADOW_SIZE + x + 1]];
	int d = SoftTri::bit2char[Buffer[(y + 1) * LH3D_SHADOW_SIZE + x + 1]];
	int top = (int)((c - a) * (u - x) + a);
	int bottom = (int)((d - b) * (u - x) + b);
	return (int)((bottom - top) * (v - y) + top);
}

float __fastcall TShadowInfo::CalcShadowUV_Clipping(LHPoint& point, float& u, float& v)
{
	LHPoint transformed = Projection * point;
	u = transformed.x + LightUV.x;
	v = transformed.z + LightUV.z;
	return (transformed.z / ScaleV + Light.z) * Direction.z + (transformed.x / ScaleU + Light.x) * Direction.x;
}

void TShadowInfo::CalcShadowUV_World(LHPoint& point, float* u, float* v, float* depth)
{
	float z = point.z;
	*depth = z * Direction.z + point.x * Direction.x;
	float lightZ = (point.z - Light.z) * ScaleV;
	float scale = LightUV.y / (point.y - Light.y);
	float lightX = (point.x - Light.x) * ScaleU;
	*u = lightX * scale + LightUV.x;
	*v = lightZ * scale + LightUV.z;
}

void LH3DShadow::InitSimpleShadow()
{
	if (g_handle_shadow_material == NULL)
	{
		TextureFormat format(LH3D_TEXTURE_FORMAT_32X32_4444);
		g_shadow_texture =
			LH3DTexture::Create(NULL, LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0xffffffff, &format);
		g_handle_shadow_material = LH3DRender::CreateMaterial(
			LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ, g_shadow_texture);

		LH3DSurfDesc surface;
		g_shadow_texture->Lock(&surface);
		if (surface.Surface != NULL)
		{
			LHReleasedOSFile file;
			if (file.Open(LH3D_HUMAN_SHADOW_TEXTURE_PATH, LH_FILE_READ_ONLY) == LH_FILE_RESULT_OK)
			{
				uint8_t row[LH3D_SIMPLE_SHADOW_TEXTURE_SIZE];
				long    pitch = surface.Pitch / LH3D_SHADOW_PIXEL_BYTES;
				for (int y = 0; y < LH3D_SIMPLE_SHADOW_TEXTURE_SIZE; y++)
				{
					file.Read(row, sizeof(row), NULL);
					for (int x = 0; x < LH3D_SIMPLE_SHADOW_TEXTURE_SIZE; x++)
					{
						((uint16_t*)surface.Surface)[y * pitch + x] = (row[x] << 7) & 0xf000;
					}
				}
				file.Close();
			}
		}
		g_shadow_texture->Unlock();
		if (g_shadow_texture->GetType() == LH3D_TEXTURE_TYPE_NAMED ||
		    g_shadow_texture->GetType() == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
		{
			g_shadow_texture->ReloadPending = true;
		}
	}
	for (int i = 0; i < LH3D_SIMPLE_SHADOW_CORNERS; i++)
	{
		slu[i] = oslu[i];
		slv[i] = oslv[i];
		if (LH3DTexture::g_b_use_low_res)
		{
			slu[i] *= 2.0f;
			slv[i] *= 2.0f;
		}
	}
}

void __fastcall LH3DShadow::SimpleHumanShadow::AddDrawing(LHPoint& position, float height, LHPoint* param_3)
{
	Position.Set(position);
	Height = height;
	field_0x10 = param_3;
	Draw();
}

inline LH3DMaterial* LH3DShadow::GetHandleShadowMaterial()
{
	return g_handle_shadow_material;
}

void LH3DShadow::SimpleHumanShadow::Draw()
{
	Height = LH3D_SIMPLE_SHADOW_HUMAN_HEIGHT;
	if (g_handle_shadow_material == NULL)
	{
		InitSimpleShadow();
	}
	LH3DTech::g_current_matrix = &LH3DTech::g_world_to_clipping;

	Vertex3D*      vertex = LH3DTech::g_cache_t_points;
	unsigned long* flags = LH3DTech::g_cache_flags;
	float          dx = LH3DIsland::g_hand_position.x - Position.x;
	float          dz = LH3DIsland::g_hand_position.z - Position.z;
	double         directionZ = dz;
	double         directionX = dx;
	float          length;
	float          norm = directionX * directionX + directionZ * directionZ;
	if (norm != 0.0f)
	{
		norm = length = sqrt(norm);
		norm = 1.0f / norm;
	}
	double scale = norm;
	dx *= scale;
	dz *= scale;
	float handHeight = LH3DIsland::g_hand_position.y - Position.y;
	if (handHeight > LH3D_SIMPLE_SHADOW_MIN_HAND_HEIGHT)
	{
		length *= Height / handHeight;
	}
	else
	{
		length *= Height * (1.0f / LH3D_SIMPLE_SHADOW_MIN_HAND_HEIGHT);
	}
	if (length > Height)
	{
		length = Height;
	}
	else if (length < LH3D_SIMPLE_SHADOW_MIN_LENGTH)
	{
		length = LH3D_SIMPLE_SHADOW_MIN_LENGTH;
	}

	float     y = Position.y + LH3D_SIMPLE_SHADOW_GROUND_OFFSET;
	LHMatrix* matrix = LH3DTech::g_current_matrix;
	for (int i = 0; i < LH3D_SIMPLE_SHADOW_CORNERS; i++)
	{
		float side = (i & 1) ? -LH3D_SIMPLE_SHADOW_HALF_WIDTH : LH3D_SIMPLE_SHADOW_HALF_WIDTH;
		float along = (i & 2) ? length : -LH3D_SIMPLE_SHADOW_HALF_WIDTH;
		float x = Position.x - along * dx - side * dz;
		float z = Position.z - along * dz + side * dx;
		vertex->x = x * matrix->_11 + y * matrix->_21 + z * matrix->_31 + matrix->_41;
		vertex->y = x * matrix->_12 + y * matrix->_22 + z * matrix->_32 + matrix->_42;
		vertex->rhw = x * matrix->_13 + y * matrix->_23 + z * matrix->_33 + matrix->_43;
		vertex->specular = 0;
		vertex->color = 0xffffffff;
		vertex->uv.x = slu[i];
		vertex->uv.y = slv[i];
		SetClipFlags(flags, vertex);
		if (*flags == LH3DTech::CLIP_CODE_NONE)
		{
			vertex->rhw = 1.0f / vertex->rhw;
			vertex->x = (vertex->x * vertex->rhw + 1.0f) * LH3DTech::g_info_transform.HalfRes.x;
			CLAMP(vertex->x, 0.0f, LH3DTech::g_max_screen[0]);
			vertex->y =
				LH3DTech::g_info_transform.HalfRes.y - LH3DTech::g_info_transform.HalfRes.y * vertex->rhw * vertex->y;
			CLAMP(vertex->y, 0.0f, LH3DTech::g_max_screen[1]);
			vertex->rhw *= LH3DTech::g_info_transform.NearClip;
			vertex->z = 1.0f - vertex->rhw;
		}
		flags++;
		vertex++;
	}

	LH3DTech::g_index_count = 0;
	LH3DTech::g_points_count = LH3D_SIMPLE_SHADOW_CORNERS;
	LH3DTech::g_clip_with_double_sided = false;
	Vertex3D* points = LH3DTech::g_cache_t_points;
	uint16_t* index = g_corner_indices;
	for (int j = 0; j < LH3D_SIMPLE_SHADOW_TRIANGLES; index += 3, j++)
	{
		uint16_t a = index[0];
		uint16_t b = index[1];
		uint16_t c = index[2];
		if (LH3DTech::g_cache_flags[a] | LH3DTech::g_cache_flags[b] | LH3DTech::g_cache_flags[c])
		{
			if (!(LH3DTech::g_cache_flags[a] & LH3DTech::g_cache_flags[b] & LH3DTech::g_cache_flags[c]))
			{
				LH3DTech::ClipTriangle(a, b, c, LH3DTech::CLIP_CODE_NEAR);
			}
		}
		else if ((points[c].y - points[a].y) * (points[b].x - points[a].x) -
		             (points[b].y - points[a].y) * (points[c].x - points[a].x) >
		         0.0f)
		{
			LH3DTech::g_list_indices[LH3DTech::g_index_count++] = a;
			LH3DTech::g_list_indices[LH3DTech::g_index_count++] = b;
			LH3DTech::g_list_indices[LH3DTech::g_index_count++] = c;
		}
	}
	if (LH3DTech::g_index_count)
	{
		LH3DRender::SetMaterial(GetHandleShadowMaterial(), 0);
		LH3DRender::DrawTriangle(LH3DTech::g_cache_t_points, LH3DTech::g_points_count, LH3DTech::g_list_indices,
		                         LH3DTech::g_index_count);
	}
	LH3DTech::g_current_matrix = &LH3DTech::g_local_to_clipping;
}

void SoftTri::CalcColTab(short start, short count)
{
	for (int i = 0; i < SOFT_TRI_TABLE_SIZE; i++)
	{
		int numBits = 0;
		for (int value = i; value != 0; value &= value - 1)
		{
			numBits++;
		}
		uint8_t bits = numBits;
		bit2col[i] = (((uint32_t)bits * 8 >> 3) << count) | start;
		bit2char[i] = bits * 255 / 8;
		if (LH3DTexture::g_b_use_low_res)
		{
			bit2char[i] >>= 1;
		}
		int setBits = 0;
		for (int rest = i; rest != 0; rest &= rest - 1)
		{
			setBits++;
		}
		char2bit[i] = bit_to_nb[setBits];
	}
}

void __fastcall TShadowInfo::renderbuffer(uint16_t* buffer, long pitch)
{
	if (buffer == NULL)
	{
		return;
	}
	int width = SoftTri::CLIPX / 4;
	int height = SoftTri::CLIPY / 2;
	pitch >>= 1;
	uint16_t* dest = buffer + pitch + 1;
	uint8_t*  source = &Buffer[width + 1];
	for (int y = 0; y < height - 2; y++)
	{
		for (int x = 0; x < width - 2; x++)
		{
			*dest++ = SoftTri::bit2col[*source++];
		}
		source += 2;
		dest += pitch - width + 2;
	}
}

bool32_t TShadowInfo::IsUseable()
{
	if (Enabled && Alpha)
	{
		return true;
	}
	return false;
}

const uint32_t SoftTri::leftmask_top[SOFT_TRI_MASK_COUNT] = {
	0x0f0f0f0f, 0x0f0f0f0e, 0x0f0f0f0c, 0x0f0f0f08, 0x0f0f0f00, 0x0f0f0e00, 0x0f0f0c00, 0x0f0f0800,
	0x0f0f0000, 0x0f0e0000, 0x0f0c0000, 0x0f080000, 0x0f000000, 0x0e000000, 0x0c000000, 0x08000000,
};
const uint32_t SoftTri::rightmask_top[SOFT_TRI_MASK_COUNT] = {
	0x00000000, 0x00000001, 0x00000003, 0x00000007, 0x0000000f, 0x0000010f, 0x0000030f, 0x0000070f,
	0x00000f0f, 0x00010f0f, 0x00030f0f, 0x00070f0f, 0x000f0f0f, 0x010f0f0f, 0x030f0f0f, 0x070f0f0f,
};
const uint32_t SoftTri::leftmask_bottom[SOFT_TRI_MASK_COUNT] = {
	0xf0f0f0f0, 0xf0f0f0e0, 0xf0f0f0c0, 0xf0f0f080, 0xf0f0f000, 0xf0f0e000, 0xf0f0c000, 0xf0f08000,
	0xf0f00000, 0xf0e00000, 0xf0c00000, 0xf0800000, 0xf0000000, 0xe0000000, 0xc0000000, 0x80000000,
};
const uint32_t SoftTri::rightmask_bottom[SOFT_TRI_MASK_COUNT] = {
	0x00000000, 0x00000010, 0x00000030, 0x00000070, 0x000000f0, 0x000010f0, 0x000030f0, 0x000070f0,
	0x0000f0f0, 0x0010f0f0, 0x0030f0f0, 0x0070f0f0, 0x00f0f0f0, 0x10f0f0f0, 0x30f0f0f0, 0x70f0f0f0,
};
const uint32_t SoftTri::fullmask_top = 0x0f0f0f0f;
const uint32_t SoftTri::fullmask_bottom = 0xf0f0f0f0;
