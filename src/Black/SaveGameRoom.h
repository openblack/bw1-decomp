#ifndef BW1_DECOMP_SAVE_GAME_ROOM_INCLUDED_H
#define BW1_DECOMP_SAVE_GAME_ROOM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For wchar_t */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For class LHLinkedList */
#include <re_common.h>                          /* For bool32_t */

#include "PictureRoom.h" /* For struct PictureRoomBase */

// Forward Declares

struct SubmeshName;

enum SAVE_GAME_ROOM_SLOT
{
	SAVE_GAME_ROOM_LAST_NORMAL_SLOT = 13,
	SAVE_GAME_ROOM_VORTEX_SLOT = 14,
	SAVE_GAME_ROOM_FIRST_CIRCLE_SLOT = 15,
	SAVE_GAME_ROOM_LAST_CIRCLE_SLOT = 17,
	SAVE_GAME_ROOM_INSTANT_SAVE_SLOT = 19,
	SAVE_GAME_ROOM_AUTO_SAVE_SLOT = 20,
	SAVE_GAME_ROOM_SLOT_COUNT = 21,
};

#define SAVE_GAME_ROOM_SLOTS_PER_LAND 100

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
	// BW1W120 00e05ef4
	static wchar_t ToolTipSlotName[];
	// BW1W120 00e05f28
	static wchar_t SaveGameName[0x40];

	// BW1W120 00e05f18
	static LHLinkedList<TempleSaveGame*> SaveGames;
	// BW1W120 00e05fac
	static LH3DTexture* ScrollTexture;
	// BW1W120 00e05fb0
	static LH3DMaterial* ScrollMaterial;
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
	// BW1W120 00792ca0 BW1M119 014d3b80
	static void SaveGame();

	// BW1W120 00792110 BW1M119 014d4d30
	static void MakeScrollText(bool32_t use_scroll_submesh);
	// BW1W120 007923a0 BW1M119 014d4ca0
	static bool32_t CreateSaveGameFiles(char* path);
	// BW1W120 007928d0 BW1M119 014d4550
	static void DestroyPictureTextures();
	// BW1W120 00792a20 BW1M119 014d41f0
	static bool32_t LoadGameInfo(char* path, TempleSaveGame* save_game, long slot);
	// BW1W120 00790ae0 BW1M119 014dab40
	static void FindTextureFilenameTemporaryWithPath(char* path);

	// Override methods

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

	// Non-virtual methods

	// BW1W120 00793860 BW1M119 014d2ad0
	void Clear();
};

#endif /* BW1_DECOMP_SAVE_GAME_ROOM_INCLUDED_H */
