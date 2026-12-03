#include "PictureRoom.h"

#include "alexmfc.h" /* For NeedsBiggerText */

uint32_t PictureRoomBase::HiResPictureIndex = PICTURE_ROOM_NO_HI_RES_PICTURE;
bool32_t PictureRoomBase::HiResPictureShown;

int GetScrollTextSize()
{
	return NeedsBiggerText() ? PICTURE_ROOM_SCROLL_TEXT_SIZE_LARGE_GLYPHS : PICTURE_ROOM_SCROLL_TEXT_SIZE_NORMAL;
}
