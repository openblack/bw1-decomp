#include <stddef.h> /* For NULL */

#include "InnerCamera.h"
#include "MiniMap.h"

InnerCamera::~InnerCamera()
{
	Close();
}

void MiniMap::CalcPoint(LHPoint& point, float* land_x, float* land_z)
{
	float z = (OffsetZ * Scale + point.z) / Scale * MINI_MAP_METRES_PER_CELL;
	if (land_x != NULL)
	{
		*land_x = (OffsetX * Scale + point.x) / Scale * MINI_MAP_METRES_PER_CELL;
	}
	if (land_z != NULL)
	{
		*land_z = z;
	}
}
