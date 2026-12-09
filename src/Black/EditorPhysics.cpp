#include "EditorPhysics.h"

#include <stdio.h>

#define PHYSICS_CONSTANTS_PATH "data\\physicsconstants.txt"

#define PHYSICS_DENSITY_MIN     0.05f
#define PHYSICS_DENSITY_MAX     3.0f
#define PHYSICS_SPRING_K_MAX    240.0f
#define PHYSICS_DAMP_K_MAX      10.0f
#define PHYSICS_FRICTION_K_MAX  3.0f
#define PHYSICS_ROT_DAMP_MIN    0.2f
#define PHYSICS_ROT_DAMP_MAX    1.0f
#define PHYSICS_WIND_RESIST_MAX 4.0f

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
			data.Density = ClampPhysicsConstant(data.Density, PHYSICS_DENSITY_MIN, PHYSICS_DENSITY_MAX);
			data.SpringK = ClampPhysicsConstant(data.SpringK, 0.0f, PHYSICS_SPRING_K_MAX);
			data.DampK = ClampPhysicsConstant(data.DampK, 0.0f, PHYSICS_DAMP_K_MAX);
			data.FrictionK = ClampPhysicsConstant(data.FrictionK, 0.0f, PHYSICS_FRICTION_K_MAX);
			data.RotDamp = ClampPhysicsConstant(data.RotDamp, PHYSICS_ROT_DAMP_MIN, PHYSICS_ROT_DAMP_MAX);
			data.WindResist = ClampPhysicsConstant(data.WindResist, 0.0f, PHYSICS_WIND_RESIST_MAX);
		}
		else
		{
			data = PhysicsConstants[PHYSICS_CONSTANTS_TYPE_DEFAULT_UNMOVABLE];
		}
	}

	fclose(file);
}
