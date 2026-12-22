#ifndef BW1_DECOMP_PSYS_GESTURE_INCLUDED_H
#define BW1_DECOMP_PSYS_GESTURE_INCLUDED_H

#include <chlasm/Enum.h> /* For enum GESTURE_TYPE, enum SPELL_SEED_TYPE, enum LEASH_TYPE, enum POWER_UP_TYPE */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "GJBaseUtils.h" /* For GJVector */

// Forward Declares

struct LH3DMaterial;
struct LH3DSprite;
class AnimatedGesture;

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

	// BW1W120 inlined BW1M119 inlined
	bool operator==(const LookingFor& other) const
	{
		return Order == other.Order && SpellSeedType == other.SpellSeedType && LeashType == other.LeashType &&
		       PowerUpType == other.PowerUpType;
	}
	// BW1W120 inlined BW1M119 inlined
	bool operator!=(const LookingFor& other) const { return !(*this == other); }
};

class LookingForArray
{
public:
	LookingFor Gestures[GESTURE_TYPE_LAST];

	// BW1W120 inlined BW1M119 inlined
	LookingForArray() { SetToZero(); }

	// BW1W120 inlined BW1M119 inlined
	bool operator!=(const LookingForArray& other) const
	{
		bool different = false;
		for (long i = 0; i < GESTURE_TYPE_LAST && !different; i++)
		{
			different = Gestures[i] != other.Gestures[i];
		}
		return different;
	}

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

class DisplayGesture
{
public:
	uint32_t              field_0x0;
	uint32_t              field_0x4;
	long                  Index;
	GESTURE_TYPE          Type;
	SPELL_SEED_TYPE       SpellSeed;
	LEASH_TYPE            Leash;
	POWER_UP_TYPE         PowerUp;
	AnimatedGesture*      Gesture;
	LH3DSprite*           DotSprite;
	LH3DSprite*           GestureSprite;
	LH3DMaterial*         GestureMaterial;
	uint32_t              Colour;
	uint32_t              DotColour;
	GESTURE_DISPLAY_ORDER Order;
	float                 Duration;
	float                 Phase;
	float                 Time;
	LHPoint               TopLeft;
	LHPoint               BottomRight;

	// BW1W120 0068af90 BW1M119 0140fa70
	DisplayGesture();
	// BW1W120 0068b060 BW1M119 inlined
	~DisplayGesture();

	// BW1W120 0068b380 BW1M119 0140f700
	void Init(long index, GESTURE_TYPE type, GESTURE_DISPLAY_ORDER order, SPELL_SEED_TYPE spell_seed,
	          POWER_UP_TYPE power_up, LEASH_TYPE leash);
	// BW1W120 0068b0a0 BW1M119 inlined
	void SetIndex(long index);
	// BW1W120 0068b480 BW1M119 0140efa0
	void Draw();
	// BW1W120 0068b7e0 BW1M119 0140e350
	void DrawSpellSeedOrLeash(SPELL_SEED_TYPE spell_seed, LEASH_TYPE leash);
	// BW1W120 0068a6c0 BW1M119 01410230
	void DrawBackground();
	// BW1W120 0068bfc0 BW1M119 inlined
	void DrawDot(float phase);
	// BW1W120 0068b420 BW1M119 inlined
	void GetScreenPoint(const LHPoint& fraction, LHPoint* point);

	// BW1W120 0068aed0 BW1M119 inlined
	static void GetRectangle(long index, LHPoint* top_left, LHPoint* bottom_right);
};

class DisplayGestures
{
public:
	// BW1W120 00c02710 BW1M119 0198a1b8
	static float Fade;
	// BW1W120 00c02714 BW1M119 016d4d44
	static float FadeInSpeed;
	// BW1W120 00c02718 BW1M119 016d4d3c
	static float FadeOutSpeed;
	// BW1W120 00d4eac8 BW1M119 01b42848
	static GJVector<DisplayGesture*> Gestures;
	// BW1W120 00d4e940 BW1M119 01b426c8
	static LookingForArray CurrentLookingFor;

	// BW1W120 0068aba0 BW1M119 010887e0
	static void SetLookingFor(const LookingForArray& looking_for);
	// BW1W120 0068ab70 BW1M119 inlined
	static void UpdateIndices();
	// BW1W120 0068add0 BW1M119 inlined
	static void ClearGestures();
	// BW1W120 0068aa60 BW1M119 01017f70
	static void AddDrawingAll();
	// BW1W120 0068aa10 BW1M119 0140ffd0
	static void OnClearMap();
};

#endif /* BW1_DECOMP_PSYS_GESTURE_INCLUDED_H */
