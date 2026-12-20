#include "PlayerComputer.h"

#include <windows.h> /* For min */

#include "Citadel.h"
#include "CitadelHeart.h"
#include "Creature.h"
#include "Game.h"
#include "Object.h"
#include "Player.h"

float GComputerPlayer::FindOtherPlayerAndReturnHowMuchStuffHeIsThrowingAtMe(CPDesireNode& node)
{
	Citadel* citadel = Player->citadel.Get();
	if (citadel != NULL)
	{
		CitadelHeart* heart = citadel->heart.Get();
		if (heart != NULL)
		{
			uint32_t lastImpactTurn = heart->LastImpactTurn;
			if (lastImpactTurn != 0)
			{
				float turnsSinceImpact = GGame::g_game->GetGameTurn() - lastImpactTurn;
				if (turnsSinceImpact > 20.0f)
				{
					float desire = turnsSinceImpact * (1.0f / 600.0f);
					desire = min(desire, 1.0f);
					float result = 1.0f - desire;
					node.RelevantObject = heart;
					return result;
				}
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindOtherPlayerAndReturnHowMuchAggressiveMagicHeIsChuckingAtMe(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForPhysicalShieldSpell(CPDesireNode& node)
{
	Object* object = dynamic_cast<Object*>(node.GetParentObject());
	if (object != NULL)
	{
		if (!IsSpellAtPos(object->Pos, MAGIC_TYPE_PHYSICAL_SHIELD, 0.0f))
		{
			return min(FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_PHYSICAL_SHIELD, object->Pos) * 2.0f, 1.0f);
		}
	}
	return 0.0f;
}

float GComputerPlayer::DesireToThrowObjectToDamageCreature(Object* object)
{
	if (object->CanBeThrownByPlayer())
	{
		if (object->PhysicallyDestroysAbodes() || object->IsTree())
		{
			return object->GetWeight();
		}
	}
	return 0.0f;
}

float GComputerPlayer::DesireToThrowObjectToImpress(Object* object)
{
	if (object->CanBeThrownByPlayer())
	{
		if (!object->PhysicallyDestroysAbodes())
		{
			return object->GetImpressiveValue() + object->GetArtifactImpressiveModifier();
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::UseCreatureAsDiversionAgainstPlayer(CPDesireNode& node)
{
	return false;
}

bool32_t GComputerPlayer::ThrowRockAtCreature(CPDesireNode& node)
{
	GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	GameThing*        parentObject = node.GetParentObject();
	if (ValidateObject(object != NULL, "Nothing to throw"))
	{
		if (ValidateObject(parentObject != NULL, "No town"))
		{
			Creature* creature = parentObject->CastCreature();
			ValidateObject(creature != NULL, "No creature");
			if (creature != NULL)
			{
				LHPoint point = creature->Pos.GetLHPoint();
				if (ActionPickupObject(object))
				{
					ActionState->AddSubAction(
						PLAYER_SUB_ACTION_THROW_OBJECT_IN_HAND_AT_POS,
						PlayerSubActionArgument::CreateList(NEW(270) PlayerSubActionArgument(point)));
					return true;
				}
			}
		}
	}
	return false;
}
