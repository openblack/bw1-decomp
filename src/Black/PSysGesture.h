#ifndef BW1_DECOMP_PSYS_GESTURE_INCLUDED_H
#define BW1_DECOMP_PSYS_GESTURE_INCLUDED_H

#include <chlasm/Enum.h> /* For enum GESTURE_TYPE, enum SPELL_SEED_TYPE, enum LEASH_TYPE, enum POWER_UP_TYPE */

enum GESTURE_DISPLAY_ORDER
{
	GESTURE_DISPLAY_ORDER_NONE = 0,
	GESTURE_DISPLAY_ORDER_CREATURE_SPECIAL_MOVE = 1,
	GESTURE_DISPLAY_ORDER_LEASH = 2,
	GESTURE_DISPLAY_ORDER_LEASH_TYPE = 3,
	GESTURE_DISPLAY_ORDER_FIRST_SPELL_SELECTION = 8,
	GESTURE_DISPLAY_ORDER_SECOND_SPELL_SELECTION = 9,
	GESTURE_DISPLAY_ORDER_REPEAT_SPELL = 10,
	GESTURE_DISPLAY_ORDER_SPELL = 11,
	GESTURE_DISPLAY_ORDER_CAST_SPELL = 12,
	GESTURE_DISPLAY_ORDER_CANCEL_POWER_UP = 13,
	GESTURE_DISPLAY_ORDER_POWER_UP = 14,
};

struct LookingFor
{
	GESTURE_DISPLAY_ORDER Order;
	SPELL_SEED_TYPE       SpellSeedType;
	LEASH_TYPE            LeashType;
	POWER_UP_TYPE         PowerUpType;
};

class LookingForArray
{
public:
	LookingFor Gestures[GESTURE_TYPE_LAST];

	// BW1W120 inlined BW1M119 inlined
	LookingForArray() { SetToZero(); }

	// BW1W120 inlined BW1M119 01088680
	void SetToZero()
	{
		for (LookingFor* lookingFor = Gestures; lookingFor < Gestures + GESTURE_TYPE_LAST; lookingFor++)
		{
			lookingFor->Order = GESTURE_DISPLAY_ORDER_NONE;
			lookingFor->SpellSeedType = SPELL_SEED_TYPE_NONE;
			lookingFor->LeashType = LEASH_TYPE_NONE;
			lookingFor->PowerUpType = POWER_UP_TYPE_NONE;
		}
	}
};

class DisplayGestures
{
public:
	// BW1W120 0068aba0 BW1M119 010887e0
	static void SetLookingFor(const LookingForArray& looking_for);
	// BW1W120 0068aa60 BW1M119 01017f70
	static void AddDrawingAll();
	// BW1W120 0068aa10 BW1M119 0140ffd0
	static void OnClearMap();
};

#endif /* BW1_DECOMP_PSYS_GESTURE_INCLUDED_H */
