#include "Interface.h"
#include "InterfaceCollide.inl"
#include "Object.h"

bool32_t GInterface::MoveHandTo(Object* object)
{
	int x = object->Pos.MapX();
	int z = object->Pos.MapZ();
	return MoveHandTo(x, z);
}

bool32_t GInterface::MoveHandTo(const MapCoords& pos)
{
	int x = pos.MapX();
	int z = pos.MapZ();
	return MoveHandTo(x, z);
}

bool32_t GInterface::MoveHandTo(int cell_x, int cell_z)
{
	int x = cell_x * (MAP_COORDS_FRACTION_MAX + 1);
	int dx = (x - Collide.pos.WholeX()) / INTERFACE_HAND_STEP_DIVISOR;
	int z = cell_z * (MAP_COORDS_FRACTION_MAX + 1);
	int dz = (z - Collide.pos.WholeZ()) / INTERFACE_HAND_STEP_DIVISOR;
	if (dx < -INTERFACE_HAND_MAX_STEP)
		dx = -INTERFACE_HAND_MAX_STEP;
	else if (dx > INTERFACE_HAND_MAX_STEP)
		dx = INTERFACE_HAND_MAX_STEP;
	if (dz < -INTERFACE_HAND_MAX_STEP)
		dz = -INTERFACE_HAND_MAX_STEP;
	else if (dz > INTERFACE_HAND_MAX_STEP)
		dz = INTERFACE_HAND_MAX_STEP;
	MapCoords point = Collide.pos;
	point.AddToWholeX(dx);
	point.AddToWholeZ(dz);
	Collide.SetPos(point, FLT_MAX);
	if (abs(dx) <= INTERFACE_HAND_SNAP_STEP && abs(dz) <= INTERFACE_HAND_SNAP_STEP)
	{
		point.SetWholeX(x);
		point.SetWholeZ(z);
		Collide.SetPos(point, FLT_MAX);
		return true;
	}
	return false;
}

void GInterface::MoveHandBy(int dx, int dy)
{
	MapCoords point = Collide.pos;
	point.altitude += dy;
	Collide.SetPos(point, FLT_MAX);
}
