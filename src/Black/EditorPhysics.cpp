#include "EditorPhysics.h"

#include <minmax.h>
#include <re_common.h>
#include <stdio.h>

#define PHYSICS_CONSTANTS_PATH "data\\physicsconstants.txt"

PhysicsData EditorPhysics::PhysicsConstants[NUM_PHYSICS_CONSTANTS_TYPES];

struct PhysicsConstantBounds
{
	float PhysicsData::* Field;
	float                Minimum;
	float                Maximum;
};

static const PhysicsConstantBounds PhysicsConstantsBounds[] = {
	{&PhysicsData::Density, 0.05f, 3.0f}, {&PhysicsData::SpringK, 0.0f, 240.0f},
	{&PhysicsData::DampK, 0.0f, 10.0f},   {&PhysicsData::FrictionK, 0.0f, 3.0f},
	{&PhysicsData::RotDamp, 0.2f, 1.0f},  {&PhysicsData::WindResist, 0.0f, 4.0f},
};

void EditorPhysics::Load()
{
	FILE* file = fopen(PHYSICS_CONSTANTS_PATH, "r");
	if (file == NULL)
	{
		return;
	}

	int          formatVersion;
	int          typeCount;
	const int    recordCount = fscanf(file, "%d %d", &formatVersion, &typeCount) == 2 ? NUM_PHYSICS_CONSTANTS_TYPES : 0;
	PhysicsData* data = PhysicsConstants;
	for (int type = 0; type < recordCount; ++type)
	{
		if (type < typeCount)
		{
			fscanf(file, "%f %f %f %f %f %f", &data->Density, &data->SpringK, &data->DampK, &data->FrictionK,
			       &data->RotDamp, &data->WindResist);

			for (int index = 0; index < static_cast<int>(ARRAY_SIZE(PhysicsConstantsBounds)); ++index)
			{
				const PhysicsConstantBounds& bounds = PhysicsConstantsBounds[index];
				float&                       value = data->*bounds.Field;
				value = !(bounds.Minimum >= value) ? min(value, bounds.Maximum) : bounds.Minimum;
			}
			++data;
			continue;
		}

		*data++ = PhysicsConstants[PHYSICS_CONSTANTS_TYPE_DEFAULT_UNMOVABLE];
	}

	fclose(file);
}
