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

const float LeashHalfLengthBase = 22.0f;
const float LeashHalfLengthScale = 0.7f;
const float LeashLengthBase = 32.0f;
const float LeashLengthScale = 3.0f;

#define LEASH_CREATURE_SIZE_SCALE         15.0f
#define LEASH_TREE_MAX_LENGTH             40.0f
#define LEASH_TREE_HEIGHT_SCALE           6.0f
#define LEASH_OBJECT_DISTANCE_SCALE       1.5f
#define LEASH_OBJECT_MIN_LENGTH           180.0f
#define LEASH_OBJECT_MAX_LENGTH           360.0f
#define LEASH_TOWN_CENTRE_IMPRESS_SECONDS 120.0f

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
	uint32_t          TimeAttached;
	GInterfaceStatus* InterfaceStatus;

	// Override methods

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

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	GLeashStatus() { SetToZero(); }

	// Non-virtual methods

	// BW1W120 005e6940 BW1M119 01384450
	void SetToZero();
	// BW1W120 005e6970 BW1M119 inlined
	void ClearLeashLength();
	// BW1W120 005e69e0 BW1M119 013841e0
	void UpdateLeashLengthWhenAttachedToObject(Creature* creature, GameThingWithPos* object);
	// BW1W120 005e6b00 BW1M119 01383f90
	void DoConsequencesOfTypeChange(LEASH_TYPE type, GPlayer* player);
	// BW1W120 005e6b90 BW1M119 01070940
	void Validate();
	// BW1W120 005e7140 BW1M119 01383360
	void Toggle(Creature* creature);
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
	// BW1W120 inlined BW1M119 0108ddc0
	bool32_t IsActivated() { return Activated; }
	// BW1W120 inlined BW1M119 inlined
	LEASH_TYPE GetLeashType() const { return LeashType; }
	// BW1W120 inlined BW1M119 01244b60
	GameThingWithPos* GetObjectAttachedTo() const { return ObjectAttachedTo; }
	// BW1W120 inlined BW1M119 inlined
	float GetLeashLength() const { return LeashLength; }
	// BW1W120 inlined BW1M119 inlined
	GInterfaceStatus* GetInterfaceStatus() const { return InterfaceStatus; }
};

#endif /* BW1_DECOMP_LEASH_STATUS_INCLUDED_H */
