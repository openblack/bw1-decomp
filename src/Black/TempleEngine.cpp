#include <stddef.h> /* For NULL */
#include <stdint.h>

#include "InnerCamera.h"
#include "MiniMap.h"
#include "Temple.h"
#include "TempleRoom.h"

#include <Lionhead/LH3DLib/development/LH3DColor.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LH3DLib/development/LH3DCamera.h>
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DStaticObject.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

void InnerRoom::DrawFloor(int alpha)
{
	if (FloorObject == NULL)
	{
		return;
	}
	FloorObject->SetNeedClipping(true);
	FloorObject->SetColorSpecular((Temple::CitadelColour.GetColor() & LH3D_COLOR_RGB_MASK) + (alpha << 24),
	                              Temple::CitadelSpecular.GetColor());
	FloorObject->SetDrawWithGlobalAlpha(true);
	static_cast<LH3DStaticObject*>(FloorObject)
		->DrawLightMap(
			NULL, 0, LH3DLevelOfDetail::g_citadellod.Lightmaps ? LH3D_2ND_TEX_MODE_MODULATE_2X : LH3D_2ND_TEX_MODE_OFF,
			LH3D_2ND_TEX_MODE_MODULATE, false, false);
}

void InnerCamera::PreDraw()
{
	LH3DTech::ChangeFov(HALF_PI_F);
	LH3DTech::SetNearClipping(INNER_CAMERA_NEAR_CLIP);
	CurrentFoc = ZoomerFoc.GetCurrentValue();
	current_pos = ZoomerPos.GetCurrentValue();
	LH3DTech::UpdateCamera(current_pos, CurrentFoc);
}

void InnerCamera::ReloadCamera(char* file_name)
{
	if (file_name == NULL)
	{
		file_name = filename;
	}
	if (*file_name == '\0')
	{
		return;
	}
	if (lh3dcamera != NULL)
	{
		lh3dcamera->Release();
	}
	lh3dcamera = NULL;
	uint32_t length;
	LHFileLength(file_name, &length);
	void* data = LH3DMem::Alloc(length);
	LHLoadData(file_name, data, length, NULL);
	lh3dcamera = LH3DCamera::Create(data);
	LH3DMem::Free(data);
}

void InnerCamera::Close()
{
	if (lh3dcamera != NULL)
	{
		lh3dcamera->Release();
	}
	lh3dcamera = NULL;
}

InnerCamera::~InnerCamera()
{
	Close();
}

void MiniMap::Close()
{
	Material->Release();
	Texture->Release();
}

void MiniMap::CalcPoint(LHPoint& point, float* land_x, float* land_z)
{
	float z = (OffsetZ * Scale + point.z) / Scale * MINI_MAP_METRES_PER_CELL;
	if (land_x != NULL)
	{
		*land_x = (OffsetX * Scale + point.x) / Scale * MINI_MAP_METRES_PER_CELL;
	}
	if (land_z != NULL)
	{
		*land_z = z;
	}
}
