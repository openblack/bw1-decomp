#include "LandBalance.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include "GameOSFile.h" /* For class GameOSFile */
#include "Script.h"     /* For SCRIPT_FEATURE_COMMANDS_SET_GLOBAL_LAND_BALANCE */
#include "Setup.h"      /* For GSetup::WriteToFile */

float        GLandBalance::LostTownScale = 1.0f;
GLandBalance GLandBalance::Values;

// BW1W120 00bf33f4
extern char* LandBalanceNames[GLandBalance::LAND_BALANCE_LAST];

char* LandBalanceNames[GLandBalance::LAND_BALANCE_LAST] = {
	"town boredom modifiers",    //
	"impressive modifier",       //
	"impressive spell modifier", //
	"missionary modifier",       //
	"villager speedup",          //
	"tree wood value",           //
	"artifact speed",            //
	"villager belief speed",     //
};

void GLandBalance::Init()
{
	for (uint32_t i = 0; i < LAND_BALANCE_LAST; i++)
	{
		Init((LAND_BALANCE)i, 1.0f, NULL);
	}
	LostTownScale = 1.0f;
}

void GLandBalance::ReInit()
{
	for (uint32_t i = 0; i < LAND_BALANCE_LAST; i++)
	{
		Init((LAND_BALANCE)i, GetValue((LAND_BALANCE)i), NULL);
	}
}

void GLandBalance::Init(LAND_BALANCE type, float value, GPlayer* player)
{
	Values.Value[type] = value;
}

uint32_t GLandBalance::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char     text[200];
	bool32_t saved = false;
	for (uint32_t i = 0; i < LAND_BALANCE_LAST; i++)
	{
		if (GetValue((LAND_BALANCE)i) != 1.0f)
		{
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_SET_GLOBAL_LAND_BALANCE), i,
			        GetValue((LAND_BALANCE)i));
			GSetup::WriteToFile(&Values, file, text, strlen(text));
			saved = true;
		}
	}
	return saved;
}

bool GLandBalance::SaveAll(GameOSFile& file)
{
	file.WriteIt(Values.Value);
	return true;
}

bool GLandBalance::LoadAll(GameOSFile& file)
{
	file.ReadIt(Values.Value);
	return true;
}
