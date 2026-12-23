#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t */
#include <math.h>   /* For cos */
#include <string.h> /* For memset */

#include <chlasm/LHSample.h> /* For enum LH_SAMPLE */

#include <Lionhead/LH3DLib/development/Glow.h>              /* For class GlowManager, class VolLightManager */
#include <Lionhead/LH3DLib/development/LH3DCamera.h>        /* For struct LH3DCamera */
#include <Lionhead/LH3DLib/development/LH3DColor.h>         /* For LH3D_COLOR_RGB_MASK */
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For PI_F, TWO_PI, HALF_PI_F */
#include <Lionhead/LH3DLib/development/LH3DMem.h>           /* For struct LH3DMem */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h>        /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For struct LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DStaticObject.h>  /* For class LH3DStaticObject */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>                /* For LHFileLength, LHLoadData */

#include "Audio.h"       /* For class GAudio */
#include "Global.h"      /* For struct GGlobal */
#include "InnerCamera.h" /* For struct InnerCamera */
#include "MiniMap.h"     /* For class MiniMap */
#include "Temple.h"      /* For struct Temple */
#include "TempleRoom.h"  /* For struct InnerRoom */

#define INNER_CAMERA_HIT_NEAR_DISTANCE  16.0f
#define INNER_CAMERA_DOOR_MIN_HEIGHT    7.0f
#define INNER_CAMERA_DOOR_MAX_HEIGHT    23.0f
#define INNER_CAMERA_DOOR_ANGLE_OFFSET  (TWO_PI + INNER_CAMERA_DOOR_CENTRE / 2)
#define INNER_CAMERA_DOOR_SLOT_ANGLE    (PI_F / 4)
#define INNER_CAMERA_DOOR_CENTRE        0.35f
#define INNER_CAMERA_DOOR_WIDE_MARGIN   0.1f
#define INNER_CAMERA_DOOR_NARROW_MARGIN 0.13f
#define INNER_CAMERA_DOOR_SLOTS         8

#define INNER_ROOM_DOOR_OPEN_ANGLE    (PI_F * 2 / 9)
#define INNER_ROOM_DOOR_END_POSITION  2.0f
#define INNER_ROOM_DOOR_FAST_SPEED    2.0f
#define INNER_ROOM_DOOR_OPEN_POSITION 1.0f
#define INNER_ROOM_DOOR_REOPEN_MARGIN 0.01f
#define INNER_ROOM_NUM_DOOR_MATRICES  32
#define INNER_ROOM_DEFAULT_RADIUS     45.0f

#define MINI_MAP_TEXTURE_FLAGS   0x44
#define MINI_MAP_TEXTURE_ID      0xffffffff
#define MINI_MAP_FULL_VISIBILITY 0xff

inline void PlayDoorSound(unsigned long sample)
{
	GGlobal::Global.audio->PlaySoundEffect(NULL, sample, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
	                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
}

inline void MirrorObject(LH3DObject* object)
{
	object->matrix.PreScale(1.0f, -1.0f, 1.0f);
}

int InnerRoom::CurrentDoor = -1;

void InnerRoom::UpdateDoorState(float delta_time)
{
	if (CurrentDoor >= 0)
	{
		if (Temple::DoorPosition < INNER_ROOM_DOOR_OPEN_POSITION)
		{
			bool wasClosed = Temple::DoorPosition <= 0.0f;
			Temple::DoorPosition += Temple::DoorSpeed * delta_time;
			bool isClosed = Temple::DoorPosition <= 0.0f;
			if (wasClosed != isClosed && wasClosed)
			{
				PlayDoorSound(LH_SAMPLE_G_CITADELDOOROPEN_01);
			}
			if (Temple::DoorPosition > INNER_ROOM_DOOR_OPEN_POSITION)
			{
				Temple::DoorPosition = INNER_ROOM_DOOR_OPEN_POSITION;
			}
		}
		else if (Temple::DoorPosition > INNER_ROOM_DOOR_OPEN_POSITION)
		{
			Temple::DoorPosition += Temple::DoorSpeed * delta_time;
			if (Temple::DoorPosition > INNER_ROOM_DOOR_END_POSITION)
			{
				Temple::DoorPosition = 0.0f;
				CurrentDoor = -1;
			}
		}
	}
	else
	{
		Temple::DoorPosition = 0.0f;
	}
	SetDoorMatrices();
}

void InnerRoom::SetDoorMatrices()
{
	float angle = 0.0f;
	if (Temple::DoorPosition > 0.0f && Temple::DoorPosition < INNER_ROOM_DOOR_END_POSITION)
	{
		angle = (float)((1.0 - cos(Temple::DoorPosition * PI_F)) * INNER_ROOM_DOOR_OPEN_ANGLE);
	}
	for (int i = 0; i < INNER_ROOM_NUM_DOOR_MATRICES; i++)
	{
		if (i == CurrentDoor)
		{
			LH3DMesh::g_my_list_matrix[i].SetRotationY(-angle);
		}
		else if (i == CurrentDoor + 1)
		{
			LH3DMesh::g_my_list_matrix[i].SetRotationY(angle);
		}
		else
		{
			LH3DMesh::g_my_list_matrix[i].SetIdentity();
		}
	}
}

void InnerRoom::OpenDoor(int door, float position, float speed)
{
	Temple::DoorSpeed = speed;
	if (Temple::DoorPosition <= INNER_ROOM_DOOR_OPEN_POSITION && CurrentDoor == door)
	{
		return;
	}
	Temple::DoorPosition = position;
	if (door >= 0)
	{
		CurrentDoor = door;
	}
}

void InnerRoom::FastCloseDoor()
{
	if (CurrentDoor >= 0)
	{
		PlayDoorSound(LH_SAMPLE_G_CITADELDOORCLOSE_02);
		Temple::DoorPosition = INNER_ROOM_DOOR_END_POSITION;
		Temple::DoorSpeed = INNER_ROOM_DOOR_FAST_SPEED;
	}
}

InnerRoom::InnerRoom()
{
	Position = LHPoint(0.0f, 0.0f, 0.0f);
	HasFloor = true;
	Radius = INNER_ROOM_DEFAULT_RADIUS;
	Mesh = FloorMesh = NULL;
	Object = FloorObject = NULL;
	Glow = NULL;
	VolLights = NULL;
}

int InnerRoom::Draw(bool reflection, SubMeshDrawData* sub_mesh_data, int num_sub_meshes)
{
	int result = -1;
	if (FloorObject != NULL && reflection)
	{
		MirrorObject(Object);
		Object->SetNeedClipping(true);
		static_cast<LH3DStaticObject*>(Object)->DrawLightMap(
			sub_mesh_data, num_sub_meshes,
			LH3DLevelOfDetail::g_citadellod.Lightmaps ? LH3D_2ND_TEX_MODE_MODULATE_2X : LH3D_2ND_TEX_MODE_OFF,
			LH3D_2ND_TEX_MODE_MODULATE, true, false);
		Object->SetColorSpecular(Temple::CitadelColour.GetColor(), Temple::CitadelSpecular.GetColor());
		MirrorObject(Object);
	}
	if (!reflection)
	{
		Object->SetNeedClipping(true);
		Object->SetColorSpecular(Temple::CitadelColour.GetColor(), Temple::CitadelSpecular.GetColor());
		result = static_cast<LH3DStaticObject*>(Object)->DrawLightMap(
			sub_mesh_data, num_sub_meshes,
			LH3DLevelOfDetail::g_citadellod.Lightmaps ? LH3D_2ND_TEX_MODE_MODULATE_2X : LH3D_2ND_TEX_MODE_OFF,
			LH3D_2ND_TEX_MODE_MODULATE, false, true);
	}
	return result;
}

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

void InnerRoom::DrawGlow(bool reflection)
{
	if (!LH3DLevelOfDetail::g_citadellod.Glows)
	{
		return;
	}
	if (FloorObject != NULL && reflection)
	{
		MirrorObject(Object);
		Glow->Draw(Object, 1.0f, false);
		MirrorObject(Object);
	}
	if (!reflection && LH3DLevelOfDetail::g_citadellod.VolumeLight)
	{
		Glow->Draw(Object, 1.0f, true);
		VolLights->Draw();
	}
}

void InnerCamera::TriggerIntro(bool snap, Zoomer3d* position, Zoomer3d* focus)
{
	State = INNER_CAMERA_STATE_INTRO;
	StateTime = 0.0f;
	IntroTime = 0.0f;
	if (snap)
	{
		BlendFromIntroStart = true;
		IntroStartPosition.SetPosition(LHPoint(LH3DTech::g_camera.pos));
		IntroStartFocus.SetPosition(LHPoint(LH3DTech::g_camera.foc));
		if (position != NULL)
		{
			IntroStartPosition = *position;
			ZoomerPos = *position;
		}
		if (focus != NULL)
		{
			IntroStartFocus = *focus;
			ZoomerFoc = *focus;
		}
	}
}

void InnerCamera::PreDraw()
{
	LH3DTech::ChangeFov(HALF_PI_F);
	LH3DTech::SetNearClipping(INNER_CAMERA_NEAR_CLIP);
	CurrentFoc = ZoomerFoc.GetCurrentValue();
	current_pos = ZoomerPos.GetCurrentValue();
	LH3DTech::UpdateCamera(current_pos, CurrentFoc);
}

uint32_t InnerCamera::CalcDoorHit(InnerRoom* room, LHCoord coord, float radius, bool wide_door)
{
	LHPoint savedPosition = room->Position;
	float   savedRadius = room->Radius;
	room->Position = LHPoint(0.0f, 0.0f, 0.0f);
	room->Radius = radius;
	int   door = -1;
	float margin = wide_door ? INNER_CAMERA_DOOR_WIDE_MARGIN : INNER_CAMERA_DOOR_NARROW_MARGIN;
	if (State == INNER_CAMERA_STATE_FREE)
	{
		InnerRoom::FastCloseDoor();
	}
	float   hitDistance;
	float   hitAngle;
	float   hitHeight;
	bool    onFloor;
	LHPoint hitPoint;
	if (RayCast(coord.x, coord.y, room, &hitDistance, &hitAngle, &hitHeight, &onFloor, &hitPoint) &&
	    hitDistance > INNER_CAMERA_HIT_NEAR_DISTANCE && !onFloor && hitHeight > INNER_CAMERA_DOOR_MIN_HEIGHT &&
	    hitHeight < INNER_CAMERA_DOOR_MAX_HEIGHT)
	{
		float slotAngle = hitAngle + INNER_CAMERA_DOOR_ANGLE_OFFSET;
		for (door = 0; slotAngle > INNER_CAMERA_DOOR_SLOT_ANGLE; door++)
		{
			slotAngle -= INNER_CAMERA_DOOR_SLOT_ANGLE;
		}
		if (slotAngle < INNER_CAMERA_DOOR_CENTRE - margin && slotAngle > margin)
		{
			door &= INNER_CAMERA_DOOR_SLOTS - 1;
		}
		else
		{
			door = -1;
		}
	}
	room->Position = savedPosition;
	room->Radius = savedRadius;
	return door;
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

InnerCamera::InnerCamera()
{
	lh3dcamera = NULL;
	filename[0] = '\0';
}

void MiniMap::Close()
{
	Material->Release();
	Texture->Release();
}

void MiniMap::Init()
{
	memset(Cells, 0, sizeof(Cells));
	TextureFormat format;
	memset(&format, 0, sizeof(format));
	Texture = LH3DTexture::Create(NULL, MINI_MAP_TEXTURE_FLAGS, MINI_MAP_TEXTURE_ID, &format);
	Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, Texture);
	Material->Flags &= ~LH3DMaterial::FLAG_DOUBLE_SIDED;
	Material->Flags &= ~LH3DMaterial::FLAG_NEED_TILLING;
	PlayerColourFade = InfluenceFade = MINI_MAP_FULL_VISIBILITY;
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
