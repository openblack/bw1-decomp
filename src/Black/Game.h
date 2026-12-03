#ifndef BW1_DECOMP_GAME_INCLUDED_H
#define BW1_DECOMP_GAME_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For int32_t, uint32_t, uint8_t */
#include <stdio.h>
#include <time.h>
#include <windows.h>

#include <chlasm/Enum.h>                   /* For enum TRIBE_TYPE */
#include <chlasm/LHKeyBoard.h>             /* For enum LH_KEY */
#include <Lionhead/LHLib/ver5.0/LHTimer.h> /* For LHTimer */
#include <Lionhead/LHLib/ver5.0/LHMouse.h> /* For enum LH_MOUSE_EVENT_TYPE */

#include "BindableAction.h"    /* For struct CMouse */
#include "CreatureDatabase.h"  /* For struct CreatureDatabase */
#include "Data.h"              /* For struct GData */
#include "GTPointer.h"         /* For GTPointer */
#include "GameLandConstants.h" /* For GAME_LAND_NUMBER_PLAYGROUND */
#include "GameThing.h"         /* For struct GameThing */
#include "GlobalGameLists.h"   /* For struct GlobalGameLists */
#include "KeyBuffer.h"         /* For struct GKeyBuffer */
#include "Landscape.h"         /* For struct GLandscape */
#include "Language.h"          /* For struct GLanguage */
#include "Map.h"               /* For struct GMap */
#include "MapCoords.h"         /* For struct MapCoords */
#include "Network.h"           /* For struct GNetwork */
#include "Packet.h"
#include "PathCreator.h"         /* For struct PathCreator */
#include "Player.h"              /* For enum PLAYER_NAME, struct GPlayer */
#include "PlayerInfo.h"          /* For struct GPlayerInfo */
#include "ScriptCreatureCurse.h" /* For struct ScriptCreatureCurse */
#include "StatsDatabase.h"       /* For struct StatsDatabase */
#include "Setup.h"
#include "TerrainMap.h" /* For struct GTerrainMap */

#define GAME_MILLISECONDS_PER_TURN          100
#define GAME_DEFAULT_MULTIPLAYER_TIME_LIMIT 30
#define TUTORIAL_STATE_ESCAPE_RESET         1
#define GAME_SPEED_MINIMUM                  0.5f
#define GAME_SPEED_MAXIMUM                  2.0f
#define INSTANT_SAVE_MINIMUM_TURNS          3

enum GAME_LOBBY
{
	GAME_LOBBY_NONE = 0,
	GAME_LOBBY_INTERNET = 1,
	GAME_LOBBY_LAN = 2,
};

enum CREATURE_BITS
{
	CREATURE_BITS_LEOPARD,
	CREATURE_BITS_HORSE,
	CREATURE_BITS_MANDRILL,
	CREATURE_BITS_GORILLA,
	CREATURE_BITS_RHINO,
};

enum GAME_VIEW_MODE
{
	GAME_VIEW_MODE_WORLD = 0,
	GAME_VIEW_MODE_INSIDE_CITADEL = 1,
	GAME_VIEW_MODE_FALLING_SPELL_VIDEO = 2,
	GAME_VIEW_MODE_3 = 3
};

enum GAME_LANGUAGE
{
	GAME_LANGUAGE_UK_ENGLISH = 0,
	GAME_LANGUAGE_US_ENGLISH = 1,
	GAME_LANGUAGE_FRENCH = 2,
	GAME_LANGUAGE_GERMAN = 3,
	GAME_LANGUAGE_SWEDISH = 4,
	GAME_LANGUAGE_SPANISH = 5,
	GAME_LANGUAGE_JAPANESE = 6,
	GAME_LANGUAGE_DUTCH = 7,
	GAME_LANGUAGE_BRAZILIAN_PORTUGUESE = 8,
	GAME_LANGUAGE_ITALIAN = 9,
	GAME_LANGUAGE_SIMPLIFIED_CHINESE = 10,
	GAME_LANGUAGE_TRADITIONAL_CHINESE = 11,
	GAME_LANGUAGE_POLISH = 12,
	GAME_LANGUAGE_KOREAN = 13,
	GAME_LANGUAGE_THAI = 14,
	GAME_LANGUAGE_LAST
};

enum GAME_START_TYPE
{
	GAME_START_TYPE_AUTOSAVE,
	GAME_START_TYPE_NEW_GAME,
	GAME_START_TYPE_LOAD_GAME,
	GAME_START_TYPE_MULTIPLAYER,
	GAME_START_TYPE_SKIRMISH,
};

enum GAME_MODE
{
	GAME_MODE_RUNNING = 0x0,
	GAME_MODE_NEW_GAME = 0x1,
	GAME_MODE_RESTART = 0x2,
	GAME_MODE_ONLINE = 0x3,
	GAME_MODE_LOAD_GAME = 0x4,
	GAME_MODE_SKIRMISH = 0x5,
	GAME_MODE_QUITTING = 0x6,
	_GAME_MODE_COUNT = 0x7
};

// Forward Declares

class Base;
struct Config;
struct ControlMap;
class DialogBoxKeyBinding;
class DialogBoxOptions;
class DialogBoxSaveMessage;
class GCamera;
class GClimate;
class GInterface;
class GScript;
class GSoundMap;
class GTribeInfo;
class GameOSFile;
class GestureSystem;
class GestureSystemData;
class GestureSystemDataList;
struct GestureSystemResult;
struct HandPhysicsInfo;
class HelpProfile;
class HelpEditor;
struct CreatureDanceLineInput;
class HelpSystem;
struct LHFilePath;
struct Settings;
struct Temple;
class Town;
class LHVideoPlayer;
class LHMail;
class FallingSpell;
class LHPlayer;
struct SetupBox;
struct SetupControl;

enum GAME_FLAGS
{
	GAME_FLAG_PAUSED = 0x4,
	GAME_FLAG_UNKNOWN_0x20 = 0x20,
	GAME_FLAG_NEEDS_CONTROL_MAP_UPDATE = 0x1000,
	GAME_FLAG_ACTIVATE_CREATURE_DESIRES = 0x2000,
	GAME_FLAG_DRAW_VALUE_SPINNERS = 0x4000,
	GAME_FLAG_CLEARING_MAP = 0x8000,
	GAME_FLAG_AUTO_SAVE_ENABLED = 0x10000,
	GAME_FLAG_SHOW_VILLAGER_NAMES = 0x20000,
	GAME_FLAG_WAIT_FOR_BUILDING_WOOD = 0x40000,
	GAME_FLAG_SHOW_VILLAGER_INFO = 0x200000,
	GAME_FLAG_FORCE_GAME_TURN = 0x400000,
#ifdef VERSION_BW1WCI
	GAME_FLAG_STARTUP_ALLOW_SKIP = 0x800000,
	GAME_FLAG_STARTUP_FORCE_INTRO = 0x1000000,
#endif
};

class GGame : public GameThing
{
public:
	// BW1W120 00d0195c
	static GGame* g_game;
	// Video lifecycle storage. Descriptive identifiers; storage remains extracted.
	static int           VideoFinished;      // 00d0198c
	static int           VideoFramesReady;   // 00d01988
	static int           VideoPreviousPause; // 00d0199c
	static FallingSpell* FallingSpellVideo;  // 00cd3b10
	// Single-reader globals: original names/scope unknown, provisional Game association.
	static float VideoLetterboxScale; // 00bec16c, initial 1.0f
	static char  VideoStatistics[];   // 00cd3618, extent unknown
	// TODO: Original static member name is unrecovered.
	// BW1W120 00d019a9
	static bool ScriptRebootRequested;
	// BW1W120 00d46a78
	static bool32_t DebugDrawCreatureBeliefs;
	// TODO: Original names are unrecovered; shared with tutorial and packet processing.
	// BW1W120 00d019a4
	static uint32_t TutorialState;
	// BW1W120 00d019ac
	static uint32_t StartTime;
	// BW1W120 00d019b0
	static uint32_t MemoryState;
	// TODO: Descriptive name and provisional scope; no writer found in either target.
	// BW1W120 00d0197c
	static uint32_t RepairMissingMothers;
	// BW1W120 00cd3af0
	static SetupBox* RequestorBox;
	// TODO: Descriptive names/scope for game lifecycle globals, confirmed by constructor and teardown.
	// BW1W120 00cd3af8
	static CRITICAL_SECTION VideoTimerSection;
	// BW1W120 00d01834
	static bool SavingMap;
	// BW1W120 00bec1f4
	static bool SystemExit;
	// Descriptive shared scheduler names; original spellings are unrecovered.
	// BW1W120 00d0143c
	static int PacketTimeHistory[10];
	// BW1W120 00d01464
	static unsigned long IncomingQueueHistory[100];
	// BW1W120 00d01978
	static uint32_t NetworkTurnsThisFrame;
	// BW1W120 00bec280
	static bool RenderLoopEnabled;
	// Descriptive name for the Windows-only line-input object.
	// BW1W120 00d01964
	static CreatureDanceLineInput* CreatureDanceLineIn;
	// Descriptive shared lifecycle names; original spellings are unrecovered.
	// BW1W120 00d01970
	static LHMail* Mail;
	// BW1W120 00d01974
	static bool InternetAvailable;
	// TODO: Original names are unrecovered; initialization and loading-screen state.
	// BW1W120 00d019c4
	static bool Initialising;
	// BW1W120 00d01980
	static int LoadingFrameEnabled;
	// BW1W120 00d0196c
	static int FootballEnabled;
	// Extracted filename storage; full extent not established.
	// BW1W120 00d01838
	static char LoadGameFilename[];
	// Loading-screen video; descriptive name and provisional scope.
	// BW1W120 00d318d4
	static LHVideoPlayer* TipVideo;
	// Extracted storage; full array extent is not established.
	// BW1W120 00bea9a0
	static uint8_t RealPlayerMap[];
	// BW1W120 008df608
	static char* const NetworkApplication;
	// BW1W120 008df60c
	static char* const NetworkChannel;
	// BW1W120 008df610
	static char* const NetworkPassword;

	union {
		uint32_t GameFlags;
		struct
		{
			uint32_t : 2;
			uint32_t Paused : 1;
			uint32_t : 11;
			uint32_t ShowBeliefValues : 1;
			uint32_t : 2;
			uint32_t ShowVillagerNames : 1;
			uint32_t WaitForBuildingWood : 1;
			uint32_t : 2;
			uint32_t ShowVillagerInfo : 1;
#ifdef VERSION_BW1WCI
			uint32_t : 3;
#else
			uint32_t : 1;
#endif
			uint32_t CanSkipTutorial : 1;
			uint32_t CanSkipCreatureTraining : 1;
			uint32_t KeepingOldCreature : 1;
		};
	};
	GPlayer          players[0x8];
	uint8_t          PacketBuffer[0x660];
	uint8_t          PacketBufferLength;
	uint8_t          field_0x5979;
	uint8_t          field_0x597a[2];
	StatsDatabase    stats_database;
	CreatureDatabase creature_database;
	bool             GameOver;
	uint8_t          field_0x599d;
	uint8_t          field_0x599e[2];
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	uint32_t MultiplayerTimeLimit;
#endif
	uint32_t   field_0x59a4;
	GAME_LOBBY Lobby;
	time_t     field_0x59ac;
	float      field_0x59b0;
	Temple*    temple;
	GMap       map;
#ifdef VERSION_BW1WCI
	uint8_t ci_field_0x201b04[0x10];
#endif
	uint32_t               LandNumber;
	bool32_t               SkirmishGame;
	bool32_t               GameOverStarted;
	int                    field_0x205a14;
	uint32_t               InstantSaveTurn;
	int                    InstantLoadTurn;
	GLandscape             landscape;
	GAME_VIEW_MODE         ViewMode;
	uint32_t               field_0x205a2c;
	GData                  data;
	GSetup                 setup;
	uint8_t                PlayerIndex;
	uint8_t                field_0x205a5a;
	uint8_t                NeutralPlayerIndex;
	uint8_t                field_0x205a5c;
	uint8_t                field_0x205a5d[3];
	GPacket                Packet;
	GNetwork               network;
	uint32_t               field_0x205ba0;
	GlobalGameLists        GameLists;
	uint32_t               field_0x205d34;
	int                    TotalObjects;
	uint32_t               field_0x205d3c;
	int                    GameTimeMilliseconds;
	uint32_t               field_0x205d44;
	uint32_t               TimeInc;
	uint32_t               field_0x205d4c;
	bool32_t               MapEditorActive;
	bool32_t               HelpEditorActive;
	int                    field_0x205d58;
	uint32_t               field_0x205d5c;
	uint32_t               field_0x205d60;
	float                  TurnFraction;
	LHTimer                timer;
	uint32_t               field_0x205e78;
	uint8_t                field_0x205e7c[0x10];
	GTerrainMap            terrain_map;
	GPlayerInfo            player_info;
	GLanguage              language;
	GSoundMap*             SoundMap;
	HelpSystem*            help_system;
	HelpProfile*           help_profile;
	GestureSystemDataList* gesture_system_data_list;
	GestureSystemData*     gesture_system_data;
	GestureSystem*         gesture_system;
	GestureSystemResult*   gesture_system_result;
#ifndef VERSION_BW1W100
	Settings* settings;
#endif
	float         TownInfluenceMultiplier;
	float         PlayerInfluenceMultiplier;
	GAME_LANGUAGE CurrentLanguage;
#ifndef VERSION_BW1W100
	ScriptCreatureCurse script_creature_curse;
#endif
	GScript*              script;
	HelpEditor*           field_0x250094;
	uint32_t              field_0x250098;
	MapCoords             StartCameraCoords;
	char                  FlyByFilename[200];
	char*                 PendingMapFeaturesFile;
	uint8_t               field_0x250174;
	Config*               config;
	GAME_START_TYPE       StartType;
	GAME_MODE             GameMode;
	uint32_t              field_0x250184;
	LHVideoPlayer*        VideoPlayer;
	int                   field_0x25018c;
	int                   field_0x250190;
	float                 field_0x250194;
	uint8_t               field_0x250198[0x10c];
	bool32_t              AutoSaved;
	GKeyBuffer            key_buffer;
	CMouse                Mouse;
	uint32_t              field_0x2502bc;
	GCamera*              camera;
	uint32_t              field_0x2502c4;
	uint8_t               field_0x2502c8;
	uint8_t               field_0x2502c9[7];
	FILE*                 CreatureLogFile;
	FILE*                 field_0x2502d4;
	FILE*                 TownDesireLogFile;
	FILE*                 field_0x2502dc;
	FILE*                 AllocationLogFile;
	FILE*                 field_0x2502e4;
	uint32_t              field_0x2502e8;
	uint32_t              field_0x2502ec;
	uint8_t               field_0x2502f0[0x10];
	ControlMap*           control_map;
	DialogBoxOptions*     dialog_box_options;
	DialogBoxKeyBinding*  dialog_box_key_binding;
	DialogBoxSaveMessage* dialog_box_save_message;
	PathCreator           path_creator;
	uint32_t              field_0x250530;
	GClimate*             climate;
	uint32_t              Initialised;
	uint32_t              RenderTime;
	uint32_t              RenderTimeInc;

	// Override methods

	// BW1W120 0054c330 BW1M119 010e7580
	virtual void Delete();
	// BW1W120 0054bfd0 BW1M119 013c9a40
	virtual void ToBeDeleted(int delete_now);
	// BW1W120 00550780 BW1M119 010c8970
	virtual void Dump();
	// BW1W120 0054b9a0 BW1M119 0109ee50
	virtual bool32_t IsAvailable();
	// BW1W120 0054b9c0 BW1M119 0116e6c0
	virtual char* GetDebugText();
	// BW1W120 00554830 BW1M119 0154ca00
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00554090 BW1M119 01366f90
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0054b9b0 BW1M119 01357d50
	virtual uint32_t GetSaveType();
	// BW1W120 00555080 BW1M119 01367ec0
	virtual void ResolveLoad();

	// Static methods

	// BW1W120 0054cbd0 BW1M119 010cca10
	static void DoYesNoSkipTutorialRequestersIfNecessary();

	// Constructors

	// BW1W120 0054b240 BW1M119 010ccb00
	GGame();
	// (scalar deleting destructor)
	// Allocated resources are owned by ToBeDeleted; only embedded members are destroyed here.
	// BW1W120 0054bba0
	virtual ~GGame() {}

	// Non-virtual methods

	// BW1W120 00510630 BW1M119 010c3ef0
	void SetupDataTables();
	// BW1W120 0054bf20 BW1M119 0111c2b0
	void ClearVariables();
	// BW1W120 0054ec80 BW1M119 013bd6a0
	// Both targets return 1 in the full result register; original Boolean spelling is unknown.
	bool32_t Close();
	// BW1W120 005539a0 BW1M119 011cfd20
	void KickOffFallingSpellVideo();
	// BW1W120 00555a30 BW1M119 011c6b70
	bool32_t CurrentProfileHasACreature();
	// BW1W120 005557a0 BW1M119 010cc4c0
	void ResetState();
	// BW1W120 0054c180 BW1M119 0103cd90
	GCamera* GetCamera();
	// BW1W120 0054c190 BW1M119 010e7270
	void StartGame();
	// BW1W120 0054c340 BW1M119 0107be10
	void ProcessFrameInputs();
	// BW1W120 0054c3d0 BW1M119 01020dd0
	void ProcessGameInputs();
	// BW1W120 0054c420 BW1M119 01086330
	void ProcessBufferedKeys();
	// BW1W120 0054c4a0 BW1M119 0102c2e0
	bool32_t LocalTimerSaysDoATurn();
	// BW1W120 0054cc30 BW1M119 0102be90
	void ProcessNetworkPackets();
	// BW1W120 0054ced0 BW1M119 0149e1d0
	void DoNetworkStart();
	// BW1W120 0054cf20 BW1M119 01106610
	void Loop();
	// BW1W120 0054d800 BW1M119 010e5f60
	void FlipScreen();
	// Original name unrecovered; increments rendered-frame count.
	// BW1W120 0054d7f0
	void fn_0054D7F0();
	// BW1W120 005553f0 BW1M119 0136b200
	void QuitBlack();
	// BW1W120 00555400 BW1M119 014f6640
	void QuitGameAndGoIntoNetworkLobby();
	// BW1W120 005558d0 BW1M119 01515800
	void AttemptQuitOfMultiplayerGame();
	// BW1W120 0054d620 BW1M119 01020e60
	void ProcessOneGameTurn();
	// BW1W120 0054d820 BW1M119 010861b0
	void ProcessGameCode();
	// BW1W120 0054d850 BW1M119 0107bf40
	void ProcessGraphicsEngine(uint32_t param_1, uint32_t param_2);
	// BW1W120 0054da80 BW1M119 01036750
	void Process3dEngine();
	// BW1W120 0054d8d0 BW1M119 0117c3a0
	void FinishedVideo();
	// BW1W120 005533b0 BW1M119 01016c50
	void Draw();
	void fn_00553A60(); // 00553a60, original helper name unknown
	// BW1W120 00553a10 BW1M119 0159ec40
	void EndFallingSpellVideo();
	// BW1W120 0054e4f0 BW1M119 01086050
	void StartTurn();
	// BW1W120 0054e5c0 BW1M119 01068d80
	void ProcessTurn();
	// BW1W120 0054e960 BW1M119 01072bb0
	void EndTurn();
	// BW1W120 0054ef40 BW1M119 0117b9a0
	uint32_t InitOneTimeOnly();
	// BW1W120 0054f3b0 BW1M119 014e1990
	// 0054f421 is a continuation in this function's exception frame, not another entry.
	bool32_t Init();
	// BW1W120 005550f0 BW1M119 013ecea0
	void ReadRegistrySettings();
	// BW1W120 00555a80 BW1M119 013ca140
	void SetUnusedCitadelComputerPlayers();
	// BW1W120 00550ba0 BW1M119 0142e3c0
	void SetPacket(PACKET_TYPE type, short x, short z, long value);
	// BW1W120 00550c20 BW1M119 013de280
	void SetPacket(PACKET_TYPE type, long first_value, long second_value);
	// BW1W120 0063ee10 BW1M119 013e3b80
	void SwitchProfile(LH_KEY key);
	// BW1W120 005530c0 BW1M119 013e6c90
	void SaveObject(LHOSFile& file, const MapCoords& coords);
	// BW1W120 0054ff80 BW1M119 010a2a00
	static void KeyHandler(unsigned short param_1, LH_KEY param_2, unsigned short param_3, unsigned short param_4,
	                       void* param_5);
	// BW1W120 0054ffe0 BW1M119 0109a1f0
	static uint32_t MouseHandler(void* param_1, LH_MOUSE_EVENT_TYPE param_2, unsigned long param_3,
	                             unsigned long param_4);
	// BW1W120 00550080 BW1M119 0149ac40
	void UnfinishInitialisation();
	// BW1W120 00550110 BW1M119 010d8f80
	void FinishInitialisation();
	// BW1W120 00550170 BW1M119 inlined
	static void CreateMeshPack();
	// BW1W120 00550390 BW1M119 01509420
	bool32_t LoadFiles();
	// BW1W120 00550410 BW1M119 01567850
	void SetupPlayers();
	// BW1W120 005507d0 BW1M119 inlined
	void LoopThroughPlayers();
	// BW1W120 005507f0 BW1M119 010c8560
	void Birthday();
	// BW1W120 00550820 BW1M119 inlined
	int MyPlayerID(unsigned long param_1);
	// BW1W120 005508a0 BW1M119 01066be0
	GPlayer* GetNextPlayer(GPlayer* player);
	// BW1W120 005508d0 BW1M119 014ffa10
	GPlayer* GetNextActivePlayer(GPlayer* player);
	// BW1W120 00550930 BW1M119 01097c90
	GPlayer* GetNextActivePlayerAndNeutral(GPlayer* player);
	// BW1W120 00550980 BW1M119 0105ef60
	GPlayer* GetNextPlayerAndNeutral(GPlayer* player);
	// BW1W120 005509b0 BW1M119 0105b3b0
	GPlayer* GetPlayer(uint32_t player_index);
	// BW1W120 005509e0 BW1M119 0100e8b0
	GPlayer* GetPlayerFromReal(unsigned long param_1);
	// BW1W120 00550a10 BW1M119 inlined
	GInterface* GetPlayerInterfaceFromReal(unsigned long param_1);
	// BW1W120 00550a30 BW1M119 inlined
	// TODO: Windows takes no argument; recover the original Mac signature before implementing.
	GPlayer* GetNextPlayerWithNoCreature(GPlayer* param_1);
	// BW1W120 00550a60 BW1M119 inlined
	GPlayer* GetPlayer(PLAYER_NAME player_name);
	// BW1W120 00550dd0 BW1M119 0157b2a0
	void SetPacket(PACKET_TYPE type);
	// BW1W120 00550c80 BW1M119 015683d0
	void SetPacket(PACKET_TYPE type, unsigned long value);
	// BW1W120 00550be0 BW1M119 011a25b0
	void SetPacket(PACKET_TYPE type, unsigned long object, unsigned long value);
	// BW1W120 00550cb0 BW1M119 0150daa0
	void SetPacket(PACKET_TYPE type, const MapCoords& coords);
	// BW1W120 00550c50 BW1M119 010a7990
	void SetPacket(PACKET_TYPE type, unsigned short first_value, unsigned short second_value);
	// BW1W120 005514d0 BW1M119 01126590
	void SetPacket(PACKET_TYPE type, unsigned long object_index, float value);
	// BW1W120 00551530 BW1M119 01108490
	void SetPacket(PACKET_TYPE type, unsigned long object_index, unsigned long player_number, float value);
	// BW1W120 00551580 BW1M119 01566500
	void SetPacket(PACKET_TYPE type, unsigned long object_index, MusicMoodPacket& packet);
	// BW1W120 00550f10 BW1M119 0113d000
	void SetPacket(PACKET_TYPE type, unsigned long object_index, LHPoint* first_point, LHPoint* second_point,
	               float value);
	// BW1W120 00550f80 BW1M119 01388940
	void SetPacket(PACKET_TYPE type, unsigned long object_index, unsigned long first_value, unsigned long second_value,
	               unsigned long third_value);
	// BW1W120 00550cf0 BW1M119 0109a140
	void SetPacket(PACKET_TYPE type, const MapCoords& coords, unsigned long value);
	// BW1W120 00550d30 BW1M119 null
	void SetPacket(PACKET_TYPE type, const MapCoords& start, const MapCoords& end);
	// BW1W120 00550e40 BW1M119 010c3e30
	void SetPacket(PACKET_TYPE type, unsigned long object_index, const MapCoords& coords);
	// BW1W120 00551250 BW1M119 010217d0
	void SetPacket(PACKET_TYPE type, const MapCoords& coords, LHPoint* first_point, LHPoint* second_point,
	               LHPoint* third_point, unsigned char sequence);
	// BW1W120 00551090 BW1M119 013e5950
	void SetPacket(PACKET_TYPE type, const HandPhysicsInfo& hand_physics);
	// BW1W120 0054da00 BW1M119 01497220
	void CancelIntro();
	// BW1W120 00555240 BW1M119 01028140
	void CheckNeedUpdateInfluence(float influence, float last_influence);
	// BW1W120 null BW1M119 011a2940
	void CloseOneTimeOnly();
	// BW1W120 00551ee0 BW1M119 0100ce10
	void* DecompressPacket(GPacket& packet, void* data);
	// BW1W120 0054cb90 BW1M119 01566860
	static void DoAreYoSureLeaveLand0Requestor(wchar_t* text);
	// BW1W120 0054cb50 BW1M119 013f9590
	static void DoAreYouSureLand0Requestor(wchar_t* text);
	// BW1W120 005525e0 BW1M119 011c6d30
	void FlushPacketBuffer();
	// BW1W120 null BW1M119 01011ab0
	uint32_t GetInterfaceFromReal(unsigned long real_interface);
	// BW1W120 null BW1M119 0100c0b0
	uint32_t GetInterfaceUpdateCount();
	// BW1W120 null BW1M119 0110c080
	GKeyBuffer* GetKeyBuffer();
	// BW1W120 005553a0 BW1M119 013e1550
	static LH_KEY GetKeyFromModifier(uint16_t modifier);
	// BW1W120 inlined BW1M119 011193b0
	GPlayer* OtherPlayer() { return &players[PlayerIndex == 0]; }
	// BW1W120 null BW1M119 011ce750
	void PlayIntro(char* video_path, char* sound_path);
	// BW1W120 00555b90 BW1M119 01108720
	void ProcessDebugGameDataPacket(void* data, int size, GPlayer* player);
	// BW1W120 null BW1M119 0151a640
	void RemoveAllPlayerSparkles();
	// BW1W120 00551040 BW1M119 015634b0
	void SetPacketWithData(PACKET_TYPE type, void* data, long size);
	// BW1W120 00552a90 BW1M119 01583250
	void ToggleHelpEditor();
	// BW1W120 00552a80 BW1M119 011c6ac0
	void ToggleMapEditor();
	// BW1W120 00551690 BW1M119 010086d0
	void SendPacketCompressed(PACKET_TYPE type, SETPACKET_FUNCTION_NUMBER function_number);
	// BW1W120 00552620 BW1M119 0105fc60
	GTribeInfo* GetTribe(TRIBE_TYPE type);
	// BW1W120 00552640 BW1M119 010764a0
	void AddPlayerSparkles();
	// BW1W120 00552bb0 BW1M119 01172c70
	void ClearMap();
	// BW1W120 00552f40 BW1M119 010ad400
	void LoadMap(char* map_path);
	// BW1W120 00552f80 BW1M119 01039330
	bool32_t IsMultiplayerGame() const;
	// BW1W120 00552fa0 BW1M119 010adff0
	Town* FindTownWithID(unsigned long id);
	// BW1W120 005538e0 BW1M119 010e8430
	void OnNewGame();
	// BW1W120 005537f0 BW1M119 01367db0
	void SetSpeed(float speed);
	// BW1W120 00553e10 BW1M119 013cc210
	void GoInsideCitadel(unsigned long room, bool32_t force);
	// BW1W120 00553a70 BW1M119 011aee80
	void LeaveInsideCitadel();
	// BW1W120 00555280 BW1M119 01091800
	void Update3DInfluence();
	// BW1W120 00555270 BW1M119 0151aec0
	void ForceNeedUpdateInfluence();
	// BW1W120 inlined BW1M119 0107b840
	GPlayer* MyPlayer() { return &players[PlayerIndex]; }
	// BW1W120 inlined BW1M119 014f3e90
	bool32_t IsInCitadel() const { return ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL; }
	// BW1W120 00552ac0 BW1M119 013e3180
	void LoadMyCreatureIntoNewMap(unsigned long x, unsigned long z);
	// BW1W120 00555820 BW1M119 01029180
	uint32_t GetCameraTimeInc();
	// BW1W120 inlined BW1M119 010736c0
	GPlayer* GetNeutralPlayer() { return &players[NeutralPlayerIndex]; }
	// BW1W120 00550a80 BW1M119 010c7100
	unsigned long GetNoPlayers() const;
	// BW1W120 00555130 BW1M119 01183980
	unsigned long GetNumberOfPlayersThatHaveLost();
	// BW1W120 00555180 BW1M119 null
	GPlayer* GetWinningPlayer();
	// BW1W120 005551d0 BW1M119 01177b60
	bool IsCreaturePresent(CREATURE_BITS creature);
#ifdef VERSION_BW1W110
	// BW1W120 005559b0 BW1M119 010d1f40
	LHPlayer* GetTeamLeaderLHPlayer();
#endif
	// BW1W120 00555850 BW1M119 01053ef0
	GInterface* MyInterface();
	// BW1W120 00555880 BW1M119 01062630
	GInterfaceStatus* MyInterfaceStatus();
	// BW1W120 00555a10 BW1M119 01505ae0
	LHPlayer* GetMyLHPlayer();
	// BW1W120 00555890 BW1M119 0117d380
	void SetLandBalance(unsigned long index, float balance, GPlayer* player);
	// BW1W120 00555990 BW1M119 01115890
	void StartPlaygroundGame(char* path);
	// BW1W120 0063c3d0 BW1M119 01020d50
	void ProcessOneSuperpacket();
	// BW1W120 0063ef20 BW1M119 013e32d0
	void ProcessKey(LH_KEY key, unsigned short modifier);
	// BW1W120 0063f710 BW1M119 0102af40
	void ProcessMapKeys();
	// TODO: Original name unknown; callers supply this, callee selects LHInetWeather singleton.
	// BW1W120 005557d0
	void fn_005557D0();
	// BW1W120 0063f830 BW1M119 010a1090
	uint32_t ProcessBindableKeys(LH_KEY key, LH_KEY modifier_key, unsigned long mouse_button);
	// BW1W120 0063f940 BW1M119 010a1200
	uint32_t DoAction(unsigned long action);
	// BW1W120 00640cb0
	void ProcessDebugKey(LH_KEY key, unsigned short modifier);
	// BW1W120 00640cc0
	void ProcessJeremyKey(LH_KEY key, unsigned short modifier);
	// BW1W120 00640fa0
	static void ProcessTimKey(LH_KEY key, unsigned short modifier);
	// BW1W120 00640fe0
	void ProcessProfile4Key(LH_KEY key, unsigned short modifier);
	// BW1W120 00640ff0
	void ProcessProfile5Key(LH_KEY key, unsigned short modifier);
	// BW1W120 00641000
	void ProcessProfile6Key(LH_KEY key, unsigned short modifier);
	// BW1W120 00641010
	void ProcessOutOfSyncKey(LH_KEY key, unsigned short modifier);
	// BW1W120 00641050
	static void ProcessStatsKey(LH_KEY key, unsigned short modifier);
	// BW1W120 00641080
	void ProcessGeorgeKey(LH_KEY key, unsigned short modifier);
	// BW1W120 00641570
	static void ProcessTomKey(LH_KEY key, unsigned short modifier);

	// BW1W120 00552ff0 BW1M119 010d4eb0
	Town* FindClosestTown(const MapCoords& coords);
#ifndef VERSION_BW1W110
	// BW1W120 005559b0 BW1M119 010d1f40
	LHPlayer* GetTeamLeaderLHPlayer();
#endif
};

// BW1W120 0054b1a0 BW1M119 012641f0
void __stdcall GameOverBoxCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);

template <typename T> inline void GTPointer<T>::SetGameTurnValidated()
{
	GameTurnValidated = GGame::g_game->data.GameTurn;
}

#endif /* BW1_DECOMP_GAME_INCLUDED_H */
