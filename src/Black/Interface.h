#ifndef BW1_DECOMP_INTERFACE_INCLUDED_H
#define BW1_DECOMP_INTERFACE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */
#include <stddef.h>

#include <LHALL/Released/Headers/LHReleasedOSFile.h> /* For struct LHReleasedOSFile */
#include <Lionhead/LHLib/ver5.0/LHFastPointer.h>
#include <chlasm/Enum.h> /* For enum IMMERSION_EFFECT_TYPE */

#include "BaseInfo.h"                /* For struct BaseInfo */
#include "BindableAction.h"          /* For enum BINDABLE_ACTIONS */
#include "CameraHelpTypes.h"         /* For enum KEYALIGN */
#include "GameReturns.h"             /* For enum GAME_RETURNS */
#include "GameThingWithPos.h"        /* For struct GameThingWithPos */
#include "GestureSystemPacketData.h" /* For struct GestureSystemPacketData */
#include "InterfaceActionState.h"    /* For enum INTERFACE_ACTION_STATE */
#include "InterfaceCollide.h"        /* For struct GInterfaceCollide */
#include "InterfaceFlags.h"          /* For struct GInterfaceFlags */
#include "InterfaceHandState.h"      /* For struct InterfaceHandState */
#include "InterfaceMessage.h"        /* For enum INTERFACE_MESSAGE_TYPES */
#include "InterfaceMessageBuffer.h"  /* For struct GInterfaceMessageBuffer */
#include "PlayerName.h"              /* For _PLAYER_NAME_COUNT */

enum HELP_EVENT_TYPE;
enum HELP_INTERFACE_RESULT;
enum PACKET_TYPE;

// Immersion Foundation Classes: keep an effect's current iteration count
#define IMM_EFFECT_DONT_CHANGE 0x80000000

#define INTERFACE_HAND_STEP_DIVISOR           4
#define INTERFACE_HAND_MAX_STEP               ((MAP_COORDS_FRACTION_MAX + 1) / 4)
#define INTERFACE_HAND_SNAP_STEP              ((MAP_COORDS_FRACTION_MAX + 1) / 16)
#define INTERFACE_NO_CROSS_TIME               250
#define INTERFACE_HAND_PLUCK_TIME             225
#define INTERFACE_LAST_RCLICKED_FORGET_TIME   15.0f
#define INTERFACE_SPELL_GESTURE_COUNT         3
#define INTERFACE_GESTURE_RECOGNISE_DELAY     0.4f
#define INTERFACE_HAND_PATH                   "Data\\CTR\\hh.hbn"
#define INTERFACE_HAND_SIZE                   10.0f
#define INTERFACE_SPARKLE_ROTATION_SPEED      0.0005f
#define INTERFACE_SPARKLE_FRAMES_PER_ROW      4
#define INTERFACE_SPARKLE_COLOUR              0x30000000
#define INTERFACE_SPARKLE_SIZE                3.0f
#define INTERFACE_PICKUP_SAMPLE_COUNT         7
#define INTERFACE_FIGHT_LOW_HIT_HEIGHT        0.33f
#define INTERFACE_FIGHT_HIGH_HIT_HEIGHT       0.66f
#define INTERFACE_LANDSCAPE_MIN_HAND_DISTANCE 10.0f
#define INTERFACE_APPLY_OBJECT_SEARCH_RADIUS  5.0f
#define INTERFACE_SPLASH_HEIGHT               0.2f
#define INTERFACE_SPLASH_CIRCLE_GROWTH        7.0f
#define INTERFACE_SPLASH_CIRCLE_ALPHA         0xb0000000
#define INTERFACE_LEADER_TEAM_MEMBER_NUMBER   1
#define INTERFACE_POWER_UP_VISUAL_DURATION    5.0f
#define INTERFACE_HIDDEN_SCRIPT_LAND          1
#define INTERFACE_HIDDEN_SCRIPT_NAME          "HiddenScript"
#define INTERFACE_FIGHT_SPELL_LEARNT          0.999f
#define INTERFACE_GLOVE_SWIPE_MICKEYS         500.0f
#define INTERFACE_GLOVE_SWIPE_RETURN_MICKEYS  -200.0f

// Forward Declares

class Base;
class CHand;
class CImmCompoundEffect;
class CImmMouse;
class CImmPeriodic;
class CImmProject;
class Creature;
class GInterfaceStatus;
class GPlayer;
class GameOSFile;
class GameThing;
class ImmersionData;
struct LHCoord;
class LH3DObject;
class LHPlayer;
struct LHPoint;
class LookingForArray;
class Object;
class WorshipSpellIcon;
class Leash;
struct LiquidParticleGroup;
class SpellSeed;

struct InterfaceLimitFlags
{
	uint8_t Inactive : 1;
	uint8_t OnlyInteractWithHighlights : 1;
	uint8_t NoEmptyHandApply : 1;

	// BW1W120 inlined BW1M119 inlined
	InterfaceLimitFlags() { Clear(); }
	// BW1W120 inlined BW1M119 01364320
	void Clear() { *(uint8_t*)this = 0; }
	// BW1W120 inlined BW1M119 inlined
	bool IsOnlyInteractWithHighlights() const;
	// BW1W120 inlined BW1M119 inlined
	void SetOnlyInteractWithHighlights() { OnlyInteractWithHighlights = 1; }
	// BW1W120 inlined BW1M119 inlined
	void SetNoEmptyHandApply() { NoEmptyHandApply = 1; }
};

class GInterface : public GameThingWithPos
{
public:
	// BW1W120 005d05f0 BW1M119 01360150
	void                    Validate();
	InterfaceLimitFlags     Limits;
	LiquidParticleGroup*    liquid_particle_group;
	GInterfaceFlags         flags;
	INTERFACE_ACTION_STATE  ActionState;
	bool32_t                InInfluence;
	uint32_t                field_0x4c;
	LHReleasedOSFile        file;                                /* 0x50 */
	bool32_t                PlayBack;                            /* 0x15c */
	uint32_t                PlayBackTask;                        /* 0x160 */
	uint32_t                PlayBackStartTime;                   /* 0x164 */
	uint32_t                PlayBackStartRenderTime;             /* 0x168 */
	GESTURE_TYPE            PowerUpGestures[POWER_UP_TYPE_LAST]; /* 0x16c */
	GESTURE_TYPE            Gesture;
	bool                    PowerUpVisualActive; /* 0x17c */
	LHPoint                 PowerUpVisualPos;    /* 0x180 */
	float                   PowerUpVisualScale;  /* 0x18c */
	uint32_t                PowerUpVisualLevel;  /* 0x190 */
	float                   PowerUpVisualTime;   /* 0x194 */
	Leash*                  LocalLeash;
	Leash*                  CreatureInteractLeash;
	Leash*                  ObjectInteractLeash;
	GestureSystemPacketData GesturePacketData; /* 0x1a4 */
	LHPlayer*               player;
	GESTURE_TYPE            SpellSelectionGestures[SPELL_SEED_TYPE_LAST][INTERFACE_SPELL_GESTURE_COUNT]; /* 0x1c0 */
	bool                    SpellSelectionCandidates[SPELL_SEED_TYPE_LAST];                              /* 0x328 */
	bool                    SpellSelectionExpected[GESTURE_TYPE_LAST];                                   /* 0x346 */
	uint32_t                SpellSelectionStep;                                                          /* 0x360 */
	bool                    SpellSelectionActive;                                                        /* 0x364 */
	float                   SpellSelectionTime;                                                          /* 0x368 */
	GESTURE_TYPE            SpellSelectionGesture;                                                       /* 0x36c */
	bool                    SelectingLeashType;
	bool                    LeashSelectionActive;
	float                   LeashSelectionTime;                        /* 0x374 */
	float                   GestureRecogniseDelay;                     /* 0x378 */
	bool32_t                OtherCreatureSelected[_PLAYER_NAME_COUNT]; /* 0x37c */
	GInterfaceStatus*       status;
	LHFastPointer<CHand>    hand; /* 0x3a0 */
	InterfaceHandState      HandState;
	GInterfaceCollide       HandRenderCollide; /* 0x3b0 */
	float                   ObjectHoverTime;
	Object*                 LastCollideObject;
	GInterfaceCollide       Collide;        /* 0x3e8 */
	LHCoord                 ScreenCursorXY; /* 0x418 */
	LHCoord                 ScreenCursorChangeXY;
	LHCoord                 LocalScreenCursorXY;
	GInterfaceMessageBuffer MessageBuffers; /* 0x430 */
	uint32_t                AppliedTurn;
	uint32_t                ApplyRecievedPacketTurn;
	bool32_t                CameraMoved;
	bool32_t                TugStarted;
	uint32_t                ActionStartTime;
	uint32_t                ActionStartGameTurn;
	BaseInfo                LastRClickedObject;
	uint32_t                LastRClickedTurn;
	MapCoords               LastRClickedPos; /* 0x46c */
	uint32_t                LastRClickedPosTurn;

	// Override methods

	// BW1W120 005ce3a0 BW1M119 01363e50
	virtual ~GInterface();
	// BW1W120 005ce480 BW1M119 01363bb0
	virtual void ToBeDeleted(int param_1);
	// BW1W120 005cec50 BW1M119 01362d00
	virtual int Get3DSoundPos(LHPoint* param_1);
	// BW1W120 005ce2c0 BW1M119 0106b890
	virtual GPlayer* GetPlayer();
	// BW1W120 005ce300 BW1M119 0135fe70
	virtual char* GetDebugText();
	// BW1W120 005d04d0 BW1M119 01360520
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 005d0490 BW1M119 013605b0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 005ce2f0 BW1M119 0135fe30
	virtual uint32_t GetSaveType();
	// BW1W120 005d0590 BW1M119 013601b0
	virtual void SaveExtraData(GameOSFile& file);
	// BW1W120 005d0510 BW1M119 01360310
	virtual void ResolveLoad();
	// BW1W120 005ce2e0 BW1M119 01076df0
	virtual bool32_t IsActive() const;
	// BW1W120 005ce2d0 BW1M119 0135fdf0
	virtual const char* GetText();

	// Constructors

	// BW1W120 005ce130 BW1M119 01363f90
	GInterface();

	// Non-virtual methods

	// BW1W120 005d0730 BW1M119 0135feb0
	Object* GetLastRClickedObject();
	// BW1W120 005d06e0 BW1M119 0135ff10
	void ToggleLeash();
	// BW1W120 inlined BW1M119 01084cb0
	MapCoords& GetHandRenderCollidePos() { return HandRenderCollide.GetPos(); }
	// Inliner IL size: <= 40
	// BW1W120 inlined BW1M119 inlined
	GInterfaceCollide& GetHandRenderCollide() { return HandRenderCollide; }
	// BW1W120 005d8a10 BW1M119 0136f240
	void StartImmersion(IMMERSION_EFFECT_TYPE type, unsigned long count = IMM_EFFECT_DONT_CHANGE);
	// BW1W120 005d89f0 BW1M119 0136f2e0
	static void ActualStartImmersion(IMMERSION_EFFECT_TYPE type, unsigned long count);
	// BW1W120 005cee20 BW1M119 010059f0
	bool32_t InGameEditor() const;
	// BW1W120 005d0410 BW1M119 013606d0
	bool32_t KeyBoardRepeatSpell();
	// BW1W120 005d03d0 BW1M119 013607c0
	bool32_t KeyBoardStartSpellSelectionSystem();
	// BW1W120 005cf300 BW1M119 0106bef0
	void ProcessPowerUpSystem();
	// BW1W120 005d01f0 BW1M119 013608a0
	bool DoLeashSelectionSystem(LookingForArray& looking_for);
	// BW1W120 005d8dd0 BW1M119 0136efb0
	void SetImmersionGainAndFrequency(IMMERSION_EFFECT_TYPE type, unsigned long period, unsigned long magnitude);
	// BW1W120 005d8d00 BW1M119 0136f050
	void SetPeriodAndDurationKeepingRatio(IMMERSION_EFFECT_TYPE type, float percentage);
	// BW1W120 005d8320 BW1M119 010935d0
	void UpdateCollideImmersion();
	// BW1W120 005d8af0 BW1M119 0136f110
	void StopAllImmersion();
	// BW1W120 005d81c0 BW1M119 0136f7f0
	void ResetImmersion();
	// BW1W120 005d8a80 BW1M119 0136f1a0
	void StopImmersion(IMMERSION_EFFECT_TYPE type);
	// BW1W120 005d8ea0 BW1M119 0136ffa0
	void GetLeashStartPoint(LHPoint* point, bool use_safe_buffer);
	// BW1W120 005d8610 BW1M119 0136f3c0
	bool32_t IsImmersionPlaying(IMMERSION_EFFECT_TYPE type);
	// BW1W120 005d8150 BW1M119 0136f910
	IMMERSION_EFFECT_TYPE GetHandObjectImmersion();
	// BW1W120 005d8190 BW1M119 0136f860
	IMMERSION_EFFECT_TYPE GetHandOverObjectImmersion();
	// BW1W120 005d81e0 BW1M119 0136f720
	IMMERSION_EFFECT_TYPE GetTempleImmersion();
	// BW1W120 005d8250 BW1M119 inlined
	IMMERSION_EFFECT_TYPE GetFrontEndImmersion();
	// BW1W120 005d82a0 BW1M119 0136f580
	IMMERSION_EFFECT_TYPE GetHandOverPosImmersion();
	// BW1W120 005d84a0 BW1M119 0136f4c0
	static CImmPeriodic* GetPeriodic(IMMERSION_EFFECT_TYPE type, unsigned long offset = 0);
	// BW1W120 005d86a0 BW1M119 0136f380
	static void InitImmersionData();
	// BW1W120 005d8930 BW1M119 0136f340
	static void ReleaseImmersionData();
	// BW1W120 005d8b30 BW1M119 null
	void ChangeImmersionBaseParams(IMMERSION_EFFECT_TYPE type, unsigned long gain, long angle);
	// BW1W120 005d8bb0 BW1M119 null
	void ChangeImmersionStrength(float strength);
	// BW1W120 005d8c50 BW1M119 null
	void SetImmersionFrequency(IMMERSION_EFFECT_TYPE type, float frequency);
	// BW1W120 inlined BW1M119 014f6790
	static bool32_t IsImmersionInstalled() { return IMouse != NULL; }

	// BW1W120 00d18588 BW1M119 01b1d9e8
	static CImmMouse* IMouse;
	// BW1W120 00d18584 BW1M119 01b1d9e4
	static CImmProject* IMouseProject;
	// BW1W120 00d18580 BW1M119 01b1d9e0
	static CImmCompoundEffect** ICompoundEffect;
	// BW1W120 00d1857c BW1M119 01b1d9dc
	static IMMERSION_EFFECT_TYPE ImmersionTypePrev;
	// BW1W120 00d18578 BW1M119 01b1d9d8
	static bool32_t ImmersionWasPlaying;
	// BW1W120 00bf2320 BW1M119 019787a0
	static ImmersionData ImmersionTable[IMMERSION_EFFECT_TYPE_LAST];
	// BW1W120 00d17d10 BW1M119 01b1d974
	static bool AlwaysDrawGesture;

	// BW1W120 005d9510 BW1M119 0136fa00
	void SetLocalLeashFromInterfaceStatus();
	// BW1W120 005d0460 BW1M119 01360640
	bool32_t IsLastRClickedPosNear(const MapCoords& pos, float distance) const;
	// BW1W120 005d56c0 BW1M119 0107d9c0
	bool32_t SendObjectDrawCollision(Object* object, float distance, LH3DObject* lh3d_object);
	// BW1W120 005d5980 BW1M119 01025e60
	bool32_t SendScreenCursorCollision(LHCoord* coord);
	// BW1W120 005d5a30 BW1M119 0136d240
	bool32_t SendBubbleCollision(Bubble* bubble, float distance);
	// BW1W120 005ced10 BW1M119 013629e0
	Object* GetInteractObject();
	// BW1W120 005dbf40 BW1M119 0100f650
	void UpdateStatusInfo(const MapCoords& coords, const LHPoint& velocity, const LHPoint& direction, const LHPoint& up,
	                      unsigned char sequence);
	// BW1W120 005dbf70 BW1M119 01004900
	void UpdateStatusInfo(const MapCoords& coords, const LHPoint& point);
	// BW1W120 005dbf90 BW1M119 01001d80
	void UpdateStatusInfo(const LHPoint& camera_pos, const LHPoint& camera_focus);
	// BW1W120 005da8a0 BW1M119 01371860
	bool32_t ApplyUnlockProcess(Object* object, unsigned long unlock_value);
	// BW1W120 005da950 BW1M119 01371640
	bool32_t StartLockedSelect(Object* object);
	// BW1W120 005daa10 BW1M119 01371560
	bool32_t EndLockedSelect(Object* object);
	// BW1W120 005da8f0 BW1M119 01371770
	bool32_t EmptyHand();
	// BW1W120 005da2d0 BW1M119 013721d0
	bool32_t GiveHandObjectToInterfaceObject(Object* object, bool32_t hand_orientation);
	// BW1W120 005da650 BW1M119 01371be0
	bool32_t TapInterfaceObject(Object* object);
	// BW1W120 005daa70 BW1M119 01371480
	bool32_t InteractWithMapCoordObject(Object* object);
	// BW1W120 005daad0 BW1M119 013713a0
	bool32_t FightApplyToObject(Object* object, unsigned long action);
	// BW1W120 005dab50 BW1M119 01371230
	bool32_t FightSelectToObject(Object* object, unsigned long action);
	// BW1W120 005dab20 BW1M119 01371310
	bool32_t EndFightToObject(unsigned long time);
	// BW1W120 005daba0 BW1M119 01371160
	bool32_t InterfaceRequestSpell(SPELL_SEED_TYPE type);
	// BW1W120 005dabf0 BW1M119 013710b0
	bool32_t InterfaceRequestSpellPrevious();
	// BW1W120 005dac30 BW1M119 01370fe0
	bool32_t RequestPowerUp(WorshipSpellIcon* icon, POWER_UP_TYPE type);
	// BW1W120 005da1a0 BW1M119 013723c0
	bool32_t ApplyInterfaceObjectToHandObject(Object* object, GestureSystemPacketData* data);
	// BW1W120 005da400 BW1M119 01372050
	bool32_t ApplyCoordToHandObject(GestureSystemPacketData* data);
	// BW1W120 005da4d0 BW1M119 01371ec0
	bool32_t SelectMapCoordToFight(const MapCoords& coords);
	// BW1W120 005da590 BW1M119 01371d30
	bool32_t ApplyMapCoordToFight(const MapCoords& coords);
	// BW1W120 005da6f0 BW1M119 01371930
	bool32_t PlaceObjectInMagicHand(Object* object);
	// BW1W120 00519960 BW1M119 010261b0
	static void SendInvisibleDrawCollision(Object* object, LHPoint* pos, float radius);

	// BW1W120 005d0560 BW1M119 01360280
	void ResolveLoadForCreature();
	// BW1W120 005ce420 BW1M119 01363cb0
	void DoGestureVisual(bool start_immersion);
	// BW1W120 005ce890 BW1M119 inlined
	void UnInitLeash();
	// BW1W120 005cebb0 BW1M119 01053de0
	void ValidateAllInterfaceStatus() const;
	// BW1W120 005cecc0 BW1M119 010065f0
	void UpdateHelpProfile();
	// BW1W120 005cecf0 BW1M119 0109edf0
	void AddLocalScreenCursorXY(LHCoord* coord);
	// BW1W120 005ced40 BW1M119 null
	bool32_t IsHandNotInteracting();
	// BW1W120 005ced60 BW1M119 01362920
	Object* RemoveFromCurrentHand();
	// BW1W120 005cee30 BW1M119 013623c0
	void StartPowerUpSystem();
	// BW1W120 005cee80 BW1M119 01362280
	bool32_t InitPowerUpSystem();
	// BW1W120 005cef50 BW1M119 01077c70
	bool32_t IsPowerUpSystem();
	// BW1W120 005cef80 BW1M119 inlined
	bool32_t StartLeashSelectionSystem();
	// BW1W120 005cefa0 BW1M119 null
	bool32_t fn_005CEFA0();
	// BW1W120 005cefb0 BW1M119 0107c1d0
	bool32_t IsLeashSelectionSystem();
	// BW1W120 005cf010 BW1M119 013620e0
	bool32_t StartSpellSelectionSystem(GESTURE_TYPE gesture);
	// BW1W120 005cf040 BW1M119 01361da0
	bool32_t InitSpellSelectionSystem(GESTURE_TYPE gesture);
	// BW1W120 005cf1c0 BW1M119 010210b0
	bool32_t IsSpellSelectionSystem();
	// BW1W120 005cf200 BW1M119 01021550
	bool32_t IsContRecSystem();
	// BW1W120 005cf220 BW1M119 inlined
	bool32_t IsGestureMatched(GESTURE_TYPE gesture);
	// BW1W120 005cf270 BW1M119 01361c50
	GESTURE_TYPE GetPowerUpResult();
	// BW1W120 005cf290 BW1M119 null
	bool32_t IsCameraModeNew3();
	// BW1W120 005cf2d0 BW1M119 01081940
	bool CanPlayerGestureWhenCameraMoving();
	// BW1W120 005cfae0 BW1M119 013612e0
	bool DoSpellSelectionSystem(LookingForArray& looking_for);
	// BW1W120 005cfde0 BW1M119 01360f80
	bool DoCreatureFightSelectionSystem(LookingForArray& looking_for);
	// BW1W120 005d0000 BW1M119 01360c10
	bool DoPowerUpSystem(LookingForArray& looking_for);
	// BW1W120 inlined BW1M119 01363b60
	void SetHandState(HAND_STATE state) { HandState.hand_state = state; }
	// BW1W120 inlined BW1M119 01363ae0
	void ClearInterfaceCollide() { Collide.Clear(); }

	// BW1W120 005ce4d0 BW1M119 01363950
	void SetToZero();
	// BW1W120 005ce670 BW1M119 013637d0
	void Init(uint8_t player_number);
	// BW1W120 005ce750 BW1M119 013636d0
	void UnInit();
	// BW1W120 005ce7f0 BW1M119 01363560
	void InitLeash();
	// BW1W120 005ce920 BW1M119 01363380
	void SetupHand();
	// BW1W120 005ce9e0 BW1M119 0107de50
	void PreDrawProcess();
	// BW1W120 005ceab0 BW1M119 0107ff30
	void PostDrawProcess();
	// BW1W120 00518640 BW1M119 010200c0
	void Draw();
	// BW1W120 005d9310 BW1M119 01034250
	static void DrawAllLeashes();
	// BW1W120 005cec10 BW1M119 01028060
	void Process();
	// BW1W120 005cedb0 BW1M119 01086500
	void ProcessFrameUpdates();
	// BW1W120 005db3f0 BW1M119 01373720
	void EndPlayBack();
	// BW1W120 005db710 BW1M119 01074d00
	bool32_t IsPlayBack(unsigned long task) const;
	// BW1W120 005dacd0 BW1M119 null
	void StartRecording();
	// BW1W120 005dad30 BW1M119 null
	void EndRecording();
	// BW1W120 005dad50 BW1M119 null
	bool32_t IsRecording();
	// BW1W120 inlined BW1M119 010789b0
	CHand* GetRenderHand() { return hand.Get(); }
	// BW1W120 inlined BW1M119 01365320
	LHCoord& GetScreenCursorXY() { return ScreenCursorXY; }
	// BW1W120 inlined BW1M119 013664e0
	GestureSystemPacketData* GetGesturePacketData() { return &GesturePacketData; }
	// BW1W120 inlined BW1M119 01079860
	GInterfaceStatus* GetStatus() { return status; }
	// Inliner IL size: <= 40
	// BW1W120 inlined BW1M119 01018b30
	bool32_t IsInInfluence() const { return InInfluence; }
	// BW1W120 inlined BW1M119 014f3b00
	HAND_STATE GetHandState() { return HandState.hand_state; }
	// BW1W120 inlined BW1M119 01023a00
	INTERFACE_ACTION_STATE GetActionState() const { return ActionState; }
	// BW1W120 005dad60 BW1M119 013742f0
	void StartPlayBack(char* path, uint32_t task, bool32_t without_hand_modify);
	// BW1W120 005d0610 BW1M119 01086440
	void UpdateHandRenderCollide();
	// BW1W120 005d5a70 BW1M119 010768d0
	void UpdateInterfaceCollide();
	// BW1W120 005d6590
	bool32_t MoveHandTo(Object* object);
	// BW1W120 005d65c0
	bool32_t MoveHandTo(const MapCoords& pos);
	// BW1W120 005d65f0
	bool32_t MoveHandTo(int cell_x, int cell_z);
	// BW1W120 005d6700
	void MoveHandBy(int dx, int dy);
	// BW1W120 005d7e40 BW1M119 01077010
	void CalculateHandState();
	// BW1W120 005d7f20 BW1M119 01077820
	HAND_STATE CalculateHandStateNormal();
	// BW1W120 005d8090 BW1M119 010a2800
	HAND_STATE CalculateHandLandscapeState();
	// BW1W120 005d80c0 BW1M119 0136d520
	HAND_STATE CalculateLockedSelectState();
	// BW1W120 005d8100 BW1M119 0136d4a0
	HAND_STATE CalculateHandStateIntOff();
	// BW1W120 005ce3f0 BW1M119 01363de0
	static void SetupStatics();
#ifdef VERSION_BW1W130
	static int GetPlayerGloveIndex(unsigned long player_number);
#endif
	// BW1W120 005ce410 BW1M119 01363d80
	static void ReleaseStatics();
	// BW1W120 005d78d0 BW1M119 01087140
	static void CalculateToolTip(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
	                             HELP_EVENT_TYPE* event);
	// BW1W120 005d67d0 BW1M119 0136edf0
	static void CalculateInCitadel(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
	                               HELP_EVENT_TYPE* event);
	// BW1W120 005d67f0 BW1M119 01087f60
	static bool32_t CalculateLeashToolTip(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
	                                      HELP_EVENT_TYPE* event);
	// BW1W120 005d6980 BW1M119 0101ee20
	static void CalculateMoveToolTip(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
	                                 HELP_EVENT_TYPE* event);
	// BW1W120 005d6c10 BW1M119 0136e980
	static void CalculateMagicCast(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
	                               HELP_EVENT_TYPE* event);
	// BW1W120 005d6d70 BW1M119 0136e6c0
	static void CalculatePickUpOrCatch(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
	                                   HELP_EVENT_TYPE* event);
	// BW1W120 005d6f40 BW1M119 01086dd0
	static void CalculateObjectInHand(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
	                                  HELP_EVENT_TYPE* event);
	// BW1W120 005d7190 BW1M119 0136ddc0
	static void CalculateOverObject(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
	                                HELP_EVENT_TYPE* event);
	// BW1W120 005d76c0 BW1M119 0136dbe0
	static void CalculateDuringFight(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
	                                 HELP_EVENT_TYPE* event);
	// BW1W120 005d77c0 BW1M119 0136da00
	static void CalculateCanSelectLock(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
	                                   HELP_EVENT_TYPE* event);
	// BW1W120 005ceba0 BW1M119 01362e80
	bool32_t LoadFiles();
	// BW1W120 005d9130 BW1M119 01033f60
	void UpdateAllLeashes();
	// BW1W120 005d94a0 BW1M119 01033e80
	static void UpdateLocalLeashesFromInterfaceStatus();
	// BW1W120 005d9d80 BW1M119 010042e0
	bool32_t SendMessageA(INTERFACE_MESSAGE_TYPES message, LHCoord* coord);
	// BW1W120 005d9dd0 BW1M119 0109e2e0
	bool32_t SendMessageA(INTERFACE_MESSAGE_TYPES message);
	// BW1W120 005d98e0 BW1M119 010a0c10
	bool32_t MessageSetSelect();
	// BW1W120 005d9900 BW1M119 010a0d50
	bool32_t MessageSetSelectLockOff();
	// BW1W120 005d9910 BW1M119 01370ca0
	bool32_t MessageSetApply();
	// BW1W120 005d9930 BW1M119 01370ad0
	bool32_t MessageSetDoubleApply();
	// BW1W120 005d9960 BW1M119 01370c30
	bool32_t MessageSetApplyLockOff();
	// BW1W120 005d9970 BW1M119 0100f560
	bool32_t MessageSetScreenCursorXY(LHCoord* coord);
	// BW1W120 005d99c0 BW1M119 010a0cb0
	bool32_t MessageSetScrollZoomToPos();
	// BW1W120 005d99e0 BW1M119 0109bda0
	bool32_t LocalMessageSetScreenCursorXY(LHCoord* coord);
	// BW1W120 005d9a10 BW1M119 010987d0
	void PreMessageProcess();
	// BW1W120 005d9a20 BW1M119 01074d60
	void ProcessMessageBuffer();
	// BW1W120 005d9bc0 BW1M119 01096580
	bool32_t ProcessMessage(GInterfaceMessage* message);
	// BW1W120 005daee0 BW1M119 01373800
	int NextPlayBack(bool32_t single_record, bool32_t* processed);
	// BW1W120 inlined BW1M119 01003980
	void SetScreenCursorChangeXY(LHCoord* coord) { ScreenCursorChangeXY = *coord; }
	// BW1W120 inlined BW1M119 01080130
	GInterfaceCollide& GetCollide() { return Collide; }
	// BW1W120 inlined BW1M119 inlined
	void SetCollide(const GInterfaceCollide& collide) { Collide = collide; }
	// BW1W120 005ce910 BW1M119 01363530
	void Cheat();
	// BW1W120 005d0690 BW1M119 0135ffe0
	bool32_t IsLeaderInterface();
	// BW1W120 005da0c0 BW1M119 01372740
	bool32_t RemoveCurrentHandObjectAndPlaceOnMap(const MapCoords& pos, Object* object);
	// BW1W120 005da100 BW1M119 013725b0
	GAME_RETURNS ApplyChangesToHand(GAME_RETURNS ret, Object* object, const MapCoords* coords);
	// BW1W120 005d95e0 BW1M119 0136f9b0
	float GetLocalLeashAppliedForce();
	// BW1W120 005d1010 BW1M119 01076e30
	void InterfaceActionValidateObjectsForStates();
	// BW1W120 005d1100 BW1M119 0108a420
	bool32_t InterfaceStateIsHandObjectRelated();
	// BW1W120 005d1110 BW1M119 010838b0
	bool32_t InterfaceStateIsCollideObjectRelated();
	// BW1W120 005d1120 BW1M119 01031930
	void InterfaceActionProcess();
	// BW1W120 005d2a70 BW1M119 01028300
	HELP_INTERFACE_RESULT InterfaceActionProcessFirstGUIFeatures();
	// BW1W120 005d2980 BW1M119 01367fc0
	void SetActionState(INTERFACE_ACTION_STATE state);
	// BW1W120 005d2990 BW1M119 010272e0
	bool32_t IsMyCreatureFighting();
	// BW1W120 005d29c0 BW1M119 01029660
	void ResetActionState();
	// BW1W120 005d1260 BW1M119 013698e0
	void InterfaceActionForceToNormal();
	// BW1W120 005d4350 BW1M119 01364a70
	bool32_t InterfaceActionSetEmptyHandPacket();
	// BW1W120 005cedc0 BW1M119 01362540
	void SetActive(bool32_t active);
	// BW1W120 005d1ab0 BW1M119 01097d30
	bool32_t InterfaceActionSetLandscapeMovement();
	// BW1W120 005d1320 BW1M119 010020f0
	bool32_t InterfaceActionSelect();
	// BW1W120 005d2c20 BW1M119 01366f00
	Creature* GetFightingObject();
	// BW1W120 005d21b0 BW1M119 01368710
	bool32_t InterfaceActionDrop();
	// BW1W120 005d2210 BW1M119 01368660
	bool32_t InterfaceActionEndLockedSelect(Object* object);
	// BW1W120 005d2730 BW1M119 013684d0
	bool32_t InterfaceActionStartUsingRSystem(INTERFACE_ACTION_STATE state);
	// BW1W120 005d2770 BW1M119 01368440
	void StartUsingRSystem();
	// BW1W120 005d27b0 BW1M119 013683b0
	void StopUsingRSystem();
	// BW1W120 005d3680 BW1M119 01366060
	void InterfaceActionApplyRecievedPacket();
	// BW1W120 005d36a0 BW1M119 01365fe0
	void InterfaceActionAppliedTurn();
	// BW1W120 005d36d0 BW1M119 01365f00
	void SetRClickedObject(Object* object);
	// BW1W120 005d3880 BW1M119 01077bf0
	SpellSeed* GetSpellSeedInHand();
	// BW1W120 005cead0 BW1M119 0109be40
	void AddToRSystem(LHCoord* coord);
	// BW1W120 005d27f0 BW1M119 01368340
	bool32_t InterfaceActionStartApplyOnRelease();
	// BW1W120 005d4330 BW1M119 01364c40
	bool32_t InterfaceActionSetBubbleGrip();
	// BW1W120 005d4650 BW1M119 01364660
	bool32_t InterfaceActionEndFightAction();
	// BW1W120 005d1330 BW1M119 01369420
	bool32_t InterfaceActionApply();
	// BW1W120 005d1560 BW1M119 013690a0
	bool32_t InterfaceActionApplyObjectInHand();
	// BW1W120 005d1850 BW1M119 01368cd0
	bool32_t InterfaceActionApplyHandObjectToMapCoord();
	// BW1W120 005d1950 BW1M119 01368a00
	bool32_t InterfaceActionStartLockedSelect(Object* object);
	// BW1W120 005d2800 BW1M119 01368020
	bool32_t InterfaceActionPlaceInHand(Object* object);
	// BW1W120 005d2c40 BW1M119 01366bf0
	bool32_t InterfaceActionSelectInterfacePosToFight(const MapCoords& coords);
	// BW1W120 005d2e60 BW1M119 013668e0
	bool32_t InterfaceActionApplyInterfacePosToFight(const MapCoords& coords);
	// BW1W120 005d30d0 BW1M119 01366520
	bool32_t InterfaceActionHandObjectApplyToObject();
	// BW1W120 005d3340 BW1M119 013660f0
	bool32_t InterfaceActionHandObjectApplyToPos();
	// BW1W120 005d3930 BW1M119 01365b40
	bool32_t InterfaceActionTappedObject(Object* object);
	// BW1W120 005d3ef0 BW1M119 01365000
	bool32_t InterfaceActionFightToObject(Object* object, PACKET_TYPE packet_type, bool32_t apply);
	// BW1W120 005d1740 BW1M119 01368e90
	bool32_t InterfaceActionWaitHandPluck(Object* object);
	// BW1W120 005d18f0 BW1M119 01368b80
	bool32_t InterfaceActionFailed(Object* object, const MapCoords& pos);
	// BW1W120 005d1a00 BW1M119 01368870
	bool32_t InterfaceActionBeginStartLockedSelect(Object* object);
	// BW1W120 005d2250 BW1M119 0102e860
	void InterfaceActionUpdateAllInterfaceStatus();
	// BW1W120 005d3080 BW1M119 013667e0
	bool32_t InterfaceActionGiveHandObjectToObject(Object* object, Object* target);
	// BW1W120 005d3700 BW1M119 01071460
	bool32_t ProcessScriptConditions();
	// BW1W120 005d38a0 BW1M119 01365ce0
	bool32_t InterfaceActionActualTap(Object* object);
	// BW1W120 005d39e0 BW1M119 013656b0
	Object* InterfaceActionCheckPosForApplyObject(const MapCoords& pos);
	// BW1W120 005d3d10 BW1M119 01365520
	bool32_t InterfaceActionApplyMapPos(const MapCoords& pos);
	// BW1W120 005d3dd0 BW1M119 01365360
	bool32_t InterfaceActionFightSpecialMove(Creature* creature, long move);
	// BW1W120 005d4180 BW1M119 01364ed0
	bool32_t InterfaceActionApplyLeash(Object* object);
	// BW1W120 005d4440 BW1M119 01364780
	bool32_t InterfaceActionStartLeashInteract();
	// BW1W120 005d4210 BW1M119 01364cb0
	bool32_t InterfaceActionDoubleApply();
	// BW1W120 005d1840 BW1M119 01368e20
	bool32_t InterfaceActionStateCleanHandPluck();
	// BW1W120 005d36c0 BW1M119 0100c110
	bool32_t InterfaceActionStateInterfaceOff();
	// BW1W120 005d4830 BW1M119 0136ca20
	bool32_t InterfaceActionStateLockedSelect();
	// BW1W120 005d4870 BW1M119 0136c940
	bool32_t InterfaceActionStateCleanLockedSelect();
	// BW1W120 005d48d0 BW1M119 0136c830
	bool32_t InterfaceActionStateUsingRecSystem();
	// BW1W120 005d4940 BW1M119 0136c7c0
	bool32_t InterfaceActionStateCleanRSystem();
	// BW1W120 005d4960 BW1M119 0136c710
	bool32_t InterfaceActionStateWaitForSelectLocked();
	// BW1W120 005d4980 BW1M119 0136c690
	bool32_t InterfaceActionStateWaitForGive();
	// BW1W120 005d49a0 BW1M119 0136c610
	bool32_t InterfaceActionStateCleanGive();
	// BW1W120 005d49b0 BW1M119 0136c520
	bool32_t InterfaceActionStateWaitForSelectLockOff();
	// BW1W120 005d4a10 BW1M119 0136c460
	bool32_t InterfaceActionStateWaitForSelectLockOffCompletion();
	// BW1W120 005d4a40 BW1M119 01001ca0
	bool32_t InterfaceActionStateLandscape();
	// BW1W120 005d4a90 BW1M119 0136bcb0
	bool32_t InterfaceActionStateWaitForPlaceInHand();
	// BW1W120 005d4ac0 BW1M119 0136ba80
	bool32_t InterfaceActionStateFighting();
	// BW1W120 005d4c10 BW1M119 0136b940
	bool32_t InterfaceActionStateHandObjectLockedApplyToPos();
	// BW1W120 005d4cb0 BW1M119 0136b880
	bool32_t InterfaceActionStateCleanLockedApply();
	// BW1W120 005d4d00 BW1M119 0136b790
	bool32_t InterfaceActionStateHandObjectLockedApplyToObject();
	// BW1W120 005d4d60 BW1M119 0136b700
	bool32_t InterfaceActionStateCleanApplyRelease();
	// BW1W120 005d4d90 BW1M119 0136b670
	bool32_t InterfaceActionStateWaitForApplyReleaseNoAction();
	// BW1W120 005d4db0 BW1M119 0136b240
	bool32_t InterfaceActionStateWaitForApplyRelease();
	// BW1W120 005d5190 BW1M119 010268f0
	bool32_t InterfaceActionStateNormal();
	// BW1W120 005d5250 BW1M119 0136afb0
	bool32_t InterfaceActionStateWaitForHandPluck();
	// BW1W120 005d53b0 BW1M119 0136af30
	bool32_t InterfaceActionStateBubbleGrip();
	// BW1W120 005d53d0 BW1M119 0136ae00
	bool32_t InterfaceActionStateWaitForStartLockedSelect();
	// BW1W120 005d5460 BW1M119 0136ac50
	bool32_t InterfaceActionStateWaitForDelayOnLeashSupply();
	// BW1W120 005d5500 BW1M119 0136aa10
	bool32_t InterfaceActionStateLeashInteract();
	// BW1W120 005d5650 BW1M119 0136a990
	bool32_t InterfaceActionStateFightSelect();
	// BW1W120 005d5670 BW1M119 0136a910
	bool32_t InterfaceActionStateFightApply();
};

// LHReleasedOSFile already includes its 0x104-byte filename storage.
static_assert(offsetof(GInterface, PlayBack) == 0x15c, "GInterface playback offset is incorrect");
#ifdef VERSION_BW1WCI
static_assert(offsetof(GInterface, hand) == 0x3b8, "GInterface hand offset is incorrect");
static_assert(offsetof(GInterface, HandState) == 0x3bc, "GInterface hand state offset is incorrect");
static_assert(offsetof(GInterface, HandRenderCollide) == 0x3c8, "GInterface collide offset is incorrect");
#else
static_assert(offsetof(GInterface, hand) == 0x3a0, "GInterface hand offset is incorrect");
static_assert(offsetof(GInterface, HandState) == 0x3a4, "GInterface hand state offset is incorrect");
static_assert(offsetof(GInterface, HandRenderCollide) == 0x3b0, "GInterface collide offset is incorrect");
#endif // VERSION_BW1WCI
static_assert(sizeof(LHFastPointer<CHand>) == 4, "GInterface hand pointer size is incorrect");

// BW1W120 00bf3578 BW1M119 01979af4
extern float HandRadius;
// BW1W120 00d1a3a0 BW1M119 01b24308
extern LHPoint HandPosOnLand;
// BW1W120 00d2017c BW1M119 01b24304
extern bool32_t HandIsOverLand;

#endif /* BW1_DECOMP_INTERFACE_INCLUDED_H */
