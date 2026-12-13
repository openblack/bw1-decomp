#include <Lionhead/LHLib/ver5.0/LHText.h>

#include <string.h>
#include <windows.h>

#include <Lionhead/LHLib/ver5.0/LHSystem.h>

int LHSpriteList::FreeSpriteList(bool32_t keep_pixel_data)
{
	LHSprite* sprite = Sprites;
	if (Count == 0 || sprite == NULL)
		return LH_ERROR;
	if (!keep_pixel_data)
	{
		for (unsigned long i = Count; i != 0; --i, ++sprite)
		{
			if (sprite->PixelData != NULL)
				LHSys::TheSystem.mem.Free(sprite->PixelData);
		}
	}
	Count = 0;
	LHSys::TheSystem.mem.Free(Sprites);
	return LH_OK;
}

int LHSpriteList::FreeSprite(long index)
{
	long      count = Count;
	LHSprite* sprite = Sprites;
	if (count == 0 || sprite == NULL)
		return LH_ERROR;
	if (index > 0)
		sprite += index;
	count -= index;
	memcpy(sprite, sprite + 1, (count - 1) * sizeof(sprite));
	LHSys::TheSystem.mem.Free(Sprites[Count - 1].PixelData);
	--Count;
	return LH_OK;
}
