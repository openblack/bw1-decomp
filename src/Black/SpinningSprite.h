#ifndef BW1_DECOMP_SPINNING_SPRITE_INCLUDED_H
#define BW1_DECOMP_SPINNING_SPRITE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <windows.h>
#include <mmsystem.h> /* For timeGetTime */

#include <Lionhead/LH3DLib/development/LH3DSprite.h> /* For struct LH3DSprite */
#include <Lionhead/LH3DLib/development/LHPoint.h>    /* For struct LHPoint */

#ifdef VERSION_BW1W130
#define SPINNING_SPRITE_TEXTURE_PATH "data\\Textures\\P5Finger.raw"

#define SPINNING_SPRITE_FINGER_COUNT         5
#define SPINNING_SPRITE_FINGER_SIZE          0.3f
#define SPINNING_SPRITE_FINGER_DISTANCE      10.0f
#define SPINNING_SPRITE_FINGER_BOTTOM_MARGIN 20.0f

enum SPINNING_SPRITE_FINGER_FRAME
{
	SPINNING_SPRITE_FINGER_FRAME_RELEASED = 0,
	SPINNING_SPRITE_FINGER_FRAME_CLICKED = 1,
};
#else
#define SPINNING_SPRITE_TEXTURE_PATH "data\\Textures\\GatheringText.raw"

#define SPINNING_SPRITE_MIN_TURN 0.1f
#endif

#define SPINNING_SPRITE_FRAME          3
#define SPINNING_SPRITE_FRAMES_PER_ROW 4

// Forward Declares

struct LH3DMaterial;
struct LH3DTexture;

class SpinningSprite
{
public:
	uint32_t     field_0x0;
	uint32_t     field_0x4;
	float        Angle;
	bool         Initialised;
	LH3DTexture* Texture;
#ifdef VERSION_BW1W130
	LH3DMaterial* Material;
	float         StartTime;
	float         SecondsPerTurn;
	LHPoint       CameraPosition;
	LHPoint       CameraTarget;
	LH3DSprite*   Fingers[SPINNING_SPRITE_FINGER_COUNT];
#else
	LH3DSprite*   Sprite;
	LH3DMaterial* Material;
	float         StartTime;
	float         SecondsPerTurn;
#endif

	// BW1W120 0072de30 BW1M119 null
	SpinningSprite();
	// BW1W120 0072de50 BW1M119 null
	~SpinningSprite();

	// BW1W120 0072de70 BW1M119 null
	void Draw();
	// BW1W120 0072dff0 BW1M119 null
	void Init();
	// BW1W120 0072e0a0 BW1M119 null
	void Release();

#ifdef VERSION_BW1W130
	// BW1W120 null BW1M119 null
	void SetPosition(int finger, const LHPoint& position)
	{
		Fingers[finger]->pos.x = position.x;
		Fingers[finger]->pos.y = position.y;
		Fingers[finger]->pos.z = position.z;
	}
#else
	// BW1W120 inlined BW1M119 null
	void SetPosition(const LHPoint& position)
	{
		Sprite->pos.x = position.x;
		Sprite->pos.y = position.y;
		Sprite->pos.z = position.z;
	}

	// BW1W120 inlined BW1M119 null
	float GetTurn() { return SecondsPerTurn == 0.0f ? 0.0f : (timeGetTime() / 1000.0f - StartTime) / SecondsPerTurn; }
#endif
};
#ifdef VERSION_BW1W130
static_assert(sizeof(SpinningSprite) == 0x4c, "Data type is of wrong size");
#else
static_assert(sizeof(SpinningSprite) == 0x24, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_SPINNING_SPRITE_INCLUDED_H */
