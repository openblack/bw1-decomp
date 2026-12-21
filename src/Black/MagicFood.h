#ifndef BW1_DECOMP_MAGIC_FOOD_INCLUDED_H
#define BW1_DECOMP_MAGIC_FOOD_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum IMPRESSIVE_TYPE */

#include "PileFood.h" /* For struct PileFood */

// Forward Declares

class Base;
class Creature;
class GMagicInfo;
class GPotInfo;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
struct MapCoords;
class MultiMapFixed;
class Object;
class Pot;

class MagicResource
{
public:
	// BW1W120 005fa8b0 BW1M119 013b41d0
	static Pot* Create(const MapCoords& coords, GPlayer* player, RESOURCE_TYPE type, unsigned long amount,
	                   MultiMapFixed* parent);
};

class MagicFood : public PileFood
{
public:
	GPlayer* Player; /* 0xbc */

	// Override methods

	// BW1W120 005fa9c0 BW1M119 013b3fa0
	virtual ~MagicFood();
	// BW1W120 005fa970 BW1M119 013b3c90
	virtual void SetPlayer(GPlayer* player) { Player = player; }
	// BW1W120 005fa980 BW1M119 013b3cd0
	virtual GPlayer* GetPlayer() { return Player; }
	// BW1W120 005fa990 BW1M119 013b3d10
	virtual IMPRESSIVE_TYPE GetImpressiveType() { return IMPRESSIVE_TYPE_MAGIC_FOOD; }
	// BW1W120 005fa9a0 BW1M119 013b3d50
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_MAGIC_FOOD; }
	// BW1W120 005fa9b0 BW1M119 013b3d90
	virtual char* GetDebugText() { return "MagicFood:"; }
	// BW1W120 005fab00 BW1M119 013b3e60
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 005fab40 BW1M119 013b3dd0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 004e4a20 BW1M119 015ec0b0
	virtual bool32_t IsAFoodPileOutsideStoragePit(Creature* creature);
	// BW1W120 005faab0 BW1M119 013b3ef0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);

	// BW1W120 005fa950 BW1M119 013b4160
	MagicFood();
	// BW1W120 005fa9f0 BW1M119 013b4030
	MagicFood(const MapCoords& coords, GPlayer* player, uint32_t resource, MultiMapFixed* parent,
	          bool32_t create_reaction);
	// BW1W120 005faa80 BW1M119 inlined
	void SetToZero();
	// BW1W120 005faa90 BW1M119 inlined
	static const GPotInfo* GetInfo();
#ifndef VERSION_BW1W100
	// BW1W120 005faaa0 BW1M119 null
	GMagicInfo* GetMagicInfo();
#endif
	// BW1W120 005faae0 BW1M119 inlined
	float GetMagicFoodScale();
#ifndef VERSION_BW1W100
	// BW1W120 005faaf0 BW1M119 null
	uint32_t GetMagicFoodAmount();
#endif
};

#endif /* BW1_DECOMP_MAGIC_FOOD_INCLUDED_H */
