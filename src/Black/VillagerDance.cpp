#include "GameTimeConstants.h"
#include "Villager.h"

#include "ColourConstants.h"
#include "Creature.h"
#include "Dance.h"
#include "DanceGroup.h"
#include "GameThingWithPos.h"
#include "GroupBehaviour.h"
#include "MapCoords.h"
#include "Object.h"
#include "ObjectInfo.h"
#include "Utils.h"
#include "chlasm/GStates.h"

#ifndef VERSION_BW1W100
// BW1W120 00759890 BW1M119 0157f720
Villager* Villager::FindImmediateNeighbour()
{
	MapCoords coords = Pos;
	int       count = VILLAGER_NEIGHBOUR_SPIRAL_CELLS;
	long      spiralX = 1;
	long      spiralZ = 1;
	while (count != 0)
	{
		if (coords.InBounds() == true)
		{
			Object* obj = coords.GetFirstObjectMobile();
			while (obj != NULL)
			{
				if (obj->info->type == OBJECT_TYPE_VILLAGER && obj != this)
					return (Villager*)obj;
				obj = obj->MapChild.Get();
			}
		}
		count--;
		coords += *GUtils::Spiral(spiralX, spiralZ);
	}
	return NULL;
}
#endif

// BW1W120 00759930 BW1M119 0157f6b0
bool32_t Villager::DanceForEditingPurposes()
{
	PerformDance(dance_group->behaviour->Pos, VILLAGER_STATE_DANCE_FOR_EDITING_PURPOSES, dance_group->Action.Kind);
	return true;
}

// BW1W120 00759960 BW1M119 0157f640
bool32_t Villager::DanceButNotWorship()
{
	PerformDance(dance_group->behaviour->Pos, VILLAGER_STATE_DANCE_BUT_NOT_WORSHIP, dance_group->Action.Kind);
	return true;
}

// BW1W120 00759990 BW1M119 0157f580
bool32_t Villager::MoveToDancePos()
{
	if (dance_group.Get() == NULL)
		return false;
	if (dance_group->Moved)
	{
		MapCoords pos;
		CalculateDancePosition(*dance_group->GetParentCentre(), &pos);
		goal = pos;
	}
	return MoveToPos();
}

// BW1W120 00759a00 BW1M119 0157f430
bool32_t Villager::ControlledByCreature()
{
	if (dance_group.Get() != NULL && dance_group->Dancer != NULL)
	{
		MapCoords dancePos;
		CalculateDancePosition(dance_group->Dancer->Pos, &dancePos);
		if (Pos != dancePos)
		{
			if (Pos == dance_group->Dancer->GetArrivePos())
			{
				SetupMoveToPos(dancePos, VILLAGER_STATE_CONTROLLED_BY_CREATURE);
			}
		}
	}
	return true;
}

// BW1W120 00759a90 BW1M119 0157f220
bool32_t Villager::ExitControlledByCreature(unsigned char state)
{
	if (state == VILLAGER_STATE_IN_HAND || state == VILLAGER_STATE_FLYING || IsDeathState((VILLAGER_STATES)state))
	{
		for (LHLinkedNode<Creature*>* node = Creature::CreatureList.GetStart(); node != NULL; node = node->next.Get())
		{
			if (node->payload->ControlledVillagers.IsThisInList(this))
			{
				node->payload->ControlledVillagers.Remove(this);
				if (IsDancing())
					RemoveFromDance(true);
				break;
			}
		}
		status &= ~0x4;
		return true;
	}
	if (state == VILLAGER_STATE_CONTROLLED_BY_CREATURE || state == VILLAGER_STATE_WORSHIPPING_CREATURE ||
	    state == VILLAGER_STATE_DECIDE_WHAT_TO_DO)
	{
		return true;
	}
	return false;
}

// BW1W120 00759b80 BW1M119 0157f1b0
void Villager::SetStateAfterFinishingDance()
{
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
}
