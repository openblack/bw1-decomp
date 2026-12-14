#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "InterfaceCollide.h"

#include "ColourConstants.h" /* For White */

#include "Game.h"
#include "Interface.h"
#include "Object.h"

bool32_t GInterface::SendScreenCursorCollision(LHCoord* coord)
{
	MapCoords pos;
	pos.Clear();
	float distance;
	if (GGame::g_game->landscape.GetMapCoordFromScreenCoord(coord, &pos, &distance))
	{
		distance += 2.3f;
		Collide.SetPos(pos, distance);
		interface_collide.SetPos(pos, distance);
		return true;
	}
	interface_collide.ClearPos();
	return false;
}

bool32_t GInterface::SendBubbleCollision(Bubble* bubble, float distance)
{
	if (!flags.IsLocked())
	{
		if (distance < Collide.GetBubbleDistance())
		{
			Collide.bubble = bubble;
			Collide.BubbleDistance = distance;
		}
		else
			return false;
	}
	return true;
}

void GInterfaceCollide::Validate()
{
	Object* obj = GetObjectA();
	if (obj && (!dynamic_cast<Object*>(obj) || !obj->IsInteractable()))
		SetObject(NULL, FLT_MAX);
}

void GInterfaceCollide::SetObject(Object* obj, float distance)
{
	if (obj && obj->IsInteractable() == true)
	{
		object = obj;
		ObjectDistance = distance;
	}
	else
		ClearObject();
}
