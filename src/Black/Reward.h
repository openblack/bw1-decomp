#ifndef BW1_DECOMP_REWARD_INCLUDED_H
#define BW1_DECOMP_REWARD_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include "BaseInfo.h"          /* For struct GBaseInfo */
#include "GameLandConstants.h" /* For GAME_NUM_CAMPAIGN_LANDS */
#include "MobileObject.h"      /* For struct MobileObject */
#include "InfoLoaders.h"       /* For INFO_DATA_BLOCK */

// Forward Declares

class Town;
class Base;
class SpellSeedGraphic;
struct LH3DAnim;
struct LH3DMesh;
struct LH3DSprite;
class GInterfaceStatus;
class GPlayer;
class GRewardInfo;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct MapCoords;
class Object;

#define REWARD_ANIM_PATH         "Data\\MISC\\coffre.anm"
#define REWARD_CLOSED_MESH_PATH  "Data\\MISC\\chest0.l3d"
#define REWARD_OPEN_MESH_PATH    "Data\\MISC\\coffre.l3d"
#define REWARD_GLOW_PRIMITIVE    7
#define REWARD_OPEN_DURATION     200
#define REWARD_DUST_SPRITE_COUNT 27
#define REWARD_DUST_TIME         2500
#define REWARD_SEED_HEIGHT       2.0f
#define REWARD_GESTURE_SCALE     30.0f
#define REWARD_MAX_TOWN_SPELLS   6
#define REWARD_WEIGHT            789.0f
#define REWARD_FALL_HEIGHT       150.0f
#define REWARD_FALL_SPEED        50.0f
#define REWARD_LAND_SHAKE_RADIUS 200.0f
#define REWARD_LAND_SHAKE_TIME   400

enum REWARD_STATE
{
	REWARD_STATE_FALLING = 0,
	REWARD_STATE_LANDED = 1,
	REWARD_STATE_OPENED = 2,
};

class Reward : public MobileObject
{
public:
	// BW1W120 006e6890 BW1M119 01090310
	static void ProcessList();
	// BW1W120 006e6770 BW1M119 01019ed0
	static void DrawAll();

	// BW1W120 00d55994
	static LH3DAnim* OpenAnim;
	// BW1W120 00d55998
	static LH3DMesh* ClosedMesh;
	// BW1W120 00d5599c
	static LH3DMesh* OpenMesh;
	// BW1W120 00d559a0
	static Reward* FirstDrawn;

	SpellSeedGraphic* SeedGraphic;
	GPlayer*          Player;
	int               OpenTimeLeft;
	Town*             town;
	float             Alignment;
	uint32_t          Active;
	uint32_t          field_0x80;
	REWARD_STATE      State;
	bool32_t          Landed;
	bool32_t          InsertPending;
	float             FallTime;
	Reward*           NextDrawn;
	int               LastDrawnFrame;
	float             SavedValue;
	LH3DSprite*       DustSprites;
	int               DustTimeLeft;

	// Override methods

	// BW1W120 006e5690 BW1M119 01144bf0
	virtual ~Reward();
	// BW1W120 006e5c10 BW1M119 011440d0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 006e5cb0 BW1M119 01144060
	virtual GPlayer* GetPlayer();
	// BW1W120 006e5680 BW1M119 01141c20
	virtual char* GetDebugText();
	// BW1W120 006e6c70 BW1M119 01141cb0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006e69c0 BW1M119 01142030
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 006e5670 BW1M119 01141be0
	virtual uint32_t GetSaveType();
	// BW1W120 006e6f00 BW1M119 01141c60
	virtual void ResolveLoad();
	// BW1W120 006e6990 BW1M119 01142470
	virtual void PhysicsEditorCreate(int param_1);
	// BW1W120 006e69b0 BW1M119 011423e0
	virtual uint32_t GetOverwriteTapToolTip();
	// BW1W120 006e5650 BW1M119 01141b80
	virtual bool32_t IsReward() const;
	// BW1W120 006e5660 BW1M119 01141bb0
	virtual bool32_t IsActive() const;
	// BW1W120 006e5ca0 BW1M119 01144090
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 006e68f0 BW1M119 01142500
	virtual uint32_t Process();
	// BW1W120 006e6380 BW1M119 01143150
	virtual void Draw();
	// BW1W120 006e6880 BW1M119 01142780
	virtual float GetWeight();
	// BW1W120 006e59b0 BW1M119 01144290
	virtual void CallVirtualFunctionsForCreation(const MapCoords& param_1);
	// BW1W120 006e69a0 BW1M119 01142420
	virtual bool32_t ValidForPlaceInHand(GInterfaceStatus* param_1);
	// BW1W120 006e5cc0 BW1M119 01143f90
	virtual uint32_t InterfaceValidToTap(GInterfaceStatus* status);
	// BW1W120 006e5d00 BW1M119 011431a0
	virtual uint32_t InterfaceTap(GInterfaceStatus* param_1);
	// BW1W120 006e6980 BW1M119 011424b0
	virtual bool32_t CanBecomeAPhysicsObject();

	// BW1W120 006e5620 BW1M119 01144cd0
	Reward();
	// BW1W120 006e5830 BW1M119 011447f0
	Reward(const MapCoords& coords, const GRewardInfo* info, GPlayer* player, float y_angle, float scale, Town* town);
	// BW1W120 006e5710 BW1M119 011449b0
	void Swap3DObject();
	// BW1W120 006e64c0 BW1M119 01142a60
	void ProcessDrawing();
	// BW1W120 006e67a0 BW1M119 011427c0
	void DrawDust();
	// BW1W120 006e6470 BW1M119 01142fb0
	float GetAltitutdFalling(float time);
	// BW1W120 006e6390 BW1M119 inlined
	float GetAngleFalling(float time);
	// BW1W120 006e63c0 BW1M119 01143050
	void ProcessReachFloor();
	// BW1W120 inlined BW1M119 014f8190
	const GRewardInfo* GetInfo() { return (const GRewardInfo*)info; }
	// BW1W120 006e58c0 BW1M119 01144650
	static Reward* Create(const MapCoords& coords, const GRewardInfo* info, GPlayer* player, bool32_t landed,
	                      float saved_value, float unused, Town* town);
};

class GRewardProgress : public GBaseInfo
{
public:
	MAGIC_TYPE MagicType;
	bool32_t   AvailableOnLand[GAME_NUM_CAMPAIGN_LANDS]; /* 0x14 */

	// BW1W120 00d55468
	static GRewardProgress InfosGood[REWARD_INFO_PROGRESS_GOOD_LAST];
	// BW1W120 00d506c8
	static GRewardProgress InfosEvil[REWARD_INFO_PROGRESS_EVIL_LAST];

	// BW1W120 inlined BW1M119 01144e10
	static GRewardProgress* GetInfoGood() { return InfosGood; }
	// BW1W120 inlined BW1M119 01144d60
	static GRewardProgress* GetInfoEvil() { return InfosEvil; }

	// Override methods

	// BW1W120 006e5520 BW1M119 01145010
	virtual GBaseInfo* GetBaseInfo(uint32_t& param_1);

	// TODO(#377): The original declared this class in reward.h.
	INFO_DATA_BLOCK(MagicType, AvailableOnLand)
	INFO_ROOT_LOADERS(15, "reward.h")
};

static_assert(sizeof(GRewardProgress) == 0x2c, "GRewardProgress size is incorrect");

#endif /* BW1_DECOMP_REWARD_INCLUDED_H */
