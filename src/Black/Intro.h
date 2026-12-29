#ifndef BW1_DECOMP_INTRO_INCLUDED_H
#define BW1_DECOMP_INTRO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

#include <re_common.h> /* For bool32_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#define INTRO_MISC_PATH       "Data\\MISC\\"
#define INTRO_HAND_MESH_PATH  INTRO_MISC_PATH "hand_intro.l3d"
#define INTRO_HAND_ANIM_PATH  INTRO_MISC_PATH "hand_intro.anm"
#define INTRO_HAND_ANIM2_PATH INTRO_MISC_PATH "hand_intro2.anm"

#define INTRO_STATE_NONE              -1
#define INTRO_HAND_RELEASE_CYCLE_TIME 2379
#define INTRO_HAND_DELAY              1000

#define PETIT_NAVIRE_SAILOR_ANIM_COUNT 3
#define PETIT_NAVIRE_SMOKE_COUNT       5

#define PETIT_NAVIRE_LAUNCH_ANIM_PATH    INTRO_MISC_PATH "Boat1.anm"
#define PETIT_NAVIRE_SAIL_AWAY_ANIM_PATH INTRO_MISC_PATH "Boat2.anm"
#ifdef VERSION_BW1WCI
#define PETIT_NAVIRE_BOAT_LAUNCH_ANIM_PATH INTRO_MISC_PATH "Boat3.anm"
#define PETIT_NAVIRE_BOAT_CRASH_ANIM_PATH  INTRO_MISC_PATH "Boat4.anm"
#define PETIT_NAVIRE_BOAT_CRASH2_ANIM_PATH INTRO_MISC_PATH "Boat5.anm"
#endif

#define PETIT_NAVIRE_PUSH_TIME               3000
#define PETIT_NAVIRE_LAUNCH_END_FRAMES       400
#define PETIT_NAVIRE_SAIL_AWAY_TIME          60000
#define PETIT_NAVIRE_SAIL_SPEED              5.0f
#define PETIT_NAVIRE_MILLISECONDS_PER_SECOND 1000.0f
#define PETIT_NAVIRE_SMOKE_PUFF_COUNT        2
#define PETIT_NAVIRE_SAILOR_COUNT            5
#define PETIT_NAVIRE_SAILOR_RELEASE_FRAME    850
#define PETIT_NAVIRE_SMOKE_PERIOD            6000
#define PETIT_NAVIRE_SMOKE_FRAME             49
#define PETIT_NAVIRE_BOAT_COLOR              0xff303070
#define PETIT_NAVIRE_SMOKY_STUFF_TYPE        0

#ifdef VERSION_BW1WCI
#define ANDY_EYE_TEXTURE_PATH  ".\\Data\\Textures\\AndyEye.raw"
#define ANDY_EYE_SPRITE_COUNT  3
#define ANDY_EYE_NEAR_CLIPPING 0.01f
#define ANDY_EYE_ZOOM_TIME     7000.0f
#define ANDY_EYE_PERIOD        0x3fff

#define BLURRY_ANDY_TEXTURE_PATH       ".\\Data\\Textures\\misc0.raw"
#define BLURRY_ANDY_SPRITE_COUNT       60
#define BLURRY_ANDY_FIXED_SPRITE_COUNT 2
#define BLURRY_ANDY_LIFETIME           1000
#endif

class CheveauxDeFeu;
class LH3DObject;
struct LH3DAnim;
struct LH3DDynamicShadow;
struct LH3DMaterial;
struct LH3DMesh;
struct LH3DSprite;

class Intro
{
public:
	// BW1W120 00d19c94 BW1M119 01b1de5c
	static bool32_t HandAnimFinished;
	// BW1W120 00bf2af4 BW1M119 019792e8
	static float HandScale;
	// BW1W120 00bf2afc BW1M119 01979330
	static long State;
	// BW1W120 00d19a28 BW1M119 01b1de44
	static LHPoint FireBallPos;
	// BW1W120 00d19a38 BW1M119 01b1de50
	static LHPoint HandPos;
	// BW1W120 00d19c88 BW1M119 01b1de68
	static CheveauxDeFeu* FireBall;
	// BW1W120 00d19c8c BW1M119 01b1de64
	static LH3DMaterial* FireBallMaterial;
	// BW1W120 00d19c90 BW1M119 01b1de60
	static bool32_t CameraFollowFireBall;
	// BW1W120 00d19c98 BW1M119 01b1de40
	static LH3DObject* Hand;
	// BW1W120 00d19c9c BW1M119 01b1de3c
	static LH3DMesh* HandMesh;
	// BW1W120 00d19ca0 BW1M119 01b1de38
	static LH3DAnim* HandAnim;
	// BW1W120 00d19ca4 BW1M119 01b1de34
	static bool32_t HandActivated;
	// BW1W120 00d19ca8 BW1M119 null
	static float HandAngle;
	// BW1W120 00d19cac BW1M119 null
	static long HandTime;
	// BW1W120 00d19cb0 BW1M119 null
	static long HandDelay;

	// BW1W120 005df640 BW1M119 01018e00
	static void Process();
	// BW1W120 005dfc40 BW1M119 013796a0
	static void ReleaseAll();
	// BW1W120 005df9c0 BW1M119 013797c0
	static void Create(long type);
	// BW1W120 005dfce0 BW1M119 01091e20
	static void SetPosKiddos(LHPoint* pos);
};

// BW1W120 00d19c34 BW1M119 01b1dfb0
extern bool32_t IntroActive;

enum PETIT_NAVIRE_TYPE
{
	PETIT_NAVIRE_TYPE_LAUNCH = 0,
	PETIT_NAVIRE_TYPE_SAIL_AWAY = 1,
#ifdef VERSION_BW1WCI
	PETIT_NAVIRE_TYPE_BOAT_ARRIVAL = 2,
	PETIT_NAVIRE_TYPE_BOAT_LAUNCH = 11,
	PETIT_NAVIRE_TYPE_BOAT_CRASH = 12,
	PETIT_NAVIRE_TYPE_BOAT_CRASH2 = 13,
#endif
};

class PetitNavire
{
public:
	// BW1W120 00d19cb4 BW1M119 01b1de24
	// BW1WCI 00d97f4c BW1MCI119 01bb6c38
	static PetitNavire* Current;

	LH3DAnim* LaunchAnim;                                  /* 0x00 */
	LH3DAnim* SailAwayAnim;                                /* 0x04 */
	LH3DAnim* PushAnim;                                    /* 0x08 */
	LH3DAnim* SailorAnims[PETIT_NAVIRE_SAILOR_ANIM_COUNT]; /* 0x0c */
	LH3DAnim* TitanicAnim;                                 /* 0x18 */
	LH3DAnim* SittingAnim;                                 /* 0x1c */
	LH3DAnim* ScrubbingAnim;                               /* 0x20 */
#ifdef VERSION_BW1WCI
	LH3DAnim* BoatLaunchAnim;
	LH3DAnim* BoatCrashAnim;
#endif
	long               Frame;                                /* 0x24 */
	LH3DObject*        Boat;                                 /* 0x28 */
	LH3DDynamicShadow* Shadow;                               /* 0x2c */
	long               Type;                                 /* 0x30 */
	long               Timer;                                /* 0x34 */
	long               SmokeTimer;                           /* 0x38 */
	LH3DObject*        Sailor;                               /* 0x3c */
	LH3DObject*        Cow;                                  /* 0x40 */
	LH3DObject*        GrainPile;                            /* 0x44 */
	bool32_t           Pushing;                              /* 0x48 */
	LH3DSprite*        Smoke;                                /* 0x4c */
	long               SmokeTimes[PETIT_NAVIRE_SMOKE_COUNT]; /* 0x50 */
	long               LastFrame;                            /* 0x64 */

	// BW1W120 005e1020 BW1M119 01377830
	// BW1WCI 005f68a0 BW1MCI119 0139c630
	PetitNavire(long type);
	// BW1W120 005e13c0 BW1M119 013776a0
	// BW1WCI 005f6cc0 BW1MCI119 0139c460
	~PetitNavire();
	// BW1W120 005dff20 BW1M119 01379010
	// BW1WCI 005f53d0 BW1MCI119 0139e170
	void PreDraw();
	// BW1W120 005e03f0 BW1M119 01377e30
	// BW1WCI 005f5ab0 BW1MCI119 0139ccf0
	void PostDraw();
};

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
static_assert(sizeof(PetitNavire) == 0x68, "Data type is of wrong size");
#endif

#ifdef VERSION_BW1WCI
static_assert(sizeof(PetitNavire) == 0x70, "Data type is of wrong size");

class AndyEye
{
public:
	// BW1WCI 00d97f54 BW1MCI119 01bb6c04
	static AndyEye* Current;

	LH3DMaterial* Material;   /* 0x0 */
	LH3DSprite*   Sprites;    /* 0x4 */
	long          Timer;      /* 0x8 */
	bool32_t      Active;     /* 0xc */
	float         ZoomAmount; /* 0x10 */
	bool          Zoom;       /* 0x14 */

	// BW1WCI 005f6f30 BW1MCI119 0139bf10
	AndyEye();
	// BW1WCI 005f6fd0 BW1MCI119 0139be90
	void Release();
	// BW1WCI 005f7000 BW1MCI119 0139bb00
	void Draw();
};
static_assert(sizeof(AndyEye) == 0x18, "Data type is of wrong size");

class BlurryAndy
{
public:
	LH3DSprite* Sprites;                          /* 0x0 */
	bool32_t    Active[BLURRY_ANDY_SPRITE_COUNT]; /* 0x4 */
	long        Times[BLURRY_ANDY_SPRITE_COUNT];  /* 0xf4 */
	float       Angles[BLURRY_ANDY_SPRITE_COUNT]; /* 0x1e4 */
	float       Size;                             /* 0x2d4 */
	long        CreateTimer;                      /* 0x2d8 */

	// BW1WCI 005f7340 BW1MCI119 0139b9b0
	BlurryAndy();
	// BW1WCI 005f73e0 BW1MCI119 0139b910
	~BlurryAndy();
	// BW1WCI 005f7400 BW1MCI119 0139b7c0
	void Init(long index, LHPoint* pos, float size);
	// BW1WCI 005f74c0 BW1MCI119 0139b5b0
	void Draw(long index);
	// BW1WCI 005f75d0 BW1MCI119 0139b4d0
	void CreateOne(LHPoint* pos, float size);
	// BW1WCI 005f7640 BW1MCI119 0139b430
	void DrawAll();
};
static_assert(sizeof(BlurryAndy) == 0x2dc, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_INTRO_INCLUDED_H */
