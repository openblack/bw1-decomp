#include "Game.h"
#include <Lionhead/LHLib/ver5.0/LHTimer.inl>

char* const GGame::NetworkApplication = "Lionhead";
char* const GGame::NetworkChannel = "Channel";
char* const GGame::NetworkPassword = "Password";

#include "ColourConstants.h"           /* For White */
#include "TimerConstants.h"            /* For MillisecondsPerSecond */
#include "GameTimeConstants.h"         /* For SecondsPerYear */
#include "CreatureAttitudeConstants.h" /* For AttitudeFeedbackDecay */
#include <Lionhead/LH3DLib/development/RPHolder.h>
#include "GestureConstants.h"
#include "TerrainMapTypeInfo.h"
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include "GameVideo.h"
#include "PCInput.h"
#include "CreaturePhysical.h"
#include "CreatureMorph.h"
#include "EditorIconBase.h"
#include "FallingSpell.h"
#include "FireFly.h"
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>
#include <Lionhead/LH3DLib/development/LightSheet.h>
#include <Lionhead/LH3DLib/development/LiquidParticle.h>
#include "MagicHand.h"
#include "ParticleContainer.h"
#include "PSysLightMaps.h"
#include "Spell.h"
#include <Lionhead/LH3DLib/development/TemporaryShadow.h>
#include "TownCentre.h"
#include <Lionhead/LH3DLib/development/ValueSpinner.h>
#include "VillagerNames.h"
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DStorm.h>
#include "CameraModeNew3.h"
#include "ChannelBox.h"
#include "CreatureExplorationMap.h"
#include "CreatureMentalAttributeTest.h"
#include "LHInetWeather.h"
#include "MPFEConnectionStatus.h"
#include "MPFEStartGameData.h"
#include "ServerLandscapeMap.h"
#include "alexmfc.h"
#include "SkirmishGameBox.h"
#include "SkipBox.h"
#include <Lionhead/LH3DLib/development/MeshIntersect.h>
#include <io.h>
#include "Alignment.h"
#include "MobileStatic.h"
#include "CarriedObject.h"
#include "CreatureDanceLineInput.h"
#include "CreatureMental.h"
#include "DanceGroup.h"
#include "DeadTree.h"
#include "HelpEditor.h"
#include "InterfaceStatus.h"
#include "JCGameBlock.h"
#include "MPFEData.h"
#include "PowerSpin.h"
#include "SpecialVillagerInfo.h"
#include "DialogBoxKeyBinding.h"
#include "DialogBoxOptions.h"
#include "DialogBoxSaveMessage.h"
#include "EditorPhysics.h"
#include "IpSpecialDialog.h"
#include "PCMain.h"
#include "PlayerSymbol.h"
#include "SpecialVillager.h"
#include "Utils.h"
#include "MapShield.h"
#include "Object.h"
#include "RoutePlan.h"
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>
#include <Lionhead/LH3DLib/development/RPFollow.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHMail.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUser.h>
#include <set>
#include <Lionhead/LH3DLib/development/InfluenceCircle.h>
#include <Lionhead/LH3DLib/development/SuperVillager.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DVideo.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHPlayer.h>

#include "Audio.h"
#include "Balance.h"
#include "Belief.h"
#include "Bookmark.h"
#include "Camera.h"
#include "CameraEditor.h"
#include "CameraExclusion.h"
#include "camerahelp.h"
#include "ChallengeRoom.h"
#include "Citadel.h"
#include "CitadelHeart.h"
#include "CitadelPeople.h"
#include "DanceLight.h"
#include "Climate.h"
#include "Config.h"
#include "ControlHand.h"
#include "ControlMap.h"
#include "Creature.h"
#include "CreatureLessonChooser.h"
#include "CreatureMentalEditor.h"
#include "CreatureRoom.h"
#include "CreditsRoom.h"
#include "FrontEnd.h"
#include "GatheringBox.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "GameOSFileInline.h"
#include "GameStats.h"
#include "GestureSystem.h"
#include "GestureSystemData.h"
#include "GestureSystemDataList.h"
#include "GestureSystemResult.h"
#include "Settings.h"
#include <Lionhead/LH3DLib/development/Water.h>
#include "Global.h"
#include "GroupBehaviour.h"
#include "HelpProfile.h"
#include "HelpSystem.h"
#include "HelpText.h"
#include "Interface.h"
#include "Joypad.h"
#include "LandBalance.h"
#include "LandAlignement.h"
#include "Living.h"
#include "LHNetBase.h"
#include "MainMenu.h"
#include "MobileWallHug.h"
#include "MusicMoodController.h"
#include "PhysicsObject.h"
#include "PlayerProfile.h"
#include "PSysEditor.h"
#include "PSysGlobal.h"
#include "Script.h"
#include "ScriptDLL.h"
#include "SaveGameRoom.h"
#include "SoundConfirmation.h"
#include "SoundGuidance.h"
#include "SoundMap.h"
#include "SoundTag.h"
#include "SpookyVoices.h"
#include "Temple.h"
#include "UniverseRoom.h"
#include "Villager.h"
#include "WorldRoom.h"
#include "WeatherInfo.h"
#include "Windmill.h"
#include "Plasma.h"
#include "Setup.h"
#include "Town.h"
#include <Lionhead/LH3DLib/development/LH3DDivers.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DLandscape.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LH3DLib/development/LH3DAtmos.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DTechHelpers.h>
#include <Lionhead/LH3DLib/development/LHVideoPlayer.h>
#include <Lionhead/LH3DLib/development/Prss.h>
#include <Lionhead/LH3DLib/development/SnowCover.h>
#include <Lionhead/LH3DLib/development/ScriptedScreenShot.h>
#include <Lionhead/LHAudio/ver7.0/LH_MusicPlayOptions.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHFile/ver3.0/LHFilePath.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>
#include <Lionhead/LHLib/ver5.0/LHHeap2.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUtils.h>
#include <chlasm/LHSample.h>
#include <windows.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <mmsystem.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "Ball.h"
#include "Reward.h"
#include "Whale.h"
#include "PlayerComputer.h"
#include "Rand.h"
#include "TribeInfo.h"
#include "SafeDisc.h"
#include "CreatureInfo.h"
#include "EndGameBox.h"
#include "SecretCreature.h"
#include "PuzzleGame.h"
#include "Reaction.h"
#include "StreetLantern.h"
#include "ToolTips.h"
#include "Weather.h"
#include "LoadingScreen.h"
#include "SpotVisualAlex.h"
#include "ExtraFeatures.h"
#include "logo.h"
#include <Lionhead/LH3DLib/development/LH3DFade.h>
#include <Lionhead/LHLib/ver5.0/LHKey.h>
#if defined(VERSION_BW1W130)
#include <P5/P5dll.h>
#include <P5/P5Bend.h>
#include <P5/P5Motion.h>
#endif

#if defined(VERSION_BW1W100)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line)                                                                                            \
	((line) - ((line) < 1416   ? 13                                                                                    \
	           : (line) < 4133 ? 20                                                                                    \
	           : (line) < 4394 ? 97                                                                                    \
	           : (line) < 4556 ? 124                                                                                   \
	           : (line) < 4881 ? 138                                                                                   \
	           : (line) < 6877 ? 140                                                                                   \
	           : (line) < 7246 ? 145                                                                                   \
	           : (line) < 7424 ? 149                                                                                   \
	           : (line) < 7792 ? 153                                                                                   \
	           : (line) < 8007 ? 158                                                                                   \
	                           : 173))
#elif defined(VERSION_BW1W110)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - ((line) < 4133 ? 1 : (line) < 4556 ? 6 : (line) < 4881 ? 20 : 25))
#elif defined(VERSION_BW1W130)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line)                                                                                            \
	((line) + ((line) < 1416   ? 0                                                                                     \
	           : (line) < 4133 ? 11                                                                                    \
	           : (line) < 4142 ? 38                                                                                    \
	           : (line) < 4371 ? 37                                                                                    \
	           : (line) < 4556 ? 44                                                                                    \
	           : (line) < 7792 ? 47                                                                                    \
	                           : 96))
#elif defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line)                                                                                            \
	((line) + ((line) < 1416   ? 14                                                                                    \
	           : (line) < 4133 ? 17                                                                                    \
	           : (line) < 4351 ? 68                                                                                    \
	           : (line) < 4556 ? 88                                                                                    \
	           : (line) < 4881 ? 74                                                                                    \
	           : (line) < 6709 ? 68                                                                                    \
	           : (line) < 6877 ? 82                                                                                    \
	           : (line) < 7246 ? 92                                                                                    \
	           : (line) < 7424 ? 93                                                                                    \
	           : (line) < 7792 ? 96                                                                                    \
	                           : 98))
#endif

#define RAND_SEED 0x88f89f

inline void ValueSpinner::AddDrawing()
{
	if (LH3DRender::StartedFrame())
	{
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&ValueSpinner::Draw,
		                                  LH3DTech::GetValueForZSorter(point), 0);
	}
}

// BW1W120 00bea970 BW1M119 0170a044
char CountryCodes[GAME_LANGUAGE_LAST][3] = {
	"uk", //
	"us", //
	"fr", //
	"de", //
	"se", //
	"es", //
	"jp", //
	"nl", //
	"br", //
	"it", //
	"sc", //
	"tc", //
	"pl", //
	"kr", //
	"th", //
};
uint8_t GGame::RealPlayerMap[GAME_MAX_REAL_PLAYERS] = {
	PLAYER_NAME_PLAYER_ONE,   //
	PLAYER_NAME_PLAYER_TWO,   //
	PLAYER_NAME_PLAYER_THREE, //
	PLAYER_NAME_PLAYER_FOUR,  //
	PLAYER_NAME_PLAYER_FIVE,  //
	PLAYER_NAME_PLAYER_SIX,   //
	PLAYER_NAME_PLAYER_SEVEN, //
	PLAYER_NAME_NEUTRAL,      //
};

// clang-format off
// BW1W120 00bea9b4 BW1M119 0170a094
static PACKET_DATA_TYPE SetPacketDataTypes[SETPACKET_FUNCTION_NUMBER_LAST][PACKET_DATA_TYPE_LAST] = {
	{PACKET_DATA_TYPE_CELL_X, PACKET_DATA_TYPE_CELL_Z, PACKET_DATA_TYPE_FIRST_VALUE, PACKET_DATA_TYPE_SECOND_VALUE},                                                                    // SETPACKET_FUNCTION_NUMBER_CELL_USHORT_USHORT
	{PACKET_DATA_TYPE_FIRST_SHORT, PACKET_DATA_TYPE_SECOND_SHORT, PACKET_DATA_TYPE_THIRD_SHORT, PACKET_DATA_TYPE_FOURTH_SHORT},                                                         // SETPACKET_FUNCTION_NUMBER_SHORT_SHORT_SHORT_SHORT
	{PACKET_DATA_TYPE_CELL_X, PACKET_DATA_TYPE_CELL_Z, PACKET_DATA_TYPE_FIRST_USHORT},                                                                                                  // SETPACKET_FUNCTION_NUMBER_CELL_USHORT
	{PACKET_DATA_TYPE_CELL_X, PACKET_DATA_TYPE_CELL_Z, PACKET_DATA_TYPE_LONG_VALUE},                                                                                                    // SETPACKET_FUNCTION_NUMBER_SHORT_SHORT_LONG
	{PACKET_DATA_TYPE_OBJECT, PACKET_DATA_TYPE_SECOND_VALUE},                                                                                                                           // SETPACKET_FUNCTION_NUMBER_OBJECT_VALUE
	{PACKET_DATA_TYPE_FIRST_LONG, PACKET_DATA_TYPE_SECOND_LONG},                                                                                                                        // SETPACKET_FUNCTION_NUMBER_LONG_LONG
	{PACKET_DATA_TYPE_FIRST_USHORT, PACKET_DATA_TYPE_SECOND_USHORT},                                                                                                                    // SETPACKET_FUNCTION_NUMBER_USHORT_USHORT
	{PACKET_DATA_TYPE_OBJECT},                                                                                                                                                          // SETPACKET_FUNCTION_NUMBER_VALUE
	{PACKET_DATA_TYPE_START_COORDS},                                                                                                                                                    // SETPACKET_FUNCTION_NUMBER_COORDS
	{PACKET_DATA_TYPE_START_COORDS, PACKET_DATA_TYPE_COORDS_VALUE},                                                                                                                     // SETPACKET_FUNCTION_NUMBER_COORDS_VALUE
	{PACKET_DATA_TYPE_START_COORDS, PACKET_DATA_TYPE_END_COORDS},                                                                                                                       // SETPACKET_FUNCTION_NUMBER_COORDS_COORDS
	{PACKET_DATA_TYPE_START_COORDS, PACKET_DATA_TYPE_COORDS_FIRST_USHORT, PACKET_DATA_TYPE_COORDS_SECOND_USHORT},                                                                       // SETPACKET_FUNCTION_NUMBER_COORDS_USHORT_USHORT
	{PACKET_DATA_TYPE_NONE},                                                                                                                                                            // SETPACKET_FUNCTION_NUMBER_TYPE_ONLY
	{PACKET_DATA_TYPE_OBJECT, PACKET_DATA_TYPE_ARGUMENT_VALUE},                                                                                                                         // SETPACKET_FUNCTION_NUMBER_OBJECT_PAIR
	{PACKET_DATA_TYPE_OBJECT, PACKET_DATA_TYPE_OBJECT_POSITION},                                                                                                                        // SETPACKET_FUNCTION_NUMBER_OBJECT_COORDS
	{PACKET_DATA_TYPE_GESTURE},                                                                                                                                                         // SETPACKET_FUNCTION_NUMBER_GESTURE
	{PACKET_DATA_TYPE_OBJECT, PACKET_DATA_TYPE_GESTURE},                                                                                                                                // SETPACKET_FUNCTION_NUMBER_OBJECT_GESTURE
	{PACKET_DATA_TYPE_OBJECT, PACKET_DATA_TYPE_HAND_VELOCITY, PACKET_DATA_TYPE_HAND_DIRECTION, PACKET_DATA_TYPE_FLOAT},                                                                 // SETPACKET_FUNCTION_NUMBER_OBJECT_POINT_POINT_FLOAT
	{PACKET_DATA_TYPE_OBJECT, PACKET_DATA_TYPE_FIRST_VALUE, PACKET_DATA_TYPE_SECOND_VALUE, PACKET_DATA_TYPE_THIRD_VALUE},                                                               // SETPACKET_FUNCTION_NUMBER_OBJECT_VALUE_VALUE_VALUE
	{PACKET_DATA_TYPE_DATA},                                                                                                                                                            // SETPACKET_FUNCTION_NUMBER_DATA
	{PACKET_DATA_TYPE_HAND_PHYSICS},                                                                                                                                                    // SETPACKET_FUNCTION_NUMBER_HAND_PHYSICS
	{PACKET_DATA_TYPE_DATA},                                                                                                                                                            // SETPACKET_FUNCTION_NUMBER_NAMED_DATA
	{PACKET_DATA_TYPE_POSITION, PACKET_DATA_TYPE_HAND_VELOCITY, PACKET_DATA_TYPE_HAND_DIRECTION},                                                                                       // SETPACKET_FUNCTION_NUMBER_COORDS_POINT_POINT
	{PACKET_DATA_TYPE_POSITION, PACKET_DATA_TYPE_HAND_VELOCITY, PACKET_DATA_TYPE_HAND_DIRECTION, PACKET_DATA_TYPE_HAND_UP},                                                             // SETPACKET_FUNCTION_NUMBER_COORDS_POINT_POINT_POINT
	{PACKET_DATA_TYPE_POSITION, PACKET_DATA_TYPE_HAND_VELOCITY, PACKET_DATA_TYPE_HAND_DIRECTION, PACKET_DATA_TYPE_HAND_UP, PACKET_DATA_TYPE_SEQUENCE},                                  // SETPACKET_FUNCTION_NUMBER_HAND_STATUS_SHORT
	{PACKET_DATA_TYPE_POSITION, PACKET_DATA_TYPE_HAND_VELOCITY, PACKET_DATA_TYPE_HAND_DIRECTION, PACKET_DATA_TYPE_FIRST_HAND_VALUE, PACKET_DATA_TYPE_SECOND_HAND_VALUE},                // SETPACKET_FUNCTION_NUMBER_COORDS_POINT_POINT_VALUE_VALUE
	{PACKET_DATA_TYPE_OBJECT, PACKET_DATA_TYPE_FLOAT},                                                                                                                                  // SETPACKET_FUNCTION_NUMBER_OBJECT_FLOAT
	{PACKET_DATA_TYPE_FLOAT},                                                                                                                                                           // SETPACKET_FUNCTION_NUMBER_FLOAT
	{PACKET_DATA_TYPE_OBJECT, PACKET_DATA_TYPE_MUSIC_MOOD},                                                                                                                             // SETPACKET_FUNCTION_NUMBER_OBJECT_MUSIC_MOOD
	{PACKET_DATA_TYPE_POSITION, PACKET_DATA_TYPE_HAND_VELOCITY, PACKET_DATA_TYPE_SEQUENCE},                                                                                             // SETPACKET_FUNCTION_NUMBER_COORDS_POINT_SEQUENCE
	{PACKET_DATA_TYPE_HAND_VELOCITY, PACKET_DATA_TYPE_HAND_DIRECTION, PACKET_DATA_TYPE_SEQUENCE},                                                                                       // SETPACKET_FUNCTION_NUMBER_POINT_POINT_SEQUENCE
	{PACKET_DATA_TYPE_POSITION, PACKET_DATA_TYPE_COMPRESSED_HAND_VELOCITY, PACKET_DATA_TYPE_COMPRESSED_HAND_DIRECTION, PACKET_DATA_TYPE_COMPRESSED_HAND_UP, PACKET_DATA_TYPE_SEQUENCE}, // SETPACKET_FUNCTION_NUMBER_HAND_STATUS
	{PACKET_DATA_TYPE_OBJECT, PACKET_DATA_TYPE_FLOAT, PACKET_DATA_TYPE_PLAYER_NUMBER},                                                                                                  // SETPACKET_FUNCTION_NUMBER_OBJECT_VALUE_FLOAT
};
// clang-format on

GGame*                  GGame::g_game = NULL;
CreatureDanceLineInput* GGame::CreatureDanceLineIn = NULL;
int                     GSetup::MPDebugLoadState = 0;
int                     GGame::FootballEnabled = 0;
LHMail*                 GGame::Mail = NULL;
bool                    GGame::InternetAvailable = false;
uint32_t                GGame::NetworkTurnsThisFrame = 0;
uint32_t                GGame::RepairMissingMothers = 0;
int                     GGame::LoadingFrameEnabled = 0;
// BW1W120 00d01984 BW1M119 019c9720
bool VideoUnskippable = false;
int  GGame::VideoFramesReady = 0;
int  GGame::VideoFinished = 0;
// BW1W120 00d01990 BW1M119 019c96fc
static bool32_t VideoMusicStarted = false;
LH_AudioBank*   GGame::IntroSoundBank = NULL;
// BW1W120 00d01998 BW1M119 019c96f4
static UINT VideoTimer = 0;
int         GGame::VideoPreviousPause = 0;
bool32_t    GGame::VideoPreviousWideScreen = false;
float       GGame::VideoLetterboxScale = 1.0f;
uint32_t    GGame::TutorialState = 0;
char        GGame::LoadGameFilename[MAX_PATH];
bool        GGame::SavingMap;

LHInetWeatherLocation LHInetWeather::CurrentLocation;
LHInetWeather         LHInetWeather::Weather;

unsigned long GGame::IncomingQueueHistory[INCOMING_QUEUE_HISTORY_COUNT];
int           GGame::PacketTimeHistory[PACKET_TIME_HISTORY_COUNT];

// BW1W120 00bec284
extern TempleRoomsEnum CurrentRoom;

__declspec(naked) void* GetFramePointer()
{
	__asm
	{
		mov eax, ebp
		ret
	}
}

void GetStackLimits(void** limit, void** base)
{
	NT_TIB* tib;
	__asm
		{
		mov eax, fs:[0x18]
		mov tib, eax
	    }
	*limit = tib->StackLimit;
	*base = tib->StackBase;
}

GGlobal GGlobal::Global;

UniqueKeyHeap* Base::ObjectHeap;
HeapStore*     Base::ObjectHeapStore;
// BW1W120 00cd3b14 BW1M119 019c9728
UniqueKeyHeap*   LocalObjectHeap;
FallingSpell*    GGame::FallingSpellVideo;
CRITICAL_SECTION GGame::VideoTimerSection;

// BW1W120 00d019a8 BW1M119 016d4458
static bool       TurnOffMouseMove = false;
bool              GGame::ScriptRebootRequested = false;
uint32_t          GGame::StartTime = 0;
GAME_MEMORY_STATE GGame::MemoryState = GAME_MEMORY_STATE_NORMAL;

void UpdateTurnOffMouseMove()
{
	bool turnOff = TurnOffMouseMove;
	if (GGame::g_game->Initialised && GGame::g_game->MyInterface() &&
	    GGame::g_game->MyInterface()->IsPlayBack(SCRIPT_TASK_NONE))
		turnOff = true;
	if (SetupBox::GetCurrentActiveBox() && SetupBox::Showing)
		turnOff = false;
	turn_off_mouse_move_flag = turnOff;
}

void SetTurnOffMouseMove(bool turn_off)
{
	TurnOffMouseMove = turn_off;
	UpdateTurnOffMouseMove();
}

void InitStaticsValues()
{
	GGame::StartTime = timeGetTime();
	GGame::MemoryState = GAME_MEMORY_STATE_NORMAL;
	turn_off_mouse_move_flag = false;
	TurnOffMouseMove = false;
	if (FrontEnd::GatheringDialog)
		FrontEnd::GatheringDialog->IncomingList.DeleteAll();
	GGame::ScriptRebootRequested = false;
	Bookmark::FollowBookmark = -1;
	Bookmark::CurrentBookmark = 0;
	Bookmark::ShowBookmarks = true;
	Bookmark::FocusTownID = -1;
	GWeather::StormCreationActive = true;
	GWeather::ClimateActive = true;
	GClimate::LastDay = 0;
	GClimate::LastSeason = 0;
	GClimate::Season = 0;
	GClimate::NextId = 1;
	GStreetLantern::LanternsOn = false;
	GameOSFile::LastAutoSaveTurn = 0;
	ToolTips::LastMinTimeLeft = 0;
	ToolTips::LastTimeLeft = 0;
	ToolTips::LastToolTip = TOOLTIPS_TYPE_NONE;
	ToolTips::PauseTime = 0;
	ToolTips::Number = 0.0f;
	ToolTips::ForcedTime = 0;
	ToolTips::Forced = false;
	ToolTips::MinTimeLeft = 0;
	ToolTips::TimeLeft = 0;
	ToolTips::CurrentToolTip = TOOLTIPS_TYPE_NONE;
	ToolTips::Action = BINDABLE_ACTION_NONE;
	ToolTips::Align = KEYALIGN_ANCHOR_LEFT;
	ToolTips::AnimType = CH_ANIMTYPE_NONE;
	ToolTips::Key = 0;
	ToolTips::MouseType = CH_MOUSETYPE_NONE;
	ToolTips::CurrentToolTipSubmitted = false;
	Reaction::CurrentReaction = NULL;
	PuzzleGame::Reserved = 0;
	SnowCover::Reset();
	while (LH3DStorm::first)
		delete LH3DStorm::first;
	memset(LH3DAtmos::amap, 0, LH3D_ATMOS_MAP_SIZE * LH3D_ATMOS_MAP_SIZE * sizeof(WeatherInfo));
	memset(&LH3DAtmos::ambient, 0, sizeof(LH3DAtmos::ambient));
	LH3DAtmos::amaptime = 1;
	LH3DFade::SetColor(0);
	CreatureRoom::CreatureInTemple = true;
#ifndef VERSION_BW1W100
	MusicMoodController::Init();
#endif
	CurrentRoom = TEMPLE_ROOM_COUNT;
}

void DeleteVideo(bool finished)
{
	if (GGame::g_game)
	{
		if (GGame::g_game->VideoPlayer)
		{
			delete GGame::g_game->VideoPlayer;
			GGame::g_game->VideoPlayer = NULL;
			GGame::VideoFinished++;
			VideoUnskippable = false;
		}
		if (VideoTimer)
			timeKillEvent(VideoTimer);
		VideoTimer = 0;
		VideoMusicStarted = false;
	}
}

#ifndef VERSION_BW1WCI
void VideoMusicPoll()
{
	if (GGame::g_game->VideoPlayer && GGame::g_game->VideoPlayer->CurrentFrame > VIDEO_MUSIC_START_FRAME &&
	    !VideoMusicStarted && GGame::IntroSoundBank)
	{
		LH_MusicPlayOptions options;
		options.Bank = GGame::IntroSoundBank;
		options.Positional = false;
		options.StartChunk = LH_MUSIC_FIRST_CHUNK;
		options.Loop = false;
		options.FadeIn = true;
		options.Volume = LH_MUSIC_VOLUME_MAX;
		GGlobal::Global.audio->MusicPlay(&options);
		VideoMusicStarted = true;
	}
}

void VideoPoll(bool enter_section, bool leave_section)
{
	if (enter_section)
		EnterVideoSection();
	if (GGame::g_game && GGame::g_game->VideoPlayer)
	{
		if (GGame::g_game->VideoPlayer->CurrentFrame > GGame::g_game->VideoFadeEndFrame)
			DeleteVideo(true);
		else if (GGame::g_game->VideoPlayer->NextFrameReady())
		{
			GGame::g_game->VideoPlayer->UnpackNextFrame();
			VideoMusicPoll();
			GGame::VideoFramesReady++;
		}
	}
	if (leave_section)
		LeaveVideoSection();
}

void CALLBACK VideoTimerFunc(UINT timer_id, UINT message, DWORD user, DWORD dw1, DWORD dw2)
{
	if (timer_id == VideoTimer)
		VideoPoll(true, true);
}

void StartVideoTimer()
{
	VideoTimer = timeSetEvent(VIDEO_TIMER_DELAY, VIDEO_TIMER_RESOLUTION, VideoTimerFunc, 0, TIME_PERIODIC);
}

// clang-format off
#if defined(VERSION_BW1W100)
// BW1W120 00bec170 BW1M119 null
static SafeDiscRecord LoadAndInitVideoMarker = {
	/* Seed */ {{0x56, 0x74, 0xba, 0x06, 0xbe, 0xe6, 0xcb, 0x06, 0x7c, 0xc9, 0x06, 0x0d, 0x42, 0x82, 0x7e, 0x14, 0x59, 0xd1, 0xe9, 0x1a, 0xae, 0x45, 0xa4, 0x21}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x5f,
	/* Unk1 */ {0x2e, 0x19, 0x2f, 0xb1, 0xa2, 0xd3, 0x35, 0x07, 0x07, 0x9e, 0x3c, 0x5d, 0x8b, 0x48, 0x43, 0xb5, 0xff, 0x02, 0x4a, 0x48, 0xab, 0xac, 0x50, 0x8c, 0xe9, 0x77, 0x57, 0x21, 0x0d, 0x7d, 0x5e},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0xda, 0xeb, 0x12, 0xd5, 0x06, 0xab, 0x27, 0x2d, 0x7c, 0x02, 0x61, 0x99, 0x78, 0xc8, 0x86, 0xd9},
	/* ANext */ 0x8df9aade,
	/* BWrapVA */ 0x94542024,
	/* CDesc */ 0x9a4f222f,
	/* DRuntime */ 0xa0018740,
	/* EStatic */ 0xa8355c66,
	/* FStatic */ 0xaeefd0bc,
	/* Cookie */ {0x81, 0x1c, 0x9c, 0x3e, 0x33},
	/* Pad3 */ 0x00,
};
#elif defined(VERSION_BW1W110)
// BW1W120 00bec170 BW1M119 null
static SafeDiscRecord LoadAndInitVideoMarker = {
	/* Seed */ {{0xef, 0x41, 0xd9, 0x38, 0xd7, 0xf7, 0xa4, 0x38, 0xd6, 0x58, 0xcc, 0x71, 0xdd, 0x46, 0xdf, 0xaa, 0xbd, 0x07, 0x65, 0xe3, 0xab, 0x49, 0x3e, 0x1c}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x8c,
	/* Unk1 */ {0xcd, 0xf0, 0x8d, 0x79, 0x0f, 0xca, 0xc6, 0x66, 0x41, 0xb3, 0xff, 0x57, 0x93, 0x7c, 0x38, 0x4d, 0xd5, 0x55, 0x71, 0x24, 0x94, 0x3b, 0xaa, 0xf1, 0x58, 0x08, 0xe3, 0xb7, 0xca, 0xba, 0x1b},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x05, 0xf5, 0x5d, 0xb3, 0x52, 0xa8, 0xd2, 0x7e, 0xfb, 0x04, 0x5c, 0x1b, 0x39, 0xbe, 0xb9, 0xb8},
	/* ANext */ 0x0876ef0d,
	/* BWrapVA */ 0xe2157182,
	/* CDesc */ 0x1bd06f69,
	/* DRuntime */ 0x54c57fcd,
	/* EStatic */ 0x00000000,
	/* FStatic */ 0xc4e83b46,
	/* Cookie */ {0x35, 0xf4, 0xe9, 0xfe, 0x24},
	/* Unk3 */ {0x36, 0xc3, 0x37, 0xe9, 0x34, 0xc5, 0x22, 0x76},
};
#elif defined(VERSION_BW1W120)
// BW1W120 00bec170 BW1M119 null
static SafeDiscRecord LoadAndInitVideoMarker = {
	/* Seed */ {{0x13, 0xe9, 0x6a, 0xff, 0x42, 0x84, 0x0f, 0xc3, 0x31, 0x45, 0x64, 0x3c, 0x61, 0x8a, 0xdd, 0x87, 0x91, 0xcf, 0x39, 0x4a, 0xc7, 0x14, 0x84, 0x0e}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xf4,
	/* Unk1 */ {0x59, 0xe0, 0xd2, 0x27, 0x9f, 0x4c, 0x95, 0x55, 0xf4, 0xb8, 0x59, 0x8a, 0x29, 0x37, 0x1c, 0xba, 0x6e, 0x93, 0xe0, 0x00, 0x00, 0x00, 0x00, 0xa9, 0x22, 0x3b, 0xa7, 0x18, 0xf9, 0x5b, 0x67, 0x4f, 0x3e, 0xa6, 0x2b, 0x80, 0xb2, 0xc6, 0x03, 0x6e, 0x6a, 0xbd, 0xee, 0xad, 0xc8, 0x2e, 0xb2, 0xdc, 0x0d, 0xb5, 0x76, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf7, 0x5f, 0xb8, 0xb5, 0x7e, 0x4e, 0x12, 0x12, 0x7c, 0x1e, 0x3c, 0xec, 0x78, 0xcc, 0x7d, 0xad, 0x06, 0xad, 0x2c, 0x0b, 0x06, 0xad, 0x2c, 0x0b, 0x3d, 0xf2, 0x88, 0xcf, 0x64, 0x37, 0x17, 0x92},
};
#elif defined(VERSION_BW1W130)
// BW1W120 00bec170 BW1M119 null
static SafeDiscRecord LoadAndInitVideoMarker = {
	/* Seed */ {{0x4b, 0xf4, 0x92, 0xff, 0x51, 0xf8, 0xf1, 0x89, 0x52, 0x32, 0x62, 0x76, 0xa7, 0x64, 0xd1, 0x13, 0xf4, 0x96, 0x33, 0x9c, 0x4b, 0xc9, 0x9d, 0x26}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x9a,
	/* Unk1 */ {0xfb, 0xff, 0xb0, 0xed, 0x2d, 0x58, 0x39, 0x3c, 0x70, 0xaa, 0xc3, 0x92, 0x92, 0x04, 0x4c, 0xe1, 0xc4, 0x66, 0xd6, 0x00, 0x00, 0x00, 0x00, 0x07, 0xe7, 0xf6, 0x64, 0x85, 0x29, 0x2d, 0xe9, 0xdb, 0x5b, 0x8f, 0x73, 0x20, 0x5e, 0x3a, 0x04, 0x61, 0x7a, 0x2e, 0xfd, 0x7f, 0xc0, 0x0b, 0x86, 0xcd, 0xf2, 0x95, 0x10, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0xf1, 0x98, 0xb8, 0x45, 0x57, 0x7a, 0x83, 0xaf, 0x85, 0x65, 0x44, 0x35, 0x94, 0x42, 0xb2, 0xb9, 0x20, 0x1b, 0x49, 0xb9, 0x20, 0x1b, 0x49, 0x07, 0x53, 0x65, 0xd3, 0x5d, 0x85, 0xc7, 0x5d},
};
#endif
// clang-format on

void LoadAndInitVideo(char* file_name, int fade_seconds)
{
	char path[256];
	if (CDFound)
	{
		char ext[256];
		char name[256];
		char dir[256];
		_splitpath(file_name, NULL, dir, name, ext);
		sprintf(path, "%c:\\%s.%s", g_GameDriveCharacter, name, ext);
		if (LHOSFile::Exists(path) != LH_FILE_RESULT_OK)
			strcpy(path, file_name);
	}
	else
		strcpy(path, file_name);

	EnterVideoSection();
	GGame::VideoFinished = 0;
	VideoMusicStarted = false;
	if (GGame::g_game)
	{
		GGame::VideoFramesReady = 0;
		if (GGame::g_game->VideoPlayer)
			DeleteVideo(false);
		GGame::g_game->VideoPlayer = NEW(726) LHVideoPlayer;
		GGame::g_game->VideoPlayer->Init(path, true, false);
		GGame::g_game->VideoFadeEndFrame = GGame::g_game->VideoPlayer->TotalFrames;
		GGame::g_game->VideoFadeStartFrame =
			GGame::g_game->VideoPlayer->TotalFrames - GGame::g_game->VideoPlayer->FrameRate * fade_seconds;
	}
	for (int i = 0; i < VIDEO_PRELOAD_TRIES; i++)
	{
		if (GGame::g_game->VideoPlayer->NextFrameReady())
			break;
		if (GGame::g_game->VideoPlayer->Bink)
			BinkService(GGame::g_game->VideoPlayer->Bink);
		Sleep(0);
	}
	LeaveVideoSection();
	CHECK_PROTECTION_MARKER(LoadAndInitVideoMarker);
}

#ifndef VERSION_BW1W100
void PlayVideo(char* file_name)
{
	EnterCriticalSection(&GGame::VideoTimerSection);
	if (file_name)
	{
		LoadAndInitVideo(file_name, VIDEO_FADE_SECONDS);
		while (true)
		{
			EnterVideoSection();
			if (!GGame::g_game || !GGame::g_game->VideoPlayer)
				break;
			if (GGame::g_game->VideoPlayer->Bink)
				BinkService(GGame::g_game->VideoPlayer->Bink);
			if (GGame::g_game->VideoPlayer->CurrentFrame > GGame::g_game->VideoFadeEndFrame)
				break;
			while (!GGame::g_game->VideoPlayer->NextFrameReady())
				Good_sleep_us(VIDEO_WAIT_US);
			GGame::g_game->VideoPlayer->UnpackNextFrame();
			VideoMusicPoll();
			GGame::VideoFramesReady++;
			LeaveVideoSection();
			Good_sleep_us(VIDEO_WAIT_US);
		}
		if (GGame::g_game && GGame::g_game->VideoPlayer)
			DeleteVideo(true);
		LeaveVideoSection();
	}
	LeaveCriticalSection(&GGame::VideoTimerSection);
}
#endif
#endif

// BW1W120 0054d610 BW1M119 01017530
void SetFPU();
// BW1W120 0054afb0 BW1M119 01286b00
void CheckSquareFunction(int x, int z, RPHolder* holder);
// BW1W120 0054af60 BW1M119 013c9950
void AddSpecialRPObjects(RPHolder* holder);
// BW1W120 0054c570 BW1M119 010015c0
void ResetLocalGameTimer();
// BW1W120 00635210 BW1M119 01115950
LH_RETURN SendNetworkChecksum(bool full);
// BW1W120 00845c10 BW1M119 01043d10 (LHCombined Release)
void UninitialiseLiquidParticles();
// BW1W120 00845c00 BW1M119 01043d70 (LHCombined Release)
void InitialiseLiquidParticles();
// BW1W120 0062d030 BW1M119 013aa010
extern "C" unsigned __int64 GetCreatureFileChecksum();
// BW1W120 0042b460 BW1M119 0118ad30
void load_variables();
#ifdef VERSION_BW1W130
// BW1W120 null BW1M119 null
void P5Bend_SetClickSensorLevel(int level);
// BW1W120 null BW1M119 null
void P5Motion_SetAcceleration(int level);
#endif
// BW1W120 0054b190 BW1M119 null
void fn_0054B190();
// BW1W120 0054b180 BW1M119 null
void fn_0054B180();
#ifndef VERSION_BW1W100
// BW1W120 0054d840 BW1M119 null
void DisplayPlayerTextMessages();
// BW1W120 005507c0 BW1M119 null
void fn_005507C0();
// BW1W120 00552aa0 BW1M119 null
void fn_00552AA0();
// BW1W120 00552ab0 BW1M119 null
void fn_00552AB0();
#endif
// BW1W120 00550180 BW1M119 0136fcc0
void LoadAllAnimations();
// BW1W120 004496b0 BW1M119 011a5210
void __stdcall camera_editor_callback(unsigned long message, unsigned long w_param, unsigned long l_param);
// BW1W120 0054eea0 BW1M119 01051380
void __stdcall water_drop_cb(LHPoint& position, float size, unsigned long colour);
// BW1W120 00555410 BW1M119 014f9db0
void DoCitadelDraw();
// BW1W120 0054c870 BW1M119 null
void __stdcall QuitToLobbyBoxCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
// BW1W120 0054c8a0 BW1M119 01504b80
void __stdcall savegameproblemcallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
// BW1W120 0054c8c0 BW1M119 014f7420
void __stdcall OKGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
// BW1W120 0054c8e0 BW1M119 null
void __stdcall StayOrQuitToLobbyBoxCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
// BW1W120 0054c930 BW1M119 010d9670
void __stdcall AreYouSureLand0Callback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
// BW1W120 0054c9f0 BW1M119 01436850
void __stdcall AreYouSureLeaveLand0Callback(int message, SetupBox* box, SetupControl* control, int data1, int data2);
// BW1W120 0054ca50 BW1M119 null
void DoQuitToLobbyRequestor(wchar_t* text);
// BW1W120 0054ca90 BW1M119 014367c0
void DoSaveProblemRequestor(wchar_t* text);
// BW1W120 0054cad0 BW1M119 null
void DoStayOrQuitToLobbyRequestor(wchar_t* text);
// BW1W120 0054cb10 BW1M119 010cf8c0
void DoOKGameRequestor(wchar_t* text);

struct LHPlayerPointer_less
{
	bool operator()(LHPlayer* left, LHPlayer* right) const
	{
		return left->TeamNumber * 100u + left->TeamMemberNumber < right->TeamNumber * 100u + right->TeamMemberNumber;
	}
};

void PauseGame(int pause)
{
	if (pause != ((GGame::g_game->GameFlags & GAME_FLAG_PAUSED) != 0))
	{
		if (GGame::g_game->network.session->IsSinglePlayer())
		{
			uint32_t flags = GGame::g_game->GameFlags;
			GGame::g_game->GameFlags = flags ^ ((~flags ^ flags) & GAME_FLAG_PAUSED);
			if (GGame::g_game->GameFlags & GAME_FLAG_PAUSED)
			{
				GGame::g_game->timer.Stop();
			}
			else
			{
				GGame::g_game->timer.Start();
			}
		}
	}
}

void AddSpecialRPObjects(RPHolder* holder)
{
	if (holder->Follow != NULL)
	{
		Creature* creature = (Creature*)holder->Follow->Context;
		for (MapShield* shield = GGame::g_game->GameLists.MapShields.head; shield != NULL; shield = shield->next)
		{
			if (shield->CreatureMustAvoid(creature))
			{
				shield->AddToRoutePlan(holder, creature, 0, NULL);
			}
		}
	}
}

void CheckSquareFunction(int x, int z, RPHolder* holder)
{
	if (x >= 0 && x < LAND_MAP_SIZE && z >= 0 && z < LAND_MAP_SIZE)
	{
		JustMapXZ mapPos;
		mapPos.Init((unsigned short)x, (unsigned short)z);
		if (mapPos.InBounds())
		{
			bool avoidWater = holder->Follow == NULL;
			for (int dx = -1; dx < 2; ++dx)
			{
				int cellX = x + dx;
				if (cellX >= 0 && cellX < LAND_MAP_SIZE)
				{
					for (int dz = -1; dz < 2; ++dz)
					{
						int cellZ = z + dz;
						if (cellZ >= 0 && cellZ < LAND_MAP_SIZE)
						{
							int type = LandAvoid[cellZ * LAND_MAP_SIZE + cellX].Type;
							if (type == LAND_AVOID_TYPE_EDGE || (avoidWater && type == LAND_AVOID_TYPE_WATER))
							{
								Point2D centre(cellX * 10.0f + 5.0f, cellZ * 10.0f + 5.0f);
								holder->AddObject(-1, centre, 7.1f, 0);
							}
						}
					}
				}
			}
			MapCell*        cell = mapPos.ToMap();
			Creature*       creature = avoidWater ? NULL : (Creature*)holder->Follow->Context;
			MapCellIterator iter = cell->GetFirstIterator();
			while (iter.object != NULL)
			{
#ifdef VERSION_BW1WCI
				if ((creature == NULL || creature->Navigation) && iter.object->CreatureMustAvoid(creature) &&
				    holder->SquareDoesNotContain((int)iter.object, x, z))
#else
				if (iter.object->CreatureMustAvoid(creature) && holder->SquareDoesNotContain((int)iter.object, x, z))
#endif
				{
					iter.object->AddToRoutePlan(holder, creature, 0, NULL);
				}
				iter.object = iter.object->GetMapChild(*iter.cell);
				iter.MoveToMobileObsIfNeededAndPoss();
			}
		}
	}
}

void fn_0054B180() {}

void fn_0054B190() {}

void __stdcall GameOverBoxCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		DialogBoxBase::RestoreSetupBox();
		if (data1 == SETUP_MESSAGE_BOX_ID_OK)
		{
			DialogBoxBase::HideAll();
			SetupBox::UpdateWantKey();
			SetupBox::Showing = false;
			FrontEnd::SetCursorOff();
			CurrentRoom = TEMPLE_ROOM_SAVE_GAME;
			GGame::g_game->GoInsideCitadel(TEMPLE_ROOM_SAVE_GAME, false);
			CurrentRoom = TEMPLE_ROOM_SAVE_GAME;
		}
		if (data1 == SETUP_MESSAGE_BOX_ID_YES)
			GGame::g_game->GameMode = GAME_MODE_NEW_GAME;
		if (data1 == SETUP_MESSAGE_BOX_ID_NO && GGame::g_game->ViewMode != GAME_VIEW_MODE_INSIDE_CITADEL)
			PauseGame(0);
	}
}

bool GGame::SystemExit = true;

GGame::GGame()
{
	config = NULL;
	temple = NULL;
	SavingMap = false;
	StartType = GAME_START_TYPE_AUTOSAVE;
	GameMode = GAME_MODE_RUNNING;
	InitializeCriticalSection(&VideoTimerSection);
	InitializeCriticalSection(&VideoSection);
	LH3DRender::RegisterFinishFrameCallback(0x8000, true, LHVideoPlayer::thedraw, NULL);
	CPController::Init();
	LHSys.keyboard.Callback = KeyHandler;
	LHSys.keyboard.CallbackContext = NULL;
	SystemExit = false;
	ClearVariables();
	GWater::InitialiseCircles();
	field_0x2502e8 = 0;
	field_0x2502ec = 0;
	GlobalTimerMilliseconds = 0;
	SoundMap = NEW(1022) GSoundMap;
	help_system = NULL;
	help_profile = NULL;
	script = GScript::Create();
	gesture_system_data_list = NEW(1028) GestureSystemDataList;
	gesture_system_data = NEW(1029) GestureSystemData;
	gesture_system = NEW(1030) GestureSystem;
	gesture_system_result = NEW(1031) GestureSystemResult;
#ifndef VERSION_BW1W100
	settings = NEW(1032) Settings;
#endif
	((LH3DMapCoords&)StartCameraCoords).SetToZero();
	FlyByFilename[0] = 0;
	PendingMapFeaturesFile = NULL;
	PlayerInfluenceMultiplier = 1.0f;
	TownInfluenceMultiplier = 1.0f;
	DanceLight::InitialiseBitmaps();
	RPHolder::InitialiseSystem(CheckSquareFunction, AddSpecialRPObjects);
	AutoSaveEnabled = true;
	AutoSaved = false;
	LandNumber = 0;
	RenderTime = 0;
	RenderTimeInc = 0;
	climate = NULL;
	InGameTurn = true;
	MaxFireFlies = GAME_DEFAULT_MAX_FIRE_FLIES;
}

bool32_t GGame::IsAvailable()
{
	return (Flags & GAME_THING_FLAG_UNAVAILABLE) == 0;
}

uint32_t GGame::GetSaveType()
{
	return 0x6a;
}

char* GGame::GetDebugText()
{
	return "Game:";
}

void GGame::ClearVariables()
{
	NeedUpdateInfluence = false;
	VideoPlayer = NULL;
	VideoFade = 0;
	VideoFadeStartFrame = 0;
	VideoFadeEndFrame = 0;
	field_0x2502c8 = 0;
	FramesThisTurn = 0;
	help_editor = NULL;
	TotalObjects = 0;
	camera = NULL;
	MapEditorActive = false;
	HelpEditorActive = false;
	ExtraNetworkProcess = false;
	PacketBufferLength = 1;
	PacketDecompressPosition = 0;
	PacketBuffer[0] = 0;
	CreatureLogFile = NULL;
	field_0x2502d4 = NULL;
	TownDesireLogFile = NULL;
	field_0x2502dc = NULL;
	AllocationLogFile = NULL;
	RandLogFile = NULL;
	GameFlags = GAME_FLAG_UNKNOWN_0x20;
	SkirmishGame = false;
	GameOverStarted = false;
	MyPlayerHasCitadel = false;
	InstantSaveTurn = 0;
	InstantLoadTurn = 0;
}

void GGame::ToBeDeleted(int delete_now)
{
	DanceLight::CloseBitmaps();
	delete gesture_system_data_list;
	delete gesture_system_data;
	delete gesture_system;
	::operator delete(gesture_system_result);
#ifndef VERSION_BW1W100
	::operator delete(settings);
#endif
	delete script;
	delete SoundMap;
	fclose(CreatureLogFile);
	fclose(field_0x2502d4);
	fclose(TownDesireLogFile);
	fclose(field_0x2502dc);
	fclose(AllocationLogFile);
	fclose(RandLogFile);
	GWater::g_sprite_circle->Release();
	LHSys.keyboard.Callback = NULL;
	LHSys.keyboard.CallbackContext = NULL;
	CPController::Close();
	EnterVideoSection();
	DeleteVideo(true);
	LH3DRender::RemoveFinishFrameCallback(LHVideoPlayer::thedraw, NULL);
	LeaveVideoSection();
	EnterCriticalSection(&VideoTimerSection);
	LeaveCriticalSection(&VideoTimerSection);
	DeleteCriticalSection(&VideoSection);
	DeleteCriticalSection(&VideoTimerSection);
	Flags |= GAME_THING_FLAG_UNAVAILABLE;
	delete help_editor;
	if (config != NULL)
	{
		delete config;
		config = NULL;
	}
}

// clang-format off
#if defined(VERSION_BW1W100)
// BW1W120 00bec1f8 BW1M119 null
static SafeDiscRecord RenderLoadingFrameMarker = {
	/* Seed */ {{0x88, 0x00, 0x10, 0x79, 0xf8, 0x93, 0x61, 0x79, 0x70, 0x23, 0x52, 0xf2, 0x28, 0xf2, 0x61, 0x6b, 0x22, 0x02, 0x40, 0xe4, 0xa8, 0x02, 0x50, 0x5d}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xbd,
	/* Unk1 */ {0x03, 0x70, 0x4f, 0x41, 0x04, 0x80, 0xc8, 0xc9, 0x24, 0xb0, 0x41, 0x51, 0x05, 0xa0, 0xba, 0xd1, 0x05, 0xb0, 0x33, 0xd0, 0xf5, 0xd1, 0xac, 0xf6, 0x06, 0xd0, 0x25, 0x5d, 0x55, 0xaf, 0x9e},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x5e, 0xa2, 0x52, 0x6f, 0xa9, 0x02, 0xaf, 0x11, 0xf7, 0x49, 0xc6, 0x78, 0x61, 0x48, 0xdc, 0xb8},
	/* ANext */ 0xeee22948,
	/* BWrapVA */ 0x6731f800,
	/* CDesc */ 0xe0ff5e15,
	/* DRuntime */ 0x58fb6390,
	/* EStatic */ 0xd2900d48,
	/* FStatic */ 0x4ba00dd0,
	/* Cookie */ {0x46, 0x3e, 0x78, 0x62, 0xdd},
	/* Pad3 */ 0x00,
};
#elif defined(VERSION_BW1W110)
// BW1W120 00bec1f8 BW1M119 null
static SafeDiscRecord RenderLoadingFrameMarker = {
	/* Seed */ {{0x6f, 0x0e, 0x41, 0x40, 0xaf, 0xb8, 0x3c, 0x40, 0x46, 0xc7, 0xfc, 0x80, 0x1d, 0xb2, 0x97, 0xc0, 0xbe, 0x39, 0x04, 0x01, 0x2b, 0x48, 0x45, 0x41}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x0c,
	/* Unk1 */ {0x65, 0xc7, 0xc1, 0x79, 0x73, 0x08, 0x02, 0xe6, 0xa1, 0x69, 0x42, 0x57, 0x90, 0x8a, 0x82, 0xcf, 0x9e, 0xcb, 0xc2, 0x64, 0x34, 0x18, 0x03, 0xbd, 0xbb, 0x4d, 0x43, 0x2f, 0x98, 0xd5, 0x83},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x04, 0x95, 0x52, 0x35, 0x0b, 0xa5, 0xa6, 0xd2, 0xfd, 0xb7, 0xed, 0xe8, 0xd0, 0x8e, 0xf1, 0xe5},
	/* ANext */ 0x5cc30124,
	/* BWrapVA */ 0x8529e612,
	/* CDesc */ 0xc58cd2a9,
	/* DRuntime */ 0x06820855,
	/* EStatic */ 0x00000000,
	/* FStatic */ 0x8463fe46,
	/* Cookie */ {0xb5, 0x85, 0xdc, 0xc6, 0x24},
	/* Unk3 */ {0x94, 0x1d, 0x07, 0xc7, 0x9e, 0x74, 0xac, 0x5e},
};
#elif defined(VERSION_BW1W120)
// BW1W120 00bec1f8 BW1M119 null
static SafeDiscRecord RenderLoadingFrameMarker = {
	/* Seed */ {{0xa3, 0xe9, 0x6a, 0xff, 0xf6, 0xbb, 0x42, 0x83, 0x0d, 0x7a, 0x29, 0x7c, 0x19, 0xf4, 0x47, 0x07, 0x26, 0x6e, 0x69, 0x8b, 0x37, 0xe8, 0xb0, 0x0f}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x40,
	/* Unk1 */ {0x62, 0xda, 0x93, 0x4f, 0xdc, 0xed, 0x17, 0x59, 0x76, 0x17, 0x9a, 0x6a, 0xd0, 0x5e, 0x1e, 0x76, 0x4a, 0x60, 0xa2, 0x00, 0x00, 0x00, 0x00, 0xc1, 0x55, 0x4f, 0x25, 0x8c, 0x3e, 0xdd, 0xaa, 0x9f, 0xb8, 0xe4, 0x2e, 0xa0, 0xb2, 0xc6, 0x03, 0x0a, 0xdb, 0xb1, 0xb1, 0xb5, 0xac, 0x11, 0x35, 0xc0, 0x26, 0x3b, 0xb9, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7c, 0xf1, 0x13, 0x2f, 0x41, 0x15, 0xba, 0x9f, 0xcd, 0x9f, 0x47, 0x59, 0xd2, 0xf9, 0xee, 0x6b, 0x12, 0x03, 0x72, 0xd0, 0x12, 0x03, 0x72, 0xd0, 0x17, 0x7d, 0x85, 0x54, 0x28, 0xf7, 0xac, 0xd8},
};
#elif defined(VERSION_BW1W130)
// BW1W120 00bec1f8 BW1M119 null
static SafeDiscRecord RenderLoadingFrameMarker = {
	/* Seed */ {{0xdb, 0xf4, 0x92, 0xff, 0xce, 0xe3, 0x82, 0x81, 0x45, 0x29, 0x11, 0x7e, 0x89, 0x52, 0x37, 0x03, 0xce, 0x7b, 0x26, 0x85, 0x17, 0xa5, 0x51, 0x07}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x59,
	/* Unk1 */ {0xce, 0x40, 0x89, 0x9f, 0xf7, 0x73, 0x0b, 0xe1, 0x00, 0x4d, 0x8d, 0x2a, 0x4a, 0x9c, 0x0f, 0x6e, 0x73, 0x8f, 0x91, 0x00, 0x00, 0x00, 0x00, 0x81, 0x8c, 0x88, 0x17, 0xf4, 0xc5, 0xa9, 0x95, 0x3f, 0xef, 0xd8, 0x17, 0xe0, 0x5d, 0x3a, 0x04, 0x5a, 0xec, 0x0d, 0x99, 0xc5, 0x41, 0xa5, 0x1b, 0x08, 0x6b, 0x54, 0x9c, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x11, 0x85, 0xfe, 0x93, 0x55, 0x00, 0xc2, 0x63, 0x42, 0x08, 0x95, 0x30, 0xfc, 0x9b, 0x33, 0x9a, 0xaa, 0x62, 0x7d, 0xa8, 0xaa, 0x62, 0x7d, 0xa8, 0xe7, 0x8b, 0x6c, 0x2a, 0x30, 0xb5, 0x9f, 0xac},
};
#elif defined(VERSION_BW1WCI)
// BW1WCI 00c5cc98 BW1MCI119 null
static SafeDiscRecord RenderLoadingFrameMarker = {
	/* Seed */ {{0x43, 0x43, 0xc3, 0x2f, 0xdb, 0x8f, 0x46, 0x2f, 0x86, 0x72, 0x00, 0x5f, 0x29, 0xc0, 0x1f, 0x8f, 0x0e, 0x0d, 0x0d, 0xbf, 0x4f, 0x50, 0xd0, 0xee}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xd0,
	/* Unk1 */ {0xd6, 0x56, 0x4e, 0x19, 0x1a, 0x1a, 0x7e, 0x5a, 0x7d, 0xfd, 0xad, 0x9f, 0xa0, 0xa0, 0xdd, 0xe1, 0xe3, 0x63, 0x0d, 0x24, 0xd3, 0xe1, 0x3d, 0x87, 0x63, 0xbc, 0x6c, 0xae, 0xf3, 0x0e, 0x9c, 0x00, 0x00, 0x00, 0x00, 0xf0, 0x09, 0x98, 0xff, 0x73, 0x77, 0xf7, 0x2b, 0xb6, 0xba, 0xba, 0x5b, 0x90, 0x38, 0xac, 0x03, 0x35, 0x41, 0x41, 0xbb, 0x9f, 0x8d, 0x12, 0xeb, 0xdc, 0xc7, 0xc7, 0x1a, 0x01, 0x55, 0xe8, 0x4a, 0x10, 0x00, 0x00, 0x00, 0x74, 0x69, 0xf5, 0xe1, 0xda, 0xc5, 0x6f, 0x97, 0x75, 0x78, 0xbe, 0x9c, 0x2b, 0x4e, 0x8c, 0xa2, 0x97, 0x18, 0x79, 0x9e, 0x58, 0xcb, 0x94, 0xe3},
};
#endif
// clang-format on

void RenderLoadingFrame(char* text)
{
	RenderLoadingFrame(true);
	LHResetFPU();
	CHECK_PROTECTION_MARKER(RenderLoadingFrameMarker);
}

GCamera* GGame::GetCamera()
{
	return camera;
}

void GGame::StartGame()
{
	g_game->GameMode = GAME_MODE_RUNNING;
	if (Init() == true && !ARGS_CONVERT)
	{
		stop_draw_sprite_to_screen();
		Plasma* plasma = FrontEnd::PlasmaBackground;
		if (plasma != NULL)
		{
			plasma->PinMaterial->texture = NULL;
			plasma->PinTexture->Release();
			delete plasma;
		}
		FrontEnd::PlasmaBackground = NULL;

		timer.Restart(0);
		Loop();
	}
}

#ifndef VERSION_BW1W100
void GGame::SampleGlobalTimer()
{
	GlobalTimerMilliseconds = GGlobal::Global.debug.field_0x0.MSeconds();
}
#endif

void GGame::Delete() {}

void GGame::ProcessFrameInputs()
{
	DanceEditState::UpdateEveryRender();
	CreatureMentalEditor::Update();
	CreatureLessonChooser::Update();
	PSysEditorInterface::ProcessFrameInputs();
	ProcessMapKeys();
	if (GGlobal::Global.EditorMode)
	{
		if (GCameraEditor::Instance == NULL || GCameraEditor::Instance->InputEnabled)
		{
			EditorProcessInputs();
		}
	}
	else if (!MyInterface()->IsPlayBack(0))
	{
		Mouse.ProcessButtons();
	}
	BMan_Zero();
	EnterCriticalSection(&MouseControl);
	MyInterface()->ProcessFrameUpdates();
#ifdef VERSION_BW1WCI
	g_joypad.Process();
#endif
	LeaveCriticalSection(&MouseControl);
}

void GGame::ProcessGameInputs()
{
	EnterCriticalSection(&KeyboardControl);
	ProcessBufferedKeys();
	LeaveCriticalSection(&KeyboardControl);
	ProcessOneSuperpacket();
	EnterCriticalSection(&MouseControl);
	MyInterface()->Process();
	LeaveCriticalSection(&MouseControl);
}

void GGame::ProcessBufferedKeys()
{
	int count = key_buffer.BufferedKeys;
	for (int i = 0; i < count; ++i)
	{
		if (GGlobal::Global.EditorMode)
		{
			EditorProcessKey(key_buffer.Inputs[(unsigned short)i].Key, key_buffer.Inputs[(unsigned short)i].Modifier);
		}
		else
		{
			ProcessKey(key_buffer.Inputs[(unsigned short)i].Key, key_buffer.Inputs[(unsigned short)i].Modifier);
		}
	}
	key_buffer.BufferedKeys = 0;
}

bool32_t GGame::LocalTimerSaysDoATurn()
{
	int elapsed = timer.MSeconds();
	int gameTime = (int)(g_game->data.GameTurn * GAME_MILLISECONDS_PER_TURN);
	if (g_game->GameFlags & GAME_FLAG_FORCE_GAME_TURN)
	{
		return true;
	}
	if (network.session->IsSinglePlayer() && (g_game->GameFlags & GAME_FLAG_PAUSED))
	{
		return false;
	}
	if (network.session->IsSinglePlayer() && !(g_game->GameFlags & GAME_FLAG_PAUSED) && elapsed - gameTime > 2000)
	{
		ResetLocalGameTimer();
	}
	return elapsed >= gameTime;
}

void ResetLocalGameTimer()
{
	GGame::g_game->timer.Stop();
	GGame::g_game->timer.Reset(GGame::g_game->GetGameTurn() * GAME_MILLISECONDS_PER_TURN);
	GGame::g_game->timer.Start();
}

SetupBox* GGame::RequestorBox = NEW(1416) SetupBox(0, 0);

void __stdcall QuitToLobbyBoxCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		SetupBox::WantKey = false;
		DialogBoxBase::RestoreSetupBox();
		GGame::g_game->QuitGameAndGoIntoNetworkLobby();
	}
}

void __stdcall savegameproblemcallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		SetupBox::WantKey = false;
		DialogBoxBase::RestoreSetupBox();
	}
}

void __stdcall OKGameCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		if (data1 == SETUP_MESSAGE_BOX_ID_OK)
		{
			SetupBox::WantKey = false;
			DialogBoxBase::RestoreSetupBox();
		}
	}
}

void __stdcall StayOrQuitToLobbyBoxCallback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		if (data1 == SETUP_MESSAGE_BOX_ID_NO || data1 == SETUP_MESSAGE_BOX_ID_YES)
		{
			if (data1 == SETUP_MESSAGE_BOX_ID_NO)
				GGame::g_game->QuitGameAndGoIntoNetworkLobby();
			SetupBox::WantKey = false;
			DialogBoxBase::RestoreSetupBox();
		}
	}
}

void __stdcall AreYouSureLand0Callback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		if (data1 == SETUP_MESSAGE_BOX_ID_YES)
		{
			PauseGame(0);
			DialogBoxBase::RestoreSetupBox();
			SetupBox::WantKey = false;
			if (GGame::g_game->IsInCitadel())
				GGame::g_game->LeaveInsideCitadel();
			SaveGameRoom::InstantSaveGame(SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
			GScript::g_scriptDLL->StopAllTasks();
			GGame::g_game->LoadMap(".\\scripts\\landT.txt");
			GGame::g_game->SetGathering(true);
			GGame::TutorialState = TUTORIAL_STATE_ESCAPE_RESET;
			GGame::g_game->script->StartScript("LandControlT");
		}
		else if (data1 == SETUP_MESSAGE_BOX_ID_NO)
		{
			PauseGame(0);
			DialogBoxBase::RestoreSetupBox();
			SetupBox::WantKey = false;
		}
	}
}

void __stdcall AreYouSureLeaveLand0Callback(int message, SetupBox* box, SetupControl* control, int data1, int data2)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		if (data1 == SETUP_MESSAGE_BOX_ID_YES)
		{
			GScript::SetInterfaceInteraction(SCRIPT_INTERFACE_LEVEL_NORMAL);
			GGame::g_game->SetGathering(false);
			SaveGameRoom::InstantLoadGame(SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
			GGame::TutorialState = TUTORIAL_STATE_NONE;
		}
		else if (data1 == SETUP_MESSAGE_BOX_ID_NO)
		{
			PauseGame(0);
			DialogBoxBase::RestoreSetupBox();
			SetupBox::WantKey = false;
		}
	}
}

void DoQuitToLobbyRequestor(wchar_t* text)
{
	GGame::RequestorBox->Callback = QuitToLobbyBoxCallback;
	SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
	GGame::RequestorBox->MessageBoxA(text, MSGBOXSTYLE_SINGLE_BUTTON, 0);
}

void DoSaveProblemRequestor(wchar_t* text)
{
	GGame::RequestorBox->Callback = savegameproblemcallback;
	SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
	GGame::RequestorBox->MessageBoxA(text, MSGBOXSTYLE_SINGLE_BUTTON, 0);
}

void DoStayOrQuitToLobbyRequestor(wchar_t* text)
{
	GGame::RequestorBox->Callback = StayOrQuitToLobbyBoxCallback;
	SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
	GGame::RequestorBox->MessageBoxA(text, MSGBOXSTYLE_YES_NO, 0);
}

void DoOKGameRequestor(wchar_t* text)
{
	GGame::RequestorBox->Callback = OKGameCallback;
	SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
	GGame::RequestorBox->MessageBoxA(text, MSGBOXSTYLE_SINGLE_BUTTON, 0);
}

void GGame::DoAreYouSureLand0Requestor(wchar_t* text)
{
	RequestorBox->Callback = AreYouSureLand0Callback;
	SetupBox::SetCurrentActiveBox(RequestorBox);
	RequestorBox->MessageBoxA(text, MSGBOXSTYLE_YES_NO, 0);
}

void GGame::DoAreYoSureLeaveLand0Requestor(wchar_t* text)
{
	RequestorBox->Callback = AreYouSureLeaveLand0Callback;
	SetupBox::SetCurrentActiveBox(RequestorBox);
	RequestorBox->MessageBoxA(text, MSGBOXSTYLE_YES_NO, 0);
}

void GGame::DoYesNoSkipTutorialRequestersIfNecessary()
{
	g_game->CanSkipTutorial = false;
	g_game->CanSkipCreatureTraining = false;
	g_game->KeepingOldCreature = false;
#ifdef VERSION_BW1WCI
	if ((PlayerProfile::GetNumberOfProfiles() > 1 || g_game->CurrentProfileHasACreature() ||
	     (g_game->GameFlags & (GAME_FLAG_STARTUP_ALLOW_SKIP | GAME_FLAG_STARTUP_FORCE_INTRO)) ==
	         GAME_FLAG_STARTUP_ALLOW_SKIP) &&
	    (g_game->GameFlags & (GAME_FLAG_STARTUP_ALLOW_SKIP | GAME_FLAG_STARTUP_FORCE_INTRO)) !=
	        GAME_FLAG_STARTUP_FORCE_INTRO)
#else
	if (PlayerProfile::GetNumberOfProfiles() > 1 || g_game->CurrentProfileHasACreature())
#endif
	{
		PauseGame(1);
		FrontEnd::SkipDialog->Show();
	}
}

void GGame::ProcessNetworkPackets()
{
	if (!network.session->IsOpen())
	{
		return;
	}
	if (network.session->IsDisconnected() && !network.session->CheckForEvents())
	{
		return;
	}
	if ((GameFlags & GAME_FLAG_PAUSED) && (GGlobal::Global.EditorMode || ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL))
	{
		// BW1W120 00cd3ae8 BW1M119 016d4454
		static DWORD lastPausedTurn = GetTickCount();
		if (GetTickCount() - lastPausedTurn > GAME_MILLISECONDS_PER_TURN)
		{
			lastPausedTurn += GAME_MILLISECONDS_PER_TURN;
			if (GetTickCount() - lastPausedTurn > 2 * GAME_MILLISECONDS_PER_TURN)
			{
				lastPausedTurn = GetTickCount();
			}
			if (GGlobal::Global.EditorMode)
			{
				GGlobal::Global.Editor = GGlobal::Global.Editor->ProcessTurn();
				if (GGlobal::Global.Editor == NULL)
				{
					GGlobal::Global.EditorMode = false;
				}
			}
			if (ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL)
			{
				temple->ProcessGameTurn();
			}
		}
	}
	uint32_t turnLimit = g_game->IsMultiplayerGame() ? 10 : 1;
	while ((network.session->IsSinglePlayer() || network.session->CheckForEvents()) && LocalTimerSaysDoATurn() &&
	       NetworkTurnsThisFrame < turnLimit)
	{
		if (network.session->IsSinglePlayer() || network.session->NextPacketIsSuperpacket())
		{
			++NetworkTurnsThisFrame;
			LHNetEvent* event = network.session->Peek(0);
			if (!network.session->IsSinglePlayer() &&
			    network.session->RawPeek(0, LH_NETEVENT_TYPE_MSERVE_HOST_MIGRATION_COMPLETE) == NULL)
			{
				for (int i = 0; i < PACKET_TIME_HISTORY_COUNT - 1; ++i)
				{
					PacketTimeHistory[i] = PacketTimeHistory[i + 1];
				}
				int eventTime = event->TickCount;
				GetTickCount();
				PacketTimeHistory[PACKET_TIME_HISTORY_COUNT - 1] = GetTickCount() - 200 - eventTime;
				int sum = 0;
				int minTime = 100000;
				int maxTime = -100000;
				for (int j = 0; j < PACKET_TIME_HISTORY_COUNT; ++j)
				{
					int value = PacketTimeHistory[j];
					sum += value;
					minTime = min(minTime, value);
					maxTime = max(maxTime, value);
				}
				timer.TickCount -= (sum / PACKET_TIME_HISTORY_COUNT - ((maxTime - minTime) >> 1)) >> 2;
			}
			InGameTurn = true;
			ProcessOneGameTurn();
			InGameTurn = false;
			network.session->GetIncomingEventQSize();
			for (int k = 0; k < INCOMING_QUEUE_HISTORY_COUNT - 1; ++k)
			{
				IncomingQueueHistory[k] = IncomingQueueHistory[k + 1];
			}
			IncomingQueueHistory[INCOMING_QUEUE_HISTORY_COUNT - 1] = network.session->GetIncomingEventQSize();
		}
		else if (!network.session->IsSinglePlayer())
		{
			network.ProcessOnePacket();
		}
	}
}

void GGame::DoNetworkStart()
{
	RenderLoadingFrame("Waiting for completion of user data transer...");
	network.Speed = 1.0f;
	g_game->data.RealGameTurn = g_game->network.session->SuperPacketGameTurn + 1;
	RenderLoadingFrame("Waiting for first super packet...");
	RenderLoadingFrame("Found superpacket.");
	GatheringBox::InitialiseForCurrentGame();
}

void GGame::Loop()
{
	bool32_t showMainMenu = false;
	char16_t entryProfile[32];
	if (!IsMultiplayerGame())
	{
		wcscpy(entryProfile, (char16_t*)LHNetGetCurrentUsedProfile());
	}
	if (StartType == GAME_START_TYPE_AUTOSAVE)
	{
		FrontEnd::StartupMenuActive = true;
		FrontEnd::SetCursorOn();
		showMainMenu = true;
	}
	else
	{
		timer.Restart(0);
	}
	memset(IncomingQueueHistory, 0, sizeof(IncomingQueueHistory));
	memset(PacketTimeHistory, 0, sizeof(PacketTimeHistory));
	DoNetworkStart();
	camera->Update();
	RenderLoadingFrame("Starting game loop...");
	if (!network.session->IsSinglePlayer())
	{
		help_system->CreatureHelp = false;
	}
	GetGameTurn();
	SetGameTimeInc(0);
	TimeInc = 0;
	TurnFraction = 0.0f;
	// BW1W120 00bec27c BW1M119 016d444c
	static uint32_t playLogoOnFirstLoop = 1;
	if (playLogoOnFirstLoop)
	{
		LH_SamplePlayOptions options;
		options.Positional = false;
		options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
		options.AttachedObject = NULL;
		options.SampleNumber = LH_SAMPLE_LOGO;
		GGlobal::Global.audio->PlaySoundEffect(&options);
		playLogoOnFirstLoop = 0;
		if (!g_game->IsMultiplayerGame())
		{
			DoLogo();
			GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_LOGO, 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
		}
	}
#ifdef VERSION_BW1W100
	FrontEnd::GatheringDialog->Show();
#endif
	if (showMainMenu)
	{
		FrontEnd::MainMenuDialog->Show();
	}
	InputReset();
	if (IsMultiplayerGame())
	{
		LHNetBase::Instance.Session->SetupGamePlayerInfo();
		SendNetworkChecksum(false);
		ProcessGameCode();
		SetGameTimeInc(0);
		TimeInc = 0;
		ProcessGraphicsEngine(0, 0);
		LH3DRender::StartFrame();
		SetupThing::DrawAlpha = 0xff;
		SetupThing::DrawBg(100, 200, 700, 400, 0xffffff, 0, -1);
		{
			LH3DColor shadowColour(0, 0, 0, 0xff);
			SetupThing::DrawTextWrap(101, 201, 701, 401, 401, true,
			                         HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_146),
			                         GetBigTextSize(), &shadowColour, true, false);
		}
		{
			LH3DColor textColour(0xff, 0xff, 0xff, 0xff);
			SetupThing::DrawTextWrap(100, 200, 700, 400, 400, true,
			                         HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_146),
			                         GetBigTextSize(), &textColour, true, false);
		}
		LH3DRender::FinishFrame();
		FlipScreen();
		if (network.session->SyncAllAndStartSession(0xffffffffUL) != LH_OK)
		{
			QuitGameAndGoIntoNetworkLobby();
			return;
		}
	}
	ResetLocalGameTimer();
	InputReset();
	PlayerProfile::SetCurrentProfile((char16_t*)LHNetGetCurrentProfileNameFromRegistry());
	{
		char16_t currentProfile[256];
		PlayerProfile::GetCurrentProfile(currentProfile);
		PlayerProfile::GetProfileByName(currentProfile, PlayerProfile::Profile);
		PlayerProfile::WriteBackToRegistry(PlayerProfile::Profile);
	}
	g_game->GameMode = GAME_MODE_RUNNING;
	ClearTipVideo();
	while (g_game->GameMode == GAME_MODE_RUNNING)
	{
		field_0x205d5c = 0;
#if defined(VERSION_BW1W130)
		if (LHSystem::GloveActive)
		{
			P5Bend_Process();
			P5Motion_Process();
		}
#endif
		control_map->ProcessActionsPerformed();
		EnterCriticalSection(&KeyboardControl);
		ProcessBufferedKeys();
		LeaveCriticalSection(&KeyboardControl);
		ProcessNetworkPackets();
		FlushPacketBuffer();
		++data.FrameCount;
		if (RenderLoopEnabled)
		{
			if ((GameFlags & GAME_FLAG_PAUSED) == 0)
			{
				// BW1W120 00d019b4 BW1M119 016d4444
				static int PreviousLoopTimerSample = 0;
				// BW1W120 00d019b8 BW1M119 016d443c
				static uint32_t PreviousLoopGameTurn = 0;
				// BW1W120 00d019bc BW1M119 016d4434
				static int LoopTimeRemainder = 0;
				int        sample = timer.MSeconds();
				int        delta = sample - PreviousLoopTimerSample;
				PreviousLoopTimerSample = sample;
				uint32_t gameTurn = GetGameTurn();
				if (PreviousLoopGameTurn == gameTurn)
				{
					LoopTimeRemainder += delta;
				}
				else
				{
					LoopTimeRemainder += delta - GAME_MILLISECONDS_PER_TURN;
					PreviousLoopGameTurn = gameTurn;
				}
				if (LoopTimeRemainder > 0)
				{
					LoopTimeRemainder = min(LoopTimeRemainder, GAME_MILLISECONDS_PER_TURN - 1);
				}
				else
				{
					LoopTimeRemainder = 0;
				}
				uint32_t renderTime = gameTurn * GAME_MILLISECONDS_PER_TURN + LoopTimeRemainder;
				if (renderTime < RenderTime)
				{
					RenderTime = renderTime;
					LoopTimeRemainder = 0;
				}
				RenderTimeInc = renderTime - RenderTime;
				RenderTime = renderTime;
				SetGameTimeInc(RenderTimeInc);
				TimeInc = RenderTimeInc;
				TurnFraction = (float)LoopTimeRemainder / GAME_MILLISECONDS_PER_TURN;
			}
			else
			{
				RenderTimeInc = 0;
				SetGameTimeInc(0);
				TimeInc = 0;
			}
			if (!LHSystem::GetScreen().IsAppMinimized())
			{
				ProcessGraphicsEngine(0, 0);
			}
		}
		NetworkTurnsThisFrame = 0;
		if (ExtraNetworkProcess)
		{
			ProcessNetworkPackets();
		}
		if (RenderLoopEnabled)
		{
			IncrementFramesThisTurn();
			ProcessFrameInputs();
			ScriptedScreenShot::Process();
			FlipScreen();
		}
		MyPlayer()->SavePlayerAlignment(GetGameTurn());
		CreatureRoom::ProcessScreenShot();
		if (LHSys.GetTerminate() != 0 && help_system != NULL && !help_system->IsInScriptWideScreen())
		{
			g_game->GameMode = GAME_MODE_QUITTING;
		}
	}
	DialogBoxBase::HideAll();
	if (GameOverStarted == false && !IsMultiplayerGame() && SkirmishGame == false &&
	    g_game->GameMode != GAME_MODE_LOAD_GAME)
	{
		if (GameMode == GAME_MODE_QUITTING)
		{
			bool callbacksEnabled = g_enable_callbacks;
			g_enable_callbacks = false;
			for (int i = 0; i < 2; ++i)
			{
				SetGameTimeInc(0);
				g_game->TimeInc = 0;
				LH3DRender::StartFrame();
				SetupThing::DrawAlpha = 0xff;
				SetupThing::DrawBox(-1, -1, LHSystem::GetScreen().Width(), LHSystem::GetScreen().Height(), 0xff000000,
				                    0xff000000, 0xff000000, 0xff000000, 1, 0);
				LH3DRender::FinishFrame();
				LHSystem::GetScreen().Flip(1);
			}
			g_enable_callbacks = callbacksEnabled;
		}
#ifndef VERSION_BW1W100
		if (g_game->LandNumber != GAME_LAND_NUMBER_PLAYGROUND)
#endif
		{
			if (FrontEnd::PreviousProfile[0] == 0 ||
			    (g_game->GameMode != GAME_MODE_RESTART &&
			     wcsicmp(PlayerProfile::Profile.CurrentProfile, FrontEnd::PreviousProfile) == 0))
			{
				SaveGameRoom::InstantSaveGame(SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
			}
			else
			{
				char16_t restoreProfile[32];
				wcscpy(restoreProfile, PlayerProfile::Profile.CurrentProfile);
				if (PlayerProfile::ProfileExists(FrontEnd::PreviousProfile) &&
				    wcsicmp(PlayerProfile::Profile.CurrentProfile, FrontEnd::PreviousProfile) != 0)
				{
					PlayerProfile::SetCurrentProfile(FrontEnd::PreviousProfile);
					SaveGameRoom::InstantSaveGame(SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
					PlayerProfile::SetCurrentProfile(restoreProfile);
				}
			}
		}
		FrontEnd::PreviousProfile[0] = 0;
	}
	if (LHSys.GetTerminate() == 1)
	{
		GameMode = GAME_MODE_QUITTING;
	}
}

char16_t FrontEnd::PreviousProfile[104];
char     GGame::VideoStatistics[1024];
bool     GGame::RenderLoopEnabled = true;

void SetFPU()
{
	LHResetFPU();
}

void GGame::ProcessOneGameTurn()
{
	SetFPU();
#ifdef VERSION_BW1WCI
	if (data.GetGameTurn() == MULTIPLAYER_CREATURE_HEIGHT_TURN && IsMultiplayerGame())
	{
		float    totalHeight = 0.0f;
		uint32_t count = 0;
		for (GPlayer* player = GetNextActivePlayer(NULL); player != NULL; player = GetNextActivePlayer(player))
		{
			if (player->type == PLAYER_TYPE_HUMAN && player->creature.Get() != NULL)
			{
				totalHeight += player->creature->GetHeight();
				count++;
			}
		}
		for (GPlayer* other = GetNextActivePlayer(NULL); other != NULL; other = GetNextActivePlayer(other))
		{
			if (other->type == PLAYER_TYPE_COMPUTER && other->creature.Get() != NULL && count != 0)
			{
				other->creature->SetHeight(totalHeight / count);
			}
		}
	}
#endif
	network.session->IsSinglePlayer();
	if (config != NULL)
	{
		config->Process();
	}
	FramesThisTurn = 0;
	GameTimeMilliseconds += GGameInfo::Info.MillisecondsPerGameTurn;
	ProcessGameInputs();
#if defined(VERSION_BW1W100) || defined(VERSION_BW1W110) || defined(VERSION_BW1WCI)
	ProcessGameCode();
#else
	if (!g_game->GameOver)
	{
		ProcessGameCode();
	}
#endif
	ProcessWeather();
	DoWallHuggerLookahead();
	if (RepairMissingMothers == 1)
	{
		for (Living* living = g_game->GameLists.LivingList.head; living != NULL;
		     living = living == NULL ? g_game->GameLists.LivingList.head : living->next)
		{
			Villager* villager = dynamic_cast<Villager*>(living);
			if (villager != NULL && villager->mother == NULL)
			{
				villager->mother = villager;
			}
		}
	}
}

void DrawMouseCross()
{
	int x = LHSystem::GetMouse().Pos().x;
	int y = LHSystem::GetMouse().Pos().y;
	if (x >= 2 && x < LHSystem::GetScreen().width - 2 && y >= 2 && y < LHSystem::GetScreen().height - 2)
	{
		long colour = LH3DVideo::RGB16(0xff, 0xff, 0xff);
		LH3DVideo::Dot(x, y, colour);
		LH3DVideo::Dot(x + 1, y + 1, colour);
		LH3DVideo::Dot(x + 2, y + 2, colour);
		LH3DVideo::Dot(x - 1, y + 1, colour);
		LH3DVideo::Dot(x - 2, y + 2, colour);
		LH3DVideo::Dot(x + 1, y - 1, colour);
		LH3DVideo::Dot(x + 2, y - 2, colour);
		LH3DVideo::Dot(x - 1, y - 1, colour);
		LH3DVideo::Dot(x - 2, y - 2, colour);
	}
}

void GGame::IncrementFramesThisTurn()
{
	++FramesThisTurn;
}

void GGame::FlipScreen()
{
	if (RenderLoopEnabled)
	{
		LHSystem::GetScreen().Flip(1);
	}
}

void GGame::ProcessGameCode()
{
	StartTurn();
	if ((GameFlags & GAME_FLAG_PAUSED) == 0)
	{
		ProcessTurn();
	}
	EndTurn();
}

#ifndef VERSION_BW1W100
void DisplayPlayerTextMessages()
{
	GGlobal::Global.DisplayPlayerTextMessages();
}
#endif

void GGame::ProcessGraphicsEngine(uint32_t unused_1, uint32_t unused_2)
{
#ifdef VERSION_BW1W130
	ControlMap::UpdateDeltaPos();
#else
	ControlMap::MouseDelta = LHSystem::GetMouse().DeltaPos();
#endif
	camera->Update();
	MyInterface()->PreDrawProcess();
	Process3dEngine();
	if (GGlobal::Global.EditorMode)
	{
		BMan_Display();
		DrawMouseCross();
		GCameraEditor::FinalDraw();
	}
	g_game->MyInterface()->PostDrawProcess();
	help_system->PostDrawProcess();
}

void GGame::FinishedVideo()
{
	PauseGame(VideoPreviousPause);
	if (VideoPreviousWideScreen != help_system->WideScreen)
	{
		help_system->SetWideScreen(!help_system->WideScreen, 0);
	}
	VideoUnskippable = false;
	VideoFinished = 0;
}

void GGame::PlayIntro(char* video_path, char* sound_path)
{
#ifndef VERSION_BW1WCI
	ClearTipVideo();
	field_0x250530 = 0;
	EnterVideoSection();
	DeleteVideo(true);
	LeaveVideoSection();
	VideoFade = 1.0f;
	VideoPreviousPause = (GameFlags & GAME_FLAG_PAUSED) != 0;
	GGlobal::Global.audio->CurrentMusicType = MUSIC_TYPE_UNSET;
	PauseGame(true);
	if (IntroSoundBank)
	{
		GGlobal::Global.audio->BankRelease(IntroSoundBank);
	}
	IntroSoundBank = GGlobal::Global.audio->BankRegister(sound_path, 0);
	LoadAndInitVideo(video_path, 5);
	StartVideoTimer();
	VideoPreviousWideScreen = help_system->WideScreen;
	if (!help_system->WideScreen)
	{
		help_system->SetWideScreen(!help_system->WideScreen, 0);
	}
	help_system->SetWideScreenTrasitionOff();
#endif
}

void GGame::CancelIntro()
{
	if (FallingSpellVideo)
	{
		EndFallingSpellVideo();
		return;
	}
	EnterVideoSection();
	if (VideoPlayer)
	{
		if (VideoPlayer->CurrentFrame > VideoFadeStartFrame)
		{
			DeleteVideo(true);
		}
		else
		{
			VideoFadeStartFrame = VideoPlayer->CurrentFrame;
			VideoFadeEndFrame = VideoPlayer->CurrentFrame + 48;
			if (VideoFadeEndFrame > VideoPlayer->TotalFrames)
			{
				VideoFadeEndFrame = VideoPlayer->TotalFrames;
			}
			PauseGame(VideoPreviousPause);
		}
	}
	LeaveVideoSection();
}

void GGame::Process3dEngine()
{
	bool32_t drewLandscape = false;
	if (PhysicsWhilePaused && (GameFlags & GAME_FLAG_PAUSED) && (g_game->GameFlags & GAME_FLAG_PAUSED))
	{
		PhysicsObject::GameTurnUpdate();
	}
	LH3DRender::StartFrame();
	EnterVideoSection();
#ifndef VERSION_BW1WCI
	if (g_game->VideoPlayer && g_game->VideoPlayer->Bink)
	{
		BinkService(g_game->VideoPlayer->Bink);
	}
#endif
	if (VideoFinished)
	{
		FinishedVideo();
	}
#ifndef VERSION_BW1WCI
	if (VideoPlayer)
	{
		VideoFade = 1.0f;
		if (VideoPlayer->CurrentFrame >= VideoFadeEndFrame)
		{
			VideoFade = 0.0f;
			DeleteVideo(true);
		}
		else
		{
			if (VideoPlayer->CurrentFrame > VideoFadeStartFrame)
			{
				if (VideoPreviousPause != ((GameFlags & GAME_FLAG_PAUSED) != 0))
				{
					PauseGame(VideoPreviousPause);
				}
				VideoFade = 1.0f - (float)(VideoPlayer->CurrentFrame - VideoFadeStartFrame) /
				                       (abs(VideoFadeEndFrame - VideoFadeStartFrame) + 1);
			}
			if (VideoFade == 1.0f && !FallingSpellVideo)
			{
				int tries = 1000;
				while (!VideoFramesReady && tries--)
				{
					VideoPoll(false, false);
					Good_sleep_us(500);
				}
			}
			if (VideoPlayer)
			{
				int       border = (int)((LH3DTech::g_info_transform.resolution.y -
				                          LH3DTech::g_info_transform.resolution.x * (9.0f / 16.0f)) *
				                         VideoLetterboxScale) /
				                   2;
				LH3DColor color;
				color.b = 255;
				color.g = 255;
				color.r = 255;
				color.a = (unsigned char)((FallingSpellVideo ? 80 : 255) * VideoFade);
				VideoPlayer->DrawToScreen(color, 0, border, LH3DTech::g_info_transform.resolution.x + 1,
				                          LH3DTech::g_info_transform.resolution.y - border * 2 + 1, false, false);
				VideoFramesReady = 0;
				BINKREALTIME realtime;
				BinkGetRealtime(VideoPlayer->Bink, &realtime, 1);
				unsigned long frameTime = realtime.FramesTime;
				frameTime = max(1, frameTime);
				unsigned long bufferSize = realtime.ReadBufferSize;
				bufferSize = max(1, bufferSize);
				sprintf(
					VideoStatistics,
					"frame %d, video=%d%% audio=%d%% readfore=%d%% readback=%d%% readidle=%d%% blit=%d%% buffer=%d%% datarate=%dk",
					realtime.FrameNum, realtime.FramesVideoDecompTime * 100 / frameTime,
					realtime.FramesAudioDecompTime * 100 / frameTime, realtime.FramesReadTime * 100 / frameTime,
					realtime.FramesThreadReadTime * 100 / frameTime, realtime.FramesIdleReadTime * 100 / frameTime,
					realtime.FramesBlitTime * 100 / frameTime, realtime.ReadBufferUsed * 100 / bufferSize,
					realtime.FramesDataRate >> 10);
			}
		}
	}
#endif
	bool videoOnly = VideoPlayer && VideoFade == 1.0f;
	if (FallingSpellVideo)
		videoOnly = false;
	LeaveVideoSection();
	if (!videoOnly)
	{
		switch (ViewMode)
		{
		case GAME_VIEW_MODE_FALLING_SPELL_VIDEO:
			LH3DAtmos::Update3D((int)LH3DTech::g_delta_time * 0.001f);
			LH3DRender::g_mode_cleaning = LH3D_CLEANING_MODE_NONE;
			UpdateFallingSpellVideo();
			if (VideoPlayer)
			{
				if (FallingSpellVideo->Stage == FALLING_SPELL_STAGE_FINISHED)
				{
					EndFallingSpellVideo();
				}
				else
				{
					FallingSpellVideo->Draw();
					UpdateLiquidParticles(LH3DTech::g_delta_time / 1000.0f);
					DrawLiquidParticles();
				}
			}
			else
			{
				EndFallingSpellVideo();
			}
			break;
		case GAME_VIEW_MODE_INSIDE_CITADEL:
			LH3DAtmos::Update3D((int)LH3DTech::g_delta_time * 0.001f);
			LH3DRender::g_mode_cleaning = LH3D_CLEANING_MODE_NONE;
			LH3DSky::g_b_we_are_inside_citadel = 1;
			TemporaryShadow::UpdateAll();
			GLandAlignement::DrawSky();
			LH3DSky::g_b_we_are_inside_citadel = 0;
			temple->Draw();
			temple->Update();
			UpdateLiquidParticles(LH3DTech::g_delta_time / 1000.0f);
			DrawLiquidParticles();
			break;
		case GAME_VIEW_MODE_WORLD: {
			if (RenderLoopEnabled)
				landscape.PreDraw();
			TemporaryShadow::UpdateAll();
			for (LHLinkedNode<Creature*>* node = Creature::CreatureList.GetStart(); node; node = node->next.Get())
			{
				node->payload->physical->Creature3d->PrepareForDrawing();
			}
			CHand* hand = g_game->MyInterface()->GetRenderHand();
			if (hand)
				hand->PrepareForDrawing();
			PSysLightMaps::AddDrawing();
			LH3DLandscape::TextureUpdateThread();
			LH3DAtmos::Update3D(LH3DTech::GetGameTimeInc() * 0.001f);
			if (RenderLoopEnabled)
				landscape.Draw();
			drewLandscape = true;
			if (players[PlayerIndex].creature.Get())
				players[PlayerIndex].creature->physical->Creature3d->DrawFightSparkles();
			GInterface::DrawAllLeashes();
			PhysicsObject::DrawAll();
			MyInterface()->GetRenderHand()->UpdateHeldObject();
			if (GGlobal::Global.EditorMode)
				GGlobal::Global.Editor->Display();
			if (hand)
				hand->AddDrawing();
			for (GPlayer* player = GetNextPlayer(NULL); player; player = GetNextPlayer(player))
			{
				for (GInterfaceStatus* status = player->GetNextInterfaceStatus(NULL); status;
				     status = player->GetNextInterfaceStatus(status))
				{
					if (status != MyInterface()->GetStatus())
					{
						GMagicHand* magicHand =
							status->HandHoldingSomething ? &status->magic_hand[status->HandHoldingSomething - 1] : NULL;
						if (magicHand)
						{
							Object* object = magicHand->GetObjectFromHand();
							if (object)
								object->DrawInHand(status);
						}
					}
				}
			}
			MyInterface()->Draw();
			UpdateLiquidParticles(TimeInc / 1000.0f);
			DrawLiquidParticles();
			Draw();
			CreatureLessonChooser::UpdateDraw();
			EditorIconBase::DrawMouseOver();
			PSysGlobal::DrawLoop();
			FireFly::DrawAll();
			Spell::DrawSpells();
			GParticleContainer::DrawParticleContainers();
			GPlayer::DrawPlayers();
			TownCentre::DrawAll();
			float time = LH3DTech::GetGameTimeInc() * 0.001f;
			for (ValueSpinner *spinner = ValueSpinner::first, *nextSpinner; spinner; spinner = nextSpinner)
			{
				nextSpinner = spinner->next;
				spinner->Update(time);
			}
			if (!g_game->help_system->WideScreen)
			{
				for (ValueSpinner* spinner = ValueSpinner::first; spinner; spinner = spinner->next)
					spinner->AddDrawing();
			}
			if (GGlobal::Global.debug.CategoryEnabled[4])
			{
				LH3DStorm::DebugDrawAll();
				LH3DAtmos::DrawWindField();
			}
			LH3DAtmos::Render3D();
			if (CameraModeNew3::ForceField && CameraModeNew3::DrawForceField)
			{
				CameraModeNew3::ForceField->NumPoints = CameraModeNew3::ForceFieldPointCount + 1;
				int i;
				for (i = 0; i < CameraModeNew3::ForceField->NumPoints - 1; ++i)
					CameraModeNew3::ForceField->Points[i] = CameraModeNew3::ForceFieldPoints[i];
				CameraModeNew3::ForceField->Points[i] = CameraModeNew3::ForceFieldPoints[0];
				CameraModeNew3::ForceField->Update(LH3DTech::GetGameTimeInc() * 0.001f);
				CameraModeNew3::ForceField->DoTheDrawing(CameraModeNew3::ForceFieldMaterial);
			}
			float step = LH3DTech::GetGameTimeInc() * 0.003f;
			float target = (GameFlags / GAME_FLAG_SHOW_VILLAGER_NAMES) & 1;
			if (VillagerNamesFade < target)
			{
				VillagerNamesFade += step;
				if (VillagerNamesFade > target)
					VillagerNamesFade = target;
			}
			else
			{
				VillagerNamesFade -= step;
				if (VillagerNamesFade < target)
					VillagerNamesFade = target;
			}
			if (!g_game->help_system->IsInScriptWideScreen())
			{
				for (VillagerName* name = VillagerName::First; name; name = name->Next)
					name->AddDrawing();
			}
			else
			{
				while (VillagerName::First)
					VillagerName::First->Remove();
			}
			break;
		}
		}
	}
	if (ViewMode != GAME_VIEW_MODE_3)
	{
		if (Temple::FadeTarget == Temple::FadeLevel && ViewMode != GAME_VIEW_MODE_INSIDE_CITADEL)
			script->ProcessFade(true);
		else
			Temple::UpdateFade();
		help_system->Draw3D();
		if (drewLandscape)
			ClearLight();
		for (PowerSpinRunner *spin = PowerSpinRunner::First, *nextSpin; spin; spin = nextSpin)
		{
			nextSpin = spin->Next;
			if (spin->Update(MyInterface()->GetRenderHand()->DynamicShadow->matrix,
			                 LH3DTech::GetGameTimeInc() * 0.001f))
			{
#ifdef VERSION_BW1WCI
				if (g_game->help_system->IsInScriptWideScreen())
				{
					continue;
				}
#endif
				if (LH3DRender::StartedFrame())
				{
					LH3DRender::g_zsorter->NewZObject(spin, (LH3DZSorter::DrawCallback)&PowerSpin::Draw,
					                                  LH3DTech::GetValueForZSorter(spin->Position), 0);
				}
			}
		}
#ifdef VERSION_BW1WCI
		SpotVisualAlex::DrawAll();
#endif
		if (GCameraEditor::Instance)
			GCameraEditor::Draw3DPart();
	}
	g_enable_callbacks = true;
	if (ViewMode == GAME_VIEW_MODE_WORLD)
	{
#ifdef VERSION_BW1WCI
		if (ShowInfluence)
#endif
			InfluenceCircle::Draw(1);
	}
	else if (ViewMode != GAME_VIEW_MODE_FALLING_SPELL_VIDEO &&
	         dynamic_cast<class WorldRoom*>(temple->GetActiveRoom()) && WorldRoom::ShowInfluence)
		InfluenceCircle::Draw(0);
	LH3DRender::FinishFrame();
	VillagerNameBlock::DeleteAll();
	LHResetFPU();
	if (CreatureMentalEditor::Instance)
		CreatureMentalEditor::Instance->Draw();
	Creature::DrawLeashInfo();
	Town::DisplayHowImpressed();
	GPlayer::DrawComputerPlayers();
#ifndef VERSION_BW1WCI
	if (script->CountDownTimerEnabled && script->CountDownTimerVisible)
	{
		char  text[256];
		float remaining = script->GetCountDownTimerRemainingTime();
		sprintf(text, "Time: %.1f", remaining);
		unsigned long red = 0;
		unsigned long green = 0;
		if (remaining < 10.0f)
			red = 255;
		else
			green = 255;
		CreatureMentalEditor::DrawTextA(text, 320, 90, 24.0f, red, green, 0);
	}
#endif
	if (ViewMode != GAME_VIEW_MODE_INSIDE_CITADEL && ViewMode != GAME_VIEW_MODE_FALLING_SPELL_VIDEO)
		LH3DAtmos::Render2D();
	LHResetFPU();
}

void GGame::StartTurn()
{
	++data.RealGameTurn;
	if ((GameFlags & GAME_FLAG_PAUSED) == 0)
	{
		++data.GameTurn;
#ifdef VERSION_BW1W130
		++data.PlayedTurns;
		if (LHSystem::GloveActive)
		{
			++data.GlovePlayedTurns;
		}
#endif
	}
	GGlobal::Global.debug.ClearMessages(-1);
	for (LHLinkedNode<CellBox*>* node = GGlobal::Global.debug.CellBoxes.GetStart(); node != NULL;
	     node = GGlobal::Global.debug.CellBoxes.GetStart())
	{
		CellBox* cellBox = node->payload;
		GGlobal::Global.debug.CellBoxes.Remove(cellBox, false);
		::operator delete(cellBox);
	}
	MyInterface()->Dump();
	GGameInfo::Info.Debug();
	if (IsMultiplayerGame())
	{
		help_system->CreatureHelp = false;
	}
}

void GGame::ProcessTurn()
{
	Whale::ProcessAll();
	LH3DAtmos::UpdateGame(GLandAlignement::VisualTime, 0.1f);
	LHPoint wind = LH3DAtmos::GetWind(LH3DAtmos::ambient);
	LH3DTech::g_ambient_wind_direction.x = wind.x;
	LH3DTech::g_ambient_wind_direction.y = 0.0f;
	LH3DTech::g_ambient_wind_direction.z = wind.z;
	LH3DTech::g_ambient_wind_direction.FastNormalize();
	PSysGlobal::GameLoopStart();
	GGameInfo::Info.Process();
	InfluenceRing::ProcessRings();
	GPlayer::ProcessPlayers();
	Dance::ProcessDances();
	GameLists.Process();
	Forest::ProcessForests();
	Living::ProcessLiving();
	FireEffect::ProcessList();
	Ball::ProcessBalls();
	Reaction::ProcessReactions();
	Spell::ProcessSpells();
	GParticleContainer::ProcessParticleContainers();
	FireFly::ProcessAll();
	PhysicsObject::GameTurnUpdate();
	PSysEditorInterface::ProcessGameTurn();
	PSysGlobal::GameLoopEnd();
	script->Process();
	help_system->Process();
	help_profile->Process();
	GLandAlignement::UpdateTime(GGameInfo::Info.VisualTimeScale * 0.1f, 0.1f);
	WeatherThing::ProcessWeatherThings();
	Bookmark::ProcessAll();
	ScriptHighlight::ProcessHighlights();
	GClimate::ProcessAll();
	GBelief::ProcessOncePerTurn();
	MyInterface()->hand.Get()->GameTurnUpdate();
	AddPlayerSparkles();
	MobileObject::AddMobileObjectCheckSum();
	GameThing::ProcessDeadList(0);
	Reward::ProcessList();
	GSpookyVoices::Process();
	GGuidance::HelpSpritesCheckMoonPhase();
	GGuidance::ProcessTownDesireSFX(*MyInterface()->GetStatus());
	GConfirmation::Process();
	Update3DInfluence();
	camera->CheckStackedModesForValidity();
	camera->Validate();
	LHLinkedNode<Fragment*>* node = g_game->GameLists.fragments.head.Get();
	while (node != NULL)
	{
		LHLinkedNode<Fragment*>* next = node->next.Get();
		node->payload->ProcessTimer();
		node = next;
	}
#ifndef VERSION_BW1W100
	MusicMoodController::UpdateOnGameTurn(0.1f, false);
#endif

	if (g_game->help_system != NULL &&
	    (!g_game->help_system->WideScreen || g_game->help_system->WideScreenControl == 0))
	{
#ifdef VERSION_BW1WCI
		if (g_game->GetCamera() != NULL && g_game->GetCamera()->GetCurrentMode()->CanSaveGameInThisMode() &&
		    !g_game->IsMultiplayerGame() && g_game->GameOverStarted == false &&
#else
		if (!g_game->IsMultiplayerGame() && g_game->GameOverStarted == false &&
#endif
		    g_game->data.GameTurn % LOW_MEMORY_CHECK_TURNS == 0 && StartTime != 0 &&
		    MemoryState == GAME_MEMORY_STATE_NORMAL)
		{
			if (timeGetTime() > StartTime + LOW_MEMORY_CHECK_START_DELAY)
			{
#ifdef VERSION_BW1WCI
				bool      fragmented = false;
				int       total = 0;
				FreeList* node = NULL;
				int       largest = 0;
				while (true)
				{
					node = node ? node->Next : Base::ObjectHeap->Head;
					if (!node)
					{
						break;
					}
					if ((int)node->Size > largest)
					{
						largest = node->Size;
					}
					total += node->Size;
				}
				if (largest < LOW_MEMORY_LARGEST_BLOCK_BYTES)
				{
					fragmented = true;
				}
				if (((unsigned int)total < LOW_MEMORY_FREE_BYTES || fragmented) &&
#else
				if ((unsigned int)Base::ObjectHeap->GetFreeMemory() < LOW_MEMORY_FREE_BYTES &&
#endif
				    abs((int)(g_game->InstantSaveTurn - g_game->data.GameTurn)) > INSTANT_SAVE_MINIMUM_TURNS)
				{
					MemoryState = GAME_MEMORY_STATE_SAVE_REQUESTED;
					g_game->InstantSaveTurn = g_game->data.GameTurn;
#ifdef VERSION_BW1WCI
					SetPacket(PACKET_TYPE_INSTANT_SAVE, (uint16_t)SAVE_GAME_ROOM_INSTANT_SAVE_SLOT, (uint16_t)0);
#else
					SetPacket(PACKET_TYPE_INSTANT_SAVE);
#endif
				}
			}
		}
	}
	if (MemoryState == GAME_MEMORY_STATE_RELOAD_REQUESTED && !g_game->IsMultiplayerGame() &&
	    g_game->GameOverStarted == false &&
	    abs((int)(g_game->InstantLoadTurn - g_game->data.GameTurn)) > INSTANT_SAVE_MINIMUM_TURNS)
	{
		MemoryState = GAME_MEMORY_STATE_NORMAL;
		SetPacket(PACKET_TYPE_INSTANT_LOAD);
	}
	if (ScriptRebootRequested)
	{
		GScript::DeleteAllScriptCreatedGameThings();
		GScript::g_scriptDLL->StopAllTasks();
		g_game->script->CleanGameForScriptReboot();
		g_game->script->StartScript("KeepRunningControl");
		TutorialState = TUTORIAL_STATE_NONE;
		GScript::SetInterfaceInteraction(SCRIPT_INTERFACE_LEVEL_NORMAL);
		ScriptRebootRequested = false;
	}
}

void LHPoint::FastNormalize()
{
	float inverseLength = InverseSquareRoot(x * x + y * y + z * z);
	x *= inverseLength;
	y *= inverseLength;
	z *= inverseLength;
}

void GGame::EndTurn()
{
	LHResetFPU();
	SoundMap->Update();
	LHResetFPU();
	SoundMap->Dump();
	LHResetFPU();
	SoundTag::ProcessSoundTags();
	if ((GameFlags & GAME_FLAG_PAUSED) == 0 && data.GameTurn > 5)
	{
		GGlobal::Global.audio->ProcessAudioGameTurn();
	}
	else
	{
		GGlobal::Global.audio->AtmosProcess(0);
	}
	if ((GameFlags & GAME_FLAG_NEEDS_CONTROL_MAP_UPDATE) != 0)
	{
		map.UpdateControlMap();
	}
	if (GGlobal::Global.EditorMode)
	{
		GGlobal::Global.Editor = GGlobal::Global.Editor->ProcessTurn();
		if (GGlobal::Global.Editor == NULL)
		{
			GGlobal::Global.EditorMode = false;
		}
	}
	int count = GLandscape::DrawObjectCount;
	for (int i = 0; i < count; ++i)
	{
		if (GLandscape::DrawObjects[i] != NULL &&
		    (GLandscape::DrawObjects[i]->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) != 0)
		{
			GLandscape::DrawObjects[i] = NULL;
			GLandscape::DrawObjectActive[i] = 0;
		}
	}
	map.CalculateMapInfluenceX();
	GameFlags &= ~0x10u;
	if ((GameFlags & GAME_FLAG_AUTO_SAVE_ENABLED) != 0 && GameOverStarted == false)
	{
		GameOSFile::AutoSave(false);
	}
	network.UpdateDebug();
	if (GameOverStarted == false && g_game->SkirmishGame == false && !g_game->IsMultiplayerGame() &&
	    g_game->MyPlayerHasCitadel == true && &g_game->players[g_game->PlayerIndex] != NULL &&
	    g_game->players[g_game->PlayerIndex].citadel.Get() != NULL &&
	    g_game->players[g_game->PlayerIndex].GetCitadel()->heart.Get() != NULL &&
	    g_game->players[g_game->PlayerIndex].GetCitadel()->GetCitadelHeart()->DestructionStarted != 0)
	{
		GameOverStarted = true;
		g_game->script->StartScript("GameOver");
	}
	uint32_t interval = GameStats::UpdateInterval;
	if ((GameFlags & GAME_FLAG_PAUSED) != 0)
	{
		interval >>= 1;
	}
	if (data.GameTurn % interval == 0)
	{
		GameStats::AddToTotalLinesOfCodeExecuted();
		float frameRate = (float)g_frame_rate_stats;
		if (frameRate > GameStats::MaxFrameRate)
		{
			GameStats::MaxFrameRate = frameRate;
		}
		else if (frameRate < GameStats::MinFrameRate)
		{
			GameStats::MinFrameRate = frameRate;
		}
	}
}

bool32_t GGame::CloseOneTimeOnly()
{
	if (Mail != NULL)
	{
		Mail->CleanUpDriver();
		delete Mail;
		Mail = NULL;
	}
	PlayerSymbol::CloseOnce();
	delete control_map;
	dialog_box_options->Destroy();
	dialog_box_key_binding->Destroy();
	dialog_box_save_message->Destroy();
	IPSpecialDialog::Instance->Destroy();
	delete dialog_box_options;
	delete dialog_box_key_binding;
	delete dialog_box_save_message;
	delete IPSpecialDialog::Instance;
	PSysGlobal::CloseOneTimeOnly();
	GSpookyVoices::Close();
	GConfirmation::Close();
	GGlobal::Global.CloseAudio();
	GameLists.BaseInfos.RemoveAll();
	GameThing::ProcessDeadList(1);
	GInterface::ReleaseStatics();
	fn_0054B180();
	return true;
}

bool32_t GGame::Close()
{
	ClearMap();
	climate = NULL;
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	MultiplayerTimeLimit = GAME_DEFAULT_MULTIPLAYER_TIME_LIMIT;
#endif
	GameThing::ProcessDeadList(1);
	time_t currentTime;
	time(&currentTime);
	PlayerProfile::Profile.timestarted += currentTime - GameStartTime;
	PlayerProfile::WriteBackToRegistry(PlayerProfile::Profile);
	GameThing::ProcessDeadList(1);
	Initialised = false;
	if (script != NULL)
	{
		script->Reset(1);
	}
	GameThing::ProcessDeadList(1);
	delete temple;
	temple = NULL;
	MusicMoodController::Close();
	DeadTree::Close();
	GameThing::ProcessDeadList(1);
	UnfinishInitialisation();
	CarriedObject::Reset();
	help_profile->ToBeDeleted(0);
	help_system->ToBeDeleted(0);
	help_system = NULL;
	help_profile = NULL;
#ifndef VERSION_BW1W100
	CreatureDanceLineInput* lineInput = CreatureDanceLineIn;
	if (lineInput != NULL)
	{
		lineInput->Close();
		lineInput->Analysis.Stop();
		::operator delete(lineInput);
	}
	CreatureDanceLineIn = NULL;
	MusicMoodController::CreatureMusicMoodEnabled = 0;
#endif
	GameThing::ProcessDeadList(1);
	SoundMap->Reset();
	camera->ToBeDeleted(0);
	camera = NULL;
	GameThing::ProcessDeadList(1);
	terrain_map.Clear();
	DanceGroup::NextUntitledNumber = 1;
	GPlayer::UnsetupPlayers();
	for (GPlayer* player = GetNextPlayerAndNeutral(NULL); player != NULL; player = GetNextPlayerAndNeutral(player))
	{
		player->Uninit();
		GameThing::ProcessDeadList(1);
	}
	UninitialiseLiquidParticles();
	GameThing::ProcessDeadList(1);
	landscape.Close();
	GameThing::ProcessDeadList(1);
	AttributeTest::DeleteAttributeArray();
	AttributeTest::DeleteBeliefArray();
	GameThing::ProcessDeadList(1);
	PhysicsObject::DeleteAll();
	while (PowerSpinRunner::First != NULL)
	{
		delete PowerSpinRunner::First;
	}
	for (int i = 0; i < _PLAYER_NAME_COUNT; ++i)
	{
		players[i].SetToZero();
		GAlignment* alignment = players[i].alignment;
		alignment->ChangeThisTurn = 0.0f;
		alignment->Value = 0.0f;
	}
	GameThing::ProcessDeadList(1);
	Base::ObjectHeapStore->Restore();
	return true;
}

void __stdcall water_drop_cb(LHPoint& position, float size, unsigned long colour)
{
	for (uint32_t i = 0; i < GWATER_MAX_CIRCLES; i++)
	{
		if (!GWater::g_circle[i].IsValid())
		{
			GWater::g_circle[i].SetValid(true);
			GWater::g_circle[i].Pos.Set(position);
			GWater::g_circle[i].Growth = size;
			GWater::g_circle[i].Age = 0;
			GWater::g_circle[i].Size = 1.0f;
			GWater::g_circle[i].Aspect = 1.0f;
			GWater::g_circle[i].Frame = GWATER_PLOUF_FRAME;
			GWater::g_circle[i].Angle = 0.0f;
			GWater::g_circle[i].Colour = colour;
			GWater::g_circle[i].AgeSpeed = 1.0f;
			GWater::g_count_activated_circle++;
			return;
		}
	}
}

bool32_t GGame::InitOneTimeOnly()
{
	Report3D("InitOneTimeOnly\n");
#ifdef VERSION_BW1WCI
	LoadingFrameEnabled = LOADING_FRAME_ANIMATED;
#endif
#ifndef VERSION_BW1W100
	settings->ParseConfigFile(NULL);
#endif
	RenderLoadingFrame(true);
	key_buffer.Init(0x80);
	Report3D("LoadTextScript\n");
	RenderLoadingFrame(true);
#ifdef VERSION_BW1W100
	GSetup::LoadTextScripts();
#endif
#ifdef VERSION_BW1WCI
	Report3D("CreatureFileCheckSum\n");
#endif
	RenderLoadingFrame(true);
#ifndef VERSION_BW1W100
	MPFEData::CreatureFileChecksum = GetCreatureFileChecksum();
#endif
	Report3D("LHNetUseProfile\n");
#ifdef VERSION_BW1WCI
	RenderLoadingFrame(true);
#endif
	UserMessageCallback = camera_editor_callback;
	g_water_drop_cb = water_drop_cb;
	LHNetUseProfile(LHNetGetCurrentProfileNameFromRegistry());
	Report3D("ReinitLoadingScreen\n");
	RenderLoadingFrame(true);
	ReinitLoadingScreen();
	Report3D("EditorPhysics::Load\n");
	RenderLoadingFrame(true);
	EditorPhysics::Load();
	LHResetFPU();
	Report3D("GSpookyVoices\n");
	RenderLoadingFrame(true);
	GSpookyVoices::Init();
	Report3D("GConfirmation\n");
	RenderLoadingFrame(true);
	GConfirmation::Init();
	LHResetFPU();
	Report3D("StartupGameInfo\n");
	RenderLoadingFrame(true);
	GGameInfo::Info.CurrentYear = (uint32_t)(int)GGameInfo::Info.GetYear();
	LHResetFPU();
#ifdef VERSION_BW1WCI
	Report3D("SetupUtils\n");
#endif
	RenderLoadingFrame(true);
	GUtils::SetupUtils();
	LHResetFPU();
	RenderLoadingFrame(true);
#ifdef VERSION_BW1WCI
	Report3D("LoadFiles\n");
#endif
	if (LoadFiles() != true)
	{
		return false;
	}
	LHResetFPU();
#ifdef VERSION_BW1WCI
	Report3D("load_variables\n");
	GBalance balance;
	balance.LoadVariables(GameLists.BaseInfos);
#else
	RenderLoadingFrame("Loading variables...");
	Report3D("load_variables\n");
	load_variables();
#endif
	LHResetFPU();
	LHResetFPU();
	RenderLoadingFrame(true);
	Report3D("SetupStatics\n");
	GInterface::SetupStatics();
#ifdef VERSION_BW1WCI
	Report3D("Initialising PSysGlobal...\n");
	RenderLoadingFrame(true);
#else
	RenderLoadingFrame("Initialising PSysGlobal...");
#endif
	PSysGlobal::InitializeOneTimeOnly();
#ifdef VERSION_BW1WCI
	Report3D("...Finished PSysGlobal\n");
	RenderLoadingFrame(true);
#else
	RenderLoadingFrame("...Finished PSysGlobal");
#endif
	dialog_box_options = NEW(4133) DialogBoxOptions;
	dialog_box_options->Init(780, 500, DialogBoxOptions::ControlCallback);
	dialog_box_options->setup_box->KeysPassThrough = true;
	dialog_box_key_binding = NEW(4138) DialogBoxKeyBinding;
	dialog_box_key_binding->Init(780, 500, DialogBoxKeyBinding::ControlCallback);
	dialog_box_save_message = NEW(4142) DialogBoxSaveMessage;
	dialog_box_save_message->Init(500, 250, DialogBoxSaveMessage::ControlCallback);
	IPSpecialDialog::Instance = NEW(4145) IPSpecialDialog;
	IPSpecialDialog::Instance->Init(700, 250, IPSpecialDialog::ControlCallback);
	control_map = NEW(4148) ControlMap;
	control_map->LoadDefaults();
#ifdef VERSION_BW1WCI
	Report3D("Profile Names\n");
	RenderLoadingFrame(true);
#endif
	if (PlayerProfile::GetNumberOfProfiles() != 0 && LHNetGetCurrentProfileNameFromRegistry() != NULL)
	{
		char16_t profile[256];
		PlayerProfile::SetCurrentProfile((char16_t*)LHNetGetCurrentProfileNameFromRegistry());
		PlayerProfile::GetCurrentProfile(profile);
		PlayerProfile::GetProfileByName(profile, PlayerProfile::Profile);
	}
#ifdef VERSION_BW1WCI
	Report3D("Player Symbols!\n");
	RenderLoadingFrame(true);
#endif
	PlayerSymbol::OpenOnce();
	char internetOptions = 0;
	if (ARGS_FORCEINETCONN)
	{
		internetOptions = 1;
	}
	if (ARGS_NOINETCONN)
	{
		internetOptions = 2;
	}
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	MultiplayerTimeLimit = GAME_DEFAULT_MULTIPLAYER_TIME_LIMIT;
#endif
	Report3D("LHCheckForInternetConnection\n");
#ifdef VERSION_BW1WCI
	RenderLoadingFrame(true);
#endif
	InternetAvailable = LHCheckForInternetConnection(internetOptions);
	Report3D("GetNumberOfProfiles\n");
#ifdef VERSION_BW1WCI
	RenderLoadingFrame(true);
#endif
	if (InternetAvailable == true && PlayerProfile::GetNumberOfProfiles() > 0)
	{
		char userPath[256];
		memset(userPath, 0, sizeof(userPath));
		path_creator.UpdateCurrentProfile();
		path_creator.GetCurrentUserPath(userPath);
		if (path_creator.CurrentProfileKey != NULL && path_creator.CurrentProfileKey[0] != '\0')
		{
			Mail = LHLoadInGameEmailSystem(LHSPrintf("%s\\addressbook.lhe", userPath).Text);
		}
		else
		{
			Mail = LHLoadInGameEmailSystem(NULL);
		}
		if (Mail != NULL && !Mail->InitDriver())
		{
			delete Mail;
			Mail = NULL;
		}
	}
	else
	{
		Mail = NULL;
	}
#ifdef VERSION_BW1WCI
	Report3D("SpecialVillager::InitOnStartup\n");
	RenderLoadingFrame(true);
#endif
	SpecialVillager::InitOnStartup();
#ifdef VERSION_BW1WCI
	Report3D("InitNetworkDebugFiles\n");
	RenderLoadingFrame(true);
#endif
	fn_0054B190();
#ifdef VERSION_BW1WCI
	Report3D("GLandBalance::Init\n");
	RenderLoadingFrame(true);
#endif
	GLandBalance::Init();
#ifdef VERSION_BW1WCI
	Report3D("GameHeapStore\n");
	RenderLoadingFrame(true);
#endif
	Base::ObjectHeapStore->Store();
#ifdef VERSION_BW1WCI
	LoadingFrameEnabled = LOADING_FRAME_DISABLED;
#endif
	return true;
}

bool32_t GGame::Init()
{
	InitStaticsValues();
	SavingMap = false;
	try
	{
		InternetAvailable = LHCheckForInternetConnection(CheckInternetConnectionOptions);
	}
	catch (...)
	{
		InternetAvailable = false;
	}
	RenderTime = 0;
	RenderTimeInc = 0;
	Initialising = true;
	LoadingFrameEnabled = 1;
	if (TipVideo == NULL)
	{
		StartTipOfTheDayText();
		MakeTipVideo();
	}
	GameFlags &= ~(GAME_FLAG_SHOW_VILLAGER_NAMES | GAME_FLAG_PAUSED);
	VillagerNamesFade = 0;
	RenderLoadingFrame(true);
	GGlobal::Global.audio->Reset();
	GameOver = false;
	MyPlayerGameOver = false;
	AttributeTest::CreateAttributeArray();
	AttributeTest::CreateBeliefArray();
	remove("physlog.txt");
	InitialiseLiquidParticles();
	DeadTree::Init();
	GGameInfo::Info.MillisecondsPerGameTurn = GAME_MILLISECONDS_PER_TURN;
	data.LocalRandSeed = RAND_SEED;
	data.RandSeed = RAND_SEED;
	SetFPU();
	RenderLoadingFrame("Setting up players...");
	SetupPlayers();
	RenderLoadingFrame("Setting up data tables...");
	SetupDataTables();
	LandNumber = 0;
	help_profile = HelpProfile::Create();
	help_system = HelpSystem::Create();
	temple = NEW(4351) Temple;
	script->Reset(1);
	FootballEnabled = BWCheckFeatureIsEnabled("football") != 0;
	MusicMoodController::CreatureMusicMoodEnabled = BWCheckFeatureIsEnabled("CreatureMusicMood");
	if (BWCheckFeatureIsEnabled("CreatureDanceLineIn") && CreatureDanceLineIn == NULL)
	{
		CreatureDanceLineIn = NEW(4371) CreatureDanceLineInput;
		CreatureDanceLineIn->Open();
		if (!CreatureDanceLineIn->Active)
		{
			delete CreatureDanceLineIn;
			CreatureDanceLineIn = NULL;
		}
	}
	RenderLoadingFrame("Initialising map...");
	if (map.Init(LAND_MAP_SIZE, LAND_MAP_SIZE, 0) == true)
	{
		map.Initialised = true;
		RenderLoadingFrame("Loading map script...");
		PlayerInfluenceMultiplier = 1.0f;
		TownInfluenceMultiplier = 1.0f;
		camera = NEW(4394) GCamera(StartCameraCoords);
		if (StartType == GAME_START_TYPE_AUTOSAVE && !GameOSFile::IsAutoSaveValid())
			StartType = GAME_START_TYPE_NEW_GAME;
		SkirmishGame = false;
		GameOverStarted = false;
		MyPlayerHasCitadel = false;
		switch (StartType)
		{
		case GAME_START_TYPE_NEW_GAME:
		newGame:
			StartType = GAME_START_TYPE_NEW_GAME;
			delete camera;
			camera = NULL;
			setup.LoadMapScript();
			OnNewGame();
			break;
		case GAME_START_TYPE_LOAD_GAME:
			if (!GameOSFile::LoadAllGame(LoadGameFilename))
				goto newGame;
			StartType = GAME_START_TYPE_LOAD_GAME;
			break;
		case GAME_START_TYPE_SKIRMISH: {
			char mapPath[MAX_PATH];
			strcpy(mapPath, WCHAR2CHAR(FrontEnd::SkirmishDialog->MapPath));
			g_game->StartPlaygroundGame(mapPath);
			SkirmishGame = true;
			break;
		}
		case GAME_START_TYPE_AUTOSAVE:
			RenderLoadingFrame(true);
			if (!GameOSFile::AutoLoad())
				goto newGame;
			StartType = GAME_START_TYPE_AUTOSAVE;
			break;
		case GAME_START_TYPE_MULTIPLAYER: {
			char* mapName = NULL;
			GameFlags &= ~GAME_FLAG_ACTIVATE_CREATURE_DESIRES;
			if (network.session->LobbyChannel->GetGameDataLength())
				mapName = (char*)network.session->LobbyChannel->GetGameData();
			if (mapName && strcmp(mapName, "oos") == 0)
			{
				GSetup::CreateMultiplayerCreatures = 0;
				GSetup::LoadMapFeatures("oos.txt");
				GSetup::CreateMultiplayerCreatures = 1;
				g_game->SetUnusedCitadelComputerPlayers();
			}
			else
			{
				ServerLandscapeMap serverMap(NULL);
				char               mapPath[MAX_PATH];
				sprintf(mapPath, ".\\Online Maps\\%s.map", mapName ? mapName : "mpm_2p_1");
				serverMap.LoadMap(mapPath);
				serverMap.SaveLND(".");
				serverMap.SaveMAP(".");
				GSetup::CreateMultiplayerCreatures = 0;
				GSetup::MPDebugLoadState = 0;
				if (LHOSFile::Exists(".\\Scripts\\MPDebug.txt") == LH_FILE_RESULT_OK)
					GSetup::MPDebugLoadState = 1;
				if (!GSetup::MPDebugLoadState)
					GSetup::LoadMapFeatures(serverMap.GetMAPFilename("."));
				else
				{
					LHSys.script.Load(".\\Scripts\\MPDebug.txt", GSetup::MapCommands, GSetup::MapCommandProcess, NULL);
					if (GSetup::MPDebugLoadState == 1)
						GSetup::LoadMapFeatures(serverMap.GetMAPFilename("."));
					GSetup::MPDebugLoadState = 0;
				}
				_unlink(serverMap.GetMAPFilename("."));
				_unlink(serverMap.GetLNDFilename("."));
				GSetup::CreateMultiplayerCreatures = 1;
				g_game->SetUnusedCitadelComputerPlayers();
			}
			_unlink("oos.txt");
			_unlink("oos.lnd");
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
			MultiplayerTimeLimit *= GAME_TURNS_PER_MINUTE;
			for (GPlayer* player = GetNextActivePlayer(NULL); player; player = GetNextActivePlayer(player))
			{
				for (int i = 0; i < WC_LAST; ++i)
				{
					if (MPFEData::Data.ActiveDialog->ConditionEnabled[i])
						player->Conditions.insert(std::make_pair(i, MPFEData::Data.Conditions[i]));
				}
			}
#endif
			break;
		}
		}
		if (g_game->StartType == GAME_START_TYPE_SKIRMISH || g_game->StartType == GAME_START_TYPE_NEW_GAME ||
		    g_game->StartType == GAME_START_TYPE_MULTIPLAYER)
		{
			delete camera;
			camera = NULL;
			Citadel* citadel = players[PlayerIndex].citadel.Get();
			if ((StartCameraCoords.IsZero() || g_game->StartType == GAME_START_TYPE_MULTIPLAYER) && citadel)
			{
				camera = NEW(4556) GCamera(citadel->Pos);
				CameraMode* currentMode = camera->ModeCurrentIndex < 0 ? NULL : camera->modes[camera->ModeCurrentIndex];
				CameraModeNew3* mode = dynamic_cast<CameraModeNew3*>(currentMode);
				if (mode)
				{
					LHPoint point;
					GLandscape::ConvertMapCoordToLandscapePoint(citadel->Pos, point);
					mode->ZoomToCitadel(point.x, point.z, CameraModeNew3::CitadelDistance, CameraModeNew3::CitadelPitch,
					                    0);
				}
			}
			else
				camera = NEW(4567) GCamera(StartCameraCoords);
		}
	}
	else
	{
		LoadingFrameEnabled = 0;
		Initialising = false;
		return false;
	}
	map.UpdateControlMap();
	CreatureGlobalExplorationMap::GlobalMap.PrecalculateMap();
	terrain_map.Init();
	field_0x205ba0 = 1;
	GSoundMap* soundMap = SoundMap;
	soundMap->CalculateRadiusPointAndDistance();
	soundMap->UpdateFromMap(MapCoords(soundMap->GetReceiverPos()));
	map.CalculateMapInfluence();
	field_0x205a2c = 0;
	ViewMode = GAME_VIEW_MODE_WORLD;
	RenderLoadingFrame(true);
	CarriedObject::Init();
	BMan_Zero();
	GameTimeMilliseconds = 0;
	field_0x2502bc = 0;
	field_0x205e78 = 0;
	FinishInitialisation();
	MeshIntersect::InitialiseMeshIntersect();
	Initialised = true;
	field_0x205d60 = 0;
	RenderLoadingFrame(true);
	PlayerSymbol::CreateFinalTextureSymbols();
	RenderLoadingFrame(true);
	ReadRegistrySettings();
	RenderLoadingFrame(true);
	GSpookyVoices::GetPlayerName();
	time(&GameStartTime);
	if ((SkirmishGame || IsMultiplayerGame()) && MyPlayer()->citadel.Get())
	{
		GInterfaceStatus* leader = players[PlayerIndex].GetLeaderInterfaceStatus();
		if (MyInterfaceStatus() == leader)
		{
			SetPacket(PACKET_TYPE_LOAD_MY_CREATURE, (short)MyPlayer()->GetCitadel()->GetCreatureHomePos().MapX(),
			          (short)MyPlayer()->GetCitadel()->GetCreatureHomePos().MapZ(), -1L);
		}
	}
	FlushPacketBuffer();
	RenderLoadingFrame(true);
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	wcscpy(FrontEnd::MultiplayerTab->label, L"");
#endif
	if (g_game->IsMultiplayerGame())
	{
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
		swprintf(FrontEnd::MultiplayerTab->label, L"%s",
		         HelpTextDataBase::MultiplayerTextDatabase.GetHelpText(HELP_TEXT_MULTIPLAYER_MAIN_TAB));
#endif
		if (MPFEConnectionStatus::Status.IsInternetLobby())
			Lobby = GAME_LOBBY_INTERNET;
		else
			Lobby = GAME_LOBBY_LAN;
		for (GPlayer* player = GetNextPlayer(NULL); player; player = GetNextPlayer(player))
		{
			float alignment = 0.0f;
			if (player->StartGameData)
				alignment = player->StartGameData->Alignment;
			player->alignment->CrudeSet(alignment);
			player->game_stats->Init(*player);
		}
	}
	else
	{
		players[PlayerIndex].LoadPlayerAlignment();
		players[PlayerIndex].game_stats->Init(players[PlayerIndex]);
		Lobby = GAME_LOBBY_NONE;
	}
	RenderLoadingFrame(true);
	LHInetWeather::Weather.InitForGame();
	LoadingFrameEnabled = 0;
	Initialising = false;
	return true;
}

bool GGame::Initialising = false;
// BW1W120 00d019c5 BW1M119 019c9604
bool AssertionKeyCapture = false;
// BW1W120 00d019c8 BW1M119 019c9600
LH_KEY AssertionKey = KB_NONE;

void GGame::KeyHandler(unsigned short message, LH_KEY key, unsigned short modifier, unsigned short previous_key_state,
                       void* context)
{
	if ((message == WM_KEYDOWN || message == WM_SYSKEYDOWN) && key != KB_NONE)
	{
		if (AssertionKeyCapture)
		{
			AssertionKey = key;
		}
		else if (g_game != NULL && g_game->IsAvailable())
		{
			g_game->key_buffer.AddKeyIfDifferentToPrevious(key, modifier);
		}
	}
}

uint32_t GGame::MouseHandler(void* context, LH_MOUSE_EVENT_TYPE event_type, unsigned long frame,
                             unsigned long time_delta)
{
	if (event_type != LH_MOUSE_EVENT_TYPE_0x4)
	{
		return (event_type & LH_MOUSE_EVENT_TYPE_REDRAW_MASK) == 0 &&
		       ((event_type & LH_MOUSE_EVENT_TYPE_TIMER) == 0 || !LHSys.mouse.AnimType);
	}
	// BW1W120 00d019cc BW1M119 016d440c
	static long MouseMoveTime = 0;
	if ((long)time_delta > 0)
	{
		MouseMoveTime += time_delta;
		if (g_game->MyInterface() != NULL && !g_game->MyInterface()->IsPlayBack(0) &&
		    MouseMoveTime > GAME_MOUSE_PROCESS_POSITION_TIME && g_game != NULL && g_game->IsAvailable())
		{
			MouseMoveTime = 0;
			g_game->Mouse.ProcessPosition();
		}
		return (event_type & LH_MOUSE_EVENT_TYPE_REDRAW_MASK) == 0 &&
		       ((event_type & LH_MOUSE_EVENT_TYPE_TIMER) == 0 || !LHSys.mouse.AnimType);
	}
	return true;
}

void GGame::UnfinishInitialisation()
{
	GGlobal::Global.audio->ReleaseAtmosSoundBanks();
	Windmill::Close();
	LHSys.mouse.DrawCallback = NULL;
	LHSys.mouse.CallbackArg1 = NULL;
	LHSys.keyboard.Callback = NULL;
	LHSys.keyboard.CallbackContext = NULL;
	if (MyInterface() != NULL)
	{
		MyInterface()->MessageBuffers.FreeMsgBuffer();
	}
}

void GGame::FinishInitialisation()
{
	if (MyInterface() != NULL)
	{
		GInterface* playerInterface = MyInterface();
		playerInterface->MessageBuffers.Init(64);
	}
	LHSys.keyboard.Callback = KeyHandler;
	LHSys.keyboard.CallbackContext = NULL;
	LHSys.mouse.DrawCallback = MouseHandler;
	LHSys.mouse.CallbackArg1 = NULL;
	Windmill::Open();
	GGlobal::Global.audio->InitAtmos();
}

void GGame::CreateMeshPack()
{
	LH3DMesh::CreatePack();
}

void LoadAllAnimations()
{
	LH3DAnim::CreatePack();
	LH3DAnim::g_pack->Anims[ANM_P_OUT_OF_PRAY]->Flags &= ~LH3D_ANIM_FLAG_CYCLIC;
	for (int i = 0; i < MAX_COUNT_3D_ANIMS; i++)
	{
		LH3DAnim::GetPackedAnim(i)->SoundType = 0;
	}
	FILE* file = fopen(GAME_SMALL_SOUNDS_PATH, "rt");
	if (file != NULL)
	{
		bool32_t done = false;
		int      hasSoundType;
		fscanf(file, "%d", &hasSoundType);
		while (!done)
		{
			char name[128];
			fscanf(file, "%s", name);
			if (strcmp(name, "END") == 0)
			{
				done = true;
			}
			else
			{
				LH3DAnim* found = NULL;
				int       animIndex = 0;
				int       soundType;
				if (hasSoundType == 0)
				{
					soundType = 0;
				}
				else
				{
					fscanf(file, "%d", &soundType);
				}
				for (; animIndex < MAX_COUNT_3D_ANIMS && found == NULL; animIndex++)
				{
					LH3DAnim* anim = LH3DAnim::GetPackedAnim(animIndex);
					if (strcmp(name, anim->name) == 0)
					{
						found = anim;
						anim->SoundType = soundType;
					}
				}
				bool32_t more = true;
				while (more)
				{
					long frame;
					long sound;
					int  variation;
					fscanf(file, "%d %d %d %d", &frame, &sound, &variation, &more);
					if (found != NULL)
					{
						found->Sounds = NEW(4881) LH3DAnimSound(frame, sound, variation, found->Sounds);
					}
				}
			}
		}
		fclose(file);
	}
}

bool32_t GGame::LoadFiles()
{
	RenderLoadingFrame("loading animations");
	LoadAllAnimations();
	RenderLoadingFrame("loading meshes");
	CreateMeshPack();
	if (!gesture_system_data_list->Load(".\\Data\\Gestures.jty"))
	{
		return false;
	}
	RenderLoadingFrame("loading interface files");
	if (MyInterface()->LoadFiles() != true)
	{
		return false;
	}
	RenderLoadingFrame("initialising shapes");
	data.InitialiseShapes();
	return true;
}

void GGame::SetupPlayers()
{
	LHPlayer* player = NULL;
	if (network.Open(WCHAR2CHAR(player_info.NetworkName), NetworkApplication, NetworkChannel, NetworkPassword) ==
	    LH_ERROR)
	{
		return;
	}
	NeutralPlayerIndex = PLAYER_NAME_NEUTRAL;
	players[NeutralPlayerIndex].Init(PLAYER_TYPE_NEUTRAL, NeutralPlayerIndex,
	                                 HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_74),
	                                 NeutralPlayerIndex);
	NumNetworkPlayers = 0;
	while ((player = network.session->GetNextPlayer(player)) != NULL)
	{
		++NumNetworkPlayers;
		if (!g_game->IsMultiplayerGame())
		{
			player->TeamNumber = player->GetPlayerID() + 1;
			player->TeamMemberNumber = 1;
		}
		if (network.session->IsThisMe(player))
		{
			g_game->MyNetworkPlayerID = (uint8_t)player->GetPlayerID();
			if (player->TeamNumber == 0)
			{
				g_game->PlayerIndex = PLAYER_NAME_PLAYER_SEVEN;
			}
			else
			{
				g_game->PlayerIndex = (uint8_t)(player->TeamNumber - 1);
			}
		}
	}
	player = NULL;
	std::set<LHPlayer*, LHPlayerPointer_less> orderedPlayers;
	while ((player = network.session->GetNextPlayer(player)) != NULL)
	{
		orderedPlayers.insert(player);
	}
	for (std::set<LHPlayer*, LHPlayerPointer_less>::iterator it = orderedPlayers.begin(); it != orderedPlayers.end();
	     it++)
	{
		player = *it;
		if (player->TeamNumber == 0)
		{
			RealPlayerMap[player->GetPlayerID()] = PLAYER_NAME_PLAYER_SEVEN;
			players[PLAYER_NAME_PLAYER_SEVEN].InitReal(player, PLAYER_NAME_PLAYER_SEVEN);
		}
		else
		{
			RealPlayerMap[player->GetPlayerID()] = (uint8_t)(player->TeamNumber - 1);
			players[player->TeamNumber - 1].InitReal(player, (uint8_t)(player->TeamNumber - 1));
		}
	}
	for (unsigned int i = 0; i < PLAYER_NAME_NEUTRAL; ++i)
	{
		char playerName[200];
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
		sprintf(playerName, "Player[%d]", i + 1);
#else
		sprintf(playerName, "Player[%d]", i);
#endif
		if (players[i].GetNextInterfaceStatus(NULL) == NULL)
		{
			players[i].Init(PLAYER_TYPE_0, (uint8_t)i, CHAR2WCHAR(playerName), (uint8_t)i);
		}
	}
}

void GGame::Dump()
{
	for (unsigned int i = 0; i < _PLAYER_NAME_COUNT; ++i)
	{
		GetPlayer(i)->Dump();
	}
	map.Dump();
	GameLists.Dump();
}

#ifndef VERSION_BW1W100
void fn_005507C0() {}
#endif

void GGame::LoopThroughPlayers()
{
	for (GPlayer* player = GetNextPlayer(NULL); player != NULL; player = GetNextPlayer(player))
	{
	}
}

void GGame::Birthday()
{
	for (GPlayer* player = GetNextPlayerAndNeutral(NULL); player != NULL; player = GetNextPlayerAndNeutral(player))
	{
		player->Birthday();
	}
}

int GGame::MyPlayerID(unsigned long user_id)
{
	for (unsigned long i = 0; i < _PLAYER_NAME_COUNT; ++i)
	{
		for (GInterfaceStatus* status = players[i].GetNextInterfaceStatus(NULL); status != NULL;
		     status = players[i].GetNextInterfaceStatus(status))
		{
			if (status->GetInterface()->player != NULL && status->GetInterface()->player->GetUserID() == user_id)
			{
				return status->GetInterface()->player->GetPlayerID();
			}
		}
	}
	return -1;
}

GPlayer* GGame::GetNextPlayer(GPlayer* player)
{
	if (player == NULL)
	{
		player = players;
	}
	else if ((++player)->type == PLAYER_TYPE_NEUTRAL)
	{
		return NULL;
	}
	return player < &players[PLAYER_NAME_NEUTRAL] ? player : NULL;
}

GPlayer* GGame::GetNextActivePlayer(GPlayer* player)
{
	if (player == NULL)
	{
		player = players;
	}
	else if ((++player)->type == PLAYER_TYPE_NEUTRAL)
	{
		return NULL;
	}
	while (player->type == PLAYER_TYPE_0 && player < &players[PLAYER_NAME_NEUTRAL])
	{
		++player;
	}
	return player < &players[PLAYER_NAME_NEUTRAL] ? player : NULL;
}

GPlayer* GGame::GetNextActivePlayerAndNeutral(GPlayer* player)
{
	if (player == NULL)
	{
		player = players;
	}
	else
	{
		++player;
	}
	while (player->type == PLAYER_TYPE_0 && player < &players[PLAYER_NAME_NEUTRAL])
	{
		++player;
	}
	return player < &players[_PLAYER_NAME_COUNT] ? player : NULL;
}

GPlayer* GGame::GetNextPlayerAndNeutral(GPlayer* player)
{
	if (player == NULL)
	{
		player = players;
	}
	else
	{
		++player;
	}
	return player < &players[_PLAYER_NAME_COUNT] ? player : NULL;
}

GPlayer* GGame::GetPlayer(uint32_t player_index)
{
	if (player_index >= _PLAYER_NAME_COUNT)
	{
		return NULL;
	}
	return &players[player_index];
}

GPlayer* GGame::GetPlayerFromReal(unsigned long player_id)
{
	if (player_id >= _PLAYER_NAME_COUNT)
	{
		return NULL;
	}
	return &players[RealPlayerMap[player_id]];
}

GInterface* GGame::GetInterfaceFromReal(unsigned long player_id)
{
	if (player_id >= _PLAYER_NAME_COUNT)
	{
		return NULL;
	}
	return GetPlayerFromReal(player_id)->GetRealInterface(player_id);
}

GPlayer* GGame::GetNextPlayerWithNoCreature()
{
	for (GPlayer* player = GetNextPlayer(NULL); player != NULL; player = GetNextPlayer(player))
	{
		if (player->creature.Get() == NULL)
		{
			return player;
		}
	}
	return NULL;
}

GPlayer* GGame::GetPlayer(PLAYER_NAME player_name)
{
	return &players[player_name];
}

unsigned long GGame::GetNoPlayers() const
{
	unsigned long count = 0;
	for (GPlayer* player = g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = g_game->GetNextActivePlayer(player))
	{
		if (player->type != PLAYER_TYPE_0 && player->player_number < MAX_MULTIPLAYER_PLAYERS)
		{
			count++;
		}
	}
	return count;
}

#ifndef VERSION_BW1W100
void GGame::SetPacket(PACKET_TYPE type, unsigned short cell_x, unsigned short cell_z, unsigned short first_value,
                      unsigned short second_value)
{
	Packet.Type = (uint8_t)type;
	Packet.CellX = cell_x;
	Packet.CellZ = cell_z;
	Packet.FirstShort = first_value;
	Packet.SecondShort = second_value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_CELL_USHORT_USHORT);
}

void GGame::SetPacket(PACKET_TYPE type, short first_value, short second_value, short third_value, short fourth_value)
{
	Packet.Type = (uint8_t)type;
	Packet.ShortX = first_value;
	Packet.ShortZ = second_value;
	Packet.FirstShort = third_value;
	Packet.SecondShort = fourth_value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_SHORT_SHORT_SHORT_SHORT);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned short cell_x, unsigned short cell_z, unsigned short value)
{
	Packet.Type = (uint8_t)type;
	Packet.CellX = cell_x;
	Packet.CellZ = cell_z;
	Packet.FirstShort = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_CELL_USHORT);
}
#endif

void GGame::SetPacket(PACKET_TYPE type, short x, short z, long value)
{
	Packet.Type = (uint8_t)type;
	Packet.ShortX = x;
	Packet.ShortZ = z;
	Packet.LongValue = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_SHORT_SHORT_LONG);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object, unsigned long value)
{
	Packet.Type = (uint8_t)type;
	Packet.SendObjectIndex(object);
	Packet.Value = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_VALUE);
}

void GGame::SetPacket(PACKET_TYPE type, long first_value, long second_value)
{
	Packet.Type = (uint8_t)type;
	Packet.ObjectIndex = first_value;
	Packet.ObjectUniqueId = second_value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_LONG_LONG);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned short first_value, unsigned short second_value)
{
	Packet.Type = (uint8_t)type;
	Packet.FirstShort = first_value;
	Packet.SecondShort = second_value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_USHORT_USHORT);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long value)
{
	Packet.Type = (uint8_t)type;
	Packet.SendObjectIndex(value);
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_VALUE);
}

void GGame::SetPacket(PACKET_TYPE type, const MapCoords& coords)
{
	Packet.Type = (uint8_t)type;
	Packet.Start = coords;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_COORDS);
}

void GGame::SetPacket(PACKET_TYPE type, const MapCoords& coords, unsigned long value)
{
	Packet.Type = (uint8_t)type;
	Packet.Start = coords;
	Packet.Value = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_COORDS_VALUE);
}

void GGame::SetPacket(PACKET_TYPE type, const MapCoords& start, const MapCoords& end)
{
	Packet.Type = (uint8_t)type;
	Packet.Start = start;
	Packet.End = end;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_COORDS_COORDS);
}

void GGame::SetPacket(PACKET_TYPE type, const MapCoords& coords, unsigned short first_value,
                      unsigned short second_value)
{
	Packet.Type = (uint8_t)type;
	Packet.Start = coords;
	Packet.CoordsFirstValue = first_value;
	Packet.CoordsSecondValue = second_value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_COORDS_USHORT_USHORT);
}

void GGame::SetPacket(PACKET_TYPE type)
{
	Packet.Type = (uint8_t)type;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_TYPE_ONLY);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, unsigned long* values)
{
	Packet.Type = (uint8_t)type;
	Packet.SendObjectIndex(object_index);
	Packet.Argument = values[0];
	Packet.Value = values[1];
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_PAIR);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, const MapCoords& coords)
{
	Packet.Type = (uint8_t)type;
	Packet.SendObjectIndex(object_index);
	Packet.Position = coords;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_COORDS);
}

void GGame::SetPacket(PACKET_TYPE type, GestureSystemPacketData* data)
{
	Packet.Type = (uint8_t)type;
	Packet.GestureData = *data;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_GESTURE);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, GestureSystemPacketData* data)
{
	Packet.Type = (uint8_t)type;
	Packet.SendObjectIndex(object_index);
	Packet.GestureData = *data;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_GESTURE);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, LHPoint* first_point, LHPoint* second_point,
                      float value)
{
	Packet.Type = (uint8_t)type;
	Packet.SendObjectIndex(object_index);
	Packet.HandVelocity = *first_point;
	Packet.HandDirection = *second_point;
	Packet.FloatValue = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_POINT_POINT_FLOAT);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, unsigned long first_value,
                      unsigned long second_value, unsigned long third_value)
{
	Packet.Type = (uint8_t)type;
	Packet.SendObjectIndex(object_index);
	Packet.Argument = first_value;
	Packet.Value = second_value;
	Packet.ThirdValue = third_value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_VALUE_VALUE_VALUE);
}

void GGame::SetPacket(PACKET_TYPE type, char* text)
{
	Packet.Type = (uint8_t)type;
	strcpy((char*)Packet.Bytes, text);
	Packet.Length = strlen(text);
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_DATA);
}

void GGame::SetPacketWithData(PACKET_TYPE type, void* data, long size)
{
	Packet.Type = (uint8_t)type;
	memcpy(Packet.Bytes, data, size);
	Packet.Length = (uint8_t)size;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_DATA);
}

void GGame::SetPacket(PACKET_TYPE type, const HandPhysicsInfo& hand_physics)
{
	Packet.Type = (uint8_t)type;
	*(HandPhysicsInfo*)&Packet.ObjectIndex = hand_physics;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_HAND_PHYSICS);
}

void GGame::SetPacketWithData(PACKET_TYPE type, long size, void* data, uint8_t value, uint8_t name_length,
                              uint8_t* name)
{
	Packet.Type = (uint8_t)type;
	Packet.Bytes[0] = value;
	Packet.Bytes[1] = name_length;
	for (uint32_t i = 0; i < name_length; i++)
	{
		Packet.Bytes[2 + i] = name[i];
	}
	*(long*)&Packet.Bytes[2 + name_length] = size;
	memcpy(&Packet.Bytes[6 + name_length], data, size);
	Packet.Length = size + name_length + 6;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_NAMED_DATA);
}

void GGame::SetPacket(PACKET_TYPE type, const MapCoords& coords, LHPoint* first_point, LHPoint* second_point)
{
	Packet.Type = (uint8_t)type;
	Packet.Position = coords;
	Packet.HandVelocity = *first_point;
	Packet.HandDirection = *second_point;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_COORDS_POINT_POINT);
}

void GGame::SetPacket(PACKET_TYPE type, const MapCoords& coords, LHPoint* first_point, LHPoint* second_point,
                      LHPoint* third_point)
{
	Packet.Type = (uint8_t)type;
	Packet.Position = coords;
	Packet.HandVelocity = *first_point;
	Packet.HandDirection = *second_point;
	Packet.HandUp = *third_point;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_COORDS_POINT_POINT_POINT);
}

void GGame::SetPacket(PACKET_TYPE type, const MapCoords& coords, LHPoint* first_point, LHPoint* second_point,
                      LHPoint* third_point, unsigned char sequence)
{
	Packet.Type = (uint8_t)type;
	Packet.Position = coords;
	Packet.HandVelocity = *first_point;
	Packet.HandDirection = *second_point;
	Packet.HandUp = *third_point;
	Packet.Sequence = sequence;
	if (PACKET_COMPRESSED_COORD_RANGE > first_point->x && first_point->x > 0.0f &&
	    PACKET_COMPRESSED_COORD_RANGE > first_point->y && first_point->y > 0.0f &&
	    PACKET_COMPRESSED_COORD_RANGE > first_point->z && first_point->z > 0.0f &&
	    PACKET_COMPRESSED_COORD_RANGE > second_point->x && second_point->x > 0.0f &&
	    PACKET_COMPRESSED_COORD_RANGE > second_point->y && second_point->y > 0.0f &&
	    PACKET_COMPRESSED_COORD_RANGE > second_point->z && second_point->z > 0.0f &&
	    PACKET_COMPRESSED_COORD_RANGE > third_point->x && third_point->x > 0.0f &&
	    PACKET_COMPRESSED_COORD_RANGE > third_point->y && third_point->y > 0.0f &&
	    PACKET_COMPRESSED_COORD_RANGE > third_point->z && third_point->z > 0.0f)
	{
		SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_HAND_STATUS);
	}
	else
	{
		SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_HAND_STATUS_SHORT);
	}
}

void GGame::SetPacket(PACKET_TYPE type, const MapCoords& coords, LHPoint* first_point, LHPoint* second_point,
                      unsigned long first_value, unsigned long second_value)
{
	Packet.Type = (uint8_t)type;
	Packet.Position = coords;
	Packet.HandVelocity = *first_point;
	Packet.HandDirection = *second_point;
	Packet.FirstHandValue = first_value;
	Packet.SecondHandValue = second_value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_COORDS_POINT_POINT_VALUE_VALUE);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, float value)
{
	Packet.Type = (uint8_t)type;
	Packet.SendObjectIndex(object_index);
	Packet.FloatValue = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_FLOAT);
}

void GGame::SetPacket(PACKET_TYPE type, float value)
{
	Packet.Type = (uint8_t)type;
	Packet.FloatValue = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_FLOAT);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, unsigned long player_number, float value)
{
	Packet.Type = (uint8_t)type;
	Packet.SendObjectIndex(object_index);
	Packet.Value = player_number;
	Packet.FloatValue = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_VALUE_FLOAT);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, MusicMoodPacket& packet)
{
	Packet.Type = (uint8_t)type;
	Packet.SendObjectIndex(object_index);
	Packet.Music = packet;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_MUSIC_MOOD);
}

void GGame::SetPacket(PACKET_TYPE type, const MapCoords& coords, LHPoint* point, unsigned char sequence)
{
	Packet.Type = (uint8_t)type;
	Packet.Position = coords;
	Packet.HandVelocity = *point;
	Packet.Sequence = sequence;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_COORDS_POINT_SEQUENCE);
}

void GGame::SetPacket(PACKET_TYPE type, LHPoint* first_point, LHPoint* second_point, unsigned char sequence)
{
	Packet.Type = (uint8_t)type;
	Packet.HandVelocity = *first_point;
	Packet.HandDirection = *second_point;
	Packet.Sequence = sequence;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_POINT_POINT_SEQUENCE);
}

void GGame::SendPacketCompressed(PACKET_TYPE type, SETPACKET_FUNCTION_NUMBER function_number)
{
	PacketBuffer[PacketBufferLength] = (uint8_t)function_number;
	PacketBufferLength++;
	PacketBuffer[PacketBufferLength] = Packet.Type;
	PacketBufferLength++;
	PacketBuffer[0]++;
	for (uint8_t i = 0; SetPacketDataTypes[function_number][i] != PACKET_DATA_TYPE_NONE; i++)
	{
		switch (SetPacketDataTypes[function_number][i])
		{
		case PACKET_DATA_TYPE_OBJECT:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.ObjectIndex, sizeof(Packet.ObjectIndex));
			PacketBufferLength += sizeof(Packet.ObjectIndex);
			if (Packet.ObjectIndex != 0)
			{
				Packet.ObjectUniqueId = Base::GetUniqueId(Packet.ObjectIndex);
				memcpy(&PacketBuffer[PacketBufferLength], &Packet.ObjectUniqueId, sizeof(Packet.ObjectUniqueId));
				PacketBufferLength += sizeof(Packet.ObjectUniqueId);
			}
			break;
		case PACKET_DATA_TYPE_ARGUMENT_VALUE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.Argument, sizeof(Packet.Argument) + sizeof(Packet.Value));
			PacketBufferLength += sizeof(Packet.Argument) + sizeof(Packet.Value);
			break;
		case PACKET_DATA_TYPE_GESTURE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.GestureData, sizeof(Packet.GestureData));
			PacketBufferLength += sizeof(Packet.GestureData);
			break;
		case PACKET_DATA_TYPE_FLOAT:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.FloatValue, sizeof(Packet.FloatValue));
			PacketBufferLength += sizeof(Packet.FloatValue);
			break;
		case PACKET_DATA_TYPE_FIRST_HAND_VALUE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.FirstHandValue, sizeof(Packet.FirstHandValue));
			PacketBufferLength += sizeof(Packet.FirstHandValue);
			break;
		case PACKET_DATA_TYPE_SECOND_HAND_VALUE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.SecondHandValue, sizeof(Packet.SecondHandValue));
			PacketBufferLength += sizeof(Packet.SecondHandValue);
			break;
		case PACKET_DATA_TYPE_PLAYER_NUMBER:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.Value, sizeof(Packet.Value));
			PacketBufferLength += sizeof(Packet.Value);
			break;
		case PACKET_DATA_TYPE_POSITION:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.Position, sizeof(Packet.Position));
			PacketBufferLength += sizeof(Packet.Position);
			break;
		case PACKET_DATA_TYPE_HAND_VELOCITY_XZ:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.HandVelocity.x, sizeof(Packet.HandVelocity.x));
			PacketBufferLength += sizeof(Packet.HandVelocity.x);
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.HandVelocity.z, sizeof(Packet.HandVelocity.z));
			PacketBufferLength += sizeof(Packet.HandVelocity.z);
			break;
		case PACKET_DATA_TYPE_HAND_VELOCITY:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.HandVelocity, sizeof(Packet.HandVelocity));
			PacketBufferLength += sizeof(Packet.HandVelocity);
			break;
		case PACKET_DATA_TYPE_HAND_DIRECTION:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.HandDirection, sizeof(Packet.HandDirection));
			PacketBufferLength += sizeof(Packet.HandDirection);
			break;
		case PACKET_DATA_TYPE_HAND_UP:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.HandUp, sizeof(Packet.HandUp));
			PacketBufferLength += sizeof(Packet.HandUp);
			break;
		case PACKET_DATA_TYPE_SEQUENCE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.Sequence, sizeof(Packet.Sequence));
			PacketBufferLength += sizeof(Packet.Sequence);
			break;
		case PACKET_DATA_TYPE_DATA:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.Length, sizeof(Packet.Length));
			PacketBufferLength += sizeof(Packet.Length);
			memcpy(&PacketBuffer[PacketBufferLength], Packet.Bytes, Packet.Length);
			PacketBufferLength += Packet.Length;
			break;
		case PACKET_DATA_TYPE_OBJECT_POSITION:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.Position, sizeof(Packet.Position));
			PacketBufferLength += sizeof(Packet.Position);
			break;
		case PACKET_DATA_TYPE_FIRST_VALUE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.Argument, sizeof(Packet.Argument));
			PacketBufferLength += sizeof(Packet.Argument);
			break;
		case PACKET_DATA_TYPE_SECOND_VALUE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.Value, sizeof(Packet.Value));
			PacketBufferLength += sizeof(Packet.Value);
			break;
		case PACKET_DATA_TYPE_THIRD_VALUE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.ThirdValue, sizeof(Packet.ThirdValue));
			PacketBufferLength += sizeof(Packet.ThirdValue);
			break;
		case PACKET_DATA_TYPE_MUSIC_MOOD:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.Music, sizeof(Packet.Music));
			PacketBufferLength += sizeof(Packet.Music);
			break;
		case PACKET_DATA_TYPE_HAND_PHYSICS:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.Physics, sizeof(Packet.Physics));
			PacketBufferLength += sizeof(Packet.Physics);
			break;
		case PACKET_DATA_TYPE_SHORT_X:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.ShortX, sizeof(Packet.ShortX));
			PacketBufferLength += sizeof(Packet.ShortX);
			break;
		case PACKET_DATA_TYPE_SHORT_Z:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.ShortZ, sizeof(Packet.ShortZ));
			PacketBufferLength += sizeof(Packet.ShortZ);
			break;
		case PACKET_DATA_TYPE_FIRST_BYTE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.FirstByte, sizeof(Packet.FirstByte));
			PacketBufferLength += sizeof(Packet.FirstByte);
			break;
		case PACKET_DATA_TYPE_SECOND_BYTE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.SecondByte, sizeof(Packet.SecondByte));
			PacketBufferLength += sizeof(Packet.SecondByte);
			break;
		case PACKET_DATA_TYPE_THIRD_BYTE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.ThirdByte, sizeof(Packet.ThirdByte));
			PacketBufferLength += sizeof(Packet.ThirdByte);
			break;
		case PACKET_DATA_TYPE_FIRST_LONG:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.ObjectIndex, sizeof(Packet.ObjectIndex));
			PacketBufferLength += sizeof(Packet.ObjectIndex);
			break;
		case PACKET_DATA_TYPE_SECOND_LONG:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.ObjectUniqueId, sizeof(Packet.ObjectUniqueId));
			PacketBufferLength += sizeof(Packet.ObjectUniqueId);
			break;
		case PACKET_DATA_TYPE_FIRST_SHORT:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.ShortX, sizeof(Packet.ShortX));
			PacketBufferLength += sizeof(Packet.ShortX);
			break;
		case PACKET_DATA_TYPE_SECOND_SHORT:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.ShortZ, sizeof(Packet.ShortZ));
			PacketBufferLength += sizeof(Packet.ShortZ);
			break;
		case PACKET_DATA_TYPE_THIRD_SHORT:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.FirstShort, sizeof(Packet.FirstShort));
			PacketBufferLength += sizeof(Packet.FirstShort);
			break;
		case PACKET_DATA_TYPE_FOURTH_SHORT:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.SecondShort, sizeof(Packet.SecondShort));
			PacketBufferLength += sizeof(Packet.SecondShort);
			break;
		case PACKET_DATA_TYPE_CELL_X:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.CellX, sizeof(Packet.CellX));
			PacketBufferLength += sizeof(Packet.CellX);
			break;
		case PACKET_DATA_TYPE_CELL_Z:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.CellZ, sizeof(Packet.CellZ));
			PacketBufferLength += sizeof(Packet.CellZ);
			break;
		case PACKET_DATA_TYPE_FIRST_USHORT:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.FirstShort, sizeof(Packet.FirstShort));
			PacketBufferLength += sizeof(Packet.FirstShort);
			break;
		case PACKET_DATA_TYPE_SECOND_USHORT:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.SecondShort, sizeof(Packet.SecondShort));
			PacketBufferLength += sizeof(Packet.SecondShort);
			break;
		case PACKET_DATA_TYPE_COORDS_FIRST_USHORT:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.CoordsFirstValue, sizeof(Packet.CoordsFirstValue));
			PacketBufferLength += sizeof(Packet.CoordsFirstValue);
			break;
		case PACKET_DATA_TYPE_COORDS_SECOND_USHORT:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.CoordsSecondValue, sizeof(Packet.CoordsSecondValue));
			PacketBufferLength += sizeof(Packet.CoordsSecondValue);
			break;
		case PACKET_DATA_TYPE_LONG_VALUE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.LongValue, sizeof(Packet.LongValue));
			PacketBufferLength += sizeof(Packet.LongValue);
			break;
		case PACKET_DATA_TYPE_START_COORDS:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.Start, sizeof(Packet.Start));
			PacketBufferLength += sizeof(Packet.Start);
			break;
		case PACKET_DATA_TYPE_COORDS_VALUE:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.Value, sizeof(Packet.Value));
			PacketBufferLength += sizeof(Packet.Value);
			break;
		case PACKET_DATA_TYPE_END_COORDS:
			memcpy(&PacketBuffer[PacketBufferLength], &Packet.End, sizeof(Packet.End));
			PacketBufferLength += sizeof(Packet.End);
			break;
		case PACKET_DATA_TYPE_COMPRESSED_HAND_VELOCITY: {
			uint16_t x = (uint16_t)(Packet.HandVelocity.x * (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE));
			uint16_t y = (uint16_t)(Packet.HandVelocity.y * (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE));
			uint16_t z = (uint16_t)(Packet.HandVelocity.z * (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE));
			memcpy(&PacketBuffer[PacketBufferLength], &x, sizeof(x));
			PacketBufferLength += sizeof(x);
			memcpy(&PacketBuffer[PacketBufferLength], &y, sizeof(y));
			PacketBufferLength += sizeof(y);
			memcpy(&PacketBuffer[PacketBufferLength], &z, sizeof(z));
			PacketBufferLength += sizeof(z);
			break;
		}
		case PACKET_DATA_TYPE_COMPRESSED_HAND_DIRECTION: {
			uint16_t x = (uint16_t)(Packet.HandDirection.x * (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE));
			uint16_t y = (uint16_t)(Packet.HandDirection.y * (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE));
			uint16_t z = (uint16_t)(Packet.HandDirection.z * (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE));
			memcpy(&PacketBuffer[PacketBufferLength], &x, sizeof(x));
			PacketBufferLength += sizeof(x);
			memcpy(&PacketBuffer[PacketBufferLength], &y, sizeof(y));
			PacketBufferLength += sizeof(y);
			memcpy(&PacketBuffer[PacketBufferLength], &z, sizeof(z));
			PacketBufferLength += sizeof(z);
			break;
		}
		case PACKET_DATA_TYPE_COMPRESSED_HAND_UP: {
			uint16_t x = (uint16_t)(Packet.HandUp.x * (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE));
			uint16_t y = (uint16_t)(Packet.HandUp.y * (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE));
			uint16_t z = (uint16_t)(Packet.HandUp.z * (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE));
			memcpy(&PacketBuffer[PacketBufferLength], &x, sizeof(x));
			PacketBufferLength += sizeof(x);
			memcpy(&PacketBuffer[PacketBufferLength], &y, sizeof(y));
			PacketBufferLength += sizeof(y);
			memcpy(&PacketBuffer[PacketBufferLength], &z, sizeof(z));
			PacketBufferLength += sizeof(z);
			break;
		}
		}
	}
	if (PacketBuffer[0] == PACKET_BUFFER_MAX_PACKETS)
	{
		FlushPacketBuffer();
	}
}

void* GGame::DecompressPacket(GPacket& packet, void* data)
{
	PacketDecompressPosition = 0;
	memset(&packet, 0, sizeof(GPacket));
	uint8_t functionNumber = ((uint8_t*)data)[PacketDecompressPosition];
	PacketDecompressPosition++;
	packet.Type = ((uint8_t*)data)[PacketDecompressPosition];
	PacketDecompressPosition++;
	for (uint8_t i = 0; SetPacketDataTypes[functionNumber][i] != PACKET_DATA_TYPE_NONE; i++)
	{
		switch (SetPacketDataTypes[functionNumber][i])
		{
		case PACKET_DATA_TYPE_OBJECT:
			memcpy(&packet.ObjectIndex, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.ObjectIndex));
			PacketDecompressPosition += sizeof(packet.ObjectIndex);
			if (packet.ObjectIndex != 0)
			{
				memcpy(&packet.ObjectUniqueId, (uint8_t*)data + PacketDecompressPosition,
				       sizeof(packet.ObjectUniqueId));
				PacketDecompressPosition += sizeof(packet.ObjectUniqueId);
			}
			else
			{
				packet.ObjectUniqueId = 0;
			}
			break;
		case PACKET_DATA_TYPE_ARGUMENT_VALUE:
			memcpy(&packet.Argument, (uint8_t*)data + PacketDecompressPosition,
			       sizeof(packet.Argument) + sizeof(packet.Value));
			PacketDecompressPosition += sizeof(packet.Argument) + sizeof(packet.Value);
			break;
		case PACKET_DATA_TYPE_GESTURE:
			memcpy(&packet.GestureData, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.GestureData));
			PacketDecompressPosition += sizeof(packet.GestureData);
			break;
		case PACKET_DATA_TYPE_FLOAT:
			memcpy(&packet.FloatValue, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.FloatValue));
			PacketDecompressPosition += sizeof(packet.FloatValue);
			break;
		case PACKET_DATA_TYPE_FIRST_HAND_VALUE:
			memcpy(&packet.FirstHandValue, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.FirstHandValue));
			PacketDecompressPosition += sizeof(packet.FirstHandValue);
			break;
		case PACKET_DATA_TYPE_SECOND_HAND_VALUE:
			memcpy(&packet.SecondHandValue, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.SecondHandValue));
			PacketDecompressPosition += sizeof(packet.SecondHandValue);
			break;
		case PACKET_DATA_TYPE_PLAYER_NUMBER:
			memcpy(&packet.Value, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.Value));
			PacketDecompressPosition += sizeof(packet.Value);
			break;
		case PACKET_DATA_TYPE_POSITION:
			memcpy(&packet.Position, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.Position));
			PacketDecompressPosition += sizeof(packet.Position);
			break;
		case PACKET_DATA_TYPE_HAND_VELOCITY_XZ:
			packet.HandVelocity.y = 0.0f;
			memcpy(&packet.HandVelocity.x, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.HandVelocity.x));
			PacketDecompressPosition += sizeof(packet.HandVelocity.x);
			memcpy(&packet.HandVelocity.z, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.HandVelocity.z));
			PacketDecompressPosition += sizeof(packet.HandVelocity.z);
			break;
		case PACKET_DATA_TYPE_HAND_VELOCITY:
			memcpy(&packet.HandVelocity, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.HandVelocity));
			PacketDecompressPosition += sizeof(packet.HandVelocity);
			break;
		case PACKET_DATA_TYPE_HAND_DIRECTION:
			memcpy(&packet.HandDirection, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.HandDirection));
			PacketDecompressPosition += sizeof(packet.HandDirection);
			break;
		case PACKET_DATA_TYPE_HAND_UP:
			memcpy(&packet.HandUp, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.HandUp));
			PacketDecompressPosition += sizeof(packet.HandUp);
			break;
		case PACKET_DATA_TYPE_SEQUENCE:
			memcpy(&packet.Sequence, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.Sequence));
			PacketDecompressPosition += sizeof(packet.Sequence);
			break;
		case PACKET_DATA_TYPE_DATA:
			memcpy(&packet.Length, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.Length));
			PacketDecompressPosition += sizeof(packet.Length);
			memcpy(packet.Bytes, (uint8_t*)data + PacketDecompressPosition, packet.Length);
			PacketDecompressPosition += packet.Length;
			break;
		case PACKET_DATA_TYPE_OBJECT_POSITION:
			memcpy(&packet.Position, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.Position));
			PacketDecompressPosition += sizeof(packet.Position);
			break;
		case PACKET_DATA_TYPE_FIRST_VALUE:
			memcpy(&packet.Argument, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.Argument));
			PacketDecompressPosition += sizeof(packet.Argument);
			break;
		case PACKET_DATA_TYPE_SECOND_VALUE:
			memcpy(&packet.Value, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.Value));
			PacketDecompressPosition += sizeof(packet.Value);
			break;
		case PACKET_DATA_TYPE_THIRD_VALUE:
			memcpy(&packet.ThirdValue, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.ThirdValue));
			PacketDecompressPosition += sizeof(packet.ThirdValue);
			break;
		case PACKET_DATA_TYPE_MUSIC_MOOD:
			memcpy(&packet.Music, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.Music));
			PacketDecompressPosition += sizeof(packet.Music);
			break;
		case PACKET_DATA_TYPE_HAND_PHYSICS:
			memcpy(&packet.Physics, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.Physics));
			PacketDecompressPosition += sizeof(packet.Physics);
			break;
		case PACKET_DATA_TYPE_SHORT_X:
			memcpy(&packet.ShortX, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.ShortX));
			PacketDecompressPosition += sizeof(packet.ShortX);
			break;
		case PACKET_DATA_TYPE_SHORT_Z:
			memcpy(&packet.ShortZ, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.ShortZ));
			PacketDecompressPosition += sizeof(packet.ShortZ);
			break;
		case PACKET_DATA_TYPE_FIRST_BYTE:
			memcpy(&packet.FirstByte, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.FirstByte));
			PacketDecompressPosition += sizeof(packet.FirstByte);
			break;
		case PACKET_DATA_TYPE_SECOND_BYTE:
			memcpy(&packet.SecondByte, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.SecondByte));
			PacketDecompressPosition += sizeof(packet.SecondByte);
			break;
		case PACKET_DATA_TYPE_THIRD_BYTE:
			memcpy(&packet.ThirdByte, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.ThirdByte));
			PacketDecompressPosition += sizeof(packet.ThirdByte);
			break;
		case PACKET_DATA_TYPE_FIRST_LONG:
			memcpy(&packet.ObjectIndex, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.ObjectIndex));
			PacketDecompressPosition += sizeof(packet.ObjectIndex);
			break;
		case PACKET_DATA_TYPE_SECOND_LONG:
			memcpy(&packet.ObjectUniqueId, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.ObjectUniqueId));
			PacketDecompressPosition += sizeof(packet.ObjectUniqueId);
			break;
		case PACKET_DATA_TYPE_FIRST_SHORT:
			memcpy(&packet.ShortX, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.ShortX));
			PacketDecompressPosition += sizeof(packet.ShortX);
			break;
		case PACKET_DATA_TYPE_SECOND_SHORT:
			memcpy(&packet.ShortZ, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.ShortZ));
			PacketDecompressPosition += sizeof(packet.ShortZ);
			break;
		case PACKET_DATA_TYPE_THIRD_SHORT:
			memcpy(&packet.FirstShort, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.FirstShort));
			PacketDecompressPosition += sizeof(packet.FirstShort);
			break;
		case PACKET_DATA_TYPE_FOURTH_SHORT:
			memcpy(&packet.SecondShort, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.SecondShort));
			PacketDecompressPosition += sizeof(packet.SecondShort);
			break;
		case PACKET_DATA_TYPE_CELL_X:
			memcpy(&packet.CellX, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.CellX));
			PacketDecompressPosition += sizeof(packet.CellX);
			break;
		case PACKET_DATA_TYPE_CELL_Z:
			memcpy(&packet.CellZ, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.CellZ));
			PacketDecompressPosition += sizeof(packet.CellZ);
			break;
		case PACKET_DATA_TYPE_FIRST_USHORT:
			memcpy(&packet.FirstShort, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.FirstShort));
			PacketDecompressPosition += sizeof(packet.FirstShort);
			break;
		case PACKET_DATA_TYPE_SECOND_USHORT:
			memcpy(&packet.SecondShort, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.SecondShort));
			PacketDecompressPosition += sizeof(packet.SecondShort);
			break;
		case PACKET_DATA_TYPE_COORDS_FIRST_USHORT:
			memcpy(&packet.CoordsFirstValue, (uint8_t*)data + PacketDecompressPosition,
			       sizeof(packet.CoordsFirstValue));
			PacketDecompressPosition += sizeof(packet.CoordsFirstValue);
			break;
		case PACKET_DATA_TYPE_COORDS_SECOND_USHORT:
			memcpy(&packet.CoordsSecondValue, (uint8_t*)data + PacketDecompressPosition,
			       sizeof(packet.CoordsSecondValue));
			PacketDecompressPosition += sizeof(packet.CoordsSecondValue);
			break;
		case PACKET_DATA_TYPE_LONG_VALUE:
			memcpy(&packet.LongValue, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.LongValue));
			PacketDecompressPosition += sizeof(packet.LongValue);
			break;
		case PACKET_DATA_TYPE_START_COORDS:
			memcpy(&packet.Start, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.Start));
			PacketDecompressPosition += sizeof(packet.Start);
			break;
		case PACKET_DATA_TYPE_COORDS_VALUE:
			memcpy(&packet.Value, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.Value));
			PacketDecompressPosition += sizeof(packet.Value);
			break;
		case PACKET_DATA_TYPE_END_COORDS:
			memcpy(&packet.End, (uint8_t*)data + PacketDecompressPosition, sizeof(packet.End));
			PacketDecompressPosition += sizeof(packet.End);
			break;
		case PACKET_DATA_TYPE_COMPRESSED_HAND_VELOCITY: {
			uint16_t x;
			uint16_t y;
			uint16_t z;
			memcpy(&x, (uint8_t*)data + PacketDecompressPosition, sizeof(x));
			PacketDecompressPosition += sizeof(x);
			memcpy(&y, (uint8_t*)data + PacketDecompressPosition, sizeof(y));
			PacketDecompressPosition += sizeof(y);
			memcpy(&z, (uint8_t*)data + PacketDecompressPosition, sizeof(z));
			PacketDecompressPosition += sizeof(z);
			packet.HandVelocity.x = x / (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE);
			packet.HandVelocity.y = y / (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE);
			packet.HandVelocity.z = z / (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE);
			break;
		}
		case PACKET_DATA_TYPE_COMPRESSED_HAND_DIRECTION: {
			uint16_t x;
			uint16_t y;
			uint16_t z;
			memcpy(&x, (uint8_t*)data + PacketDecompressPosition, sizeof(x));
			PacketDecompressPosition += sizeof(x);
			memcpy(&y, (uint8_t*)data + PacketDecompressPosition, sizeof(y));
			PacketDecompressPosition += sizeof(y);
			memcpy(&z, (uint8_t*)data + PacketDecompressPosition, sizeof(z));
			PacketDecompressPosition += sizeof(z);
			packet.HandDirection.x = x / (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE);
			packet.HandDirection.y = y / (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE);
			packet.HandDirection.z = z / (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE);
			break;
		}
		case PACKET_DATA_TYPE_COMPRESSED_HAND_UP: {
			uint16_t x;
			uint16_t y;
			uint16_t z;
			memcpy(&x, (uint8_t*)data + PacketDecompressPosition, sizeof(x));
			PacketDecompressPosition += sizeof(x);
			memcpy(&y, (uint8_t*)data + PacketDecompressPosition, sizeof(y));
			PacketDecompressPosition += sizeof(y);
			memcpy(&z, (uint8_t*)data + PacketDecompressPosition, sizeof(z));
			PacketDecompressPosition += sizeof(z);
			packet.HandUp.x = x / (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE);
			packet.HandUp.y = y / (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE);
			packet.HandUp.z = z / (USHRT_MAX / PACKET_COMPRESSED_COORD_RANGE);
			break;
		}
		}
	}
	return (uint8_t*)data + PacketDecompressPosition;
}

void GGame::FlushPacketBuffer()
{
	if (PacketBuffer[0] != 0)
	{
		network.SendPacket((GPacket*)PacketBuffer, PacketBufferLength);
		PacketBufferLength = 1;
		PacketBuffer[0] = 0;
	}
}

GTribeInfo* GGame::GetTribe(TRIBE_TYPE type)
{
	return &GTribeInfo::GetInfo()[type];
}

void GGame::AddPlayerSparkles()
{
	if (g_game->ViewMode != GAME_VIEW_MODE_WORLD)
		return;
#ifdef VERSION_BW1WCI
	INTERFACE_ACTION_STATE state = g_game->MyInterface()->ActionState;
	if (state == INTERFACE_ACTION_STATE_FIGHTING || state == INTERFACE_ACTION_STATE_FIGHT_APPLY ||
	    state == INTERFACE_ACTION_STATE_FIGHT_SELECT)
		return;
#else
	if (MyInterface()->ActionState == INTERFACE_ACTION_STATE_FIGHTING)
		return;
#endif
	for (GPlayer* player = GetNextPlayer(NULL); player != NULL; player = GetNextPlayer(player))
	{
		if (player->type == PLAYER_TYPE_0)
			continue;
		if (player->type == PLAYER_TYPE_COMPUTER && !player->ComputerPlayer->Active)
			continue;
		for (GInterfaceStatus* status = player->GetNextInterfaceStatus(NULL); status != NULL;
		     status = player->GetNextInterfaceStatus(status))
		{
			if (status == MyInterface()->status)
				continue;
			if (player->type == PLAYER_TYPE_HUMAN && status->GetInterface()->player == NULL)
#ifdef VERSION_BW1W100
				return;
#else
				continue;
#endif
			LHPoint  pos = status->GetCameraPos();
			LHPoint  velocity(0.0f, 0.0f, 0.0f);
			uint32_t colour = player->GetPlayer3DColor().GetColor() & LH3D_COLOR_RGB_MASK;
			colour = LH3D_SCALE_COLOR(colour, 0x80);
			uint32_t sparkleColour;
			switch (GRand::LocalRand(7))
			{
			case 3:
				sparkleColour = LH3D_SCALE_COLOR(colour, 0xc0);
				break;
			case 0:
				sparkleColour = LH3D_BLEND_COLOR(0xff9090, colour, 0x80);
				break;
			case 1:
				sparkleColour = LH3D_BLEND_COLOR(0xffff90, colour, 0x80);
				break;
			case 2:
				sparkleColour = LH3D_BLEND_COLOR(0x90ff90, colour, 0x80);
				break;
			default:
				sparkleColour = colour;
				break;
			}
			if (status->GetInterface()->liquid_particle_group != NULL)
				status->GetInterface()->liquid_particle_group->AddLiquidParticle(
					pos, velocity, sparkleColour + 0x80000000, 10.0f, GRand::LocalRand(2) ? 1 : 2);
			if (status->GetInterface()->liquid_particle_group != NULL)
				status->GetInterface()->liquid_particle_group->SetPoint(pos);
		}
	}
}

void GGame::RemoveAllPlayerSparkles()
{
	for (GPlayer* player = GetNextPlayer(NULL); player != NULL; player = GetNextPlayer(player))
	{
		if (player->type == PLAYER_TYPE_0)
			continue;
		for (GInterfaceStatus* status = player->GetNextInterfaceStatus(NULL); status != NULL;
		     status = player->GetNextInterfaceStatus(status))
		{
			if (status != MyInterface()->status && status->GetInterface()->liquid_particle_group != NULL)
				status->GetInterface()->liquid_particle_group->NumParticles = 0;
		}
	}
}

void GGame::ToggleMapEditor() {}

void GGame::ToggleHelpEditor() {}

#ifndef VERSION_BW1W100
void fn_00552AA0() {}

void fn_00552AB0() {}
#endif

void GGame::LoadMyCreatureIntoNewMap(unsigned long x, unsigned long z)
{
	if (players[PlayerIndex].creature.Get() == NULL)
	{
		char      name[256];
		LHPlayer* player = players[PlayerIndex].GetLeaderInterfaceStatus()->GetInterface()->player;
		strcpy(name, player != NULL ? player->UserFilename : "Dummy");
#ifdef VERSION_BW1WCI
		Creature* creature =
			Creature::Load(name, MapCoords((unsigned short)x, (unsigned short)z), &players[PlayerIndex], NULL, false);
#else
		Creature* creature =
			Creature::Load(name, MapCoords((unsigned short)x, (unsigned short)z), &players[PlayerIndex], NULL);
#endif
		if (creature != NULL)
		{
			creature->SetFizz(1.0f, 0.0f, false);
			creature->SetFizz(0.0f, 3.0f, false);
		}
	}
}

void GGame::ClearMap()
{
	LHResetFPU();
	g_game->GameFlags |= GAME_FLAG_CLEARING_MAP;
	GameFlags &= ~(GAME_FLAG_SHOW_VILLAGER_NAMES | GAME_FLAG_SHOW_VILLAGER_INFO);
	GameOverStarted = false;
	MyPlayerHasCitadel = false;
	SuperVillager* superVillager = SuperVillager::g_first;
	while (superVillager != NULL)
	{
		SuperVillager* current = superVillager;
		superVillager = superVillager->Next;
		current->Release();
	}
	SuperVillager::g_first = NULL;
	g_game->GetCamera()->ClearCameraStack();
	MPFEData::Data.Reset();
	InfluenceCircle::Reset();
	LH3DMapCoords& startCoords = (LH3DMapCoords&)StartCameraCoords;
	startCoords.x = 0;
	startCoords.z = 0;
	startCoords.altitude = 0.0f;
	if (players[PlayerIndex].creature.Get() != NULL && players[PlayerIndex].GetLeaderInterfaceStatus() != NULL &&
	    players[PlayerIndex].creature->RemoteCreature == false)
	{
		char mindPath[256];
		char physiquePath[256];
		sprintf(mindPath, ".\\Scripts\\CreatureMind\\%s",
		        players[PlayerIndex].GetLeaderInterfaceStatus()->GetInterface()->player->UserFilename);
		players[PlayerIndex].creature->mind->SaveMind(mindPath);
		sprintf(physiquePath, ".\\Scripts\\CreatureMind\\Physique%s",
		        players[PlayerIndex].GetLeaderInterfaceStatus()->GetInterface()->player->UserFilename);
		players[PlayerIndex].creature->Save3D(physiquePath);
#ifdef VERSION_BW1WCI
		if (players[PlayerIndex].creature->ConfinedCreatures.count > 0)
		{
			Creature* tyke = players[PlayerIndex].creature->ConfinedCreatures.GetHead();
			if (tyke != NULL)
			{
				sprintf(mindPath, ".\\Scripts\\CreatureMind\\T%s",
				        players[PlayerIndex].GetLeaderInterfaceStatus()->GetInterface()->player->UserFilename);
				tyke->mind->SaveMind(mindPath);
			}
		}
#endif
	}
	CameraExclusion::RemoveAll();
	CameraExclusion::ResetExclusionFile(CAMERA_EXCLUSION_ID_DEFAULT);
	ResetCameraModeNew3();
	PhysicsObject::DeleteAll();
	GInterface& playerInterface = *g_game->MyInterface();
	playerInterface.hand.Get()->OnClearMap();
	GGlobal::Global.audio->ReleaseAllThingMusicInfo();
	GGlobal::Global.audio->Reset();
	g_game->script->ValidateScriptVariables();
	GGlobal::Global.audio->Reset();
	GameLists.ClearMap();
	if (g_game->temple != NULL)
	{
		ChallengeRoom::ChallengeClear();
	}
	for (int i = 0; i < _PLAYER_NAME_COUNT; ++i)
	{
		players[i].OnEndOfClearMap();
	}
	Bookmark::ClearAll();
	ScriptHighlight::OnClearMap();
	FireFly::OnClearMap();
	PSysGlobal::OnClearMap();
	g_game->script->ValidateScriptVariables();
	g_game->MyInterface()->Validate();
	GLandscape::DrawListRebuildCount = 1;
	GBaseOnly::ReleaseAll();
	Dance* dance = g_game->GameLists.dances.head;
	while (dance != NULL)
	{
		Dance* next = dance->next;
		dance->ToBeDeleted(0);
		dance = next;
	}
	GameThing::ProcessDeadList(1);
	ResetState();
	GameStats::ClearAll();
	CameraHelp::EnabledFeatures = 0x1bf;
	CameraHelp::AutoPitchHeight = 75.0f;
	CameraHelp::AutoPitch = 0.5235988f;
	HelpProfile::AccumulatedTime = 0;
	for (int j = 0; j < GLandscape::DrawObjectCount; ++j)
	{
		GLandscape::DrawObjects[j] = NULL;
	}
	GLandscape::DrawObjectCount = 0;
	GLandscape::DrawListRebuildCount = 1;
	ResetBlockersForClearMap();
	climate = NULL;
	SoundMap->Reset();
	terrain_map.Clear();
	PhysicsObject::DeleteAll();
	while (PowerSpinRunner::First != NULL)
	{
		delete PowerSpinRunner::First;
	}
	GameThing::ProcessDeadList(1);
	Forest::OnClearMap();
	Creature::OnClearMap();
	GSpecialVillagerInfo::OnClearMap();
	g_game->GameFlags &= ~GAME_FLAG_CLEARING_MAP;
	GLandBalance::Init();
	InitStaticsValues();
	GameBlock::Clean();
	ClearAllStuff();
	LHResetFPU();
}

void GGame::LoadMap(char* map_path)
{
	if (map_path != NULL)
	{
		g_game->ClearMap();
		LH3DLandscape::Release();
		LH3DIsland::Release();
		g_game->data.InteractDesire = 0.0f;
		GSetup::LoadMapFeatures(map_path);
		Town::AsssignTownFeature();
	}
}

bool32_t GGame::IsMultiplayerGame() const
{
	if (network.session == NULL)
	{
		return false;
	}
	return !network.session->IsSinglePlayer();
}

Town* GGame::FindTownWithID(unsigned long id)
{
	for (GPlayer* player = GetNextPlayerAndNeutral(NULL); player != NULL; player = GetNextPlayerAndNeutral(player))
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			if (town->ID == id)
			{
				return town;
			}
		}
	}
	return NULL;
}

Town* GGame::FindClosestTown(const MapCoords& coords)
{
	Town* closest = NULL;
	float closestDistance;
	for (LHLinkedNode<Town*>* node = g_game->GameLists.TownList.head.Get(); node != NULL; node = node->next.Get())
	{
		Town* town = node->payload;
		if (closest == NULL || coords.GetDistance(town->Pos) < closestDistance)
		{
			closest = town;
			closestDistance = coords.GetDistance(town->Pos);
		}
	}
	return closest;
}

GPlayer* GGame::FindPlayerWithName(wchar_t* name)
{
	for (GPlayer* player = GetNextActivePlayer(NULL); player != NULL; player = GetNextActivePlayer(player))
	{
		if (wcscmp(name, player->name) == 0)
			return player;
	}
	return NULL;
}

void GGame::SetGathering(bool32_t gathering)
{
	Gathering = gathering;
}

uint32_t GGame::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char text[200];
	char line[100];

	sprintf(line, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_SET_LAND_NUMBER), LandNumber);
	file.Write(line, strlen(line), NULL);
	if (GLandscape::Filename[0])
	{
		sprintf(line, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_LOAD_LANDSCAPE),
		        SavingMap == true ? "oos.lnd" : GLandscape::Filename);
		file.Write(line, strlen(line), NULL);
	}
	sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_START_CAMERA_POS),
	        StartCameraCoords.ConvertToText(line));
	GSetup::WriteToFile(this, file, text, strlen(text));
	GLandBalance::SaveObject(file, coords);
	if (FlyByFilename != NULL && FlyByFilename[0])
	{
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_FLY_BY_FILE), FlyByFilename);
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_SET_TOWN_INFLUENCE_MULTIPLIER),
	        TownInfluenceMultiplier);
	GSetup::WriteToFile(this, file, text, strlen(text));
	sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_SET_PLAYER_INFLUENCE_MULTIPLIER),
	        PlayerInfluenceMultiplier);
	GSetup::WriteToFile(this, file, text, strlen(text));
	sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_SET_NIGHTTIME),
	        GGameInfo::Info.VisualTimeCycleDuration, GGameInfo::Info.VisualTimeCyclePercentageNight,
	        GGameInfo::Info.VisualTimeCyclePercentageDusk);
	GSetup::WriteToFile(this, file, text, strlen(text));
	return 1;
}

#ifndef VERSION_BW1W100
void GGame::RestartFromGameFile()
{
	uint32_t gathering = g_game->Gathering;
	GSetup::SaveAllMap(LHLobby::GameFile);
	if (g_game->network.session->MGJInProgressFlag)
	{
		g_game->network.session->SavesCompleteForMGJ();
	}
	PSysGlobal::ResetUtilityPSys();
	g_game->map.DeleteAllObjects();
	delete g_game;
	Base::ObjectHeap->SetToZero();
	g_game = NEW(6709) GGame;
	g_game->Gathering = gathering;
	g_game->PendingMapFeaturesFile = LHLobby::GameFile;
}
#endif

void GGame::Draw()
{
	GArena::DrawAll();
	if (!g_game->ShowBeliefValues)
		return;

	float     alignment = players[PlayerIndex].GetAlignmentValue();
	LH3DColor colour(0xca, 0xca, 0x44, 0xca);
	LHRegion  region(0, LHSys.screen.Height() - BELIEF_BAR_HEIGHT, BELIEF_BAR_WIDTH, BELIEF_BAR_HEIGHT);
	if (players[PlayerIndex].AllMagicEnabled || players[PlayerIndex].CheatField930 || players[PlayerIndex].CheatOn)
	{
		if (g_game->data.GetGameTurn() % BELIEF_BAR_FLASH_TURNS >= BELIEF_BAR_FLASH_TURNS / 2)
			colour.Set(0x44, 0xff, 0, 0);
	}
	BackgroundBox::Draw(&region, &colour, false);
	LHRegion marker(region.X1() + (long)(((alignment + 1.0f) * 0.5f) * BELIEF_BAR_WIDTH), region.Y1(),
	                BELIEF_BAR_MARKER_WIDTH, region.Height());
	BackgroundBox::Draw(&marker, &LH3DColor(0, 0, 0, LH3D_COLOR_OPAQUE), false);

	MapCoords pos = g_game->camera->Pos;
	Abode*    abode = GUtils::FindClosestAbode(pos, TRIBE_TYPE_NONE, false, false, true);
	if (abode == NULL)
		return;
	Town* town = abode->GetTown();
	if (town == NULL)
		return;
	if (GUtils::GetDistanceInMetres(pos, abode->Pos) >= BELIEF_BAR_MAX_TOWN_DISTANCE)
		return;
	GPlayer* owner = town->GetPlayer();
	if (owner == NULL)
		return;

	float     townAlignment = players[PlayerIndex].GetAlignmentValue();
	LH3DColor townColour(0xca, 0xca, 0x44, 0xca);
	LHRegion  townRegion(LHSys.screen.Width() - BELIEF_BAR_WIDTH, LHSys.screen.Height() - BELIEF_BAR_HEIGHT,
	                     BELIEF_BAR_WIDTH, BELIEF_BAR_HEIGHT);
	BackgroundBox::Draw(&townRegion, &townColour, false);
	float   needed = town->GetBeliefNeededToConvertTown(owner);
	uint8_t ownerNumber = town->GetPlayer()->GetPlayerNumber();
	if (ownerNumber >= _PLAYER_NAME_COUNT)
		return;
	GPlayer* ownerPlayer = g_game->GetPlayer(ownerNumber);
	float    ratio = min(town->belief.GetBeliefInPlayer(ownerNumber), 2.0f * needed) / (2.0f * needed);
	LHRegion bar(townRegion.X1(), townRegion.Y1(), (long)(ratio * townRegion.Width()), townRegion.Height());
	BackgroundBox::Draw(&bar, &ownerPlayer->GetPlayer3DColor(), false);

	float   bestBelief = 0.0f;
	uint8_t bestPlayer;
	for (uint32_t i = 0; i < _PLAYER_NAME_COUNT; i++)
	{
		if (town->belief.GetBeliefInPlayer(i) > bestBelief && i != ownerNumber)
		{
			bestPlayer = i;
			bestBelief = town->belief.GetBeliefInPlayer(i);
		}
	}
	if (bestBelief > 0.0f)
	{
		GPlayer* bestPlayerPlayer = g_game->GetPlayer(bestPlayer);
		ratio = min(town->belief.GetBeliefInPlayer(bestPlayer), 2.0f * needed) / (2.0f * needed);
		bar.end.x = bar.start.x + (long)(ratio * townRegion.Width());
		BackgroundBox::Draw(&bar, &bestPlayerPlayer->GetPlayer3DColor(), false);
	}
	bar.Set(townRegion.X1() + townRegion.Width() / 2, townRegion.Y1(), BELIEF_BAR_MARKER_WIDTH, townRegion.Height());
	BackgroundBox::Draw(&bar, &LH3DColor(0, 0, 0, LH3D_COLOR_OPAQUE), false);
}

void GGame::SetSpeed(float speed)
{
	network.Speed = speed;
	if (!network.session->IsSinglePlayer())
	{
		network.session->SetIdlePeriod((unsigned long)(100.0f / network.Speed));
	}
	else
	{
		float newSpeed = network.Speed;
		if (timer.SpeedUpFactor != 0.0f)
		{
			unsigned long ticks = GetTickCount() - timer.TickCount;
			timer.ElapsedTime = (int)((float)ticks * timer.SpeedUpFactor + (float)(uint32_t)timer.ElapsedTime);
			timer.TickCount = GetTickCount();
			timer.SpeedUpFactor = newSpeed;
		}
		else
		{
			timer.SpeedUpFactor2 = newSpeed;
		}
		GGlobal::Global.debug.TimeSinceSpeedChange = 0;
	}
}

void GGame::OnNewGame()
{
	char path[MAX_PATH];
	path_creator.CheckAndRecreateSaveGamePaths();
	path_creator.GetCurrentGamePath(path);
	ChallengeRoom::CreateChallengeFiles(path);
	path_creator.GetSaveGamePicturesPath(path);
	SaveGameRoom::CreateSaveGameFiles(path);

	bool started = false;
#ifdef VERSION_BW1WCI
	if (g_game->script != NULL && GScript::ScriptsLoaded && !(g_game->GameFlags & GAME_FLAG_PAUSED))
	{
		if (g_game->LandNumber == GAME_LAND_NUMBER_FIRST)
		{
			if (g_game->script->StartScript("LandControlAll"))
			{
				started = true;
			}
		}
		else if (g_game->LandNumber == GAME_LAND_NUMBER_CREATURE_ISLE)
		{
			if (g_game->script->StartScript("IsleControl"))
			{
				started = true;
			}
		}
	}
#else
	if (g_game->script != NULL && GScript::ScriptsLoaded && g_game->LandNumber == GAME_LAND_NUMBER_FIRST)
	{
		if (g_game->script->StartScript("LandControlAll"))
		{
			started = true;
		}
	}
#endif
#ifndef VERSION_BW1W100
	DoYesNoSkipTutorialRequestersIfNecessary();
#endif
	if (started && !(g_game->GameFlags & GAME_FLAG_PAUSED))
	{
		g_game->script->SetupScreenFadeTo(0, 0, 0, 0);
		Temple::FadeLevel = 0.0f;
		Temple::FadeTarget = 0.0f;
	}
}

void GGame::KickOffFallingSpellVideo()
{
	if (players[PlayerIndex].creature.Get() != NULL)
	{
		EndFallingSpellVideo();
		ViewMode = GAME_VIEW_MODE_FALLING_SPELL_VIDEO;
		FallingSpellVideo = NEW(6877) FallingSpell;
		FallingSpellVideo->Init();
	}
}

void GGame::EndFallingSpellVideo()
{
	if (FallingSpellVideo != NULL)
	{
		ViewMode = GAME_VIEW_MODE_WORLD;
		FallingSpellVideo->Close();
		delete FallingSpellVideo;
		FallingSpellVideo = NULL;
		CancelIntro();
	}
}

void GGame::UpdateFallingSpellVideo()
{
	if (FallingSpellVideo != NULL)
		FallingSpellVideo->Update();
}

void GGame::LeaveInsideCitadel()
{
	if (CurrentRoom != TEMPLE_ROOM_COUNT && g_game != NULL)
		g_game->GameMode = GAME_MODE_QUITTING;
	CurrentRoom = TEMPLE_ROOM_COUNT;
	Citadel* citadel = g_game->players[g_game->PlayerIndex].citadel.Get();
	if (g_game->IsInCitadel())
	{
		if (g_game->MyPlayer()->creature.Get() != NULL &&
		    g_game->players[g_game->PlayerIndex].creature.Get()->GetCreature3D() != NULL)
			g_game->players[g_game->PlayerIndex].creature.Get()->GetCreature3D()->MorphTexture();
		ViewMode = GAME_VIEW_MODE_WORLD;
		temple->CloseEngine();
		if (citadel != NULL)
			citadel->DeleteInsideVillagers();
		if (help_system != NULL)
			help_system->RestoreTextOnTempleExit();
		PauseGame(PausedBeforeCitadel);
		if (!g_game->temple->HelpSuppressed)
			GScript::StopHelpScripts();
		if (Temple::UseExitCamera)
		{
			Temple::UseExitCamera = false;
			GCamera*        camera = g_game->GetCamera();
			CameraModeNew3* mode = dynamic_cast<CameraModeNew3*>(camera->GetCurrentMode());
			camera->CameraOriginZoomer.x.SetPosition(Temple::ExitCameraPos.x);
			camera->CameraOriginZoomer.y.SetPosition(Temple::ExitCameraPos.y);
			camera->CameraOriginZoomer.z.SetPosition(Temple::ExitCameraPos.z);
			camera->CameraHeadingZoomer.x.SetPosition(Temple::ExitCameraFocus.x);
			camera->CameraHeadingZoomer.y.SetPosition(Temple::ExitCameraFocus.y);
			camera->CameraHeadingZoomer.z.SetPosition(Temple::ExitCameraFocus.z);
			if (mode != NULL)
				mode->Reinitialise(false);
			else
				NEW(7019) CameraModeNew3(camera);
		}
		else
		{
			CameraModeNew3* mode = dynamic_cast<CameraModeNew3*>(g_game->GetCamera()->GetCurrentMode());
			if (mode != NULL)
				mode->Reinitialise(true);
		}
	}
	if (g_game->MyInterface() != NULL)
		g_game->MyInterface()->InterfaceActionForceToNormal();
}

void GGame::GoInsideCitadel(unsigned long room, bool32_t force)
{
	Citadel* citadel = NULL;
#ifdef VERSION_BW1WCI
	if (force || (g_game->GetCamera() != NULL && !g_game->GetCamera()->GetCurrentMode()->IsScriptedMode()))
#else
	if (force || !g_game->help_system->IsInScriptWideScreen())
#endif
		citadel = g_game->players[g_game->PlayerIndex].citadel.Get();
	if (citadel == NULL && CurrentRoom == TEMPLE_ROOM_COUNT && !g_game->GameOverStarted)
		return;
	if (!g_game->GameOverStarted && CurrentRoom == TEMPLE_ROOM_COUNT)
	{
		if (g_game->MyPlayer()->citadel.Get() == NULL)
			return;
		if (g_game->MyPlayer()->GetCitadel()->heart.Get() == NULL)
			return;
		if (!g_game->players[g_game->PlayerIndex].citadel.Get()->GetCitadelHeart()->IsBuilt())
			return;
		if (!g_game->temple->GetRoom((TempleRoomsEnum)room)->IsAvailable())
			return;
	}
	if (!g_game->IsInCitadel())
	{
		if (players[PlayerIndex].GetHumanNumberInPlayer() > 0 && MyPlayer()->creature.Get() != NULL)
		{
			Creature*         creature = players[PlayerIndex].creature.Get();
			GInterfaceStatus* status = MyInterfaceStatus();
			if (creature->GetInterfaceStatusLeashOn() == status)
				g_game->SetPacket(PACKET_TYPE_RELEASE_LEASH);
		}
		PausedBeforeCitadel = (g_game->GameFlags & GAME_FLAG_PAUSED) != 0;
		if (!IsMultiplayerGame())
			PauseGame(true);
		if (help_system != NULL)
			help_system->SaveTextOnTempleEntry();
		if (CurrentRoom == TEMPLE_ROOM_COUNT)
		{
			if (citadel != NULL)
				citadel->CreateInsideVillagers();
			ScriptedScreenShot::Shot shot;
			shot.FullScreen = NULL;
			shot.Thumbnail = CITADEL_ENTRY_SCREEN_SHOT_THUMBNAIL;
			shot.Half = 0;
			SaveGameRoom::FindTextureFilenameTemporaryWithPath(shot.PictureTexture);
			SaveGameRoom::FindTextureFilenameTemporaryWithPath(shot.ThumbnailTexture);
			ScriptedScreenShot::Request(&shot, false, NULL, NULL);
		}
		RemoveAllPlayerSparkles();
		ViewMode = GAME_VIEW_MODE_INSIDE_CITADEL;
		g_game->temple->InitEngine((TempleRoomsEnum)room, true, g_game->help_system->IsInScriptWideScreen());
		LHSys.mouse.Buttons &= ~(LH_MOUSE_BUTTON_LEFT_DOWN | LH_MOUSE_BUTTON_RIGHT_DOWN);
	}
	else
	{
		DialogBoxBase::HideAll();
		g_game->temple->GoToRoom((TempleRoomsEnum)room);
	}
}

bool32_t GGame::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		char* revision = "$Revision: 756 $";
		file.WriteArray(revision, strlen(revision) + 1);
		file.WriteIt(GameFlags);
		file.WriteIt(LandNumber);
		for (uint32_t player = 0; player < _PLAYER_NAME_COUNT; ++player)
		{
			file.WritePtr(&players[player]);
		}
#ifdef VERSION_BW1WCI
		file.WriteSafe(map.BlockedCells);
#endif
		file.WriteSafe(data);
		file.WriteIt(PlayerIndex);
		unsigned char creatureFlags = 0;
		Creature*     creature = players[PlayerIndex].creature.Get();
#ifndef VERSION_BW1W100
		script_creature_curse.Init(creature);
#endif
		if (creature)
		{
			creatureFlags = (unsigned char)creature->LeashEnabled[LEASH_TYPE_EVIL] +
			                2 * (unsigned char)creature->LeashEnabled[LEASH_TYPE_ROPE] +
			                4 * (unsigned char)creature->LeashEnabled[LEASH_TYPE_GOOD];
		}
		file.WriteIt(creatureFlags);
		file.WriteIt(NumNetworkPlayers);
		file.WriteIt(field_0x205ba0);
		GameLists.Save(file);
		file.WriteIt(MaxFireFlies);
		file.WriteIt(RenderTime);
		file.WriteIt(RenderTimeInc);
		file.WriteIt(PlayerInfluenceMultiplier);
		file.WriteIt(TownInfluenceMultiplier);
		float visualTime = GGameInfo::Info.GetVisualTime();
		file.WriteIt(visualTime);
		file.WriteIt(GGameInfo::Info.VisualTimeCycleDuration);
		file.WriteIt(GGameInfo::Info.VisualTimeCyclePercentageDusk);
		file.WriteIt(GGameInfo::Info.VisualTimeCyclePercentageNight);
		file.WriteIt(GGameInfo::Info.VisualTimeScale);
		help_system->Save(file);
		help_profile->Save(file);
		script->Save(file);
		file.WriteIt(StartCameraCoords);
		file.WritePtr(camera);
		file.WritePtr(climate);
		CameraExclusion::SaveExclusionFile(file);
		file.WriteIt(CameraHelp::EnabledFeatures);
		file.WriteIt(CameraHelp::AutoPitch);
		file.WriteIt(CameraHelp::AutoPitchHeight);
		file.WriteIt(CreatureRoom::CreatureInTemple);

		SnowCover* temporarySnow = NULL;
		if (SnowCover::g_snowcover == NULL)
		{
			temporarySnow = NEW(7246) SnowCover;
			temporarySnow->Init();
		}
		file.WriteArray(SnowCover::g_snowcover->Depth, ARRAY_SIZE(SnowCover::g_snowcover->Depth));
		file.WriteArray(SnowCover::g_snowcover->BlockMelt, ARRAY_SIZE(SnowCover::g_snowcover->BlockMelt));
		file.WriteIt(SnowCover::g_snowcover->MeltTimer);
		file.WriteIt(SnowCover::g_snowcover->MeltStep);
		if (temporarySnow != NULL)
		{
			temporarySnow->Close();
			delete temporarySnow;
			temporarySnow = NULL;
		}
		file.WriteIt(LH3DAtmos::ambient);
		file.WriteIt(StartType);
		file.WriteIt(ScriptRebootRequested);
		file.WriteIt(SkirmishGame);
		file.WriteIt(GameOverStarted);
		file.WriteIt(MyPlayerHasCitadel);
		file.WriteIt(GameOSFile::LastAutoSaveTurn);
		file.WriteIt(InstantSaveTurn);
		Bookmark::SaveAll(file);
		GLandBalance::SaveAll(file);
		GInterface& playerInterface = *GGame::g_game->MyInterface();
		CHand*      hand = playerInterface.hand.Get();
		if (hand)
		{
			hand->Save(file);
		}
		GGlobal::Global.audio->Save(file);
		file.WriteIt(WorldRoom::RoomsAvailable);
		WorldRoom::SaveButtonConfig(file);
		CreditsRoom::DYKSave(file);
		((class ChallengeRoom*)temple->rooms[2])->ChallengeSave(file);
#ifndef VERSION_BW1W100
		file.WriteIt(script_creature_curse);
#endif
#ifdef VERSION_BW1WCI
		settings->Save(file);
#endif
		return true;
	}
	return false;
}

bool32_t GGame::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		char revision[256];
		file.ReadArray(revision);
		file.ReadIt(GameFlags);
		file.ReadIt(LandNumber);
		for (uint32_t i = 0; i < _PLAYER_NAME_COUNT; ++i)
		{
			GameThing* player;
			file.ReadPtr(&player);
		}
#ifdef VERSION_BW1WCI
		file.ReadSafe(map.BlockedCells);
#endif
		file.ReadSafe(data);
		file.ReadIt(PlayerIndex);
		file.ReadIt(GameOSFile::LoadedCreatureFlags);
		NeutralPlayerIndex = PLAYER_NAME_NEUTRAL;
		file.ReadIt(NumNetworkPlayers);
		file.ReadIt(field_0x205ba0);
		GameLists.Load(file);
		file.ReadIt(MaxFireFlies);
		file.ReadIt(RenderTime);
		file.ReadIt(RenderTimeInc);
		file.ReadIt(PlayerInfluenceMultiplier);
		file.ReadIt(TownInfluenceMultiplier);
		float visualTime;
		file.ReadIt(visualTime);
		GGameInfo::Info.ForceVisualTime(visualTime);
		file.ReadIt(GGameInfo::Info.VisualTimeCycleDuration);
		file.ReadIt(GGameInfo::Info.VisualTimeCyclePercentageDusk);
		file.ReadIt(GGameInfo::Info.VisualTimeCyclePercentageNight);
		file.ReadIt(GGameInfo::Info.VisualTimeScale);
		GGameInfo::Info.SetVisualTimeScale(GGameInfo::Info.VisualTimeScale);
		GGameInfo::Info.SetVisualTimeCycle(GGameInfo::Info.VisualTimeCycleDuration,
		                                   GGameInfo::Info.VisualTimeCyclePercentageNight,
		                                   GGameInfo::Info.VisualTimeCyclePercentageDusk);
		terrain_map.Init();
		GSoundMap* soundMap = SoundMap;
		soundMap->CalculateRadiusPointAndDistance();
		soundMap->UpdateFromMap(MapCoords(soundMap->GetReceiverPos()));
		gesture_system->Reset();
		help_system->Load(file);
		help_profile->Load(file);
		script->Load(file);
		file.ReadIt(StartCameraCoords);
		file.ReadPtr((GameThing**)&camera);
		file.ReadPtr((GameThing**)&climate);
		CameraExclusion::LoadExclusionFile(file);
		file.ReadIt(CameraHelp::EnabledFeatures);
		file.ReadIt(CameraHelp::AutoPitch);
		file.ReadIt(CameraHelp::AutoPitchHeight);
		file.ReadIt(CreatureRoom::CreatureInTemple);
		SnowCover::Reset();
		SnowCover* temporarySnow = NULL;
		if (SnowCover::g_snowcover == NULL)
		{
			temporarySnow = NEW(7424) SnowCover;
			temporarySnow->Init();
		}
		file.ReadArray(SnowCover::g_snowcover->Depth);
		file.ReadArray(SnowCover::g_snowcover->BlockMelt);
		file.ReadIt(SnowCover::g_snowcover->MeltTimer);
		file.ReadIt(SnowCover::g_snowcover->MeltStep);
		if (temporarySnow != NULL)
		{
			temporarySnow->Close();
			delete temporarySnow;
			temporarySnow = NULL;
		}
		file.ReadIt(LH3DAtmos::ambient);
		memset(&LH3DAtmos::ambient, 0, sizeof(LH3DAtmos::ambient));
		file.ReadIt(StartType);
		file.ReadIt(ScriptRebootRequested);
		file.ReadIt(SkirmishGame);
		file.ReadIt(GameOverStarted);
		file.ReadIt(MyPlayerHasCitadel);
		file.ReadIt(GameOSFile::LastAutoSaveTurn);
		GameOSFile::LastAutoSaveTurn = GGame::g_game->data.GetGameTurn();
		InstantLoadTurn = GGame::g_game->data.GetGameTurn();
		file.ReadIt(InstantSaveTurn);
		Bookmark::LoadAll(file);
		GLandBalance::LoadAll(file);
		GInterface& playerInterface = *GGame::g_game->MyInterface();
		CHand*      hand = playerInterface.hand.Get();
		if (hand)
		{
			hand->Load(file);
		}
		GGlobal::Global.audio->Load(file);
		file.ReadIt(WorldRoom::RoomsAvailable);
		WorldRoom::LoadButtonConfig(file);
		CreditsRoom::DYKLoad(file);
		((class ChallengeRoom*)temple->rooms[2])->ChallengeLoad(file);
#ifndef VERSION_BW1W100
		file.ReadIt(script_creature_curse);
#endif
#ifdef VERSION_BW1WCI
		settings->Load(file);
#endif
		return true;
	}
	return false;
}

void GGame::ResolveLoad()
{
	GInterface& playerInterface = *GGame::g_game->MyInterface();
	CHand*      hand = playerInterface.hand.Get();
	if (hand)
	{
		hand->ResolveLoad();
	}
	RenderTimeInc = 0;
	RenderTime = data.GameTurn * GAME_MILLISECONDS_PER_TURN;
	SetGameTimeInc(RenderTimeInc);
	TimeInc = RenderTimeInc;
	TurnFraction = 0.0f;
	GLandBalance::ReInit();
	help_system->ResolveLoad();
}

void GGame::ReadRegistrySettings()
{
	unsigned long autoSave;
	if (LHNetGetCurrentProfileUlong("AUTOSAVE", &autoSave) != LH_OK)
	{
		AutoSaveEnabled = true;
	}
	else
	{
		AutoSaveEnabled = autoSave;
	}
#ifdef VERSION_BW1W130
	unsigned long value;
	if (LHNetGetCurrentProfileUlong("useglove", &value) == LH_OK)
	{
		LHSystem::GloveActive = GloveInstalled ? value : false;
	}
	else if (!GloveInstalled)
	{
		LHSystem::GloveActive = false;
	}
	else
	{
		LHNetSetCurrentProfileUlong("useglove", true);
		LHSystem::GloveActive = true;
	}
	if (LHNetGetCurrentProfileUlong("glove_accel", &value) == LH_OK)
	{
		P5Motion_SetAcceleration(value);
	}
	else
	{
		P5Motion_SetAcceleration(0);
	}
	if (LHNetGetCurrentProfileUlong("glove_sense", &value) == LH_OK)
	{
		P5Bend_SetClickSensorLevel(value);
	}
	else
	{
		P5Bend_SetClickSensorLevel(2);
	}
#endif
}

unsigned long GGame::GetNumberOfPlayersThatHaveLost()
{
	unsigned long count = 0;
	for (GPlayer* player = GetNextActivePlayer(NULL); player != NULL; player = GetNextActivePlayer(player))
	{
		if ((player->type == PLAYER_TYPE_HUMAN || player->type == PLAYER_TYPE_COMPUTER) && player->HasLost &&
		    player->player_number < MAX_MULTIPLAYER_PLAYERS)
		{
			count++;
		}
	}
	return count;
}

GPlayer* GGame::GetWinningPlayer()
{
	if (GetNumberOfPlayersThatHaveLost() == GetNoPlayers() - 1)
	{
		for (GPlayer* player = GetNextActivePlayer(NULL); player != NULL; player = GetNextActivePlayer(player))
		{
			if ((player->type == PLAYER_TYPE_HUMAN || player->type == PLAYER_TYPE_COMPUTER) && !player->HasLost)
			{
				return player;
			}
		}
	}
	return NULL;
}

uint8_t GGame::IsCreaturePresent(CREATURE_BITS creature)
{
	switch (creature)
	{
	case CREATURE_BITS_LEOPARD:
		return SecretCreature::IsCreaturePresent(CREATURE_BITS_LEOPARD);
	case CREATURE_BITS_HORSE:
		return SecretCreature::IsCreaturePresent(CREATURE_BITS_HORSE);
	case CREATURE_BITS_MANDRILL:
		return SecretCreature::IsCreaturePresent(CREATURE_BITS_MANDRILL);
	case CREATURE_BITS_GORILLA:
		return SecretCreature::IsCreaturePresent(CREATURE_BITS_GORILLA);
	case CREATURE_BITS_RHINO:
		return SecretCreature::IsCreaturePresent(CREATURE_BITS_RHINO);
	}
	return false;
}

void GGame::CheckNeedUpdateInfluence(float influence, float last_influence)
{
	if (fabsf(influence - last_influence) > INFLUENCE_CHANGE_THRESHOLD)
	{
		NeedUpdateInfluence = true;
	}
}

void GGame::ForceNeedUpdateInfluence()
{
	NeedUpdateInfluence = true;
}

void GGame::Update3DInfluence()
{
	if (NeedUpdateInfluence && data.GameTurn % INFLUENCE_UPDATE_TURNS == 0)
	{
		InfluenceCircle::Reset();
		GPlayer* player = NULL;
		while ((player = GetNextPlayer(player)) != NULL)
		{
			long     playerNumber = GetRemapedPlayer(player->GetPlayerNumber());
			float    influence;
			Citadel* citadel = player->citadel.Get();
			if (citadel != NULL)
			{
				influence = citadel->GetInfluence();
				if (influence != 0.0f)
				{
					InfluenceCircle::Add(playerNumber, citadel->Pos.GetLHPoint(), influence);
				}
				citadel->LastAddedInfluence = influence;
			}
			for (Town* town = player->towns.head; town != NULL; town = town->next)
			{
				influence = town->influence;
				if (influence != 0.0f)
				{
					InfluenceCircle::Add(playerNumber, town->Pos.GetLHPoint(), influence);
				}
				town->LastAddedInfluence = influence;
			}
		}
		NeedUpdateInfluence = false;
	}
}

LH_KEY GGame::GetKeyFromModifier(uint16_t modifier)
{
	LH_KEY key;
	if (modifier & LH_MOD_SHIFT)
	{
		key = KB_LSHIFT;
	}
	else if (modifier & LH_MOD_CTRL)
	{
		key = KB_LCTRL;
	}
	else if (modifier & LH_MOD_ALT)
	{
		key = KB_LALT;
	}
	else
	{
		key = KB_NONE;
	}
	return key;
}

void GGame::QuitBlack()
{
	GameMode = GAME_MODE_QUITTING;
}

void GGame::QuitGameAndGoIntoNetworkLobby()
{
	GameMode = GAME_MODE_ONLINE;
}

void DoCitadelDraw()
{
	LH3DAtmos::Update3D(LH3DTech::g_delta_time * 0.001f);
	LH3DRender::g_mode_cleaning = LH3D_CLEANING_MODE_NONE;
	LH3DRender::StartFrame();
	LH3DSky::g_b_we_are_inside_citadel = true;
	GLandAlignement::DrawSky();
	LH3DSky::g_b_we_are_inside_citadel = false;
	GGame::g_game->temple->Draw();
	GGame::g_game->temple->Update();
	UpdateLiquidParticles(LH3DTech::g_delta_time / 1000.0f);
	DrawLiquidParticles();
	if (LHSys.keyboard.CurrentKey != KB_NONE)
	{
		int key = LHSys.keyboard.CurrentKey;
		int mod = LHSys.keyboard.ModifierFlags;
		LHSys.keyboard.CurrentKey = KB_NONE;
		if (SetupBox::GetCurrentActiveBox() != NULL)
		{
			SetupBox::GetCurrentActiveBox()->Key(key, mod);
		}
	}
	g_enable_callbacks = true;
	LH3DRender::FinishFrame();
	LHSys.screen.Flip(true);
	LHMouse& mouse = LHSys.mouse;
#ifdef VERSION_BW1W130
	if (LHSystem::GloveActive)
	{
		P5Bend_Process();
		SetupThing::MouseCaptured =
			(mouse.Buttons & (LH_MOUSE_BUTTON_LEFT_DOWN | LH_MOUSE_BUTTON_RIGHT_DOWN | LH_MOUSE_BUTTON_MIDDLE_DOWN)) |
			(nP5ClickEdge[P5_INDEX] == -1) | (nP5ClickEdge[P5_MIDDLE] == -1) | (nP5ClickEdge[P5_THUMB] == -1);
		SetupThing::RightClicked |= nP5ClickEdge[P5_THUMB] == -1;
	}
	else
#endif
	{
		SetupThing::MouseCaptured =
			mouse.Buttons & (LH_MOUSE_BUTTON_LEFT_DOWN | LH_MOUSE_BUTTON_RIGHT_DOWN | LH_MOUSE_BUTTON_MIDDLE_DOWN);
		SetupThing::RightClicked |= mouse.Buttons & LH_MOUSE_BUTTON_RIGHT_DOWN;
	}
	SetupThing::DoubleClicked |=
		mouse.ButtonPressed & (LH_MOUSE_BUTTON_LEFT_DOUBLE_CLICK | LH_MOUSE_BUTTON_RIGHT_DOUBLE_CLICK);
	mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_LEFT_DOUBLE_CLICK;
	mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_RIGHT_DOUBLE_CLICK;
}

// BW1W120 00bec284 BW1M119 0170ba38
TempleRoomsEnum CurrentRoom = TEMPLE_ROOM_COUNT;
// BW1W120 00d019d0 BW1M119 019c95fc
static bool InCitadelMultiplayer = false;

// clang-format off
#if defined(VERSION_BW1W100)
// BW1W120 00bec288 BW1M119 null
static SafeDiscRecord DoCitadelMultiplayerMarker = {
	/* Seed */ {{0xf5, 0x4b, 0x0d, 0x35, 0xf5, 0xdf, 0x7c, 0x35, 0x12, 0x9f, 0x68, 0x6a, 0xcf, 0x99, 0x75, 0x9f, 0xd7, 0x2f, 0x35, 0xd4, 0xc9, 0x7b, 0x42, 0x09}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xb6,
	/* Unk1 */ {0x13, 0x5d, 0x73, 0xa9, 0x5f, 0x6a, 0xa8, 0x9c, 0xeb, 0x37, 0xdd, 0x93, 0xf7, 0x84, 0x12, 0x85, 0x43, 0x92, 0x47, 0x6c, 0xf5, 0x8d, 0x7c, 0x35, 0xd9, 0xac, 0xb1, 0xf4, 0x77, 0xf5, 0xe6},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0xdb, 0x04, 0x0f, 0x38, 0x43, 0x66, 0xad, 0x55, 0x3c, 0xf3, 0x70, 0x58, 0xc8, 0x34, 0x14, 0xff},
	/* ANext */ 0x5aa533e1,
	/* BWrapVA */ 0x8f76fd1e,
	/* CDesc */ 0xc4be8391,
	/* DRuntime */ 0xf84471a8,
	/* EStatic */ 0x2e4c6aed,
	/* FStatic */ 0x6359b6e2,
	/* Cookie */ {0xae, 0x1e, 0x9e, 0xb3, 0x77},
	/* Pad3 */ 0x00,
};
#elif defined(VERSION_BW1W110)
// BW1W120 00bec288 BW1M119 null
static SafeDiscRecord DoCitadelMultiplayerMarker = {
	/* Seed */ {{0x4a, 0x79, 0xbe, 0x39, 0x1a, 0xce, 0xc3, 0x39, 0x3c, 0xc2, 0x02, 0x73, 0xde, 0x40, 0x6e, 0xad, 0x2b, 0xe5, 0xf9, 0xe6, 0x72, 0x5e, 0xb8, 0x20}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x03,
	/* Unk1 */ {0x51, 0x35, 0x94, 0x51, 0xca, 0xf3, 0xcd, 0x9b, 0x03, 0xf2, 0x07, 0xe5, 0xbc, 0x70, 0x41, 0x2c, 0x36, 0x2f, 0x7b, 0x78, 0x84, 0xf8, 0xb4, 0x86, 0x2a, 0xac, 0xee, 0x60, 0xf2, 0x31, 0x28},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x65, 0x33, 0x45, 0xcf, 0x4e, 0x6b, 0x77, 0x8f, 0x5f, 0x49, 0xa1, 0xee, 0x42, 0xe2, 0x42, 0x28},
	/* ANext */ 0x3243b8f2,
	/* BWrapVA */ 0xf6e05cf4,
	/* CDesc */ 0x3049cea6,
	/* DRuntime */ 0x69400e9c,
	/* EStatic */ 0x00000000,
	/* FStatic */ 0xdfa0d884,
	/* Cookie */ {0xce, 0xca, 0x16, 0x17, 0x18},
	/* Unk3 */ {0x44, 0xd5, 0x50, 0xbd, 0x40, 0xb4, 0xcb, 0xfb},
};
#elif defined(VERSION_BW1W120)
// BW1W120 00bec288 BW1M119 null
static SafeDiscRecord DoCitadelMultiplayerMarker = {
	/* Seed */ {{0xcb, 0x3c, 0x6a, 0xff, 0xab, 0xa0, 0x71, 0x91, 0x20, 0x62, 0x1a, 0x6e, 0x43, 0xc4, 0x21, 0x23, 0x60, 0x26, 0x5a, 0xb5, 0x83, 0x88, 0x7c, 0x47}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xa1,
	/* Unk1 */ {0xea, 0x96, 0xd9, 0xc1, 0x4c, 0x8b, 0x6b, 0xe2, 0xee, 0xed, 0xfd, 0x02, 0x11, 0xc6, 0x8f, 0x23, 0x73, 0xf8, 0x21, 0x00, 0x00, 0x00, 0x00, 0x03, 0x44, 0xd6, 0xb1, 0x63, 0x37, 0x37, 0x44, 0x83, 0x99, 0x29, 0xd6, 0x20, 0xb2, 0xc6, 0x03, 0x6b, 0xc7, 0xfc, 0x68, 0xc3, 0x5d, 0x24, 0xfa, 0xe3, 0xbf, 0xde, 0x8c, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x75, 0xdf, 0x36, 0x94, 0xe1, 0xfd, 0xf1, 0x55, 0x33, 0x24, 0xa9, 0x19, 0xc8, 0xd4, 0x13, 0x1f, 0xa3, 0x0c, 0x3f, 0xf7, 0xa3, 0x0c, 0x3f, 0xf7, 0xc1, 0x6e, 0x51, 0x89, 0xe3, 0xd0, 0x4b, 0x1b},
};
#elif defined(VERSION_BW1W130)
// BW1W120 00bec288 BW1M119 null
static SafeDiscRecord DoCitadelMultiplayerMarker = {
	/* Seed */ {{0xbb, 0x46, 0x92, 0xff, 0x28, 0xeb, 0xad, 0x97, 0x0b, 0x20, 0x3e, 0x68, 0x15, 0x40, 0x69, 0x2f, 0x21, 0x60, 0xaf, 0xc7, 0x2f, 0x80, 0xed, 0x5f}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x37,
	/* Unk1 */ {0xa0, 0x23, 0xf6, 0x43, 0xc0, 0x61, 0x8e, 0x4f, 0xa0, 0xe7, 0x26, 0x5a, 0x00, 0xe4, 0xbe, 0x60, 0x20, 0x3a, 0x55, 0x00, 0x00, 0x00, 0x00, 0x5d, 0x50, 0x4e, 0xe9, 0x7a, 0x60, 0xbe, 0x85, 0x87, 0x80, 0xfc, 0x1d, 0x00, 0x58, 0x3a, 0x04, 0x34, 0xe6, 0xf5, 0xb4, 0x99, 0xc0, 0x30, 0x4c, 0xa6, 0xe0, 0xf6, 0xe4, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x7b, 0xc8, 0xc0, 0x6e, 0x0b, 0x0b, 0x25, 0xab, 0x36, 0x7b, 0x44, 0x32, 0x52, 0xe1, 0x6a, 0xe4, 0xa0, 0x0d, 0x72, 0xe4, 0xa0, 0x0d, 0x72, 0xf3, 0xc0, 0x43, 0x0a, 0xfe, 0xe0, 0x81, 0xa2},
};
#elif defined(VERSION_BW1WCI)
// BW1WCI 00c5cd28 BW1MCI119 null
static SafeDiscRecord DoCitadelMultiplayerMarker = {
	/* Seed */ {{0x31, 0x39, 0x3e, 0x5d, 0x19, 0xf4, 0xbb, 0x5d, 0x42, 0x38, 0xfa, 0xba, 0x73, 0x31, 0xec, 0x17, 0xc7, 0xe4, 0xf8, 0x74, 0xf5, 0x1d, 0x37, 0xd2}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x52,
	/* Unk1 */ {0x90, 0xb3, 0x8c, 0x89, 0xc9, 0xf1, 0xe9, 0xb8, 0x42, 0x70, 0x47, 0xeb, 0x3b, 0x6e, 0xa4, 0x1b, 0x75, 0xac, 0x01, 0x6c, 0xe4, 0x2c, 0x5e, 0x9d, 0x7d, 0x7e, 0xbc, 0x36, 0x7c, 0xc4, 0x19, 0x00, 0x00, 0x00, 0x00, 0xd0, 0xae, 0x4f, 0xd0, 0x41, 0xcc, 0x21, 0x31, 0x72, 0x05, 0x60, 0x8e, 0xa0, 0x37, 0xac, 0x03, 0xd6, 0x77, 0xdc, 0x48, 0xe5, 0x2b, 0x0c, 0xa6, 0x72, 0xe8, 0x58, 0x03, 0xff, 0x7f, 0xf4, 0x60, 0x10, 0x00, 0x00, 0x00, 0x74, 0x69, 0xf5, 0xe1, 0xf9, 0x82, 0xfb, 0x7c, 0xcd, 0x98, 0x48, 0x1a, 0xc6, 0x06, 0x74, 0xa5, 0x98, 0x4c, 0x36, 0x5d, 0x5e, 0x1f, 0xa0, 0x25},
};
#endif
// clang-format on

struct TurnTimer
{
	float LastTurnTime;
	float TurnLength;
};

bool DoCitadelMultiplayer()
{
	InCitadelMultiplayer = true;
	Temple::MultiplayerCitadel = true;
	FrontEnd::InMultiplayerScreens = true;
	FrontEnd::SetCursorOn();
	GGame::g_game->temple = NEW(7792) Temple;
	CurrentRoom = TEMPLE_ROOM_UNIVERSE;
	GLandAlignement::Open(0);
	GLandAlignement::ForceTime(1.0f);
	GLandAlignement::SetAlignement(0.5f);
	LH3DAtmos::Init(LH3D_ATMOS_FLAGS_ALL);
	GGame::g_game->temple->InitEngine(TEMPLE_ROOM_WORLD, false, false);
	GGame::g_game->temple->SetSelectedRoom(TEMPLE_ROOM_WORLD);
	GGame::g_game->temple->GoToRoom(TEMPLE_ROOM_UNIVERSE);
	((UniverseRoom*)GGame::g_game->temple->GetRoom(TEMPLE_ROOM_UNIVERSE))->LeaveRoom = true;
	if (MPFEConnectionStatus::Status.IsInALobby())
		MPFEConnectionStatus::Status.ReEnterMultiplayerScreens();
	else
		MPFEConnectionStatus::Status.StartMultiplayerScreens();
	TurnTimer timer;
	timer.TurnLength = GAME_SECONDS_PER_TURN;
	timer.LastTurnTime = timeGetTime() / 1000.0f;
	if (LHOSFile::Exists(MPFE_DATABASE_LOCAL_MAPS_PATH) == LH_FILE_RESULT_OK)
		MPFEDatabase::InitFromDisk();
	while (FrontEnd::InMultiplayerScreens && LHSys.GetTerminate() == 0)
	{
		float turns =
			timer.TurnLength == 0.0f ? 0.0f : (timeGetTime() / 1000.0f - timer.LastTurnTime) / timer.TurnLength;
		if (turns >= 1.0f)
		{
			GGame::g_game->temple->ProcessGameTurn();
			timer.LastTurnTime = timeGetTime() / 1000.0f;
		}
		GGame::g_game->temple->ProcessMouse(LHCoord(0, 0), INTERFACE_MESSAGE_TYPES_NO_BUTTON_PRESSED);
		DoCitadelDraw();
	}
	((UniverseRoom*)GGame::g_game->temple->GetRoom(TEMPLE_ROOM_UNIVERSE))->LeaveRoom = false;
	GGame::g_game->temple->CloseEngine();
	delete GGame::g_game->temple;
	GGame::g_game->temple = NULL;
	GGame::g_game->StartType =
		FrontEnd::MultiplayerGameRunning ? GAME_START_TYPE_MULTIPLAYER : GAME_START_TYPE_AUTOSAVE;
	CurrentRoom = TEMPLE_ROOM_COUNT;
	GLandAlignement::Close();
	Temple::MultiplayerCitadel = false;
	CHECK_PROTECTION_MARKER(DoCitadelMultiplayerMarker);
	InCitadelMultiplayer = false;
	if (LHSys.GetTerminate() == 1)
		GGame::g_game->QuitBlack();
	return FrontEnd::MultiplayerGameRunning;
}

// BW1W120 00d019d4 BW1M119 019c95f8
bool32_t UserPaused = false;
// BW1W120 00d019d8 BW1M119 null
bool FreeMove = false;

void GGame::ResetState()
{
	data.Reset();
	if (network.session != NULL)
	{
		network.session->EmptyEventQ();
	}
	GNetwork::ResetStateDebug();
	fn_0054B180();
	fn_0054B190();
}

void GGame::ProcessWeather()
{
	LHInetWeather::Weather.ProcessWeather();
}

int GetAlexTimeInc()
{
	if (GGame::g_game->IsInCitadel())
	{
		return LH3DTech::g_delta_time > 0
		           ? (LH3DTech::g_delta_time < ALEX_TIME_INC_MAXIMUM ? LH3DTech::g_delta_time : ALEX_TIME_INC_MAXIMUM)
		           : 0;
	}
	return LH3DTech::GetGameTimeInc() > 0
	           ? (LH3DTech::GetGameTimeInc() < ALEX_TIME_INC_MAXIMUM ? LH3DTech::GetGameTimeInc()
	                                                                 : ALEX_TIME_INC_MAXIMUM)
	           : 0;
}

uint32_t GGame::GetCameraTimeInc()
{
	if (g_game->help_system->IsInScriptWideScreen())
	{
		return LH3DTech::g_game_time_inc;
	}
	return LH3DTech::g_delta_time;
}

GInterface* GGame::MyInterface()
{
	return players[PlayerIndex].GetRealInterface(MyNetworkPlayerID);
}

GInterfaceStatus* GGame::MyInterfaceStatus()
{
	return MyInterface()->status;
}

void GGame::SetLandBalance(unsigned long index, float balance, GPlayer* player)
{
	GLandBalance::Init((GLandBalance::LAND_BALANCE)index, balance, player);
}

uint32_t GGame::GetInterfaceUpdateCount()
{
	return g_game->Lobby == GAME_LOBBY_INTERNET ? INTERFACE_UPDATE_COUNT_INTERNET : INTERFACE_UPDATE_COUNT;
}

void GGame::AttemptQuitOfMultiplayerGame()
{
	FrontEnd::EndGameDialog->GameContinues = true;
	LHPlayer* player = g_game->MyInterface()->player;
	FrontEnd::EndGameDialog->ShowResult(END_GAME_RESULT_NONE, g_game->PlayerIndex, player->ClanID != 0,
	                                    MPFEConnectionStatus::Status.IsInternetLobby(), GameStats::GetPackage());
}

void GGame::StartPlaygroundGame(char* path)
{
	script->Reset(1);
	LoadMap(path);
}

LHPlayer* GGame::GetTeamLeaderLHPlayer()
{
	LHPlayer*     leader = NULL;
	unsigned long leaderNumber = 0;
	GPlayer&      player = players[PlayerIndex];
	for (unsigned long i = 0; i < MAX_PLAYER_INTERFACES; i++)
	{
		GInterface* playerInterface = player.GetRealInterface(i);
		if (playerInterface != NULL && playerInterface->player != NULL &&
		    (leaderNumber < playerInterface->player->TeamMemberNumber || leader == NULL))
		{
			leader = playerInterface->player;
			leaderNumber = playerInterface->player->TeamMemberNumber;
		}
	}
	return leader;
}

LHPlayer* GGame::GetMyLHPlayer()
{
	return g_game->MyInterface()->player;
}

bool32_t GGame::CurrentProfileHasACreature()
{
	char      path[512];
	LHPlayer* player = GetMyLHPlayer();
	if (player != NULL)
	{
		sprintf(path, ".\\Scripts\\CreatureMind\\%s", player->UserFilename);
		if (LHOSFile::Exists(path) == LH_FILE_RESULT_OK)
		{
			return true;
		}
	}
	return false;
}

void GGame::SetUnusedCitadelComputerPlayers()
{
	for (GPlayer* player = GetNextPlayer(NULL); player != NULL; player = GetNextPlayer(player))
	{
		if (player->type != PLAYER_TYPE_HUMAN && player->type != PLAYER_TYPE_COMPUTER && player->citadel.Get() != NULL)
		{
			unsigned long nameIndex = GAME_RAND(8007, CITADEL_COMPUTER_CREATURE_NAMES);
			unsigned long creatureType = GAME_RAND(8008, CITADEL_COMPUTER_CREATURE_TYPES);
			player->ToggleComputerPlayer(true);
			Creature* creature = Creature::Create(player->citadel.Get()->GetCreatureHomePos(),
			                                      &CreatureInfo::GetInfo()[creatureType], player);
#ifdef VERSION_BW1WCI
			wcsncpy(creature->name,
			        HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_SPOOKY_NAMES_01 + nameIndex),
			        ARRAY_SIZE(creature->name));
#else
			wcsncpy(creature->name, HelpTextDataBase::HelpTextDatabase.GetHelpText(nameIndex),
			        ARRAY_SIZE(creature->name));
#endif
			for (unsigned long phase = DEVELOPMENT_PHASE_FIRST; phase < DEVELOPMENT_PHASE_FULLY_MATURE; phase++)
			{
				creature->MoveToDevelopmentPhase((DEVELOPMENT_PHASE)phase, 0);
			}
		}
	}
}

void GGame::ProcessDebugGameDataPacket(void* data, int size, GPlayer* player)
{
	if (*(int*)data == 0 && !player->ComputerPlayer->IsActive())
	{
		player->ToggleComputerPlayer(!player->ComputerPlayer->IsActive());
	}
}
