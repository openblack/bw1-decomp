#ifndef BW1_DECOMP_EDITOR_PHYSICS_INCLUDED_H
#define BW1_DECOMP_EDITOR_PHYSICS_INCLUDED_H

#include <Lionhead/LH3DLib/development/PhysicsData.h> /* For struct PhysicsData */

#include "PhysicsConstantsType.h" /* For enum PHYSICS_CONSTANTS_TYPE */

#define PHYSICS_DENSITY_MIN     0.05f
#define PHYSICS_DENSITY_MAX     3.0f
#define PHYSICS_SPRING_K_MAX    240.0f
#define PHYSICS_DAMP_K_MAX      10.0f
#define PHYSICS_FRICTION_K_MAX  3.0f
#define PHYSICS_ROT_DAMP_MIN    0.2f
#define PHYSICS_ROT_DAMP_MAX    1.0f
#define PHYSICS_WIND_RESIST_MAX 4.0f

class EditorPhysics
{
public:
	// BW1W120 inlined BW1M119 012bbec0
	static PhysicsData* GetData() { return PhysicsConstants; }
	// BW1W120 00cc63e0
	static PhysicsData PhysicsConstants[NUM_PHYSICS_CONSTANTS_TYPES];

	// BW1W120 005249d0 BW1M119 012bbcb0
	static void Load();
};

#endif /* BW1_DECOMP_EDITOR_PHYSICS_INCLUDED_H */
