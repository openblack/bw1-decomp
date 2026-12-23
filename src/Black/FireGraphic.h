#ifndef BW1_DECOMP_FIRE_GRAPHIC_INCLUDED_H
#define BW1_DECOMP_FIRE_GRAPHIC_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LHMatrix.h> /* For struct LHMatrix */
#include <Lionhead/LH3DLib/development/LHPoint.h>  /* For struct LHPoint */

#include "GJBaseUtils.h"  /* For class GJDoubleLinkList */
#include "PSysBase.h"     /* For struct PSysBase */
#include "PSysLightMap.h" /* For class PSysLightMap */

// Forward Declares

class Base;
class FireEffect;
class GameThing;

#define FIRE_LIGHT_MAP_PATH           ".\\data\\spells\\lightmaps\\S_LMFireBall.raw"
#define FIRE_FLAME_TEXTURE_PATH       ".\\data\\textures\\S_Fire.raw"
#define FIRE_STEAM_SMOKE_TEXTURE_PATH ".\\data\\textures\\S_SpriteSheet3.raw"

#define FIRE_GRAPHIC_NEVER_UPDATED 0xffffffff

class FireGraphic : public PSysBase
{
public:
	class SpritePos : public PSysBase
	{
	public:
		// Override methods

		// BW1W120 00731a90 BW1M119 01158ae0
		virtual ~SpritePos();

		SpritePos* Previous;
		SpritePos* Next;
		LHPoint    Pos;
		float      Size; /* 0x28 */
		float      Age;
		uint8_t    Alpha; /* 0x30 */
		int        BoneIndex;
		LHPoint    Velocity; /* 0x38 */
		float      Scale;
	};

	PSysLightMap                LightMap;
	FireEffect*                 Fire;
	float                       FlamesToEmit; /* 0x38 */
	int                         FlamesEmitted;
	float                       SteamToEmit; /* 0x40 */
	int                         SteamEmitted;
	int                         SteamStartTurn; /* 0x48 */
	float                       SteamStartTemperature;
	float                       SmokeToEmit; /* 0x50 */
	int                         SmokeEmitted;
	int                         SmokeStartTurn; /* 0x58 */
	LHPoint                     SmokePos;
	int                         SmokeBoneIndex; /* 0x68 */
	int                         MaxFlames;
	float                       FlameScale; /* 0x70 */
	LHMatrix                    Matrix;
	float                       Scale; /* 0xa4 */
	bool                        ExplosionStarted;
	uint32_t                    LastUpdateTurn; /* 0xac */
	float                       LastFireFraction;
	uint8_t                     field_0xb4;
	uint8_t                     MorphWithLand : 1; /* 0xb5 */
	uint8_t                     FlamesDrawn : 1;
	uint8_t                     SmokeDrawn : 1;
	uint8_t                     SteamDrawn : 1;
	uint8_t                     LightDrawn : 1;
	GJDoubleLinkList<SpritePos> Flames; /* 0xb8 */
	GJDoubleLinkList<SpritePos> Steam;  /* 0xc0 */
	GJDoubleLinkList<SpritePos> Smoke;  /* 0xc8 */

	// Override methods

	// BW1W120 007313c0 BW1M119 01153890
	virtual ~FireGraphic();

	// BW1W120 00731160 BW1M119 inlined
	static FireGraphic* Create(FireEffect* fire);

	// BW1W120 007311a0 BW1M119 01153970
	FireGraphic(FireEffect* fire);

	// Non-virtual methods

	// BW1W120 00731460 BW1M119 01153770
	void SetToZero();
	// BW1W120 007314e0 BW1M119 011536a0
	void PlaySteamSound();
	// BW1W120 00731560 BW1M119 01153390
	void Update(FireEffect* fire, float dt);
	// BW1W120 007317f0 BW1M119 01153020
	void UpdateFlames(FireEffect* fire, float dt);
	// BW1W120 00731ab0 BW1M119 01152b50
	void UpdateSteam(FireEffect* fire, float dt);
	// BW1W120 00731e50 BW1M119 01152570
	void UpdateSmoke(FireEffect* fire, float dt);
	// BW1W120 007321b0 BW1M119 011524e0
	long FireGetOffsetFromAge(float age);
	// BW1W120 007321e0 BW1M119 01152460
	long SteamGetOffsetFromAge(float age);
	// BW1W120 00732200 BW1M119 011523f0
	void Draw();
	// BW1W120 00732220 BW1M119 01152110
	void DrawFlames();
	// BW1W120 007323f0 BW1M119 01151f10
	void DrawSteam();
	// BW1W120 007324e0 BW1M119 01151bc0
	void DrawSmoke();
	// BW1W120 007325d0 BW1M119 01151ad0
	void AddDrawing();
};
static_assert(sizeof(FireGraphic::SpritePos) == 0x48, "Data type is of wrong size");
static_assert(sizeof(FireGraphic) == 0xd0, "Data type is of wrong size");

#endif /* BW1_DECOMP_FIRE_GRAPHIC_INCLUDED_H */
