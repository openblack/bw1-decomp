#include "EditorPhysics.h"

#include <re_common.h>
#include <stdio.h>

#include "alexmfc.h"

#define PHYSICS_CONSTANTS_PATH "data\\physicsconstants.txt"

PhysicsData EditorPhysics::PhysicsConstants[NUM_PHYSICS_CONSTANTS_TYPES];

static const float MinimumPhysicsConstants[] = {0.05f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f};
static const float MaximumPhysicsConstants[] = {3.0f, 240.0f, 10.0f, 3.0f, 1.0f, 4.0f};

static_assert(sizeof(MinimumPhysicsConstants) == sizeof(PhysicsData), "Missing physics constant minimum");
static_assert(sizeof(MaximumPhysicsConstants) == sizeof(PhysicsData), "Missing physics constant maximum");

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
			char*     fields = reinterpret_cast<char*>(&data);
			const int fieldCount = ARRAY_SIZE(MinimumPhysicsConstants);
			for (int field = 0; field < fieldCount; ++field)
			{
				float& value = *reinterpret_cast<float*>(fields + field * sizeof(float));
				value = SETUP_CLAMP(value, MinimumPhysicsConstants[field], MaximumPhysicsConstants[field]);
			}
		}
		else
		{
			data = PhysicsConstants[PHYSICS_CONSTANTS_TYPE_DEFAULT_UNMOVABLE];
		}
	}

	fclose(file);
}
