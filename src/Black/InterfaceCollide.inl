#include "InterfaceCollide.h"

inline void GInterfaceCollide::SetPos(const MapCoords& coords, float distance)
{
	pos = coords;
	PosDistance = distance;
}
