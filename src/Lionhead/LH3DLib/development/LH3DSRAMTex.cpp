#include "LH3DTexture.h"

#include <ddraw.h>  /* For DDSURFACEDESC2, DDLOCK_*, DD_FALSE */
#include <stdio.h>  /* For sprintf */
#include <stdlib.h> /* For free */
#include <string.h> /* For memset, memcpy */

#include "LH3DMem.h"  /* For struct LH3DMem */
#include "LH3DMesh.h" /* For g_b_from_l3d */
#include "LH3DTech.h" /* For Report3D */
#include "LHTGA.h"    /* For struct LHTGA */

#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHSaveData */

#define LH3D_SRAM_TEX_SIZE          0x100
#define LH3D_SRAM_TEX_HALF_SIZE     0x80
#define LH3D_SRAM_TEX_BYTES         (LH3D_SRAM_TEX_SIZE * LH3D_SRAM_TEX_SIZE * sizeof(uint16_t))
#define LH3D_SRAM_TEX_LOCK_WRITE    (DDLOCK_WAIT | DDLOCK_WRITEONLY | DDLOCK_NOSYSLOCK)
#define LH3D_SRAM_TEX_LOCK_READ     (DDLOCK_WAIT | DDLOCK_READONLY | DDLOCK_NOSYSLOCK)
#define LH3D_SRAM_TEX_SURFACE_PITCH (LH3D_SRAM_TEX_SIZE * sizeof(uint16_t))

#define LH3D_SRAM_TEX_AVERAGE(a, b, c, d, mask)                                                                        \
	(((((a) & (mask)) + ((b) & (mask)) + ((c) & (mask)) + ((d) & (mask))) / 4) & (mask))
#define LH3D_SRAM_TEX_AVERAGE_555(a, b, c, d)                                                                          \
	(0x8000 | LH3D_SRAM_TEX_AVERAGE(a, b, c, d, 0x7c00) | LH3D_SRAM_TEX_AVERAGE(a, b, c, d, 0x3e0) |                   \
	 LH3D_SRAM_TEX_AVERAGE(a, b, c, d, 0x1f))
#define LH3D_SRAM_TEX_AVERAGE_565(a, b, c, d)                                                                          \
	(LH3D_SRAM_TEX_AVERAGE(a, b, c, d, 0xf800) | LH3D_SRAM_TEX_AVERAGE(a, b, c, d, 0x7e0) |                            \
	 LH3D_SRAM_TEX_AVERAGE(a, b, c, d, 0x1f))
#define LH3D_SRAM_TEX_AVERAGE_4444(a, b, c, d)                                                                         \
	(LH3D_SRAM_TEX_AVERAGE(a, b, c, d, 0xf000) | LH3D_SRAM_TEX_AVERAGE(a, b, c, d, 0xf00) |                            \
	 LH3D_SRAM_TEX_AVERAGE(a, b, c, d, 0xf0) | LH3D_SRAM_TEX_AVERAGE(a, b, c, d, 0xf))

#define LH3D_SRAM_TEX_BLEND(from, to, inverse, amount, mask)                                                           \
	(((((from) & (mask)) * (inverse) + ((to) & (mask)) * (amount)) / 255) & (mask))
#define LH3D_SRAM_TEX_BLEND_4444(from, to, inverse, amount)                                                            \
	(LH3D_SRAM_TEX_BLEND(from, to, inverse, amount, 0xf000) | LH3D_SRAM_TEX_BLEND(from, to, inverse, amount, 0xf00) |  \
	 LH3D_SRAM_TEX_BLEND(from, to, inverse, amount, 0xf0) | LH3D_SRAM_TEX_BLEND(from, to, inverse, amount, 0xf))

bool32_t     LH3DSRAMTex::g_b_open = false;
int          LH3DSRAMTex::g_count = 0;
LH3DSRAMTex* LH3DSRAMTex::g_first = NULL;
bool32_t     LH3DSRAMTex::g_allocation_fail = false;
// BW1W120 00fa51f0 BW1M119 012d37b4 (LHCombined Release)
int g_nb_copy_in_vram = 0;
// BW1W120 00fa51f4 BW1M119 012d37b0 (LHCombined Release)
int caca_static_lock256 = 0;

bool32_t LH3DSRAMTex::Open()
{
	if (g_b_open)
	{
		Report3D("LH3DSRAMTex::Open already open!\n");
		return false;
	}
	g_b_open = true;
	g_count = 0;
	g_first = NULL;
	g_allocation_fail = false;
	return true;
}

bool32_t LH3DSRAMTex::Close()
{
	if (!g_b_open)
	{
		Report3D("LH3DSRAMTex::Close not open!\n");
		return false;
	}
	if (g_count != 0 || g_first != NULL)
	{
		ReleaseAll();
	}
	g_b_open = false;
	return true;
}

inline bool32_t LH3DSRAMTex::IsStatic()
{
	if (Texture != NULL)
	{
		return Texture->IsStatic();
	}
	return false;
}

LH3DSRAMTex* LH3DSRAMTex::GetElderOrFree()
{
	LH3DSRAMTex* elder = g_first;
	LH3DSRAMTex* sram = g_first;
	while (sram != NULL)
	{
		if (sram->Texture == NULL)
		{
			elder = sram;
			sram = NULL;
		}
		else
		{
			if (!sram->IsStatic() && sram->GetTexture()->VRAMTex != NULL)
			{
				return sram;
			}
			if (sram->Texture->LastUsedTime < elder->Texture->LastUsedTime)
			{
				if (!sram->IsStatic())
				{
					elder = sram;
				}
				else
				{
					Report3D("can't delete this static sram.\n");
				}
			}
			sram = sram->Next;
		}
	}
	if (elder != NULL)
	{
		if (elder->IsStatic())
		{
			Report3D("######## GetElderOrFree: give a static texture.\n");
		}
	}
	else
	{
		Report3D("######## GetElderOrFree: return NULL.\n");
	}
	return elder;
}

LH3DSRAMTex* LH3DSRAMTex::Create(LH3DTexture* texture)
{
	LH3DSRAMTex* sram = new LH3DSRAMTex(texture);
	if (sram == NULL)
	{
		return g_first;
	}
	sram->Texture = texture;
	return sram;
}

LH3DSRAMTex::LH3DSRAMTex(LH3DTexture* texture)
{
	Format = texture->GetFormat();
	int size = Format.GetHeight() * Format.GetWidth() * sizeof(uint16_t);
	SoftSurface = NULL;
	Buffer = NULL;
	Texture = NULL;
	Next = g_first;
	g_first = this;
	g_count++;
	SoftSurface = (uint16_t*)LH3DMem::Alloc(size);
	if (SoftSurface == NULL)
	{
		Report3D("Create SRAM Surface FAILED %d\n", g_count);
		g_allocation_fail = true;
	}
}

LH3DSRAMTex::~LH3DSRAMTex()
{
	LH3DSRAMTex* prev = NULL;
	LH3DSRAMTex* sram = g_first;
	while (sram != this)
	{
		prev = sram;
		sram = sram->Next;
	}
	if (prev != NULL)
	{
		prev->Next = Next;
	}
	else
	{
		g_first = Next;
	}
	Next = NULL;
	g_count--;
	if (SoftSurface != NULL)
	{
		LH3DMem::Free(SoftSurface);
		SoftSurface = NULL;
	}
	if (Texture != NULL)
	{
		Texture->YouLostYourSRAM();
		Texture = NULL;
	}
}

void LH3DSRAMTex::ReleaseAll()
{
	Report3D("LH3DSRAMTex::ReleaseAll %d\n", g_count);
	while (g_first != NULL)
	{
		g_first->Release();
	}
}

void __fastcall LH3DSRAMTex::LoadInSRAM(IDirectDrawSurface7* surface) {}

void __fastcall LH3DSRAMTex::CopyInVRAM(IDirectDrawSurface7* surface)
{
	DDSURFACEDESC2 desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	GLock(surface, NULL, &desc, LH3D_SRAM_TEX_LOCK_WRITE, NULL);
	uint8_t*  dest = (uint8_t*)desc.lpSurface;
	uint16_t* source = SoftSurface;
	if (dest != NULL && source != NULL)
	{
		int height = Format.GetHeight();
		int width = Format.GetWidth();
		if (desc.lPitch == LH3D_SRAM_TEX_SURFACE_PITCH && width == LH3D_SRAM_TEX_HALF_SIZE)
		{
			uint16_t* out = (uint16_t*)desc.lpSurface;
			uint16_t* pixels = SoftSurface;
			for (int y = 0; y < LH3D_SRAM_TEX_SIZE; y++)
			{
				for (int x = 0; x < LH3D_SRAM_TEX_SIZE; x++)
				{
					out[desc.lPitch / (long)sizeof(uint16_t) * y + x] = pixels[y / 2 * LH3D_SRAM_TEX_HALF_SIZE + x / 2];
				}
			}
		}
		else
		{
			width = Format.GetWidth() * sizeof(uint16_t);
			for (; height > 0; height--)
			{
				memcpy(dest, source, width);
				dest += desc.lPitch;
				source = (uint16_t*)((uint8_t*)source + width);
			}
		}
		surface->Unlock(NULL);
		g_nb_copy_in_vram++;
	}
	else
	{
		surface->Unlock(NULL);
	}
}

void LH3DSRAMTex::Release()
{
	if (Texture != NULL)
	{
		Report3D("LH3DSRAMTex::Release contains a LH3DTexture.\n");
	}
	delete this;
}

void __fastcall LH3DSRAMTex::Blend(unsigned long blend, LH3DSRAMTex* from, LH3DSRAMTex* to)
{
	uint16_t* dest = GetSoftSurface();
	uint16_t* fromPixel = from->GetSoftSurface();
	uint16_t* toPixel = to->GetSoftSurface();
	if (blend > 255)
	{
		blend = 255;
	}
	unsigned long inverse = 255 - blend;
	int           width = Format.GetWidth();
	int           count = Format.GetWidth() * width;
	for (; count > 0; count--)
	{
		uint16_t fromValue = *fromPixel;
		uint16_t toValue = *toPixel;
		*dest = LH3D_SRAM_TEX_BLEND_4444(fromValue, toValue, inverse, blend);
		dest++;
		fromPixel++;
		toPixel++;
	}
}

void __fastcall LH3DSRAMTex::OrganicBlend(LH3DSRAMTex* from, LH3DSRAMTex* to, float blend)
{
	uint16_t*     dest = GetSoftSurface();
	uint16_t*     fromPixel = from->GetSoftSurface();
	uint16_t*     toPixel = to->GetSoftSurface();
	unsigned long amount = (unsigned long)(blend * 255.0f);
	if (amount > 255)
	{
		amount = 255;
	}
	unsigned long inverse = 255 - amount;
	int           width = Format.GetWidth();
	int           count = Format.GetWidth() * width;
	for (; count > 0; count--)
	{
		uint16_t fromValue = *fromPixel;
		uint16_t toValue = *toPixel;
		*dest = LH3D_SRAM_TEX_BLEND_4444(fromValue, toValue, inverse, amount);
		dest++;
		fromPixel++;
		toPixel++;
	}
}

uint16_t* LH3DSRAMTex::GetSoftSurface()
{
	return SoftSurface;
}

uint16_t* LH3DSRAMTex::Lock256x256(bool32_t discard)
{
	if (Format.GetWidth() == LH3D_SRAM_TEX_SIZE)
	{
		return GetSoftSurface();
	}
	caca_static_lock256++;
	if (Buffer != NULL)
	{
		LH3DMem::Free(Buffer);
		Buffer = NULL;
	}
	Buffer = (uint16_t*)LH3DMem::Alloc(LH3D_SRAM_TEX_BYTES);
	if (!discard)
	{
		CopyInto(Buffer, LH3D_SRAM_TEX_SIZE, LH3D_SRAM_TEX_SIZE);
	}
	return Buffer;
}

void LH3DSRAMTex::UnlockLock256x256()
{
	if (Format.GetWidth() != LH3D_SRAM_TEX_SIZE && Buffer != NULL)
	{
		Copy(Buffer, LH3D_SRAM_TEX_SIZE, LH3D_SRAM_TEX_SIZE);
		LH3DMem::Free(Buffer);
		Buffer = NULL;
	}
}

void LH3DSRAMTex::Copy(uint16_t* source, long width, long pitch)
{
	int       sramWidth = Format.GetWidth();
	int       sramHeight = Format.GetHeight();
	uint16_t* dest = GetSoftSurface();
	if (width == sramWidth)
	{
		for (int y = 0; y < sramHeight; y++)
		{
			memcpy(dest, source, sramWidth * sizeof(uint16_t));
			dest += pitch * 2;
			source += pitch * 2;
		}
		return;
	}
	if (sramWidth != LH3D_SRAM_TEX_HALF_SIZE || width != LH3D_SRAM_TEX_SIZE)
	{
		return;
	}
	if (Format.Type == LH3D_TEXTURE_FORMAT_555)
	{
		if (LH3DTexture::g_b_use_565)
		{
			if (g_b_from_l3d)
			{
				for (int y = 0; y < sramHeight; y++)
				{
					for (int x = 0; x < sramWidth; x++)
					{
						int      sourceIndex = y * 2 * pitch + x * 2;
						int      destIndex = y * sramWidth + x;
						uint32_t topLeft = source[sourceIndex];
						uint32_t topRight = source[sourceIndex + 1];
						uint32_t bottomLeft = source[sourceIndex + pitch];
						uint32_t bottomRight = source[sourceIndex + pitch + 1];
						uint16_t pixel = LH3D_SRAM_TEX_AVERAGE_555(topLeft, topRight, bottomLeft, bottomRight);
						dest[destIndex] = pixel;
					}
				}
			}
			else
			{
				for (int y = 0; y < sramHeight; y++)
				{
					for (int x = 0; x < sramWidth; x++)
					{
						int      sourceIndex = y * 2 * pitch + x * 2;
						int      destIndex = y * sramWidth + x;
						uint32_t topLeft = source[sourceIndex];
						uint32_t topRight = source[sourceIndex + 1];
						uint32_t bottomLeft = source[sourceIndex + pitch];
						uint32_t bottomRight = source[sourceIndex + pitch + 1];
						uint16_t pixel = LH3D_SRAM_TEX_AVERAGE_565(topLeft, topRight, bottomLeft, bottomRight);
						dest[destIndex] = pixel;
					}
				}
			}
		}
		else
		{
			for (int y = 0; y < sramHeight; y++)
			{
				for (int x = 0; x < sramWidth; x++)
				{
					int      sourceIndex = y * 2 * pitch + x * 2;
					int      destIndex = y * sramWidth + x;
					uint32_t topLeft = source[sourceIndex];
					uint32_t topRight = source[sourceIndex + 1];
					uint32_t bottomLeft = source[sourceIndex + pitch];
					uint32_t bottomRight = source[sourceIndex + pitch + 1];
					uint16_t pixel = LH3D_SRAM_TEX_AVERAGE_555(topLeft, topRight, bottomLeft, bottomRight);
					dest[destIndex] = pixel;
				}
			}
		}
	}
	else
	{
		for (int y = 0; y < sramHeight; y++)
		{
			for (int x = 0; x < sramWidth; x++)
			{
				int      sourceIndex = y * 2 * pitch + x * 2;
				int      destIndex = y * sramWidth + x;
				uint32_t topLeft = source[sourceIndex];
				uint32_t topRight = source[sourceIndex + 1];
				uint32_t bottomLeft = source[sourceIndex + pitch];
				uint32_t bottomRight = source[sourceIndex + pitch + 1];
				uint16_t pixel = LH3D_SRAM_TEX_AVERAGE_4444(topLeft, topRight, bottomLeft, bottomRight);
				dest[destIndex] = pixel;
			}
		}
	}
}

void LH3DSRAMTex::Copy(IDirectDrawSurface7* surface)
{
	DDSURFACEDESC2 desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	GLock(surface, NULL, &desc, LH3D_SRAM_TEX_LOCK_READ, NULL);
	if (desc.lpSurface != NULL)
	{
		Copy((uint16_t*)desc.lpSurface, desc.dwWidth, desc.lPitch / (long)sizeof(uint16_t));
	}
	surface->Unlock(NULL);
}

void LH3DSRAMTex::CopyInto(uint16_t* dest, long width, long pitch)
{
	int       sramWidth = Format.GetWidth();
	int       sramHeight = Format.GetHeight();
	uint16_t* source = GetSoftSurface();
	if (sramWidth != LH3D_SRAM_TEX_HALF_SIZE || sramHeight != LH3D_SRAM_TEX_HALF_SIZE || width != LH3D_SRAM_TEX_SIZE)
	{
		return;
	}
	for (int y = 0; y < LH3D_SRAM_TEX_SIZE; y++)
	{
		for (int x = 0; x < LH3D_SRAM_TEX_SIZE; x++)
		{
			dest[y * pitch + x] = source[y / 2 * sramWidth + x / 2];
		}
	}
}

void LH3DSRAMTex::SaveAllToTGA()
{
	int index = 0;
	for (LH3DSRAMTex* sram = g_first; sram != NULL; sram = sram->Next)
	{
		char   path[0x20];
		LHTGA* tga = LHTGA::GetTGA(sram->SoftSurface, sram->Format.GetWidth(), sram->Format.GetHeight(),
		                           LHTGA_FORMAT_ARGB4444, true);
		if (index > 99)
		{
			sprintf(path, "c:\\tmp\\%d.tga", index);
		}
		else if (index > 9)
		{
			sprintf(path, "c:\\tmp\\0%d.tga", index);
		}
		else
		{
			sprintf(path, "c:\\tmp\\00%d.tga", index);
		}
		LHSaveData(path, tga, LHTGA::GetSize(tga->Width, tga->Height), NULL);
		index++;
		free(tga);
	}
}

HRESULT GLock(IDirectDrawSurface7* surface, RECT* rect, DDSURFACEDESC2* desc, unsigned long flags, HANDLE event)
{
	if (surface == NULL)
	{
		return DD_FALSE;
	}
	if (surface->IsLost())
	{
		surface->Restore();
	}
	return surface->Lock(rect, desc, flags, event);
}
