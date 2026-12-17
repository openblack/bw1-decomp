#ifndef BW1_DECOMP_FALLING_SPELL_INCLUDED_H
#define BW1_DECOMP_FALLING_SPELL_INCLUDED_H

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHCoordF.h>  /* For struct LHCoordF */
#include <Lionhead/LH3DLib/development/LHPoint.h>   /* For struct LHPoint */
#include <Lionhead/LH3DLib/development/LHRandom.h>  /* For Random */

#include <minmax.h> /* For min */
#include <stdint.h> /* For uint32_t */

#include "Creature3D.h" /* For class LH3DCreature */

class Base;
class CreatureFalling;
struct HandGlows;
struct LH3DCamera;
struct LH3DSprite;

enum FALLING_SPELL_STAGE
{
	FALLING_SPELL_STAGE_WAITING,
	FALLING_SPELL_STAGE_FALLING,
	FALLING_SPELL_STAGE_GLOWING,
	FALLING_SPELL_STAGE_FADING_OUT,
	FALLING_SPELL_STAGE_FINISHED,
};

enum FALLING_SPELL_SOUND_STAGE
{
	FALLING_SPELL_SOUND_STAGE_SILENT,
	FALLING_SPELL_SOUND_STAGE_RUMBLE,
	FALLING_SPELL_SOUND_STAGE_SPELL,
	FALLING_SPELL_SOUND_STAGE_CREED,
};

#define FALLING_SPELL_VIDEO_PATH  "data\\spells\\fall\\fall.bik"
#define FALLING_SPELL_CAMERA_PATH "data\\spells\\fall\\fall.cm2"

#define FALLING_SPELL_SPRITE_COUNT 16
#define LIGHT_BURST_RAY_COUNT      64

#define FALLING_SPELL_SPELL_SAMPLE_1 56
#define FALLING_SPELL_SPELL_SAMPLE_2 30

#define FALLING_SPELL_FALL_START_FRAME        0x348a
#define FALLING_SPELL_RUMBLE_START_FRAME      0x442a
#define FALLING_SPELL_HAND_GLOW_1_END_FRAME   0x4b96
#define FALLING_SPELL_GLOW_START_FRAME        0x9376
#define FALLING_SPELL_FADE_OUT_FRAME          0xab7c
#define FALLING_SPELL_SPELL_SOUND_FRAME       0x4bfa
#define FALLING_SPELL_CREED_SOUND_FRAME       0x7ba2
#define FALLING_SPELL_SPARKLE_START_FRAME     0x4c5e
#define FALLING_SPELL_SPARKLE_END_FRAME       0x6ad6
#define FALLING_SPELL_FADE_IN_END_FRAME       0x4bfa
#define FALLING_SPELL_FADE_IN_LENGTH          0x316
#define FALLING_SPELL_HAND_GLOW_1_START_FRAME 0x3fde
#define FALLING_SPELL_HAND_GLOW_1_PEAK_FRAME  0x43c6
#define FALLING_SPELL_HAND_GLOW_2_START_FRAME 0x7ba2
#define FALLING_SPELL_HAND_GLOW_2_PEAK_FRAME  0x7f8a
#define FALLING_SPELL_HAND_GLOW_3_START_FRAME 0x4330
#define FALLING_SPELL_HAND_GLOW_3_PEAK_FRAME  0x4718
#define FALLING_SPELL_HAND_GLOW_3_END_FRAME   0x4ee8
#define FALLING_SPELL_HAND_GLOW_4_START_FRAME 0x8e94
#define FALLING_SPELL_HAND_GLOW_4_PEAK_FRAME  0x927c

struct FallingSpellParticle
{
	FallingSpellParticle()
	{
		int shade = (int)Random(16.0f, 100.0f);
		int red = min(LH3D_COLOR_CHANNEL_MAX, shade * 2);
		Colour = (red << 16) | (shade << 8) | (shade / 3);
		Pos.x = Random(-0.1f, 1.1f);
		Pos.y = Random(-0.1f, 1.1f);
		Depth = Random(5.0f, 25.0f);
		Fade = 1.0f - Pos.Y() + 1.0f;
		Size = Random(4.0f, 8.0f);
		Speed = Random(-2.0f, 2.0f);
		Life = 0;
	}

	LHCoordF Pos;    /* 0x0 */
	float    Depth;  /* 0x8 */
	float    Size;   /* 0xc */
	float    Life;   /* 0x10 */
	float    Speed;  /* 0x14 */
	float    Fade;   /* 0x18 */
	uint32_t Colour; /* 0x1c */
};

class LightBurst
{
public:
	LightBurst() { Init(); }

	float Speed[0x40]; /* 0x0 */
	float Angle[0x40]; /* 0x100 */
	float Drift[0x40]; /* 0x200 */
	float Spin[0x40];  /* 0x300 */

	// BW1W120 00525d30 BW1M119 010d43e0
	void Init();
	// BW1W120 00525df0 BW1M119 010d4010
	void Draw(float x, float y, float depth, float size, float angle, float spin, const LH3DColor& colour);
};

class FallingSpell
{
public:
	bool32_t                  Active;      /* 0x0 */
	CreatureFalling*          Creature;    /* 0x4 */
	LH3DCamera*               Camera;      /* 0x8 */
	int                       LastFrame;   /* 0xc */
	LHPoint                   SavedSun;    /* 0x10 */
	bool32_t                  ParticlesOn; /* 0x1c */
	int                       Stage;       /* 0x20 */
	FALLING_SPELL_SOUND_STAGE SoundStage;  /* 0x24 */
	float                     GlowFade;    /* 0x28 */
	float                     GlowTime;    /* 0x2c */
	float                     GlowSize;    /* 0x30 */
	LH3DSprite*               Sprites;     /* 0x34 */
	FallingSpellParticle*     Particles;   /* 0x38 */
	LightBurst*               Burst;       /* 0x3c */

	// BW1W120 00527240 BW1M119 010d2740
	FallingSpell();
	// BW1W120 00527250 BW1M119 010d26b0
	~FallingSpell();
	// BW1W120 00526060 BW1M119 010d3a10
	void Init();
	// BW1W120 005264a0 BW1M119 010d3880
	void Close();
	// BW1W120 00526e00 BW1M119 010d2780
	void Update();
	// BW1W120 005267d0 BW1M119 010d2cc0
	void Draw();
	// BW1W120 00526530 BW1M119 010d34c0
	void DrawGlow();
	// BW1W120 00526480 BW1M119 010d39b0
	static void __stdcall glowcb(void* data);
};
static_assert(sizeof(FallingSpell) == 0x40, "Data type is of wrong size");
static_assert(sizeof(LightBurst) == 0x400, "Data type is of wrong size");

#endif /* BW1_DECOMP_FALLING_SPELL_INCLUDED_H */
