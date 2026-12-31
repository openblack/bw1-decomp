#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#ifndef VERSION_BW1WCI
#include "MapCoordsMeters.h"
#endif
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include <Lionhead/LH3DLib/development/RPHolder.h>
#include "GestureConstants.h"
#include "TimerConstants.h"
#include "PCInput.h"

#include <math.h>    /* For sqrt */
#include <stdio.h>   /* For FILE, fopen, fclose, fprintf, fread, fwrite, fseek, sprintf */
#include <stdlib.h>  /* For abs, _sleep */
#include <string.h>  /* For strcpy, strcat, strlen, strrchr */
#include <io.h>      /* For _unlink */
#include <windows.h> /* For MAX_PATH */

#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include <Lionhead/LH3DLib/development/LH3DFade.h>
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObjectHair.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <Lionhead/LHLib/ver5.0/LHKey.h>
#include <Lionhead/LH3DLib/development/RPFollow.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUtils.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>

#include "Audio.h"
#include "Bookmark.h"
#include "Camera.h"
#include "Citadel.h"
#include "CitadelHeart.h"
#include "CameraModeFollow.h"
#include "CameraModeNew3.h"
#include "ControlMap.h"
#include "Creature.h"
#include "Creature3D.h"
#include "DialogBoxBase.h"
#ifdef VERSION_BW1WCI
#include "CreatureMental.h"
#include "CreatureRoomScreenShots.h"
#include "Field.h"
#include "FieldTypeInfo.h"
#endif
#include "Footpath.h"
#include "FootpathLink.h"
#include "FrontEnd.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "GameStats.h"
#include "GameVideo.h"
#include "GatheringInterface.h"
#include "Global.h"
#include "HelpSystem.h"
#include "HelpText.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "LeashStatus.h"
#include "LandAlignement.h"
#include "LHInetWeather.h"
#include "Living.h"
#include "MainMenu.h"
#include "PlannedTownCitadelHeart.h"
#include "PlayerProfile.h"
#include "PSysEditor.h"
#include "SafeDisc.h"
#ifdef VERSION_BW1WCI
#include "SaveGameRoom.h"
#endif
#include "Script.h"
#include "Setup.h"
#include "StartGameBox.h"
#include "StatsBox.h"
#include "Temple.h"
#include "Town.h"
#include "alexmfc.h"

#if defined(VERSION_BW1W100)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 19)
#elif defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) <= 902 ? 34 : (line) < 3934 ? 0 : 322))
#endif

#if defined(VERSION_BW1W100)
static SafeDiscMarker Markers[3] = {
	{
		/* Record */ {
			/* Seed */ {{0xf3, 0x05, 0xc9, 0x66, 0x33, 0x25, 0xbb, 0x66, 0xe6, 0x0b, 0x92, 0xcd,
                         0x89, 0x02, 0x04, 0x34, 0xcd, 0x17, 0x24, 0x9b, 0xbf, 0x1d, 0xed, 0x01}},
			/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
			/* Checksum */ 0xa0, // runtime value
			/* Unk1 */ {0x29, 0x7f, 0xcf, 0x99, 0x2f, 0x48, 0x36, 0x8a, 0x25, 0x01, 0x9d, 0x7f, 0x3b, 0xda, 0x03, 0x7a,
                        0x41, 0xa3, 0x6a, 0x34, 0x54, 0x73, 0xd1, 0x43, 0x4d, 0x35, 0x38, 0xc6, 0x01, 0xb1, 0x9e},
			/* Type */ 0x00000010,
			/* Magic */ 0x419f56e7,
			/* Unk2 */ {0xed, 0x8f, 0x20, 0xf8, 0x05, 0x88, 0xce, 0x30, 0x8c, 0x87, 0xa6, 0x6d, 0xc0, 0x94, 0x5c, 0x34},
			/* ANext */ 0x6e7d7cef,    // runtime value
			/* BWrapVA */ 0xd51991b2,  // runtime value
			/* CDesc */ 0x3c80da59,    // runtime value
			/* DRuntime */ 0xa3a3e198, // runtime value
			/* EStatic */ 0x09a194bb,
			/* FStatic */ 0x706a9aae,
			/* Cookie */ {0xe7, 0x86, 0xcf, 0x45, 0x57}, // runtime value
			/* Pad3 */ 0x00,
		},
	},
	{
		/* Record */ {
			/* Seed */ {{0xd8, 0x19, 0x49, 0x0b, 0x90, 0x38, 0x3b, 0x0b, 0xb0, 0xf2, 0xdd, 0x16,
                         0xf8, 0x5e, 0x84, 0x21, 0x62, 0x67, 0x24, 0x2d, 0x38, 0x81, 0x6d, 0x38}},
			/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
			/* Checksum */ 0xed, // runtime value
			/* Unk1 */ {0xb4, 0xff, 0x4e, 0xc1, 0xce, 0x48, 0x5a, 0x99, 0xc8, 0xb1, 0x65, 0x71, 0x02, 0xdb, 0x70, 0x4d,
                        0x1c, 0x24, 0x7c, 0x50, 0x25, 0x72, 0x87, 0x82, 0x4f, 0xb6, 0x92, 0xfe, 0x38, 0xb0, 0x9d},
			/* Type */ 0x00000010,
			/* Magic */ 0x419f56e7,
			/* Unk2 */ {0x75, 0xeb, 0x10, 0x99, 0x82, 0xf6, 0xcb, 0x6d, 0x00, 0x4d, 0x05, 0xea, 0x64, 0x99, 0xb2, 0x5a},
			/* ANext */ 0xec70dfb8,    // runtime value
			/* BWrapVA */ 0xf8172be0,  // runtime value
			/* CDesc */ 0x031e0346,    // runtime value
			/* DRuntime */ 0x0fa10310, // runtime value
			/* EStatic */ 0x1a238618,
			/* FStatic */ 0x256c9ff0,
			/* Cookie */ {0x0c, 0x80, 0x20, 0x9c, 0x31}, // runtime value
			/* Pad3 */ 0x00,
		},
	},
	{
		/* Record */ {
			/* Seed */ {{0x59, 0x13, 0xf0, 0x2e, 0x89, 0x32, 0x82, 0x2e, 0xc2, 0xb5, 0x91, 0x5d,
                         0x0b, 0x2e, 0x8f, 0x8c, 0x67, 0x4d, 0xc0, 0xbb, 0xbd, 0x60, 0xb0, 0xea}},
			/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
			/* Checksum */ 0x6a, // runtime value
			/* Unk1 */ {0x87, 0x90, 0x48, 0xc9, 0x9a, 0x80, 0x77, 0x20, 0xee, 0x30, 0xa6, 0x7b, 0xc1, 0x60, 0xd5, 0xdb,
                        0xd4, 0x50, 0x04, 0x2c, 0xfc, 0x5f, 0x33, 0xc3, 0xfa, 0x30, 0x62, 0x14, 0x5f, 0x6e, 0x91},
			/* Type */ 0x00000010,
			/* Magic */ 0x419f56e7,
			/* Unk2 */ {0xb3, 0x1a, 0x32, 0xf2, 0xbf, 0xc1, 0xdc, 0x0c, 0x4b, 0x1b, 0x11, 0xd5, 0x24, 0xcd, 0xcc, 0xa8},
			/* ANext */ 0xd900053d,    // runtime value
			/* BWrapVA */ 0x08febda6,  // runtime value
			/* CDesc */ 0x371eed35,    // runtime value
			/* DRuntime */ 0x67fabf08, // runtime value
			/* EStatic */ 0x9571e3b1,
			/* FStatic */ 0xc461f70a,
			/* Cookie */ {0x1c, 0x94, 0xa0, 0x1a, 0xed}, // runtime value
			/* Pad3 */ 0x00,
		},
		/* field_0x84 */ 0x00000002,
	},
};

static SafeDiscRecord Record = {
	/* Seed */ {{0xfe, 0x35, 0x60, 0x75, 0x9e, 0x17, 0x12, 0x75, 0x3c, 0x4b, 0xb2, 0xea,
                 0xaa, 0x87, 0x7f, 0x60, 0xfd, 0xd7, 0x80, 0xd5, 0xf6, 0x0d, 0xe1, 0x4a}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xf7, // runtime value
	/* Unk1 */ {0x79, 0xa1, 0x35, 0xf1, 0xaf, 0x01, 0xab, 0xef, 0xe5, 0x61, 0x20, 0xed, 0x1b, 0xc2, 0x95, 0xe0,
                0x51, 0x22, 0x0b, 0xb8, 0xa1, 0x9d, 0x80, 0x80, 0xbb, 0xe2, 0xf5, 0xbf, 0xa1, 0x0d, 0x6b},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x7a, 0xd4, 0x95, 0xd3, 0xc2, 0x87, 0xe0, 0xc1, 0xad, 0x33, 0xd2, 0x38, 0xc6, 0x44, 0x13, 0x91},
	/* ANext */ 0xa0564d16,    // runtime value
	/* BWrapVA */ 0x161b8584,  // runtime value
	/* CDesc */ 0x8b2b8b89,    // runtime value
	/* DRuntime */ 0x007e6080, // runtime value
	/* EStatic */ 0x766545ce,
	/* FStatic */ 0xebc57bcc,
	/* Cookie */ {0xeb, 0xf1, 0x51, 0x6f, 0x28}, // runtime value
	/* Pad3 */ 0x00,
};
#elif defined(VERSION_BW1W110)
static SafeDiscMarker Markers[3] = {
	{
		/* Record */ {
			/* Seed */ {{0xf9, 0x0f, 0xf5, 0x2f, 0x01, 0xd6, 0x8b, 0x2f, 0xf2, 0x1f, 0xea, 0x5f,
                         0x3b, 0xa7, 0xbc, 0x8f, 0xe5, 0x3f, 0xd4, 0xbf, 0xdd, 0x4f, 0xc9, 0xef}},
			/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
			/* Checksum */ 0xca, // runtime value
			/* Unk1 */ {0x6f, 0xb3, 0x4f, 0xc9, 0x7f, 0xa8, 0x7f, 0xc0, 0x9f, 0x8d, 0xaf, 0xbb, 0x9f, 0x92, 0xdf, 0xbf,
                        0xaf, 0x87, 0x0f, 0x7c, 0x37, 0x5f, 0x3f, 0xb1, 0xcf, 0x71, 0x6f, 0x02, 0x8d, 0x3d, 0x9f},
			/* Type */ 0x00000010,
			/* Magic */ 0x419f56e7,
			/* Unk2 */ {0x1d, 0xfd, 0x2a, 0x1c, 0x40, 0xbc, 0x0b, 0x65, 0xd4, 0x16, 0x8e, 0xab, 0x07, 0x0d, 0x07, 0xe6},
			/* ANext */ 0x06ff72b2,    // runtime value
			/* BWrapVA */ 0x1f0f5f66,  // runtime value
			/* CDesc */ 0x4f67e78f,    // runtime value
			/* DRuntime */ 0x7e622dc4, // runtime value
			/* EStatic */ 0x00000000,
			/* FStatic */ 0xdc1b164a,
			/* Cookie */ {0x43, 0xaf, 0xd8, 0x0e, 0x3c}, // runtime value
			/* Unk3 */ {0xbf, 0xcd, 0x3e, 0xfc, 0xa1, 0x1c, 0x57, 0x1b},
		},
	},
	{
		/* Record */ {
			/* Seed */ {{0xa2, 0x28, 0x62, 0x5c, 0x22, 0xf2, 0x1c, 0x5c, 0x7c, 0x9d, 0x9f, 0xb8,
                         0x16, 0xf1, 0x45, 0x15, 0x8a, 0xa2, 0x88, 0x71, 0x2a, 0xcb, 0xea, 0xcd}},
			/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
			/* Checksum */ 0x6b, // runtime value
			/* Unk1 */ {0x1c, 0xaf, 0x86, 0x11, 0x45, 0x11, 0xe3, 0xb3, 0x4d, 0x53, 0x3f, 0x55, 0x96, 0xd5, 0x9b, 0xf3,
                        0xbe, 0x37, 0xf8, 0x68, 0x6f, 0xba, 0x54, 0x40, 0x10, 0xfc, 0xb0, 0xd4, 0x69, 0x05, 0x0d},
			/* Type */ 0x00000010,
			/* Magic */ 0x419f56e7,
			/* Unk2 */ {0x79, 0xee, 0xcf, 0x26, 0x03, 0x54, 0xf6, 0x7c, 0x23, 0x0b, 0x2f, 0xc7, 0x22, 0x17, 0xcf, 0xf0},
			/* ANext */ 0x6a77f18b,    // runtime value
			/* BWrapVA */ 0xf0f4b1d4,  // runtime value
			/* CDesc */ 0x4cb22e7e,    // runtime value
			/* DRuntime */ 0xa9a89e38, // runtime value
			/* EStatic */ 0x00000000,
			/* FStatic */ 0x6300a974,
			/* Cookie */ {0x16, 0x49, 0x5a, 0xbe, 0xb8}, // runtime value
			/* Unk3 */ {0x71, 0xbc, 0x1a, 0x0a, 0x2d, 0x7d, 0x08, 0x31},
		},
	},
	{
		/* Record */ {
			/* Seed */ {{0x18, 0x4c, 0x38, 0x1b, 0x10, 0x97, 0x46, 0x1b, 0xf0, 0x2e, 0x0d, 0x36,
                         0xc8, 0x6d, 0xcb, 0x51, 0x63, 0x30, 0xe1, 0x6c, 0x78, 0x7c, 0x19, 0x88}},
			/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
			/* Checksum */ 0xad, // runtime value
			/* Unk1 */ {0x14, 0x8a, 0xbe, 0xc1, 0x60, 0xc2, 0xd9, 0xd9, 0xec, 0xba, 0xf4, 0xf1, 0xf8, 0x32, 0x10, 0x01,
                        0x45, 0x6b, 0x2b, 0xa0, 0x18, 0x80, 0x46, 0x89, 0xdc, 0xdb, 0x61, 0x8a, 0x78, 0x4f, 0x7d},
			/* Type */ 0x00000010,
			/* Magic */ 0x419f56e7,
			/* Unk2 */ {0x21, 0xe0, 0xd9, 0x7e, 0x4a, 0x81, 0xa6, 0xfe, 0x3b, 0xe9, 0xff, 0x71, 0xc9, 0x65, 0xa5, 0xaa},
			/* ANext */ 0x20136538,    // runtime value
			/* BWrapVA */ 0x566b3cd0,  // runtime value
			/* CDesc */ 0x726d5fa8,    // runtime value
			/* DRuntime */ 0x8ddc739a, // runtime value
			/* EStatic */ 0x00000000,
			/* FStatic */ 0xc14f3370,
			/* Cookie */ {0x88, 0x06, 0xf0, 0xde, 0xa0}, // runtime value
			/* Unk3 */ {0x52, 0x28, 0xfa, 0xf2, 0x26, 0x4d, 0xc3, 0x2f},
		},
		/* field_0x84 */ 0x00000002,
	},
};

static SafeDiscRecord Record = {
	/* Seed */ {{0x01, 0x30, 0xb1, 0x63, 0x99, 0xeb, 0xcf, 0x63, 0xfa, 0xb9, 0x1c, 0xc7,
                 0x23, 0x0c, 0x70, 0x2b, 0x01, 0xc0, 0xc4, 0x8e, 0x05, 0xf0, 0x75, 0xf2}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0x02, // runtime value
	/* Unk1 */ {0x50, 0xd8, 0xb9, 0x09, 0x80, 0x89, 0x1d, 0x08, 0xb0, 0x3a, 0x81, 0x0b, 0xe0, 0xeb, 0xe4, 0x00,
                0x10, 0x9d, 0x48, 0x2c, 0xdc, 0x6d, 0xac, 0x79, 0x76, 0xff, 0x0f, 0x65, 0xf2, 0xeb, 0x73},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x19, 0xf5, 0x34, 0x07, 0xc5, 0x20, 0x96, 0xdc, 0x6c, 0x85, 0x10, 0x52, 0xb4, 0xb1, 0x71, 0xa7},
	/* ANext */ 0xfca54f78,    // runtime value
	/* BWrapVA */ 0x9184f9ee,  // runtime value
	/* CDesc */ 0xf488cc37,    // runtime value
	/* DRuntime */ 0x5807d273, // runtime value
	/* EStatic */ 0x00000000,
	/* FStatic */ 0x1d06691a,
	/* Cookie */ {0x1b, 0x10, 0xb0, 0x83, 0x1c}, // runtime value
	/* Unk3 */ {0x40, 0x61, 0xe7, 0x18, 0xd9, 0x78, 0x46, 0x6d},
};
#endif

// BW1W120 00d019d4
extern bool32_t UserPaused;
// BW1W120 00d019d8
extern bool FreeMove;
// BW1W120 00557f90 BW1M119 01312b40
void GameLoadingBox(bool finished);

#ifdef VERSION_BW1WCI
static inline long GetSnapshotPosition(const LHLinkedList<SnapshotData*>& snapshots, const SnapshotData* snapshot)
{
	long index = 0;
	for (LHLinkedNode<SnapshotData*>* node = snapshots.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload == snapshot)
		{
			return index;
		}
		index++;
	}
	return -1;
}
#endif

char* DeveloperKeyConfigs[DEVELOPER_PROFILE_COUNT] = {
	"Default Key Config",                  //
	"Jeremy Key Config",                   //
	"Mark Webley Key Config",              //
	"Giles Key Config",                    //
	"Jean-Claude Key Config",              //
	"Daniel's Key Config mofo, dont mess", //
	"George Backer Conifg",                //
	"Tim's Conifg",                        //
	"TBL's Conifg",                        //
};
float DebugValue = 30.0f;
int   DebugFlagA = 1;
int   DebugFlagB = 1;
#ifdef VERSION_BW1WCI
// BW1WCI 00c6ec24 BW1MCI119 null
static bool IncreasingFieldHeight = true;
#endif
char* LandFilenames[] = {
#ifdef VERSION_BW1WCI
	PC_INPUT_CREATURE_ISLE_LAND, //
#else
	".\\scripts\\land1.txt",                  //
	".\\scripts\\land2.txt",                  //
	".\\scripts\\land3.txt",                  //
	".\\scripts\\land4.txt",                  //
	".\\scripts\\land5.txt",                  //
	".\\scripts\\mpm_2p_1.txt",               //
	".\\scripts\\mpm_3p_1.txt",               //
	".\\scripts\\mpm_4p_1.txt",               //
	".\\scripts\\playgrounds\\threegods.txt", //
	".\\scripts\\playgrounds\\twogods.txt",   //
	".\\scripts\\playgrounds\\fourgods.txt",  //
#endif
	"", //
};

Text2DCJ Text2DCJ::Display;

void Text2DCJ::Set(char* text, int line)
{
	Display.Line = line;
	Display.Active = true;
	Display.DisplayTime = DEBUG_TEXT_DISPLAY_TIME;
	if (!line)
	{
		for (int i = 0; i < DEBUG_TEXT_LINE_COUNT; i++)
		{
			Display.Lines[i][0] = '\0';
		}
		strcpy(Display.Lines[0], text);
		return;
	}
	int free;
	for (free = 0; free < DEBUG_TEXT_LINE_COUNT; free++)
	{
		if (Display.Lines[free][0] == '\0')
		{
			strcpy(Display.Lines[free], text);
			return;
		}
	}
	strcpy(Display.Lines[0], text);
}

static int               Unused0 = 0;
static DEVELOPER_PROFILE Profile = DEVELOPER_PROFILE_DEFAULT;

void GGame::SwitchProfile(LH_KEY key)
{
	switch (key)
	{
	case KB_0:
		Profile = DEVELOPER_PROFILE_DEFAULT;
		break;
	case KB_J:
		Profile = DEVELOPER_PROFILE_JEREMY;
		break;
	case KB_M:
		Profile = DEVELOPER_PROFILE_MARK_WEBLEY;
		break;
	case KB_G:
		Profile = DEVELOPER_PROFILE_GILES;
		break;
	case KB_C:
		Profile = DEVELOPER_PROFILE_JEAN_CLAUDE;
		break;
	case KB_D:
		Profile = DEVELOPER_PROFILE_DANIEL;
		break;
	case KB_K:
		Profile = DEVELOPER_PROFILE_GEORGE_BACKER;
		break;
	case KB_T:
		Profile = DEVELOPER_PROFILE_TIM;
		break;
	case KB_B:
		Profile = DEVELOPER_PROFILE_TBL;
		break;
	default:
		Profile = DEVELOPER_PROFILE_DEFAULT;
		break;
	}
}

static GPlayer* ZoomToCreaturePlayer = NULL;
static int      Unused1 = 0;
static int      Unused2 = 0;
static int      Unused3 = 0;
bool            PhysicsWhilePaused = false;
bool32_t        GGame::DebugDrawCreatureBeliefs = false;
static bool32_t SpellCheat = false;
static int      WeatherSymbol = 0;
static bool     WeatherReloading = false;

static LH3DMapCoords UnusedCoords;

void GGame::ProcessKey(LH_KEY key, unsigned short modifier)
{
	if (players[PlayerIndex].creature.Get() != NULL)
	{
		players[PlayerIndex].creature->GetCreature3D();
	}
	bool32_t singlePlayerSession = network.session->GetNumberOfPlayers() == 1;
	bool32_t handled = false;
	if (key == KB_ESCAPE)
	{
		if (g_game->GameOverStarted)
		{
			if (!g_game->help_system->IsInScriptWideScreen())
			{
				RequestorBox->Callback = GameOverBoxCallback;
				handled = true;
				SetupBox::SetCurrentActiveBox(RequestorBox);
				RequestorBox->MessageBoxA(
					HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_AREYOUSURESTART),
					MSGBOXSTYLE_YES_NO, 0);
			}
		}
		else if (!g_game->IsMultiplayerGame() && g_game->LandNumber == GAME_LAND_NUMBER_PLAYGROUND)
		{
			handled = true;
			if (!g_game->help_system->IsInScriptWideScreen() && g_game->script->IsScreenFaded() && !LH3DFade::g_color.a)
			{
				g_game->script->SetupScreenFadeBackToNormal(0);
				if (TutorialState)
				{
					ScriptRebootRequested = true;
					for (int i = 0; i < GLandscape::DrawObjectCount; i++)
					{
						if (GLandscape::DrawObjects[i] != NULL)
						{
							GLandscape::DrawObjects[i]->GameThingWithPos::Flags &=
								~GAME_THING_WITH_POS_FLAG_IN_DRAW_LIST;
						}
					}
					GLandscape::DrawObjectCount = 0;
				}
				else
				{
					DoAreYoSureLeaveLand0Requestor(
						HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TUTORIAL_LAND_117));
					PauseGame(true);
				}
			}
		}
	}
	SetupBox::UpdateWantKey();
	if (key == KB_F2)
	{
		bool dialogOpen = false;
		if (SetupBox::GetCurrentActiveBox() != NULL && !SetupBox::CanEscape)
		{
			dialogOpen = true;
			if (!SetupBox::GetCurrentActiveBox()->OnHold)
			{
				if (SetupBox::GetCurrentActiveBox() == FrontEnd::MainMenuDialog->setup_box)
				{
					dialogOpen = false;
				}
				if (SetupBox::GetCurrentActiveBox() == FrontEnd::GatheringDialog->setup_box)
				{
					dialogOpen = false;
				}
			}
		}
		if (!g_game->SkirmishGame && !g_game->IsMultiplayerGame() &&
		    g_game->ViewMode != GAME_VIEW_MODE_INSIDE_CITADEL && !dialogOpen &&
		    g_game->LandNumber != GAME_LAND_NUMBER_PLAYGROUND && !g_game->help_system->IsInScriptWideScreen() &&
		    !g_game->IsMultiplayerGame())
		{
			if (g_game->ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL)
			{
				g_game->LeaveInsideCitadel();
			}
			DoAreYouSureLand0Requestor(HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_TUTORIAL_LAND_116));
			PauseGame(true);
		}
		handled = true;
	}
	if (SetupBox::WantKey)
	{
		handled = true;
		if (key == KB_ESCAPE && !modifier && SetupBox::CanEscape)
		{
			DialogBoxBase::Hide();
			return;
		}
		SetupBox::GetCurrentActiveBox()->Key(key, modifier);
		if (SetupBox::GetCurrentActiveBox() != NULL && !SetupBox::GetCurrentActiveBox()->KeysPassThrough &&
		    ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL)
		{
			return;
		}
	}
	if (ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL)
	{
		if (!g_game->help_system->IsInScriptWideScreen() && !handled)
		{
			temple->ProcessKey(key, modifier);
		}
		return;
	}
	if (!handled && singlePlayerSession && PSysEditorInterface::PCInput(key, modifier))
	{
		handled = true;
	}
	if (!handled)
	{
		LH_KEY modifierKey;
		if (modifier & LH_MOD_SHIFT)
		{
			modifierKey = KB_LSHIFT;
		}
		else if (modifier & LH_MOD_CTRL)
		{
			modifierKey = KB_LCTRL;
		}
		else if (modifier & LH_MOD_ALT)
		{
			modifierKey = KB_LALT;
		}
		else
		{
			modifierKey = KB_NONE;
		}
		if (ProcessBindableKeys(key, modifierKey, ControlMouse::MOUSE_CONTROL_BUTTON_NONE) == true)
		{
			return;
		}
	}
	if (!handled)
	{
		switch (key)
		{
#ifndef VERSION_BW1W100
		case KB_T:
			if ((modifier & LH_MOD_ALT) && (modifier & LH_MOD_CTRL))
			{
				handled = true;
				SaveCreatureSnapshot();
				GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_MENUBUTTON, LH_SAMPLE_PLAY_TYPE_RESTART, 0,
				                                       false, false,
				                                       GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME));
				if (g_game->MyInterface() != NULL)
				{
					g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS,
					                                      IMM_EFFECT_DONT_CHANGE);
				}
			}
			break;
#endif
		case KB_ESCAPE:
			if (!(modifier & LH_MOD_SHIFT) && !(modifier & LH_MOD_CTRL))
			{
				if (g_game->VideoPlayer != NULL)
				{
					if (!VideoUnskippable)
					{
						g_game->CancelIntro();
						GGlobal::Global.audio->StartScriptMusic(MUSIC_TYPE_NONE);
					}
				}
				else if (!g_game->help_system->IsInScriptWideScreen() && GScript::InterruptRunningScript() &&
				         MainMenu::AreWeAllowedToReopen())
				{
					LHNetUseProfile(LHNetGetCurrentProfileNameFromRegistry());
					PlayerProfile::WriteBackToRegistry(PlayerProfile::Profile);
					FrontEnd::MainMenuDialog->Show();
				}
			}
			break;
		case KB_R:
			handled = true;
			MyInterface()->KeyBoardRepeatSpell();
			break;
		case KB_M:
			handled = true;
			MyInterface()->KeyBoardStartSpellSelectionSystem();
			break;
		case KB_P:
			if (!modifier)
			{
				UserPaused = !g_game->Paused;
				PauseGame(!g_game->Paused);
				handled = true;
			}
			break;
		}
	}
	if (handled)
	{
		return;
	}
	if (g_game->help_system->IsInScriptWideScreen())
	{
		return;
	}
	if (!g_game->control_map->CameraControlEnabled || !g_game->control_map->NormalInterface)
	{
		return;
	}
	switch (key)
	{
	case KB_1:
	case KB_2:
	case KB_3:
	case KB_4:
	case KB_5:
	case KB_6:
	case KB_7:
		if (Bookmark::ShowBookmarks && !g_game->help_system->IsInScriptWideScreen())
		{
			int index = key - KB_1;
			if ((modifier & LH_MOD_SHIFT) && (modifier & LH_MOD_CTRL))
			{
				if (Bookmark::Bookmarks[index].Flags & BOOKMARK_FLAG_SET)
				{
					Bookmark::Clear(index);
				}
			}
			else if ((modifier & LH_MOD_CTRL) && !(modifier & LH_MOD_ALT))
			{
				Bookmark::SetBookMark(index, MyInterface()->status->Pos);
			}
			else if (modifier & LH_MOD_SHIFT)
			{
				if (Bookmark::Bookmarks[index].Flags & BOOKMARK_FLAG_SET)
				{
					Bookmark::SetFollow(index);
				}
			}
			else if (!modifier)
			{
				if (Bookmark::Bookmarks[index].Flags & BOOKMARK_FLAG_SET)
				{
					Bookmark::SetCameraToBookMark(index);
				}
			}
		}
		break;
	case KB_TAB:
		if (modifier & LH_MOD_SHIFT)
		{
			Bookmark::SetFocusPreviousBookmark();
		}
		else if (modifier & LH_MOD_CTRL)
		{
			Bookmark::SetFocusNextBookmark();
		}
		else
		{
			Bookmark::SetFocusToOwnedTown();
		}
		break;
	case KB_BACKSPACE:
		Bookmark::SetFocusBeforeJumpBookmark();
		break;
	}
}

void GGame::ProcessMapKeys()
{
	if (ViewMode != GAME_VIEW_MODE_INSIDE_CITADEL &&
	    (g_game->MyInterface()->IsActive() || g_game->MyInterface()->InGameEditor()) && !SetupBox::WantKey)
	{
		unsigned short keys = LHSys.keyboard.ModifierFlags & ~(LH_MOD_SHIFT | LH_MOD_CTRL);
		if (g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ZOOM_ON))
		{
			keys |= LH_MOD_CTRL;
		}
		if (g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ROTATE_ON))
		{
			keys |= LH_MOD_SHIFT;
		}
		GCamera* gameCamera = GetCamera();
		gameCamera->modes[gameCamera->ModeCurrentIndex]->ProcessKeyMovement(keys);
	}
	CameraModeNew3* mode = dynamic_cast<CameraModeNew3*>(g_game->GetCamera()->GetCurrentMode());
	if (mode != NULL)
	{
		mode->InputDisabled =
			ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL || (SetupBox::GetCurrentActiveBox() != NULL && SetupBox::Showing);
	}
}

uint32_t GGame::ProcessBindableKeys(LH_KEY key, LH_KEY modifier_key, unsigned long mouse_button)
{
#ifdef VERSION_BW1WCI
	if (SetupBox::WantKey)
	{
		return true;
	}
#endif
	if (key != KB_NONE)
	{
#ifdef VERSION_BW1WCI
		if (BindableAction::CompareKeys(key, modifier_key))
		{
			modifier_key = KB_NONE;
		}
#endif
		int action = g_game->control_map->GetActionFromKeys(key, modifier_key);
		if (action != -1)
		{
			return DoAction(action);
		}
		if (key == KB_1)
		{
			if (modifier_key == KB_RALT || modifier_key == KB_LALT)
			{
				g_game->SetSpeed(max(GAME_SPEED_MINIMUM, network.Speed * 0.5f));
				return true;
			}
		}
		else if (key == KB_2 && (modifier_key == KB_RALT || modifier_key == KB_LALT))
		{
			g_game->SetSpeed(min(GAME_SPEED_MAXIMUM, network.Speed * 2.0f));
			return true;
		}
	}
	if (mouse_button != ControlMouse::MOUSE_CONTROL_BUTTON_NONE)
	{
		int action = g_game->control_map->IsMouseBeingUsed((ControlMouse::MOUSE_CONTROL_BUTTON)mouse_button);
		if (action != -1)
		{
			return DoAction(action);
		}
	}
	return false;
}

uint32_t GGame::DoAction(unsigned long action)
{
#ifdef VERSION_BW1WCI
	if (g_game->GetCamera() == NULL || g_game->GetCamera()->GetCurrentMode()->IsScriptedMode())
	{
		return false;
	}
	if (!g_game->GetCamera()->GetCurrentMode()->IsLockedForMovement())
	{
		switch (action)
		{
#else
	if (g_game->help_system->IsInScriptWideScreen())
	{
		return false;
	}
	switch (action)
	{
	case BINDABLE_ACTION_HELP:
		g_game->help_system->HelpQuery();
		return true;
#endif
		case BINDABLE_ACTION_ZOOM_TO_TEMPLE:
			MyPlayer()->ZoomToCitadel(false);
			return true;
		case BINDABLE_ACTION_ZOOM_TO_CREATURE: {
			Creature* creature = MyPlayer()->creature.Get();
			ZoomToCreaturePlayer = MyPlayer();
			if (creature != NULL)
			{
				CameraModeFollow* follow = dynamic_cast<CameraModeFollow*>(g_game->GetCamera()->GetCurrentMode());
				if (follow != NULL && follow->Target == creature)
				{
					g_game->GetCamera()->PopViewMode();
					if (dynamic_cast<CameraModeNew3*>(g_game->GetCamera()->GetCurrentMode()) == NULL)
					{
						NEW(894) CameraModeNew3(g_game->GetCamera());
					}
				}
				else
				{
					LHPoint  origin = g_game->GetCamera()->CameraOriginZoomer.GetCurrentValue();
					LHPoint& pos = creature->Game3dObject->matrix.GetPos();
					float    dx = pos.x - origin.x;
					float    dz = pos.z - origin.z;
					NEW(902)
					CameraModeFollow(camera, creature, 1.0f, false,
					                 (float)sqrt(dz * dz + dx * dx) < ZOOM_TO_CREATURE_NEAR_DISTANCE);
				}
			}
			return true;
		}
#ifdef VERSION_BW1WCI
		case BINDABLE_ACTION_ZOOM_TO_TYKE: {
			Creature* creature = MyPlayer()->creature.Get();
			ZoomToCreaturePlayer = MyPlayer();
			if (creature != NULL && creature->ConfinedCreatures.count > 0)
			{
				Creature* tyke = creature->ConfinedCreatures.GetStart()->payload;
				if (tyke != NULL)
				{
					CameraModeFollow* follow = dynamic_cast<CameraModeFollow*>(g_game->GetCamera()->GetCurrentMode());
					if (follow != NULL && follow->Target == tyke)
					{
						g_game->GetCamera()->PopViewMode();
						if (dynamic_cast<CameraModeNew3*>(g_game->GetCamera()->GetCurrentMode()) == NULL)
						{
							NEW(966) CameraModeNew3(g_game->GetCamera());
						}
					}
					else
					{
						LHPoint  origin = g_game->GetCamera()->CameraOriginZoomer.GetCurrentValue();
						LHPoint& pos = tyke->Game3dObject->matrix.GetPos();
						float    dx = pos.x - origin.x;
						float    dz = pos.z - origin.z;
						NEW(973)
						CameraModeFollow(camera, tyke, 1.0f, false,
						                 (float)sqrt(dz * dz + dx * dx) < ZOOM_TO_CREATURE_NEAR_DISTANCE);
					}
				}
			}
			return true;
		}
		}
	}
	switch (action)
	{
	case BINDABLE_ACTION_HELP:
		g_game->help_system->HelpQuery();
		return true;
	case BINDABLE_ACTION_CREATURE_SCREENSHOT: {
		Creature* creature = g_game->MyPlayer()->creature.Get();
		if (creature != NULL)
		{
			float         worstPriority = CREATURE_SCREENSHOT_PRIORITY_SENTINEL;
			SnapshotData* worst = NULL;
			for (LHLinkedNode<SnapshotData*>* node = creature->Snapshots.GetStart(); node != NULL;
			     node = node->next.Get())
			{
				if (node->payload->Priority < worstPriority)
				{
					worstPriority = node->payload->Priority;
					worst = node->payload;
				}
			}
			if (creature->Snapshots.count == CREATURE_ROOM_NUM_SCREEN_SHOTS)
			{
				long position = GetSnapshotPosition(creature->Snapshots, worst);
				creature->Snapshots.Remove(worst);
				CREATURE_ACTION currentAction = creature->mind->agenda.CurrentPlan.creature_action;
				delete worst;
				creature->TakeSnapshot(worstPriority + CREATURE_SCREENSHOT_PRIORITY_STEP, currentAction, position);
			}
			else
			{
				creature->TakeSnapshot(0.0f, creature->mind->agenda.CurrentPlan.creature_action);
			}
		}
		break;
	}
#endif
	case BINDABLE_ACTION_ZOOM_TO_REALM:
		g_game->MyPlayer()->ZoomToCitadel(true);
		return true;
	case BINDABLE_ACTION_ZOOM_TO_INSIDE_TEMPLE:
		g_game->GoInsideCitadel(TEMPLE_ROOM_WORLD, false);
		return true;
	case BINDABLE_ACTION_ZOOM_TO_CREATURE_ROOM:
		g_game->GoInsideCitadel(TEMPLE_ROOM_CREATURE, false);
		return true;
	case BINDABLE_ACTION_ZOOM_TO_CHALLENGE_ROOM:
		g_game->GoInsideCitadel(TEMPLE_ROOM_CHALLENGE, false);
		return true;
	case BINDABLE_ACTION_ZOOM_TO_SAVE_GAME_ROOM:
		g_game->GoInsideCitadel(TEMPLE_ROOM_SAVE_GAME, false);
		return true;
	case BINDABLE_ACTION_ZOOM_TO_OPTIONS_ROOM:
		g_game->GoInsideCitadel(TEMPLE_ROOM_GAME_OPTIONS, false);
		return true;
	case BINDABLE_ACTION_ZOOM_TO_LIBRARY:
		g_game->GoInsideCitadel(TEMPLE_ROOM_CREDITS, false);
		return true;
	case BINDABLE_ACTION_LEASH_UNLEASH_CREATURE:
		if (MyPlayer()->creature.Get() != NULL)
		{
			g_game->SetPacket(PACKET_TYPE_TOGGLE_LEASH);
		}
		return true;
	case BINDABLE_ACTION_TALK:
		LHSystem::GetKeyboard().ClearCharBuf();
		GatheringBox::Instance->OpenDialog(true);
		return true;
	case BINDABLE_ACTION_SHOW_VILLAGER_NAMES:
		if (!g_game->help_system->IsInScriptWideScreen())
		{
			g_game->ShowVillagerNames = !g_game->ShowVillagerNames;
			return true;
		}
	case BINDABLE_ACTION_SHOW_VILLAGER_DETAILS:
#ifndef VERSION_BW1WCI
		if (!g_game->help_system->IsInScriptWideScreen())
#endif
		{
			Object* object = g_game->MyInterface()->GetHandRenderCollide().GetObjectA();
			Living* living = dynamic_cast<Living*>(object);
			if (living != NULL)
			{
				living->ShowInfo = !living->ShowInfo;
			}
			else
			{
				g_game->ShowVillagerInfo = !g_game->ShowVillagerInfo;
			}
		}
		return true;
	case BINDABLE_ACTION_QUICK_SAVE:
#ifdef VERSION_BW1WCI
		if (!g_game->IsMultiplayerGame() && !g_game->GameOverStarted)
#else
		if (!g_game->IsMultiplayerGame() && !g_game->help_system->IsInScriptWideScreen() && !g_game->GameOverStarted)
#endif
		{
			uint32_t turn = g_game->data.GameTurn;
			if (abs((int)(g_game->InstantSaveTurn - turn)) > INSTANT_SAVE_MINIMUM_TURNS)
			{
				g_game->InstantSaveTurn = turn;
#ifdef VERSION_BW1WCI
				SetPacket(PACKET_TYPE_INSTANT_SAVE, (uint16_t)SAVE_GAME_ROOM_INSTANT_SAVE_SLOT, (uint16_t)0);
#else
				SetPacket(PACKET_TYPE_INSTANT_SAVE);
#endif
			}
		}
		return true;
	case BINDABLE_ACTION_QUICK_LOAD:
		if (!g_game->IsMultiplayerGame() && !g_game->GameOverStarted &&
		    abs((int)(g_game->InstantLoadTurn - g_game->data.GameTurn)) > INSTANT_SAVE_MINIMUM_TURNS)
		{
			SetPacket(PACKET_TYPE_INSTANT_LOAD);
		}
		return true;
	case BINDABLE_ACTION_NEXT_LEASH: {
		unsigned short leash;
		switch (g_game->MyInterface()->status->LeashStatus->LeashType)
		{
		case LEASH_TYPE_EVIL:
			leash = LEASH_TYPE_GOOD;
			break;
		case LEASH_TYPE_ROPE:
			leash = LEASH_TYPE_EVIL;
			break;
		case LEASH_TYPE_GOOD:
			leash = LEASH_TYPE_ROPE;
			break;
		}
		if (g_game->MyPlayer() != NULL && g_game->MyPlayer()->creature.Get() != NULL &&
		    g_game->MyPlayer()->creature->LeashEnabled[leash] == true)
		{
			g_game->SetPacket(PACKET_TYPE_TEMPLE_LEASH, leash, 0);
		}
		return true;
	}
	case BINDABLE_ACTION_PREVIOUS_LEASH: {
		unsigned short leash;
		switch (g_game->MyInterface()->status->LeashStatus->LeashType)
		{
		case LEASH_TYPE_EVIL:
			leash = LEASH_TYPE_ROPE;
			break;
		case LEASH_TYPE_ROPE:
			leash = LEASH_TYPE_GOOD;
			break;
		case LEASH_TYPE_GOOD:
			leash = LEASH_TYPE_EVIL;
			break;
		}
		if (g_game->MyPlayer() != NULL && g_game->MyPlayer()->creature.Get() != NULL &&
		    g_game->MyPlayer()->creature->LeashEnabled[leash] == true)
		{
			g_game->SetPacket(PACKET_TYPE_TEMPLE_LEASH, leash, 0);
		}
		return true;
	}
	}
	return false;
}

bool32_t LoadCreatureSnapshot()
{
	char path[512];
	GGame::g_game->path_creator.GetCurrentUserPath(path);
	strcat(path, CREATURE_SNAPSHOT_FILENAME);
	FILE* file = fopen(path, "rb");
	if (file == NULL)
	{
		return false;
	}
	int value = CREATURE_SNAPSHOT_VERSION;
	fread(&value, 1, sizeof(uint16_t), file);
	if (value != CREATURE_SNAPSHOT_VERSION)
	{
		fclose(file);
		return false;
	}
	int playerNumber;
	fread(&playerNumber, 1, sizeof(playerNumber), file);
	LHPoint position;
	fread(&position, 1, sizeof(position), file);
	LHPoint focus;
	fread(&focus, 1, sizeof(focus), file);
	float time;
	fread(&time, 1, sizeof(time), file);
	float skyType;
	fread(&skyType, 1, sizeof(skyType), file);
	float alignment;
	fread(&alignment, 1, sizeof(alignment), file);
	WeatherInfo weather;
	fread(&weather, 1, sizeof(weather), file);
	int multiplayer;
	fread(&multiplayer, 1, sizeof(multiplayer), file);
	int length;
	fread(&length, 1, sizeof(length), file);
	char mapName[512];
	fread(mapName, 1, length, file);
	mapName[length] = '\0';
	LHSys.screen.Flip(true);
	LH3DRender::D3DDevice->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
	LH3DRender::CleanScreen();
	LH3DRender::StartFrame();
	LH3DTech::UpdateCamera(position, focus);
	for (;;)
	{
		PlayerProfile profile;
		fread(&value, 1, sizeof(value), file);
		if (value < 0)
		{
			break;
		}
		fread(&profile, 1, sizeof(profile), file);
		int           count = 0;
		LHMatrix*     matrices = NULL;
		LH3DCreature* creature3d;
		if (GGame::g_game->Initialised)
		{
			GPlayer* player = GGame::g_game->GetPlayer(value);
			if (player != NULL && player->creature.Get() != NULL)
			{
				creature3d = player->creature->GetCreature3D();
				creature3d->PrepareForDrawing();
				fread(&count, 1, sizeof(count), file);
				if (count == creature3d->NumBoneMatrices)
				{
					matrices = creature3d->TransformedMatrices;
				}
				if (creature3d->HeldObject != NULL)
				{
					creature3d->ReleaseHeldObject();
				}
			}
		}
		if (matrices != NULL)
		{
			fread(matrices, count, sizeof(LHMatrix), file);
			float size;
			fread(&size, 1, sizeof(size), file);
			float headScale;
			fread(&headScale, 1, sizeof(headScale), file);
			if (creature3d != NULL)
			{
				fread(&creature3d->DynamicShadow->FizzAmount, 1, sizeof(float), file);
				fread(&creature3d->DynamicShadow->FizzU, 1, sizeof(float), file);
				fread(&creature3d->DynamicShadow->FizzV, 1, sizeof(float), file);
				fread(&creature3d->DynamicShadow->FrozParam, 1, sizeof(unsigned long), file);
				fread(&creature3d->DynamicShadow->FrozAmount, 1, sizeof(float), file);
				fread(&creature3d->DynamicShadow->matrix, 1, sizeof(LHMatrix), file);
				int creatureSize;
				fread(&creatureSize, 1, sizeof(creatureSize), file);
				fseek(file, creatureSize, SEEK_CUR);
				creature3d->DynamicShadow->SetColorSpecular(LH3D_COLOR_WHITE, 0);
				creature3d->DynamicShadow->SetMesh(creature3d->meshes[creature3d->CurrentMesh], NULL, NULL);
				creature3d->DynamicShadow->BoneMatrices = matrices;
				LH3DMesh::g_current_list_matrix = matrices;
				for (int i = 0; i < CREATURE_SNAPSHOT_HAIR_SETTLE_STEPS; i++)
				{
					creature3d->L3dHairGroup->Update(creature3d->meshes[creature3d->CurrentMesh],
					                                 CREATURE_SNAPSHOT_HAIR_SETTLE_TIME, size * headScale,
					                                 HairMaterial);
				}
				creature3d->DynamicShadow->PrepareShadow();
				LH3DMesh::g_current_list_matrix = LH3DMesh::g_my_list_matrix;
				creature3d->DynamicShadow->SetNeedClipping(true);
				creature3d->DrawNow();
			}
		}
		else
		{
			fseek(file, count * sizeof(LHMatrix), SEEK_CUR);
			float size;
			fread(&size, 1, sizeof(size), file);
			float headScale;
			fread(&headScale, 1, sizeof(headScale), file);
			float shadowValue;
			fread(&shadowValue, 1, sizeof(shadowValue), file);
			fread(&shadowValue, 1, sizeof(shadowValue), file);
			fread(&shadowValue, 1, sizeof(shadowValue), file);
			fread(&shadowValue, 1, sizeof(shadowValue), file);
			fread(&shadowValue, 1, sizeof(shadowValue), file);
			LHMatrix shadowMatrix;
			fread(&shadowMatrix, 1, sizeof(shadowMatrix), file);
			int creatureSize;
			fread(&creatureSize, 1, sizeof(creatureSize), file);
			fseek(file, creatureSize, SEEK_CUR);
		}
		fread(&value, 1, sizeof(value), file);
		if (value)
		{
			int unused;
			fread(&unused, 1, sizeof(unused), file);
			long animTime;
			fread(&animTime, 1, sizeof(animTime), file);
			int mesh;
			fread(&mesh, sizeof(mesh), 1, file);
			int animIndex;
			fread(&animIndex, sizeof(animIndex), 1, file);
			LHMatrix matrix;
			fread(&matrix, sizeof(matrix), 1, file);
			unsigned long color;
			fread(&color, sizeof(color), 1, file);
			unsigned long specular;
			fread(&specular, sizeof(specular), 1, file);
			LH3DObject* object;
			if (animIndex >= 0 && animIndex < MAX_COUNT_3D_ANIMS)
			{
				LH3DAnim* anim = LH3DAnim::GetPackedAnim(animIndex);
				object = LH3DObject::Create(LH3DObject::ANIMATED);
				object->SetMesh(LH3DMesh::GetPackedMesh(mesh), NULL, NULL);
				object->SetCurrentAnim(anim);
			}
			else
			{
				object = LH3DObject::Create(LH3DObject::STATIC);
				object->SetMesh(LH3DMesh::GetPackedMesh(mesh), NULL, NULL);
				object->SetCurrentAnim(NULL);
			}
			object->SetCurrentCycleTime(animTime);
			object->matrix = matrix;
			object->color = LH3D_COLOR_WHITE;
			object->specular = 0;
			object->SetNeedClipping(true);
			object->SetDynamicLighting(true);
			object->Draw();
		}
	}
	LH3DRender::FinishFrame();
	LHSys.screen.Flip(true);
	_sleep(CREATURE_SNAPSHOT_DISPLAY_TIME);
	return true;
}

bool32_t SaveCreatureSnapshot()
{
	char path[512];
	GGame::g_game->path_creator.GetCurrentUserPath(path);
	strcat(path, CREATURE_SNAPSHOT_FILENAME);
	FILE* file = fopen(path, "wb");
	if (file == NULL)
	{
		return false;
	}
	int value = CREATURE_SNAPSHOT_VERSION;
	fwrite(&value, 1, sizeof(uint16_t), file);
	value = GGame::g_game->MyPlayer()->GetPlayerNumber();
	fwrite(&value, 1, sizeof(value), file);
	LHPoint position;
	GGame::g_game->GetCamera()->GetPosition(position);
	LHPoint focus;
	GGame::g_game->GetCamera()->GetFocus(focus);
	fwrite(&position, 1, sizeof(position), file);
	fwrite(&focus, 1, sizeof(focus), file);
	float time = GameInfo.GetVisualTime();
	float skyType = LH3DSky::Time2SkyType(time);
	float alignment = GLandAlignement::TargetAlignement * 0.5f;
	fwrite(&time, 1, sizeof(time), file);
	fwrite(&skyType, 1, sizeof(skyType), file);
	fwrite(&alignment, 1, sizeof(alignment), file);
	fwrite(&GGame::g_game->GetCamera()->Weather, 1, sizeof(GGame::g_game->GetCamera()->Weather), file);
	char* mapName = "mpm_2p_1";
	if (GGame::g_game->IsMultiplayerGame())
	{
		bool32_t multiplayer = true;
		fwrite(&multiplayer, 1, sizeof(multiplayer), file);
		if (GGame::g_game->network.session->GetGameDataLength() != 0)
		{
			mapName = (char*)GGame::g_game->network.session->GetGameData();
			if (mapName == NULL)
			{
				mapName = "mpm_2p_1";
			}
		}
	}
	else
	{
		bool32_t multiplayer = false;
		fwrite(&multiplayer, 1, sizeof(multiplayer), file);
		mapName = GSetup::MapFilename;
	}
	value = strlen(mapName);
	fwrite(&value, 1, sizeof(value), file);
	fwrite(mapName, 1, value, file);
	for (value = 0; value < _PLAYER_NAME_COUNT; value++)
	{
		if (GGame::g_game->Initialised)
		{
			GPlayer* player = GGame::g_game->GetPlayer(value);
			if (player != NULL && player->creature.Get() != NULL && player->type == PLAYER_TYPE_HUMAN)
			{
				LH3DCreature*  creature3d = player->creature->GetCreature3D();
				LHPlayer*      lhPlayer = player->GetLeaderInterfaceStatus()->GetInterface()->player;
				PlayerProfile* profile = (PlayerProfile*)GGame::g_game->network.session->GetUserData(lhPlayer);
				if (creature3d != NULL && profile != NULL)
				{
					fwrite(&value, 1, sizeof(value), file);
					fwrite(profile, 1, sizeof(PlayerProfile), file);
					LHMatrix* matrices = creature3d->TransformedMatrices;
					int       count = creature3d->NumBoneMatrices;
					fwrite(&count, 1, sizeof(count), file);
					fwrite(matrices, count, sizeof(LHMatrix), file);
					float size = creature3d->GetStandingHeight();
					float headScale = creature3d->GetExtraHeadScale();
					fwrite(&size, 1, sizeof(size), file);
					fwrite(&headScale, 1, sizeof(headScale), file);
					fwrite(&creature3d->DynamicShadow->FizzAmount, 1, sizeof(float), file);
					fwrite(&creature3d->DynamicShadow->FizzU, 1, sizeof(float), file);
					fwrite(&creature3d->DynamicShadow->FizzV, 1, sizeof(float), file);
					fwrite(&creature3d->DynamicShadow->FrozParam, 1, sizeof(unsigned long), file);
					fwrite(&creature3d->DynamicShadow->FrozAmount, 1, sizeof(float), file);
					fwrite(&creature3d->DynamicShadow->matrix, 1, sizeof(LHMatrix), file);
					int creatureSize = sizeof(LH3DCreature);
					fwrite(&creatureSize, 1, sizeof(creatureSize), file);
					fwrite(creature3d, 1, creatureSize, file);
					if (creature3d->HeldObject != NULL && !creature3d->HeldObject->IsCreature() &&
					    creature3d->HeldObject->Game3dObject != NULL)
					{
						bool32_t held = true;
						fwrite(&held, 1, sizeof(held), file);
						int       mesh = creature3d->HeldObject->GetMesh();
						LH3DAnim* anim = creature3d->HeldObject->Game3dObject->GetCurrentAnim();
						int       animIndex;
						for (animIndex = 0; animIndex < MAX_COUNT_3D_ANIMS; animIndex++)
						{
							if (LH3DAnim::GetPackedAnim(animIndex) == anim)
							{
								break;
							}
						}
						long animTime = 0;
						if (animIndex == MAX_COUNT_3D_ANIMS)
						{
							animIndex = -1;
						}
						else
						{
							animTime = creature3d->HeldObject->Game3dObject->GetCurrentCycleTime();
						}
						int unused = 0;
						fwrite(&unused, 1, sizeof(unused), file);
						creature3d->FillHeldObjectMatrix(matrices);
						fwrite(&animTime, 1, sizeof(animTime), file);
						fwrite(&mesh, sizeof(mesh), 1, file);
						fwrite(&animIndex, sizeof(animIndex), 1, file);
						fwrite(&creature3d->HeldObject->Game3dObject->matrix, sizeof(LHMatrix), 1, file);
						fwrite(&creature3d->HeldObject->Game3dObject->color, sizeof(unsigned long), 1, file);
						fwrite(&creature3d->HeldObject->Game3dObject->specular, sizeof(unsigned long), 1, file);
					}
					else
					{
						bool32_t held = false;
						fwrite(&held, 1, sizeof(held), file);
					}
				}
			}
		}
	}
	value = -1;
	fwrite(&value, 1, sizeof(value), file);
	fclose(file);
	return true;
}

void SaveAvoidMap(LH3DCreature* creature)
{
	RPFollow* follow = creature->RpFollow;
	FILE*     file = fopen("..\\newtestbed\\savedmap.txt", "wt");
	if (file != NULL)
	{
		fprintf(file, "%d %d %f %f %f %f\n", 0, follow->AvoidCount, 1.0, follow->ObjectMargin, 2560.0, 2560.0);
		RPAvoid* avoid = follow->AvoidArray;
		for (int i = 0; i < follow->AvoidCount; i++)
		{
			fprintf(file, "%f %f %f\n", avoid->Centre.x, avoid->Centre.y, avoid->Radius - follow->ObjectMargin);
			avoid++;
		}
		fclose(file);
		GGlobal::Global.AddPlayerTextMessage(-1, "created file savedmap.txt");
	}
	else
	{
		GGlobal::Global.AddPlayerTextMessage(-1, "unable to create file savedmap.txt");
	}
}

void GGame::ProcessDebugKey(LH_KEY key, unsigned short modifier) {}

void GGame::ProcessJeremyKey(LH_KEY key, unsigned short modifier)
{
	switch (key)
	{
	case KB_H:
		Text2DCJ::Set("Jeremy Profile - HELP KEY MENU", 0);
		Text2DCJ::Set("K - Switch QuickClick Interface", 1);
		Text2DCJ::Set("C - Cheat", 1);
		Text2DCJ::Set("I - SlowDown Game", 1);
		Text2DCJ::Set("O - SpeedUp Game", 1);
		Text2DCJ::Set("M - Advance Night Time", 1);
		Text2DCJ::Set("F - Generating Footpaths", 1);
		Text2DCJ::Set("R - Free Move in Slow Motion", 1);
		Text2DCJ::Set("W - Divers (Help My Current Test)", 1);
		Text2DCJ::Set("Z - Go As Fast As Possible", 1);
		break;
	case KB_C:
		Text2DCJ::Set("Jeremy - Cheat", 0);
		ProcessDebugKey(KB_U, 0);
		ProcessDebugKey(KB_U, LH_MOD_CTRL);
		ProcessDebugKey(KB_C, LH_MOD_ALT | LH_MOD_CTRL);
		FreeMove = true;
		break;
	case KB_O:
		Text2DCJ::Set("Jeremy - Speed Up", 0);
		ProcessDebugKey(KB_2, LH_MOD_ALT);
		break;
	case KB_I:
		Text2DCJ::Set("Jeremy - Slow Down", 0);
		ProcessDebugKey(KB_1, LH_MOD_ALT);
		break;
	case KB_M:
		Text2DCJ::Set("Jeremy - Advance Night Time", 0);
		ProcessDebugKey(KB_1, LH_MOD_SHIFT);
		break;
	case KB_F:
		Text2DCJ::Set("Jeremy - Generating Footpaths", 0);
		ProcessDebugKey(KB_Z, LH_MOD_ALT);
		break;
	case KB_R:
		if (FreeMove)
		{
			Text2DCJ::Set("Jeremy - Free move - OFF", 0);
			FreeMove = false;
		}
		else
		{
			Text2DCJ::Set("Jeremy - Free move - ON", 0);
			FreeMove = true;
		}
		break;
	case KB_W:
		SpellCheat = !SpellCheat;
		g_game->MyPlayer()->AllMagicEnabled = SpellCheat;
		if (SpellCheat)
		{
			Text2DCJ::Set("Jeremy - Spell Cheat - ON", 0);
		}
		else
		{
			Text2DCJ::Set("Jeremy - Spell Cheat - OFF", 0);
		}
		break;
	case KB_K:
		break;
	case KB_Z:
		if (g_game->GameFlags & GAME_FLAG_FORCE_GAME_TURN)
		{
			Text2DCJ::Set("Jeremy - AS FAST AS POSSIBLE - OFF", 0);
			g_game->GameFlags &= ~GAME_FLAG_FORCE_GAME_TURN;
		}
		else
		{
			Text2DCJ::Set("Jeremy - AS FAST AS POSSIBLE - ON", 0);
			g_game->GameFlags |= GAME_FLAG_FORCE_GAME_TURN;
		}
		break;
#ifdef VERSION_BW1WCI
	case KB_X: {
		const MapCoords& hand = g_game->MyInterfaceStatus()->GetHandCollide();
		MapCoords        pos;
		pos.SetWholeX(hand.WholeX());
		pos.SetWholeZ(hand.WholeZ());
		pos.SetAltitude(hand.Altitude());
		SpecialField* field =
			dynamic_cast<SpecialField*>(pos.FindNearType(OBJECT_TYPE_ABODE, SPECIAL_FIELD_SEARCH_RADIUS));
		if (field != NULL)
		{
			float height = field->GetHeight();
			if (IncreasingFieldHeight)
			{
				height += SPECIAL_FIELD_HEIGHT_STEP;
				if (height >= 1.0f)
				{
					IncreasingFieldHeight = false;
				}
			}
			else
			{
				height -= SPECIAL_FIELD_HEIGHT_STEP;
				if (height <= 0.0f)
				{
					IncreasingFieldHeight = true;
				}
			}
			field->SetHeight(height);
		}
		else
		{
			SpecialField::Create(pos, &GFieldTypeInfo::GetInfo()[FIELD_INFO_TYPE_SPECIAL_CROP], NULL, 0.0f, 1.0f, 0);
		}
		break;
	}
#endif
	default:
		ProcessDebugKey(key, modifier);
		break;
	}
}

void GGame::ProcessTimKey(LH_KEY key, unsigned short modifier)
{
	switch (key)
	{
	case KB_H:
		Text2DCJ::Set("Tim Profile - HELP KEY MENU", 0);
		Text2DCJ::Set("O - Force an Out of Sync", 1);
		break;
	case KB_O:
		break;
	default:
		g_game->ProcessDebugKey(key, modifier);
		break;
	}
}

void GGame::ProcessProfile4Key(LH_KEY key, unsigned short modifier) {}

void GGame::ProcessProfile5Key(LH_KEY key, unsigned short modifier) {}

void GGame::ProcessProfile6Key(LH_KEY key, unsigned short modifier) {}

void GGame::ProcessOutOfSyncKey(LH_KEY key, unsigned short modifier)
{
	if (key == KB_A)
	{
		int* data = NEW(3934) int;
		*data = 0;
		g_game->SetPacketWithData(PACKET_TYPE_FORCE_OUT_OF_SYNC, data, sizeof(int));
	}
}

void GGame::ProcessStatsKey(LH_KEY key, unsigned short modifier)
{
	FrontEnd::StatsDialog->Package = GameStats::GetPackage();
	FrontEnd::StatsDialog->ShowCurrentGame = false;
	FrontEnd::StatsDialog->Show();
}

inline void AddStartGameLine(wchar_t* text)
{
	FrontEnd::StartGameDialog->list->AddString(text, 0, 0, 0);
}

void GGame::ProcessGeorgeKey(LH_KEY key, unsigned short modifier)
{
	char text[1024];
	switch (key)
	{
	case KB_3: {
		Report3D("help history is %d, head = %d\n", g_game->help_system->NumHistoryEntries,
		         g_game->help_system->HistoryHead);
		for (int i = 0; i < g_game->help_system->NumHistoryEntries; i++)
		{
			HelpHistoryLine* entry = g_game->help_system->GetFromHistory(i);
			if (entry != NULL)
			{
				Report3D("%d - %d %s\n", i, entry->Narrator,
				         WCHAR2CHAR(HelpTextDataBase::HelpTextDatabase.GetHelpText(entry->Text)));
			}
			else
			{
				Report3D("%d - NULL!\n", i);
			}
		}
		break;
	}
	case KB_S:
		if (modifier & LH_MOD_ALT)
		{
			wchar_t*      title = HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_148);
			StartGameBox* box = FrontEnd::StartGameDialog;
			DialogBoxBase::HideAll();
			wcscpy(box->text->label, title);
			box->list->DeleteAll();
			box->Show();
			AddStartGameLine(HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_80));
		}
		else if (modifier & LH_MOD_SHIFT)
		{
			GameLoadingBox(false);
			_sleep(LOADING_BOX_TEST_TIME);
			GameLoadingBox(true);
		}
		break;
	case KB_A:
		AddIncomingText(INCOMINGTEXTTYPE_MAIL,
		                CHAR2WCHAR(LHSPrintf("You got mail from %s. Subject: %s", "bitch", "lemons")));
		break;
	case KB_B: {
		IncomingBubbleInfo* info =
			AddIncomingText(INCOMINGTEXTTYPE_WEATHER, CHAR2WCHAR(LHSPrintf("Weather symbol nr: %ld", WeatherSymbol)));
		if (info != NULL)
		{
			info->Weather = WeatherSymbol;
		}
		break;
	}
	case KB_C:
		if (++WeatherSymbol == LH_INETWEATHER_BUBBLE_ICON_COUNT)
		{
			WeatherSymbol = 0;
		}
		break;
	case KB_H:
		Text2DCJ::Set("George Profile - HELP KEY MENU", 0);
		Text2DCJ::Set("W - Weatherinformation", 1);
		Text2DCJ::Set("Shift + P - Weather reload", 1);
		break;
	case KB_W:
		if (modifier & LH_MOD_SHIFT)
		{
			Text2DCJ::Set("George - WeatherSystem reload.", 0);
			if (!WeatherReloading)
			{
				LHInetWeather::Weather.RequestRecalculate();
				LHInetWeather::Weather.SetStatus(LH_INETWEATHER_STATUS_ENABLED);
				WeatherReloading = true;
			}
			else if (!LHInetWeather::Weather.IsPaused())
			{
				LHInetWeather::Weather.SetStatus(LH_INETWEATHER_STATUS_DISABLING);
				LHInetWeather::Weather.SetCommand(LH_INETWEATHER_COMMAND_PAUSE);
				WeatherReloading = false;
			}
			else
			{
				LHInetWeather::Weather.SetStatus(LH_INETWEATHER_STATUS_DISABLED);
				WeatherReloading = false;
			}
		}
		else
		{
			if (LHInetWeather::CurrentLocation.GetWeatherType() != LH_INETWEATHER_WEATHERTYPES_NONE)
			{
				sprintf(text,
				        "Got weather for Country: %s, Area: %s, City: %s Weathertype: %ld, Temp: %ld, Visibility: %ld",
				        LHInetWeather::CurrentLocation.GetLocationCountryPtr(),
				        LHInetWeather::CurrentLocation.GetLocationAreaPtr(),
				        LHInetWeather::CurrentLocation.GetLocationCityPtr(),
				        LHInetWeather::CurrentLocation.GetWeatherType(),
				        LHInetWeather::CurrentLocation.GetTemperature(),
				        LHInetWeather::CurrentLocation.GetCloudCover());
			}
			else
			{
				sprintf(text, "Internet Weather update system not loaded.");
			}
			GGlobal::Global.AddPlayerTextMessage(-1, text);
		}
		break;
	}
}

void GGame::ProcessTomKey(LH_KEY key, unsigned short modifier)
{
	char path[MAX_PATH];
	switch (key)
	{
	case KB_H:
		Text2DCJ::Set("Tom Profile - HELP KEY MENU", 0);
		Text2DCJ::Set("W - Wallhugdebug", 1);
		Text2DCJ::Set("F - Generate all footpaths", 2);
		break;
	case KB_F: {
		Text2DCJ::Set("Generating footpaths - all lands", 0);
		g_game->script->Reset(true);
		for (int i = 0; *LandFilenames[i] != '\0'; i++)
		{
			strcpy(path, LandFilenames[i]);
			char* separator = strrchr(LandFilenames[i], '\\');
			if (separator == NULL)
			{
				separator = strrchr(LandFilenames[i], '/');
			}
			int length = separator - LandFilenames[i];
			path[length] = '\0';
			strcat(path, "\\..\\data\\landscape\\");
			strcat(path, &LandFilenames[i][length + 1]);
			int end = strlen(path);
			path[end - 4] = '.';
			path[end - 3] = 'f';
			path[end - 2] = 'o';
			path[end - 1] = 't';
			_unlink(path);
			Text2DCJ::Set(LandFilenames[i], i + 2);
			g_game->LoadMap(LandFilenames[i]);
			if (PlannedTownCitadelHeart::ScriptPos.GetNearestTown(GENERATE_FOOTPATHS_TOWN_RANGE) != NULL)
			{
				Town::ForceBuildingOfPlannedAtPos(PlannedTownCitadelHeart::ScriptPos, GENERATE_FOOTPATHS_BUILD_DESIRE);
			}
			if (g_game->MyPlayer()->GetCitadel() != NULL && g_game->MyPlayer()->GetCitadel()->GetCitadelHeart() != NULL)
			{
				g_game->MyPlayer()->GetCitadel()->GetCitadelHeart()->BuildBy(1.0f);
			}
			GFootpath::DeleteAll();
			for (LHLinkedNode<Town*>* node = g_game->GameLists.TownList.GetStart(); node != NULL;
			     node = node->next.Get())
			{
				GFootpath::GenerateRoutesForTown(node->payload, GENERATE_FOOTPATHS_MAX_ROUTES);
			}
			GFootpathLink::SaveAll(GFootpath::LinksFilename);
		}
		break;
	}
	case KB_W:
		g_game->ProcessDebugKey(KB_F11, LH_MOD_CTRL | LH_MOD_ALT | LH_MOD_SHIFT);
		break;
	default:
		g_game->ProcessDebugKey(key, modifier);
		break;
	}
}
