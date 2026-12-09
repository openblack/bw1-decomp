#include "EditorPhysics.h"

#include <stdio.h>

#define PHYSICS_CONSTANTS_PATH "data\\physicsconstants.txt"

PhysicsData EditorPhysics::PhysicsConstants[NUM_PHYSICS_CONSTANTS_TYPES];

static inline float ClampPhysicsConstant(float value, float minimum, float maximum)
{
	if (minimum >= value)
	{
		return minimum;
	}
	if (maximum > value)
	{
		return value;
	}
	return maximum;
}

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

	for (int type = 0; type < NUM_PHYSICS_CONSTANTS_TYPES; ++type)
	{
		PhysicsData& data = PhysicsConstants[type];
		if (type < typeCount)
		{
			fscanf(file, "%f %f %f %f %f %f", &data.Density, &data.SpringK, &data.DampK, &data.FrictionK, &data.RotDamp,
			       &data.WindResist);
			data.Density = ClampPhysicsConstant(data.Density, 0.05f, 3.0f);
			data.SpringK = ClampPhysicsConstant(data.SpringK, 0.0f, 240.0f);
			data.DampK = ClampPhysicsConstant(data.DampK, 0.0f, 10.0f);
			data.FrictionK = ClampPhysicsConstant(data.FrictionK, 0.0f, 3.0f);
			data.RotDamp = ClampPhysicsConstant(data.RotDamp, 0.2f, 1.0f);
			data.WindResist = ClampPhysicsConstant(data.WindResist, 0.0f, 4.0f);
		}
		else
		{
			data = PhysicsConstants[PHYSICS_CONSTANTS_TYPE_DEFAULT_UNMOVABLE];
		}
	}

	fclose(file);
}
