#ifndef BW1_DECOMP_HELP_SYSTEM_INCLUDED_H
#define BW1_DECOMP_HELP_SYSTEM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t, uint32_t, uint8_t */
#include <uchar.h>  /* For char16_t */

#include <chlasm/HelpTextEnums.h> /* For enum HELP_TEXT_NARRATOR */

#include <chlasm/Enum.h>         /* For enum HELP_SPIRIT_TYPE */
#include <chlasm/HelpDudeAnim.h> /* For enum ANIMLIST */
#include <re_common.h>           /* For bool32_t */

#include "Base.h"            /* For struct Base */
#include "BindableAction.h"  /* For enum BINDABLE_ACTIONS */
#include "CameraHelpTypes.h" /* For enum CH_ANIMTYPE */
#include "HelpSystemTypes.h"
#include "ScriptConstants.h" /* For enum SCRIPT_TASK */

enum HELP_TEXT_INTERACTION
{
	HELP_TEXT_INTERACTION_NONE = 0,
	HELP_TEXT_INTERACTION_CLICK_TO_CONTINUE = 1,
	HELP_TEXT_INTERACTION_NO_SKIP = 2,
};

enum HELP_SET_CATEGORY
{
	HELP_SET_CATEGORY_0 = 0x0,
	HELP_SET_CATEGORY_1 = 0x1,
	HELP_SET_CATEGORY_2 = 0x2,
	HELP_SET_CATEGORY_3 = 0x3,
	HELP_SET_CATEGORY_4 = 0x4,
	HELP_SET_CATEGORY_5 = 0x5,
	HELP_SET_CATEGORY_6 = 0x6,
	HELP_SET_CATEGORY_7 = 0x7,
	HELP_SET_CATEGORY_8 = 0x8,
	_HELP_SET_CATEGORY_COUNT = 0x9
};

// Real names + values from the game's localized help data (infotxtzspell/InfoHelp1.txt,
// "ENUM_HELP_SYSTEM_MESSAGE_SET"). HelpSystem::RunMessageSet() indexes a 0x14-stride
// definition table at 0xbf0d68 by this value. The _FIRST/_LAST entries are the game's
// own range sentinels (intentional duplicate values).
#define HELP_SYSTEM_NUM_BANTER_SETS (HELP_SYSTEM_MESSAGE_BANTER_SET_LAST - HELP_SYSTEM_MESSAGE_BANTER_SET_FIRST)

enum IMMERSION_LEVEL
{
	IMMERSION_LEVEL_LOW = 0x0,
	IMMERSION_LEVEL_MEDIUM = 0x1,
	IMMERSION_LEVEL_HIGH = 0x2,
};

enum HELP_LEVEL
{
	HELP_LEVEL_NONE = 0,
	HELP_LEVEL_LOW = 1,
	HELP_LEVEL_MEDIUM = 2,
	HELP_LEVEL_FULL = 3,
};

enum TOOLTIP_LEVEL
{
	TOOLTIP_LEVEL_NONE = 0,
	TOOLTIP_LEVEL_MINIMUM = 1,
	TOOLTIP_LEVEL_INTELLIGENT = 2,
	TOOLTIP_LEVEL_ALL = 3,
};

enum TEXT_DRAW
{
	TEXT_DRAW_NEVER = 0,
	TEXT_DRAW_WHEN_NEEDED = 1,
	TEXT_DRAW_ALWAYS = 2,
};

enum HELP_INTERFACE_RESULT
{
	HELP_INTERFACE_RESULT_CONTINUE = 1,
	HELP_INTERFACE_RESULT_RESET = 20,
};

enum HELP_EVENT_TYPE
{
	HELP_EVENT_TYPE_0 = 0x0,
	HELP_EVENT_TYPE_1 = 0x1,
	HELP_EVENT_TYPE_2 = 0x2,
	HELP_EVENT_TYPE_3 = 0x3,
	HELP_EVENT_TYPE_4 = 0x4,
	HELP_EVENT_TYPE_5 = 0x5,
	HELP_EVENT_TYPE_6 = 0x6,
	HELP_EVENT_TYPE_7 = 0x7,
	HELP_EVENT_TYPE_8 = 0x8,
	HELP_EVENT_TYPE_9 = 0x9,
	HELP_EVENT_TYPE_10 = 0xa,
	HELP_EVENT_TYPE_11 = 0xb,
	HELP_EVENT_TYPE_12 = 0xc,
	HELP_EVENT_TYPE_13 = 0xd,
	HELP_EVENT_TYPE_14 = 0xe,
	HELP_EVENT_TYPE_15 = 0xf,
	HELP_EVENT_TYPE_16 = 0x10,
	HELP_EVENT_TYPE_17 = 0x11,
	HELP_EVENT_TYPE_18 = 0x12,
	HELP_EVENT_TYPE_19 = 0x13,
	HELP_EVENT_TYPE_20 = 0x14,
	HELP_EVENT_TYPE_21 = 0x15,
	HELP_EVENT_TYPE_22 = 0x16,
	HELP_EVENT_TYPE_23 = 0x17,
	HELP_EVENT_TYPE_24 = 0x18,
	HELP_EVENT_TYPE_25 = 0x19,
	HELP_EVENT_TYPE_26 = 0x1a,
	HELP_EVENT_TYPE_27 = 0x1b,
	HELP_EVENT_TYPE_28 = 0x1c,
	HELP_EVENT_TYPE_29 = 0x1d,
	HELP_EVENT_TYPE_30 = 0x1e,
	HELP_EVENT_TYPE_31 = 0x1f,
	HELP_EVENT_TYPE_32 = 0x20,
	HELP_EVENT_TYPE_33 = 0x21,
	HELP_EVENT_TYPE_34 = 0x22,
	HELP_EVENT_TYPE_35 = 0x23,
	HELP_EVENT_TYPE_36 = 0x24,
	HELP_EVENT_TYPE_37 = 0x25,
	HELP_EVENT_TYPE_38 = 0x26,
	HELP_EVENT_TYPE_39 = 0x27,
	HELP_EVENT_TYPE_40 = 0x28,
	HELP_EVENT_TYPE_41 = 0x29,
	HELP_EVENT_TYPE_42 = 0x2a,
	HELP_EVENT_TYPE_43 = 0x2b,
	HELP_EVENT_TYPE_44 = 0x2c,
	HELP_EVENT_TYPE_45 = 0x2d,
	HELP_EVENT_TYPE_46 = 0x2e,
	HELP_EVENT_TYPE_47 = 0x2f,
	HELP_EVENT_TYPE_48 = 0x30,
	_HELP_EVENT_TYPE_COUNT = 0x31
};

struct HelpSystemInterfaceMessageSet
{
	HELP_SYSTEM_MESSAGE_SET Set;
	HELP_SYSTEM_CONDITION   Condition;
};

// Forward Declares

struct Bubble;
struct GatheringText;
class GameThing;
class GameThingWithPos;
class GameOSFile;
struct HelpDudeControl;
class HelpSpirit;
class HelpText;
struct KMIcon;
struct LHCoord;
struct LHPoint;
struct LHRegion;
class Object;
struct MapCoords;

#define HELP_SYSTEM_HISTORY_SIZE    1024
#define HELP_SYSTEM_NUM_TEXTS_SHOWN 6

char* const TextDrawSetting = "TEXT_DRAW";
char* const CreatureHelpSetting = "CREATURE_HELP";
char* const HelpLevelSetting = "HELP_LEVEL";
char* const ReadSpeedSetting = "READ_SPEED";
char* const TooltipLevelSetting = "TOOLTIP_LEVEL";
char* const TextTopToBottomSetting = "TEXT_TOPTOBOTTOM";

struct HelpHistoryLine
{
	unsigned long         Text;
	HELP_TEXT_INTERACTION Interaction;
	float                 Number;
	HELP_TEXT_NARRATOR    Narrator;
};

class HelpSystem : public Base
{
public:
	// BW1W120 005c5710 BW1M119 01359b70
	static HelpSystem* Create();
	// BW1W120 00d16180
	static bool32_t TextTopToBottom;
	// BW1W120 005c78f0 BW1M119 01094c50
	static bool32_t  ConvertActionToKMIcon(BINDABLE_ACTIONS action, CH_ANIMTYPE* anim_type, int* key, int* mouse_type);
	HelpSpirit*      EvilSpirit;
	HelpSpirit*      GoodSpirit;
	HelpDudeControl* DudeControl;
	HelpText*        Text;
	Bubble*          SpeechBubble;
	uint32_t         BubbleText;
	Object*          BubbleObject;
	KMIcon*          ContinueIcon;
	KMIcon*          KeyIcon;
	KMIcon*          ToolTipIcon;
#ifdef VERSION_BW1WCI
	GameThingWithPos* ScriptTextThing;
#endif
	bool32_t                Conditions[HELP_SYSTEM_CONDITION_LAST];
	uint32_t                MessageSetSentTime[HELP_SYSTEM_MESSAGE_SET_LAST];
	uint32_t                CategoryTriggerTime[_HELP_SET_CATEGORY_COUNT];
	uint32_t                MessageSetSentCount[HELP_SYSTEM_MESSAGE_SET_LAST];
	HELP_SYSTEM_MESSAGE_SET LastMessageSet;
	uint32_t                LastMessageTime;
	GameThing*              LastFOVObject;
	Object*                 FOVObject;
	uint16_t                field_0x56c;
	float                   FOVDistance;
	Object*                 LastObjectInHand;
	bool32_t                FOVLocked;
	bool32_t                ClickToContinue;
	bool32_t                NoSkip;
	uint32_t                TextsShown[HELP_SYSTEM_NUM_TEXTS_SHOWN];
	SCRIPT_TASK             SavedDialogueControlTask;
	uint32_t                SavedTextsShown[HELP_SYSTEM_NUM_TEXTS_SHOWN];
	bool32_t                SavedClickToContinue;
	bool32_t                SavedNoSkip;
	bool32_t                TextSaved;
	HelpHistoryLine         History[HELP_SYSTEM_HISTORY_SIZE]; /* 0x5c4 */
	int                     HistoryHead;
	int                     NumHistoryEntries;
	SCRIPT_TASK             DialogueControlTask;
	uint32_t                LastControlId;
	uint16_t                NumBanterSetsSent;
	uint32_t                TextStartGameTurn;
	uint32_t                EndReadGameTurn;
	uint32_t                TextStartTime;
	uint32_t                EndReadTime;
	bool32_t                WideScreen;
#ifdef VERSION_BW1WCI
	long WideScreenControl;
#else
	uint32_t WideScreenControl;
#endif
	float           WideScreenTime;
	HELP_LEVEL      HelpLevel;
	bool32_t        HelpSystemOn;
	TOOLTIP_LEVEL   TooltipLevel;
	IMMERSION_LEVEL ImmersionLevel;
	TEXT_DRAW       TextDraw;
	bool32_t        CreatureHelp;
	bool32_t        SkipNextClick;
	float           ReadSpeed;

	// Override methods

	// BW1W120 005c5680 BW1M119 01359c40
	virtual ~HelpSystem();
	// BW1W120 005c5860 BW1M119 01359840
	virtual void CallVirtualFunctionsForCreation();

	// Constructors

	// BW1W120 005c5410 BW1M119 0135a190
	HelpSystem();

	// Non-virtual methods

	// BW1W120 005c8fe0 BW1M119 0107fa70
	void Process();
	// BW1W120 005c7b70 BW1M119 013551b0
	void SetImmersionLevel(IMMERSION_LEVEL level);
	// BW1W120 005c9060 BW1M119 null
	void ProcessSpirits();
	// BW1W120 005c9090 BW1M119 01048fc0
	void SendFOVObject(Object* object, float distance);
	// BW1W120 005c92f0 BW1M119 null
	bool32_t IsFOVPaused();
	// BW1W120 005c9300 BW1M119 0135bc20
	void ResetFOV();
	// BW1W120 005c9360 BW1M119 null
	bool32_t ProcessObjectInHand();
	// BW1W120 005c5e50 BW1M119 0108edc0
	void Validate();
	// BW1W120 005c82f0 BW1M119 0108e910
	void ProcessBubble();
	// BW1W120 005c9d00 BW1M119 010881e0
	void ProcessToolTips();
	// BW1W120 005c9fc0 BW1M119 01087270
	bool32_t GetToolTipTextAndAnim(wchar_t* text, unsigned long size, CH_ANIMTYPE* anim_type, int* key, int* mouse_type,
	                               KEYALIGN* align, HELP_EVENT_TYPE* event);
	// BW1W120 005c8ec0 BW1M119 null
	bool32_t HasTimeElapsedSinceCategoryTriggered(HELP_SET_CATEGORY category, float seconds) const;
	// BW1W120 005c6720 BW1M119 013581d0
	void SpiritInterruptTalking(HELP_SPIRIT_TYPE type, bool32_t disappear);
	// BW1W120 005c6740 BW1M119 0100c950
	bool32_t IsDialogueControlled() const;
	// BW1W120 005c6530 BW1M119 inlined
	bool32_t IsSpiritHome(HELP_SPIRIT_TYPE type);
	// BW1W120 005c6550 BW1M119 01358940
	bool32_t IsSpiritEjected(HELP_SPIRIT_TYPE type);
	// BW1W120 005c6570 BW1M119 013588c0
	void SpiritEject(HELP_SPIRIT_TYPE type, bool32_t appear);
	// BW1W120 005c6590 BW1M119 01358830
	void SpiritPoint(HELP_SPIRIT_TYPE type, const LHPoint& point, bool32_t in_world) const;
	// BW1W120 005c65b0 BW1M119 013587a0
	void SpiritPoint(HELP_SPIRIT_TYPE type, const LHCoord& coord) const;
	// BW1W120 005c65d0 BW1M119 01358710
	void SpiritLook(HELP_SPIRIT_TYPE type, const LHPoint& point) const;
	// BW1W120 005c65f0 BW1M119 01358680
	void SpiritLook(HELP_SPIRIT_TYPE type, GameThingWithPos* thing) const;
	// BW1W120 005c6610 BW1M119 01358600
	void StopSpiritLooking(HELP_SPIRIT_TYPE type) const;
	// BW1W120 005c6630 BW1M119 01358580
	void StopSpiritPointing(HELP_SPIRIT_TYPE type) const;
	// BW1W120 005c6650 BW1M119 013584f0
	void SpiritPoint(HELP_SPIRIT_TYPE type, GameThingWithPos* thing, bool32_t in_world) const;
	// BW1W120 005c6670 BW1M119 01358470
	void SpiritHome(HELP_SPIRIT_TYPE type, bool32_t disappear) const;
	// BW1W120 005c6690 BW1M119 013583e0
	void SpiritPlayAnim(HELP_SPIRIT_TYPE type, float x, float y, ANIMLIST anim, float speed) const;
#ifdef VERSION_BW1WCI
	// BW1WCI 005dbcc0 BW1MCI119 0137acf0
	void SpiritPlayAnimInWorld(HELP_SPIRIT_TYPE type, const LHPoint& point, ANIMLIST anim, float speed);
#endif
	// BW1W120 005c66c0 BW1M119 01358360
	bool32_t IsSpiritPlayingAnim(HELP_SPIRIT_TYPE type) const;
	// BW1W120 005c66e0 BW1M119 013582e0
	void SpiritCling(HELP_SPIRIT_TYPE type, float x, float y) const;
	// BW1W120 005c6700 BW1M119 01358260
	void SpiritFly(HELP_SPIRIT_TYPE type, float x, float y) const;
	// BW1W120 inlined BW1M119 0108fdf0
	int GetHelpLevel() const
	{
		if (HelpSystemOn)
		{
			return HelpLevel;
		}
		return 0;
	}
	// BW1W120 inlined BW1M119 014f9ad0
	bool32_t IsHelpEnabled() const { return HelpSystemOn ? GetHelpLevel() != 0 : false; }
	// BW1W120 005c6eb0 BW1M119 013564b0
	bool32_t Save(GameOSFile& file);
	// BW1W120 005c73e0 BW1M119 01355620
	bool32_t Load(GameOSFile& file);
	// BW1W120 005c78b0 BW1M119 013555d0
	void ResolveLoad();
	// BW1W120 005c79e0 BW1M119 013553f0
	void SaveTextOnTempleEntry();
	// BW1W120 005c7a80 BW1M119 01355320
	void ReInitialiseText();
	// BW1W120 005c7b00 BW1M119 01355240
	void RestoreTextOnTempleExit();
	// BW1W120 005c78c0 BW1M119 010a2360
	void ClearWideScreen(unsigned long task);
	// BW1W120 005c79c0 BW1M119 inlined
	void SetHelpLevel(HELP_LEVEL level);

	// BW1W120 005c5460 BW1M119 0135a0a0
	void SetToZero();
	// BW1W120 005c54e0 BW1M119 01359fe0
	void ClearTextDisplayed();
	// BW1W120 005c5550 BW1M119 01359f50
	void ClearAllText();
	// BW1W120 005c5580 BW1M119 01359e50
	void Reset();
	// BW1W120 005c5610 BW1M119 01359da0
	void ResetIcons();
	// BW1W120 005c5760 BW1M119 01018190
	bool32_t IsHelpTextBeingDrawn();
	// BW1W120 005c5780 BW1M119 inlined
	int GetWideScreenHeight() const;
	// BW1W120 005c57b0 BW1M119 010202d0
	void CalculateTextRegion(LHRegion* region) const;
	// BW1W120 005c5850 BW1M119 inlined
	void Init();
	// BW1W120 005c5970 BW1M119 01359760
	int GetTextIconYPos(LHRegion* region);
	// BW1W120 005c5eb0 BW1M119 01093c60
	void PostDrawProcess();
	// BW1W120 005c5ec0 BW1M119 inlined
	HelpSpirit* GetSpiritForNarrator(HELP_TEXT_NARRATOR narrator);
	// BW1W120 005c5ee0 BW1M119 013590c0
	void AddToHistory(unsigned long text, HELP_TEXT_INTERACTION interaction, float number, HELP_TEXT_NARRATOR narrator);
	// BW1W120 005c5f90 BW1M119 01358e20
	void SendText(unsigned long text, HELP_TEXT_INTERACTION interaction, float number, HELP_TEXT_NARRATOR narrator);
	// BW1W120 005c6100 BW1M119 01358cf0
	void SendText(wchar_t* text, HELP_TEXT_INTERACTION interaction, float number, HELP_TEXT_NARRATOR narrator,
	              unsigned long text_id);
	// BW1W120 005c61b0 BW1M119 01358b30
	void CalculateEndReadGameTurn(wchar_t* text);
	// BW1W120 005c62b0 BW1M119 inlined
	bool32_t IsTextCleared(unsigned long text);
	// BW1W120 005c62f0 BW1M119 01002020
	bool32_t IsSoundAvailable(unsigned long text) const;
	// BW1W120 005c6340 BW1M119 01004640
	bool32_t IsTextReadTimeComplete();
	// BW1W120 005c64e0 BW1M119 013589c0
	bool32_t IsTextRead();
	// BW1W120 005c6500 BW1M119 inlined
	bool32_t IsClickToContinueTextCleared();
	// BW1W120 005c59a0 BW1M119 01020530
	void Draw3D();
	// BW1W120 005c6770 BW1M119 inlined
	uint32_t GetNewControlId();
	// BW1W120 005c6780 BW1M119 013580f0
	void SetCurrentControl(unsigned long task);
	// BW1W120 005c6790 BW1M119 01358050
	bool32_t DialogueControlRequest(unsigned long task);
	// BW1W120 005c67c0 BW1M119 inlined
	bool32_t IsCurrentControl(unsigned long task);
	// BW1W120 005c67e0 BW1M119 01357fe0
	void ClearDialogueControl();
	// BW1W120 005c6800 BW1M119 010a2440
	void ReleaseDialogueControl(unsigned long task);
	// BW1W120 005c68a0 BW1M119 01357f40
	HelpSpirit* GetSpirit(HELP_SPIRIT_TYPE type) const;
	// BW1W120 005c68c0 BW1M119 01357d80
	bool32_t IsClickToContinueTimeComplete() const;
	// BW1W120 005c69b0 BW1M119 01022840
	HELP_INTERFACE_RESULT ProcessInterface(LHCoord* pos, bool32_t select_lock_off, bool32_t apply_lock_off);
	// BW1W120 005c6e20 BW1M119 013573b0
	static HELP_SPIRIT_TYPE GetSpiritWhoTalks(unsigned long text);
#ifdef VERSION_BW1WCI
	// BW1WCI 005dbfe0 BW1MCI119 0137a560
	void ClearHelpTextSoundAndText();
#endif
#ifdef VERSION_BW1WCI
	// BW1WCI 005dc150 BW1MCI119 0137a3f0
	void SetWideScreen(bool32_t widescreen, long task);
#else
	// BW1W120 005c6ad0 BW1M119 01357c40
	void SetWideScreen(bool32_t widescreen, unsigned long task);
#endif
	// BW1W120 005c6b60 BW1M119 01020020
	float GetWideScreenPercentage() const;
	// BW1W120 005c6bb0 BW1M119 01020170
	void UpdateWideScreen();
	// BW1W120 005c6c40 BW1M119 013577b0
	void SetWideScreenTrasitionOff();
	// BW1W120 005c6c50 BW1M119 0101e730
	bool32_t IsInWideScreenTransition() const;
	// BW1W120 005c6c90 BW1M119 inlined
	void SetReadSpeed(float speed);
	// BW1W120 005c6ca0 BW1M119 01357670
	float GetReadSpeed() const;
	// BW1W120 005c6cb0 BW1M119 013575e0
	float GetReadSpeedMultiplier() const;
	// BW1W120 005c6cf0 BW1M119 01357440
	void ReadRegistrySettings();
	// BW1W120 005c6e00 BW1M119 inlined
	bool32_t IsSpiritPointing();
#ifdef VERSION_BW1WCI
	// BW1WCI inlined BW1MCI119 01088620
	long GetWideScreenControl() const { return WideScreenControl; }
#else
	// BW1W120 inlined BW1M119 010867f0
	uint32_t GetWideScreenControl() const { return WideScreenControl; }
#endif
	// BW1W120 inlined BW1M119 inlined
	// BW1WCI inlined BW1MCI119 01522790
	bool32_t IsInScriptWideScreen() const { return WideScreen && GetWideScreenControl(); }
	// BW1W120 005c8280 BW1M119 0135a370
	void TriggerCategory(HELP_SET_CATEGORY category);
	// BW1W120 005c8330 BW1M119 0135ab30
	void SetBubbleProperties(Object* object, unsigned long script_id, DYK_CATEGORY category);
	// BW1W120 005c83d0 BW1M119 01017a30
	void DrawBubble();
	// BW1W120 005c8490 BW1M119 0135a9b0
	void InitBubble();
	// BW1W120 005c8530 BW1M119 0135a870
	bool32_t BubbleCallBack(int index, LH3DColor* colour, wchar_t** text, float* scale, GatheringText** font);
	// BW1W120 005c8620 BW1M119 0135a7d0
	static int __stdcall BubbleCallBackStub(int index, unsigned long user, LH3DColor* colour, wchar_t** text,
	                                        float* scale, GatheringText** font);
	// BW1W120 005c86b0 BW1M119 0108b4f0
	void ProcessConditions();
	// BW1W120 005c8720 BW1M119 0135aca0
	bool32_t ConditionSuccess(Object* object, HELP_SYSTEM_MESSAGE_SET set, HELP_SYSTEM_CONDITION condition);
	// BW1W120 005c89a0 BW1M119 null
	bool32_t ProcessInterfaceMessageSets();
	// BW1W120 005c8e60 BW1M119 0135b400
	bool32_t HasTimeElaspedSinceMessageSent(HELP_SYSTEM_MESSAGE_SET set, float seconds) const;
	// BW1W120 005c81e0 BW1M119 0135a410
	HELP_SYSTEM_MESSAGE_SET GetRandomBanterSet();
	// BW1W120 005c81c0 BW1M119 0108f5b0
	void ProcessBanter();
	// BW1W120 005c8b80 BW1M119 0135b8c0
	uint32_t RunMessageSet(HELP_SYSTEM_MESSAGE_SET set, GameThingWithPos* thing);
	// BW1W120 005c8c40 BW1M119 0135b770
	uint32_t StopHelpScriptsForNewHelp();
	// BW1W120 005c8c80 BW1M119 0135b710
	uint32_t StopRunningScripts();
	// BW1W120 005c8ce0 BW1M119 0135b520
	uint32_t RunMessage(unsigned long start_text, unsigned long end_text, char* script);
	// BW1W120 005c9490 BW1M119 null
	uint32_t RunNotInterestedMessage();
	// BW1W120 005c94a0 BW1M119 0135c210
	void GetHelpQueryOnGameThingWithPos(GameThingWithPos* thing);
	// BW1W120 005c9780 BW1M119 0135bf60
	void GetHelpQueryAtPosition(const MapCoords& coords);
	// BW1W120 005c98e0 BW1M119 0135bea0
	void HelpQuery();
	// BW1W120 005c6e60 BW1M119 0101f6a0
	bool32_t CurrentTextShouldBeDrawn();
	// BW1W120 005c5b50 BW1M119 013592b0
	void SetTextIcon(BINDABLE_ACTIONS action);
	// BW1W120 005c5f50 BW1M119 01359030
	HelpHistoryLine* GetFromHistory(int index);
	// BW1W120 inlined BW1M119 014ffc90
	HelpText* GetHelpText() { return Text; }
};

#endif /* BW1_DECOMP_HELP_SYSTEM_INCLUDED_H */
