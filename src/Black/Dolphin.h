#ifndef BW1_DECOMP_DOLPHIN_INCLUDED_H
#define BW1_DECOMP_DOLPHIN_INCLUDED_H

#include <stdint.h> /* For uint8_t, uint32_t */

#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "MobileObject.h" /* For class MobileObject */

#ifdef VERSION_BW1WCI
#define DOLPHIN_SPEED_DISTANCE_SCALE 655350.0f
#define DOLPHIN_DEFAULT_SPEED        18000
#define DOLPHIN_UNDER_WATER_COLOUR   0xff303070
#define DOLPHIN_RIPPLE_HEIGHT        0.2f
#define DOLPHIN_RIPPLE_GROWTH        12.0f
#define DOLPHIN_RIPPLE_FRAME         48
#define DOLPHIN_RIPPLE_COLOUR_MASK   0xffffff
#define DOLPHIN_RIPPLE_ALPHA         0xb0000000

#define SCRIPT_DOLPHIN_SPLASH_DROPS       8
#define SCRIPT_DOLPHIN_SPLASH_DROP_LIFE   12.0f
#define SCRIPT_DOLPHIN_SPLASH_DROP_SIZE   1.0f
#define SCRIPT_DOLPHIN_SPLASH_DROP_SPREAD 2.0f
#define SCRIPT_DOLPHIN_SPLASH_DROP_TYPE   2

enum DOLPHIN_STATE
{
	DOLPHIN_STATE_BOB,
	DOLPHIN_STATE_SWIM,
	DOLPHIN_STATE_GLIDE,
	DOLPHIN_STATE_MOVE_ON_TAIL,
	DOLPHIN_STATE_JUMP_SOMERSAULT,
	DOLPHIN_STATE_TURN_180,
	DOLPHIN_STATE_COUNT,
};

enum DOLPHIN_TRANSITION
{
	DOLPHIN_TRANSITION_NONE,
	DOLPHIN_TRANSITION_EXIT,
	DOLPHIN_TRANSITION_ENTRY,
};

// Forward Declares

class Dolphin;

struct DolphinStateTableEntry
{
	bool32_t (Dolphin::*State)();
	int  Animation;
	int  EntryAnimation;
	int  ExitAnimation;
	bool Moves;
	long Weight;

	// BW1WCI 00d3e3a8 BW1MCI119 null
	static DolphinStateTableEntry StateTable[DOLPHIN_STATE_COUNT];
};
#endif

class Dolphin : public MobileObject
{
public:
	LHListNode<Dolphin> next;
#ifdef VERSION_BW1WCI
	uint8_t            State;
	uint8_t            NextState;
	MapCoords          Destination;
	DOLPHIN_TRANSITION Transition;
	int                AnimationTime;
	int                Speed;

	// Override methods

	// BW1WCI 00529680 BW1MCI119 016324b0
	virtual ~Dolphin();
	// BW1WCI 00529550 BW1MCI119 0162fd70
	virtual bool32_t CanBeStompedOnByCreature(Creature* creature) { return false; }
	// BW1WCI 00529560 BW1MCI119 0162fdc0
	virtual bool32_t CanBeThrownInTheSeaPlayfully(Creature* creature) { return false; }
	// BW1WCI 00529570 BW1MCI119 0162fe10
	virtual bool32_t CanBePlayedWithByCreature(Creature* creature) { return false; }
	// BW1WCI 00529580 BW1MCI119 0162fe60
	virtual bool IsDolphin() { return true; }
	// BW1WCI 00529590 BW1MCI119 0162fe90
	virtual bool InteractsWithPhysicsObjects() { return false; }
	// BW1WCI 005295a0 BW1MCI119 0162fee0
	virtual bool32_t CanBecomeAPhysicsObject() { return false; }
	// BW1WCI 005295b0 BW1MCI119 016327b0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_DOLPHIN; }
	// BW1WCI 005295c0 BW1MCI119 016327f0
	virtual char* GetDebugText() { return "Dolphin:"; }
	// BW1WCI 00529780 BW1MCI119 01632160
	virtual bool32_t Load(GameOSFile& file);
	// BW1WCI 00529900 BW1MCI119 01631f00
	virtual bool32_t Save(GameOSFile& file);
	// BW1WCI 0052a4c0 BW1MCI119 016311b0
	virtual int GetSpeed() const;
	// BW1WCI 00529a90 BW1MCI119 01631d30
	virtual uint32_t Process();
	// BW1WCI 00529b70 BW1MCI119 01631d00
	virtual void Draw();
	// BW1WCI 00529730 BW1MCI119 01632400
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1WCI 00529770 BW1MCI119 016323a0
	virtual void AddToRoutePlan(RPHolder* holder, Creature* creature, int update,
	                            void(__cdecl* add_function)(int object_id, Point2D position, float radius, int update));

	// Constructors

	// BW1WCI 00529520 BW1MCI119 01632730
	Dolphin();
	// BW1WCI 00529600 BW1MCI119 01632610
	Dolphin(const MapCoords& coords, const GMobileObjectInfo* info, float y_angle, float scale);

	// Static methods

	// BW1WCI 005296d0 BW1MCI119 null
	static Dolphin* Create(const MapCoords& coords, const GMobileObjectInfo* info, float y_angle, float scale);
	// BW1WCI 0052a070 BW1MCI119 016316f0
	static void DrawAll(bool32_t above_water);

	// Non-virtual methods

	// BW1WCI inlined BW1MCI119 0152d960
	const MapCoords& GetDestination() { return Destination; }
	// BW1WCI 00529b80 BW1MCI119 016319f0
	void PreDrawScale();
	// BW1WCI 00529e90 BW1MCI119 016317c0
	void DrawA();
	// BW1WCI 0052a040 BW1MCI119 inlined
	void DrawB();
	// BW1WCI 0052a0c0 BW1MCI119 01631610
	void SetState(uint8_t state);
	// BW1WCI 0052a140 BW1MCI119 inlined
	void SetNextState(uint8_t state);
	// BW1WCI 0052a150 BW1MCI119 null
	void SetStateToNextState();
	// BW1WCI 0052a160 BW1MCI119 01631500
	void SetupMoveToPos(const MapCoords& pos, DOLPHIN_STATE state, DOLPHIN_STATE arrive_state);
	// BW1WCI 0052a1e0 BW1MCI119 016314d0
	bool32_t Bob();
	// BW1WCI 0052a1f0 BW1MCI119 01631340
	void Move();
	// BW1WCI 0052a2d0 BW1MCI119 016312f0
	bool32_t Swim();
	// BW1WCI 0052a2e0 BW1MCI119 016312c0
	bool32_t Glide();
	// BW1WCI 0052a2f0 BW1MCI119 01631270
	bool32_t MoveOnTail();
	// BW1WCI 0052a300 BW1MCI119 01631210
	bool32_t JumpSomersault();
	// BW1WCI 0052a310 BW1MCI119 016311e0
	bool32_t Turn180();
	// BW1WCI 0052a4d0 BW1MCI119 inlined
	void SetSpeed(int speed);
	// BW1WCI 0052a4e0 BW1MCI119 01631120
	bool HasFinishedAnimation();
	// BW1WCI 0052a510 BW1MCI119 01631030
	void SetAnim(long animation, bool32_t restart);
#endif
};

#ifdef VERSION_BW1WCI
class ScriptDolphin : public Dolphin
{
public:
	bool      MovingRandomly;
	MapCoords From;
	MapCoords To;
	int       WaitTime;

	// BW1WCI 0090751c BW1MCI119 null
	static const int MinWait;
	// BW1WCI 00907520 BW1MCI119 null
	static const int MaxWait;
	// BW1WCI 00907524 BW1MCI119 null
	static const int MinSpeed;
	// BW1WCI 00907528 BW1MCI119 null
	static const int MaxSpeed;
	// BW1WCI 00c59968 BW1MCI119 01a564d0
	static float ScriptSpeed;
	// BW1WCI 00c59964 BW1MCI119 01a564cc
	static float ScriptWait;

	// Override methods

	// BW1WCI 0052a690 BW1MCI119 01630e20
	virtual ~ScriptDolphin();
	// BW1WCI 0052a5b0 BW1MCI119 0162fcb0
	virtual bool IsScriptDolphin() { return true; }
	// BW1WCI 0052a5c0 BW1MCI119 0162fcf0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SCRIPT_DOLPHIN; }
	// BW1WCI 0052a5d0 BW1MCI119 0162fd30
	virtual char* GetDebugText() { return "ScriptDolphin:"; }
	// BW1WCI 0052a930 BW1MCI119 016304e0
	virtual bool32_t Load(GameOSFile& file);
	// BW1WCI 0052aad0 BW1MCI119 01630280
	virtual bool32_t Save(GameOSFile& file);
	// BW1WCI 0052a760 BW1MCI119 016307e0
	virtual uint32_t Process();

	// Constructors

	// BW1WCI 0052a570 BW1MCI119 01630fb0
	ScriptDolphin();
	// BW1WCI 0052a610 BW1MCI119 01630eb0
	ScriptDolphin(const MapCoords& coords, const GMobileObjectInfo* info, float y_angle, float scale);

	// Static methods

	// BW1WCI 0052a6a0 BW1MCI119 01630cf0
	static ScriptDolphin* Create(const MapCoords& coords, const GMobileObjectInfo* info, float y_angle, float scale);
	// BW1WCI 0052a850 BW1MCI119 inlined
	static DOLPHIN_STATE GetRandomState();

	// Non-virtual methods

	// BW1WCI 0052a700 BW1MCI119 01630b70
	void MoveRandomlyBetween(const MapCoords& from, const MapCoords& to);
	// BW1WCI 0052a8a0 BW1MCI119 inlined
	int GetRandomWait();
	// BW1WCI 0052a8f0 BW1MCI119 01630720
	int GetRandomSpeed();
	// BW1WCI 0052ac70 BW1MCI119 0162ff20
	bool32_t CheckCollisionWithAmmo();
};
#endif

#endif /* BW1_DECOMP_DOLPHIN_INCLUDED_H */
