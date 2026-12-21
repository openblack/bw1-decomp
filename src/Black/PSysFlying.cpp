#include "CellSize.h"

#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <stddef.h> /* For NULL */
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For std::string */
#endif

#include "MapCoordsMeters.h"

static const LHPoint OriginVector(0.0f, 0.0f, 0.0f);
