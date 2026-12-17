#ifndef BW1_DECOMP_INTERFACE_IMMERSION_INCLUDED_H
#define BW1_DECOMP_INTERFACE_IMMERSION_INCLUDED_H

#include "HelpSystem.h" /* For enum IMMERSION_LEVEL */

#define IMMERSION_DEBUG_CATEGORY 8

#define IMMERSION_DATA_PATH ".\\data\\immersion\\"

#define MIN_IMMERSION_PERIOD 3

class ImmersionData
{
public:
	char*           Name;
	unsigned long   Period;
	float           Ratio;
	IMMERSION_LEVEL RequiredLevel;
};

#endif /* BW1_DECOMP_INTERFACE_IMMERSION_INCLUDED_H */
