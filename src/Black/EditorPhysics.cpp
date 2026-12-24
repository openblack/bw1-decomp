#include "EditorPhysics.h"

#include <stdio.h>

#include <windows.h> /* For LHSystem.h */

#include <Lionhead/LH3DLib/development/Font.h>
#include <Lionhead/LH3DLib/development/LH3DVideo.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

#include "Global.h"

#define PHYSICS_CONSTANTS_PATH "data\\physicsconstants.txt"

enum EDITOR_PHYSICS_PADDING
{
	EDITOR_PHYSICS_PADDING_0,
	EDITOR_PHYSICS_PADDING_1,
	EDITOR_PHYSICS_PADDING_2,
	EDITOR_PHYSICS_PADDING_3,
	EDITOR_PHYSICS_PADDING_4,
	EDITOR_PHYSICS_PADDING_5,
	EDITOR_PHYSICS_PADDING_6,
	EDITOR_PHYSICS_PADDING_7,
	EDITOR_PHYSICS_PADDING_8,
	EDITOR_PHYSICS_PADDING_9,
	EDITOR_PHYSICS_PADDING_10,
	EDITOR_PHYSICS_PADDING_11,
	EDITOR_PHYSICS_PADDING_12,
	EDITOR_PHYSICS_PADDING_13,
	EDITOR_PHYSICS_PADDING_14,
	EDITOR_PHYSICS_PADDING_15,
#ifdef VERSION_BW1W120
	EDITOR_PHYSICS_PADDING_16,
	EDITOR_PHYSICS_PADDING_17,
	EDITOR_PHYSICS_PADDING_18,
	EDITOR_PHYSICS_PADDING_19,
	EDITOR_PHYSICS_PADDING_20,
	EDITOR_PHYSICS_PADDING_21,
	EDITOR_PHYSICS_PADDING_22,
	EDITOR_PHYSICS_PADDING_23,
	EDITOR_PHYSICS_PADDING_24,
	EDITOR_PHYSICS_PADDING_25,
	EDITOR_PHYSICS_PADDING_26,
	EDITOR_PHYSICS_PADDING_27,
	EDITOR_PHYSICS_PADDING_28,
	EDITOR_PHYSICS_PADDING_29,
	EDITOR_PHYSICS_PADDING_30,
	EDITOR_PHYSICS_PADDING_31,
	EDITOR_PHYSICS_PADDING_32,
	EDITOR_PHYSICS_PADDING_33,
	EDITOR_PHYSICS_PADDING_34,
	EDITOR_PHYSICS_PADDING_35,
	EDITOR_PHYSICS_PADDING_36,
	EDITOR_PHYSICS_PADDING_37,
	EDITOR_PHYSICS_PADDING_38,
	EDITOR_PHYSICS_PADDING_39,
	EDITOR_PHYSICS_PADDING_40,
	EDITOR_PHYSICS_PADDING_41,
	EDITOR_PHYSICS_PADDING_42,
	EDITOR_PHYSICS_PADDING_43,
	EDITOR_PHYSICS_PADDING_44,
	EDITOR_PHYSICS_PADDING_45,
	EDITOR_PHYSICS_PADDING_46,
	EDITOR_PHYSICS_PADDING_47,
	EDITOR_PHYSICS_PADDING_48,
	EDITOR_PHYSICS_PADDING_49,
	EDITOR_PHYSICS_PADDING_50,
	EDITOR_PHYSICS_PADDING_51,
#endif
};

static int EditorPhysicsSelected = EDITOR_PHYSICS_NO_SELECTION;

static char* PhysicsDataFormats[NUM_PHYSICS_DATA_VALUES] = {
	"Density %.2f", "SpringK %.2f", "DampK %.5f", "FrictionK %.2f", "RotDamp %.2f", "WindResist %.2f",
};

static char* PhysicsConstantsTypeNames[NUM_PHYSICS_CONSTANTS_TYPES] = {
	"Default Unmovable",
	"Default Movable",
	"FootBall",
	"Rock",
	"Pot",
	"Hay",
	"Tree",
	"Villager",
	"Animal",
	"One Off Spell",
	"Spell Shield",
	"Fragment",
	"Poo",
	"Vortex",
	"Toy Ball",
	"Toy Die",
	"Toy Cuddly",
	"Movable Scaffold",
	"Fence",
	"Skittle",
	"Bowling Ball",
	"Champignon",
	"Magic Mushroom",
	"Toadstool",
#if defined(VERSION_BW1WCI)
	"Mule Man",
	"Soccer Ball",
	"Marble",
#endif
};

static const float PhysicsDataMinimums[NUM_PHYSICS_DATA_VALUES] = {0.05f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f};
static const float PhysicsDataMaximums[NUM_PHYSICS_DATA_VALUES] = {3.0f, 240.0f, 10.0f, 3.0f, 1.0f, 4.0f};

static int      Unused;
static bool32_t EditorPhysicsMouseDown;

PhysicsData EditorPhysics::PhysicsConstants[NUM_PHYSICS_CONSTANTS_TYPES];

#if !defined(VERSION_BW1W100)
void EditorPhysics::Draw()
{
	LH3DVideo::Col green;
	green.r = 0x64;
	green.g = 0xFA;
	green.b = 0x64;
	green.a = 0;
	LH3DVideo::Col yellow;
	yellow.r = 0xFF;
	yellow.g = 0xFF;
	yellow.b = 0x32;
	yellow.a = 0;
	LH3DVideo::Col black;
	black.r = 0;
	black.g = 0;
	black.b = 0;
	black.a = 0;
	int textY = 0;
	int height = Fonts[0].Height;
	int type;
	for (type = 0; type < NUM_PHYSICS_CONSTANTS_TYPES; type++)
	{
		char* name = PhysicsConstantsTypeNames[type];
		LH3DVideo::RectFill(0, textY, EDITOR_PHYSICS_NAME_WIDTH, height + textY, 0);
		Fonts[0].Mess(name, 0, textY, type == EditorPhysicsSelected ? &green : &yellow, &black, FONT_NO_CURSOR);
		textY += (height + 1);
	}
	int listHeight = textY;
	int top = LHSystem::GetScreen().Height() - (height + 1) * NUM_PHYSICS_DATA_VALUES;
	if (EditorPhysicsSelected != EDITOR_PHYSICS_NO_SELECTION)
	{
		long   colour = LH3DVideo::RGB16(0xF0, 0x7C, 0x1E);
		float* value = (float*)&PhysicsConstants[EditorPhysicsSelected];
		int    valueY = top;
		for (int index = 0; index < NUM_PHYSICS_DATA_VALUES; index++)
		{
			char text[64];
			sprintf(text, PhysicsDataFormats[index], *value);
			LH3DVideo::RectFill(0, valueY, EDITOR_PHYSICS_VALUE_WIDTH, valueY + height, 0);
			Fonts[0].Mess(text, 0, valueY, &green, &black, FONT_NO_CURSOR);
			int x = (int)((*value - PhysicsDataMinimums[index]) * (float)EDITOR_PHYSICS_VALUE_WIDTH /
			              (PhysicsDataMaximums[index] - PhysicsDataMinimums[index]));
			LH3DVideo::RectFill(x - 1, valueY, x + 1, valueY + height, colour);
			valueY += (height + 1);
			value++;
		}
	}
	int x = LHSystem::GetMouse().Pos().x;
	int y = LHSystem::GetMouse().Pos().y;
	if (LHSystem::GetMouse().Buttons & LH_MOUSE_BUTTON_LEFT_DOWN)
	{
		if (!EditorPhysicsMouseDown)
		{
			EditorPhysicsMouseDown = true;
			if (x < EDITOR_PHYSICS_NAME_WIDTH && y < listHeight)
			{
				int selected = y / (height + 1);
				if (selected == EditorPhysicsSelected)
				{
					EditorPhysicsSelected = EDITOR_PHYSICS_NO_SELECTION;
				}
				else
				{
					EditorPhysicsSelected = selected;
				}
			}
			else if (EditorPhysicsSelected != EDITOR_PHYSICS_NO_SELECTION && x < EDITOR_PHYSICS_VALUE_WIDTH && y > top)
			{
				int    index = (y - top) / (height + 1);
				float* values = (float*)&PhysicsConstants[EditorPhysicsSelected];
				values[index] = (PhysicsDataMaximums[index] - PhysicsDataMinimums[index]) *
				                    (x / (float)EDITOR_PHYSICS_VALUE_WIDTH) +
				                PhysicsDataMinimums[index];
			}
		}
	}
	else if (EditorPhysicsMouseDown)
	{
		EditorPhysicsMouseDown = false;
	}
}
#endif

void EditorPhysics::Load()
{
	FILE* file = fopen(PHYSICS_CONSTANTS_PATH, "r");
	if (file == NULL)
	{
		return;
	}

	int formatVersion;
	int typeCount;
	fscanf(file, "%d %d", &formatVersion, &typeCount);
	PhysicsData* data = PhysicsConstants;
	for (int type = 0; type < NUM_PHYSICS_CONSTANTS_TYPES; type++)
	{
		if (type < typeCount)
		{
			fscanf(file, "%f %f %f %f %f %f", &data->Density, &data->SpringK, &data->DampK, &data->FrictionK,
			       &data->RotDamp, &data->WindResist);
			float* value = (float*)data;
			for (int index = 0; index < NUM_PHYSICS_DATA_VALUES; index++)
			{
				*value = PhysicsDataMinimums[index] < *value
				             ? (PhysicsDataMaximums[index] > *value ? *value : PhysicsDataMaximums[index])
				             : PhysicsDataMinimums[index];
				value++;
			}
			data++;
		}
		else
		{
			*data++ = PhysicsConstants[PHYSICS_CONSTANTS_TYPE_DEFAULT_UNMOVABLE];
		}
	}

	fclose(file);
}

#if !defined(VERSION_BW1W100)
void EditorPhysics::Save()
{
	FILE* file = fopen(PHYSICS_CONSTANTS_PATH, "w");
	if (file != NULL)
	{
		fprintf(file, "%d\n%d\n", PHYSICS_CONSTANTS_FILE_VERSION, NUM_PHYSICS_CONSTANTS_TYPES);
		PhysicsData* data = PhysicsConstants;
		for (int type = 0; type < NUM_PHYSICS_CONSTANTS_TYPES; type++)
		{
			fprintf(file, "%f %f %f %f %f %f\n", data->Density, data->SpringK, data->DampK, data->FrictionK,
			        data->RotDamp, data->WindResist);
			data++;
		}
		fclose(file);
		GGlobal::Global.AddPlayerTextMessage(-1, "Saved Data\\PhysicsConstants.txt");
	}
	else
	{
		GGlobal::Global.AddPlayerTextMessage(-1, "UNABLE TO OPEN Data\\PhysicsConstants.txt");
	}
}
#endif
