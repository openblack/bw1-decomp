#ifndef BW1_DECOMP_EDITOR_PHYSICS_INCLUDED_H
#define BW1_DECOMP_EDITOR_PHYSICS_INCLUDED_H

#include <Lionhead/LH3DLib/development/PhysicsData.h> /* For struct PhysicsData */

#include "PhysicsConstantsType.h" /* For enum PHYSICS_CONSTANTS_TYPE */

#define PHYSICS_CONSTANTS_FILE_VERSION 3
#define NUM_PHYSICS_DATA_VALUES        ((int)(sizeof(PhysicsData) / sizeof(float)))
#define EDITOR_PHYSICS_NO_SELECTION    -1
#define EDITOR_PHYSICS_NAME_WIDTH      128
#define EDITOR_PHYSICS_VALUE_WIDTH     256

class EditorPhysics
{
public:
	// BW1W120 null BW1M119 012bbec0
	static PhysicsData* GetData();
	// BW1W120 00cc63e0
	static PhysicsData PhysicsConstants[NUM_PHYSICS_CONSTANTS_TYPES];

	// BW1W120 00524740 BW1M119 null
	static void Draw();
	// BW1W120 005249d0 BW1M119 012bbcb0
	static void Load();
	// BW1W120 00524b50 BW1M119 null
	static void Save();
};

#endif /* BW1_DECOMP_EDITOR_PHYSICS_INCLUDED_H */
