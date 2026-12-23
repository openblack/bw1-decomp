#include "MaxFloat.h"
#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "ReactionFunction.h"
#include "Reaction.h"
#include "ReactionDoneWhen.h" /* For struct ReactionDoneWhen */
#include "ReactionInfo.h"

#include "Alignment.h"
#include "Balance.h"
#include "Citadel.h"
#include "Dance.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "Global.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Living.h"
#include "LivingInfo.h"
#include "Map.h"
#include "MapCoords.h"
#include "MapCoordsMeters.h"
#include "Player.h"
#include "Rand.h"
#include "Spell.h"
#include "SpellShield.h"
#include "Town.h"
#include "Utils.h"
#include "WorshipSite.h"

#include <math.h>   /* For fabsf */
#include <windef.h> /* For min */

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 7)
#endif

#define REACTION_DEBUG_CATEGORY 4

#define REACTION_STEALTH_RANDOM_RANGE 1000

#define REACTION_NEAREST_WORSHIP_SITE_START_DISTANCE 9999999.0f

#ifndef VERSION_BW1W100
// BW1W120 006e4840 BW1M119 null
void SetStealthAllReactionsInitiatedByObject(GameThingWithPos* initiating_object);
// BW1W120 006e4930 BW1M119 null
bool32_t HasReactionOfTypeInitiatedByObject(GameThingWithPos* initiating_object, uint8_t reaction, GPlayer* player);
#endif

ReactionInfo GInfoArrays::ReactionInfos[NUM_REACTION_FUNCTIONS];

ReactionFunction Living::ReactionFunctionArray[NUM_REACTION_FUNCTIONS] = {
	{"FleeFromObject", false, false, false, &Living::SetupFleeFromObject, &Living::FleeFromObjectPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"LookAtStaticObject", true, false, false, &Living::SetupLookAtObject, &Living::LookAtObjectPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"FollowObject", false, false, false, &Living::SetupFollowObject, &Living::FollowObjectPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"FleeFromSpell", false, false, false, &Living::SetupFleeFromObject, &Living::FleeFromSpellPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"LookAtSpell", false, false, false, &Living::SetupLookAtSpell, &Living::LookAtSpellPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"FollowSpell", false, false, false, &Living::SetupFollowObject, &Living::FollowSpellPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToCreature", false, false, false, &Living::SetupReactToCreature, &Living::ReactToCreaturePriority,
     &Living::NumGameTurnsToReactToCreatureFunction, &Living::NumGameTurnsBeforeReactingAgainToCreatureFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToFood", false, false, false, &Living::SetupReactToFood, &Living::ReactToFoodPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction,
     &Reaction::ImpressiveMultiplierForTownDesire, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToMagicTree", false, false, false, &Living::SetupReactToMagicTree, &Living::ReactToMagicTreePriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToFlyingObject", false, false, false, &Living::SetupReactToFlyingObject,
     &Living::ReactToFlyingObjectPriority, &Living::StandardNumGameTurnsToReactFunction,
     &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToFire", false, true, false, &Living::SetupReactToFire, &Living::ReactToFirePriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToBall", false, false, false, &Living::SetupReactToBall, &Living::ReactToBallPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToWood", false, false, false, &Living::SetupReactToWood, &Living::ReactToWoodPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingToWoodAgainFunction,
     &Reaction::ImpressiveMultiplierForTownDesire, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToShield", false, false, false, &Living::SetupReactToMagicShield, &Living::ReactToMagicShieldPriority,
     &Living::NumGameTurnsToReactToShieldFunction, &Living::NumGameTurnsBeforeReactingToShieldAgainFunction, NULL,
     &Reaction::ShieldGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToGift", false, false, false, &Living::SetupReactToCreatureGift, &Living::ReactToCreatureGiftPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToBuilding", true, false, false, &Living::SetupReactToNewBuilding, &Living::ReactToNewBuildingPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToHandPickUp", true, false, false, &Living::SetupReactToHandPickUp, &Living::ReactToHandPickUpPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToHandUsingTotem", true, false, false, &Living::SetupReactToHandUsingTotem,
     &Living::ReactToHandUsingTotemPriority, &Living::StandardNumGameTurnsToReactFunction,
     &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToObjectCrushed", true, false, false, &Living::SetupReactToObjectCrushed,
     &Living::ReactToObjectCrushedPriority, &Living::StandardNumGameTurnsToReactFunction,
     &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToFight", true, false, false, &Living::SetupReactToFight, &Living::ReactToFightPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToTeleport", false, false, false, &Living::SetupReactToTeleport, &Living::ReactToTeleportPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"LookAtNiceSpell", true, false, false, &Living::SetupLookAtNiceSpell, &Living::LookAtNiceSpellPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToHandPuttingStuffInStoragePit", true, false, false, &Living::SetupReactToHandPuttingStuffInStoragePit,
     &Living::ReactToHandPuttingStuffInStoragePitPriority, &Living::StandardNumGameTurnsToReactFunction,
     &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToDeath", true, false, false, &Living::SetupReactToDeath, &Living::ReactToDeathPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToDisciple", true, false, false, &Living::SetupReactToDroppedByHand, &Living::ReactToDroppedByHandPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToFainting", true, false, false, &Living::SetupReactToFainting, &Living::ReactToFaintingPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToConfused", true, false, false, &Living::SetupReactToConfused, &Living::ReactToConfusedPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToFallingTree", true, false, false, &Living::SetupReactToFallingTree, &Living::ReactToFallingTreePriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"FleeFromPredator", false, true, false, &Living::SetupFleeFromPredator, &Living::FleeFromPredatorPriority,
     &Living::NumGameTurnsToReactToPredatorFunction, &Living::NumGameTurnsBeforeReactingAgainToPredatorFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToCrowd", true, false, false, &Living::SetupReactToCrowd, &Living::ReactToCrowdPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToBreeder", false, false, false, &Living::SetupReactToBreeder, &Living::ReactToBreederPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToTownCelebration", true, false, false, &Living::SetupReactToTownCelebration,
     &Living::ReactToTownCelebrationPriority, &Living::StandardNumGameTurnsToReactFunction,
     &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToVillagerInHand", true, false, false, &Living::SetupReactToVillagerInHand,
     &Living::ReactToVillagerInHandPriority, &Living::StandardNumGameTurnsToReactFunction,
     &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToBurningObjectInHand", false, false, false, &Living::SetupReactToBurningObjectInHand,
     &Living::ReactToBurningObjectInHandPriority, &Living::NumGameTurnsToReactToBurningObjectFunction,
     &Living::NumGameTurnsBeforeReactingAgainToBurningObjectFunction, NULL, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToMagicWaterPuttingOutFire", true, false, true, NULL, NULL, NULL,
     &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToMagicShieldStruck", true, true, false, &Living::SetupReactToMagicShieldStruck,
     &Living::ReactToMagicShieldStruckPriority, &Living::StandardNumGameTurnsToReactFunction,
     &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToMagicShieldDestroyed", false, false, false, &Living::SetupReactToMagicShieldDestroyed,
     &Living::ReactToMagicShieldDestroyedPriority, &Living::StandardNumGameTurnsToReactFunction,
     &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToImpressiveSpell", false, false, false, &Living::SetupLookAtNiceSpell, &Living::LookAtNiceSpellPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToScaffold", true, false, false, &Living::SetupLookAtObject, &Living::ReactToScaffoldPriority,
     &Living::StandardNumGameTurnsToReactFunction, &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL,
     &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
	{"ReactToMissionary", false, false, true, NULL, NULL, NULL,
     &Living::StandardNumGameTurnsBeforeReactingAgainFunction, NULL, &Reaction::StandardGetPosFunction,
     &Reaction::StandardModifyAlignmentFunction},
	{"ReactToFightWon", true, false, true, NULL, NULL, NULL, &Living::StandardNumGameTurnsBeforeReactingAgainFunction,
     NULL, &Reaction::StandardGetPosFunction, &Reaction::StandardModifyAlignmentFunction},
};

Reaction* Reaction::CurrentReaction;

Reaction::Reaction(GameThingWithPos* initiating_object, uint8_t reaction, GPlayer* reaction_player)
{
	InitiatingObject = initiating_object;
	type = (REACTION)reaction;
	Stealth = false;
	ReactionDance = NULL;
	GGame::g_game->GameLists.reactions.AddToFirst(this);
	GameTurnStarted = 0;
	Active = true;
	ShuttingDown = false;
	player = reaction_player;
	if (GetInfo()->WhetherReactionGrows)
	{
		Radius = 1.0f;
	}
	else
	{
		Radius = GetInfo()->MaxReactionDistance;
	}
}

Reaction::~Reaction()
{
	if (CurrentReaction == this)
	{
		CurrentReaction = CurrentReaction->next;
	}
}

void Reaction::ToBeDeleted(bool32_t delete_now)
{
	Spell* spell = dynamic_cast<Spell*>(InitiatingObject);
	if (spell != NULL)
	{
		spell->SpellReaction.Clear();
	}
	if (CurrentReaction == this)
	{
		CurrentReaction = CurrentReaction->next;
	}
	if (ReactionDance.Get() != NULL)
	{
		ReactionDance->ToBeDeleted(0);
	}
	GGame::g_game->GameLists.reactions.Remove(this);
	GameThing::ToBeDeleted(delete_now);
}

void Reaction::ProcessReactions()
{
	GGlobal::Global.debug.SetMessage(REACTION_DEBUG_CATEGORY, "NumReactions: %d",
	                                 GGame::g_game->GameLists.reactions.count);
	GGlobal::Global.debug.SetMessage(REACTION_DEBUG_CATEGORY, GGameInfo::Info.IsVisualNight() ? "Night" : "Day");
	const MapCoords& pos = GGame::g_game->MyInterface()->status->Pos;
	Citadel*         citadel = pos.GetNearestCitadel(MaxFloat);
	WorshipSite*     nearestSite = NULL;
	float            nearestDistance = REACTION_NEAREST_WORSHIP_SITE_START_DISTANCE;
	if (citadel != NULL)
	{
		for (int i = 0; i < MAX_WORSHIP_SITES; i++)
		{
			if (citadel->WorshipSites[i] != NULL)
			{
				float distance = GUtils::GetDistanceInMetres(&pos, &citadel->WorshipSites[i]->Pos);
				if (distance < nearestDistance)
				{
					nearestSite = citadel->WorshipSites[i];
					nearestDistance = distance;
				}
			}
		}
		if (nearestSite != NULL)
		{
			GGlobal::Global.debug.SetMessage(REACTION_DEBUG_CATEGORY, "WorshipSiteAngle: %.2f",
			                                 nearestSite->GetAngleFromCitadel());
		}
	}
	if (GGlobal::Global.ReactionsEnabled)
	{
		Reaction* next;
		for (Reaction* reaction = GGame::g_game->GameLists.reactions.head; reaction != NULL; reaction = next)
		{
			next = reaction->next;
			if (reaction->InitiatingObject->IsAvailable() == false)
			{
				reaction->ToBeDeleted(0);
				if (CurrentReaction == reaction)
				{
					CurrentReaction = NULL;
				}
			}
#ifdef VERSION_BW1WCI
			else if (reaction->type == REACTION_REACT_TO_TELEPORT)
			{
				reaction->Process();
			}
#endif
		}
		if (CurrentReaction == NULL)
		{
			CurrentReaction = GGame::g_game->GameLists.reactions.head;
		}
		else
		{
			CurrentReaction = CurrentReaction->next;
			if (CurrentReaction == NULL)
			{
				CurrentReaction = GGame::g_game->GameLists.reactions.head;
			}
		}
		if (CurrentReaction != NULL)
		{
			CurrentReaction->Process();
		}
	}
}

void Reaction::Process()
{
	if (InitiatingObject->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE)
	{
		RemoveAllReactionsInitiatedByObject(InitiatingObject);
		return;
	}
	if (GetInfo()->WhetherReactionGrows)
	{
		Radius += GetInfo()->ReactionGrowthPerGameTurn;
	}
	if (Living::ReactionFunctionArray[type].TimeLimited && GameTurnStarted > 0 &&
	    GGame::g_game->data.GameTurn - GameTurnStarted >
	        GInfoArrays::ReactionInfos[type].NumGameTurnsForNormalThingsToReact)
	{
		ShutDown();
		return;
	}
	if (Active)
	{
		SpreadReaction(GetPos(), GUtils::GetMapCellSpiralSizeFromRadius(GetRadius()), type, InitiatingObject, this);
	}
}

Reaction* Reaction::CreateReaction(GameThingWithPos* initiating_object, uint8_t reaction, GPlayer* reaction_player,
                                   bool32_t start_now)
{
	Reaction* newReaction = NULL;
	if (reaction != REACTION_NONE)
	{
		newReaction = NEW(271) Reaction(initiating_object, reaction, reaction_player);
		SpreadReaction(newReaction->GetPos(), GUtils::GetMapCellSpiralSizeFromRadius(newReaction->GetRadius()),
		               reaction, initiating_object, newReaction);
		if (start_now)
		{
			newReaction->GameTurnStarted = GGame::g_game->data.GameTurn;
		}
	}
	return newReaction;
}

void Reaction::SpreadReaction(const MapCoords& pos, uint16_t spiral_size, uint8_t reaction,
                              GameThingWithPos* initiating_object, Reaction* spreading_reaction)
{
	MapCoords cell = pos;
	long      spiralX;
	long      spiralZ;
	int       count = (int)(initiating_object->GetReactionPower() * spiral_size);
	spiralX = 1;
	spiralZ = 1;
	for (; count != 0; count--, cell += *GUtils::Spiral(spiralX, spiralZ))
	{
		if (cell.InBounds())
		{
			float distance = GUtils::GetDistanceInMetres(&pos, &cell);
			if (distance <= spreading_reaction->GetRadius())
			{
				if (GGlobal::Global.debug.ShowReactions)
				{
					LH3DColor color(0xff, 0x00, 0x00, 0xff);
					cell.ShowMapCell(&color);
				}
				if (spreading_reaction->Stealth == true)
				{
					Object* object = cell.ToMap()->FirstObjectMobile;
					Living* living = dynamic_cast<Living*>(object);
					if (living != NULL && living != initiating_object)
					{
						if (GAME_RAND(310, REACTION_STEALTH_RANDOM_RANGE) >
						    spreading_reaction->GetInfo()->StealthRandomChance)
						{
							continue;
						}
						spreading_reaction->Stealth = false;
					}
				}
				ApplyReactionToLivingObjectsAtSquare(cell.MapX(), cell.MapZ(), initiating_object, spreading_reaction,
				                                     reaction);
			}
		}
	}
}

void Living::StartReacting(REACTION reaction, GameThingWithPos* thing, Reaction* new_reaction)
{
	(this->*Living::ReactionFunctionArray[reaction].SetupFunction)(thing, new_reaction);
}

void Reaction::ApplyReactionToLivingObjectsAtSquare(long x, long z, GameThingWithPos* initiating_object,
                                                    Reaction* spreading_reaction, uint8_t reaction)
{
	MapCell* cell = GGame::g_game->map.ToMap(x, z);
	REACTION reactionType = (REACTION)reaction;
	for (Object* object = cell->FirstObjectMobile; object != NULL; object = object->GetMapChild(*cell))
	{
		Living* living = dynamic_cast<Living*>(object);
		if (living != NULL && living->IsAvailableForReaction(reactionType) &&
		    !SpellShield::IsThingShieldedFromReactionInitiator(living, initiating_object))
		{
			float    distance = (fabsf(living->Pos.MetersX() - spreading_reaction->InitiatingObject->Pos.MetersX()) +
			                     fabsf(living->Pos.MetersZ() - spreading_reaction->InitiatingObject->Pos.MetersZ())) *
			                    0.5f;
			uint32_t turnsBeforeReactingAgain =
				(living->*Living::ReactionFunctionArray[reactionType].NumGameTurnsBeforeReactingAgainFunction)(
					initiating_object, reactionType, distance);
			if (living->IsAvailableForBeliefButNotReaction(reactionType))
			{
				if (living->CheckIfIShouldReact(spreading_reaction->type, turnsBeforeReactingAgain))
				{
					living->UpdateHowImpressed(spreading_reaction, 1);
				}
				return;
			}
			if (living->reaction.Get() == NULL)
			{
				if (spreading_reaction->Priority(living, distance, NULL) > 0 &&
				    living->CheckIfIShouldReact(spreading_reaction->type, turnsBeforeReactingAgain))
				{
					if (spreading_reaction->GameTurnStarted == 0)
					{
						spreading_reaction->GameTurnStarted = GGame::g_game->data.GameTurn;
					}
					living->StartReacting(reactionType, initiating_object, spreading_reaction);
				}
			}
			else
			{
				JustMapXZ reactionPos(living->GetReaction()->GetPos());
				float     reactionDistance = GUtils::GetDistanceInMetres(living->Pos, reactionPos);
				float currentPriority = living->GetReaction()->Priority(living, reactionDistance, spreading_reaction);
				float newPriority = spreading_reaction->Priority(living, distance, NULL);
				if (spreading_reaction->type != living->GetReaction()->type ||
				    (Living::ReactionFunctionArray[spreading_reaction->type].CanSwitchToSameType &&
				     living->reaction.Get() != spreading_reaction))
				{
					if (currentPriority < newPriority)
					{
						float secondsNeeded = max(REACTION_MIN_SECONDS_BEFORE_SWITCH,
						                          currentPriority / newPriority * REACTION_PRIORITY_RATIO_SCALE -
						                              REACTION_PRIORITY_RATIO_OFFSET);
						float secondsReacting = (GGame::g_game->data.GameTurn -
						                         living->GetGameTurnReactionStarted(living->reaction->type)) /
						                        GGameInfo::Info.NumGameTicksPerSecond();
						if (secondsReacting >= secondsNeeded ||
						    (secondsReacting >= REACTION_MIN_SECONDS_BEFORE_INTERRUPT &&
						     living->reaction->type == REACTION_REACT_TO_HAND_PICK_UP))
						{
							living->SetReactionDoneWhen(reactionType);
							living->reaction->ReactingLivings.Remove(living);
							living->StartReacting(reactionType, initiating_object, spreading_reaction);
						}
					}
				}
			}
		}
	}
}

bool32_t Living::CheckIfIShouldReact(REACTION reaction, unsigned long min_game_turns)
{
	LHLinkedNode<ReactionDoneWhen*>* previous = NULL;
	LHLinkedNode<ReactionDoneWhen*>* next;
	for (LHLinkedNode<ReactionDoneWhen*>* node = reaction_done_when.Head.Get(); node != NULL; node = next)
	{
		ReactionDoneWhen* done = node->payload;
		if (done->ReactionType == reaction)
		{
			if (GGame::g_game->data.GameTurn - done->GameTurn > min_game_turns)
			{
				done->GameTurn = GGame::g_game->data.GameTurn;
				return true;
			}
			return false;
		}
		next = node->next.Get();
		if (GGame::g_game->data.GameTurn - done->GameTurn > LIVING_REACTION_FORGET_TURNS)
		{
			reaction_done_when.Remove(node, previous);
		}
		else
		{
			previous = node;
		}
	}
	reaction_done_when.Add(NEW(443) ReactionDoneWhen(reaction, GGame::g_game->data.GameTurn));
	return true;
}

void Living::SetReactionDoneWhen(REACTION reaction)
{
	for (LHLinkedNode<ReactionDoneWhen*>* node = reaction_done_when.Head.Get(); node != NULL; node = node->next.Get())
	{
		ReactionDoneWhen* done = node->payload;
		if (done->ReactionType == reaction)
		{
			done->GameTurn = GGame::g_game->data.GameTurn;
			return;
		}
	}
	reaction_done_when.Add(NEW(462) ReactionDoneWhen(reaction, GGame::g_game->data.GameTurn));
}

MapCoords Reaction::GetPos()
{
	MapCoords (Reaction::*getPos)() = Living::ReactionFunctionArray[type].GetPosFunction;
	return (this->*getPos)();
}

uint8_t Reaction::Priority(const Living* living, float distance, Reaction* current_reaction) const
{
	if (((const GLivingInfo*)living->info)->IsReacting[type] != false)
	{
		float maxDistance = GInfoArrays::ReactionInfos[type].MaxReactionDistance;
		if (distance <= maxDistance)
		{
			uint8_t (Living::*priorityFunction)(Reaction*, Reaction*) =
				Living::ReactionFunctionArray[type].PriorityFunction;
			float priority = (float)(((Living*)living)->*priorityFunction)((Reaction*)this, current_reaction);
			float importance = GetInfo()->HowImportantIsDistance;
			float result = (importance * ((maxDistance - distance) / maxDistance) * 0.5f + 1.0f) * priority;
			return (uint8_t)min(result, REACTION_PRIORITY_MAX);
		}
	}
	return 0;
}

ReactionInfo* Reaction::GetInfo() const
{
	return &GInfoArrays::ReactionInfos[type];
}

void Reaction::ShutDown()
{
	ShuttingDown = true;
	while (ReactingLivings.GetSize() != 0)
	{
		ReactingLivings.head->value->StopReactingAndSetState();
	}
	ToBeDeleted(0);
}

void Reaction::RemoveAllReactionsInitiatedByObject(GameThingWithPos* initiating_object)
{
	Reaction* next;
	for (Reaction* reaction = GGame::g_game->GameLists.reactions.head; reaction != NULL; reaction = next)
	{
		next = reaction->next;
		if (reaction->InitiatingObject == initiating_object)
		{
			reaction->ShutDown();
		}
	}
}

void Reaction::RemoveAllReactionsOfTypeInitiatedByObject(GameThingWithPos* initiating_object, REACTION reaction)
{
	Reaction* next;
	for (Reaction* walker = GGame::g_game->GameLists.reactions.head; walker != NULL; walker = next)
	{
		next = walker->next;
		if (walker->InitiatingObject == initiating_object && reaction == walker->type)
		{
			walker->ShutDown();
		}
	}
}

void Reaction::SetActiveAllReactionsInitiatedByObject(GameThingWithPos* initiating_object, bool32_t active)
{
	Reaction* next;
	for (Reaction* reaction = GGame::g_game->GameLists.reactions.head; reaction != NULL; reaction = next)
	{
		next = reaction->next;
		if (reaction->InitiatingObject == initiating_object)
		{
			reaction->Active = active;
		}
	}
}

void Reaction::DisableReactionsWhenInitiatorInHand(GameThingWithPos* initiating_object)
{
	Reaction* next;
	for (Reaction* reaction = GGame::g_game->GameLists.reactions.head; reaction != NULL; reaction = next)
	{
		next = reaction->next;
		if (reaction->InitiatingObject == initiating_object &&
		    reaction->GetInfo()->WhetherReactionFinishesIfInitiatorInHand)
		{
			reaction->Active = false;
		}
	}
}

void Reaction::SetInitiatingObject(GameThingWithPos* initiating_object)
{
	InitiatingObject = initiating_object;
}

#ifndef VERSION_BW1W100
void SetStealthAllReactionsInitiatedByObject(GameThingWithPos* initiating_object)
{
	Reaction* next;
	for (Reaction* reaction = GGame::g_game->GameLists.reactions.head; reaction != NULL; reaction = next)
	{
		next = reaction->next;
		if (reaction->InitiatingObject == initiating_object)
		{
			reaction->Stealth = true;
		}
	}
}
#endif

Reaction* Reaction::GetReactionInitiatedByObject(GameThingWithPos* initiating_object)
{
	for (Reaction* reaction = GGame::g_game->GameLists.reactions.head; reaction != NULL; reaction = reaction->next)
	{
		if (reaction->InitiatingObject == initiating_object)
		{
			return reaction;
		}
	}
	return NULL;
}

float Reaction::GetDefaultReactionMultiplier(Living* living)
{
	if (Living::ReactionFunctionArray[type].ImpressiveMultiplierFunction != NULL)
	{
		return (this->*Living::ReactionFunctionArray[type].ImpressiveMultiplierFunction)(living);
	}
	return GetInfo()->DefaultReactionImpressiveMultiplier;
}

float Reaction::ImpressiveMultiplierForTownDesire(Living* living)
{
	Town* town = living->GetTown();
	if (town != NULL)
	{
		TOWN_DESIRE_INFO desire = GetInfo()->CorrespondingTownDesire;
		if (desire != TOWN_DESIRE_INFO_NONE)
		{
			return town->desire.Desire[desire] + town->desire.DesireBoost[desire] + town->desire.DesireCheat[desire];
		}
	}
	return 1.0f;
}

#ifndef VERSION_BW1W100
bool32_t HasReactionOfTypeInitiatedByObject(GameThingWithPos* initiating_object, uint8_t reaction, GPlayer* player)
{
	for (Reaction* current = GGame::g_game->GameLists.reactions.head; current != NULL; current = current->next)
	{
		if (current->InitiatingObject == initiating_object && current->type == reaction &&
		    current->GetPlayer() == player)
		{
			return true;
		}
	}
	return false;
}
#endif

template <class T> static inline void LoadPtr(GameOSFile& file, T& ptr)
{
	file.ReadPtr((GameThing**)&ptr);
}

static inline void ReadSafe(GameOSFile& file, LHDynamicStack<Living*>& stack)
{
	if (file.ReadEnabled)
	{
		long count;
		file.ReadIt(count);
		while (count > 0)
		{
			Living* living;
			file.ReadSafe((GameThing*&)living);
			stack.Push(living);
			count--;
		}
	}
}

static inline void WriteSafe(GameOSFile& file, LHDynamicStack<Living*>& stack)
{
	if (file.WriteEnabled)
	{
		int      written = 0;
		uint32_t count = stack.GetSize();
		file.WriteIt(stack.GetSizeRef());
		for (long i = stack.GetSize() - 1; i >= 0; i--)
		{
			if (++written > (int)count)
			{
				file.WriteEnabled = false;
			}
			if (!file.WriteEnabled)
			{
				break;
			}
			Living* living = stack.GetNthMember(i);
			file.WriteSafe((GameThing* const&)living);
		}
	}
}

bool32_t Reaction::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WritePtr(InitiatingObject);
		WriteSafe(file, ReactingLivings);
		file.WriteIt(Stealth);
		file.WriteIt(type);
		file.WritePtr(ReactionDance.Get());
		file.WriteIt(GameTurnStarted);
		file.WriteIt(Active);
		file.WritePtr(player);
		file.WriteIt(Radius);
		return true;
	}
	return false;
}

bool32_t Reaction::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		LoadPtr(file, InitiatingObject);
		ReadSafe(file, ReactingLivings);
		LoadIt(file, Stealth);
		LoadIt(file, type);
		LoadPtr(file, ReactionDance);
		LoadIt(file, GameTurnStarted);
		LoadIt(file, Active);
		LoadPtr(file, player);
		LoadIt(file, Radius);
		return true;
	}
	return false;
}

MapCoords Reaction::StandardGetPosFunction()
{
	return InitiatingObject->Pos;
}

MapCoords Reaction::ShieldGetPosFunction()
{
	return InitiatingObject->GetSpellCastPos();
}

void Reaction::StandardModifyAlignmentFunction(Living* living)
{
	if (GetPlayer() != NULL && living != NULL)
	{
		float            change = GetInfo()->AlignmentModifier;
		Town*            town = living->GetTown();
		TOWN_DESIRE_INFO desire = GetInfo()->CorrespondingTownDesireForAlignment;
		if (town != NULL && desire != TOWN_DESIRE_INFO_NONE)
		{
			change *= town->GetRawDesire(desire);
		}
		GPlayer* reactionPlayer = GetPlayer();
		reactionPlayer->alignment->UpdateFromReaction(this, change);
	}
}

GBaseInfo* ReactionInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = NUM_REACTION_FUNCTIONS;
	return GInfoArrays::ReactionInfos;
}
