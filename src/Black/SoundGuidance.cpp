#include "GameTimeConstants.h"
#include "SoundGuidance.h"

#include "ColourConstants.h" /* For White */
#include "Animal.h"
#include "DeadTree.h"
#include "GameThing.h"
#include "Game.h"
#include "GJUtils.h"
#include "Pot.h"
#include "Tree.h"

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

GGuidance::~GGuidance() {}

uint32_t GGuidance::GetTimeSinceDesiresFirstPlayedForThisThing(GameThingWithPos* thing)
{
	for (LHLinkedNode<LastThings*>* node = LastThingsList.GetStart(); node != NULL; node = node->next.Get())
	{
		LastThings* last = node->payload;
		if (last->Thing == thing)
		{
			if (GGame::g_game->data.GetGameTurn() - last->Turn > GAME_TURNS_PER_MINUTE)
			{
				last->Turn = GGame::g_game->data.GetGameTurn();
			}
			return GGame::g_game->data.GetGameTurn() - last->Turn;
		}
	}

	LastThingsList.Add(NEW(303) LastThings(thing));
	return 0;
}

GGuidance::LastThings::LastThings(GameThingWithPos* thing) : Thing(thing), Turn(GGame::g_game->data.GetGameTurn()) {}

uint32_t GameThing::GetSampleForAttack()
{
	return 0;
}

uint32_t GameThing::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_NONE;
}

uint32_t Pot::GetGuidanceResourceType()
{
	if (GetResourceType() == RESOURCE_TYPE_FOOD)
	{
		return RESOURCE_RAIN_TYPE_FOOD;
	}
	if (GetResourceType() == RESOURCE_TYPE_WOOD)
	{
		return RESOURCE_RAIN_TYPE_WOOD;
	}
	return RESOURCE_RAIN_TYPE_NONE;
}

uint32_t Animal::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_FOOD;
}

uint32_t Tree::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_WOOD;
}

uint32_t DeadTree::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_WOOD;
}

float GGuidance::GetNonInterpedHeartBeatPulseValue()
{
	return NonInterpedHeartBeatPulseValue;
}

void GGuidance::SetHeartBeatSFXFrequencyPerSecond(float frequency)
{
	HeartBeatSFXFrequencyPerSecond = frequency;
}

float GGuidance::GetInterpedHeartBeatPulseValue()
{
	return GJUtils::LinterpNoBoundsCheck(PreviousHeartBeatPulseValue, NonInterpedHeartBeatPulseValue,
	                                     GGame::g_game->TurnFraction);
}
