#ifndef BW1_DECOMP_SAVE_GAME_ROOM_INCLUDED_H
#define BW1_DECOMP_SAVE_GAME_ROOM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For wchar_t */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For class LHLinkedList */
#include <re_common.h>                          /* For bool32_t */

#include "PictureRoom.h" /* For struct PictureRoomBase */

// Forward Declares

struct SetupBox;
struct SetupControl;
struct SubmeshName;

enum SAVE_GAME_ROOM_SLOT
{
	SAVE_GAME_ROOM_LAST_NORMAL_SLOT = 13,
	SAVE_GAME_ROOM_VORTEX_SLOT = 14,
	SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT = 15,
	SAVE_GAME_ROOM_LAST_CIRCLE_SLOT = 17,
	SAVE_GAME_ROOM_NEXT_LAND_SLOT = 18,
	SAVE_GAME_ROOM_INSTANT_SAVE_SLOT = 19,
	SAVE_GAME_ROOM_AUTO_SAVE_SLOT = 20,
	SAVE_GAME_ROOM_SLOT_COUNT = 21,
};

#define SAVE_GAME_ROOM_SLOTS_PER_LAND      100
#define SAVE_GAME_ROOM_PICTURE_SIZE        256.0f
#define SAVE_GAME_ROOM_PICTURE_VISIBLE     2
#define SAVE_GAME_ROOM_HIRES_SOURCE_HEIGHT 0x80
#define SAVE_GAME_ROOM_LORES_SOURCE_WIDTH  0x80
#define SAVE_GAME_ROOM_LORES_SOURCE_TOP    0x80
#define SAVE_GAME_ROOM_LORES_SOURCE_BOTTOM 0xc0
#define SAVE_GAME_ROOM_TOOLTIP_NAME_LENGTH 0x10

#define SAVE_GAME_ROOM_PICTURE_CAMERA_ROLL 20.0f
#define SAVE_GAME_ROOM_SECONDS_PER_MINUTE  60
#define SAVE_GAME_ROOM_MINUTES_PER_HOUR    60
#define SAVE_GAME_ROOM_SECONDS_PER_HOUR    (SAVE_GAME_ROOM_SECONDS_PER_MINUTE * SAVE_GAME_ROOM_MINUTES_PER_HOUR)
#define SAVE_GAME_ROOM_SCROLL_HELP_SCRIPT  "CitadelSaveGameRoomScrollHelp"
#define SAVE_GAME_ROOM_LOAD_HELP_SCRIPT    "CitadelSaveGameRoomLoadHelp"
#define SAVE_GAME_ROOM_SCROLL_CAMERA_PITCH -30.0f

#define SAVE_GAME_ROOM_HIRES_PICTURE_FILENAME       "save_game_picture_hires_%i.raw"
#define SAVE_GAME_ROOM_HIRES_ALPHA_PICTURE_FILENAME "save_game_picture_hires_%ia.raw"
#define SAVE_GAME_ROOM_LORES_PICTURE_FILENAME       "save_game_picture_lores_%i.raw"
#define SAVE_GAME_ROOM_TEMPORARY_PICTURE_FILENAME   "save_game_picture_temporary.raw"

#define SAVE_GAME_ROOM_CIRCLE_SLOT_COUNT (SAVE_GAME_ROOM_LAST_CIRCLE_SLOT - SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT + 1)

#define SAVE_GAME_ROOM_CONTROL_COUNT 85

#define SAVE_GAME_ROOM_PICTURE_ALPHA_REFERENCE 0xfa

#define SAVE_GAME_ROOM_TEXT_TOP           10
#define SAVE_GAME_ROOM_TEXT_SHADOW_OFFSET 2
#define SAVE_GAME_ROOM_TEXT_Z             10.0f
#define SAVE_GAME_ROOM_TEXT_CLIP_BOTTOM   4096.0f

#define SAVE_GAME_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD 0.5

#define TEMPLE_SAVE_GAME_TEXT_BUFFER_LENGTH       0x40
#define TEMPLE_SAVE_GAME_MAX_DATE_AND_TIME_LENGTH 62

class TempleSaveGame
{
public:
	wchar_t  Name[0x80];
	uint32_t Slot;
	wchar_t  DateAndTime[0x80];

	// Constructors

	// BW1W120 0078f730 BW1M119 inlined
	TempleSaveGame(long slot);
	// BW1W120 0078f760 BW1M119 014dc290
	~TempleSaveGame();

	// Non-virtual methods

	// BW1W120 0078f770 BW1M119 014dbf60
	void UpdateDateAndTime();
};

static_assert(sizeof(TempleSaveGame) == 0x204, "Data type is of wrong size");

class SaveGameRoom : public PictureRoomBase
{
public:
	// BW1W120 00e05fc0
	static long CurrentSlot;
	// BW1W120 00e05fc4
	static TempleSaveGame* CurrentSaveGame;
	// BW1W120 00e05fcc
	static SubmeshName* ScrollSubMesh;
	// BW1W120 00e01ef4
	static wchar_t ScrollText[0x2000];
	// BW1W120 00e05ef4
	static wchar_t ToolTipSlotName[0x12];
	// BW1W120 00e05f28
	static wchar_t SaveGameName[0x40];

	// BW1W120 00e05f18
	static LHLinkedList<TempleSaveGame*> SaveGames;
	// BW1W120 00e05fac
	static LH3DTexture* ScrollTexture;
	// BW1W120 00e05fb0
	static LH3DMaterial* ScrollMaterial;
	// BW1W120 00e05fb4
	static long ScrollOffset;
	// BW1W120 00e05fb8
	static unsigned long ScrollNumLines;
	// BW1W120 00e05fbc
	static bool32_t CurrentSaveGameExists;
	// BW1W120 00e05fc8
	static bool32_t ButtonHighlighted;
	// BW1W120 00e05fd0
	static bool32_t ShowScrollText;
	// BW1W120 00e05fd4
	static bool32_t PictureHighlighted;
	// BW1W120 00e05fd8
	static LH3DTexture* PictureTexture;
	// BW1W120 00e05fdc
	static LH3DMaterial* PictureMaterial;

	// BW1W120 00c2864c
	static uint32_t SlotNames[SAVE_GAME_ROOM_SLOT_COUNT];
	// BW1W120 00c28968
	static bool32_t (*ControlSetCallbacks[SAVE_GAME_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c28abc
	static bool32_t (*ControlGetCallbacks[SAVE_GAME_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c28c10
	static ControlDescriptionData Controls[SAVE_GAME_ROOM_CONTROL_COUNT];

	// Static methods

	// BW1W120 00792fb0 BW1M119 014d38b0
	static void InstantSaveGame(long slot);
	// BW1W120 00793380 BW1M119 014d3580
	static void InstantLoadGame(long slot);
	// BW1W120 00793230 BW1M119 014d3710
	static void LoadGame();
	// BW1W120 007934c0 BW1M119 014d3210
	static void DeleteGame();

	// BW1W120 00791f30 BW1M119 014d5260
	static bool32_t SaveGameScrollSet(CallbackData& data);
	// BW1W120 00791f90 BW1M119 014d4ff0
	static bool32_t SaveGameScrollGet(CallbackData& data);
	// BW1W120 00792110 BW1M119 014d4d30
	static void MakeScrollText(bool32_t use_scroll_submesh);
	// BW1W120 007923a0 BW1M119 014d4ca0
	static bool32_t CreateSaveGameFiles(char* path);
	// BW1W120 00792ca0 BW1M119 014d3b80
	static void SaveGame();
	// BW1W120 007923d0 BW1M119 014d4970
	static void CopyTemporarySavePictureToProperSavePicture(unsigned long slot);
	// BW1W120 00792780 BW1M119 inlined
	static LH3DMaterial* FindPictureAndUV(unsigned long slot, float& u0, float& v0, float& u1, float& v1);
	// BW1W120 00792650 BW1M119 014d4890
	static void FindPictureAndUVHiRes(unsigned long slot, float& u0, float& v0, float& u1, float& v1, char* path);
	// BW1W120 00792700 BW1M119 014d46f0
	static void FindPictureAndUVLoRes(unsigned long slot, float& u0, float& v0, float& u1, float& v1, char* path);
	// BW1W120 007928a0 BW1M119 inlined
	static void ReloadPictureTextures();
	// BW1W120 00792910 BW1M119 014d43c0
	static bool32_t SaveGameInfo(char* path, TempleSaveGame* save_game);
	// BW1W120 007928d0 BW1M119 014d4550
	static void DestroyPictureTextures();
	// BW1W120 007936b0 BW1M119 014d3000
	static void __stdcall LoadGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
	// BW1W120 00793680 BW1M119 014d3150
	static void __stdcall SaveGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
	// BW1W120 007937b0 BW1M119 014d2f60
	static void __stdcall DeleteGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
	// BW1W120 007926b0 BW1M119 014d47e0
	static void MakeHiResPicture(unsigned long slot);
	// BW1W120 00792b70 BW1M119 014d4150
	static bool32_t ComfirmForLoadGame();
	// BW1W120 00792bd0 BW1M119 014d40b0
	static bool32_t ComfirmForSaveGame();
	// BW1W120 00792c30 BW1M119 014d4010
	static bool32_t ComfirmForDeleteGame();
	// BW1W120 00792c90 BW1M119 inlined
	static void ShowSaveMessage();
	// BW1W120 00790b30 BW1M119 014daa00
	static bool32_t SaveGamePictureSet(CallbackData& data, unsigned long slot);
	// BW1W120 00790c00 BW1M119 014da500
	static bool32_t SaveGamePictureGet(CallbackData& data, unsigned long slot);
	// BW1W120 00790f80 BW1M119 014da3a0
	static bool32_t SaveGameSaveButtonSet(CallbackData& data, unsigned long slot);
	// BW1W120 00791050 BW1M119 014da270
	static bool32_t SaveGameSaveButtonGet(CallbackData& data, unsigned long slot);
	// BW1W120 00791100 BW1M119 014da160
	static bool32_t SaveGameLoadButtonSet(CallbackData& data, unsigned long slot);
	// BW1W120 00791190 BW1M119 014da000
	static bool32_t SaveGameLoadButtonGet(CallbackData& data, unsigned long slot);
	// BW1W120 00791260 BW1M119 014d9f60
	static bool32_t SaveGameDeleteButtonSet(CallbackData& data, unsigned long slot);
	// BW1W120 00791280 BW1M119 014d9df0
	static bool32_t SaveGameDeleteButtonGet(CallbackData& data, unsigned long slot);
	// BW1W120 00791360 BW1M119 014d9d80
	static bool32_t SaveGamePicture1Set(CallbackData& data);
	// BW1W120 00791370 BW1M119 014d9d10
	static bool32_t SaveGamePicture2Set(CallbackData& data);
	// BW1W120 00791380 BW1M119 014d9ca0
	static bool32_t SaveGamePicture3Set(CallbackData& data);
	// BW1W120 00791390 BW1M119 014d9c30
	static bool32_t SaveGamePicture4Set(CallbackData& data);
	// BW1W120 007913a0 BW1M119 014d9bc0
	static bool32_t SaveGamePicture5Set(CallbackData& data);
	// BW1W120 007913b0 BW1M119 014d9b50
	static bool32_t SaveGamePicture6Set(CallbackData& data);
	// BW1W120 007913c0 BW1M119 014d9ae0
	static bool32_t SaveGamePicture7Set(CallbackData& data);
	// BW1W120 007913d0 BW1M119 014d9a70
	static bool32_t SaveGamePicture8Set(CallbackData& data);
	// BW1W120 007913e0 BW1M119 014d9a00
	static bool32_t SaveGamePicture9Set(CallbackData& data);
	// BW1W120 007913f0 BW1M119 014d9990
	static bool32_t SaveGamePicture10Set(CallbackData& data);
	// BW1W120 00791400 BW1M119 014d9920
	static bool32_t SaveGamePicture11Set(CallbackData& data);
	// BW1W120 00791410 BW1M119 014d98b0
	static bool32_t SaveGamePicture12Set(CallbackData& data);
	// BW1W120 00791420 BW1M119 014d9840
	static bool32_t SaveGamePicture13Set(CallbackData& data);
	// BW1W120 00791430 BW1M119 014d97d0
	static bool32_t SaveGamePicture14Set(CallbackData& data);
	// BW1W120 00791440 BW1M119 014d9760
	static bool32_t SaveGamePicture15Set(CallbackData& data);
	// BW1W120 00791450 BW1M119 014d96f0
	static bool32_t SaveGamePicture16Set(CallbackData& data);
	// BW1W120 00791460 BW1M119 014d9680
	static bool32_t SaveGamePicture17Set(CallbackData& data);
	// BW1W120 00791470 BW1M119 014d9610
	static bool32_t SaveGamePicture18Set(CallbackData& data);
	// BW1W120 00791480 BW1M119 014d95a0
	static bool32_t SaveGamePicture19Set(CallbackData& data);
	// BW1W120 00791490 BW1M119 014d9530
	static bool32_t SaveGamePicture20Set(CallbackData& data);
	// BW1W120 007914a0 BW1M119 014d94c0
	static bool32_t SaveGamePicture21Set(CallbackData& data);
	// BW1W120 007914b0 BW1M119 014d9450
	static bool32_t SaveGamePicture1Get(CallbackData& data);
	// BW1W120 007914c0 BW1M119 014d93e0
	static bool32_t SaveGamePicture2Get(CallbackData& data);
	// BW1W120 007914d0 BW1M119 014d9370
	static bool32_t SaveGamePicture3Get(CallbackData& data);
	// BW1W120 007914e0 BW1M119 014d9300
	static bool32_t SaveGamePicture4Get(CallbackData& data);
	// BW1W120 007914f0 BW1M119 014d9290
	static bool32_t SaveGamePicture5Get(CallbackData& data);
	// BW1W120 00791500 BW1M119 014d9220
	static bool32_t SaveGamePicture6Get(CallbackData& data);
	// BW1W120 00791510 BW1M119 014d91b0
	static bool32_t SaveGamePicture7Get(CallbackData& data);
	// BW1W120 00791520 BW1M119 014d9140
	static bool32_t SaveGamePicture8Get(CallbackData& data);
	// BW1W120 00791530 BW1M119 014d90d0
	static bool32_t SaveGamePicture9Get(CallbackData& data);
	// BW1W120 00791540 BW1M119 014d9060
	static bool32_t SaveGamePicture10Get(CallbackData& data);
	// BW1W120 00791550 BW1M119 014d8ff0
	static bool32_t SaveGamePicture11Get(CallbackData& data);
	// BW1W120 00791560 BW1M119 014d8f80
	static bool32_t SaveGamePicture12Get(CallbackData& data);
	// BW1W120 00791570 BW1M119 014d8f10
	static bool32_t SaveGamePicture13Get(CallbackData& data);
	// BW1W120 00791580 BW1M119 014d8ea0
	static bool32_t SaveGamePicture14Get(CallbackData& data);
	// BW1W120 00791590 BW1M119 014d8e30
	static bool32_t SaveGamePicture15Get(CallbackData& data);
	// BW1W120 007915a0 BW1M119 014d8dc0
	static bool32_t SaveGamePicture16Get(CallbackData& data);
	// BW1W120 007915b0 BW1M119 014d8d50
	static bool32_t SaveGamePicture17Get(CallbackData& data);
	// BW1W120 007915c0 BW1M119 014d8ce0
	static bool32_t SaveGamePicture18Get(CallbackData& data);
	// BW1W120 007915d0 BW1M119 014d8c70
	static bool32_t SaveGamePicture19Get(CallbackData& data);
	// BW1W120 007915e0 BW1M119 014d8c00
	static bool32_t SaveGamePicture20Get(CallbackData& data);
	// BW1W120 007915f0 BW1M119 014d8b90
	static bool32_t SaveGamePicture21Get(CallbackData& data);
	// BW1W120 00791600 BW1M119 014d8b20
	static bool32_t SaveGameSaveButton1Set(CallbackData& data);
	// BW1W120 00791610 BW1M119 014d8ab0
	static bool32_t SaveGameSaveButton2Set(CallbackData& data);
	// BW1W120 00791620 BW1M119 014d8a40
	static bool32_t SaveGameSaveButton3Set(CallbackData& data);
	// BW1W120 00791630 BW1M119 014d89d0
	static bool32_t SaveGameSaveButton4Set(CallbackData& data);
	// BW1W120 00791640 BW1M119 014d8960
	static bool32_t SaveGameSaveButton5Set(CallbackData& data);
	// BW1W120 00791650 BW1M119 014d88f0
	static bool32_t SaveGameSaveButton6Set(CallbackData& data);
	// BW1W120 00791660 BW1M119 014d8880
	static bool32_t SaveGameSaveButton7Set(CallbackData& data);
	// BW1W120 00791670 BW1M119 014d8810
	static bool32_t SaveGameSaveButton8Set(CallbackData& data);
	// BW1W120 00791680 BW1M119 014d87a0
	static bool32_t SaveGameSaveButton9Set(CallbackData& data);
	// BW1W120 00791690 BW1M119 014d8730
	static bool32_t SaveGameSaveButton10Set(CallbackData& data);
	// BW1W120 007916a0 BW1M119 014d86c0
	static bool32_t SaveGameSaveButton11Set(CallbackData& data);
	// BW1W120 007916b0 BW1M119 014d8650
	static bool32_t SaveGameSaveButton12Set(CallbackData& data);
	// BW1W120 007916c0 BW1M119 014d85e0
	static bool32_t SaveGameSaveButton13Set(CallbackData& data);
	// BW1W120 007916d0 BW1M119 014d8570
	static bool32_t SaveGameSaveButton14Set(CallbackData& data);
	// BW1W120 007916e0 BW1M119 014d8500
	static bool32_t SaveGameSaveButton15Set(CallbackData& data);
	// BW1W120 007916f0 BW1M119 014d8490
	static bool32_t SaveGameSaveButton16Set(CallbackData& data);
	// BW1W120 00791700 BW1M119 014d8420
	static bool32_t SaveGameSaveButton17Set(CallbackData& data);
	// BW1W120 00791710 BW1M119 014d83b0
	static bool32_t SaveGameSaveButton18Set(CallbackData& data);
	// BW1W120 00791720 BW1M119 014d8340
	static bool32_t SaveGameSaveButton19Set(CallbackData& data);
	// BW1W120 00791730 BW1M119 014d82d0
	static bool32_t SaveGameSaveButton20Set(CallbackData& data);
	// BW1W120 00791740 BW1M119 014d8260
	static bool32_t SaveGameSaveButton21Set(CallbackData& data);
	// BW1W120 00791750 BW1M119 014d81e0
	static bool32_t SaveGameSaveButton1Get(CallbackData& data);
	// BW1W120 00791770 BW1M119 014d8160
	static bool32_t SaveGameSaveButton2Get(CallbackData& data);
	// BW1W120 00791790 BW1M119 014d80e0
	static bool32_t SaveGameSaveButton3Get(CallbackData& data);
	// BW1W120 007917b0 BW1M119 014d8060
	static bool32_t SaveGameSaveButton4Get(CallbackData& data);
	// BW1W120 007917d0 BW1M119 014d7fe0
	static bool32_t SaveGameSaveButton5Get(CallbackData& data);
	// BW1W120 007917f0 BW1M119 014d7f60
	static bool32_t SaveGameSaveButton6Get(CallbackData& data);
	// BW1W120 00791810 BW1M119 014d7ee0
	static bool32_t SaveGameSaveButton7Get(CallbackData& data);
	// BW1W120 00791830 BW1M119 014d7e60
	static bool32_t SaveGameSaveButton8Get(CallbackData& data);
	// BW1W120 00791850 BW1M119 014d7de0
	static bool32_t SaveGameSaveButton9Get(CallbackData& data);
	// BW1W120 00791870 BW1M119 014d7d60
	static bool32_t SaveGameSaveButton10Get(CallbackData& data);
	// BW1W120 00791890 BW1M119 014d7ce0
	static bool32_t SaveGameSaveButton11Get(CallbackData& data);
	// BW1W120 007918b0 BW1M119 014d7c60
	static bool32_t SaveGameSaveButton12Get(CallbackData& data);
	// BW1W120 007918d0 BW1M119 014d7be0
	static bool32_t SaveGameSaveButton13Get(CallbackData& data);
	// BW1W120 007918f0 BW1M119 014d7b60
	static bool32_t SaveGameSaveButton14Get(CallbackData& data);
	// BW1W120 00791910 BW1M119 014d7ae0
	static bool32_t SaveGameSaveButton15Get(CallbackData& data);
	// BW1W120 00791930 BW1M119 014d7a60
	static bool32_t SaveGameSaveButton16Get(CallbackData& data);
	// BW1W120 00791950 BW1M119 014d79e0
	static bool32_t SaveGameSaveButton17Get(CallbackData& data);
	// BW1W120 00791970 BW1M119 014d7960
	static bool32_t SaveGameSaveButton18Get(CallbackData& data);
	// BW1W120 00791990 BW1M119 014d78e0
	static bool32_t SaveGameSaveButton19Get(CallbackData& data);
	// BW1W120 007919b0 BW1M119 014d7860
	static bool32_t SaveGameSaveButton20Get(CallbackData& data);
	// BW1W120 007919d0 BW1M119 014d77e0
	static bool32_t SaveGameSaveButton21Get(CallbackData& data);
	// BW1W120 007919f0 BW1M119 014d7770
	static bool32_t SaveGameLoadButton1Set(CallbackData& data);
	// BW1W120 00791a00 BW1M119 014d7700
	static bool32_t SaveGameLoadButton2Set(CallbackData& data);
	// BW1W120 00791a10 BW1M119 014d7690
	static bool32_t SaveGameLoadButton3Set(CallbackData& data);
	// BW1W120 00791a20 BW1M119 014d7620
	static bool32_t SaveGameLoadButton4Set(CallbackData& data);
	// BW1W120 00791a30 BW1M119 014d75b0
	static bool32_t SaveGameLoadButton5Set(CallbackData& data);
	// BW1W120 00791a40 BW1M119 014d7540
	static bool32_t SaveGameLoadButton6Set(CallbackData& data);
	// BW1W120 00791a50 BW1M119 014d74d0
	static bool32_t SaveGameLoadButton7Set(CallbackData& data);
	// BW1W120 00791a60 BW1M119 014d7460
	static bool32_t SaveGameLoadButton8Set(CallbackData& data);
	// BW1W120 00791a70 BW1M119 014d73f0
	static bool32_t SaveGameLoadButton9Set(CallbackData& data);
	// BW1W120 00791a80 BW1M119 014d7380
	static bool32_t SaveGameLoadButton10Set(CallbackData& data);
	// BW1W120 00791a90 BW1M119 014d7310
	static bool32_t SaveGameLoadButton11Set(CallbackData& data);
	// BW1W120 00791aa0 BW1M119 014d72a0
	static bool32_t SaveGameLoadButton12Set(CallbackData& data);
	// BW1W120 00791ab0 BW1M119 014d7230
	static bool32_t SaveGameLoadButton13Set(CallbackData& data);
	// BW1W120 00791ac0 BW1M119 014d71c0
	static bool32_t SaveGameLoadButton14Set(CallbackData& data);
	// BW1W120 00791ad0 BW1M119 014d7150
	static bool32_t SaveGameLoadButton15Set(CallbackData& data);
	// BW1W120 00791ae0 BW1M119 014d70e0
	static bool32_t SaveGameLoadButton16Set(CallbackData& data);
	// BW1W120 00791af0 BW1M119 014d7070
	static bool32_t SaveGameLoadButton17Set(CallbackData& data);
	// BW1W120 00791b00 BW1M119 014d7000
	static bool32_t SaveGameLoadButton18Set(CallbackData& data);
	// BW1W120 00791b10 BW1M119 014d6f90
	static bool32_t SaveGameLoadButton19Set(CallbackData& data);
	// BW1W120 00791b20 BW1M119 014d6f20
	static bool32_t SaveGameLoadButton20Set(CallbackData& data);
	// BW1W120 00791b30 BW1M119 014d6eb0
	static bool32_t SaveGameLoadButton21Set(CallbackData& data);
	// BW1W120 00791b40 BW1M119 014d6e40
	static bool32_t SaveGameLoadButton1Get(CallbackData& data);
	// BW1W120 00791b50 BW1M119 014d6dd0
	static bool32_t SaveGameLoadButton2Get(CallbackData& data);
	// BW1W120 00791b60 BW1M119 014d6d60
	static bool32_t SaveGameLoadButton3Get(CallbackData& data);
	// BW1W120 00791b70 BW1M119 014d6cf0
	static bool32_t SaveGameLoadButton4Get(CallbackData& data);
	// BW1W120 00791b80 BW1M119 014d6c80
	static bool32_t SaveGameLoadButton5Get(CallbackData& data);
	// BW1W120 00791b90 BW1M119 014d6c10
	static bool32_t SaveGameLoadButton6Get(CallbackData& data);
	// BW1W120 00791ba0 BW1M119 014d6ba0
	static bool32_t SaveGameLoadButton7Get(CallbackData& data);
	// BW1W120 00791bb0 BW1M119 014d6b30
	static bool32_t SaveGameLoadButton8Get(CallbackData& data);
	// BW1W120 00791bc0 BW1M119 014d6ac0
	static bool32_t SaveGameLoadButton9Get(CallbackData& data);
	// BW1W120 00791bd0 BW1M119 014d6a50
	static bool32_t SaveGameLoadButton10Get(CallbackData& data);
	// BW1W120 00791be0 BW1M119 014d69e0
	static bool32_t SaveGameLoadButton11Get(CallbackData& data);
	// BW1W120 00791bf0 BW1M119 014d6970
	static bool32_t SaveGameLoadButton12Get(CallbackData& data);
	// BW1W120 00791c00 BW1M119 014d6900
	static bool32_t SaveGameLoadButton13Get(CallbackData& data);
	// BW1W120 00791c10 BW1M119 014d6890
	static bool32_t SaveGameLoadButton14Get(CallbackData& data);
	// BW1W120 00791c20 BW1M119 014d6820
	static bool32_t SaveGameLoadButton15Get(CallbackData& data);
	// BW1W120 00791c30 BW1M119 014d67b0
	static bool32_t SaveGameLoadButton16Get(CallbackData& data);
	// BW1W120 00791c40 BW1M119 014d6740
	static bool32_t SaveGameLoadButton17Get(CallbackData& data);
	// BW1W120 00791c50 BW1M119 014d66d0
	static bool32_t SaveGameLoadButton18Get(CallbackData& data);
	// BW1W120 00791c60 BW1M119 014d6660
	static bool32_t SaveGameLoadButton19Get(CallbackData& data);
	// BW1W120 00791c70 BW1M119 014d65f0
	static bool32_t SaveGameLoadButton20Get(CallbackData& data);
	// BW1W120 00791c80 BW1M119 014d6580
	static bool32_t SaveGameLoadButton21Get(CallbackData& data);
	// BW1W120 00791c90 BW1M119 014d6510
	static bool32_t SaveGameDeleteButton1Set(CallbackData& data);
	// BW1W120 00791ca0 BW1M119 014d64a0
	static bool32_t SaveGameDeleteButton2Set(CallbackData& data);
	// BW1W120 00791cb0 BW1M119 014d6430
	static bool32_t SaveGameDeleteButton3Set(CallbackData& data);
	// BW1W120 00791cc0 BW1M119 014d63c0
	static bool32_t SaveGameDeleteButton4Set(CallbackData& data);
	// BW1W120 00791cd0 BW1M119 014d6350
	static bool32_t SaveGameDeleteButton5Set(CallbackData& data);
	// BW1W120 00791ce0 BW1M119 014d62e0
	static bool32_t SaveGameDeleteButton6Set(CallbackData& data);
	// BW1W120 00791cf0 BW1M119 014d6270
	static bool32_t SaveGameDeleteButton7Set(CallbackData& data);
	// BW1W120 00791d00 BW1M119 014d6200
	static bool32_t SaveGameDeleteButton8Set(CallbackData& data);
	// BW1W120 00791d10 BW1M119 014d6190
	static bool32_t SaveGameDeleteButton9Set(CallbackData& data);
	// BW1W120 00791d20 BW1M119 014d6120
	static bool32_t SaveGameDeleteButton10Set(CallbackData& data);
	// BW1W120 00791d30 BW1M119 014d60b0
	static bool32_t SaveGameDeleteButton11Set(CallbackData& data);
	// BW1W120 00791d40 BW1M119 014d6040
	static bool32_t SaveGameDeleteButton12Set(CallbackData& data);
	// BW1W120 00791d50 BW1M119 014d5fd0
	static bool32_t SaveGameDeleteButton13Set(CallbackData& data);
	// BW1W120 00791d60 BW1M119 014d5f60
	static bool32_t SaveGameDeleteButton14Set(CallbackData& data);
	// BW1W120 00791d70 BW1M119 014d5ef0
	static bool32_t SaveGameDeleteButton15Set(CallbackData& data);
	// BW1W120 00791d80 BW1M119 014d5e80
	static bool32_t SaveGameDeleteButton16Set(CallbackData& data);
	// BW1W120 00791d90 BW1M119 014d5e10
	static bool32_t SaveGameDeleteButton17Set(CallbackData& data);
	// BW1W120 00791da0 BW1M119 014d5da0
	static bool32_t SaveGameDeleteButton18Set(CallbackData& data);
	// BW1W120 00791db0 BW1M119 014d5d30
	static bool32_t SaveGameDeleteButton19Set(CallbackData& data);
	// BW1W120 00791dc0 BW1M119 014d5cc0
	static bool32_t SaveGameDeleteButton20Set(CallbackData& data);
	// BW1W120 00791dd0 BW1M119 014d5c50
	static bool32_t SaveGameDeleteButton21Set(CallbackData& data);
	// BW1W120 00791de0 BW1M119 014d5be0
	static bool32_t SaveGameDeleteButton1Get(CallbackData& data);
	// BW1W120 00791df0 BW1M119 014d5b70
	static bool32_t SaveGameDeleteButton2Get(CallbackData& data);
	// BW1W120 00791e00 BW1M119 014d5b00
	static bool32_t SaveGameDeleteButton3Get(CallbackData& data);
	// BW1W120 00791e10 BW1M119 014d5a90
	static bool32_t SaveGameDeleteButton4Get(CallbackData& data);
	// BW1W120 00791e20 BW1M119 014d5a20
	static bool32_t SaveGameDeleteButton5Get(CallbackData& data);
	// BW1W120 00791e30 BW1M119 014d59b0
	static bool32_t SaveGameDeleteButton6Get(CallbackData& data);
	// BW1W120 00791e40 BW1M119 014d5940
	static bool32_t SaveGameDeleteButton7Get(CallbackData& data);
	// BW1W120 00791e50 BW1M119 014d58d0
	static bool32_t SaveGameDeleteButton8Get(CallbackData& data);
	// BW1W120 00791e60 BW1M119 014d5860
	static bool32_t SaveGameDeleteButton9Get(CallbackData& data);
	// BW1W120 00791e70 BW1M119 014d57f0
	static bool32_t SaveGameDeleteButton10Get(CallbackData& data);
	// BW1W120 00791e80 BW1M119 014d5780
	static bool32_t SaveGameDeleteButton11Get(CallbackData& data);
	// BW1W120 00791e90 BW1M119 014d5710
	static bool32_t SaveGameDeleteButton12Get(CallbackData& data);
	// BW1W120 00791ea0 BW1M119 014d56a0
	static bool32_t SaveGameDeleteButton13Get(CallbackData& data);
	// BW1W120 00791eb0 BW1M119 014d5630
	static bool32_t SaveGameDeleteButton14Get(CallbackData& data);
	// BW1W120 00791ec0 BW1M119 014d55c0
	static bool32_t SaveGameDeleteButton15Get(CallbackData& data);
	// BW1W120 00791ed0 BW1M119 014d5550
	static bool32_t SaveGameDeleteButton16Get(CallbackData& data);
	// BW1W120 00791ee0 BW1M119 014d54e0
	static bool32_t SaveGameDeleteButton17Get(CallbackData& data);
	// BW1W120 00791ef0 BW1M119 014d5470
	static bool32_t SaveGameDeleteButton18Get(CallbackData& data);
	// BW1W120 00791f00 BW1M119 014d5400
	static bool32_t SaveGameDeleteButton19Get(CallbackData& data);
	// BW1W120 00791f10 BW1M119 014d5390
	static bool32_t SaveGameDeleteButton20Get(CallbackData& data);
	// BW1W120 00791f20 BW1M119 014d5320
	static bool32_t SaveGameDeleteButton21Get(CallbackData& data);
	// BW1W120 00792850 BW1M119 014d4620
	static void InitPictureTextures();
	// BW1W120 00793910 BW1M119 014d2950
	static bool32_t HasPictureIndexGotAChallenge(unsigned long slot);
	// BW1W120 00792a20 BW1M119 014d41f0
	static bool32_t LoadGameInfo(char* path, TempleSaveGame* save_game, long slot);
	// BW1W120 00790940 BW1M119 inlined
	static void FindTextureFilenameHiRes(char* name, unsigned long slot);
#ifndef VERSION_BW1W100
	// BW1W120 00790960 BW1M119 inlined
	static void FindTextureFilenameHiResA(char* name, unsigned long slot);
#endif
	// BW1W120 00790980 BW1M119 inlined
	static void FindTextureFilenameLoRes(char* name, unsigned long slot);
	// BW1W120 007909a0 BW1M119 inlined
	static void FindTextureFilenameTemporary(char* name);
	// BW1W120 007909c0 BW1M119 014dacd0
	static void FindTextureFilenameHiResWithPath(char* path, unsigned long slot);
#ifndef VERSION_BW1W100
	// BW1W120 00790a20 BW1M119 inlined
	static void FindTextureFilenameHiResAWithPath(char* path, unsigned long slot);
#endif
	// BW1W120 00790a80 BW1M119 014dac00
	static void FindTextureFilenameLoResWithPath(char* path, unsigned long slot);
	// BW1W120 00790ae0 BW1M119 014dab40
	static void FindTextureFilenameTemporaryWithPath(char* path);

	// Override methods

	// BW1W120 007937e0 BW1M119 014d2ec0
	virtual bool32_t IsAvailable();
	// BW1W120 007908f0 BW1M119 014dae80
	virtual void Update();
	// BW1W120 00790900 BW1M119 014dae00
	virtual bool32_t UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);
	// BW1W120 00790920 BW1M119 014dada0
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
	// BW1W120 007938e0 BW1M119 014d2a50
	virtual void OnEnterRoom();
	// BW1W120 0078fb00 BW1M119 014dbc00
	virtual void CloseEngine();
	// BW1W120 0078fd10 BW1M119 014db770
	virtual void InitEngine();
	// BW1W120 007901e0 BW1M119 014db6d0
	virtual void PreToolTipProcess();
	// BW1W120 00790240 BW1M119 014daed0
	virtual void Draw();

	// Constructors

	// BW1W120 0078f960 BW1M119 014dbe00
	SaveGameRoom();

	// BW1W120 0078fa70 BW1M119 inlined
	~SaveGameRoom();

	// Non-virtual methods

	// BW1W120 0078fbe0 BW1M119 null
	static int CountSaveGames();
	// BW1W120 00793860 BW1M119 014d2ad0
	void Clear();
};

#endif /* BW1_DECOMP_SAVE_GAME_ROOM_INCLUDED_H */
