#ifndef BW1_DECOMP_PICTURE_ROOM_INCLUDED_H
#define BW1_DECOMP_PICTURE_ROOM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t, uint32_t, uint8_t */

#include <re_common.h>                            /* For bool32_t */
#include <chlasm/LHKeyBoard.h>                    /* For enum LH_KEY */
#include <Lionhead/LH3DLib/development/LHCoord.h> /* For struct LHCoord */
#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "InterfaceMessage.h" /* For enum INTERFACE_MESSAGE_TYPES */
#include "TempleRoom.h"       /* For struct TempleRoom */

enum PICTURE_ROOM_SCROLL_TEXT_SIZE
{
	PICTURE_ROOM_SCROLL_TEXT_SIZE_NORMAL = 30,
	PICTURE_ROOM_SCROLL_TEXT_SIZE_LARGE_GLYPHS = 33,
};

#define PICTURE_ROOM_NO_HI_RES_PICTURE    0xffffffff
#define PICTURE_ROOM_LO_RES_PICTURE_COUNT 3

#define PICTURE_ROOM_RADIUS                 37.0f
#define PICTURE_ROOM_FLOOR_ALPHA            0xff
#define PICTURE_ROOM_FLOOR_REFLECTION_ALPHA 0xd0

class PictureRoomBase : public TempleRoom
{
public:
	// BW1W120 00c28604
	static uint32_t HiResPictureIndex;
	// BW1W120 00e01ee8
	static bool32_t HiResPictureShown;
	// BW1W120 00e01ed4
	static LH3DTexture* LoResPictureTextures[PICTURE_ROOM_LO_RES_PICTURE_COUNT];
	// BW1W120 00e01ec8
	static LH3DMaterial* LoResPictureMaterials[PICTURE_ROOM_LO_RES_PICTURE_COUNT];
	// BW1W120 00e01ee0
	static LH3DTexture* HiResPictureTexture;
	// BW1W120 00e01ee4
	static LH3DMaterial* HiResPictureMaterial;

	LH3DMesh*   DomeMesh;
	LH3DObject* DomeObject;
	LH3DMesh*   ExtraMesh;
	LH3DObject* ExtraObject;
	float       CameraZoomMin;
	float       CameraZoomMax;
	LHPoint     RoomPosition;
	char*       CameraName;
	char*       MeshName;
	char*       DomeMeshName;
	char*       ExtraMeshName;
	char*       LightsName;
	char*       FloorMeshName;
	int32_t     RoomType;
	uint8_t     CameraFlag;
	LHPoint     CameraPoints[4];

	// Override methods

	// BW1W120 0078f1d0 BW1M119 0111dd70
	virtual bool32_t IsAvailable();
	// BW1W120 0078f1f0 BW1M119 0111e380
	virtual void Draw();
	// BW1W120 0078f5d0 BW1M119 0111df40
	virtual void Update();
	// BW1W120 0078f5e0 BW1M119 0111dec0
	virtual bool32_t UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);
	// BW1W120 0078f600 BW1M119 0111de60
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
	// BW1W120 0078f320 BW1M119 0111df90
	virtual void InitEngine();
	// BW1W120 0078f2d0 BW1M119 0111e2b0
	virtual void CloseEngine();

	// Static methods

	// BW1W120 0078f620 BW1M119 0111ddb0
	static void DestroyHiResPicture();

	// Non-virtual methods

	// BW1W120 0078f660 BW1M119 inlined
	void ClearHiResPicture();

	// Constructors

	// BW1W120 0078f110 BW1M119 0111e5a0
	PictureRoomBase(const char* name);
	// BW1W120 0078f1e0 BW1M119 0111e510
	~PictureRoomBase();
};

static_assert(sizeof(PictureRoomBase) == 0x160, "Data type is of wrong size");

// BW1W120 0078f100 BW1M119 0111e6e0
int GetScrollTextSize();

#endif /* BW1_DECOMP_PICTURE_ROOM_INCLUDED_H */
