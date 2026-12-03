#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "ColourConstants.h" /* For White */

#include "Creature.h"
#include "Utils.h"

float Creature::SigmoidThreshold(float threshold, float value)
{
	if (value <= 0.0f)
	{
		return 0.0f;
	}
	return GUtils::SigmoidThreshold(threshold, value);
}
