#ifndef BW1_DECOMP_GAME_OPTIONS_ROOM_INCLUDED_H
#define BW1_DECOMP_GAME_OPTIONS_ROOM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t */

#include <re_common.h>                            /* For bool32_t */
#include <chlasm/LHKeyBoard.h>                    /* For enum LH_KEY */
#include <Lionhead/LH3DLib/development/LHCoord.h> /* For struct LHCoord */

#include "InterfaceMessage.h" /* For enum INTERFACE_MESSAGE_TYPES */
#include "PictureRoom.h"      /* For struct PictureRoomBase */

#define GAME_OPTIONS_ROOM_ENGINE_PATH "data\\citadel\\engine\\"

// Forward Declares

struct LH3DTexture;

class GameOptionsRoom : public PictureRoomBase
{
public:
	bool32_t LeaveRoom;

	// Override methods

	// BW1W120 0078d8f0 BW1M119 01301b00
	virtual bool32_t IsAvailable();
	// BW1W120 0078d810 BW1M119 01301da0
	virtual void Draw();
	// BW1W120 0078d860 BW1M119 01301bc0
	virtual void Update();
	// BW1W120 0078d820 BW1M119 01301d20
	virtual bool32_t UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);
	// BW1W120 0078d840 BW1M119 01301cc0
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
	// BW1W120 0078d7e0 BW1M119 01301a90
	virtual void InitEngine();
	// BW1W120 0078d7d0 BW1M119 01301a40
	virtual void MakeScrollText(LH3DTexture* texture);

	// Constructors

	// BW1W120 0078d680 BW1M119 01301df0
	GameOptionsRoom();
	// BW1W120 0078d800 BW1M119 null
	~GameOptionsRoom();
};

static_assert(sizeof(GameOptionsRoom) == 0x164, "Data type is of wrong size");

#endif /* BW1_DECOMP_GAME_OPTIONS_ROOM_INCLUDED_H */
