#include "Debug.h"

#include <stdio.h>   /* For vsprintf */
#include <stdlib.h>  /* For qsort */
#include <windows.h> /* For LHSystem.h's HINSTANCE, LRESULT */

#include <Lionhead/LHLib/ver5.0/LHSystem.h>  /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHTimer.inl> /* For LHTimer */
#include <chlasm/Enum.h>                     /* For OBJECT_TYPE_LAST */

#include "Abode.h"
#include "Animal.h"
#include "DebugLine.h"
#include "Game.h"
#include "GameTimeConstants.h"
#include "Landscape.h"
#include "Player.h"
#include "Pot.h"
#include "Town.h"
#include "Villager.h"
#include "WorshipSite.h"
#include "WorshipTotem.h"

#include "ColourConstants.h" /* For White */
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"

static const float GDebugInitialTimeSinceSpeedChange = 1000.0f;

const char GDebug::ObjectTypeNames[OBJECT_TYPE_LAST][64] = {
	"Abode",           //
	"Creature",        //
	"Villager",        //
	"Magic",           //
	"Animal",          //
	"Lightning",       //
	"ForestTree",      //
	"FirewallSection", //
	"CitadelPart",     //
	"Terrain",         //
	"MagicLiving",     //
	"Wall",            //
	"FakeWall",        //
	"SpellSeed",       //
	"Boundry",         //
	"Ball",            //
	"Shot",            //
	"ComputerPlayer",  //
	"Field",           //
	"Feature",         //
	"MobileObject",    //
	"Pot",             //
	"Football",        //
	"Ground",          //
	"Prayer",          //
	"ShowNeed",        //
	"Dummy",           //
};

const char GDebug::AnimalTypeNames[ANIMAL_INFO_LAST][64] = {
	"Cow",       //
	"Crow",      //
	"Dove",      //
	"Lion",      //
	"Horse",     //
	"Vulture",   //
	"Bear",      //
	"Pig",       //
	"Elephant",  //
	"Eagle",     //
	"Wolf",      //
	"Sheep",     //
	"Crocodile", //
	"Apes",      //
	"Chicken",   //
};

GDebug::GDebug()
{
	field_0x0.Start();
	FineCollide = true;
	field_0x13c = 1;
	field_0x12c = 0;
	ShowVillagerDebugText = false;
	field_0x124 = 0;
	field_0x120 = 0;
	ShowReactions = false;
	field_0x118 = 0;
	field_0x128 = 0;
	field_0x130 = 0;
	ShowHowImpressed = false;
	field_0x2d29c = false;
	field_0x138 = 0;
	Mode = 0;
	field_0x2d28c = 0;
	ShowIndirectFeedbackLessons = false;
	ShowCreatureStatistics = false;
	field_0x2d298 = 0;
	LogRand = false;
	LogAllocations = false;
	LogCollide = false;
	LogCreatures = false;
	LogTownDesire = false;
	LogVillagers = false;
	for (int category = 0; category < GDEBUG_NUM_CATEGORIES; category++)
	{
		CategoryEnabled[category] = false;
	}
	TimeSinceSpeedChange = (int)GDebugInitialTimeSinceSpeedChange;
	field_0x2d288 = 0;
}

GDebug::~GDebug() {}

void GDebug::SetMessage(char* fmt, ...)
{
	if (CategoryEnabled[0])
	{
		va_list args;
		va_start(args, fmt);
		AddMessage(0, fmt, args);
	}
}

void GDebug::SetMessage(uint16_t category, char* fmt, ...)
{
	if (CategoryEnabled[category])
	{
		va_list args;
		va_start(args, fmt);
		AddMessage(category, fmt, args);
	}
}

void GDebug::AddMessage(uint16_t category, char* fmt, va_list args)
{
	int slot = -1;
	for (int i = 0; i < GDEBUG_MESSAGES_PER_CATEGORY; i++)
	{
		if (Messages[category][i][0] == '\0')
		{
			slot = i;
			break;
		}
	}
	if (slot >= 0)
	{
		vsprintf(Messages[category][slot], fmt, args);
	}
}

void GDebug::DrawMessages(long x, long y)
{
	int locked = LHSystem::GetScreen().isLocked;
	int wasLocked = locked;
	for (int i = 0; i < GDEBUG_MESSAGES_PER_CATEGORY; i++)
	{
		char* message = Messages[GDEBUG_FIRST_DRAWN_CATEGORY][i];
		if (message[0] != '\0')
		{
			if (!locked)
			{
				if (LHSystem::GetScreen().Lock(0))
				{
					continue;
				}
				locked = true;
			}
			LHSystem::GetText().Draw(x, y, message, 1);
			y += LHSystem::GetText().LineHeight;
		}
	}
	for (int category = 0; category < GDEBUG_NUM_CATEGORIES; category++)
	{
		if (CategoryEnabled[category] && category != GDEBUG_FIRST_DRAWN_CATEGORY)
		{
			for (int i = 0; i < GDEBUG_MESSAGES_PER_CATEGORY; i++)
			{
				char* message = Messages[category][i];
				if (message[0] != '\0')
				{
					if (!locked)
					{
						if (LHSystem::GetScreen().Lock(0))
						{
							continue;
						}
						locked = true;
					}
					LHSystem::GetText().Draw(x, y, message, 1);
					y += LHSystem::GetText().LineHeight;
				}
			}
		}
	}
	if (locked && !wasLocked)
	{
		LHSystem::GetScreen().Unlock();
	}
}

void GDebug::ClearMessages(long index)
{
	if (index == -1)
	{
		for (int i = 0; i < GDEBUG_MESSAGES_PER_CATEGORY; i++)
		{
			for (int category = 0; category < GDEBUG_NUM_CATEGORIES; category++)
			{
				Messages[category][i][0] = '\0';
			}
		}
	}
	else if (index < GDEBUG_MESSAGES_PER_CATEGORY)
	{
		Messages[0][index][0] = '\0';
	}
}

const char* GDebug::GetObjectTypeDebugString(Object* object)
{
	static char text[256];
	const char* result = "";

	if (object == NULL)
	{
		return "NULL OBJECT";
	}
	switch (object->info->type)
	{
	case OBJECT_TYPE_ABODE:
		((Abode*)object)->DebugText(0);
		break;
	case OBJECT_TYPE_ANIMAL:
		((Animal*)object)->DebugText(false);
		result = "";
		break;
	case OBJECT_TYPE_CREATURE:
		result = "OBJECT_TYPE_CREATURE";
		break;
	case OBJECT_TYPE_MAGIC:
		result = "OBJECT_TYPE_MAGIC";
		break;
	case OBJECT_TYPE_LIGHTNING:
		result = "OBJECT_TYPE_LIGHTNING";
		break;
	case OBJECT_TYPE_FOREST_TREE:
		result = "OBJECT_TYPE_FOREST_TREE";
		break;
	case OBJECT_TYPE_FIREWALL_SECTION:
		result = "OBJECT_TYPE_FIREWALL_SECTION";
		break;
	case OBJECT_TYPE_TERRAIN:
		result = "OBJECT_TYPE_TERRAIN";
		break;
	case OBJECT_TYPE_MAGIC_LIVING:
		result = "OBJECT_TYPE_MAGIC_LIVING";
		break;
	case OBJECT_TYPE_WALL_SECTION:
		result = "OBJECT_TYPE_WALL_SECTION";
		break;
	case OBJECT_TYPE_FAKE_WALL_SECTION:
		result = "OBJECT_TYPE_FAKE_WALL_SECTION";
		break;
	case OBJECT_TYPE_SPELL:
		result = "OBJECT_TYPE_SPELL";
		break;
	case OBJECT_TYPE_BOUNDRY:
		result = "OBJECT_TYPE_BOUNDRY";
		break;
	case OBJECT_TYPE_BALL:
		result = "OBJECT_TYPE_BALL";
		break;
	case OBJECT_TYPE_CITADEL: {
		WorshipTotem* totem = dynamic_cast<WorshipTotem*>(object);
		if (totem != NULL)
		{
			totem->Site->UpdateDebugText(false);
			result = text;
		}
		break;
	}
	case OBJECT_TYPE_VILLAGER:
		((Villager*)object)->DebugText(false);
		result = text;
		break;
	case OBJECT_TYPE_POT:
		((Pot*)object)->DebugText(0);
		result = text;
		break;
	default:
		result = "UNKNOWN OBJECT";
		break;
	}
	return result;
}

void GDebug::ShowPlayerScores(uint16_t frequency)
{
	if (GGame::g_game->data.GameTurn % frequency != 0)
	{
		for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
		     player = GGame::g_game->GetNextPlayer(player))
		{
			unsigned long number = player->GetPlayerNumber();
			PlayerScores[number].Value = 0;
			PlayerScores[number].Index = number;
			for (Town* town = player->towns.head; town != NULL; town = town->next)
			{
				PlayerScores[number].Value += town->GetPopulation();
			}
		}
		qsort(PlayerScores, (uint16_t)GGame::g_game->GetNoPlayers(), sizeof(SortEntry), GUtils::CompareDescending);
	}
	for (unsigned long i = 0; i < GGame::g_game->GetNoPlayers(); i++)
	{
		if (PlayerScores[i].Index == GGame::g_game->PlayerIndex)
		{
			SetMessage("%d. %s\t%d **** YOU ****", i, GGame::g_game->GetPlayer(PlayerScores[i].Index)->name,
			           PlayerScores[i].Value);
		}
		else
		{
			SetMessage("%d. %s\t%d", i, GGame::g_game->GetPlayer(PlayerScores[i].Index)->name, PlayerScores[i].Value);
		}
	}
}

void GDebug::Update() {}

uint8_t                  DebugLine::NextColour;
LHLinkedList<DebugLine*> DebugLine::Lines;

void DebugLine::DrawAll()
{
	DebugLine* line = NULL;
	while ((line = Lines.FindNext(line)) != NULL)
	{
		switch (line->Type)
		{
		case DEBUG_LINE_TYPE_LINE:
			line->DrawLine();
			break;
		case DEBUG_LINE_TYPE_CIRCLE:
			line->DrawCircle();
			break;
		}
	}
}

DebugLine::DebugLine(const MapCoords& pos)
{
	GLandscape::ConvertMapCoordToLandscapePoint(pos, Start);
	End = Start;
	End.y += DEBUG_LINE_HEIGHT;
	Type = DEBUG_LINE_TYPE_LINE;
	Colour.Set(LH3D_COLOR_OPAQUE, 0, NextColour, NextColour);
	NextColour += DEBUG_LINE_COLOUR_STEP;
	DebugLine* line = NULL;
	while ((line = Lines.FindNext(line)) != NULL)
	{
		if (Start == line->Start && End == line->End)
		{
			delete this;
			return;
		}
	}
	Lines.Add(this);
}

DebugLine::DebugLine(const MapCoords& pos, const LH3DColor& colour)
{
	GLandscape::ConvertMapCoordToLandscapePoint(pos, Start);
	End = Start;
	End.y += DEBUG_LINE_HEIGHT;
	Type = DEBUG_LINE_TYPE_LINE;
	Colour = colour;
	DebugLine* line = NULL;
	while ((line = Lines.FindNext(line)) != NULL)
	{
		if (Start == line->Start && End == line->End)
		{
			delete this;
			return;
		}
	}
	Lines.Add(this);
}

DebugLine::DebugLine(const MapCoords& centre, float radius)
{
	DebugLine* line = NULL;
	Pos = centre;
	Radius = radius;
	Type = DEBUG_LINE_TYPE_CIRCLE;
	Colour.Set(LH3D_COLOR_OPAQUE, 0, NextColour, NextColour);
	NextColour += DEBUG_LINE_COLOUR_STEP;
	while ((line = Lines.FindNext(line)) != NULL)
	{
		if (centre == line->Pos && Radius == radius)
		{
			delete this;
			return;
		}
	}
	Lines.Add(this);
}

void DebugLine::DrawLine() {}

void DebugLine::DrawCircle()
{
	Pos.DrawCircle(Radius, (unsigned long)max(Radius * Radius, DEBUG_LINE_MIN_CIRCLE_SEGMENTS), &Colour,
	               DEBUG_LINE_CIRCLE_HEIGHT);
}

void GDebug::CycleMode()
{
	Mode = (uint8_t)(Mode + 1) % GDEBUG_MODE_COUNT;
	CategoryEnabled[GDEBUG_MODE_CATEGORY] = Mode != 0;
}
