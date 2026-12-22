#include <Lionhead/LHLib/ver5.0/LHSurface.h>

#include <string.h>
#include <windows.h>
#include <ddraw.h>

#include <Lionhead/LH3DLib/development/LHColor.h>
#include <Lionhead/LH3DLib/development/LHCoord.h>
#include <Lionhead/LH3DLib/development/LHRegion.h>
#include <Lionhead/LHLib/ver5.0/LHDraw.h>
#include <Lionhead/LHLib/ver5.0/LHDrawInline.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSpriteBank.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

DDBLTFX    LHSurface::BltFx;
uint16_t   LHSurface::NumSurfaces;
LHSurface* LHSurface::SurfaceList;

LHSurface::LHSurface(LHSprite* sprite, unsigned long flags)
{
	ImageType = LH_SURFACE_IMAGE_TYPE_SPRITE;
	Image = sprite;
	Width = sprite->Width;
	Height = sprite->Height;
	SpriteFlags = flags;
	HasTransparentColor = 0;
	Next = NULL;
}

LHSurface::LHSurface(LHSpriteFrame* frame, unsigned long flags)
{
	LHRegion rect;
	Image = frame;
	ImageType = LH_SURFACE_IMAGE_TYPE_SPRITE_FRAME;
	HasTransparentColor = 0;
	SpriteFlags = flags;
	Next = NULL;
	frame->GetBoundingRegion(&rect, 0, 0);
	Width = rect.end.X() - rect.start.X() + 1;
	Height = rect.end.Y() - rect.start.Y() + 1;
}

LH_RETURN LHSurface::Initialise()
{
	LH_RETURN result = InitialiseSurface();
	if (result == LH_OK)
	{
		Add();
	}
	return result;
}

LH_RETURN LHSurface::InitialiseSurface()
{
	DDSURFACEDESC2 desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwHeight = Height;
	desc.dwWidth = Width;
	desc.dwSize = sizeof(DDSURFACEDESC2);
	desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
	desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
	LHSys::GetScreen().PDirectDraw->CreateSurface(&desc, (LPDIRECTDRAWSURFACE7*)this, NULL);
	return Reset();
}

LH_RETURN LHSurface::Reset()
{
	LH_RETURN      result = LH_OK;
	DDSURFACEDESC2 desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(DDSURFACEDESC2);
	if (Surface->Lock(NULL, &desc, DDLOCK_WAIT, NULL))
	{
		result = LH_FAIL;
	}
	Pitch = desc.lPitch;
	LockedAddress = desc.lpSurface;
	PixelPitch = 8 * desc.lPitch / desc.ddpfPixelFormat.dwRGBBitCount;
	if (Surface->Unlock(NULL))
	{
		result = LH_FAIL;
	}
	Valid = result == LH_OK;
	SetTransparentColorSurface();
	if (Image)
	{
		CopyImageIn();
	}
	return result;
}

LH_RETURN LHSurface::Lock()
{
	LH_RETURN      result = LH_OK;
	DDSURFACEDESC2 desc;
	desc.dwSize = sizeof(DDSURFACEDESC2);
	if (Surface->Lock(NULL, &desc, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL))
	{
		result = LH_FAIL;
	}
	Pitch = desc.lPitch;
	LockedAddress = desc.lpSurface;
	PixelPitch = 8 * desc.lPitch / desc.ddpfPixelFormat.dwRGBBitCount;
	return result;
}

LH_RETURN LHSurface::Unlock()
{
	LH_RETURN result = LH_OK;
	if (Surface->Unlock(NULL) != 0)
	{
		result = LH_FAIL;
	}
	return result;
}

LH_RETURN LHSurface::Clear()
{
	if (!Valid)
	{
		return LH_FAIL;
	}
	LH_RETURN result = LH_OK;
	BltFx.dwSize = sizeof(DDBLTFX);
	if (Surface->Blt(NULL, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &BltFx))
	{
		result = LH_FAIL;
	}
	return result;
}

LH_RETURN LHSurface::SetTransparentColor(LHColor* color)
{
	HasTransparentColor = 1;
	TransparentColor = *color;
	return SetTransparentColorSurface();
}

LH_RETURN LHSurface::SetTransparentColorSurface()
{
	LH_RETURN result = LH_OK;
	if (!Valid)
	{
		return LH_FAIL;
	}
	if (!HasTransparentColor)
	{
		return LH_OK;
	}
	DDCOLORKEY key;
	key.dwColorSpaceLowValue = 0;
	*(LHColor*)&key.dwColorSpaceLowValue = TransparentColor;
	key.dwColorSpaceHighValue = key.dwColorSpaceLowValue;
	if (Surface->SetColorKey(DDCKEY_SRCBLT, &key))
	{
		result = LH_FAIL;
	}
	return result;
}

LH_RETURN LHSurface::CopyImageIn()
{
	LH_RETURN result = LH_OK;
	if (!Valid)
	{
		return LH_FAIL;
	}
	Clear();
	Lock();
	switch (ImageType)
	{
	case LH_SURFACE_IMAGE_TYPE_SPRITE:
		result = LHSys::GetDraw().Sprite(0, 0, (LHSprite*)Image, SpriteFlags, GetAddress(), GetPixelPitch());
		break;
	case LH_SURFACE_IMAGE_TYPE_SPRITE_FRAME: {
		LHRegion rect;
		((LHSpriteFrame*)Image)->GetBoundingRegion(&rect, 0, 0);
		long lastPart = ((LHSpriteFrame*)Image)->NoParts - 1;
		for (uint16_t i = lastPart; i >= 0; i--)
		{
			long x;
			long y;
			((LHSpriteFrame*)Image)->GetSpritePtrOffsets(&x, &y, i);
			long top = rect.start.y;
			long left = rect.start.x;
			LHSys::GetDraw().Sprite(x - left, y - top, ((LHSpriteFrame*)Image)->GetSpritePtr(i), SpriteFlags,
			                        GetAddress(), GetPixelPitch());
		}
		break;
	}
	}
	Unlock();
	return result;
}

LH_RETURN LHSurface::SetSpriteFlags(unsigned long flags)
{
	if (SpriteFlags != flags)
	{
		SpriteFlags = flags;
		return CopyImageIn();
	}
	return LH_OK;
}

LH_RETURN LHSurface::SetImage(void* image, LH_SURFACE_IMAGE_TYPE image_type)
{
	ImageType = LH_SURFACE_IMAGE_TYPE_SPRITE;
	Image = image;
	return CopyImageIn();
}

LH_RETURN LHSurface::GetScreenSurface(LHRegion* rect, LHCoord* coord, LH_SCREEN_BUFFER screen_buffer)
{
	LHRegion region = *rect;
	if (screen_buffer == LH_SCREEN_BUFFER_0x1)
	{
		region.start.Add(LHSys::GetScreen().GetMSWindowClientOffset().X(),
		                 LHSys::GetScreen().GetMSWindowClientOffset().Y());
		region.end.Add(LHSys::GetScreen().GetMSWindowClientOffset().X(),
		               LHSys::GetScreen().GetMSWindowClientOffset().Y());
	}
	return CopySurface(&region, coord,
	                   screen_buffer == LH_SCREEN_BUFFER_0x1 ? LHSys::GetScreen().PPrimarySurface
	                                                         : LHSys::GetScreen().PBackSurface,
	                   LH_COPY_DIRECTION_IN, 0);
}

LHSurface::~LHSurface()
{
	Remove();
	Surface->Release();
}

LH_RETURN LHSurface::CopySurface(LHRegion* region, LHCoord* coord, IDirectDrawSurface7* dest,
                                 LH_COPY_DIRECTION direction, int use_color_key)
{
	if (!Valid)
	{
		return LH_FAIL;
	}
	LH_RETURN result = LH_OK;
	RECT      srcRect;
	RECT      dstRect;
	if (region)
	{
		region->GetRect(&srcRect);
	}
	dstRect.left = coord->x;
	dstRect.top = coord->y;
	dstRect.right = coord->x + (region ? region->end.X() - region->start.X() + 1 : Width);
	dstRect.bottom = coord->y + (region ? region->end.Y() - region->start.Y() + 1 : Height);
	HRESULT hr;
	if (direction == LH_COPY_DIRECTION_IN)
	{
		hr = Surface->Blt(&dstRect, dest, region ? &srcRect : NULL,
		                  use_color_key ? (DDBLT_KEYSRC | DDBLT_WAIT) : DDBLT_WAIT, NULL);
	}
	else
	{
		hr = dest->Blt(&dstRect, Surface, region ? &srcRect : NULL,
		               HasTransparentColor ? (DDBLT_KEYSRC | DDBLT_WAIT) : DDBLT_WAIT, NULL);
	}
	if (hr)
	{
		result = LH_FAIL;
	}
	return result;
}

void LHSurface::Add()
{
	if (SurfaceList == NULL)
	{
		SurfaceList = this;
		++NumSurfaces;
	}
	else
	{
		LHSurface* node = SurfaceList;
		while (node->Next)
		{
			node = node->Next;
		}
		node->Next = this;
		++NumSurfaces;
	}
}

void LHSurface::Remove()
{
	if (SurfaceList == this)
	{
		SurfaceList = Next;
	}
	else
	{
		LHSurface* surface = SurfaceList;
		while (surface->Next != this)
		{
			surface = surface->Next;
		}
		surface->Next = Next;
	}
	NumSurfaces--;
}

LH_RETURN LHSurface::RestoreAll(int recreate)
{
	LHSurface* surface = SurfaceList;
	LH_RETURN  result = LH_OK;
	if (SurfaceList)
	{
		do
		{
			if (recreate)
			{
				surface->InitialiseSurface();
			}
			else
			{
				if (surface->Surface->Restore())
				{
					result = LH_FAIL;
				}
				surface->Reset();
			}
			surface = surface->Next;
		} while (surface);
	}
	return result;
}

void LHSurface::InvalidateAll()
{
	for (LHSurface* surface = SurfaceList; surface; surface = surface->Next)
	{
		surface->Valid = 0;
	}
}
