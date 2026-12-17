#ifndef BW1_DECOMP_LEASH_STATUS_INCLUDED_H
#define BW1_DECOMP_LEASH_STATUS_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h> /* For enum LEASH_TYPE */

#include "GameThing.h" /* For struct GameThing */

// Forward Declares

class Base;
class GInterfaceStatus;
class GPlayer;
class GameOSFile;
class GameThingWithPos;

class Creature;

class GLeashStatus : public GameThing
{
public:
	bool32_t          Activated;
	bool32_t          LeashWorks;
	LEASH_TYPE        LeashType;
	float             AppliedForce;
	GameThingWithPos* ObjectAttachedTo;
	float             HalfLeashLength;
	float             LeashLength;
	uint8_t           player_number;
	uint32_t          field_0x34;
	GInterfaceStatus* InterfaceStatus;

	// Override methods

	// BW1W120 005db940 BW1M119 01382a70
	virtual ~GLeashStatus();
	// BW1W120 005e7630 BW1M119 01382c20
	virtual GPlayer* GetPlayer();
	// BW1W120 005e7430 BW1M119 01382c80
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 005e7230 BW1M119 01382f70
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 005db930 BW1M119 01382b00
	virtual uint32_t GetSaveType();
	// BW1W120 005e71d0 BW1M119 01383280
	virtual void SaveExtraData(GameOSFile& file);
	// BW1W120 005e7650 BW1M119 01382be0
	virtual void ResolveLoad();

	// Non-virtual methods

	// BW1W120 005e7660 BW1M119 01382b40
	void ResolveLoadForCreature();
	// BW1W120 005e6980 BW1M119 01384380
	void CalculateLeashLengthFromCreature(Creature* creature);
	// BW1W120 005e6f70 BW1M119 01383450
	void SetOn(Creature* creature, bool32_t on);
	// BW1W120 005e6ae0 BW1M119 01384170
	void SetType(LEASH_TYPE type, GPlayer* player);
	// BW1W120 005e6bd0 BW1M119 01383840
	void SetOnObject(Creature* creature, GameThingWithPos* object);
	// BW1W120 005e6ea0 BW1M119 013836f0
	void SetOnHand(Creature* creature);
	// BW1W120 inlined BW1M119 01244b60
	GameThingWithPos* GetObjectAttachedTo() const { return ObjectAttachedTo; }
	// BW1W120 inlined BW1M119 inlined
	float GetLeashLength() const { return LeashLength; }
};

#endif /* BW1_DECOMP_LEASH_STATUS_INCLUDED_H */
