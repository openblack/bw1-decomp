#ifndef BW1_DECOMP_INTERFACE_STATUS_INCLUDED_H
#define BW1_DECOMP_INTERFACE_STATUS_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LHCoord.h> /* For struct LHCoord */
#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "GameThingWithPos.h" /* For struct GameThingWithPos */
#include "HandPhysicsInfo.h"  /* For struct HandPhysicsInfo */
#include "MagicHand.h"        /* For struct GMagicHand */

#include <chlasm/Enum.h> /* For enum SPELL_SEED_TYPE */

#define MAX_MAGIC_HANDS               1
#define HAND_INFO_VELOCITY_SCALE      1000.0f
#define INTERFACE_STATUS_SAVE_VERSION 666666

const float HAND_INFO_SMOOTHING = 0.6f;

// Forward Declares

class Base;
class GGuidance;
class GInterface;
class GLeashStatus;
class GPlayer;
class GVirtualInfluence;
class GameOSFile;
class GameThing;
struct MapCoords;
class Object;
struct PSysProcessInfo;
class Spell;
class SpellSeed;

class GInterfaceStatus : public GameThingWithPos
{
public:
	uint8_t            player_number;
	GInterface*        iface;
	GGuidance*         guidance;
	SPELL_SEED_TYPE    LastSpellGained;
	uint32_t           LastSpellGainedTurn;
	Object*            ObjectInteract;
	long               MultiPickupTicks;
	HandPhysicsInfo    HandPhysics;
	GMagicHand         magic_hand[MAX_MAGIC_HANDS];
	uint8_t            HandHoldingSomething;
	LHCoord            field_0x94;
	uint32_t           UnlockValue;
	uint32_t           CameraTurns;
	LHPoint            NewHandPos;
	LHPoint            CameraPos;
	LHPoint            CameraFoc;
	LHPoint            ReportedHandPos; /* 0xc8 */
	LHPoint            HandMoveStart;
	int                HandMoveTime;
	int                HandMoveDuration;
	LHPoint            HandMoveDelta;
	LHPoint            HandMoveAccumulated;
	float              HandSpeed;
	float              HandDirection;
	float              HandTurnRate;
	LHPoint            HandVelocity;
	float              HandSideSpeed;
	int                Sequence;
	Object*            LastPickedUpObject;
	Object*            LastDroppedObject;
	GPlayer*           MultiPickupPlayer;
	GLeashStatus*      LeashStatus;
	GVirtualInfluence* influence;

	// Override methods

	// BW1W120 005db9c0 BW1M119 01377020
	virtual ~GInterfaceStatus();
	// BW1W120 005dbb00 BW1M119 01376e00
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 005dbc20 BW1M119 0105b400
	virtual GPlayer* GetPlayer();
	// BW1W120 005dc8f0 BW1M119 01375780
	virtual void UpdateSpellInfo(Spell* spell, PSysProcessInfo* info);
	// BW1W120 005db980 BW1M119 013745c0
	virtual char* GetDebugText();
	// BW1W120 005dcdc0 BW1M119 013748e0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 005dca50 BW1M119 01374f90
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 005db970 BW1M119 01374580
	virtual uint32_t GetSaveType();
	// BW1W120 005dd130 BW1M119 01374800
	virtual void SaveExtraData(GameOSFile& file);
	// BW1W120 005dd190 BW1M119 013747a0
	virtual void ResolveLoad();
	// BW1W120 005db960 BW1M119 01374540
	virtual const char* GetText();

	// New virtual methods

	// BW1W120 005dc600 BW1M119 01017560
	virtual void DebugText(int y);

	// Constructors

	// BW1W120 005db860 BW1M119 01377130
	GInterfaceStatus();

	// Non-virtual methods

	// BW1W120 inlined BW1M119 0108e840
	LHPoint& GetCameraPos() { return CameraPos; }
	// BW1W120 inlined BW1M119 011dc7f0
	LHPoint& GetCameraFocus() { return CameraFoc; }
	// BW1W120 inlined BW1M119 01067450
	MapCoords& GetHandCollide() { return Pos; }
	// BW1W120 inlined BW1M119 01099000
	LHPoint& GetHandPos() { return ReportedHandPos; }
	// BW1W120 inlined BW1M119 01091c10
	LHPoint* GetHandVelocity() { return &HandVelocity; }
	// BW1W120 inlined BW1M119 01077a90
	bool ObjectHeldInHand() { return HandHoldingSomething != 0; }
	// BW1W120 inlined BW1M119 inlined
	long GetMultiPickupTicks() { return MultiPickupTicks; }
	// BW1W120 005dba00 BW1M119 01376eb0
	void SetToZero(GInterface* iface);
	// BW1W120 005dbb40 BW1M119 01376d00
	void SetCameraAndHandToPointToCitadel();
	// BW1W120 005dc130 BW1M119 01077b40
	Object* GetFirstObjectInCurrentHand();
	// BW1W120 005dc2f0 BW1M119 0107d890
	bool32_t IsSpaceInHands();
	// BW1W120 005dc830 BW1M119 01096240
	SpellSeed* GetSpellSeedInMagicHand();
	// BW1W120 005dc890 BW1M119 0107d920
	bool32_t IsHandReadyForObject();
	// BW1W120 005dc8b0 BW1M119 010384a0
	GInterface* GetInterface();
	// BW1W120 005dd1a0 BW1M119 013746a0
	void Init(uint8_t player_number, GInterface* iface);
	// BW1W120 005dc870 BW1M119 01375b90
	void PlaceObjectInMagicHand(Object* object);
	// BW1W120 005dc8d0 BW1M119 01375a50
	MapCoords GetHandMapCoords();
	// BW1W120 005dca40 BW1M119 0108dfc0
	SPELL_SEED_TYPE GetLastSpellGained();
	// Inliner IL size: <= 40
	// BW1W120 inlined BW1M119 01364c00
	HandPhysicsInfo& GetHandPhysics() { return HandPhysics; }
	// BW1W120 005dbfb0 BW1M119 0101f220
	void UpdateInfo(const MapCoords& coords, const LHPoint& hand_pos, const LHPoint& camera_pos,
	                const LHPoint& camera_focus, unsigned char sequence);
	// BW1W120 005dc060 BW1M119 01097ae0
	void UpdateHandInfo(const MapCoords& coords, const LHPoint& hand_pos);
	// BW1W120 005dc0d0 BW1M119 01001df0
	void UpdateCameraInfo(const LHPoint& camera_pos, const LHPoint& camera_focus);
#ifdef VERSION_BW1WCI
	// BW1WCI 005f17b0 BW1MCI119 0139a280
	bool32_t AddToCurrentHandArray(Object* object);
#else
	// BW1W120 005dc330 BW1M119 013761b0
	bool32_t AddToCurrentHandArray(Object* object);
#endif
	// BW1W120 inlined BW1M119 inlined
	GMagicHand* GetCurrentHand() { return HandHoldingSomething == 0 ? NULL : &magic_hand[HandHoldingSomething - 1]; }
	// BW1W120 005dbc10 BW1M119 inlined
	void SetPlayerNumber(uint8_t number);
	// BW1W120 005dbc40 BW1M119 null
	bool32_t IsMyInterfaceStatus();
	// BW1W120 005dbc60 BW1M119 01059c70
	void ProcessHandInfo();
	// BW1W120 005dc110 BW1M119 01376780
	void SetObjectInteract(Object* object);
	// BW1W120 005dc170 BW1M119 01376650
	bool32_t CleanupHand(GMagicHand* hand);
	// BW1W120 005dc1e0 BW1M119 01376500
	Object* RemoveFromCurrentHand();
	// BW1W120 005dc2a0 BW1M119 01376440
	bool32_t AddToNewHand(Object* object);
	// BW1W120 005dc470 BW1M119 null
	bool32_t RemoveFromHands(Object* object);
	// BW1W120 005dc4e0 BW1M119 0105b1b0
	void Process();
	// BW1W120 005dc610 BW1M119 01070850
	void ValidateHands();
	// BW1W120 005dc6a0 BW1M119 010709e0
	void ProcessHands();
	// BW1W120 005dc6f0 BW1M119 01375de0
	void TidyHands();
	// BW1W120 005dc810 BW1M119 010119e0
	bool NeedsContinualPackets();
	// BW1W120 005dc8c0 BW1M119 null
	void SetInterface(GInterface* iface);
	// BW1W120 005dca20 BW1M119 013756f0
	void SetLastSpellGained(SPELL_SEED_TYPE type);
	// BW1W120 005dd220 BW1M119 01374610
	void UnInit();
};

#endif /* BW1_DECOMP_INTERFACE_STATUS_INCLUDED_H */
