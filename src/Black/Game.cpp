#include "Game.h"
#include "Arena.h"
#include <Lionhead/LH3DLib/development/LH3DDivers.h>
#if defined(VERSION_BW1W130)
#include <P5/P5dll.h>
#include <P5/P5Bend.h>
#endif
#include "TerrainMapTypeInfo.h"
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include "GameVideo.h"
#include "PCInput.h"
#include "CreaturePhysical.h"
#include "CreatureMorph.h"
#include "Rand.h"
#include "EditorIconBase.h"
#include "FallingSpell.h"
#include "FireFly.h"
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>
#include <Lionhead/LH3DLib/development/LightSheet.h>
#include "LiquidParticle.h"
#include "MagicHand.h"
#include "ParticleContainer.h"
#include "PSysLightMaps.h"
#include "Spell.h"
#include <Lionhead/LH3DLib/development/TemporaryShadow.h>
#include "TownCentre.h"
#include "ValueSpinner.h"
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
#include "MPFEDatabase.h"
#include "MPFEStartGameData.h"
#include "ServerLandscapeMap.h"
#include "alexmfc.h"
#include "SkirmishGameBox.h"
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
#include "PlayerComputer.h"
#include "PlayerSymbol.h"
#include "SpecialVillager.h"
#include "Utils.h"
#include "MapShield.h"
#include "Object.h"
#include "RoutePlan.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <Lionhead/LH3DLib/development/LH3DVideo.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>
#include <Lionhead/LHLib/ver5.0/RPFollow.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHMail.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUser.h>
#include <set>
#include <iterator>
#include <Lionhead/LH3DLib/development/InfluenceCircle.h>
#include <Lionhead/LH3DLib/development/SuperVillager.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHPlayer.h>

#include "ColourConstants.h" /* For White */
#include "GameTimeConstants.h"
#include "LandscapeConstants.h" /* For LandscapeExtent */
#include "GestureConstants.h"
#include <Lionhead/LH3DLib/development/Zoomer.h>

#include "Audio.h"
#ifndef VERSION_BW1WCI
#include <Lionhead/LHAudio/ver7.0/LH_MusicPlayOptions.h>
#endif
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
#include "BaseInfo.h"
#include "ControlMap.h"
#include "Creature.h"
#include "CreatureInfo.h"
#include "CreatureLessonChooser.h"
#include "CreatureMentalEditor.h"
#include "CreatureRoom.h"
#include "CreditsRoom.h"
#include "EndGameBox.h"
#include "FrontEnd.h"
#include "GatheringBox.h"
#include "GameInfo.h"
#include "GameOSFile.h"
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
#include "LandBalance.h"
#include "TribeInfo.h"
#include "LandAlignement.h"
#include "UniverseRoom.h"
#include "SafeDisc.h"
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
#ifndef VERSION_BW1W100
#include "SkipBox.h"
#endif
#include "SoundConfirmation.h"
#include "SoundGuidance.h"
#include "SoundMap.h"
#include "SoundTag.h"
#include "SpookyVoices.h"
#include "Temple.h"
#include "Villager.h"
#include "WorldRoom.h"
#include "WeatherInfo.h"
#include "Windmill.h"
#include "Plasma.h"
#include "Setup.h"
#include "Town.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DLandscape.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LH3DLib/development/LH3DAtmos.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHLib/ver5.0/LHLinkedListIterator.h>
#include <Lionhead/LH3DLib/development/LHVideoPlayer.h>
#include <Lionhead/LHFile/ver3.0/LHFilePath.h>
#include <Lionhead/LH3DLib/development/Prss.h>
#include <Lionhead/LH3DLib/development/SnowCover.h>
#include <Lionhead/LH3DLib/development/ScriptedScreenShot.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>
#include <Lionhead/LHLib/ver5.0/LHHeap2.h>
#include <Lionhead/LHLib/ver5.0/LHKey.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/RPHolder.h>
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

#define RAND_SEED 0x88f89f

inline void ValueSpinner::AddDrawing()
{
	if (LH3DRender::g_started_frame)
	{
		LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&ValueSpinner::Draw,
		                                  LH3DTech::GetValueForZSorter(point), 0);
	}
}

static_assert(sizeof(GSetup) == 1, "GSetup must remain an empty utility member");
static_assert(sizeof(BINKREALTIME) == 0x38, "Bink realtime ABI is incorrect");
static_assert(sizeof(LH3DZSorter::DrawCallback) == 4, "Windows drawing callback must be one word");
static_assert(offsetof(Morphable, DynamicShadow) == 0x482c, "Morphable shadow offset is incorrect");
static_assert(offsetof(CreaturePhysical, Creature3d) == 0x58, "Creature render pointer offset is incorrect");
static_assert(offsetof(PowerSpin, Position) == 0x9a8, "PowerSpin position offset is incorrect");
static_assert(offsetof(PowerSpinRunner, Next) == 0x9b4, "PowerSpinRunner link offset is incorrect");
static_assert(offsetof(ValueSpinner, point) == 8, "ValueSpinner position offset is incorrect");
static_assert(offsetof(VillagerName, Next) == 0x460, "VillagerName link offset is incorrect");
static_assert(offsetof(TempleRoom, name) == 4, "TempleRoom vptr is missing");
#ifdef VERSION_BW1WCI
static_assert(offsetof(GScript, FocusPos) == 0x48, "Script timer fields changed its layout");
#else
static_assert(offsetof(GScript, FocusPos) == 0x40, "Script timer fields changed its layout");
#endif
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
static_assert(offsetof(GPlayer, Conditions) == 0xf8, "GPlayer condition map offset is incorrect");
static_assert(offsetof(GPlayer, type) == 0x8e0, "GPlayer condition map changed its layout");
static_assert(offsetof(ChannelBox, ConditionEnabled) == 0xac4, "ChannelBox condition offset is incorrect");
static_assert(sizeof(ChannelBox) == 0xad4, "ChannelBox size is incorrect");
#elif defined(VERSION_BW1W100) || defined(VERSION_BW1W110)
static_assert(offsetof(GPlayer, type) == 0xf8, "GPlayer layout is incorrect");
#endif
#if defined(VERSION_BW1WCI)
static_assert(offsetof(MPFEData, ActiveDialog) == 0xa78, "MPFEData dialog offset is incorrect");
#else
static_assert(offsetof(MPFEData, ActiveDialog) == 0xa64, "MPFEData dialog offset is incorrect");
#endif
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
static_assert(offsetof(MPFEData, Conditions) == 0x15d4, "MPFEData condition offset is incorrect");
#endif

#ifndef VERSION_BW1WCI
float GGame::VideoLetterboxScale = 1.0f;
#endif

TempleRoomsEnum CurrentRoom = TEMPLE_ROOM_COUNT;
#if defined(VERSION_BW1W100)
static SafeDiscRecord MultiplayerCitadelRecord = {
	{{0xf5, 0x4b, 0x0d, 0x35, 0xf5, 0xdf, 0x7c, 0x35, 0x12, 0x9f, 0x68, 0x6a,
      0xcf, 0x99, 0x75, 0x9f, 0xd7, 0x2f, 0x35, 0xd4, 0xc9, 0x7b, 0x42, 0x09}},
	{0x00, 0x00, 0x00, 0x00},
	0xb6,
	{0x13, 0x5d, 0x73, 0xa9, 0x5f, 0x6a, 0xa8, 0x9c, 0xeb, 0x37, 0xdd, 0x93, 0xf7, 0x84, 0x12, 0x85,
     0x43, 0x92, 0x47, 0x6c, 0xf5, 0x8d, 0x7c, 0x35, 0xd9, 0xac, 0xb1, 0xf4, 0x77, 0xf5, 0xe6},
	0x00000010,
	0x419f56e7,
	{0xdb, 0x04, 0x0f, 0x38, 0x43, 0x66, 0xad, 0x55, 0x3c, 0xf3, 0x70, 0x58, 0xc8, 0x34, 0x14, 0xff},
	0x5aa533e1,
	0x8f76fd1e,
	0xc4be8391,
	0xf84471a8,
	0x2e4c6aed,
	0x6359b6e2,
	{0xae, 0x1e, 0x9e, 0xb3, 0x77},
	0x00,
	{0x00000000, 0x00000000, 0x00000000, 0x00000000}};
#elif defined(VERSION_BW1W110)
static SafeDiscRecord MultiplayerCitadelRecord = {
	{{0x4a, 0x79, 0xbe, 0x39, 0x1a, 0xce, 0xc3, 0x39, 0x3c, 0xc2, 0x02, 0x73,
      0xde, 0x40, 0x6e, 0xad, 0x2b, 0xe5, 0xf9, 0xe6, 0x72, 0x5e, 0xb8, 0x20}},
	{0x00, 0x00, 0x00, 0x00},
	0x03,
	{0x51, 0x35, 0x94, 0x51, 0xca, 0xf3, 0xcd, 0x9b, 0x03, 0xf2, 0x07, 0xe5, 0xbc, 0x70, 0x41, 0x2c,
     0x36, 0x2f, 0x7b, 0x78, 0x84, 0xf8, 0xb4, 0x86, 0x2a, 0xac, 0xee, 0x60, 0xf2, 0x31, 0x28},
	0x00000010,
	0x419f56e7,
	{0x65, 0x33, 0x45, 0xcf, 0x4e, 0x6b, 0x77, 0x8f, 0x5f, 0x49, 0xa1, 0xee, 0x42, 0xe2, 0x42, 0x28},
	0x3243b8f2,
	0xf6e05cf4,
	0x3049cea6,
	0x69400e9c,
	0x00000000,
	0xdfa0d884,
	{0xce, 0xca, 0x16, 0x17, 0x18},
	{0x44, 0xd5, 0x50, 0xbd, 0x40, 0xb4, 0xcb, 0xfb},
	{0x00000000, 0x00000000}};
#elif defined(VERSION_BW1W120)
static SafeDiscRecord MultiplayerCitadelRecord = {
	{{0xcb, 0x3c, 0x6a, 0xff, 0xab, 0xa0, 0x71, 0x91, 0x20, 0x62, 0x1a, 0x6e,
      0x43, 0xc4, 0x21, 0x23, 0x60, 0x26, 0x5a, 0xb5, 0x83, 0x88, 0x7c, 0x47}},
	{0x00, 0x00, 0x00, 0x00},
	0xa1,
	{0xea, 0x96, 0xd9, 0xc1, 0x4c, 0x8b, 0x6b, 0xe2, 0xee, 0xed, 0xfd, 0x02, 0x11, 0xc6, 0x8f, 0x23, 0x73, 0xf8, 0x21,
     0x00, 0x00, 0x00, 0x00, 0x03, 0x44, 0xd6, 0xb1, 0x63, 0x37, 0x37, 0x44, 0x83, 0x99, 0x29, 0xd6, 0x20, 0xb2, 0xc6,
     0x03, 0x6b, 0xc7, 0xfc, 0x68, 0xc3, 0x5d, 0x24, 0xfa, 0xe3, 0xbf, 0xde, 0x8c, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x75, 0xdf, 0x36, 0x94, 0xe1, 0xfd, 0xf1, 0x55, 0x33, 0x24, 0xa9, 0x19, 0xc8, 0xd4, 0x13, 0x1f, 0xa3,
     0x0c, 0x3f, 0xf7, 0xa3, 0x0c, 0x3f, 0xf7, 0xc1, 0x6e, 0x51, 0x89, 0xe3, 0xd0, 0x4b, 0x1b},
	{0x00000000, 0x00000000, 0x00000000}};
#elif defined(VERSION_BW1W130)
static SafeDiscRecord MultiplayerCitadelRecord = {
	{{0xbb, 0x46, 0x92, 0xff, 0x28, 0xeb, 0xad, 0x97, 0x0b, 0x20, 0x3e, 0x68,
      0x15, 0x40, 0x69, 0x2f, 0x21, 0x60, 0xaf, 0xc7, 0x2f, 0x80, 0xed, 0x5f}},
	{0x00, 0x00, 0x00, 0x00},
	0x37,
	{0xa0, 0x23, 0xf6, 0x43, 0xc0, 0x61, 0x8e, 0x4f, 0xa0, 0xe7, 0x26, 0x5a, 0x00, 0xe4, 0xbe, 0x60, 0x20, 0x3a, 0x55,
     0x00, 0x00, 0x00, 0x00, 0x5d, 0x50, 0x4e, 0xe9, 0x7a, 0x60, 0xbe, 0x85, 0x87, 0x80, 0xfc, 0x1d, 0x00, 0x58, 0x3a,
     0x04, 0x34, 0xe6, 0xf5, 0xb4, 0x99, 0xc0, 0x30, 0x4c, 0xa6, 0xe0, 0xf6, 0xe4, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x05, 0x7b, 0xc8, 0xc0, 0x6e, 0x0b, 0x0b, 0x25, 0xab, 0x36, 0x7b, 0x44, 0x32, 0x52, 0xe1, 0x6a, 0xe4,
     0xa0, 0x0d, 0x72, 0xe4, 0xa0, 0x0d, 0x72, 0xf3, 0xc0, 0x43, 0x0a, 0xfe, 0xe0, 0x81, 0xa2},
	{0x00000000, 0x00000000, 0x00000000}};
#elif defined(VERSION_BW1WCI)
static SafeDiscRecord MultiplayerCitadelRecord = {
	{{0x31, 0x39, 0x3e, 0x5d, 0x19, 0xf4, 0xbb, 0x5d, 0x42, 0x38, 0xfa, 0xba,
      0x73, 0x31, 0xec, 0x17, 0xc7, 0xe4, 0xf8, 0x74, 0xf5, 0x1d, 0x37, 0xd2}},
	{0x00, 0x00, 0x00, 0x00},
	0x52,
	{0x90, 0xb3, 0x8c, 0x89, 0xc9, 0xf1, 0xe9, 0xb8, 0x42, 0x70, 0x47, 0xeb, 0x3b, 0x6e, 0xa4, 0x1b, 0x75, 0xac, 0x01,
     0x6c, 0xe4, 0x2c, 0x5e, 0x9d, 0x7d, 0x7e, 0xbc, 0x36, 0x7c, 0xc4, 0x19, 0x00, 0x00, 0x00, 0x00, 0xd0, 0xae, 0x4f,
     0xd0, 0x41, 0xcc, 0x21, 0x31, 0x72, 0x05, 0x60, 0x8e, 0xa0, 0x37, 0xac, 0x03, 0xd6, 0x77, 0xdc, 0x48, 0xe5, 0x2b,
     0x0c, 0xa6, 0x72, 0xe8, 0x58, 0x03, 0xff, 0x7f, 0xf4, 0x60, 0x10, 0x00, 0x00, 0x00, 0x74, 0x69, 0xf5, 0xe1, 0xf9,
     0x82, 0xfb, 0x7c, 0xcd, 0x98, 0x48, 0x1a, 0xc6, 0x06, 0x74, 0xa5, 0x98, 0x4c, 0x36, 0x5d, 0x5e, 0x1f, 0xa0, 0x25},
	{0x00000000, 0x00000000}};
#endif
static bool InCitadelMultiplayer;
bool        GGame::SavingMap;
#ifndef VERSION_BW1WCI
static bool32_t VideoPreviousWideScreen;
#endif
char                  GGame::LoadGameFilename[MAX_PATH];
LHInetWeatherLocation LHInetWeather::CurrentLocation;
LHInetWeather         LHInetWeather::Weather;
GGlobal               GGlobal::Global;
UniqueKeyHeap*        Base::ObjectHeap;
HeapStore*            Base::ObjectHeapStore;
UniqueKeyHeap*        LocalObjectHeap;
FallingSpell*         GGame::FallingSpellVideo;

GGame*           GGame::g_game;
uint32_t         GGame::TutorialState;
uint32_t         GGame::StartTime;
uint32_t         GGame::MemoryState;
bool             GGame::ScriptRebootRequested;
static bool      MouseMoveDisabledByRequest;
uint32_t         GGame::RepairMissingMothers;
CRITICAL_SECTION GGame::VideoTimerSection;

#ifdef VERSION_BW1W130
class P5FingerDisplay
{
public:
	~P5FingerDisplay();

private:
	uint8_t       field_0x0[0x10];
	LH3DTexture*  Texture;
	LH3DMaterial* Material;
	uint8_t       field_0x18[0x8];
	LHPoint       CameraPosition;
	LHPoint       CameraFocus;
	LH3DSprite*   FingerSprites[5];
};
static_assert(sizeof(P5FingerDisplay) == 0x4c, "Data type is of wrong size");

static P5FingerDisplay* P5Fingers;
#endif

#ifdef VERSION_BW1WCI
static bool32_t VideoPreviousWideScreen;
#endif
uint8_t GGame::RealPlayerMap[_PLAYER_NAME_COUNT] = {
	PLAYER_NAME_PLAYER_ONE,  PLAYER_NAME_PLAYER_TWO, PLAYER_NAME_PLAYER_THREE, PLAYER_NAME_PLAYER_FOUR,
	PLAYER_NAME_PLAYER_FIVE, PLAYER_NAME_PLAYER_SIX, PLAYER_NAME_PLAYER_SEVEN, PLAYER_NAME_NEUTRAL,
};
#if defined(VERSION_BW1W100)
static SafeDiscRecord LoadAndInitVideoRecord = {
	{{0x56, 0x74, 0xba, 0x06, 0xbe, 0xe6, 0xcb, 0x06, 0x7c, 0xc9, 0x06, 0x0d,
      0x42, 0x82, 0x7e, 0x14, 0x59, 0xd1, 0xe9, 0x1a, 0xae, 0x45, 0xa4, 0x21}},
	{0x00, 0x00, 0x00, 0x00},
	0x5f,
	{0x2e, 0x19, 0x2f, 0xb1, 0xa2, 0xd3, 0x35, 0x07, 0x07, 0x9e, 0x3c, 0x5d, 0x8b, 0x48, 0x43, 0xb5,
     0xff, 0x02, 0x4a, 0x48, 0xab, 0xac, 0x50, 0x8c, 0xe9, 0x77, 0x57, 0x21, 0x0d, 0x7d, 0x5e},
	0x00000010,
	0x419f56e7,
	{0xda, 0xeb, 0x12, 0xd5, 0x06, 0xab, 0x27, 0x2d, 0x7c, 0x02, 0x61, 0x99, 0x78, 0xc8, 0x86, 0xd9},
	0x8df9aade,
	0x94542024,
	0x9a4f222f,
	0xa0018740,
	0xa8355c66,
	0xaeefd0bc,
	{0x81, 0x1c, 0x9c, 0x3e, 0x33},
	0x00,
	{0x00000000, 0x00000000, 0x00000000, 0x00000000}};
#elif defined(VERSION_BW1W110)
static SafeDiscRecord LoadAndInitVideoRecord = {
	{{0xef, 0x41, 0xd9, 0x38, 0xd7, 0xf7, 0xa4, 0x38, 0xd6, 0x58, 0xcc, 0x71,
      0xdd, 0x46, 0xdf, 0xaa, 0xbd, 0x07, 0x65, 0xe3, 0xab, 0x49, 0x3e, 0x1c}},
	{0x00, 0x00, 0x00, 0x00},
	0x8c,
	{0xcd, 0xf0, 0x8d, 0x79, 0x0f, 0xca, 0xc6, 0x66, 0x41, 0xb3, 0xff, 0x57, 0x93, 0x7c, 0x38, 0x4d,
     0xd5, 0x55, 0x71, 0x24, 0x94, 0x3b, 0xaa, 0xf1, 0x58, 0x08, 0xe3, 0xb7, 0xca, 0xba, 0x1b},
	0x00000010,
	0x419f56e7,
	{0x05, 0xf5, 0x5d, 0xb3, 0x52, 0xa8, 0xd2, 0x7e, 0xfb, 0x04, 0x5c, 0x1b, 0x39, 0xbe, 0xb9, 0xb8},
	0x0876ef0d,
	0xe2157182,
	0x1bd06f69,
	0x54c57fcd,
	0x00000000,
	0xc4e83b46,
	{0x35, 0xf4, 0xe9, 0xfe, 0x24},
	{0x36, 0xc3, 0x37, 0xe9, 0x34, 0xc5, 0x22, 0x76},
	{0x00000000, 0x00000000}};
#elif defined(VERSION_BW1W120)
static SafeDiscRecord LoadAndInitVideoRecord = {
	{{0x13, 0xe9, 0x6a, 0xff, 0x42, 0x84, 0x0f, 0xc3, 0x31, 0x45, 0x64, 0x3c,
      0x61, 0x8a, 0xdd, 0x87, 0x91, 0xcf, 0x39, 0x4a, 0xc7, 0x14, 0x84, 0x0e}},
	{0x00, 0x00, 0x00, 0x00},
	0xf4,
	{0x59, 0xe0, 0xd2, 0x27, 0x9f, 0x4c, 0x95, 0x55, 0xf4, 0xb8, 0x59, 0x8a, 0x29, 0x37, 0x1c, 0xba, 0x6e, 0x93, 0xe0,
     0x00, 0x00, 0x00, 0x00, 0xa9, 0x22, 0x3b, 0xa7, 0x18, 0xf9, 0x5b, 0x67, 0x4f, 0x3e, 0xa6, 0x2b, 0x80, 0xb2, 0xc6,
     0x03, 0x6e, 0x6a, 0xbd, 0xee, 0xad, 0xc8, 0x2e, 0xb2, 0xdc, 0x0d, 0xb5, 0x76, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0xf7, 0x5f, 0xb8, 0xb5, 0x7e, 0x4e, 0x12, 0x12, 0x7c, 0x1e, 0x3c, 0xec, 0x78, 0xcc, 0x7d, 0xad, 0x06,
     0xad, 0x2c, 0x0b, 0x06, 0xad, 0x2c, 0x0b, 0x3d, 0xf2, 0x88, 0xcf, 0x64, 0x37, 0x17, 0x92},
	{0x00000000, 0x00000000, 0x00000000}};
#elif defined(VERSION_BW1W130)
static SafeDiscRecord LoadAndInitVideoRecord = {
	{{0x4b, 0xf4, 0x92, 0xff, 0x51, 0xf8, 0xf1, 0x89, 0x52, 0x32, 0x62, 0x76,
      0xa7, 0x64, 0xd1, 0x13, 0xf4, 0x96, 0x33, 0x9c, 0x4b, 0xc9, 0x9d, 0x26}},
	{0x00, 0x00, 0x00, 0x00},
	0x9a,
	{0xfb, 0xff, 0xb0, 0xed, 0x2d, 0x58, 0x39, 0x3c, 0x70, 0xaa, 0xc3, 0x92, 0x92, 0x04, 0x4c, 0xe1, 0xc4, 0x66, 0xd6,
     0x00, 0x00, 0x00, 0x00, 0x07, 0xe7, 0xf6, 0x64, 0x85, 0x29, 0x2d, 0xe9, 0xdb, 0x5b, 0x8f, 0x73, 0x20, 0x5e, 0x3a,
     0x04, 0x61, 0x7a, 0x2e, 0xfd, 0x7f, 0xc0, 0x0b, 0x86, 0xcd, 0xf2, 0x95, 0x10, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x40, 0xf1, 0x98, 0xb8, 0x45, 0x57, 0x7a, 0x83, 0xaf, 0x85, 0x65, 0x44, 0x35, 0x94, 0x42, 0xb2, 0xb9,
     0x20, 0x1b, 0x49, 0xb9, 0x20, 0x1b, 0x49, 0x07, 0x53, 0x65, 0xd3, 0x5d, 0x85, 0xc7, 0x5d},
	{0x00000000, 0x00000000, 0x00000000}};
#endif
bool GGame::SystemExit = true;
#if defined(VERSION_BW1W100)
static SafeDiscRecord LoadingFrameTextRecord = {
	{{0x88, 0x00, 0x10, 0x79, 0xf8, 0x93, 0x61, 0x79, 0x70, 0x23, 0x52, 0xf2,
      0x28, 0xf2, 0x61, 0x6b, 0x22, 0x02, 0x40, 0xe4, 0xa8, 0x02, 0x50, 0x5d}},
	{0x00, 0x00, 0x00, 0x00},
	0xbd,
	{0x03, 0x70, 0x4f, 0x41, 0x04, 0x80, 0xc8, 0xc9, 0x24, 0xb0, 0x41, 0x51, 0x05, 0xa0, 0xba, 0xd1,
     0x05, 0xb0, 0x33, 0xd0, 0xf5, 0xd1, 0xac, 0xf6, 0x06, 0xd0, 0x25, 0x5d, 0x55, 0xaf, 0x9e},
	0x00000010,
	0x419f56e7,
	{0x5e, 0xa2, 0x52, 0x6f, 0xa9, 0x02, 0xaf, 0x11, 0xf7, 0x49, 0xc6, 0x78, 0x61, 0x48, 0xdc, 0xb8},
	0xeee22948,
	0x6731f800,
	0xe0ff5e15,
	0x58fb6390,
	0xd2900d48,
	0x4ba00dd0,
	{0x46, 0x3e, 0x78, 0x62, 0xdd},
	0x00,
	{0x00000000, 0x00000000, 0x00000000, 0x00000000}};
#elif defined(VERSION_BW1W110)
static SafeDiscRecord LoadingFrameTextRecord = {
	{{0x6f, 0x0e, 0x41, 0x40, 0xaf, 0xb8, 0x3c, 0x40, 0x46, 0xc7, 0xfc, 0x80,
      0x1d, 0xb2, 0x97, 0xc0, 0xbe, 0x39, 0x04, 0x01, 0x2b, 0x48, 0x45, 0x41}},
	{0x00, 0x00, 0x00, 0x00},
	0x0c,
	{0x65, 0xc7, 0xc1, 0x79, 0x73, 0x08, 0x02, 0xe6, 0xa1, 0x69, 0x42, 0x57, 0x90, 0x8a, 0x82, 0xcf,
     0x9e, 0xcb, 0xc2, 0x64, 0x34, 0x18, 0x03, 0xbd, 0xbb, 0x4d, 0x43, 0x2f, 0x98, 0xd5, 0x83},
	0x00000010,
	0x419f56e7,
	{0x04, 0x95, 0x52, 0x35, 0x0b, 0xa5, 0xa6, 0xd2, 0xfd, 0xb7, 0xed, 0xe8, 0xd0, 0x8e, 0xf1, 0xe5},
	0x5cc30124,
	0x8529e612,
	0xc58cd2a9,
	0x06820855,
	0x00000000,
	0x8463fe46,
	{0xb5, 0x85, 0xdc, 0xc6, 0x24},
	{0x94, 0x1d, 0x07, 0xc7, 0x9e, 0x74, 0xac, 0x5e},
	{0x00000000, 0x00000000}};
#elif defined(VERSION_BW1W120)
static SafeDiscRecord LoadingFrameTextRecord = {
	{{0xa3, 0xe9, 0x6a, 0xff, 0xf6, 0xbb, 0x42, 0x83, 0x0d, 0x7a, 0x29, 0x7c,
      0x19, 0xf4, 0x47, 0x07, 0x26, 0x6e, 0x69, 0x8b, 0x37, 0xe8, 0xb0, 0x0f}},
	{0x00, 0x00, 0x00, 0x00},
	0x40,
	{0x62, 0xda, 0x93, 0x4f, 0xdc, 0xed, 0x17, 0x59, 0x76, 0x17, 0x9a, 0x6a, 0xd0, 0x5e, 0x1e, 0x76, 0x4a, 0x60, 0xa2,
     0x00, 0x00, 0x00, 0x00, 0xc1, 0x55, 0x4f, 0x25, 0x8c, 0x3e, 0xdd, 0xaa, 0x9f, 0xb8, 0xe4, 0x2e, 0xa0, 0xb2, 0xc6,
     0x03, 0x0a, 0xdb, 0xb1, 0xb1, 0xb5, 0xac, 0x11, 0x35, 0xc0, 0x26, 0x3b, 0xb9, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x7c, 0xf1, 0x13, 0x2f, 0x41, 0x15, 0xba, 0x9f, 0xcd, 0x9f, 0x47, 0x59, 0xd2, 0xf9, 0xee, 0x6b, 0x12,
     0x03, 0x72, 0xd0, 0x12, 0x03, 0x72, 0xd0, 0x17, 0x7d, 0x85, 0x54, 0x28, 0xf7, 0xac, 0xd8},
	{0x00000000, 0x00000000, 0x00000000}};
#elif defined(VERSION_BW1W130)
static SafeDiscRecord LoadingFrameTextRecord = {
	{{0xdb, 0xf4, 0x92, 0xff, 0xce, 0xe3, 0x82, 0x81, 0x45, 0x29, 0x11, 0x7e,
      0x89, 0x52, 0x37, 0x03, 0xce, 0x7b, 0x26, 0x85, 0x17, 0xa5, 0x51, 0x07}},
	{0x00, 0x00, 0x00, 0x00},
	0x59,
	{0xce, 0x40, 0x89, 0x9f, 0xf7, 0x73, 0x0b, 0xe1, 0x00, 0x4d, 0x8d, 0x2a, 0x4a, 0x9c, 0x0f, 0x6e, 0x73, 0x8f, 0x91,
     0x00, 0x00, 0x00, 0x00, 0x81, 0x8c, 0x88, 0x17, 0xf4, 0xc5, 0xa9, 0x95, 0x3f, 0xef, 0xd8, 0x17, 0xe0, 0x5d, 0x3a,
     0x04, 0x5a, 0xec, 0x0d, 0x99, 0xc5, 0x41, 0xa5, 0x1b, 0x08, 0x6b, 0x54, 0x9c, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x11, 0x85, 0xfe, 0x93, 0x55, 0x00, 0xc2, 0x63, 0x42, 0x08, 0x95, 0x30, 0xfc, 0x9b, 0x33, 0x9a, 0xaa,
     0x62, 0x7d, 0xa8, 0xaa, 0x62, 0x7d, 0xa8, 0xe7, 0x8b, 0x6c, 0x2a, 0x30, 0xb5, 0x9f, 0xac},
	{0x00000000, 0x00000000, 0x00000000}};
#elif defined(VERSION_BW1WCI)
static SafeDiscRecord LoadingFrameTextRecord = {
	{{0x43, 0x43, 0xc3, 0x2f, 0xdb, 0x8f, 0x46, 0x2f, 0x86, 0x72, 0x00, 0x5f,
      0x29, 0xc0, 0x1f, 0x8f, 0x0e, 0x0d, 0x0d, 0xbf, 0x4f, 0x50, 0xd0, 0xee}},
	{0x00, 0x00, 0x00, 0x00},
	0xd0,
	{0xd6, 0x56, 0x4e, 0x19, 0x1a, 0x1a, 0x7e, 0x5a, 0x7d, 0xfd, 0xad, 0x9f, 0xa0, 0xa0, 0xdd, 0xe1, 0xe3, 0x63, 0x0d,
     0x24, 0xd3, 0xe1, 0x3d, 0x87, 0x63, 0xbc, 0x6c, 0xae, 0xf3, 0x0e, 0x9c, 0x00, 0x00, 0x00, 0x00, 0xf0, 0x09, 0x98,
     0xff, 0x73, 0x77, 0xf7, 0x2b, 0xb6, 0xba, 0xba, 0x5b, 0x90, 0x38, 0xac, 0x03, 0x35, 0x41, 0x41, 0xbb, 0x9f, 0x8d,
     0x12, 0xeb, 0xdc, 0xc7, 0xc7, 0x1a, 0x01, 0x55, 0xe8, 0x4a, 0x10, 0x00, 0x00, 0x00, 0x74, 0x69, 0xf5, 0xe1, 0xda,
     0xc5, 0x6f, 0x97, 0x75, 0x78, 0xbe, 0x9c, 0x2b, 0x4e, 0x8c, 0xa2, 0x97, 0x18, 0x79, 0x9e, 0x58, 0xcb, 0x94, 0xe3},
	{0x00000000, 0x00000000}};
#endif
int                     GGame::PacketTimeHistory[10];
unsigned long           GGame::IncomingQueueHistory[100];
uint32_t                GGame::NetworkTurnsThisFrame;
bool                    GGame::RenderLoopEnabled = true;
CreatureDanceLineInput* GGame::CreatureDanceLineIn;
LHMail*                 GGame::Mail;
bool                    GGame::InternetAvailable;
LH_KEY                  AssertionKey;
bool                    AssertionKeyCapture;
bool                    GGame::Initialising;
int                     GGame::LoadingFrameEnabled;
int                     GGame::FootballEnabled;
int                     GGame::VideoPreviousPause;
static MMRESULT         VideoTimer;
#ifndef VERSION_BW1WCI
static LH_AudioBank* VideoMusicBank;
#endif
static bool32_t VideoMusicStarted;
int             GGame::VideoFramesReady;
int             GGame::VideoFinished;
bool            VideoUnskippable;
int             GSetup::MPDebugLoadState;
char* const     GGame::NetworkApplication = "Lionhead";
char* const     GGame::NetworkChannel = "Channel";
char* const     GGame::NetworkPassword = "Password";

// BW1W120 0054d610 BW1M119 01017530
void             SetFPU();
void             CheckSquareFunction(int x, int z, RPHolder* holder);
void             AddSpecialRPObjects(RPHolder* holder);
void             InputReset();                           // 005fa000
void             DoLogo();                               // 005fa070
void             ClearTipVideo();                        // 005f3d90
void             ResetLocalGameTimer();                  // 0054c570
LH_RETURN        SendNetworkChecksum(bool full);         // 00635210
void             UninitialiseLiquidParticles();          // 00845c10
void             ResetCameraModeNew3();                  // 00460b20
void             ResetBlockersForClearMap();             // 0060a400
void             InitStaticsValues();                    // 0054a780
void             InitialiseLiquidParticles();            // 00845c00
void             StartTipOfTheDayText();                 // 005f4c90
void             MakeTipVideo();                         // 005f3ce0
bool             BWCheckFeatureIsEnabled(char* feature); // 005259d0
void             ClearAllStuff();                        // 0082aed0
void             ReinitLoadingScreen();
unsigned __int64 GetCreatureFileChecksum();
void             load_variables();
void             InitNetworkDebugFiles();
void             ResetGameStateHook();
void             LoadAllAnimations();
void __stdcall   camera_editor_callback(unsigned long message, unsigned long param_1, unsigned long param_2);
void __stdcall   water_drop_cb(LHPoint& position, float size, unsigned long type);

// Original comparator name; equal team/member keys intentionally collide in the set.
struct LHPlayerPointer_less
{
	bool operator()(LHPlayer* left, LHPlayer* right) const
	{
		return left->TeamNumber * 100u + left->TeamMemberNumber < right->TeamNumber * 100u + right->TeamMemberNumber;
	}
};

void UpdateTurnOffMouseMove()
{
	bool turnOffMouseMove = MouseMoveDisabledByRequest;
	if (GGame::g_game->Initialised && GGame::g_game->MyInterface() != NULL &&
	    GGame::g_game->MyInterface()->IsPlayBack(0))
	{
		turnOffMouseMove = true;
	}
	if (SetupBox::GetCurrentActiveBox() != NULL && SetupBox::Showing)
	{
		turnOffMouseMove = false;
	}
	LHSys::TheSystem.TurnOffMouseMove = turnOffMouseMove;
}

void SetTurnOffMouseMove(bool turn_off)
{
	MouseMoveDisabledByRequest = turn_off;
	UpdateTurnOffMouseMove();
}

void DeleteVideo(bool)
{
	if (GGame::g_game == NULL)
	{
		return;
	}
	if (GGame::g_game->VideoPlayer != NULL)
	{
		delete GGame::g_game->VideoPlayer;
		GGame::g_game->VideoPlayer = NULL;
		++GGame::VideoFinished;
		VideoUnskippable = false;
	}
	if (VideoTimer != 0)
	{
		timeKillEvent(VideoTimer);
	}
	VideoTimer = 0;
	VideoMusicStarted = false;
}

#ifndef VERSION_BW1WCI
void VideoMusicPoll()
{
	if (GGame::g_game->VideoPlayer != NULL && GGame::g_game->VideoPlayer->CurrentFrame > 2 && !VideoMusicStarted &&
	    VideoMusicBank != NULL)
	{
		LH_MusicPlayOptions options;
		options.Bank = VideoMusicBank;
		options.Positional = false;
		options.StartChunk = LH_MUSIC_FIRST_CHUNK;
		options.Loop = false;
		options.FadeIn = true;
		options.Volume = LH_MUSIC_VOLUME_MAX;
		GGlobal::Global.audio->MusicPlay(&options);
		VideoMusicStarted = true;
	}
}

void VideoPoll(bool enter_video_section, bool leave_video_section)
{
	if (enter_video_section)
	{
		EnterVideoSection();
	}
	if (GGame* game = GGame::g_game)
	{
		if (LHVideoPlayer* player = game->VideoPlayer)
		{
			if (player->CurrentFrame > game->VideoFadeEndFrame)
			{
				DeleteVideo(true);
			}
			else if (player->NextFrameReady())
			{
				GGame::g_game->VideoPlayer->UnpackNextFrame();
				VideoMusicPoll();
				++GGame::VideoFramesReady;
			}
		}
	}
	if (leave_video_section)
	{
		LeaveVideoSection();
	}
}

void CALLBACK VideoTimerFunc(UINT timer_id, UINT, DWORD, DWORD, DWORD)
{
	if (timer_id == VideoTimer)
	{
		VideoPoll(true, true);
	}
}

static void LoadAndInitVideo(char* video_path, int fade_seconds)
{
	char path[256];
	char extension[_MAX_EXT];
	char filename[_MAX_FNAME];
	char directory[_MAX_DIR];

	if (!CDFound || (_splitpath(video_path, NULL, directory, filename, extension),
	                 sprintf(path, "%c:\\%s.%s", g_GameDriveCharacter, filename, extension),
	                 LHOSFile::Exists(path) != LH_FILE_RESULT_OK))
	{
		strcpy(path, video_path);
	}

	EnterVideoSection();
	GGame::VideoFinished = false;
	VideoMusicStarted = false;
	if (GGame::g_game != NULL)
	{
		GGame::VideoFramesReady = false;
		if (GGame::g_game->VideoPlayer != NULL)
		{
			DeleteVideo(false);
		}
#if defined(VERSION_BW1W100)
		GGame::g_game->VideoPlayer = new ("C:\\dev\\black\\Game.cpp", 713) LHVideoPlayer;
#elif defined(VERSION_BW1W110)
		GGame::g_game->VideoPlayer = new ("C:\\dev\\Black\\Game.cpp", 725) LHVideoPlayer;
#elif defined(VERSION_BW1W120)
		GGame::g_game->VideoPlayer = new ("C:\\dev\\MP\\Black\\Game.cpp", 726) LHVideoPlayer;
#elif defined(VERSION_BW1W130)
		GGame::g_game->VideoPlayer = new ("D:\\Work\\Games\\dd\\Black\\Game.cpp", 726) LHVideoPlayer;
#endif
		GGame::g_game->VideoPlayer->Init(path, true, false);
		GGame::g_game->VideoFadeEndFrame = GGame::g_game->VideoPlayer->TotalFrames;
		GGame::g_game->VideoFadeStartFrame =
			GGame::g_game->VideoPlayer->TotalFrames - GGame::g_game->VideoPlayer->FrameRate * fade_seconds;

		const int frame_retries = 10;
		for (int i = 0; i < frame_retries; ++i)
		{
			if (GGame::g_game->VideoPlayer->NextFrameReady())
			{
				break;
			}
			if (GGame::g_game->VideoPlayer->Bink != NULL)
			{
				BinkService(GGame::g_game->VideoPlayer->Bink);
			}
			Sleep(0);
		}
	}
	LeaveVideoSection();
	CHECK_PROTECTION_MARKER(LoadAndInitVideoRecord);
}

void StartVideoTimer()
{
	const UINT timer_period_ms = 16;
	const UINT timer_resolution_ms = 5;
	VideoTimer = timeSetEvent(timer_period_ms, timer_resolution_ms, VideoTimerFunc, 0, TIME_PERIODIC);
}
#endif

// BW1W120 0054f3b0 BW1M119 014e1990
// 0054f421 is a continuation in this same frame. Only the internet check is caught.
// TODO: Nonmatching switch/local scheduling and std::map insertion inlining.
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
	GameFlags &= ~(GAME_FLAG_ACTIVATE_CREATURE_DESIRES | GAME_FLAG_PAUSED);
	field_0x59b0 = 0;
	RenderLoadingFrame(true);
	GGlobal::Global.audio->Reset();
	GameOver = false;
	field_0x599d = 0;
	AttributeTest::CreateAttributeArray();
	AttributeTest::CreateBeliefArray();
	remove("physlog.txt");
	InitialiseLiquidParticles();
	DeadTree::Init();
	GGameInfo::Info.MillisecondsPerGameTurn = 100;
	data.InitialRandSeed = RAND_SEED;
	data.RandSeed = RAND_SEED;
	SetFPU();
	RenderLoadingFrame("Setting up players...");
	SetupPlayers();
	RenderLoadingFrame("Setting up data tables...");
	SetupDataTables();
	LandNumber = 0;
	help_profile = HelpProfile::Create();
	help_system = HelpSystem::Create();
	temple = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x10ff) Temple;
	script->Reset(1);
#ifndef VERSION_BW1W100
	FootballEnabled = BWCheckFeatureIsEnabled("football") != 0;
	MusicMoodController::CreatureMusicMoodEnabled = BWCheckFeatureIsEnabled("CreatureMusicMood");
	if (BWCheckFeatureIsEnabled("CreatureDanceLineIn") && CreatureDanceLineIn == NULL)
	{
		CreatureDanceLineIn = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x1113) CreatureDanceLineInput;
		CreatureDanceLineIn->Open();
		if (!CreatureDanceLineIn->Active)
		{
			delete CreatureDanceLineIn;
			CreatureDanceLineIn = NULL;
		}
	}
#endif
	RenderLoadingFrame("Initialising map...");
	if (map.Init(0x200, 0x200, 0) == true)
	{
		map.Initialised = true;
		RenderLoadingFrame("Loading map script...");
		PlayerInfluenceMultiplier = 1.0f;
		TownInfluenceMultiplier = 1.0f;
		camera = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x112a) GCamera(StartCameraCoords);
		if (StartType == GAME_START_TYPE_AUTOSAVE && !GameOSFile::IsAutoSaveValid())
			StartType = GAME_START_TYPE_NEW_GAME;
		SkirmishGame = false;
		GameOverStarted = false;
		LocalPlayerHadCitadel = false;
		switch (StartType)
		{
		case GAME_START_TYPE_LOAD_GAME:
			if (GameOSFile::LoadAllGame(LoadGameFilename))
			{
				StartType = GAME_START_TYPE_LOAD_GAME;
				break;
			}
			goto newGame;
		case GAME_START_TYPE_SKIRMISH: {
			char mapPath[MAX_PATH];
			strcpy(mapPath, WCHAR2CHAR(FrontEnd::SkirmishDialog->MapPath));
			g_game->StartPlaygroundGame(mapPath);
			SkirmishGame = true;
			break;
		}
		case GAME_START_TYPE_AUTOSAVE:
			RenderLoadingFrame(true);
			if (GameOSFile::AutoLoad())
			{
				StartType = GAME_START_TYPE_AUTOSAVE;
				break;
			}
			// Both failed loads use the complete new-game path.
		case GAME_START_TYPE_NEW_GAME:
		newGame:
			StartType = GAME_START_TYPE_NEW_GAME;
			delete camera;
			camera = NULL;
			setup.LoadMapScript();
			OnNewGame();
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
				// LHOSFile reports success (zero) when the file exists.
				if (LHOSFile::Exists(".\\Scripts\\MPDebug.txt") == 0)
					GSetup::MPDebugLoadState = 1;
				if (!GSetup::MPDebugLoadState)
					GSetup::LoadMapFeatures(serverMap.GetMAPFilename("."));
				else
				{
					LHSys::TheSystem.script.Load(".\\Scripts\\MPDebug.txt", GSetup::MapCommands,
					                             GSetup::MapCommandProcess, NULL);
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
			MultiplayerTimeLimit *= 600;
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
			if (((StartCameraCoords.x == 0 && StartCameraCoords.z == 0 && StartCameraCoords.altitude == 0.0f) ||
			     g_game->StartType == GAME_START_TYPE_MULTIPLAYER) &&
			    citadel)
			{
				camera = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x11cc) GCamera(citadel->Pos);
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
				camera = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x11d7) GCamera(StartCameraCoords);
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
		time(&field_0x59ac);
		if ((SkirmishGame || IsMultiplayerGame()) && MyPlayer()->citadel.Get())
		{
			GInterfaceStatus* leader = players[PlayerIndex].GetLeaderInterfaceStatus();
			if (MyInterfaceStatus() == leader)
			{
				SetPacket(PACKET_TYPE_LOAD_MY_CREATURE, MyPlayer()->GetCitadel()->GetCreatureHomePos().MapX(),
				          MyPlayer()->GetCitadel()->GetCreatureHomePos().MapZ(), -1L);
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
			swprintf(FrontEnd::MultiplayerTab->label, L"%s", HelpTextDataBase::MultiplayerTextDatabase.GetHelpText(19));
#endif
			Lobby = MPFEConnectionStatus::Status.IsInternetLobby() ? GAME_LOBBY_INTERNET : GAME_LOBBY_LAN;
			for (GPlayer* player = GetNextPlayer(NULL); player; player = GetNextPlayer(player))
			{
				float alignment = player->StartGameData ? player->StartGameData->Alignment : 0.0f;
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
	LoadingFrameEnabled = 0;
	Initialising = false;
	return false;
}

#if defined(VERSION_BW1W130)
static bool PreserveGloveAtGameStart = true;
#endif

// BW1W120 0054c190 BW1M119 010e7270
void GGame::StartGame()
{
	g_game->GameMode = GAME_MODE_RUNNING;
	if (Init() == true && !ARGS_CONVERT)
	{
		stop_draw_sprite_to_screen();
		Plasma* plasma = FrontEnd::PlasmaBackground;
		if (plasma != NULL)
		{
			// Inlined Plasma::Close(), followed by nonvirtual delete.
			plasma->PinMaterial->texture = NULL;
			plasma->PinTexture->Release();
			delete plasma;
		}
		FrontEnd::PlasmaBackground = NULL;

		// Inlined timer.Reset(0); timer.Start(), as in ResetLocalGameTimer.
		timer.TickCount = GetTickCount();
		timer.ElapsedTime = 0;
		if (timer.SpeedUpFactor != 0.0f)
		{
			timer.SpeedUpFactor2 = timer.SpeedUpFactor;
			unsigned long ticks = GetTickCount() - timer.TickCount;
			timer.ElapsedTime = (int)((float)ticks * timer.SpeedUpFactor + (float)(uint32_t)timer.ElapsedTime);
			timer.TickCount = GetTickCount();
			timer.SpeedUpFactor = 0.0f;
		}
		timer.SpeedUpFactor = 0.00001f;
		float         speed = timer.SpeedUpFactor2;
		unsigned long ticks = GetTickCount() - timer.TickCount;
		timer.ElapsedTime = (int)((float)ticks * timer.SpeedUpFactor + (float)(uint32_t)timer.ElapsedTime);
		timer.TickCount = GetTickCount();
		timer.SpeedUpFactor = speed;
#if defined(VERSION_BW1W130)
		if (!PreserveGloveAtGameStart)
		{
			LHSys::TheSystem.GloveActive = false;
		}
#endif
		Loop();
	}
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

void GGame::StartPlaygroundGame(char* path)
{
	script->Reset(1);
	LoadMap(path);
}

void GGame::SetCreatureDesiresActive(bool32_t active)
{
	const uint32_t activeBit = static_cast<uint32_t>(active) & 1u;
	const uint32_t activationFlag = activeBit * GAME_FLAG_ACTIVATE_CREATURE_DESIRES;
	GameFlags = (GameFlags & ~GAME_FLAG_ACTIVATE_CREATURE_DESIRES) | activationFlag;
}

// BW1W120 005538e0 BW1M119 010e8430
void GGame::OnNewGame()
{
	char path[MAX_PATH];
	path_creator.CheckAndRecreateSaveGamePaths();
	path_creator.GetCurrentGamePath(path);
	ChallengeRoom::CreateChallengeFiles(path);
	path_creator.GetSaveGamePicturesPath(path);
	SaveGameRoom::CreateSaveGameFiles(path);

	bool started = false;
	if (g_game->script != NULL && GScript::ScriptsLoaded
#ifdef VERSION_BW1WCI
	    && !(g_game->GameFlags & GAME_FLAG_PAUSED)
#endif
	)
	{
#ifdef VERSION_BW1WCI
		const int isle_land_number = 10;
#endif
		const int first_campaign_land = 1;
		if (g_game->LandNumber == first_campaign_land)
		{
			if (g_game->script->StartScript("LandControlAll"))
			{
				started = true;
			}
		}
#ifdef VERSION_BW1WCI
		else if (g_game->LandNumber == isle_land_number)
		{
			if (g_game->script->StartScript("IsleControl"))
			{
				started = true;
			}
		}
#endif
	}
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

#ifndef VERSION_BW1W130
void GGame::ReadRegistrySettings()
{
	unsigned long autoSave;
	if (LHNetGetCurrentProfileUlong("AUTOSAVE", &autoSave) != LH_OK)
	{
		GameFlags |= GAME_FLAG_AUTO_SAVE_ENABLED;
	}
	else
	{
		GameFlags = (GameFlags & ~GAME_FLAG_AUTO_SAVE_ENABLED) | ((autoSave & 1u) * GAME_FLAG_AUTO_SAVE_ENABLED);
	}
}
#endif

#if defined(VERSION_BW1W110) || defined(VERSION_BW1W120) || defined(VERSION_BW1W130) || defined(VERSION_BW1WCI)
GPlayer* GGame::GetWinningPlayer()
{
	if (GetNumberOfPlayersThatHaveLost() != GetNoPlayers() - 1)
	{
		return NULL;
	}
	for (GPlayer* player = GetNextActivePlayer(NULL); player != NULL; player = GetNextActivePlayer(player))
	{
		if ((player->type == PLAYER_TYPE_HUMAN || player->type == PLAYER_TYPE_COMPUTER) && !player->HasLost)
		{
			return player;
		}
	}
	return NULL;
}
#endif

unsigned long GGame::GetNumberOfPlayersThatHaveLost()
{
	unsigned long count = 0;
	for (GPlayer* player = GetNextActivePlayer(NULL); player != NULL; player = GetNextActivePlayer(player))
	{
		if ((player->type == PLAYER_TYPE_HUMAN || player->type == PLAYER_TYPE_COMPUTER) && player->HasLost &&
		    player->player_number < MAX_MULTIPLAYER_PLAYERS)
		{
			++count;
		}
	}
	return count;
}

void GGame::CheckNeedUpdateInfluence(float influence, float last_influence)
{
	const float influenceUpdateThreshold = 0.01f;
	if (static_cast<float>(fabs(influence - last_influence)) > influenceUpdateThreshold)
	{
		NeedUpdateInfluence = 1;
	}
}

// BW1W120 00555270 BW1M119 0151aec0
void GGame::ForceNeedUpdateInfluence()
{
	NeedUpdateInfluence = 1;
}

// BW1W120 00555280 BW1M119 01091800
void GGame::Update3DInfluence()
{
	if (NeedUpdateInfluence && data.GameTurn % 10 == 0)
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
		NeedUpdateInfluence = 0;
	}
}

// BW1W120 0054ae20 BW1M119 015a07b0
void PauseGame(int pause)
{
	// Mac confirms unsigned-to-float conversion; MSVC optimizes the elapsed add to signed FIADD.
	if (pause != ((GGame::g_game->GameFlags & GAME_FLAG_PAUSED) != 0))
	{
		if (GGame::g_game->network.session->IsSinglePlayer())
		{
			uint32_t flags = GGame::g_game->GameFlags;
			// Replace only the pause bit with its complement, preserving the other flags.
			GGame::g_game->GameFlags = flags ^ ((~flags ^ flags) & GAME_FLAG_PAUSED);
			LHTimer& timer = GGame::g_game->timer;
			if (GGame::g_game->GameFlags & GAME_FLAG_PAUSED)
			{
				if (timer.SpeedUpFactor != 0.0f)
				{
					timer.SpeedUpFactor2 = timer.SpeedUpFactor;
					unsigned long ticks = GetTickCount() - timer.TickCount;
					timer.ElapsedTime = (int)((float)ticks * timer.SpeedUpFactor + (float)(uint32_t)timer.ElapsedTime);
					timer.TickCount = GetTickCount();
					timer.SpeedUpFactor = 0.0f;
				}
			}
			else
			{
				timer.SpeedUpFactor = 0.00001f;
				float         speed = timer.SpeedUpFactor2;
				unsigned long ticks = GetTickCount() - timer.TickCount;
				timer.ElapsedTime = (int)((float)ticks * timer.SpeedUpFactor + (float)(uint32_t)timer.ElapsedTime);
				timer.TickCount = GetTickCount();
				timer.SpeedUpFactor = speed;
			}
		}
	}
}

void GGame::Draw()
{
	GArena::DrawAll();
	if (!g_game->ShowBeliefValues)
	{
		return;
	}

	const long          barWidth = 96;
	const long          barHeight = 12;
	const unsigned long cheatFlashPeriod = 20;
	const float         townBeliefRange = 50.0f;
	const float         alignment = MyPlayer()->GetAlignmentValue();
	LH3DColor           background(202, 202, 68, 202);
	LHRegion            alignmentBar(0, LHSys::GetScreen().Height() - barHeight, barWidth, barHeight);
	if ((MyPlayer()->AllMagicEnabled || MyPlayer()->ShowCheatIndicator || MyPlayer()->CheatOn) &&
	    g_game->data.GetGameTurn() % cheatFlashPeriod >= cheatFlashPeriod / 2)
	{
		background.Set(68, 255, 0, 0);
	}
	BackgroundBox::Draw(&alignmentBar, &background, false);

	const long markerX = alignmentBar.X1() - static_cast<long>((alignment + 1.0f) * 0.5f * -barWidth);
	LHRegion   alignmentMarker(markerX, alignmentBar.Y1(), 2, alignmentBar.Height());
	LH3DColor  black(0, 0, 0, 255);
	BackgroundBox::Draw(&alignmentMarker, &black, false);

	MapCoords cameraPosition = g_game->camera->Pos;
	Abode*    abode = GUtils::FindClosestAbode(cameraPosition, TRIBE_TYPE_NONE, false, false, true);
	if (abode == NULL)
	{
		return;
	}
	Town* nearbyTown = abode->GetTown();
	if (nearbyTown == NULL || !(GUtils::GetDistanceInMetres(cameraPosition, abode->Pos) < townBeliefRange))
	{
		return;
	}
	GPlayer* townOwner = nearbyTown->GetPlayer();
	if (townOwner == NULL)
	{
		return;
	}

	MyPlayer()->GetAlignmentValue();
	LHRegion  beliefBar(LHSys::GetScreen().Width() - barWidth, LHSys::GetScreen().Height() - barHeight, barWidth,
	                    barHeight);
	LH3DColor beliefBackground(202, 202, 68, 202);
	BackgroundBox::Draw(&beliefBar, &beliefBackground, false);

	float   fullScale = nearbyTown->GetBeliefNeededToConvertTown(townOwner);
	uint8_t ownerIndex = static_cast<uint8_t>(nearbyTown->GetPlayer()->GetPlayerNumber());
	if (ownerIndex >= _PLAYER_NAME_COUNT)
	{
		return;
	}
	GPlayer* owner = g_game->GetPlayer(static_cast<uint32_t>(ownerIndex));
	fullScale += fullScale;
	float    ownerBelief = min(nearbyTown->belief.GetBeliefInPlayer(ownerIndex), fullScale);
	LHRegion portion = beliefBar;
	portion.end.x = portion.X1() + static_cast<long>(ownerBelief / fullScale * beliefBar.Width()) - 1;
	LH3DColor ownerColor = owner->GetPlayer3DColor();
	BackgroundBox::Draw(&portion, &ownerColor, false);

	float   highestOtherBelief = 0.0f;
	uint8_t otherIndex;
	for (unsigned long index = 0; index < _PLAYER_NAME_COUNT; ++index)
	{
		if (nearbyTown->belief.GetBeliefInPlayer(index) > highestOtherBelief && index != ownerIndex)
		{
			otherIndex = static_cast<uint8_t>(index);
			highestOtherBelief = nearbyTown->belief.GetBeliefInPlayer(index);
		}
	}
	if (highestOtherBelief > 0.0f)
	{
		GPlayer* other = g_game->GetPlayer(static_cast<uint32_t>(otherIndex));
		float    belief = min(nearbyTown->belief.GetBeliefInPlayer(otherIndex), fullScale);
		portion.end.x = portion.X1() + static_cast<long>(belief / fullScale * beliefBar.Width());
		LH3DColor otherColor = other->GetPlayer3DColor();
		BackgroundBox::Draw(&portion, &otherColor, false);
	}

	portion = beliefBar;
	portion.start.x += beliefBar.Width() / 2;
	portion.end.x = portion.start.x + 1;
	LH3DColor midpointColor(0, 0, 0, 255);
	BackgroundBox::Draw(&portion, &midpointColor, false);
}

// BW1W120 005537f0 BW1M119 01367db0
void GGame::SetSpeed(float speed)
{
	// As in PauseGame, unsigned source conversion produces signed FIADD with the original MSVC.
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

// BW1W120 0054af60 BW1M119 013c9950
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

// BW1W120 0054afb0 BW1M119 01286b00
void CheckSquareFunction(int x, int z, RPHolder* holder)
{
	if (x < 0 || x >= LAND_MAP_SIZE || z < 0 || z >= LAND_MAP_SIZE)
	{
		return;
	}
	JustMapXZ mapPos(static_cast<unsigned short>(x), static_cast<unsigned short>(z));
	if (!mapPos.InBounds())
	{
		return;
	}

	bool avoidWater = holder->Follow == NULL;
	for (int dx = -1; dx < 2; ++dx)
	{
		int cellX = x + dx;
		if (cellX < 0 || cellX >= LAND_MAP_SIZE)
		{
			continue;
		}
		for (int dz = -1; dz < 2; ++dz)
		{
			int cellZ = z + dz;
			if (cellZ < 0 || cellZ >= LAND_MAP_SIZE)
			{
				continue;
			}
			int terrainType = LandAvoid[cellZ][cellX];
#ifdef VERSION_BW1WCI
			const int terrainTypeMask = 7;
			terrainType &= terrainTypeMask;
#endif
			if (terrainType == LAND_AVOID_TYPE_EDGE || (avoidWater && terrainType == LAND_AVOID_TYPE_WATER))
			{
				const float halfCellWidth = LAND_CELL_SIZE * 0.5f;
				const float terrainObstacleRadius = 7.1f;
				Point2D     centre(cellX * LAND_CELL_SIZE + halfCellWidth, cellZ * LAND_CELL_SIZE + halfCellWidth);
				holder->AddObject(-1, centre, terrainObstacleRadius, 0);
			}
		}
	}
	MapCell*        cell = mapPos.ToMap();
	Creature*       creature = avoidWater ? NULL : reinterpret_cast<Creature*>(holder->Follow->Context);
	MapCellIterator iter = cell->GetFirstIterator();
	while (iter.object != NULL)
	{
		if (
#ifdef VERSION_BW1WCI
			(creature == NULL || creature->Navigation) &&
#endif
			iter.object->CreatureMustAvoid(creature) &&
			holder->SquareDoesNotContain(reinterpret_cast<intptr_t>(iter.object), x, z))
		{
			iter.object->AddToRoutePlan(holder, creature, 0, NULL);
		}
		iter.object = iter.object->GetMapChild(*iter.cell);
		iter.MoveToMobileObsIfNeededAndPoss();
	}
}

// BW1W120 0054ef40 BW1M119 0117b9a0
uint32_t GGame::InitOneTimeOnly()
{
	Report3D__FPCce("InitOneTimeOnly\n");
#ifdef VERSION_BW1WCI
	LoadingFrameEnabled = 1;
#endif
#ifndef VERSION_BW1W100
	settings->ParseConfigFile(NULL);
#endif
	RenderLoadingFrame(true);
	key_buffer.Init(0x80);
	Report3D__FPCce("LoadTextScript\n");
	RenderLoadingFrame(true);
#ifdef VERSION_BW1WCI
	Report3D__FPCce("CreatureFileCheckSum\n");
#endif
	RenderLoadingFrame(true);
#ifndef VERSION_BW1W100
	MPFEData::CreatureFileChecksum = GetCreatureFileChecksum();
#endif
	Report3D__FPCce("LHNetUseProfile\n");
#ifdef VERSION_BW1WCI
	RenderLoadingFrame(true);
#endif
	LHSys::TheSystem.MessageHook = camera_editor_callback;
	g_water_drop_cb = water_drop_cb;
	LHNetUseProfile(LHNetGetCurrentProfileNameFromRegistry());
	Report3D__FPCce("ReinitLoadingScreen\n");
	RenderLoadingFrame(true);
	ReinitLoadingScreen();
	Report3D__FPCce("EditorPhysics::Load\n");
	RenderLoadingFrame(true);
	EditorPhysics::Load();
	LHResetFPU();
	Report3D__FPCce("GSpookyVoices\n");
	RenderLoadingFrame(true);
	GSpookyVoices::Init();
	Report3D__FPCce("GConfirmation\n");
	RenderLoadingFrame(true);
	GConfirmation::Init();
	LHResetFPU();
	Report3D__FPCce("StartupGameInfo\n");
	RenderLoadingFrame(true);
	GGameInfo::Info.CurrentYear = (uint32_t)(int)GGameInfo::Info.GetYear();
	LHResetFPU();
#ifdef VERSION_BW1WCI
	Report3D__FPCce("SetupUtils\n");
#endif
	RenderLoadingFrame(true);
	GUtils::SetupUtils();
	LHResetFPU();
	RenderLoadingFrame(true);
#ifdef VERSION_BW1WCI
	Report3D__FPCce("LoadFiles\n");
#endif
	if (LoadFiles() != 1)
	{
		return 0;
	}
	LHResetFPU();
#ifndef VERSION_BW1WCI
	RenderLoadingFrame("Loading variables...");
#endif
	Report3D__FPCce("load_variables\n");
	load_variables();
	LHResetFPU();
	LHResetFPU();
	RenderLoadingFrame(true);
	Report3D__FPCce("SetupStatics\n");
	GInterface::SetupStatics();
#ifdef VERSION_BW1WCI
	Report3D__FPCce("Initialising PSysGlobal...\n");
	RenderLoadingFrame(true);
#else
	RenderLoadingFrame("Initialising PSysGlobal...");
#endif
	PSysGlobal::InitializeOneTimeOnly();
#ifdef VERSION_BW1WCI
	Report3D__FPCce("...Finished PSysGlobal\n");
	RenderLoadingFrame(true);
#else
	RenderLoadingFrame("...Finished PSysGlobal");
#endif
	dialog_box_options = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x1025) DialogBoxOptions;
	dialog_box_options->Init(780, 500, DialogBoxOptions::ControlCallback);
	dialog_box_options->setup_box->KeysPassThrough = true;
	dialog_box_key_binding = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x102a) DialogBoxKeyBinding;
	dialog_box_key_binding->Init(780, 500, DialogBoxKeyBinding::ControlCallback);
	dialog_box_save_message = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x102e) DialogBoxSaveMessage;
	dialog_box_save_message->Init(500, 250, DialogBoxSaveMessage::ControlCallback);
	IPSpecialDialog::Instance = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x1031) IPSpecialDialog;
	IPSpecialDialog::Instance->Init(700, 250, IPSpecialDialog::ControlCallback);
	control_map = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x1034) ControlMap;
	control_map->LoadDefaults();
#ifdef VERSION_BW1WCI
	Report3D__FPCce("Profile Names\n");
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
	Report3D__FPCce("Player Symbols!\n");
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
	Report3D__FPCce("LHCheckForInternetConnection\n");
#ifdef VERSION_BW1WCI
	RenderLoadingFrame(true);
#endif
	InternetAvailable = LHCheckForInternetConnection(internetOptions);
	Report3D__FPCce("GetNumberOfProfiles\n");
#ifdef VERSION_BW1WCI
	RenderLoadingFrame(true);
#endif
	if (InternetAvailable == true && PlayerProfile::GetNumberOfProfiles() > 0)
	{
		char userPath[256];
		memset(userPath, 0, sizeof(userPath));
		path_creator.UpdateCurrentProfile();
		path_creator.GetCurrentUserPath(userPath);
		if (path_creator.field_0x21c != NULL && path_creator.field_0x21c[0] != '\0')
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
	Report3D__FPCce("SpecialVillager::InitOnStartup\n");
	RenderLoadingFrame(true);
#endif
	SpecialVillager::InitOnStartup();
#ifdef VERSION_BW1WCI
	Report3D__FPCce("InitNetworkDebugFiles\n");
	RenderLoadingFrame(true);
#endif
	InitNetworkDebugFiles();
#ifdef VERSION_BW1WCI
	Report3D__FPCce("GLandBalance::Init\n");
	RenderLoadingFrame(true);
#endif
	GLandBalance::Init();
#ifdef VERSION_BW1WCI
	Report3D__FPCce("GameHeapStore\n");
	RenderLoadingFrame(true);
#endif
	Base::ObjectHeapStore->Store();
#ifdef VERSION_BW1WCI
	LoadingFrameEnabled = 0;
#endif
	return 1;
}

// BW1W120 0054ff80 BW1M119 010a2a00
void GGame::KeyHandler(unsigned short message, LH_KEY key, unsigned short modifier, unsigned short param_4,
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

// BW1W120 00550080 BW1M119 0149ac40
void GGame::UnfinishInitialisation()
{
	GGlobal::Global.audio->ReleaseAtmosSoundBanks();
	Windmill::Close();
	LHSys::TheSystem.mouse.DrawCallback = NULL;
	LHSys::TheSystem.mouse.CallbackArg1 = NULL;
	LHSys::TheSystem.keyboard.Callback = NULL;
	LHSys::TheSystem.keyboard.CallbackContext = NULL;
	if (MyInterface() != NULL)
	{
		MyInterface()->MessageBuffers.FreeMsgBuffer();
	}
}

// BW1W120 00550110 BW1M119 010d8f80
void GGame::FinishInitialisation()
{
	if (MyInterface() != NULL)
	{
		GInterface* playerInterface = MyInterface();
		playerInterface->MessageBuffers.Init(64);
	}
	LHSys::TheSystem.keyboard.Callback = KeyHandler;
	LHSys::TheSystem.keyboard.CallbackContext = NULL;
	LHSys::TheSystem.mouse.DrawCallback = MouseHandler;
	LHSys::TheSystem.mouse.CallbackArg1 = NULL;
	Windmill::Open();
	GGlobal::Global.audio->InitAtmos();
}

void GGame::CreateMeshPack()
{
	LH3DMesh::CreatePack();
}

void LoadAllAnimations()
{
	enum LH3D_ANIM_SOUND_EVENT_TYPE
	{
		LH3D_ANIM_SOUND_EVENT_PLAY_SOUND,
	};

	LH3DAnim::CreatePack();
	LH3DAnim::g_pack->Anims[ANM_P_OUT_OF_PRAY]->Flags &= ~LH3D_ANIM_FLAG_CYCLIC;
	for (int index = 0; index < MAX_COUNT_3D_ANIMS; ++index)
	{
		LH3DAnim::GetPackedAnim(index)->SoundType = 0;
	}

	FILE* file = fopen("data\\SmallSounds.SAS", "rt");
	if (file != NULL)
	{
		int  hasSoundTypes;
		char name[0x80];
		fscanf(file, "%d", &hasSoundTypes);
		bool reachedEnd = false;
		while (!reachedEnd)
		{
			fscanf(file, "%s", name);
			if (!strcmp(name, "END"))
			{
				reachedEnd = true;
				continue;
			}
			LH3DAnim* animation = NULL;
			int       soundType;
			if (!hasSoundTypes)
			{
				soundType = 0;
			}
			else
			{
				fscanf(file, "%d", &soundType);
			}
			for (int index = 0; index < MAX_COUNT_3D_ANIMS && animation == NULL; ++index)
			{
				LH3DAnim* candidate = LH3DAnim::GetPackedAnim(index);
				if (!strcmp(name, candidate->name))
				{
					animation = candidate;
					animation->SoundType = soundType;
				}
			}

			int hasNext = 1;
			do
			{
				int frame;
				int sound;
				int variation;
				fscanf(file, "%d %d %d %d", &frame, &sound, &variation, &hasNext);
				if (animation != NULL)
				{
					LH3DAnimSound* event = NEW(4881) LH3DAnimSound;
					if (event != NULL)
					{
						event->EventType = LH3D_ANIM_SOUND_EVENT_PLAY_SOUND;
						event->Frame = frame;
						event->Sound = sound;
						event->Variation = variation;
						event->Next = animation->Sounds;
					}
					animation->Sounds = event;
				}
			} while (hasNext);
		}
		fclose(file);
	}
}

// BW1W120 00550390 BW1M119 01509420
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

// BW1W120 00550820
int GGame::MyPlayerID(unsigned long user_id)
{
	for (unsigned long i = 0; i < 8; ++i)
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

// BW1W120 00550780 BW1M119 010c8970
void GGame::Dump()
{
	for (unsigned int i = 0; i < 8; ++i)
	{
		GetPlayer(i)->Dump();
	}
	map.Dump();
	GameLists.Dump();
}

// BW1W120 005507d0
void GGame::LoopThroughPlayers()
{
	for (GPlayer* player = GetNextPlayer(NULL); player != NULL; player = GetNextPlayer(player))
	{
	}
}

// BW1W120 005509e0 BW1M119 0100e8b0
GPlayer* GGame::GetPlayerFromReal(unsigned long player_id)
{
	if (player_id >= 8)
	{
		return NULL;
	}
	return &players[RealPlayerMap[player_id]];
}

// BW1W120 00550a10
GInterface* GGame::GetPlayerInterfaceFromReal(unsigned long player_id)
{
	if (player_id >= 8)
	{
		return NULL;
	}
	return GetPlayerFromReal(player_id)->GetRealInterface(player_id);
}

void ResetGameStateHook() {}

void InitNetworkDebugFiles() {}

// BW1W120 005557a0 BW1M119 010cc4c0
void GGame::ResetState()
{
	data.Reset();
	if (network.session != NULL)
	{
		network.session->EmptyEventQ();
	}
	GNetwork::ResetStateDebug();
	ResetGameStateHook();
	InitNetworkDebugFiles();
}

uint32_t GGame::MouseHandler(void*, LH_MOUSE_EVENT_TYPE event, unsigned long, unsigned long time_since_move)
{
	if (event != LH_MOUSE_EVENT_TYPE_0x4)
	{
		const unsigned long redraw_events = 0x3bd;
		if ((event & redraw_events) ||
		    ((event & LH_MOUSE_EVENT_TYPE_0x2) && LHSys::GetMouse().AnimType != LH_ANIMATE_TYPE_0x0))
		{
			return false;
		}
		return true;
	}
	const long elapsed = static_cast<long>(time_since_move);
	if (elapsed <= 0)
	{
		return true;
	}

	static long elapsed_mouse_move_time;
	elapsed_mouse_move_time += elapsed;
	if (g_game->MyInterface() && !g_game->MyInterface()->IsPlayBack(SCRIPT_TASK_NONE) && elapsed_mouse_move_time > 28 &&
	    g_game && g_game->IsAvailable())
	{
		elapsed_mouse_move_time = 0;
		g_game->Mouse.ProcessPosition();
	}
	return false;
}

// BW1W120 00550410 BW1M119 01567850
void GGame::SetupPlayers()
{
	LHPlayer* player = NULL;
	if (network.Open(WCHAR2CHAR(player_info.NetworkName), NetworkApplication, NetworkChannel, NetworkPassword) ==
	    LH_ERROR)
	{
		return;
	}
	NeutralPlayerIndex = PLAYER_NAME_NEUTRAL;
	GetNeutralPlayer()->Init(PLAYER_TYPE_NEUTRAL, NeutralPlayerIndex,
	                         HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_74),
	                         NeutralPlayerIndex);
	field_0x205a5c = 0;
	while ((player = network.session->GetNextPlayer(player)) != NULL)
	{
		++field_0x205a5c;
		if (!g_game->IsMultiplayerGame())
		{
			player->TeamNumber = player->PlayerId + 1;
			player->TeamMemberNumber = 1;
		}
		if (player->GetUserID() == network.session->GetUserID())
		{
			g_game->field_0x205a5a = (uint8_t)player->PlayerId;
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
	     std::advance(it, 1))
	{
		player = *it;
		if (player->TeamNumber == 0)
		{
			RealPlayerMap[player->PlayerId] = PLAYER_NAME_PLAYER_SEVEN;
			players[PLAYER_NAME_PLAYER_SEVEN].InitReal(player, PLAYER_NAME_PLAYER_SEVEN);
		}
		else
		{
			RealPlayerMap[player->PlayerId] = (uint8_t)(player->TeamNumber - 1);
			// Only the argument and map entry truncate; indexing uses the full team number.
			players[player->TeamNumber - 1].InitReal(player, (uint8_t)(player->TeamNumber - 1));
		}
	}
	for (unsigned int i = 0; i < 7; ++i)
	{
		char playerName[200];
		sprintf(playerName, "Player[%d]", i + 1);
		if (players[i].GetNextInterfaceStatus(NULL) == NULL)
		{
			players[i].Init(PLAYER_TYPE_INACTIVE, static_cast<uint8_t>(i), CHAR2WCHAR(playerName),
			                static_cast<uint8_t>(i));
		}
	}
}

static_assert(offsetof(LHPlayer, PlayerId) == 0x174, "LHPlayer ID offset");
static_assert(offsetof(LHPlayer, TeamMemberNumber) == 0x1f4, "LHPlayer member offset");
static_assert(offsetof(LHPlayer, TeamNumber) == 0x1f8, "LHPlayer team offset");
static_assert(offsetof(LHSession, Players) == 0x90, "LHSession player list offset");
static_assert(offsetof(LHConnection, NetUser) == 0x88, "LHConnection user offset");
static_assert(offsetof(GPlayerInfo, NetworkName) == 0x50, "GPlayerInfo network name offset");
#if defined(VERSION_BW1W100)
static_assert(offsetof(LHSys, MessageHook) == 0x6e4c, "LHWin message callback offset");
#elif defined(VERSION_BW1W130)
static_assert(offsetof(LHSys, MessageHook) == 0x70dc, "LHWin message callback offset");
#else
static_assert(offsetof(LHSys, MessageHook) == 0x70cc, "LHWin message callback offset");
#endif

void __stdcall GameOverBoxCallback(int message, SetupBox*, SetupControl*, int control_id, int)
{
	if (message != SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		return;
	}
	DialogBoxBase::RestoreSetupBox();
	if (control_id == SETUP_MESSAGE_BOX_ID_OK)
	{
		DialogBoxBase::HideAll();
		SetupBox::UpdateWantKey();
		SetupBox::Showing = false;
		FrontEnd::SetCursorOff();
		CurrentRoom = TEMPLE_ROOM_SAVE_GAME;
		GGame::g_game->GoInsideCitadel(TEMPLE_ROOM_SAVE_GAME, false);
		CurrentRoom = TEMPLE_ROOM_SAVE_GAME;
	}
	else if (control_id == SETUP_MESSAGE_BOX_ID_YES)
	{
		GGame::g_game->GameMode = GAME_MODE_NEW_GAME;
	}
	else if (control_id == SETUP_MESSAGE_BOX_ID_NO && GGame::g_game->ViewMode != GAME_VIEW_MODE_INSIDE_CITADEL)
	{
		PauseGame(false);
	}
}

// BW1W120 0054b240 BW1M119 010ccb00
GGame::GGame()
{
	config = NULL;
	temple = NULL;
	SavingMap = false;
	StartType = GAME_START_TYPE_AUTOSAVE;
	GameMode = GAME_MODE_RUNNING;
	InitializeCriticalSection(&VideoTimerSection);
	InitializeCriticalSection(&LHVideoPlayer::CriticalSection);
	LH3DRender::RegisterFinishFrameCallback(0x8000, true, LHVideoPlayer::thedraw, NULL);
	CPController::Init();
	LHSys::TheSystem.keyboard.Callback = KeyHandler;
	LHSys::TheSystem.keyboard.CallbackContext = NULL;
	SystemExit = false;
	ClearVariables();
	GWater::InitialiseCircles();
	field_0x2502e8 = 0;
	field_0x2502ec = 0;
	field_0x205d3c = 0;
	SoundMap = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x3fe) GSoundMap;
	help_system = NULL;
	help_profile = NULL;
	script = GScript::Create();
	gesture_system_data_list = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x404) GestureSystemDataList;
	gesture_system_data = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x405) GestureSystemData;
	gesture_system = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x406) GestureSystem;
	gesture_system_result = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x407) GestureSystemResult;
#ifndef VERSION_BW1W100
	settings = new ("C:\\dev\\MP\\Black\\Game.cpp", 0x408) Settings;
#endif
	((LH3DMapCoords&)StartCameraCoords).SetToZero();
	FlyByFilename[0] = 0;
	PendingMapFeaturesFile = NULL;
	PlayerInfluenceMultiplier = 1.0f;
	TownInfluenceMultiplier = 1.0f;
	DanceLight::InitialiseBitmaps();
	RPHolder::InitialiseSystem(CheckSquareFunction, AddSpecialRPObjects);
	GameFlags |= GAME_FLAG_AUTO_SAVE_ENABLED;
	AutoSaved = false;
	LandNumber = 0;
	RenderTime = 0;
	RenderTimeInc = 0;
	climate = NULL;
	field_0x59a4 = 1;
	field_0x205d34 = 50;
}

GBaseInfo* TerrainMapInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = ARRAY_SIZE(type_info);
	return type_info;
}

#ifndef VERSION_BW1W100
GlobalGameLists::~GlobalGameLists()
{
	DeleteAll();
}
#endif

// BW1W120 0054bf20 BW1M119 0111c2b0
#ifdef VERSION_BW1W100
inline void GGame::ClearVariables()
#else
void GGame::ClearVariables()
#endif
{
	NeedUpdateInfluence = 0;
	VideoPlayer = NULL;
	VideoOpacity = 0;
	VideoFadeStartFrame = 0;
	VideoFadeEndFrame = 0;
	field_0x2502c8 = 0;
	RenderLoopIterationsThisTurn = 0;
	help_editor = NULL;
	TotalObjects = 0;
	camera = NULL;
	MapEditorActive = false;
	HelpEditorActive = false;
	PollNetworkAfterGraphics = false;
	PacketBufferLength = 1;
	PacketReadOffset = 0;
	PacketBuffer[0] = 0;
	CreatureLogFile = NULL;
	field_0x2502d4 = NULL;
	TownDesireLogFile = NULL;
	field_0x2502dc = NULL;
	AllocationLogFile = NULL;
	RandomLogFile = NULL;
	GameFlags = GAME_FLAGS_INITIAL_VALUE;
	SkirmishGame = false;
	GameOverStarted = false;
	LocalPlayerHadCitadel = false;
	InstantSaveTurn = 0;
	InstantLoadTurn = 0;
}

// BW1W120 0054bfd0 BW1M119 013c9a40
void GGame::ToBeDeleted(int delete_now)
{
#ifdef VERSION_BW1W130
	if (P5Fingers != NULL)
	{
		delete P5Fingers;
		P5Fingers = NULL;
	}
#endif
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
	fclose(RandomLogFile);
	GWater::g_sprite_circle->Release();
	LHSys::TheSystem.keyboard.Callback = NULL;
	LHSys::TheSystem.keyboard.CallbackContext = NULL;
	CPController::Close();
	EnterVideoSection();
	DeleteVideo(true);
	LH3DRender::RemoveFinishFrameCallback(LHVideoPlayer::thedraw, NULL);
	LeaveVideoSection();
	EnterCriticalSection(&VideoTimerSection);
	LeaveCriticalSection(&VideoTimerSection);
	DeleteCriticalSection(&LHVideoPlayer::CriticalSection);
	DeleteCriticalSection(&VideoTimerSection);
	Flags |= GAME_THING_FLAG_UNAVAILABLE;
	delete help_editor;
	if (config != NULL)
	{
		delete config;
		config = NULL;
	}
}

void RenderLoadingFrame(char*)
{
	RenderLoadingFrame(true);
	LHResetFPU();
	CHECK_PROTECTION_MARKER(LoadingFrameTextRecord);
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
	GBaseInfo* info = GameLists.BaseInfos.Get();
	while (info != NULL)
	{
		GBaseInfo* next = info->next.Get();
		info->next.Set(NULL);
		info = next;
	}
	GameLists.BaseInfos.Clear();
	GameThing::ProcessDeadList(true);
	GInterface::ReleaseStatics();
	ResetGameStateHook();
	return true;
}

// BW1W120 0054ec80 BW1M119 013bd6a0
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
	PlayerProfile::Profile.timestarted += currentTime - field_0x59ac;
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
	for (int i = 0; i < 8; ++i)
	{
		players[i].SetToZero();
		GAlignment* alignment = players[i].alignment;
		alignment->ChangeThisTurn = 0.0f;
		alignment->Value = 0.0f;
	}
	GameThing::ProcessDeadList(1);
	Base::ObjectHeapStore->Restore();
	return 1;
}

// BW1W120 00552bb0 BW1M119 01172c70
void GGame::ClearMap()
{
	LHResetFPU();
	g_game->GameFlags |= GAME_FLAG_CLEARING_MAP;
	GameFlags &= ~(GAME_FLAG_SHOW_VILLAGER_NAMES | GAME_FLAG_SHOW_VILLAGER_INFO);
	GameOverStarted = false;
	LocalPlayerHadCitadel = false;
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
	// The coordinate setters are inlined here, unlike the constructor's SetToZero call.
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
		const uint32_t playerIndex = PlayerIndex;
		Creature*      creature = players[playerIndex].GetCreature();
		if (creature->ConfinedCreatures.count > 0)
		{
			Creature* tyke = creature->ConfinedCreatures.GetHead();
			if (tyke != NULL)
			{
				sprintf(mindPath, ".\\Scripts\\CreatureMind\\T%s",
				        players[playerIndex].GetLeaderInterfaceStatus()->GetInterface()->player->UserFilename);
				tyke->mind->SaveMind(mindPath, false);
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
	for (int i = 0; i < 8; ++i)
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

static_assert(sizeof(GPacket) == 0x110, "GPacket size is incorrect");
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
static_assert(offsetof(GGame, PacketBufferLength) == 0x5978, "Packet length offset is incorrect");
#elif defined(VERSION_BW1W100) || defined(VERSION_BW1W110)
static_assert(offsetof(GGame, PacketBufferLength) == 0x1a38, "Packet length offset is incorrect");
#endif
static_assert(sizeof(GNetwork) == 0x30, "GNetwork size is incorrect");
static_assert(sizeof(GTerrainMap) == 0x4a130, "GTerrainMap size is incorrect");
static_assert(sizeof(GSoundMap) == 0x110, "GSoundMap size is incorrect");
static_assert(sizeof(GestureSystemDataList) == 0x10, "GestureSystemDataList size is incorrect");
static_assert(sizeof(GestureSystemData) == 0x65c, "GestureSystemData size is incorrect");
static_assert(sizeof(GestureSystem) == 0xc98, "GestureSystem size is incorrect");
static_assert(sizeof(GestureSystemResult) == 0xc, "GestureSystemResult size is incorrect");
#ifdef VERSION_BW1WCI
static_assert(sizeof(Settings) == 0x208, "Settings size is incorrect");
#else
static_assert(sizeof(Settings) == 0x104, "Settings size is incorrect");
#endif
static_assert(offsetof(CreatureDanceLineInput, Analysis) == 0x28, "Line-input prefix offset is incorrect");
static_assert(offsetof(Dance, next) == 0xec, "Dance link offset is incorrect");
static_assert(sizeof(Dance) == 0x12c, "Dance size is incorrect");
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
static_assert(offsetof(GGame, field_0x59ac) == 0x59ac, "Game start-time offset is incorrect");
#elif defined(VERSION_BW1W100) || defined(VERSION_BW1W110)
static_assert(offsetof(GGame, field_0x59ac) == 0x1a68, "Game start-time offset is incorrect");
#endif
static_assert(offsetof(GInterfaceMessage, Collide) == 0xc, "Message collision offset is incorrect");
static_assert(offsetof(GInterfaceMessageBuffer, Messages) == 8, "Message array offset is incorrect");
static_assert(sizeof(GInterfaceMessageBuffer) == 0x14, "Message buffer size is incorrect");
static_assert(offsetof(LHSys, mouse) + offsetof(LHMouse, DrawCallback) == 0x1c8, "Mouse callback offset is incorrect");
static_assert(offsetof(LHSys, mouse) + offsetof(LHMouse, CallbackArg1) == 0x314, "Mouse context offset is incorrect");

#ifdef VERSION_BW1WCI
static_assert(sizeof(GGlobal) == 0x2d504, "GGlobal size is incorrect");
static_assert(offsetof(GGlobal, EditorMode) == 0x2d2b0, "GGlobal editor mode offset is incorrect");
static_assert(offsetof(GGlobal, Editor) == 0x2d2e8, "GGlobal editor pointer offset is incorrect");
#else
static_assert(sizeof(GGlobal) == 0x2d91c, "GGlobal size is incorrect");
static_assert(offsetof(GGlobal, EditorMode) == 0x2d2ac, "GGlobal editor mode offset is incorrect");
static_assert(offsetof(GGlobal, Editor) == 0x2d2e4, "GGlobal editor pointer offset is incorrect");
#endif
static_assert(sizeof(Prss) == 0x10, "Prss size is incorrect");
#ifdef VERSION_BW1WCI
static_assert(offsetof(GDebug, CellBoxes) == 0x2d2a4, "GDebug CellBoxes offset is incorrect");
static_assert(sizeof(GDebug) == 0x2d2ac, "GDebug size is incorrect");
#else
static_assert(offsetof(GDebug, CellBoxes) == 0x2d2a0, "GDebug CellBoxes offset is incorrect");
static_assert(sizeof(GDebug) == 0x2d2a8, "GDebug size is incorrect");
#endif
static_assert(offsetof(GPlayer, interfaces) == 0x14, "GPlayer interfaces offset is incorrect");
static_assert(offsetof(GGame, players) == 0x18, "GGame players offset is incorrect");
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
static_assert(sizeof(GPlayer) == 0xa60, "GPlayer stride is incorrect");
static_assert(offsetof(GPlayer, type) == 0x8e0, "GPlayer type offset is incorrect");
static_assert(offsetof(GPlayer, towns) == 0xa50, "GPlayer towns offset is incorrect");
#elif defined(VERSION_BW1W100) || defined(VERSION_BW1W110)
static_assert(sizeof(GPlayer) == 0x278, "GPlayer stride is incorrect");
static_assert(offsetof(GPlayer, type) == 0xf8, "GPlayer type offset is incorrect");
static_assert(offsetof(GPlayer, towns) == 0x268, "GPlayer towns offset is incorrect");
#endif
static_assert(offsetof(Town, ID) == 0x5b4, "Town ID offset is incorrect");
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
static_assert(offsetof(Town, next) == 0x75c, "Town next offset is incorrect");
#elif defined(VERSION_BW1W110)
static_assert(offsetof(Town, next) == 0x758, "Town next offset is incorrect");
#elif defined(VERSION_BW1W100)
static_assert(offsetof(Town, next) == 0x754, "Town next offset is incorrect");
#endif
static_assert(sizeof(CMouse) == 4, "CMouse size is incorrect");
static_assert(offsetof(GCameraEditor, InputEnabled) == 0x10, "GCameraEditor flag offset is incorrect");
static_assert(offsetof(Living, next) == 0xa4, "Living link offset is incorrect");
static_assert(offsetof(Villager, mother) == 0x100, "Villager mother offset is incorrect");

// BW1W120 0054b9a0 BW1M119 0109ee50
bool32_t GGame::IsAvailable()
{
	return (Flags & GAME_THING_FLAG_UNAVAILABLE) == 0;
}

// BW1W120 0054b9b0 BW1M119 01357d50
uint32_t GGame::GetSaveType()
{
	return 0x6a;
}

// BW1W120 0054b9c0 BW1M119 0116e6c0
char* GGame::GetDebugText()
{
	return "Game:";
}

// BW1W120 0054c180 BW1M119 0103cd90
GCamera* GGame::GetCamera()
{
	return camera;
}

// BW1W120 0054c330 BW1M119 010e7580
void GGame::Delete() {}

// BW1W120 0054c340 BW1M119 0107be10
void GGame::ProcessFrameInputs()
{
	DanceEditState::UpdateEveryRender();
	CreatureMentalEditor::Update();
	CreatureLessonChooser::Update();
	PSysEditorInterface::ProcessFrameInputs();
	ProcessMapKeys();
	if (GGlobal::Global.EditorMode != 0)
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
	EnterCriticalSection(&LHScreen::CriticalSection);
	MyInterface()->ProcessFrameUpdates();
	LeaveCriticalSection(&LHScreen::CriticalSection);
}

// BW1W120 0054c3d0 BW1M119 01020dd0
void GGame::ProcessGameInputs()
{
	EnterCriticalSection(&LHKeyboard::CriticalSection);
	ProcessBufferedKeys();
	LeaveCriticalSection(&LHKeyboard::CriticalSection);
	ProcessOneSuperpacket();
	EnterCriticalSection(&LHScreen::CriticalSection);
	MyInterface()->Process();
	LeaveCriticalSection(&LHScreen::CriticalSection);
}

// BW1W120 0054c420 BW1M119 01086330
void GGame::ProcessBufferedKeys()
{
	int count = key_buffer.BufferedKeys;
	for (int i = 0; i < count; ++i)
	{
		// Snapshot the count, but reload the mode and array after each callback.
		if (GGlobal::Global.EditorMode != 0)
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

// BW1W120 0054c4a0 BW1M119 0102c2e0
bool32_t GGame::LocalTimerSaysDoATurn()
{
	// MSeconds converts both tick values as unsigned floats (also visible in the PPC implementation).
	int elapsed =
		(int)((float)(GetTickCount() - timer.TickCount) * timer.SpeedUpFactor + (float)(uint32_t)timer.ElapsedTime);
	int gameTime = (int)(g_game->data.GameTurn * 100);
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
	// Deliberately compare the pre-reset snapshot.
	return elapsed >= gameTime;
}

// BW1W120 0054c570 BW1M119 010015c0
void ResetLocalGameTimer()
{
	// Stop, Reset and Start are fully inlined here in the original, unlike Loop startup.
	{
		LHTimer& timer = GGame::g_game->timer;
		if (timer.SpeedUpFactor != 0.0f)
		{
			timer.SpeedUpFactor2 = timer.SpeedUpFactor;
			unsigned long ticks = GetTickCount() - timer.TickCount;
			timer.ElapsedTime = (int)((float)ticks * timer.SpeedUpFactor + (float)(uint32_t)timer.ElapsedTime);
			timer.TickCount = GetTickCount();
			timer.SpeedUpFactor = 0.0f;
		}
	}
	{
		uint32_t gameTurn = GGame::g_game->data.GameTurn;
		LHTimer& timer = GGame::g_game->timer;
		timer.TickCount = GetTickCount();
		timer.ElapsedTime = gameTurn * 100;
		if (timer.SpeedUpFactor != 0.0f)
		{
			timer.SpeedUpFactor2 = timer.SpeedUpFactor;
			unsigned long ticks = GetTickCount() - timer.TickCount;
			timer.ElapsedTime = (int)((float)ticks * timer.SpeedUpFactor + (float)(uint32_t)timer.ElapsedTime);
			timer.TickCount = GetTickCount();
			timer.SpeedUpFactor = 0.0f;
		}
	}
	{
		LHTimer& timer = GGame::g_game->timer;
		timer.SpeedUpFactor = 0.00001f;
		float         speed = timer.SpeedUpFactor2;
		unsigned long ticks = GetTickCount() - timer.TickCount;
		timer.ElapsedTime = (int)((float)ticks * timer.SpeedUpFactor + (float)(uint32_t)timer.ElapsedTime);
		timer.TickCount = GetTickCount();
		timer.SpeedUpFactor = speed;
	}
}

#if defined(VERSION_BW1W100)
SetupBox* GGame::RequestorBox = NEW(1396) SetupBox(0, 0);
#elif defined(VERSION_BW1W110)
SetupBox* GGame::RequestorBox = NEW(1415) SetupBox(0, 0);
#elif defined(VERSION_BW1W130)
SetupBox* GGame::RequestorBox = NEW(1427) SetupBox(0, 0);
#elif defined(VERSION_BW1WCI)
SetupBox* GGame::RequestorBox = NEW(1433) SetupBox(0, 0);
#else
SetupBox* GGame::RequestorBox = NEW(1416) SetupBox(0, 0);
#endif

void __stdcall AreYouSureLand0Callback(int message, SetupBox*, SetupControl*, int control_id, int)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		if (control_id == SETUP_MESSAGE_BOX_ID_YES)
		{
			PauseGame(false);
			DialogBoxBase::RestoreSetupBox();
			SetupBox::WantKey = false;
			if (GGame::g_game->IsInCitadel())
			{
				GGame::g_game->LeaveInsideCitadel();
			}
			SaveGameRoom::InstantSaveGame(SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
			GScript::g_scriptDLL->StopAllTasks();
			GGame::g_game->LoadMap(".\\scripts\\landT.txt");
			GGame::g_game->SetCreatureDesiresActive(true);
			GGame::TutorialState = TUTORIAL_STATE_ESCAPE_RESET;
			GGame::g_game->script->StartScript("LandControlT");
		}
		else if (control_id == SETUP_MESSAGE_BOX_ID_NO)
		{
			PauseGame(false);
			DialogBoxBase::RestoreSetupBox();
			SetupBox::WantKey = false;
		}
	}
}

void __stdcall AreYouSureLeaveLand0Callback(int message, SetupBox*, SetupControl*, int control_id, int)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		if (control_id == SETUP_MESSAGE_BOX_ID_YES)
		{
			GScript::SetInterfaceInteraction(SCRIPT_INTERFACE_LEVEL_NORMAL);
			GGame::g_game->SetCreatureDesiresActive(false);
			SaveGameRoom::InstantLoadGame(SAVE_GAME_ROOM_AUTO_SAVE_SLOT);
			GGame::TutorialState = false;
		}
		else if (control_id == SETUP_MESSAGE_BOX_ID_NO)
		{
			PauseGame(false);
			DialogBoxBase::RestoreSetupBox();
			SetupBox::WantKey = false;
		}
	}
}

void __stdcall savegameproblemcallback(int message, SetupBox*, SetupControl*, int, int)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT)
	{
		SetupBox::WantKey = false;
		DialogBoxBase::RestoreSetupBox();
	}
}

void __stdcall OKGameCallback(int message, SetupBox*, SetupControl*, int control_id, int)
{
	if (message == SETUP_MESSAGE_MESSAGE_BOX_RESULT && control_id == SETUP_MESSAGE_BOX_ID_OK)
	{
		SetupBox::WantKey = false;
		DialogBoxBase::RestoreSetupBox();
	}
}

void DoSaveProblemRequestor(wchar_t* text)
{
	GGame::RequestorBox->Callback = savegameproblemcallback;
	SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
	GGame::RequestorBox->MessageBoxA(text, MSGBOXSTYLE_SINGLE_BUTTON, 0);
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

#ifndef VERSION_BW1W100
void GGame::DoYesNoSkipTutorialRequestersIfNecessary()
{
	g_game->CanSkipTutorial = false;
	g_game->CanSkipCreatureTraining = false;
	g_game->KeepingOldCreature = false;
#ifdef VERSION_BW1WCI
	const uint32_t startup_mode_mask = GAME_FLAG_STARTUP_ALLOW_SKIP | GAME_FLAG_STARTUP_FORCE_INTRO;
	if ((PlayerProfile::GetNumberOfProfiles() > 1 || g_game->CurrentProfileHasACreature() ||
	     (g_game->GameFlags & startup_mode_mask) == GAME_FLAG_STARTUP_ALLOW_SKIP) &&
	    (g_game->GameFlags & startup_mode_mask) != GAME_FLAG_STARTUP_FORCE_INTRO)
#else
	if (PlayerProfile::GetNumberOfProfiles() > 1 || g_game->CurrentProfileHasACreature())
#endif
	{
		PauseGame(true);
		FrontEnd::SkipDialog->Show();
	}
}
#endif

// BW1W120 0054cc30 BW1M119 0102be90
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
		static DWORD lastPausedTurn = GetTickCount();
		if (GetTickCount() - lastPausedTurn > 100)
		{
			lastPausedTurn += 100;
			if (GetTickCount() - lastPausedTurn > 200)
			{
				lastPausedTurn = GetTickCount();
			}
			if (GGlobal::Global.EditorMode != 0)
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
				for (int i = 0; i < 9; ++i)
				{
					PacketTimeHistory[i] = PacketTimeHistory[i + 1];
				}
				int eventTime = event->TickCount;
				GetTickCount(); // Two real clock calls; the first result is discarded.
				PacketTimeHistory[9] = GetTickCount() - 200 - eventTime;
				int sum = 0;
				int minTime = 100000;
				int maxTime = -100000;
				for (int j = 0; j < 10; ++j)
				{
					int value = PacketTimeHistory[j];
					sum += value;
					minTime = min(minTime, value);
					maxTime = max(maxTime, value);
				}
				timer.TickCount -= (sum / 10 - ((maxTime - minTime) >> 1)) >> 2;
			}
			field_0x59a4 = 1;
			ProcessOneGameTurn();
			field_0x59a4 = 0;
			network.session->GetIncomingEventQSize();
			for (int k = 0; k < 99; ++k)
			{
				IncomingQueueHistory[k] = IncomingQueueHistory[k + 1];
			}
			IncomingQueueHistory[99] = network.session->GetIncomingEventQSize();
		}
		else if (!network.session->IsSinglePlayer())
		{
			network.ProcessOnePacket();
		}
	}
}

static Zoomer3d GameZoomer;

char16_t FrontEnd::PreviousProfile[32];
#ifndef VERSION_BW1WCI
char GGame::VideoStatistics[1024];
#endif

// BW1W120 0054ced0 BW1M119 0149e1d0
void GGame::DoNetworkStart()
{
	RenderLoadingFrame("Waiting for completion of user data transer...");
	network.Speed = 1.0f;
	g_game->data.RealGameTurn = g_game->network.session->SuperPacketGameTurn + 1;
	RenderLoadingFrame("Waiting for first super packet...");
	RenderLoadingFrame("Found superpacket.");
	GatheringBox::InitialiseForCurrentGame();
}

// BW1W120 0054cf20 BW1M119 01106610
void GGame::Loop()
{
	bool32_t showMainMenu = 0;
	char16_t entryProfile[32];
	if (!IsMultiplayerGame())
	{
		wcscpy(entryProfile, (char16_t*)LHNetGetCurrentUsedProfile());
	}
	if (StartType == GAME_START_TYPE_AUTOSAVE)
	{
		FrontEnd::StartupMenuActive = true;
		FrontEnd::SetCursorOn();
		showMainMenu = 1;
	}
	else
	{
		LHTimer& localTimer = timer;
		localTimer.TickCount = GetTickCount();
		localTimer.ElapsedTime = 0;
		localTimer.Stop();
		localTimer.SpeedUpFactor = 0.00001f;
		localTimer.SetSpeedUpFactor(localTimer.SpeedUpFactor2);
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
	LH3DTech::g_game_time_inc = 0;
	TimeInc = 0;
	TurnFraction = 0.0f;
	static uint32_t playLogoOnFirstLoop = 1;
	if (playLogoOnFirstLoop)
	{
		LH_SamplePlayOptions options;
		options.Positional = false;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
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
		LH3DTech::g_game_time_inc = 0;
		TimeInc = 0;
		ProcessGraphicsEngine(0, 0);
		LH3DRender::StartFrame();
		SetupThing::DrawAlpha = 0xff;
		SetupThing::DrawBg(100, 200, 700, 400, 0xffffff, 0, -1);
		LH3DColor color;
		color.b = 0;
		color.g = 0;
		color.r = 0;
		color.a = 0xff;
		HelpTextDataBase& textDatabase = HelpTextDataBase::HelpTextDatabase;
		char16_t* text = (textDatabase.count <= 0x1ab4 ? textDatabase.array : &textDatabase.array[0x1ab4])->Text;
		SetupThing::DrawTextWrap(101, 201, 701, 401, 401, true, text, GetBigTextSize(), &color, true, false);
		color.b = 0xff;
		color.g = 0xff;
		color.r = 0xff;
		color.a = 0xff;
		text = (textDatabase.count <= 0x1ab4 ? textDatabase.array : &textDatabase.array[0x1ab4])->Text;
		SetupThing::DrawTextWrap(100, 200, 700, 400, 400, true, text, GetBigTextSize(), &color, true, false);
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
		control_map->ProcessActionsPerformed();
		EnterCriticalSection(&LHKeyboard::CriticalSection);
		ProcessBufferedKeys();
		LeaveCriticalSection(&LHKeyboard::CriticalSection);
		ProcessNetworkPackets();
		FlushPacketBuffer();
		++data.FrameCount;
		if (RenderLoopEnabled)
		{
			if ((GameFlags & GAME_FLAG_PAUSED) == 0)
			{
				static int      PreviousLoopTimerSample = 0;
				static uint32_t PreviousLoopGameTurn = 0;
				static int      LoopTimeRemainder = 0;
				int             sample = (int)((float)(GetTickCount() - timer.TickCount) * timer.SpeedUpFactor +
				                               (float)(uint32_t)timer.ElapsedTime);
				int             delta = sample - PreviousLoopTimerSample;
				PreviousLoopTimerSample = sample;
				uint32_t gameTurn = data.GameTurn;
				if (PreviousLoopGameTurn == gameTurn)
				{
					LoopTimeRemainder += delta;
				}
				else
				{
					LoopTimeRemainder += delta - 100;
					PreviousLoopGameTurn = gameTurn;
				}
				if (LoopTimeRemainder > 0)
				{
					LoopTimeRemainder = min(LoopTimeRemainder, 99);
				}
				else
				{
					LoopTimeRemainder = 0;
				}
				uint32_t renderTime = gameTurn * 100 + LoopTimeRemainder;
				if (renderTime < RenderTime)
				{
					RenderTime = renderTime;
					LoopTimeRemainder = 0;
				}
				RenderTimeInc = renderTime - RenderTime;
				RenderTime = renderTime;
				LH3DTech::g_game_time_inc = RenderTimeInc;
				TimeInc = RenderTimeInc;
				TurnFraction = static_cast<float>(LoopTimeRemainder) / 100.0f;
			}
			else
			{
				RenderTimeInc = 0;
				LH3DTech::g_game_time_inc = 0;
				TimeInc = 0;
			}
			if (!LHSys::GetScreen().IsAppMinimized())
			{
				ProcessGraphicsEngine(0, 0);
			}
		}
		NetworkTurnsThisFrame = 0;
		if (PollNetworkAfterGraphics)
		{
			ProcessNetworkPackets();
		}
		if (RenderLoopEnabled)
		{
			CountRenderLoopIteration();
			ProcessFrameInputs();
			ScriptedScreenShot::Process();
			FlipScreen();
		}
		players[PlayerIndex].SavePlayerAlignment(data.GameTurn);
		CreatureRoom::ProcessScreenShot();
		if (LHSys::GetSystem().Terminate != 0 && help_system != NULL &&
		    (help_system->WideScreen == 0 || help_system->WideScreenControl == 0))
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
				LH3DTech::g_game_time_inc = 0;
				g_game->TimeInc = 0;
				LH3DRender::StartFrame();
				SetupThing::DrawAlpha = 0xff;
				SetupThing::DrawBox(-1, -1, LHSys::GetScreen().width, LHSys::GetScreen().height, 0xff000000, 0xff000000,
				                    0xff000000, 0xff000000, 1, 0);
				LH3DRender::FinishFrame();
				LHSys::GetScreen().Flip(1);
			}
			g_enable_callbacks = callbacksEnabled;
		}
#ifndef VERSION_BW1W100
		if (g_game->LandNumber != 6)
#endif
		{
			if (FrontEnd::PreviousProfile[0] == 0 ||
			    (g_game->GameMode != GAME_MODE_RESTART &&
			     _wcsicmp(PlayerProfile::Profile.CurrentProfile, FrontEnd::PreviousProfile) == 0))
			{
				SaveGameRoom::InstantSaveGame(20);
			}
			else
			{
				char16_t restoreProfile[32];
				wcscpy(restoreProfile, PlayerProfile::Profile.CurrentProfile);
				if (PlayerProfile::ProfileExists(FrontEnd::PreviousProfile) &&
				    _wcsicmp(PlayerProfile::Profile.CurrentProfile, FrontEnd::PreviousProfile) != 0)
				{
					PlayerProfile::SetCurrentProfile(FrontEnd::PreviousProfile);
					SaveGameRoom::InstantSaveGame(20);
					PlayerProfile::SetCurrentProfile(restoreProfile);
				}
			}
		}
		FrontEnd::PreviousProfile[0] = 0;
	}
	if (LHSys::GetSystem().Terminate == 1)
	{
		GameMode = GAME_MODE_QUITTING;
	}
}

void GGame::CountRenderLoopIteration()
{
	++RenderLoopIterationsThisTurn;
}

void __stdcall water_drop_cb(LHPoint& position, float growth, unsigned long colour)
{
	for (unsigned long circleIndex = 0; circleIndex < GWATER_MAX_CIRCLES; circleIndex++)
	{
		if (GWater::g_circle[circleIndex].IsValid())
		{
			continue;
		}

		GWater::g_circle[circleIndex].SetValid(true);
		GWater::g_circle[circleIndex].Pos.Set(position);
		GWater::g_circle[circleIndex].Growth = growth;
		GWater::g_circle[circleIndex].Age = 0;
		GWater::g_circle[circleIndex].Size = 1.0f;
		GWater::g_circle[circleIndex].Aspect = 1.0f;
		GWater::g_circle[circleIndex].Frame = GWATER_PLOUF_FRAME;
		GWater::g_circle[circleIndex].Angle = 0.0f;
		GWater::g_circle[circleIndex].Colour = colour;
		GWater::g_circle[circleIndex].AgeSpeed = 1.0f;
		GWater::g_count_activated_circle++;
		return;
	}
}

// BW1W120 0054d800 BW1M119 010e5f60
void GGame::FlipScreen()
{
	if (RenderLoopEnabled)
	{
		LHSys::GetScreen().Flip(1);
	}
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
	LHKeyboard& keyboard = LHSys::TheSystem.keyboard;
	if (keyboard.CurrentKey)
	{
		int key = keyboard.CurrentKey;
		int mod = keyboard.ModifierFlags;
		keyboard.CurrentKey = 0;
		if (SetupBox::GetCurrentActiveBox() != NULL)
		{
			SetupBox::GetCurrentActiveBox()->Key(key, mod);
		}
	}
	g_enable_callbacks = true;
	LH3DRender::FinishFrame();
	LHSys::TheSystem.screen.Flip(true);
	LHMouse&       mouse = LHSys::TheSystem.mouse;
	const uint32_t heldMouseButtons =
		LH_MOUSE_BUTTON_LEFT_DOWN | LH_MOUSE_BUTTON_RIGHT_DOWN | LH_MOUSE_BUTTON_MIDDLE_DOWN;
#if defined(VERSION_BW1W130)
	int right_click;
	if (LHSys::TheSystem.GloveActive)
	{
		const int release_edge = -1;
		P5Bend_Process();
		right_click = nP5ClickEdge[P5_THUMB] == release_edge;
		SetupThing::MouseCaptured = (mouse.Buttons & heldMouseButtons) | (nP5ClickEdge[P5_INDEX] == release_edge) |
		                            (nP5ClickEdge[P5_MIDDLE] == release_edge) | right_click;
	}
	else
	{
		SetupThing::MouseCaptured = mouse.Buttons & heldMouseButtons;
		right_click = mouse.Buttons & LH_MOUSE_BUTTON_RIGHT_DOWN;
	}
	SetupThing::RightClicked |= right_click;
#else
	SetupThing::MouseCaptured = mouse.Buttons & heldMouseButtons;
	SetupThing::RightClicked |= mouse.Buttons & LH_MOUSE_BUTTON_RIGHT_DOWN;
#endif
	SetupThing::DoubleClicked |=
		mouse.ButtonPressed & (LH_MOUSE_BUTTON_LEFT_DOUBLE_CLICK | LH_MOUSE_BUTTON_RIGHT_DOUBLE_CLICK);
	mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_LEFT_DOUBLE_CLICK;
	mouse.ButtonPressed &= ~LH_MOUSE_BUTTON_RIGHT_DOUBLE_CLICK;
}

void SetFPU()
{
	LHResetFPU();
}

bool DoCitadelMultiplayer()
{
	InCitadelMultiplayer = true;
	Temple::MultiplayerCitadel = true;
	FrontEnd::InMultiplayerScreens = true;
	FrontEnd::SetCursorOn();
#if defined(VERSION_BW1W100)
	GGame::g_game->temple = NEW(7634) Temple;
#elif defined(VERSION_BW1W110)
	GGame::g_game->temple = NEW(7767) Temple;
#elif defined(VERSION_BW1W120)
	GGame::g_game->temple = NEW(7792) Temple;
#elif defined(VERSION_BW1W130)
	GGame::g_game->temple = NEW(7888) Temple;
#elif defined(VERSION_BW1WCI)
	GGame::g_game->temple = NEW(7890) Temple;
#endif
	CurrentRoom = TEMPLE_ROOM_UNIVERSE;
	GLandAlignement::Open(0);
	GLandAlignement::ForceTime(1.0f);
	GLandAlignement::SetAlignement(0.5f);
	LH3DAtmos::Init(LH3D_ATMOS_FLAGS_ALL);
	GGame::g_game->temple->InitEngine(TEMPLE_ROOM_WORLD, 0, 0);
	GGame::g_game->temple->SetSelectedRoom(TEMPLE_ROOM_WORLD);
	GGame::g_game->temple->GoToRoom(TEMPLE_ROOM_UNIVERSE);
	static_cast<UniverseRoom*>(GGame::g_game->temple->GetRoom(TEMPLE_ROOM_UNIVERSE))->LeaveRoom = true;
	if (MPFEConnectionStatus::Status.IsInALobby())
	{
		MPFEConnectionStatus::Status.ReEnterMultiplayerScreens();
	}
	else
	{
		MPFEConnectionStatus::Status.StartMultiplayerScreens();
	}
	float last_turn = static_cast<float>(timeGetTime()) / 1000.0f;
	if (LHOSFile::Exists(".\\Online Maps\\localmaps.txt") == LH_FILE_RESULT_OK)
	{
		MPFEDatabase::InitFromDisk();
	}
	while (FrontEnd::InMultiplayerScreens && LHSys::GetSystem().Terminate == 0)
	{
		if ((static_cast<float>(timeGetTime()) / 1000.0f - last_turn) / 0.1f >= 1.0f)
		{
			GGame::g_game->temple->ProcessGameTurn();
			last_turn = static_cast<float>(timeGetTime()) / 1000.0f;
		}
		GGame::g_game->temple->ProcessMouse(LHCoord(0, 0), INTERFACE_MESSAGE_TYPES_NO_BUTTON_PRESSED);
		DoCitadelDraw();
	}
	static_cast<UniverseRoom*>(GGame::g_game->temple->GetRoom(TEMPLE_ROOM_UNIVERSE))->LeaveRoom = false;
	GGame::g_game->temple->CloseEngine();
	delete GGame::g_game->temple;
	GGame::g_game->temple = NULL;
	GGame::g_game->StartType =
		FrontEnd::MultiplayerGameRunning ? GAME_START_TYPE_MULTIPLAYER : GAME_START_TYPE_AUTOSAVE;
	CurrentRoom = TEMPLE_ROOM_COUNT;
	GLandAlignement::Close();
	Temple::MultiplayerCitadel = false;
	CHECK_PROTECTION_MARKER(MultiplayerCitadelRecord);
	InCitadelMultiplayer = false;
	if (LHSys::GetSystem().Terminate == 1)
	{
		GGame::g_game->QuitBlack();
	}
	return FrontEnd::MultiplayerGameRunning;
}

// BW1W120 0054d620 BW1M119 01020e60
void GGame::ProcessOneGameTurn()
{
	SetFPU();
#ifdef VERSION_BW1WCI
	const uint32_t creature_height_balancing_turn = 3;
	if (data.GameTurn == creature_height_balancing_turn && IsMultiplayerGame())
	{
		float    totalHeight = 0.0f;
		uint32_t numCreatures = 0;
		GPlayer* player;
		for (player = GetNextActivePlayer(NULL); player != NULL; player = GetNextActivePlayer(player))
		{
			if (player->type == PLAYER_TYPE_HUMAN)
			{
				Creature* creature = player->GetCreature();
				if (creature != NULL)
				{
					totalHeight += creature->GetHeight();
					++numCreatures;
				}
			}
		}
		for (player = GetNextActivePlayer(NULL); player != NULL; player = GetNextActivePlayer(player))
		{
			if (player->type == PLAYER_TYPE_COMPUTER)
			{
				Creature* creature = player->GetCreature();
				if (creature != NULL && numCreatures != 0)
				{
					creature->SetHeight(totalHeight / static_cast<float>(numCreatures));
				}
			}
		}
	}
#endif
	network.session->IsSinglePlayer();
	if (config != NULL)
	{
		config->Process();
	}
	RenderLoopIterationsThisTurn = 0;
	GameTimeMilliseconds += GGameInfo::Info.MillisecondsPerGameTurn;
	ProcessGameInputs();
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	if (!g_game->GameOver)
	{
		ProcessGameCode();
	}
#else
	ProcessGameCode();
#endif
	ProcessWeather();
	DoWallHuggerLookahead();
	if (RepairMissingMothers == 1)
	{
		// Preserve the original iterator's null-to-head fallback.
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
	int       x = LHSys::TheSystem.mouse.Pos().x;
	int       y = LHSys::TheSystem.mouse.Pos().y;
	const int crossRadius = 2;
	if (x < crossRadius || x >= LHSys::TheSystem.screen.Width() - crossRadius || y < crossRadius ||
	    y >= LHSys::TheSystem.screen.Height() - crossRadius)
	{
		return;
	}
	long colour = LH3DVideo::RGB16(255, 255, 255);
	LH3DVideo::Dot(x, y, colour);
	LH3DVideo::Dot(x + 1, y + 1, colour);
	LH3DVideo::Dot(x + crossRadius, y + crossRadius, colour);
	LH3DVideo::Dot(x - 1, y + 1, colour);
	LH3DVideo::Dot(x - crossRadius, y + crossRadius, colour);
	LH3DVideo::Dot(x + 1, y - 1, colour);
	LH3DVideo::Dot(x + crossRadius, y - crossRadius, colour);
	LH3DVideo::Dot(x - 1, y - 1, colour);
	LH3DVideo::Dot(x - crossRadius, y - crossRadius, colour);
}

// BW1W120 0054d850 BW1M119 0107bf40
void GGame::ProcessGraphicsEngine(uint32_t, uint32_t)
{
#ifdef VERSION_BW1W130
	ControlMap::UpdateMouseDelta();
#else
	LHSys::GetMouse().UpdateDeltaPos();
	ControlMap::MouseDelta = LHSys::GetMouse().AccumDelta;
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
		help_system->SetWideScreen(!help_system->WideScreen, SCRIPT_TASK_NONE);
	}
	VideoUnskippable = false;
	VideoFinished = 0;
}

#ifdef VERSION_BW1WCI
void GGame::PlayIntro(char*, char*) {}
#else
void GGame::PlayIntro(char* video_path, char* sound_path)
{
	ClearTipVideo();
	ScriptVideoPlaying = false;
	EnterVideoSection();
	DeleteVideo(true);
	LeaveVideoSection();
	VideoOpacity = 1.0f;
	VideoPreviousPause = (GameFlags & GAME_FLAG_PAUSED) != 0;
	GGlobal::Global.audio->CurrentMusicType = MUSIC_TYPE_UNSET;
	PauseGame(true);
	if (VideoMusicBank != NULL)
	{
		GGlobal::Global.audio->BankRelease(VideoMusicBank);
	}
	VideoMusicBank = GGlobal::Global.audio->BankRegister(sound_path, 0);
	const int fade_seconds = 5;
	LoadAndInitVideo(video_path, fade_seconds);
	StartVideoTimer();
	VideoPreviousWideScreen = help_system->WideScreen;
	if (!help_system->WideScreen)
	{
		help_system->SetWideScreen(!help_system->WideScreen, SCRIPT_TASK_NONE);
	}
	help_system->SetWideScreenTrasitionOff();
}
#endif

void GGame::CancelIntro()
{
	if (FallingSpellVideo != NULL)
	{
		EndFallingSpellVideo();
		return;
	}

	EnterVideoSection();
	if (VideoPlayer != NULL)
	{
		if (VideoPlayer->CurrentFrame > VideoFadeStartFrame)
		{
			DeleteVideo(true);
		}
		else
		{
			const int cancelFadeFrames = 48;
			VideoFadeStartFrame = VideoPlayer->CurrentFrame;
			VideoFadeEndFrame = VideoPlayer->CurrentFrame + cancelFadeFrames;
			if (VideoFadeEndFrame > VideoPlayer->TotalFrames)
			{
				VideoFadeEndFrame = VideoPlayer->TotalFrames;
			}
			PauseGame(VideoPreviousPause);
		}
	}
	LeaveVideoSection();
}

void GGame::KickOffFallingSpellVideo()
{
	if (MyPlayer()->creature.Get() == NULL)
	{
		return;
	}
	EndFallingSpellVideo();
	ViewMode = GAME_VIEW_MODE_FALLING_SPELL_VIDEO;
#if defined(VERSION_BW1W100)
	const uint32_t allocation_line = 0x1a4c;
#elif defined(VERSION_BW1W110)
	const uint32_t allocation_line = 0x1ac4;
#elif defined(VERSION_BW1W130)
	const uint32_t allocation_line = 0x1b0c;
#elif defined(VERSION_BW1WCI)
	const uint32_t allocation_line = 0x1b39;
#else
	const uint32_t allocation_line = 0x1add;
#endif
	FallingSpellVideo = NEW(allocation_line) FallingSpell();
	FallingSpellVideo->Init();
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
	{
		FallingSpellVideo->Update();
	}
}

// BW1W120 0054da80 BW1M119 01036750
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
		VideoOpacity = 1.0f;
		if (VideoPlayer->CurrentFrame >= VideoFadeEndFrame)
		{
			VideoOpacity = 0.0f;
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
				VideoOpacity = 1.0f - static_cast<float>(VideoPlayer->CurrentFrame - VideoFadeStartFrame) /
				                          (abs(VideoFadeEndFrame - VideoFadeStartFrame) + 1);
			}
			if (VideoOpacity == 1.0f && !FallingSpellVideo)
			{
				int tries = 1000;
				while (!VideoFramesReady && tries--)
				{
					VideoPoll(false, false);
					Good_sleep_us(500);
				}
			}
			// VideoPoll can finish and delete the movie.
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
				color.a = static_cast<unsigned char>((FallingSpellVideo ? 80 : 255) * VideoOpacity);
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
	bool videoOnly = VideoPlayer && VideoOpacity == 1.0f;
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
			if (!VideoPlayer || FallingSpellVideo->field_0x20 == 4)
			{
				EndFallingSpellVideo();
			}
			else
			{
				FallingSpellVideo->Draw();
				UpdateLiquidParticles(LH3DTech::g_delta_time * 0.001f);
				DrawLiquidParticles();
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
			UpdateLiquidParticles((int)LH3DTech::g_delta_time * 0.001f);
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
			CHand* hand = g_game->MyInterface()->hand.Get();
			if (hand)
				hand->PrepareForDrawing();
			PSysLightMaps::AddDrawing();
			LH3DLandscape::TextureUpdateThread();
			LH3DAtmos::Update3D((int)LH3DTech::g_game_time_inc * 0.001f);
			if (RenderLoopEnabled)
				landscape.Draw();
			drewLandscape = true;
			if (players[PlayerIndex].creature.Get())
				players[PlayerIndex].creature->physical->Creature3d->DrawFightSparkles();
			GInterface::DrawAllLeashes();
			PhysicsObject::DrawAll();
			MyInterface()->hand.Get()->UpdateHeldObject();
			if (GGlobal::Global.EditorMode)
				GGlobal::Global.Editor->Display();
			if (hand)
				hand->AddDrawing();
			for (GPlayer* player = GetNextPlayer(NULL); player; player = GetNextPlayer(player))
			{
				for (GInterfaceStatus* status = player->GetNextInterfaceStatus(NULL); status;
				     status = player->GetNextInterfaceStatus(status))
				{
					if (status != MyInterface()->status)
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
			UpdateLiquidParticles((unsigned int)TimeInc * 0.001f);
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
			float time = (int)LH3DTech::g_game_time_inc * 0.001f;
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
				CameraModeNew3::ForceField->Update((int)LH3DTech::g_game_time_inc * 0.001f);
				CameraModeNew3::ForceField->DoTheDrawing(CameraModeNew3::ForceFieldMaterial);
			}
			float target = static_cast<float>(ShowVillagerNames);
			float step = (int)LH3DTech::g_game_time_inc * 0.003f;
			if (field_0x59b0 < target)
			{
				field_0x59b0 += step;
				if (field_0x59b0 > target)
					field_0x59b0 = target;
			}
			else
			{
				field_0x59b0 -= step;
				if (field_0x59b0 < target)
					field_0x59b0 = target;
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
			if (spin->Update(MyInterface()->hand.Get()->DynamicShadow->matrix, (int)LH3DTech::g_game_time_inc * 0.001f))
			{
				if (
#ifdef VERSION_BW1WCI
					!g_game->help_system->IsInScriptWideScreen() &&
#endif
					LH3DRender::g_started_frame)
				{
					LH3DRender::g_zsorter->NewZObject(spin, (LH3DZSorter::DrawCallback)&PowerSpin::Draw,
					                                  LH3DTech::GetValueForZSorter(spin->Position), 0);
				}
			}
		}
		if (GCameraEditor::Instance)
			GCameraEditor::Draw3DPart();
	}
	g_enable_callbacks = true;
	if (!ViewMode)
		InfluenceCircle::Draw(1);
	else if (ViewMode != 2 && dynamic_cast<class WorldRoom*>(temple->ActiveRoom) && WorldRoom::ShowInfluence)
		InfluenceCircle::Draw(0);
	LH3DRender::FinishFrame();
	VillagerNameBlock::DeleteAll();
	LHResetFPU();
	if (CreatureMentalEditor::Instance)
		CreatureMentalEditor::Instance->Draw();
	Creature::DrawLeashInfo();
	Town::DisplayHowImpressed();
	GPlayer::DrawComputerPlayers();
#ifdef VERSION_BW1WCI
	script->DrawCountDownTimer();
#else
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

// BW1W120 0054d820 BW1M119 010861b0
void GGame::ProcessGameCode()
{
	StartTurn();
	if ((GameFlags & GAME_FLAG_PAUSED) == 0)
	{
		ProcessTurn();
	}
	EndTurn();
}

// BW1W120 0054e4f0 BW1M119 01086050
void GGame::StartTurn()
{
	++data.RealGameTurn;
	if ((GameFlags & GAME_FLAG_PAUSED) == 0)
	{
		++data.GameTurn;
#ifdef VERSION_BW1W130
		++data.SessionGameTurns;
		if (LHSys::TheSystem.GloveActive)
		{
			++data.SessionGloveGameTurns;
		}
#endif
	}
	GGlobal::Global.debug.ClearMessages(-1);
	for (LHLinkedNode<CellBox*>* node = GGlobal::Global.debug.CellBoxes.GetStart(); node != NULL;
	     node = GGlobal::Global.debug.CellBoxes.GetStart())
	{
		CellBox* cellBox = node->payload;
		GGlobal::Global.debug.CellBoxes.Remove(cellBox, false);
		// Both targets free the payload directly, without a destructor call.
		::operator delete(cellBox);
	}
	MyInterface()->Dump();
	GGameInfo::Info.Debug();
	if (IsMultiplayerGame())
	{
		help_system->CreatureHelp = false;
	}
}

// BW1W120 0054e5c0 BW1M119 01068d80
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
	GGuidance::ProcessTownDesireSFX(*MyInterface()->status);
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

	// This packet handshake is Windows-specific; the Mac memory warning path differs.
	if (g_game->help_system != NULL &&
	    (g_game->help_system->WideScreen == 0 || g_game->help_system->WideScreenControl == 0))
	{
		if (
#ifdef VERSION_BW1WCI
			g_game->GetCamera() != NULL && g_game->GetCamera()->GetCurrentMode()->CanSaveGameInThisMode() &&
#endif
			!g_game->IsMultiplayerGame() && g_game->GameOverStarted == false && g_game->data.GameTurn % 2000 == 0 &&
			StartTime != 0 && MemoryState == 0 && timeGetTime() > StartTime + 0x36ee80u)
		{
#ifdef VERSION_BW1WCI
			UniqueKeyHeap* heap = Base::ObjectHeap;
			bool           fragmented = false;
			unsigned int   free_memory = 0;
			int            largest_fragment = 0;
			FreeList*      free_block = NULL;
			while (true)
			{
				free_block = free_block ? free_block->Next : heap->Head;
				if (free_block == NULL)
				{
					break;
				}
				const int block_size = static_cast<int>(free_block->Size);
				if (block_size > largest_fragment)
				{
					largest_fragment = block_size;
				}
				free_memory += block_size;
			}
			if (largest_fragment < 0x20000)
			{
				fragmented = true;
			}
			const bool low_memory = free_memory < 0x80000u || fragmented;
#else
			const bool low_memory = static_cast<unsigned int>(Base::ObjectHeap->GetFreeMemory()) < 0x80000u;
#endif
			if (low_memory &&
			    abs(static_cast<int>(g_game->InstantSaveTurn - g_game->data.GameTurn)) > INSTANT_SAVE_MINIMUM_TURNS)
			{
				MemoryState = 1;
				g_game->InstantSaveTurn = g_game->data.GameTurn;
#ifdef VERSION_BW1WCI
				SetPacket(PACKET_TYPE_INSTANT_SAVE, static_cast<unsigned short>(SAVE_GAME_ROOM_INSTANT_SAVE_SLOT),
				          static_cast<unsigned short>(0));
#else
				SetPacket(PACKET_TYPE_INSTANT_SAVE);
#endif
			}
		}
	}
	if (MemoryState == 2 && !g_game->IsMultiplayerGame() && g_game->GameOverStarted == false &&
	    abs((int)(g_game->InstantLoadTurn - g_game->data.GameTurn)) > INSTANT_SAVE_MINIMUM_TURNS)
	{
		MemoryState = 0;
		SetPacket(PACKET_TYPE_INSTANT_LOAD);
	}
	if (ScriptRebootRequested)
	{
		GScript::DeleteAllScriptCreatedGameThings();
		GScript::g_scriptDLL->StopAllTasks();
		g_game->script->CleanGameForScriptReboot();
		g_game->script->StartScript("KeepRunningControl");
		TutorialState = 0;
		GScript::SetInterfaceInteraction(SCRIPT_INTERFACE_LEVEL_NORMAL);
		ScriptRebootRequested = 0;
	}
}

void LHPoint::FastNormalize()
{
	float inverseLength = InverseSquareRoot(x * x + y * y + z * z);
	x *= inverseLength;
	y *= inverseLength;
	z *= inverseLength;
}

// BW1W120 0054e960 BW1M119 01072bb0
void GGame::EndTurn()
{
	// These calls reset x87 state and select single precision; they are not no-ops.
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
	if (GGlobal::Global.EditorMode != 0)
	{
		GGlobal::Global.Editor = GGlobal::Global.Editor->ProcessTurn();
		if (GGlobal::Global.Editor == NULL)
		{
			GGlobal::Global.EditorMode = 0;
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
	    g_game->LocalPlayerHadCitadel == true && &g_game->players[g_game->PlayerIndex] != NULL &&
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

// BW1W120 005507f0 BW1M119 010c8560
void GGame::Birthday()
{
	for (GPlayer* player = GetNextPlayerAndNeutral(NULL); player != NULL; player = GetNextPlayerAndNeutral(player))
	{
		player->Birthday();
	}
}

// BW1W120 005508a0 BW1M119 01066be0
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

// BW1W120 005508d0 BW1M119 014ffa10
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
	// The type read intentionally precedes the end check.
	while (player->type == PLAYER_TYPE_INACTIVE && player < &players[PLAYER_NAME_NEUTRAL])
	{
		++player;
	}
	return player < &players[PLAYER_NAME_NEUTRAL] ? player : NULL;
}

// BW1W120 00550930 BW1M119 01097c90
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
	while (player->type == PLAYER_TYPE_INACTIVE && player < &players[PLAYER_NAME_NEUTRAL])
	{
		++player;
	}
	return player < players + _PLAYER_NAME_COUNT ? player : NULL;
}

// BW1W120 00550980 BW1M119 0105ef60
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
	return player < players + _PLAYER_NAME_COUNT ? player : NULL;
}

// BW1W120 005509b0 BW1M119 0105b3b0
GPlayer* GGame::GetPlayer(uint32_t player_index)
{
	if (player_index >= _PLAYER_NAME_COUNT)
	{
		return NULL;
	}
	return &players[player_index];
}

// BW1W120 00550a60 BW1M119 inlined
GPlayer* GGame::GetPlayer(PLAYER_NAME player_name)
{
	return &players[player_name];
}

#ifndef VERSION_BW1W100
GPlayer* GGame::GetNextPlayerWithNoCreature()
{
	for (GPlayer* player = GetNextPlayer(NULL); player != NULL; player = GetNextPlayer(player))
	{
		if (player->GetCreature() == NULL)
		{
			return player;
		}
	}
	return NULL;
}
#endif

unsigned long GGame::GetNoPlayers() const
{
	unsigned long count = 0;
	for (GPlayer* player = g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = g_game->GetNextActivePlayer(player))
	{
		if (player->type != PLAYER_TYPE_INACTIVE && player->player_number < MAX_MULTIPLAYER_PLAYERS)
		{
			++count;
		}
	}
	return count;
}

// BW1W120 00550dd0 BW1M119 0157b2a0
void GGame::SetPacket(PACKET_TYPE type)
{
	Packet.Type = (uint8_t)type;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_TYPE_ONLY);
}

GTribeInfo* GGame::GetTribe(TRIBE_TYPE type)
{
	return &GTribeInfo::Infos[type];
}

void GGame::SetPacket(PACKET_TYPE type, long first_value, long second_value)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.ObjectIndex = first_value;
	Packet.ObjectUniqueId = second_value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_LONG_LONG);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned short first_value, unsigned short second_value)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.FirstShort = first_value;
	Packet.SecondShort = second_value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_USHORT_USHORT);
}

void GGame::SetPacket(PACKET_TYPE type, short x, short z, long value)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.ShortX = x;
	Packet.ShortZ = z;
	Packet.LongValue = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_SHORT_SHORT_LONG);
}

void GGame::ToggleMapEditor() {}

void GGame::ToggleHelpEditor() {}

void LiquidParticleGroup::SetPoint(LHPoint position)
{
	point = position;
}

void GGame::AddPlayerSparkles()
{
#ifdef VERSION_BW1WCI
	if (g_game->ViewMode != GAME_VIEW_MODE_WORLD)
	{
		return;
	}
	const INTERFACE_ACTION_STATE action_state = g_game->MyInterface()->ActionState;
	if (action_state == INTERFACE_ACTION_STATE_FIGHTING || action_state == INTERFACE_ACTION_STATE_FIGHT_APPLY ||
	    action_state == INTERFACE_ACTION_STATE_FIGHT_SELECT)
#else
	if (g_game->ViewMode != GAME_VIEW_MODE_WORLD || MyInterface()->ActionState == INTERFACE_ACTION_STATE_FIGHTING)
#endif
	{
		return;
	}

	for (GPlayer* player = GetNextPlayer(NULL); player != NULL; player = GetNextPlayer(player))
	{
		if (player->type == PLAYER_TYPE_INACTIVE ||
		    (player->type == PLAYER_TYPE_COMPUTER && !player->ComputerPlayer->Active))
		{
			continue;
		}
		for (GInterfaceStatus* status = player->GetNextInterfaceStatus(NULL); status != NULL;
		     status = player->GetNextInterfaceStatus(status))
		{
			if (status == MyInterface()->status)
			{
				continue;
			}
			if (player->type == PLAYER_TYPE_HUMAN && status->GetInterface()->player == NULL)
			{
#ifdef VERSION_BW1W100
				return;
#else
				continue;
#endif
			}

			LHPoint             position = status->GetCameraPos();
			LHPoint             velocity(0.0f, 0.0f, 0.0f);
			const unsigned long packed_colour = player->GetPlayer3DColor().GetColor() & LH3D_COLOR_RGB_MASK;
			const unsigned long base_colour = LH3D_SCALE_COLOR(packed_colour, 128);
			unsigned long       colour;
#ifdef VERSION_BW1WCI
			unsigned long red;
			unsigned long green;
			switch (GRand::LocalRand(7))
			{
			case 3:
				colour = LH3D_SCALE_COLOR(base_colour, 192);
				break;
			case 0:
				green = LH3D_BLEND_COLOR(0x009000, base_colour, 128) & LH3D_COLOR_GREEN_MASK;
			blend_full_red:
				red = LH3D_BLEND_COLOR(0xff0000, base_colour, 128) & LH3D_COLOR_RED_MASK;
				goto blend_blue;
			case 1:
				green = LH3D_BLEND_COLOR(0x00ff00, base_colour, 128) & LH3D_COLOR_GREEN_MASK;
				goto blend_full_red;
			case 2:
				green = LH3D_BLEND_COLOR(0x00ff00, base_colour, 128) & LH3D_COLOR_GREEN_MASK;
				red = LH3D_BLEND_COLOR(0x900000, base_colour, 128) & LH3D_COLOR_RED_MASK;
			blend_blue:
				colour = red | green |
				         (LH3D_BLEND_COLOR(0x90, base_colour, 128) & (LH3D_COLOR_BLUE_MASK | LH3D_COLOR_ALPHA_MASK));
				break;
			default:
				colour = base_colour;
				break;
			}
#else
			switch (GRand::LocalRand(7))
			{
			case 3:
				colour = LH3D_SCALE_COLOR(base_colour, 192);
				break;
			case 0:
				colour = LH3D_BLEND_COLOR(0xff9090, base_colour, 128);
				break;
			case 1:
				colour = LH3D_BLEND_COLOR(0xffff90, base_colour, 128);
				break;
			case 2:
				colour = LH3D_BLEND_COLOR(0x90ff90, base_colour, 128);
				break;
			default:
				colour = base_colour;
				break;
			}
#endif
			if (status->GetInterface()->liquid_particle_group != NULL)
			{
				const unsigned long sparkle_alpha = 0x80000000UL;
				status->GetInterface()->liquid_particle_group->AddLiquidParticle(
					position, velocity, colour + sparkle_alpha, 10.0f, GRand::LocalRand(2) ? 1 : 2);
			}
			if (status->GetInterface()->liquid_particle_group != NULL)
			{
				status->GetInterface()->liquid_particle_group->SetPoint(position);
			}
		}
	}
}

void GGame::RemoveAllPlayerSparkles()
{
	for (GPlayer* player = GetNextPlayer(NULL); player != NULL; player = GetNextPlayer(player))
	{
		if (player->type == PLAYER_TYPE_INACTIVE)
		{
			continue;
		}
		for (GInterfaceStatus* status = player->GetNextInterfaceStatus(NULL); status != NULL;
		     status = player->GetNextInterfaceStatus(status))
		{
			if (status == MyInterface()->status)
			{
				continue;
			}
			if (status->GetInterface()->liquid_particle_group != NULL)
			{
				status->GetInterface()->liquid_particle_group->ParticleCount = 0;
			}
		}
	}
}

void GGame::LoadMyCreatureIntoNewMap(unsigned long x, unsigned long z)
{
	if (MyPlayer()->creature.Get() != NULL)
	{
		return;
	}
	LHPlayer* player = MyPlayer()->GetLeaderInterfaceStatus()->GetInterface()->player;
	char      creature_name[256];
	strcpy(creature_name, player != NULL ? player->UserFilename : "Dummy");
#if defined(VERSION_BW1WCI)
	Creature* creature =
		Creature::Load(creature_name, MapCoords(static_cast<unsigned short>(x), static_cast<unsigned short>(z)),
	                   MyPlayer(), NULL, false);
#else
	Creature* creature = Creature::Load(
		creature_name, MapCoords(static_cast<unsigned short>(x), static_cast<unsigned short>(z)), MyPlayer(), NULL);
#endif
	if (creature != NULL)
	{
		creature->SetFizz(1.0f, 0.0f, false);
		creature->SetFizz(0.0f, 3.0f, false);
	}
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object, unsigned long value)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.SendObjectIndex(object);
	Packet.Value = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_VALUE);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long value)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.SendObjectIndex(value);
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_VALUE);
}

void GGame::SetPacket(PACKET_TYPE type, const MapCoords& coords)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.Start = coords;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_COORDS);
}

#ifndef VERSION_BW1W100
void GGame::SetPacket(PACKET_TYPE type, const MapCoords& start, const MapCoords& end)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.Start = start;
	Packet.End = end;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_COORDS_COORDS);
}
#endif

void GGame::SetPacket(PACKET_TYPE type, const MapCoords& coords, unsigned long value)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.Start = coords;
	Packet.Value = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_COORDS_VALUE);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, const MapCoords& coords)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.SendObjectIndex(object_index);
	Packet.Position = coords;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_COORDS);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, float value)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.SendObjectIndex(object_index);
	Packet.FloatValue = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_FLOAT);
}

#ifndef VERSION_BW1W100
void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, unsigned long player_number, float value)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.SendObjectIndex(object_index);
	Packet.Value = player_number;
	Packet.FloatValue = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_VALUE_FLOAT);
}
#endif

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, MusicMoodPacket& packet)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.SendObjectIndex(object_index);
	Packet.Music = packet;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_MUSIC_MOOD);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, LHPoint* velocity, LHPoint* direction, float value)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.SendObjectIndex(object_index);
	Packet.HandVelocity = *velocity;
	Packet.HandDirection = *direction;
	Packet.FloatValue = value;
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_POINT_POINT_FLOAT);
}

void GGame::SetPacket(PACKET_TYPE type, unsigned long object_index, unsigned long first_value,
                      unsigned long second_value, unsigned long third_value)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.SendObjectIndex(object_index);
	Packet.Argument = first_value;
	Packet.Value = second_value;
	const size_t third_value_offset = offsetof(GPacket, Value) + sizeof(Packet.Value);
	memcpy(reinterpret_cast<uint8_t*>(&Packet) + third_value_offset, &third_value, sizeof(third_value));
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_OBJECT_VALUE_VALUE_VALUE);
}

void GGame::SetPacket(PACKET_TYPE type, const MapCoords& coords, LHPoint* velocity, LHPoint* direction, LHPoint* up,
                      unsigned char sequence)
{
	Packet.Type = static_cast<uint8_t>(type);
	Packet.Position = coords;
	Packet.HandVelocity = *velocity;
	Packet.HandDirection = *direction;
	Packet.HandUp = *up;
	Packet.Sequence = sequence;
	const float hand_status_coordinate_limit = 5120.0f;
	if (hand_status_coordinate_limit > velocity->x && velocity->x > 0.0f &&
	    hand_status_coordinate_limit > velocity->y && velocity->y > 0.0f &&
	    hand_status_coordinate_limit > velocity->z && velocity->z > 0.0f &&
	    hand_status_coordinate_limit > direction->x && direction->x > 0.0f &&
	    hand_status_coordinate_limit > direction->y && direction->y > 0.0f &&
	    hand_status_coordinate_limit > direction->z && direction->z > 0.0f && hand_status_coordinate_limit > up->x &&
	    up->x > 0.0f && hand_status_coordinate_limit > up->y && up->y > 0.0f && hand_status_coordinate_limit > up->z &&
	    up->z > 0.0f)
	{
		SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_HAND_STATUS);
	}
	else
	{
		SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_HAND_STATUS_SHORT);
	}
}

void GGame::SetPacketWithData(PACKET_TYPE type, void* payload, long payloadBytes)
{
	Packet.Type = static_cast<uint8_t>(type);
	memcpy(Packet.Bytes, payload, static_cast<size_t>(payloadBytes));
	Packet.Length = static_cast<uint8_t>(payloadBytes);
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_DATA);
}

void GGame::SetPacket(PACKET_TYPE type, const HandPhysicsInfo& hand_physics)
{
	Packet.Type = static_cast<uint8_t>(type);
	memcpy(&Packet.Physics, &hand_physics, sizeof(hand_physics));
	SendPacketCompressed(type, SETPACKET_FUNCTION_NUMBER_HAND_PHYSICS);
}

enum PACKET_FIELD
{
	PACKET_FIELD_END = 0,
	PACKET_FIELD_OBJECT = 1,
	PACKET_FIELD_OBJECT_VALUE_PAIR = 3,
	PACKET_FIELD_GESTURE = 4,
	PACKET_FIELD_FLOAT = 5,
	PACKET_FIELD_OBJECT_PLAYER_INDEX = 6,
	PACKET_FIELD_HAND_POSITION = 7,
	PACKET_FIELD_HAND_VELOCITY = 8,
	PACKET_FIELD_HAND_DIRECTION = 9,
	PACKET_FIELD_HAND_VELOCITY_HORIZONTAL = 10,
	PACKET_FIELD_HAND_UP = 11,
	PACKET_FIELD_HAND_STATUS_FIRST_VALUE = 12,
	PACKET_FIELD_HAND_STATUS_SECOND_VALUE = 13,
	PACKET_FIELD_SEQUENCE = 14,
	PACKET_FIELD_DATA = 15,
	PACKET_FIELD_OBJECT_COORDS = 16,
	PACKET_FIELD_OBJECT_FIRST_VALUE = 17,
	PACKET_FIELD_OBJECT_SECOND_VALUE = 18,
	PACKET_FIELD_OBJECT_THIRD_VALUE = 19,
	PACKET_FIELD_MUSIC_MOOD = 20,
	PACKET_FIELD_HAND_PHYSICS = 21,
	PACKET_FIELD_CELL_X = 22,
	PACKET_FIELD_CELL_Z = 23,
	PACKET_FIELD_PAYLOAD_FIRST_BYTE = 24,
	PACKET_FIELD_PAYLOAD_SECOND_BYTE = 25,
	PACKET_FIELD_PAYLOAD_THIRD_BYTE = 26,
	PACKET_FIELD_FIRST_LONG = 27,
	PACKET_FIELD_SECOND_LONG = 28,
	PACKET_FIELD_FIRST_WORD = 29,
	PACKET_FIELD_SECOND_WORD = 30,
	PACKET_FIELD_THIRD_WORD = 31,
	PACKET_FIELD_FOURTH_WORD = 32,
	PACKET_FIELD_SHORT_X = 33,
	PACKET_FIELD_SHORT_Z = 34,
	PACKET_FIELD_FIRST_USHORT = 35,
	PACKET_FIELD_SECOND_USHORT = 36,
	PACKET_FIELD_LONG_VALUE = 37,
	PACKET_FIELD_START_COORDS = 38,
	PACKET_FIELD_COORDS_FIRST_USHORT = 39,
	PACKET_FIELD_COORDS_SECOND_USHORT = 40,
	PACKET_FIELD_COORDS_VALUE = 41,
	PACKET_FIELD_END_COORDS = 42,
	PACKET_FIELD_COMPRESSED_HAND_VELOCITY = 43,
	PACKET_FIELD_COMPRESSED_HAND_DIRECTION = 44,
	PACKET_FIELD_COMPRESSED_HAND_UP = 45,
	PACKET_FIELD_COUNT
};

static PACKET_FIELD PacketFields[SETPACKET_FUNCTION_NUMBER_OBJECT_VALUE_FLOAT + 1][PACKET_FIELD_COUNT] = {
	{PACKET_FIELD_SHORT_X, PACKET_FIELD_SHORT_Z, PACKET_FIELD_OBJECT_FIRST_VALUE, PACKET_FIELD_OBJECT_SECOND_VALUE},
	{PACKET_FIELD_FIRST_WORD, PACKET_FIELD_SECOND_WORD, PACKET_FIELD_THIRD_WORD, PACKET_FIELD_FOURTH_WORD},
	{PACKET_FIELD_SHORT_X, PACKET_FIELD_SHORT_Z, PACKET_FIELD_FIRST_USHORT},
	{PACKET_FIELD_SHORT_X, PACKET_FIELD_SHORT_Z, PACKET_FIELD_LONG_VALUE},
	{PACKET_FIELD_OBJECT, PACKET_FIELD_OBJECT_SECOND_VALUE},
	{PACKET_FIELD_FIRST_LONG, PACKET_FIELD_SECOND_LONG},
	{PACKET_FIELD_FIRST_USHORT, PACKET_FIELD_SECOND_USHORT},
	{PACKET_FIELD_OBJECT},
	{PACKET_FIELD_START_COORDS},
	{PACKET_FIELD_START_COORDS, PACKET_FIELD_COORDS_VALUE},
	{PACKET_FIELD_START_COORDS, PACKET_FIELD_END_COORDS},
	{PACKET_FIELD_START_COORDS, PACKET_FIELD_COORDS_FIRST_USHORT, PACKET_FIELD_COORDS_SECOND_USHORT},
	{PACKET_FIELD_END},
	{PACKET_FIELD_OBJECT, PACKET_FIELD_OBJECT_VALUE_PAIR},
	{PACKET_FIELD_OBJECT, PACKET_FIELD_OBJECT_COORDS},
	{PACKET_FIELD_GESTURE},
	{PACKET_FIELD_OBJECT, PACKET_FIELD_GESTURE},
	{PACKET_FIELD_OBJECT, PACKET_FIELD_HAND_VELOCITY, PACKET_FIELD_HAND_DIRECTION, PACKET_FIELD_FLOAT},
	{PACKET_FIELD_OBJECT, PACKET_FIELD_OBJECT_FIRST_VALUE, PACKET_FIELD_OBJECT_SECOND_VALUE,
     PACKET_FIELD_OBJECT_THIRD_VALUE},
	{PACKET_FIELD_DATA},
	{PACKET_FIELD_HAND_PHYSICS},
	{PACKET_FIELD_DATA},
	{PACKET_FIELD_HAND_POSITION, PACKET_FIELD_HAND_VELOCITY, PACKET_FIELD_HAND_DIRECTION},
	{PACKET_FIELD_HAND_POSITION, PACKET_FIELD_HAND_VELOCITY, PACKET_FIELD_HAND_DIRECTION, PACKET_FIELD_HAND_UP},
	{PACKET_FIELD_HAND_POSITION, PACKET_FIELD_HAND_VELOCITY, PACKET_FIELD_HAND_DIRECTION, PACKET_FIELD_HAND_UP,
     PACKET_FIELD_SEQUENCE},
	{PACKET_FIELD_HAND_POSITION, PACKET_FIELD_HAND_VELOCITY, PACKET_FIELD_HAND_DIRECTION,
     PACKET_FIELD_HAND_STATUS_FIRST_VALUE, PACKET_FIELD_HAND_STATUS_SECOND_VALUE},
	{PACKET_FIELD_OBJECT, PACKET_FIELD_FLOAT},
	{PACKET_FIELD_FLOAT},
	{PACKET_FIELD_OBJECT, PACKET_FIELD_MUSIC_MOOD},
	{PACKET_FIELD_HAND_POSITION, PACKET_FIELD_HAND_VELOCITY, PACKET_FIELD_SEQUENCE},
	{PACKET_FIELD_HAND_VELOCITY, PACKET_FIELD_HAND_DIRECTION, PACKET_FIELD_SEQUENCE},
	{PACKET_FIELD_HAND_POSITION, PACKET_FIELD_COMPRESSED_HAND_VELOCITY, PACKET_FIELD_COMPRESSED_HAND_DIRECTION,
     PACKET_FIELD_COMPRESSED_HAND_UP, PACKET_FIELD_SEQUENCE},
	{PACKET_FIELD_OBJECT, PACKET_FIELD_FLOAT, PACKET_FIELD_OBJECT_PLAYER_INDEX},
};

void GGame::SendPacketCompressed(PACKET_TYPE, SETPACKET_FUNCTION_NUMBER function_number)
{
	const unsigned char  numberOfPacketsBeforeFlush = 6;
	const float          directionCompressionScale = 12.7998046875f;
	const unsigned char* packetBytes = reinterpret_cast<const unsigned char*>(&Packet);
	PacketBuffer[PacketBufferLength++] = static_cast<uint8_t>(function_number);
	PacketBuffer[PacketBufferLength++] = Packet.Type;
	++PacketBuffer[0];
	for (uint8_t fieldIndex = 0; PacketFields[function_number][fieldIndex] != PACKET_FIELD_END; ++fieldIndex)
	{
		switch (PacketFields[function_number][fieldIndex])
		{
		case PACKET_FIELD_OBJECT:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.ObjectIndex, sizeof(Packet.ObjectIndex));
			PacketBufferLength += sizeof(Packet.ObjectIndex);
			if (Packet.ObjectIndex)
			{
				Packet.ObjectUniqueId = Base::GetUniqueId(Packet.ObjectIndex);
				memcpy(PacketBuffer + PacketBufferLength, &Packet.ObjectUniqueId, sizeof(Packet.ObjectUniqueId));
				PacketBufferLength += sizeof(Packet.ObjectUniqueId);
			}
			break;
		case PACKET_FIELD_OBJECT_VALUE_PAIR:
			memcpy(PacketBuffer + PacketBufferLength, packetBytes + offsetof(GPacket, Argument),
			       sizeof(Packet.Argument) + sizeof(Packet.Value));
			PacketBufferLength += sizeof(Packet.Argument) + sizeof(Packet.Value);
			break;
		case PACKET_FIELD_GESTURE:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.GestureData, sizeof(Packet.GestureData));
			PacketBufferLength += sizeof(Packet.GestureData);
			break;
		case PACKET_FIELD_FLOAT:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.FloatValue, sizeof(Packet.FloatValue));
			PacketBufferLength += sizeof(Packet.FloatValue);
			break;
		case PACKET_FIELD_HAND_STATUS_FIRST_VALUE:
			memcpy(PacketBuffer + PacketBufferLength, packetBytes + offsetof(GPacket, Sequence), sizeof(uint32_t));
			PacketBufferLength += sizeof(uint32_t);
			break;
		case PACKET_FIELD_HAND_STATUS_SECOND_VALUE:
			memcpy(PacketBuffer + PacketBufferLength, packetBytes + offsetof(GPacket, Sequence) + sizeof(uint32_t),
			       sizeof(uint32_t));
			PacketBufferLength += sizeof(uint32_t);
			break;
		case PACKET_FIELD_OBJECT_PLAYER_INDEX:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.Value, sizeof(Packet.Value));
			PacketBufferLength += sizeof(Packet.Value);
			break;
		case PACKET_FIELD_HAND_POSITION:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.HandPosition, sizeof(Packet.HandPosition));
			PacketBufferLength += sizeof(Packet.HandPosition);
			break;
		case PACKET_FIELD_HAND_VELOCITY_HORIZONTAL:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.HandVelocity.x, sizeof(Packet.HandVelocity.x));
			PacketBufferLength += sizeof(Packet.HandVelocity.x);
			memcpy(PacketBuffer + PacketBufferLength, &Packet.HandVelocity.z, sizeof(Packet.HandVelocity.z));
			PacketBufferLength += sizeof(Packet.HandVelocity.z);
			break;
		case PACKET_FIELD_HAND_VELOCITY:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.HandVelocity, sizeof(Packet.HandVelocity));
			PacketBufferLength += sizeof(Packet.HandVelocity);
			break;
		case PACKET_FIELD_HAND_DIRECTION:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.HandDirection, sizeof(Packet.HandDirection));
			PacketBufferLength += sizeof(Packet.HandDirection);
			break;
		case PACKET_FIELD_HAND_UP:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.HandUp, sizeof(Packet.HandUp));
			PacketBufferLength += sizeof(Packet.HandUp);
			break;
		case PACKET_FIELD_SEQUENCE:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.Sequence, sizeof(Packet.Sequence));
			PacketBufferLength += sizeof(Packet.Sequence);
			break;
		case PACKET_FIELD_DATA:
			PacketBuffer[PacketBufferLength++] = Packet.Length;
			memcpy(PacketBuffer + PacketBufferLength, Packet.Bytes, Packet.Length);
			PacketBufferLength += Packet.Length;
			break;
		case PACKET_FIELD_OBJECT_COORDS:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.Position, sizeof(Packet.Position));
			PacketBufferLength += sizeof(Packet.Position);
			break;
		case PACKET_FIELD_OBJECT_FIRST_VALUE:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.Argument, sizeof(Packet.Argument));
			PacketBufferLength += sizeof(Packet.Argument);
			break;
		case PACKET_FIELD_OBJECT_SECOND_VALUE:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.Value, sizeof(Packet.Value));
			PacketBufferLength += sizeof(Packet.Value);
			break;
		case PACKET_FIELD_OBJECT_THIRD_VALUE:
			memcpy(PacketBuffer + PacketBufferLength, packetBytes + offsetof(GPacket, Value) + sizeof(Packet.Value),
			       sizeof(Packet.Value));
			PacketBufferLength += sizeof(Packet.Value);
			break;
		case PACKET_FIELD_MUSIC_MOOD:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.Music, sizeof(Packet.Music));
			PacketBufferLength += sizeof(Packet.Music);
			break;
		case PACKET_FIELD_HAND_PHYSICS:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.Physics, sizeof(Packet.Physics));
			PacketBufferLength += sizeof(Packet.Physics);
			break;
		case PACKET_FIELD_CELL_X:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.CellX, sizeof(Packet.CellX));
			PacketBufferLength += sizeof(Packet.CellX);
			break;
		case PACKET_FIELD_CELL_Z:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.CellZ, sizeof(Packet.CellZ));
			PacketBufferLength += sizeof(Packet.CellZ);
			break;
		case PACKET_FIELD_PAYLOAD_FIRST_BYTE:
			memcpy(PacketBuffer + PacketBufferLength, packetBytes + offsetof(GPacket, ObjectUniqueId), sizeof(uint8_t));
			PacketBufferLength += sizeof(uint8_t);
			break;
		case PACKET_FIELD_PAYLOAD_SECOND_BYTE:
			memcpy(PacketBuffer + PacketBufferLength, packetBytes + offsetof(GPacket, ObjectUniqueId) + sizeof(uint8_t),
			       sizeof(uint8_t));
			PacketBufferLength += sizeof(uint8_t);
			break;
		case PACKET_FIELD_PAYLOAD_THIRD_BYTE:
			memcpy(PacketBuffer + PacketBufferLength,
			       packetBytes + offsetof(GPacket, ObjectUniqueId) + 2 * sizeof(uint8_t), sizeof(uint8_t));
			PacketBufferLength += sizeof(uint8_t);
			break;
		case PACKET_FIELD_FIRST_LONG:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.ObjectIndex, sizeof(Packet.ObjectIndex));
			PacketBufferLength += sizeof(Packet.ObjectIndex);
			break;
		case PACKET_FIELD_SECOND_LONG:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.ObjectUniqueId, sizeof(Packet.ObjectUniqueId));
			PacketBufferLength += sizeof(Packet.ObjectUniqueId);
			break;
		case PACKET_FIELD_FIRST_WORD:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.CellX, sizeof(Packet.CellX));
			PacketBufferLength += sizeof(Packet.CellX);
			break;
		case PACKET_FIELD_SECOND_WORD:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.CellZ, sizeof(Packet.CellZ));
			PacketBufferLength += sizeof(Packet.CellZ);
			break;
		case PACKET_FIELD_THIRD_WORD:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.FirstShort, sizeof(Packet.FirstShort));
			PacketBufferLength += sizeof(Packet.FirstShort);
			break;
		case PACKET_FIELD_FOURTH_WORD:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.SecondShort, sizeof(Packet.SecondShort));
			PacketBufferLength += sizeof(Packet.SecondShort);
			break;
		case PACKET_FIELD_SHORT_X:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.ShortX, sizeof(Packet.ShortX));
			PacketBufferLength += sizeof(Packet.ShortX);
			break;
		case PACKET_FIELD_SHORT_Z:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.ShortZ, sizeof(Packet.ShortZ));
			PacketBufferLength += sizeof(Packet.ShortZ);
			break;
		case PACKET_FIELD_FIRST_USHORT:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.FirstShort, sizeof(Packet.FirstShort));
			PacketBufferLength += sizeof(Packet.FirstShort);
			break;
		case PACKET_FIELD_SECOND_USHORT:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.SecondShort, sizeof(Packet.SecondShort));
			PacketBufferLength += sizeof(Packet.SecondShort);
			break;
		case PACKET_FIELD_COORDS_FIRST_USHORT:
			memcpy(PacketBuffer + PacketBufferLength, packetBytes + offsetof(GPacket, End), sizeof(uint16_t));
			PacketBufferLength += sizeof(uint16_t);
			break;
		case PACKET_FIELD_COORDS_SECOND_USHORT:
			memcpy(PacketBuffer + PacketBufferLength, packetBytes + offsetof(GPacket, End) + sizeof(uint16_t),
			       sizeof(uint16_t));
			PacketBufferLength += sizeof(uint16_t);
			break;
		case PACKET_FIELD_LONG_VALUE:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.LongValue, sizeof(Packet.LongValue));
			PacketBufferLength += sizeof(Packet.LongValue);
			break;
		case PACKET_FIELD_START_COORDS:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.Start, sizeof(Packet.Start));
			PacketBufferLength += sizeof(Packet.Start);
			break;
		case PACKET_FIELD_COORDS_VALUE:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.Value, sizeof(Packet.Value));
			PacketBufferLength += sizeof(Packet.Value);
			break;
		case PACKET_FIELD_END_COORDS:
			memcpy(PacketBuffer + PacketBufferLength, &Packet.End, sizeof(Packet.End));
			PacketBufferLength += sizeof(Packet.End);
			break;
		case PACKET_FIELD_COMPRESSED_HAND_VELOCITY: {
			int16_t y = static_cast<int16_t>(Packet.HandVelocity.y * directionCompressionScale);
			int16_t z = static_cast<int16_t>(Packet.HandVelocity.z * directionCompressionScale);
			int16_t x = static_cast<int16_t>(Packet.HandVelocity.x * directionCompressionScale);
			memcpy(PacketBuffer + PacketBufferLength, &x, sizeof(x));
			PacketBufferLength += sizeof(x);
			memcpy(PacketBuffer + PacketBufferLength, &y, sizeof(y));
			PacketBufferLength += sizeof(y);
			memcpy(PacketBuffer + PacketBufferLength, &z, sizeof(z));
			PacketBufferLength += sizeof(z);
			break;
		}
		case PACKET_FIELD_COMPRESSED_HAND_DIRECTION: {
			int16_t y = static_cast<int16_t>(Packet.HandDirection.y * directionCompressionScale);
			int16_t z = static_cast<int16_t>(Packet.HandDirection.z * directionCompressionScale);
			int16_t x = static_cast<int16_t>(Packet.HandDirection.x * directionCompressionScale);
			memcpy(PacketBuffer + PacketBufferLength, &x, sizeof(x));
			PacketBufferLength += sizeof(x);
			memcpy(PacketBuffer + PacketBufferLength, &y, sizeof(y));
			PacketBufferLength += sizeof(y);
			memcpy(PacketBuffer + PacketBufferLength, &z, sizeof(z));
			PacketBufferLength += sizeof(z);
			break;
		}
		case PACKET_FIELD_COMPRESSED_HAND_UP: {
			int16_t y = static_cast<int16_t>(Packet.HandUp.y * directionCompressionScale);
			int16_t z = static_cast<int16_t>(Packet.HandUp.z * directionCompressionScale);
			int16_t x = static_cast<int16_t>(Packet.HandUp.x * directionCompressionScale);
			memcpy(PacketBuffer + PacketBufferLength, &x, sizeof(x));
			PacketBufferLength += sizeof(x);
			memcpy(PacketBuffer + PacketBufferLength, &y, sizeof(y));
			PacketBufferLength += sizeof(y);
			memcpy(PacketBuffer + PacketBufferLength, &z, sizeof(z));
			PacketBufferLength += sizeof(z);
			break;
		}
		default:
			break;
		}
	}
	if (PacketBuffer[0] == numberOfPacketsBeforeFlush)
	{
		FlushPacketBuffer();
	}
}

void* GGame::DecompressPacket(GPacket& packet, void* data)
{
	uint8_t*    buffer = static_cast<uint8_t*>(data);
	uint8_t*    packetBytes = reinterpret_cast<uint8_t*>(&packet);
	const float directionDecompressionScale = 1.0f / 12.7998046875f;
	PacketReadOffset = 0;
	memset(&packet, 0, sizeof(packet));
	uint8_t functionNumber = buffer[PacketReadOffset++];
	packet.Type = buffer[PacketReadOffset++];
	for (uint8_t fieldIndex = 0; PacketFields[functionNumber][fieldIndex] != PACKET_FIELD_END; ++fieldIndex)
	{
		switch (PacketFields[functionNumber][fieldIndex])
		{
		case PACKET_FIELD_OBJECT:
			memcpy(&packet.ObjectIndex, buffer + PacketReadOffset, sizeof(packet.ObjectIndex));
			PacketReadOffset += sizeof(packet.ObjectIndex);
			if (packet.ObjectIndex)
			{
				memcpy(&packet.ObjectUniqueId, buffer + PacketReadOffset, sizeof(packet.ObjectUniqueId));
				PacketReadOffset += sizeof(packet.ObjectUniqueId);
			}
			else
			{
				packet.ObjectUniqueId = 0;
			}
			break;
		case PACKET_FIELD_OBJECT_VALUE_PAIR:
			memcpy(packetBytes + offsetof(GPacket, Argument), buffer + PacketReadOffset,
			       sizeof(packet.Argument) + sizeof(packet.Value));
			PacketReadOffset += sizeof(packet.Argument) + sizeof(packet.Value);
			break;
		case PACKET_FIELD_GESTURE:
			memcpy(&packet.GestureData, buffer + PacketReadOffset, sizeof(packet.GestureData));
			PacketReadOffset += sizeof(packet.GestureData);
			break;
		case PACKET_FIELD_FLOAT:
		case PACKET_FIELD_OBJECT_FIRST_VALUE:
			memcpy(&packet.FloatValue, buffer + PacketReadOffset, sizeof(packet.FloatValue));
			PacketReadOffset += sizeof(packet.FloatValue);
			break;
		case PACKET_FIELD_HAND_STATUS_FIRST_VALUE:
			memcpy(packetBytes + offsetof(GPacket, Sequence), buffer + PacketReadOffset, sizeof(uint32_t));
			PacketReadOffset += sizeof(uint32_t);
			break;
		case PACKET_FIELD_HAND_STATUS_SECOND_VALUE:
			memcpy(packetBytes + offsetof(GPacket, Sequence) + sizeof(uint32_t), buffer + PacketReadOffset,
			       sizeof(uint32_t));
			PacketReadOffset += sizeof(uint32_t);
			break;
		case PACKET_FIELD_OBJECT_PLAYER_INDEX:
		case PACKET_FIELD_OBJECT_SECOND_VALUE:
			memcpy(&packet.Value, buffer + PacketReadOffset, sizeof(packet.Value));
			PacketReadOffset += sizeof(packet.Value);
			break;
		case PACKET_FIELD_HAND_POSITION:
		case PACKET_FIELD_OBJECT_COORDS:
			memcpy(&packet.HandPosition, buffer + PacketReadOffset, sizeof(packet.HandPosition));
			PacketReadOffset += sizeof(packet.HandPosition);
			break;
		case PACKET_FIELD_HAND_VELOCITY_HORIZONTAL:
			packet.HandVelocity.y = 0.0f;
			memcpy(&packet.HandVelocity.x, buffer + PacketReadOffset, sizeof(packet.HandVelocity.x));
			PacketReadOffset += sizeof(packet.HandVelocity.x);
			memcpy(&packet.HandVelocity.z, buffer + PacketReadOffset, sizeof(packet.HandVelocity.z));
			PacketReadOffset += sizeof(packet.HandVelocity.z);
			break;
		case PACKET_FIELD_HAND_VELOCITY:
			memcpy(&packet.HandVelocity, buffer + PacketReadOffset, sizeof(packet.HandVelocity));
			PacketReadOffset += sizeof(packet.HandVelocity);
			break;
		case PACKET_FIELD_HAND_DIRECTION:
			memcpy(&packet.HandDirection, buffer + PacketReadOffset, sizeof(packet.HandDirection));
			PacketReadOffset += sizeof(packet.HandDirection);
			break;
		case PACKET_FIELD_HAND_UP:
			memcpy(&packet.HandUp, buffer + PacketReadOffset, sizeof(packet.HandUp));
			PacketReadOffset += sizeof(packet.HandUp);
			break;
		case PACKET_FIELD_SEQUENCE:
			packet.Sequence = buffer[PacketReadOffset++];
			break;
		case PACKET_FIELD_DATA:
			packet.Length = buffer[PacketReadOffset++];
			memcpy(packet.Bytes, buffer + PacketReadOffset, packet.Length);
			PacketReadOffset += packet.Length;
			break;
		case PACKET_FIELD_OBJECT_THIRD_VALUE:
			memcpy(packetBytes + offsetof(GPacket, Value) + sizeof(packet.Value), buffer + PacketReadOffset,
			       sizeof(packet.Value));
			PacketReadOffset += sizeof(packet.Value);
			break;
		case PACKET_FIELD_MUSIC_MOOD:
			memcpy(&packet.Music, buffer + PacketReadOffset, sizeof(packet.Music));
			PacketReadOffset += sizeof(packet.Music);
			break;
		case PACKET_FIELD_HAND_PHYSICS:
			memcpy(&packet.Physics, buffer + PacketReadOffset, sizeof(packet.Physics));
			PacketReadOffset += sizeof(packet.Physics);
			break;
		case PACKET_FIELD_CELL_X:
		case PACKET_FIELD_FIRST_WORD:
		case PACKET_FIELD_SHORT_X:
			memcpy(&packet.CellX, buffer + PacketReadOffset, sizeof(packet.CellX));
			PacketReadOffset += sizeof(packet.CellX);
			break;
		case PACKET_FIELD_CELL_Z:
			memcpy(&packet.CellZ, buffer + PacketReadOffset, sizeof(packet.CellZ));
			PacketReadOffset += sizeof(packet.CellZ);
			break;
		case PACKET_FIELD_PAYLOAD_FIRST_BYTE:
			packetBytes[offsetof(GPacket, ObjectUniqueId)] = buffer[PacketReadOffset++];
			break;
		case PACKET_FIELD_PAYLOAD_SECOND_BYTE:
			packetBytes[offsetof(GPacket, ObjectUniqueId) + sizeof(uint8_t)] = buffer[PacketReadOffset++];
			break;
		case PACKET_FIELD_PAYLOAD_THIRD_BYTE:
			packetBytes[offsetof(GPacket, ObjectUniqueId) + 2 * sizeof(uint8_t)] = buffer[PacketReadOffset++];
			break;
		case PACKET_FIELD_FIRST_LONG:
			memcpy(&packet.ObjectIndex, buffer + PacketReadOffset, sizeof(packet.ObjectIndex));
			PacketReadOffset += sizeof(packet.ObjectIndex);
			break;
		case PACKET_FIELD_SECOND_LONG:
		case PACKET_FIELD_LONG_VALUE:
			memcpy(&packet.ObjectUniqueId, buffer + PacketReadOffset, sizeof(packet.ObjectUniqueId));
			PacketReadOffset += sizeof(packet.ObjectUniqueId);
			break;
		case PACKET_FIELD_SECOND_WORD:
		case PACKET_FIELD_SHORT_Z:
			memcpy(&packet.ShortZ, buffer + PacketReadOffset, sizeof(packet.ShortZ));
			PacketReadOffset += sizeof(packet.ShortZ);
			break;
		case PACKET_FIELD_THIRD_WORD:
		case PACKET_FIELD_FIRST_USHORT:
			memcpy(&packet.FirstShort, buffer + PacketReadOffset, sizeof(packet.FirstShort));
			PacketReadOffset += sizeof(packet.FirstShort);
			break;
		case PACKET_FIELD_FOURTH_WORD:
		case PACKET_FIELD_SECOND_USHORT:
			memcpy(&packet.SecondShort, buffer + PacketReadOffset, sizeof(packet.SecondShort));
			PacketReadOffset += sizeof(packet.SecondShort);
			break;
		case PACKET_FIELD_COORDS_FIRST_USHORT:
			memcpy(packetBytes + offsetof(GPacket, End), buffer + PacketReadOffset, sizeof(uint16_t));
			PacketReadOffset += sizeof(uint16_t);
			break;
		case PACKET_FIELD_COORDS_SECOND_USHORT:
			memcpy(packetBytes + offsetof(GPacket, End) + sizeof(uint16_t), buffer + PacketReadOffset,
			       sizeof(uint16_t));
			PacketReadOffset += sizeof(uint16_t);
			break;
		case PACKET_FIELD_START_COORDS:
			memcpy(&packet.Start, buffer + PacketReadOffset, sizeof(packet.Start));
			PacketReadOffset += sizeof(packet.Start);
			break;
		case PACKET_FIELD_COORDS_VALUE:
			memcpy(&packet.Value, buffer + PacketReadOffset, sizeof(packet.Value));
			PacketReadOffset += sizeof(packet.Value);
			break;
		case PACKET_FIELD_END_COORDS:
			memcpy(&packet.End, buffer + PacketReadOffset, sizeof(packet.End));
			PacketReadOffset += sizeof(packet.End);
			break;
		case PACKET_FIELD_COMPRESSED_HAND_VELOCITY: {
			uint16_t x;
			memcpy(&x, buffer + PacketReadOffset, sizeof(x));
			PacketReadOffset += sizeof(x);
			uint16_t y;
			memcpy(&y, buffer + PacketReadOffset, sizeof(y));
			PacketReadOffset += sizeof(y);
			uint16_t z;
			memcpy(&z, buffer + PacketReadOffset, sizeof(z));
			PacketReadOffset += sizeof(z);
			packet.HandVelocity.x = x * directionDecompressionScale;
			packet.HandVelocity.y = y * directionDecompressionScale;
			packet.HandVelocity.z = z * directionDecompressionScale;
			break;
		}
		case PACKET_FIELD_COMPRESSED_HAND_DIRECTION: {
			uint16_t x;
			memcpy(&x, buffer + PacketReadOffset, sizeof(x));
			PacketReadOffset += sizeof(x);
			uint16_t y;
			memcpy(&y, buffer + PacketReadOffset, sizeof(y));
			PacketReadOffset += sizeof(y);
			uint16_t z;
			memcpy(&z, buffer + PacketReadOffset, sizeof(z));
			PacketReadOffset += sizeof(z);
			packet.HandDirection.x = x * directionDecompressionScale;
			packet.HandDirection.y = y * directionDecompressionScale;
			packet.HandDirection.z = z * directionDecompressionScale;
			break;
		}
		case PACKET_FIELD_COMPRESSED_HAND_UP: {
			uint16_t x;
			memcpy(&x, buffer + PacketReadOffset, sizeof(x));
			PacketReadOffset += sizeof(x);
			uint16_t y;
			memcpy(&y, buffer + PacketReadOffset, sizeof(y));
			PacketReadOffset += sizeof(y);
			uint16_t z;
			memcpy(&z, buffer + PacketReadOffset, sizeof(z));
			PacketReadOffset += sizeof(z);
			packet.HandUp.x = x * directionDecompressionScale;
			packet.HandUp.y = y * directionDecompressionScale;
			packet.HandUp.z = z * directionDecompressionScale;
			break;
		}
		default:
			break;
		}
	}
	return buffer + PacketReadOffset;
}

// BW1W120 00552f80 BW1M119 01039330
bool32_t GGame::IsMultiplayerGame() const
{
	if (network.session == NULL)
	{
		return 0;
	}
	return !network.session->IsSinglePlayer();
}

// BW1W120 00552fa0 BW1M119 010adff0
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
	for (LHLinkedListIterator<Town*> it(g_game->GameLists.TownList); it.MoreToDo(); it++)
	{
		Town* town = it.Get();
		if (closest != NULL && !(coords.GetDistance(town->Pos) < closestDistance))
		{
			continue;
		}
		closest = town;
		closestDistance = coords.GetDistance(town->Pos);
	}
	return closest;
}

bool32_t GGame::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char scriptCommand[200];
	char scratchText[100];

	sprintf(scratchText, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_SET_LAND_NUMBER), LandNumber);
	file.Write(scratchText, strlen(scratchText), NULL);
	if (GLandscape::Filename[0] != '\0')
	{
		const char* landscapeFilename = SavingMap == true ? "oos.lnd" : GLandscape::Filename;
		sprintf(scratchText, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_LOAD_LANDSCAPE), landscapeFilename);
		file.Write(scratchText, strlen(scratchText), NULL);
	}
	sprintf(scriptCommand, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_START_CAMERA_POS),
	        StartCameraCoords.ConvertToText(scratchText));
	GSetup::WriteToFile(this, file, scriptCommand, strlen(scriptCommand));
	GLandBalance::SaveObject(file, coords);
	const char* flyByFilename = FlyByFilename;
	if (flyByFilename != NULL && flyByFilename[0] != '\0')
	{
		sprintf(scriptCommand, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_FLY_BY_FILE), flyByFilename);
		GSetup::WriteToFile(this, file, scriptCommand, strlen(scriptCommand));
	}
	sprintf(scriptCommand, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_SET_TOWN_INFLUENCE_MULTIPLIER),
	        TownInfluenceMultiplier);
	GSetup::WriteToFile(this, file, scriptCommand, strlen(scriptCommand));
	sprintf(scriptCommand, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_SET_PLAYER_INFLUENCE_MULTIPLIER),
	        PlayerInfluenceMultiplier);
	GSetup::WriteToFile(this, file, scriptCommand, strlen(scriptCommand));
	sprintf(scriptCommand, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_SET_NIGHTTIME),
	        GGameInfo::Info.VisualTimeCycleDuration, GGameInfo::Info.VisualTimeCyclePercentageNight,
	        GGameInfo::Info.VisualTimeCyclePercentageDusk);
	GSetup::WriteToFile(this, file, scriptCommand, strlen(scriptCommand));
	return true;
}

void GGame::GoInsideCitadel(unsigned long room, bool32_t force)
{
	Citadel* citadel = NULL;
#ifdef VERSION_BW1WCI
	if (force || (g_game->GetCamera() != NULL && !g_game->GetCamera()->GetCurrentMode()->IsScriptedMode()))
#else
	if (force || !g_game->help_system->IsInScriptWideScreen())
#endif
	{
		citadel = g_game->MyPlayer()->GetCitadel();
	}
	if (citadel == NULL && CurrentRoom == TEMPLE_ROOM_COUNT && !g_game->GameOverStarted)
	{
		return;
	}

	if (!g_game->GameOverStarted && CurrentRoom == TEMPLE_ROOM_COUNT)
	{
		if (g_game->MyPlayer()->GetCitadel() == NULL || g_game->MyPlayer()->GetCitadel()->GetCitadelHeart() == NULL ||
		    !g_game->MyPlayer()->GetCitadel()->GetCitadelHeart()->IsBuilt() ||
		    !g_game->temple->GetRoom(static_cast<TempleRoomsEnum>(room))->IsAvailable())
		{
			return;
		}
	}

	if (!g_game->IsInCitadel())
	{
		if (MyPlayer()->GetHumanNumberInPlayer() > 0)
		{
			Creature* creature = MyPlayer()->GetCreature();
			if (creature != NULL)
			{
				GInterfaceStatus* interfaceStatus = MyInterfaceStatus();
				if (creature->GetInterfaceStatusLeashOn() == interfaceStatus)
				{
					g_game->SetPacket(PACKET_TYPE_RELEASE_LEASH);
				}
			}
		}
		PausedBeforeEnteringCitadel = g_game->Paused;
		if (!IsMultiplayerGame())
		{
			PauseGame(true);
		}
		if (help_system != NULL)
		{
			help_system->SaveTextOnTempleEntry();
		}
		if (CurrentRoom == TEMPLE_ROOM_COUNT)
		{
			if (citadel != NULL)
			{
				citadel->CreateInsideVillagers();
			}
			const long               citadelEntryThumbnail = 4;
			ScriptedScreenShot::Shot shot;
			shot.Thumbnail = citadelEntryThumbnail;
			SaveGameRoom::FindTextureFilenameTemporaryWithPath(shot.PictureTexture);
			SaveGameRoom::FindTextureFilenameTemporaryWithPath(shot.ThumbnailTexture);
			ScriptedScreenShot::Request(&shot, false, NULL, NULL);
		}
		RemoveAllPlayerSparkles();
		ViewMode = GAME_VIEW_MODE_INSIDE_CITADEL;
		g_game->temple->InitEngine(static_cast<TempleRoomsEnum>(room), true,
		                           g_game->help_system->IsInScriptWideScreen());
		LHSys::GetMouse().Buttons &= ~(LH_MOUSE_BUTTON_LEFT_DOWN | LH_MOUSE_BUTTON_RIGHT_DOWN);
	}
	else
	{
		DialogBoxBase::HideAll();
		g_game->temple->GoToRoom(static_cast<TempleRoomsEnum>(room));
	}
}

// BW1W120 00554090 BW1M119 01366f90
bool32_t GGame::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		char* revision = "$Revision: 756 $";
		file.WriteArray(revision, strlen(revision) + 1);
		file.WriteIt(GameFlags);
		file.WriteIt(LandNumber);
		for (uint32_t player = 0; player < 8; ++player)
		{
			file.WritePtr(&players[player]);
		}
		file.WriteSafe(data);
		file.WriteIt(PlayerIndex);
		unsigned char creatureFlags = 0;
		Creature*     creature = players[PlayerIndex].creature.Get();
#ifndef VERSION_BW1W100
		script_creature_curse.Init(creature);
#endif
		if (creature)
		{
			// The original combines low bytes by addition, without Boolean normalization.
			creatureFlags = (unsigned char)creature->LeashEnabled[LEASH_TYPE_EVIL] +
			                2 * (unsigned char)creature->LeashEnabled[LEASH_TYPE_ROPE] +
			                4 * (unsigned char)creature->LeashEnabled[LEASH_TYPE_GOOD];
		}
		file.WriteIt(creatureFlags);
		file.WriteIt(field_0x205a5c);
		file.WriteIt(field_0x205ba0);
		GameLists.Save(file);
		file.WriteIt(field_0x205d34);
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

		// Init/Close manage a stack of current covers and shared texture resources.
		SnowCover* temporarySnow = NULL;
		if (!SnowCover::g_snowcover)
		{
			temporarySnow = (SnowCover*)::operator new(sizeof(SnowCover), "C:\\dev\\MP\\Black\\Game.cpp", 0x1c4e);
			temporarySnow->Init();
		}
		file.WriteArray(SnowCover::g_snowcover->Depth, SNOW_COVER_SIZE * SNOW_COVER_SIZE);
		file.WriteArray(SnowCover::g_snowcover->BlockMelt, SNOW_COVER_BLOCKS_SIDE * SNOW_COVER_BLOCKS_SIDE);
		file.WriteIt(SnowCover::g_snowcover->MeltTimer);
		file.WriteIt(SnowCover::g_snowcover->MeltStep);
		if (temporarySnow)
		{
			temporarySnow->Close();
			::operator delete(temporarySnow);
		}
		file.WriteIt(LH3DAtmos::ambient);
		file.WriteIt(StartType);
		file.WriteIt(ScriptRebootRequested);
		file.WriteIt(SkirmishGame);
		file.WriteIt(GameOverStarted);
		file.WriteIt(LocalPlayerHadCitadel);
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
		return true;
	}
	return false;
}

// BW1W120 00554830 BW1M119 0154ca00
bool32_t GGame::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		char revision[256];
		file.ReadArray(revision);
		file.ReadIt(GameFlags);
		file.ReadIt(LandNumber);
		GameThing* player;
		for (uint32_t i = 0; i < 8; ++i)
		{
			// The factory loads into existing embedded players using their saved identity.
			file.ReadPtr(&player);
		}
		file.ReadSafe(data);
		file.ReadIt(PlayerIndex);
		file.ReadIt(GameOSFile::LoadedCreatureFlags);
		NeutralPlayerIndex = 7;
		file.ReadIt(field_0x205a5c);
		file.ReadIt(field_0x205ba0);
		GameLists.Load(file);
		file.ReadIt(field_0x205d34);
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
		if (!SnowCover::g_snowcover)
		{
			temporarySnow = (SnowCover*)::operator new(sizeof(SnowCover), "C:\\dev\\MP\\Black\\Game.cpp", 0x1d00);
			temporarySnow->Init();
		}
		file.ReadArray(SnowCover::g_snowcover->Depth);
		file.ReadArray(SnowCover::g_snowcover->BlockMelt);
		file.ReadIt(SnowCover::g_snowcover->MeltTimer);
		file.ReadIt(SnowCover::g_snowcover->MeltStep);
		if (temporarySnow)
		{
			temporarySnow->Close();
			::operator delete(temporarySnow);
		}
		file.ReadIt(LH3DAtmos::ambient);
		memset(&LH3DAtmos::ambient, 0, sizeof(LH3DAtmos::ambient));
		file.ReadIt(StartType);
		file.ReadIt(ScriptRebootRequested);
		file.ReadIt(SkirmishGame);
		file.ReadIt(GameOverStarted);
		file.ReadIt(LocalPlayerHadCitadel);
		file.ReadIt(GameOSFile::LastAutoSaveTurn);
		GameOSFile::LastAutoSaveTurn = GGame::g_game->data.GameTurn;
		InstantLoadTurn = GGame::g_game->data.GameTurn;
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
		return true;
	}
	return false;
}

// BW1W120 00555080 BW1M119 01367ec0
void GGame::ResolveLoad()
{
	GInterface& playerInterface = *GGame::g_game->MyInterface();
	CHand*      hand = playerInterface.hand.Get();
	if (hand)
	{
		hand->ResolveLoad();
	}
	RenderTimeInc = 0;
	RenderTime = data.GameTurn * 100;
	LH3DTech::g_game_time_inc = 0;
	TimeInc = RenderTimeInc;
	TurnFraction = 0.0f;
	GLandBalance::ReInit();
	help_system->ResolveLoad();
}

#ifndef VERSION_BW1W100
bool32_t GGame::CurrentProfileHasACreature()
{
	LHPlayer* player = GetMyLHPlayer();
	if (player != NULL)
	{
		char creatureMindPath[512];
		sprintf(creatureMindPath, ".\\Scripts\\CreatureMind\\%s", player->UserFilename);
		if (LHOSFile::Exists(creatureMindPath) == LH_FILE_RESULT_OK)
		{
			return true;
		}
	}
	return false;
}
#endif

void GGame::SetUnusedCitadelComputerPlayers()
{
	for (GPlayer* player = GetNextPlayer(NULL); player != NULL; player = GetNextPlayer(player))
	{
		if (player->type == PLAYER_TYPE_HUMAN || player->type == PLAYER_TYPE_COMPUTER || player->citadel.Get() == NULL)
		{
			continue;
		}

#if defined(VERSION_BW1W100)
		const uint32_t name_index = GAME_RAND(7834, 99);
		const uint32_t creature_type = GAME_RAND(7835, CREATURE_TYPE_SHEEP);
#elif defined(VERSION_BW1W110)
		const uint32_t name_index = GAME_RAND(7982, 99);
		const uint32_t creature_type = GAME_RAND(7983, CREATURE_TYPE_SHEEP);
#elif defined(VERSION_BW1W130)
		const uint32_t name_index = GAME_RAND(8103, 99);
		const uint32_t creature_type = GAME_RAND(8104, CREATURE_TYPE_SHEEP);
#elif defined(VERSION_BW1WCI)
		const uint32_t name_index = GAME_RAND(8105, 99);
		const uint32_t creature_type = GAME_RAND(8106, CREATURE_TYPE_SHEEP);
#else
		const uint32_t name_index = GAME_RAND(8007, 99);
		const uint32_t creature_type = GAME_RAND(8008, CREATURE_TYPE_SHEEP);
#endif
		player->ToggleComputerPlayer(true);
		Creature* creature = Creature::Create(player->citadel.Get()->GetCreatureHomePos(),
		                                      &CreatureInfo::GetInfo()[creature_type], player);
#if defined(VERSION_BW1WCI)
		const uint32_t first_name = HELP_TEXT_SPOOKY_NAMES_01;
#else
		const uint32_t first_name = 0;
#endif
		wcsncpy(creature->name, HelpTextDataBase::HelpTextDatabase.GetHelpText(first_name + name_index),
		        ARRAY_SIZE(creature->name));
		for (uint32_t phase = DEVELOPMENT_PHASE_INITIAL; phase < DEVELOPMENT_PHASE_FULLY_MATURE; phase++)
		{
			creature->MoveToDevelopmentPhase(static_cast<DEVELOPMENT_PHASE>(phase), false);
		}
	}
}

void GGame::SetLandBalance(unsigned long index, float balance, GPlayer* player)
{
	GLandBalance::Init(static_cast<GLandBalance::LAND_BALANCE>(index), balance, player);
}

void GGame::ProcessWeather()
{
	LHInetWeather::Weather.ProcessWeather();
}

int GetAlexTimeInc()
{
	const int minimum_time_increment = 0;
	const int maximum_time_increment = 500;
	if (GGame::g_game->IsInCitadel())
	{
		const int elapsed = LH3DTech::g_delta_time;
		if (elapsed > minimum_time_increment)
		{
			if (elapsed < maximum_time_increment)
			{
				return elapsed;
			}
			return maximum_time_increment;
		}
	}
	else
	{
		const int elapsed = LH3DTech::GetGameTimeInc();
		if (elapsed > minimum_time_increment)
		{
			if (static_cast<unsigned int>(elapsed) < static_cast<unsigned int>(maximum_time_increment))
			{
				return elapsed;
			}
			return maximum_time_increment;
		}
	}
	return minimum_time_increment;
}

uint32_t GGame::GetCameraTimeInc()
{
	if (g_game->help_system->IsInScriptWideScreen())
	{
		return LH3DTech::g_game_time_inc;
	}
	return LH3DTech::g_delta_time;
}

// BW1W120 00555850 BW1M119 01053ef0
GInterface* GGame::MyInterface()
{
	return players[PlayerIndex].GetRealInterface(field_0x205a5a);
}

uint32_t GGame::GetInterfaceUpdateCount()
{
	const uint32_t updatesInInternetLobby = 3;
	const uint32_t updatesElsewhere = 1;
	return g_game->Lobby == GAME_LOBBY_INTERNET ? updatesInInternetLobby : updatesElsewhere;
}

void GGame::AttemptQuitOfMultiplayerGame()
{
	FrontEnd::EndGameDialog->GameContinues = true;
	LHPlayer*         player = g_game->MyInterface()->player;
	GameStatsPackage* package = GameStats::GetPackage();
	bool              internetLobby = MPFEConnectionStatus::Status.IsInternetLobby();
	bool              teamGame = static_cast<bool>(player->ClanID);
	int               playerIndex = g_game->PlayerIndex;
	FrontEnd::EndGameDialog->ShowResult(END_GAME_RESULT_NONE, playerIndex, teamGame, internetLobby, package);
}

LHPlayer* GGame::GetTeamLeaderLHPlayer()
{
	LHPlayer*     leader = NULL;
	unsigned long teamMemberNumber = 0;
	GPlayer*      player = MyPlayer();
	for (unsigned long index = 0; index < MAX_PLAYER_INTERFACES; ++index)
	{
		GInterface* playerInterface = player->GetRealInterface(index);
		if (playerInterface == NULL || playerInterface->player == NULL)
		{
			continue;
		}
		LHPlayer* member = playerInterface->player;
		if (teamMemberNumber < member->TeamMemberNumber || leader == NULL)
		{
			leader = member;
			teamMemberNumber = member->TeamMemberNumber;
		}
	}
	return leader;
}

LHPlayer* GGame::GetMyLHPlayer()
{
	return g_game->MyInterface()->player;
}

// BW1W120 00555880 BW1M119 01062630
GInterfaceStatus* GGame::MyInterfaceStatus()
{
	return MyInterface()->status;
}

#ifndef VERSION_BW1W100
void GGame::ProcessDebugGameDataPacket(void* data, int, GPlayer* player)
{
	const int forceOutOfSync = 0;
	if (*static_cast<const int*>(data) == forceOutOfSync && !player->ComputerPlayer->IsActive())
	{
		player->ToggleComputerPlayer(!player->ComputerPlayer->IsActive());
	}
}
#endif
