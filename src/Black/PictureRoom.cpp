#include "PictureRoom.h"

#include <string.h> /* For memset */

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h>        /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For operator new(size_t, const char*, uint32_t) */

#include "alexmfc.h"             /* For NeedsBiggerText */
#include "ChallengeRoomCamera.h" /* For class ChallengeRoomCamera */
#include "Temple.h"              /* For struct Temple */

uint32_t      PictureRoomBase::HiResPictureIndex = PICTURE_ROOM_NO_HI_RES_PICTURE;
bool32_t      PictureRoomBase::HiResPictureShown;
LH3DMaterial* PictureRoomBase::HiResPictureMaterial;
LH3DTexture*  PictureRoomBase::HiResPictureTexture;
LH3DTexture*  PictureRoomBase::LoResPictureTextures[PICTURE_ROOM_LO_RES_PICTURE_COUNT];
LH3DMaterial* PictureRoomBase::LoResPictureMaterials[PICTURE_ROOM_LO_RES_PICTURE_COUNT];
int           GetScrollTextSize()
{
	return NeedsBiggerText() ? PICTURE_ROOM_SCROLL_TEXT_SIZE_LARGE_GLYPHS : PICTURE_ROOM_SCROLL_TEXT_SIZE_NORMAL;
}

PictureRoomBase::PictureRoomBase(const char* name) : TempleRoom(name)
{
	ClearHiResPicture();
	DomeMesh = NULL;
	DomeObject = NULL;
	ExtraMesh = NULL;
	ExtraObject = NULL;
	FloorMeshName = NULL;
	CameraZoomMin = 9.0f;
	CameraZoomMax = 80.0f;
	CameraPoints[0].Set(0.0f, -7.0f, 8.0f);
	CameraPoints[2].Set(0.0f, 6.0f, -4.0f);
	CameraPoints[1].Set(0.0f, 7.0f, 10.0f);
	CameraPoints[3].Set(0.0f, -6.0f, -4.0f);
	CameraFlag = 0;
}

bool32_t PictureRoomBase::IsAvailable()
{
	return true;
}

PictureRoomBase::~PictureRoomBase() {}

void PictureRoomBase::Draw()
{
	if (FloorMeshName != NULL)
	{
		if (LH3DLevelOfDetail::g_citadellod.Reflections && LH3DLevelOfDetail::g_citadellod.Lightmaps)
		{
			inner_room->Draw(true, ControlDrawData, NumControls);
			DrawAdditional(true);
			inner_room->DrawGlow(true);
			inner_room->DrawFloor(PICTURE_ROOM_FLOOR_REFLECTION_ALPHA);
		}
		else
		{
			inner_room->DrawFloor(PICTURE_ROOM_FLOOR_ALPHA);
		}
	}
	DomeObject->SetNeedClipping(true);
	DomeObject->SetColorSpecular(Temple::CitadelColour.GetColor(), Temple::CitadelSpecular.GetColor());
	DomeObject->Draw();
	if (ExtraObject != NULL)
	{
		ExtraObject->SetNeedClipping(true);
		ExtraObject->SetColorSpecular(Temple::CitadelColour.GetColor(), Temple::CitadelSpecular.GetColor());
		ExtraObject->Draw();
	}
	TempleRoom::Draw();
}

void PictureRoomBase::CloseEngine()
{
	if (EngineInitialised)
	{
		TempleRoom::CloseEngine();
		if (DomeMesh != NULL)
		{
			DomeMesh->Release();
		}
		if (DomeObject != NULL)
		{
			DomeObject->Release();
		}
		if (ExtraMesh != NULL)
		{
			ExtraMesh->Release();
		}
		if (ExtraObject != NULL)
		{
			ExtraObject->Release();
		}
	}
}

void PictureRoomBase::InitEngine()
{
	TempleRoom::InitEngine(MeshName, FloorMeshName, LightsName, CameraName);
	inner_room->Position = RoomPosition;
	inner_room->Radius = PICTURE_ROOM_RADIUS;
	DomeMesh = LH3DMesh::CreateFromHD(DomeMeshName, false);
	DomeObject = LH3DObject::Create(LH3DObject::STATIC);
	DomeObject->SetMesh(DomeMesh, NULL, NULL);
	DomeObject->SetDynamicLighting(true);
	DomeObject->SetPosition(LHPoint(0.0f, 0.0f, 0.0f), 0.0f, 1.0f);
	DomeObject->EnvMap = LH3DObject::ENV_MAP_TYPE_DEFAULT;
	if (ExtraMeshName != NULL)
	{
		ExtraMesh = LH3DMesh::CreateFromHD(ExtraMeshName, false);
		ExtraObject = LH3DObject::Create(LH3DObject::STATIC);
		ExtraObject->SetMesh(ExtraMesh, NULL, NULL);
		ExtraObject->SetDynamicLighting(true);
		ExtraObject->SetPosition(LHPoint(0.0f, 0.0f, 0.0f), 0.0f, 1.0f);
		ExtraObject->EnvMap = LH3DObject::ENV_MAP_TYPE_DEFAULT;
	}
	else
	{
		ExtraMesh = NULL;
		ExtraObject = NULL;
	}
	camera->Close();
	delete camera;
	ChallengeRoomCamera* pictureCamera = NEW(165) ChallengeRoomCamera;
	camera = pictureCamera;
	camera->Init(CameraName);
	((ChallengeRoomCamera*)camera)->RoomType = RoomType;
	((ChallengeRoomCamera*)camera)->ZoomMin = CameraZoomMin;
	((ChallengeRoomCamera*)camera)->ZoomMax = CameraZoomMax;
	((ChallengeRoomCamera*)camera)->Points[0] = CameraPoints[0];
	((ChallengeRoomCamera*)camera)->Points[1] = CameraPoints[1];
	((ChallengeRoomCamera*)camera)->Points[2] = CameraPoints[2];
	((ChallengeRoomCamera*)camera)->Points[3] = CameraPoints[3];
	((ChallengeRoomCamera*)camera)->Flag = CameraFlag;
	DestroyHiResPicture();
	HiResPictureIndex = PICTURE_ROOM_NO_HI_RES_PICTURE;
}

void PictureRoomBase::Update()
{
	TempleRoom::Update();
}

bool32_t PictureRoomBase::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	TempleRoom::UpdateMouse(coord, message);
	return true;
}

bool32_t PictureRoomBase::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return TempleRoom::UpdateKeyboard(key, modifiers);
}

void PictureRoomBase::DestroyHiResPicture()
{
	if (HiResPictureTexture != NULL)
	{
		HiResPictureTexture->Release();
		HiResPictureTexture = NULL;
	}
	if (HiResPictureMaterial != NULL)
	{
		HiResPictureMaterial->texture = NULL;
		HiResPictureMaterial = NULL;
	}
}

void PictureRoomBase::ClearHiResPicture()
{
	HiResPictureTexture = NULL;
	HiResPictureMaterial = NULL;
	memset(LoResPictureTextures, 0, sizeof(LoResPictureTextures));
	memset(LoResPictureMaterials, 0, sizeof(LoResPictureMaterials));
	HiResPictureIndex = PICTURE_ROOM_NO_HI_RES_PICTURE;
	HiResPictureShown = false;
}
