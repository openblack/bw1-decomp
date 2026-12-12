#include "EditorPhysics.h"

#include <stdint.h>
#include <stdio.h>

#define PHYSICS_CONSTANTS_PATH "data\\physicsconstants.txt"

PhysicsData EditorPhysics::PhysicsConstants[NUM_PHYSICS_CONSTANTS_TYPES];

static const float PhysicsConstantsMinimum[] = {PHYSICS_DENSITY_MIN, 0.0f, 0.0f, 0.0f, PHYSICS_ROT_DAMP_MIN, 0.0f};
static const float PhysicsConstantsMaximum[] = {PHYSICS_DENSITY_MAX,    PHYSICS_SPRING_K_MAX, PHYSICS_DAMP_K_MAX,
                                                PHYSICS_FRICTION_K_MAX, PHYSICS_ROT_DAMP_MAX, PHYSICS_WIND_RESIST_MAX};

static inline float* NextPhysicsField(float* field)
{
	return reinterpret_cast<float*>(reinterpret_cast<uintptr_t>(field) + sizeof(PhysicsData));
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

	int          type = 0;
	PhysicsData* data = PhysicsConstants;
	float*       springK = &PhysicsConstants[0].SpringK;
	float*       dampK = &PhysicsConstants[0].DampK;
	float*       frictionK = &PhysicsConstants[0].FrictionK;
	float*       rotDamp = &PhysicsConstants[0].RotDamp;
	float*       windResist = &PhysicsConstants[0].WindResist;

	for (; type < NUM_PHYSICS_CONSTANTS_TYPES; ++type)
	{
		if (type < typeCount)
		{
			fscanf(file, "%f %f %f %f %f %f", &data->Density, springK, dampK, frictionK, rotDamp, windResist);
			unsigned char* field = reinterpret_cast<unsigned char*>(data);
			for (int index = 0; index < static_cast<int>(sizeof(PhysicsConstantsMinimum) / sizeof(float)); ++index)
			{
				float& value = *reinterpret_cast<float*>(field);
				float  clamped;
				if (!(PhysicsConstantsMinimum[index] >= value))
				{
					if (PhysicsConstantsMaximum[index] > value)
					{
						clamped = value;
					}
					else
					{
						clamped = PhysicsConstantsMaximum[index];
					}
				}
				else
				{
					clamped = PhysicsConstantsMinimum[index];
				}
				value = clamped;
				field += sizeof(float);
			}

			++data;
			windResist = NextPhysicsField(windResist);
			rotDamp = NextPhysicsField(rotDamp);
			frictionK = NextPhysicsField(frictionK);
			dampK = NextPhysicsField(dampK);
			springK = NextPhysicsField(springK);
			continue;
		}

		*data = PhysicsConstants[PHYSICS_CONSTANTS_TYPE_DEFAULT_UNMOVABLE];
		++data;
		windResist = NextPhysicsField(windResist);
		rotDamp = NextPhysicsField(rotDamp);
		frictionK = NextPhysicsField(frictionK);
		dampK = NextPhysicsField(dampK);
		springK = NextPhysicsField(springK);
	}

	fclose(file);
}
