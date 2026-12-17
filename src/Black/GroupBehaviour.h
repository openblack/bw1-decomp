#ifndef BW1_DECOMP_GROUP_BEHAVIOUR_INCLUDED_H
#define BW1_DECOMP_GROUP_BEHAVIOUR_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <Lionhead/LHLib/ver5.0/LHDynamicStack.h>      /* For LHDynamicStack */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>        /* For LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHOrderedLinkedList.h> /* For LHOrderedLinkedList */
#include <re_common.h>                                 /* For bool32_t */

#include "DanceGroup.h"       /* For enum DANCE_GROUP_ACTION_TYPE */
#include "DancePathInfo.h"    /* For struct DancePathInfo */
#include "GameThing.h"        /* For struct GameThing */
#include "GameThingWithPos.h" /* For struct GameThingWithPos */

// Forward Declares

class Base;
class DanceGroup;
class DanceKeyAction;
class DanceKeyFrame;
class DanceLight;
class GameOSFile;
class Living;
struct MapCoords;

#define GROUP_BEHAVIOUR_MAX_LIGHTS                 10
#define GROUP_BEHAVIOUR_DEFAULT_LENGTH             5
#define GROUP_BEHAVIOUR_DEFAULT_DENOMINATOR        100
#define GROUP_BEHAVIOUR_DEFAULT_EDITOR_VALUE       30
#define GROUP_BEHAVIOUR_DEFAULT_CAMERA_TRAVEL_TIME 2.0f
#define GROUP_BEHAVIOUR_DANCE_FILE_VERSION         2

class GroupBehaviour : public GameThingWithPos
{
public:
	float                              Time; /* 0x28 */
	uint32_t                           Unused1;
	uint32_t                           Unused2;
	uint32_t                           Unused3;
	LHOrderedLinkedList<DanceKeyFrame> KeyFrames; /* 0x38 */
	uint32_t                           NumGroups; /* 0x40 */
	uint32_t                           EditorValue;
	uint32_t                           EditorValue2;
	DanceLight*                        Lights[GROUP_BEHAVIOUR_MAX_LIGHTS]; /* 0x4c */
	uint32_t                           Length;                             /* 0x74 */
	LHLinkedList<DanceGroup*>          DanceGroups;
	LHLinkedList<DanceGroup*>          FixedGroups; /* 0x80 */
	LHLinkedList<DanceGroup*>          ProportionGroups;
	uint32_t                           NumDancers; /* 0x90 */
	uint8_t                            ProportionCounter;
	uint32_t                           Denominator;
	float                              Speed;
	float                              LastSpeed; /* 0xa0 */
	LHLinkedList<Living*>              DanceMembers;
	float                              GroupAngle;
	bool32_t                           UseDanceCamera; /* 0xb0 */
	bool32_t                           DanceCameraDisabled;
	bool32_t                           DanceCameraCreated;
	bool32_t                           MarkedForDeletion;
	float                              CameraTravelTime; /* 0xc0 */
	uint32_t                           CameraNearTurns;
	DancePathInfo                      PathInfo; /* 0xc8 */

	// Override methods

	// BW1W120 00596230 BW1M119 01103890
	virtual ~GroupBehaviour();
	// BW1W120 00596320 BW1M119 01103310
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 005985c0 BW1M119 010fe130
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00598240 BW1M119 010fee10
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 005964a0 BW1M119 01103120
	virtual void Process();

	// New virtual methods

	// BW1W120 00596700 BW1M119 01102350
	virtual void UpdateGroupBasedOnAction(DanceGroup* dance_group, DANCE_GROUP_ACTION_TYPE action_type,
	                                      const DanceGroupActionArgument& argument, unsigned long light);
	// BW1W120 00597270 BW1M119 01101cf0
	virtual void AddAction(float time, unsigned long group, DANCE_GROUP_ACTION_TYPE action_type,
	                       const DanceGroupActionArgument& argument);
	// BW1W120 00597300 BW1M119 01101ac0
	virtual DanceKeyFrame* AddAction(float time, LHDynamicStack<unsigned long>& groups,
	                                 DANCE_GROUP_ACTION_TYPE action_type, const DanceGroupActionArgument& argument);
	// BW1W120 005978e0 BW1M119 01100230
	virtual void LoadDance(const char* file_name);
	// BW1W120 0050cc40 BW1M119 010fe0f0
	virtual float GetAngle() { return GroupAngle; }

	// Constructors

	// BW1W120 00596070 BW1M119 01103fc0
	GroupBehaviour();

	// Non-virtual methods

	// BW1W120 00596550 BW1M119 011030a0
	void ProcessGroups();
	// BW1W120 00596570 BW1M119 01102fd0
	void UpdateGroupsFromKeyFrame(DanceKeyFrame* key_frame);
	// BW1W120 005965c0 BW1M119 01102db0
	void UpdateGroupsBasedOnAction(DanceKeyAction* action);
	// BW1W120 00596fd0 BW1M119 01102020
	void UpdateGroupBasedOnDancerAction(DanceGroup& dance_group, const DancerAction& action, long time);
	// BW1W120 00597190 BW1M119 01101ed0
	void UpdateNumeratorsAndDenominator();
	// BW1W120 00597230 BW1M119 null
	void IncrementEditFlags(float time);
	// BW1W120 00597400 BW1M119 011018b0
	bool32_t FindDanceGroup(Living* living);
	// BW1W120 00597590 BW1M119 null
	void SaveDance(const char* file_name);
#ifndef VERSION_BW1W100
	// BW1W120 00597e80 BW1M119 null
	void ReassignDancers();
#endif
	// BW1W120 00597ed0 BW1M119 01100070
	Living* GetFirstDancer();
	// BW1W120 005981d0 BW1M119 010ffa50
	Living* FindFirstDanceMember(GameThingWithPos* exclude);
	// BW1W120 00597f20 BW1M119 010ffc30
	static void CalculateDancePosition(const MapCoords& centre, MapCoords* pos, DanceGroup* dance_group,
	                                   unsigned long index);
	// BW1W120 inlined BW1M119 inlined
	void DeleteLights();
};

static_assert(sizeof(GroupBehaviour) == 0xe8, "Data type is of wrong size");

class DanceEditState : public GroupBehaviour
{
public:
	// BW1W120 0050ccd0 BW1M119 0108ff10
	static void UpdateEveryGameTurn();
	// BW1W120 0050ccc0 BW1M119 01093b30
	static void UpdateEveryRender();

	// Override methods

	// BW1W120 0050cc80 BW1M119 inlined
	virtual ~DanceEditState();
	// BW1W120 0050cc90 BW1M119 inlined
	virtual void ToBeDeleted(int delete_now);
	// BW1W120 0050cca0 BW1M119 null
	void fn_0050CCA0();
	// BW1W120 0050ccb0 BW1M119 null
	void fn_0050CCB0();

	// Constructors

	DanceEditState();
};

static_assert(sizeof(DanceEditState) == 0xe8, "Data type is of wrong size");

enum GROUP_BEHAVIOUR_PADDING
{
	GROUP_BEHAVIOUR_PADDING_0,
	GROUP_BEHAVIOUR_PADDING_1,
	GROUP_BEHAVIOUR_PADDING_2,
	GROUP_BEHAVIOUR_PADDING_3,
	GROUP_BEHAVIOUR_PADDING_4,
	GROUP_BEHAVIOUR_PADDING_5,
	GROUP_BEHAVIOUR_PADDING_6,
	GROUP_BEHAVIOUR_PADDING_7,
	GROUP_BEHAVIOUR_PADDING_8,
	GROUP_BEHAVIOUR_PADDING_9,
	GROUP_BEHAVIOUR_PADDING_10,
#ifdef VERSION_BW1W100
	GROUP_BEHAVIOUR_PADDING_11,
#endif
#if !defined(VERSION_BW1W100) && !defined(VERSION_BW1W110)
	GROUP_BEHAVIOUR_PADDING_11,
	GROUP_BEHAVIOUR_PADDING_12,
	GROUP_BEHAVIOUR_PADDING_13,
	GROUP_BEHAVIOUR_PADDING_14,
	GROUP_BEHAVIOUR_PADDING_15,
	GROUP_BEHAVIOUR_PADDING_16,
	GROUP_BEHAVIOUR_PADDING_17,
	GROUP_BEHAVIOUR_PADDING_18,
	GROUP_BEHAVIOUR_PADDING_19,
	GROUP_BEHAVIOUR_PADDING_20,
	GROUP_BEHAVIOUR_PADDING_21,
	GROUP_BEHAVIOUR_PADDING_22,
	GROUP_BEHAVIOUR_PADDING_23,
	GROUP_BEHAVIOUR_PADDING_24,
	GROUP_BEHAVIOUR_PADDING_25,
	GROUP_BEHAVIOUR_PADDING_26,
	GROUP_BEHAVIOUR_PADDING_27,
	GROUP_BEHAVIOUR_PADDING_28,
	GROUP_BEHAVIOUR_PADDING_29,
	GROUP_BEHAVIOUR_PADDING_30,
	GROUP_BEHAVIOUR_PADDING_31,
	GROUP_BEHAVIOUR_PADDING_32,
	GROUP_BEHAVIOUR_PADDING_33,
	GROUP_BEHAVIOUR_PADDING_34,
	GROUP_BEHAVIOUR_PADDING_35,
	GROUP_BEHAVIOUR_PADDING_36,
	GROUP_BEHAVIOUR_PADDING_37,
	GROUP_BEHAVIOUR_PADDING_38,
	GROUP_BEHAVIOUR_PADDING_39,
	GROUP_BEHAVIOUR_PADDING_40,
	GROUP_BEHAVIOUR_PADDING_41,
	GROUP_BEHAVIOUR_PADDING_42,
	GROUP_BEHAVIOUR_PADDING_43,
	GROUP_BEHAVIOUR_PADDING_44,
#endif
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	GROUP_BEHAVIOUR_PADDING_45,
	GROUP_BEHAVIOUR_PADDING_46,
	GROUP_BEHAVIOUR_PADDING_47,
	GROUP_BEHAVIOUR_PADDING_48,
	GROUP_BEHAVIOUR_PADDING_49,
	GROUP_BEHAVIOUR_PADDING_50,
	GROUP_BEHAVIOUR_PADDING_51,
	GROUP_BEHAVIOUR_PADDING_52,
	GROUP_BEHAVIOUR_PADDING_53,
	GROUP_BEHAVIOUR_PADDING_54,
	GROUP_BEHAVIOUR_PADDING_55,
	GROUP_BEHAVIOUR_PADDING_56,
	GROUP_BEHAVIOUR_PADDING_57,
	GROUP_BEHAVIOUR_PADDING_58,
	GROUP_BEHAVIOUR_PADDING_59,
	GROUP_BEHAVIOUR_PADDING_60,
	GROUP_BEHAVIOUR_PADDING_61,
	GROUP_BEHAVIOUR_PADDING_62,
	GROUP_BEHAVIOUR_PADDING_63,
#endif
};

#endif /* BW1_DECOMP_GROUP_BEHAVIOUR_INCLUDED_H */
