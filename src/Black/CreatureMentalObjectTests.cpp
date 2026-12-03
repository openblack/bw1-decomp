#include "MaxFloat.h"

const float MinimumUsefulness = 0.1f;

#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"

#include "ColourConstants.h" /* For White */

#include "Creature.h"           /* For Creature */
#include "CreatureAgenda.h"     /* For CreatureAgenda */
#include "CreatureActionInfo.h" /* For CreatureActionInfo */
#include "CreatureDesireTableEntry.h"
#include "CreatureMental.h"
#include "CreatureMentalBelief.h"
#include "CreaturePhysical.h"
#include "Player.h"
#include "Villager.h"
#include "VillagerStateTableInfo.h"
#include "Creature3D.h"
#include "Utils.h"
#include "Map.h"
#include "Scaffold.h"
#include "Influence.h"
#include "MobileStatic.h"
#include "MobileStaticInfo.h"
#include "Tree.h"
#include "Citadel.h"
#include "Totem.h"
#include "TotemStatue.h"
#include "MultiMapFixed.h"
#include "Abode.h" /* For Abode */
#include "Town.h"  /* For Town */
#include "OneOffSpellSeed.h"
#include "StoragePit.h"
#include "MagicFood.h"
#include "Animal.h"
#include "WorshipSite.h"
#include "Field.h"

#define OBJECT_MAX_PICK_UP_WEIGHT_RATIO  0.8f
#define CITADEL_BRING_BACK_MIN_DISTANCE  45.0f
#define CREATURE_STOMP_MAX_HEIGHT_RATIO  4.0f
#define CREATURE_TOWN_IMPRESSED_BELIEF   0.5f
#define CREATURE_POO_MIN_OBJECT_HEIGHT   1.5f
#define CREATURE_BRING_HOME_MIN_DISTANCE 50.0f
#define ABODE_STOMP_HEIGHT_RATIO         0.25f
#define CREATURE_SCARE_DISTANCE_RATIO    8.0f
#define MIN_BREEDERS_IN_TOWN             3
#define TREE_PLANNED_FOREST_MIN_DISTANCE 20.0f
#define VILLAGER_IMPRESS_DISTANCE        200.0f
#define VILLAGER_FAR_FROM_HOME_DISTANCE  40.0f
#define STORAGE_PIT_NEAR_RADIUS_RATIO    1.1f
#ifdef VERSION_BW1WCI
#define CREATURE_HUNGER_TOWN_MIN_ENERGY 0.2f
#endif

// BW1W120 004e4b80 BW1M119 null
// BW1WCI 004f53a0 BW1MCI119 null
bool32_t __stdcall UnreferencedTrueFunction(Creature* creature);

const float StompHeightRatio = 0.2f;
const float ThrowWeightRatio = 0.8f;
#ifndef VERSION_BW1W100
const float HealMaximumLife = 0.7f;

inline float GetHealMaximumLife()
{
	return HealMaximumLife;
}
#endif

bool32_t CreatureMental::IsObjectSuitableAsActivityObject(CREATURE_DESIRES desire, GameThingWithPos* object)
{
	if (desire != ANY_CREATURE_DESIRE && desire == CREATURE_DESIRE_ANGER && AvoidOwnPlayersThingsWhenAngry &&
	    object->GetPlayer() == creature.Get()->GetPlayer())
	{
		return false;
	}
	if (object == creature.Get())
	{
		return false;
	}
	return object->IsSuitableForCreatureActivity();
}

bool32_t CreatureMental::IsObjectSuitableForDesire(CreatureBelief* belief, CREATURE_DESIRES desire)
{
	if (belief == NULL || belief->HasNavigationBeenBlockedRecently() ||
	    creature.Get()->IsPosOutsideConfinedArea(belief->Pos))
	{
		return false;
	}
	GameThingWithPos* object = belief->Pointer;
	if (object->GameThing::Flags & GAME_THING_FLAG_DEAD)
	{
		return false;
	}
	if (
#ifdef VERSION_BW1WCI
		creature.Get()->physical->GetEnergy() > CREATURE_HUNGER_TOWN_MIN_ENERGY &&
#endif
		desire == CREATURE_DESIRE_HUNGER && object->GetTown() != NULL)
	{
		CreatureBelief* townBelief = AddBeliefAboutObject(creature.Get(), object->GetTown());
		if (GetActivityObjectUsefulness(townBelief, CREATURE_DESIRE_COMPASSION) > MinimumUsefulness)
		{
			return false;
		}
	}
	if (!object->IsSuitableForCreatureAction())
	{
		return false;
	}
	if (CreatureDesireTableEntry::Table[desire].IsValidObjectToActOn != NULL &&
	    !(object->*CreatureDesireTableEntry::Table[desire].IsValidObjectToActOn)(creature.Get()))
	{
		return false;
	}
	return true;
}

bool32_t CreatureMental::IsObjectSuitableForAction(GameThingWithPos* object, CREATURE_ACTION action)
{
	return agenda.IsObjectSuitableForAction(object, action);
}

bool32_t CreatureMental::IsObjectSuitableToUse(CreatureBelief* belief, CREATURE_ACTION action)
{
	if (belief->HasNavigationBeenBlockedRecently() || creature.Get()->IsPosOutsideConfinedArea(belief->Pos))
	{
		return false;
	}
	GameThingWithPos* object = belief->Pointer;
	if (object->IsSuitableForCreatureAction() && agenda.IsObjectSuitableToBeUsedByAction(object, action))
	{
		return true;
	}
	return false;
}

bool32_t CreatureAgenda::IsObjectSuitableForAction(GameThingWithPos* object, CREATURE_ACTION action)
{
	if (CreatureActionInfo::g_CreatureActionInfos[action].ExcludesCarriedObject &&
	    object == creature->physical->GetObjectCarried())
	{
		return false;
	}
	if (ActionTable[action].IsValidObjectToActOn == NULL)
	{
		return true;
	}
	return (object->*ActionTable[action].IsValidObjectToActOn)(creature);
}

bool32_t CreatureAgenda::IsObjectSuitableToBeUsedByAction(GameThingWithPos* object, CREATURE_ACTION action)
{
	if (ActionTable[action].IsValidObjectToUse == NULL)
	{
		return object->CanBePickedUpByCreature(creature);
	}
	bool32_t isValidToUse = (object->*ActionTable[action].IsValidObjectToUse)(creature);
	bool32_t isValidToUseToo;
	if (ActionTable[action].IsValidObjectToUseToo != NULL)
	{
		isValidToUseToo = (object->*ActionTable[action].IsValidObjectToUseToo)(creature);
	}
	else
	{
		isValidToUseToo = true;
	}
	if (isValidToUse && isValidToUseToo)
	{
		return true;
	}
	return false;
}

bool32_t Object::CanBePickedUpByCreatureIgnoringWhetherItIsInTheMap(Creature* creature)
{
	if (creature->GetInterfaceStatusLeashOn() != NULL && creature->GetObjectWhichLeashIsAttachedTo() == this)
	{
		return false;
	}
	float creatureRadius = creature->Get2DRadius();
	float objectRadius = Get2DRadius();
	float maxRange = creature->physical->Creature3d->CalculateMaximumActionRange(LH3D_CREATURE_STATE_PICKING_UP);
	float weight = GetWeight();
	float maxWeight = creature->MaximumPickUpWeight();
	if (objectRadius + creatureRadius <= maxRange && weight <= maxWeight)
	{
		return CanBePickedUp();
	}
	Villager* villager = dynamic_cast<Villager*>(this);
	return false;
}

#ifdef VERSION_BW1WCI
bool32_t Living::CanBePickedUpByCreature(Creature* creature)
{
	return Object::CanBePickedUpByCreature(creature) ||
	       ((Flags & GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP) == GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP &&
	        (creature->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT));
}

#endif
bool32_t Object::CanBePickedUpByCreature(Creature* creature)
{
	if (creature != NULL && creature->GetPlayer() != NULL && creature->GetPlayer()->type == PLAYER_TYPE_COMPUTER &&
	    !(creature->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) && IsInScript())
	{
		return false;
	}
	if (IsTownArtifact())
	{
		return false;
	}
	if (IsVillager(NULL))
	{
		Villager* villager = dynamic_cast<Villager*>(this);
		if (villager != NULL && villager->GetFinalState() == VILLAGER_STATE_WORSHIPPING_AT_WORSHIP_SITE &&
		    villager->GetPlayer() == creature->GetPlayer())
		{
			return false;
		}
	}
	if (!IsObjectInMap() && creature->physical->GetObjectCarried() != this)
	{
		return false;
	}
	return CanBePickedUpByCreatureIgnoringWhetherItIsInTheMap(creature);
}

bool32_t Object::CanBeStrokedByCreature(Creature* creature)
{
	if (GetLife() < 1.0f && CanBePickedUpByCreature(creature))
	{
		return true;
	}
	return false;
}

bool32_t Object::CanBeInspectedByCreature(Creature* creature)
{
	return info->CanCreatureInspectMe != 0;
}

bool32_t Villager::IsDoingSomethingInteresting(Creature* creature)
{
	CREATURE_ACTION_KNOWN_ABOUT knownAbout = GVillagerStateTableInfo::Infos[GetTopState()].ActionKnownAbout;
	if (knownAbout != CREATURE_ACTION_KNOWN_ABOUT_NONE &&
	    !creature->mind->ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_NORMAL, knownAbout))
	{
		return true;
	}
	return false;
}

bool32_t Object::CanBeBroughtBackToCitadel(Creature* creature)
{
	if (CanBePickedUpByCreature(creature) && info->CanCreatureBringMeBackToTheCitadel)
	{
		GameThingWithPos* heart = creature->mind->CitadelHeartBelief->Pointer;
		if (GUtils::GetDistanceInMetres(Pos, heart->Pos) > CITADEL_BRING_BACK_MIN_DISTANCE)
		{
			return true;
		}
	}
	return false;
}

bool32_t Object::CanBeStompedOnByCreature(Creature* creature)
{
	if (IsObjectInMap())
	{
		float creatureHeight = creature->physical->Creature3d->GetStandingHeight();
		if (GetHeight() < StompHeightRatio * creatureHeight)
		{
			return true;
		}
	}
	return false;
}

bool32_t Creature::CanBeStompedOnByCreature(Creature* creature)
{
	float heightRatio = creature->GetHeight() / GetHeight();
	if (Object::CanBeStompedOnByCreature(creature) &&
	    (heightRatio > CREATURE_STOMP_MAX_HEIGHT_RATIO ||
	     CreatureActionInfo::g_CreatureActionInfos[mind->agenda.CurrentPlan.creature_action].IsRecoveryAction))
	{
		return true;
	}
	return false;
}

bool32_t Object::CanBeThrownByCreature(Creature* creature)
{
	return GetHeight() < creature->MaximumPickUpWeight() * ThrowWeightRatio;
}

float Creature::MaximumPickUpWeight()
{
	return GetWeight() * OBJECT_MAX_PICK_UP_WEIGHT_RATIO;
}

bool32_t Object::CanBePutInAStoragePit(Creature* creature)
{
	MapCell* cell = Pos.ToMap();
	for (Object* object = cell->FirstObjectFixed; object != NULL; object = object->GetMapChild(*cell))
	{
		if (dynamic_cast<StoragePit*>(object) != NULL)
		{
			return false;
		}
	}
	return true;
}

bool32_t Object::CanBePutInFoodPile(Creature* creature)
{
	if (CanBePickedUp() && info->FoodValue > 0.0f && info->type != OBJECT_TYPE_VILLAGER)
	{
		return true;
	}
	return false;
}

bool32_t Object::CanBePutInWoodPile(Creature* creature)
{
	if (CanBePickedUp() && (float)info->WoodValue > 0.0f)
	{
		return true;
	}
	return false;
}

bool32_t Villager::DoesVillagerBelongToATownWhichIsAlreadyImpressed(Creature* creature)
{
	Town* town = GetTown();
	if (town != NULL && creature->owner != NULL &&
	    town->belief.GetBeliefInPlayer(creature->owner) > CREATURE_TOWN_IMPRESSED_BELIEF)
	{
		return true;
	}
	return false;
}

bool32_t Totem::DoesTotemBelongToATownWhichIsVeryImpressedIndeed(Creature* creature)
{
	return GetTown() != NULL;
}

bool32_t TotemStatue::DoesTotemBelongToATownWhichIsVeryImpressedIndeed(Creature* creature)
{
	if (GetTown() != NULL)
	{
		GInterfaceStatus* status = creature->GetNearestCameraInterfaceStatus();
		if (status != NULL && ValidForLockedSelectProcess(status))
		{
			return true;
		}
	}
	return false;
}

bool32_t Object::CanBePoodUponByCreature(Creature* creature)
{
	return GetHeight() > CREATURE_POO_MIN_OBJECT_HEIGHT;
}

bool32_t GameThingWithPos::IsInsideCreatureHome(Creature* creature)
{
	for (LHLinkedNode<GameThingWithPos*>* node = creature->HomeBuildingObjects.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		if (node->payload == this)
		{
			return true;
		}
	}
	return false;
}

#ifndef VERSION_BW1WCI
bool32_t Creature::CanBeKissedByCreature(Creature* creature)
{
	return creature->GetCreature3D()->CanKissCreature(GetCreature3D());
}
#endif

bool32_t GameThingWithPos::CanBeBroughtHomeByCreature(Creature* creature)
{
	if (GUtils::GetDistanceInMetres(Pos, creature->HomePos) > CREATURE_BRING_HOME_MIN_DISTANCE)
	{
		Object* object = dynamic_cast<Object*>(this);
		if (!IsLiving() && CanBePickedUpByCreature(creature))
		{
			return true;
		}
	}
	return false;
}

bool32_t Abode::CanBeKickedByCreature(Creature* creature)
{
	if (IsOnFire())
	{
		return false;
	}
	return IsBuilt();
}

bool32_t Scaffold::CanBePickedUpByCreature(Creature* creature)
{
	if (ValidForPlaceInHand(NULL) != true)
	{
		return false;
	}
	return MobileObject::CanBePickedUpByCreature(creature);
}

bool32_t Scaffold::CanBeStolenByCreature(Creature* creature)
{
	if (ValidForPlaceInHand(NULL) != true)
	{
		return false;
	}
	if (GetTown() != NULL && GetTown()->GetPlayer() == creature->GetPlayer())
	{
		return false;
	}
	return true;
}

bool32_t OneOffSpellSeed::IsStealableSpell(Creature* creature)
{
	return GetPlayer() != creature->GetPlayer();
}

bool32_t Scaffold::IsStealableScaffold(Creature* creature)
{
	return CanBeStolenByCreature(creature);
}

bool32_t Creature::IsCreatureNotTooNear(Creature* creature)
{
	float distance = GUtils::GetDistanceInMetres(creature->Pos, Pos);
	return (creature->GetHeight() + GetHeight()) * 2.0f < distance;
}

bool32_t Citadel::IsActivityObjectWhichAngerAppliesTo(Creature* creature)
{
	return GetPlayer() != creature->GetPlayer();
}

#ifdef VERSION_BW1WCI
bool32_t Creature::IsCreatureICanCurrentlyBeFriendlyTo(Creature* creature)
{
	if (HasPhysicalProblem() || creature->HasPhysicalProblem())
	{
		return false;
	}
	return true;
}

#endif
bool32_t TotemStatue::CanBeStolenByCreature(Creature* creature)
{
	return GetPlayer() != creature->GetPlayer();
}

bool32_t Town::IsTownBelongingToOtherPlayer(Creature* creature)
{
	return GetTown() != creature->GetTown();
}

bool32_t TotemStatue::IsTotemWithStealableSpell(Creature* creature)
{
	Town* town = GetTown();
	if (town != NULL && creature->GetPlayer() != town->GetPlayer())
	{
		for (uint32_t seedType = 0; seedType < SPELL_SEED_TYPE_LAST; seedType++)
		{
			if (town->GetSpellIcon((SPELL_SEED_TYPE)seedType) != NULL)
			{
				return true;
			}
		}
	}
	return false;
}

bool32_t MultiMapFixed::IsBuildingWhichIsBeingBuilt(Creature* creature)
{
	if (GetPercentBuilt() < 1.0f || (Damaged == true && GetLife() < 1.0f))
	{
		return true;
	}
	return false;
}

bool32_t GameThingWithPos::IsStealableByCreature(Creature* creature)
{
	if ((IsToy(creature) || IsScaffold() || CastOneOffSpellSeed() != NULL) && CanBePickedUpByCreature(creature))
	{
		return !Influence::IsInPlayerRawInfluence(Pos, creature->GetPlayer());
	}
	return false;
}

bool32_t Creature::CanBeAttackedByCreature(Creature* creature)
{
#ifndef VERSION_BW1W100
	for (LHLinkedNode<Creature*>* confinedNode = ConfinedCreatures.GetStart(); confinedNode != NULL;
	     confinedNode = confinedNode->next.Get())
	{
		if (confinedNode->payload == creature)
		{
			return false;
		}
	}
	for (LHLinkedNode<Creature*>* otherConfinedNode = creature->ConfinedCreatures.GetStart(); otherConfinedNode != NULL;
	     otherConfinedNode = otherConfinedNode->next.Get())
	{
		if (otherConfinedNode->payload == this)
		{
			return false;
		}
	}
#endif
	if (creature != NULL)
	{
		for (LHLinkedNode<Creature*>* otherFriendNode = creature->Friends.GetStart(); otherFriendNode != NULL;
		     otherFriendNode = otherFriendNode->next.Get())
		{
			if (otherFriendNode->payload == this)
			{
				return false;
			}
		}
	}
	for (LHLinkedNode<Creature*>* friendNode = Friends.GetStart(); friendNode != NULL;
	     friendNode = friendNode->next.Get())
	{
		if (friendNode->payload == creature)
		{
			return false;
		}
	}
#ifdef VERSION_BW1WCI
	if ((Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) &&
	    !(creature->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) && creature->ConfinedToObject == true)
	{
		return false;
	}
#endif
	if (IsDead() || !info->CanCreatureAttackMe || creature == this)
	{
		return false;
	}
	return true;
}

bool32_t Creature::IsActivityObjectWhichAngerAppliesTo(Creature* creature)
{
	return CanBeAttackedByCreature(creature);
}

bool32_t Object::CanBeKickedByCreature(Creature* creature)
{
	if (creature != NULL && creature->GetInterfaceStatusLeashOn() != NULL &&
	    creature->GetObjectWhichLeashIsAttachedTo() == this)
	{
		return false;
	}
	if (info->GetMesh() == MSH_O_TOY_BOWLING_BALL)
	{
		return false;
	}
	if (IsCreature())
	{
		return true;
	}
	if (creature->GetInterfaceStatusLeashOn() != NULL && creature->GetObjectWhichLeashIsAttachedTo() == this)
	{
		return false;
	}
	if (CanBecomeAPhysicsObject() && !(Flags & GAME_THING_WITH_POS_FLAG_IMMOVABLE) &&
#ifndef VERSION_BW1WCI
	    GetWeight() < creature->GetWeight() * 2.0f &&
#endif
	    !(Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE) && creature->physical->ObjectCarried != this &&
	    !(Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE))
	{
		return true;
	}
	return false;
}

bool32_t Abode::CanBeStompedOnByCreature(Creature* creature)
{
	return GetHeight() < creature->GetHeight() * ABODE_STOMP_HEIGHT_RATIO;
}

bool32_t Creature::IsCreatureAvailableForJointActivity(Creature* creature)
{
	return mind->agenda.SubActionAgenda.Partner == NULL;
}

bool32_t Creature::IsCreatureNotAvailableForJointActivity(Creature* creature)
{
	Creature* partner = mind->agenda.SubActionAgenda.Partner;
	if (partner != NULL && partner != creature)
	{
		return true;
	}
	return false;
}

bool32_t GameThingWithPos::NothingScareyNearMe(Creature* creature)
{
	return creature->NothingScareyNearPos(Pos);
}

bool32_t Creature::NothingScareyNearHome(CreaturePlan& plan, CREATURE_ACTION action)
{
	return NothingScareyNearPos(HomePos);
}

bool32_t Creature::NothingScareyNearMe(CreaturePlan& plan, CREATURE_ACTION action)
{
	return NothingScareyNearPos(Pos);
}

bool32_t Creature::NothingScareyNearPos(const MapCoords& pos)
{
	float scareDistance = GetHeight() * CREATURE_SCARE_DISTANCE_RATIO;
	for (LHLinkedNode<Creature*>* node = CreatureList.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload != this && GUtils::GetDistanceInMetres(node->payload->Pos, Pos) < scareDistance)
		{
			return false;
		}
	}
	return true;
}

bool32_t Villager::IsVillagerInTownWithoutManyBreeders(Creature* creature)
{
	if (creature != NULL && creature->mind->ActionOpinions.GetOpinion(CREATURE_MAKE_BREEDER_DISCIPLE) < 0.0f &&
	    !creature->mind->agenda.MimicState.Mimicking)
	{
		return false;
	}
	Town* town;
	if (((uint8_t)((uint16_t)~GameThingWithPos::Flags >> GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT_BIT) & 1) &&
	    IsAvailable() && !IsChild() && !IsSkeleton() && !IsDead() &&
#ifndef VERSION_BW1W100
	    !(Flags & VILLAGER_FLAG_PLAYING_FOOTBALL) &&
#endif
	    (town = GetTown()) != NULL && !IsDisciple() && !IsChild() &&
	    town->stats.NumDisciples[VILLAGER_DISCIPLE_BREEDER] < MIN_BREEDERS_IN_TOWN)
	{
		return true;
	}
	return false;
}

bool32_t Creature::IsCreatureWhoSeemsFriendly(Creature* creature)
{
	CreatureDesiresTried myTried;
	CreatureDesiresTried otherTried;
	CreatureBelief*      myBelief = mind->AddBeliefAboutObject(this, creature);
	CREATURE_DESIRES     myDesire = mind->FindBestGoalForActivityObject(myBelief, myTried);
	CREATURE_DESIRES     otherDesire =
		creature->mind->FindBestGoalForActivityObject(creature->mind->AddBeliefAboutObject(creature, this), otherTried);
	if (myDesire == CREATURE_DESIRE_ANGER || myDesire == CREATURE_DESIRE_FEAR || otherDesire == CREATURE_DESIRE_ANGER)
	{
		return false;
	}
	return true;
}

bool32_t Creature::CanCastAmusingSpellOnCreature(CreaturePlan& plan, CREATURE_ACTION action)
{
	for (MAGIC_TYPE spell = MAGIC_TYPE_CREATURE_SPELL_FREEZE; spell <= MAGIC_TYPE_CREATURE_SPELL_ITCHY;
	     spell = (MAGIC_TYPE)(spell + 1))
	{
		CreatureMental* mental = mind;
		if (mental->ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_MAGIC, spell) &&
		    HasEnoughEnergyToCastSpell(spell))
		{
			return true;
		}
	}
	return false;
}

bool32_t Villager::IsVillagerNotWorshipping(Creature* creature)
{
	return !IsDancing();
}

bool32_t Tree::IsTreeNotTooNearPlannedForest(Creature* creature)
{
	uint32_t i;
	for (i = 0; i < creature->RecentTrees.Count; i++)
	{
		uint32_t index = creature->RecentTrees.Index;
		index = index - i - 1;
		if ((int)index < 0)
		{
			index += ARRAY_SIZE(creature->RecentTrees.Trees);
		}
		if (creature->RecentTrees.Trees[index] == this)
		{
			return false;
		}
	}
	if (GUtils::GetDistanceInMetres(creature->mind->agenda.MimicState.ObjectPos, Pos) >
	    TREE_PLANNED_FOREST_MIN_DISTANCE)
	{
		return true;
	}
	return false;
}

bool32_t Town::IsTownBelongingToAnotherPlayer(Creature* creature)
{
	if (creature != NULL && creature->GetPlayer() != NULL)
	{
		uint32_t playerNumber = creature->GetPlayer()->player_number;
		float    beliefInPlayer = belief.GetBeliefInPlayer(playerNumber);
		if (belief.GetMaxBeliefMeNotIncluded(playerNumber) * CREATURE_TOWN_IMPRESSED_BELIEF < beliefInPlayer)
		{
			if (creature->GetPlayer() == GetPlayer())
			{
				return false;
			}
		}
		return true;
	}
	return creature->GetPlayer() != GetPlayer();
}

bool32_t Town::IsActivityObjectWhichAngerAppliesTo(Creature* creature)
{
	if (GetPlayer() != NULL && GetPlayer() == creature->GetPlayer() &&
	    creature->GetInterfaceStatusLookingAtCreature() == NULL)
	{
		return false;
	}
	return true;
}

bool32_t Villager::IsVillagerWhoHasNotBeenImpressedRecently(Creature* creature)
{
	if (GUtils::GetDistanceInMetres(creature->Pos, Pos) < VILLAGER_IMPRESS_DISTANCE &&
	    creature->LastTownImpressed != GetTown())
	{
		return true;
	}
	return false;
}

bool32_t Villager::IsVillagerWhoHasNotBeenDancedWithRecently(Creature* creature)
{
	return GUtils::GetDistanceInMetres(creature->Pos, Pos) < VILLAGER_IMPRESS_DISTANCE;
}

bool32_t Object::CanBeEatenByCreature(Creature* creature)
{
	return CanBePickedUpByCreature(creature);
}

bool32_t MobileStatic::CanBeEatenByCreature(Creature* creature)
{
	return !IsToy(creature);
}

bool32_t OneOffSpellSeed::CanBeEatenByCreature(Creature* creature)
{
	return false;
}

bool32_t Field::IsFieldBelongingToAnotherPlayer(Creature* creature)
{
	return GetPlayer() != creature->GetPlayer();
}

bool32_t Field::IsFieldWithFoodInIt(Creature* creature)
{
	return Ripeness > 0.0f && FoodAmount > 0.0f;
}

bool32_t Field::IsFieldWhichNeedsWatering(Creature* creature)
{
	return GetFoodValue() == 0.0f;
}

bool32_t StoragePit::IsStoragePit(Creature* creature)
{
	return IsBuilt();
}

bool32_t StoragePit::IsStoragePitBelongingToAnotherPlayer(Creature* creature)
{
	if (IsBuilt() && GetPlayer() != creature->GetPlayer())
	{
		return true;
	}
	return false;
}

bool32_t StoragePit::IsStoragePitBelongingToMyPlayer(Creature* creature)
{
	if (IsBuilt() && GetPlayer() == creature->GetPlayer())
	{
		return true;
	}
	return false;
}

bool32_t MagicFood::IsAFoodPileOutsideStoragePit(Creature* creature)
{
	Town* town = Pos.GetNearestTown(MaxFloat);
	if (town != NULL)
	{
		StoragePit* pit = town->GetStoragePit();
		if (pit != NULL)
		{
			float distance = GUtils::GetDistanceInMetres(pit->Pos, Pos);
			if (pit->Get2DRadius() * STORAGE_PIT_NEAR_RADIUS_RATIO > distance)
			{
				return false;
			}
		}
	}
	return true;
}

bool32_t Tree::CanBePickedUpByCreature(Creature* creature)
{
	if (!(Flags & GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP) && Object::CanBePickedUpByCreature(creature))
	{
		return true;
	}
	return false;
}

bool32_t OneOffSpellSeed::IsOneOffSpellBelongingToOtherPlayer(Creature* creature)
{
	return Pos.CalculateMostInfluentialPlayer() != creature->GetPlayer();
}

bool32_t Animal::IsAnimalBelongingToOtherPlayer(Creature* creature)
{
	return GetPlayer() != creature->GetPlayer();
}

bool32_t Villager::IsVillagerBelongingToOtherPlayer(Creature* creature)
{
	return GetPlayer() != creature->GetPlayer();
}

bool32_t Villager::CanHaveMagicFoodCastOnMe(Creature* creature)
{
	return false;
}

bool32_t StoragePit::CanHaveMagicFoodCastOnMe(Creature* creature)
{
	return IsBuilt();
}

bool32_t WorshipSite::CanHaveMagicFoodCastOnMe(Creature* creature)
{
	return IsBuilt();
}

bool32_t StoragePit::CanHaveMagicWoodCastOnMe(Creature* creature)
{
	return true;
}

bool32_t __stdcall UnreferencedTrueFunction(Creature* creature)
{
	return true;
}

bool32_t GameThingWithPos::CanCreatureEatMe(Creature* creature)
{
	Object* object = dynamic_cast<Object*>(this);
	if (object != NULL)
	{
		if (creature->mind->learning.ObjectEatenNoFoodCounts[object->info->type] > 0)
		{
			return false;
		}
		if (creature->GetPlayer() != NULL && creature->GetPlayer()->type == PLAYER_TYPE_COMPUTER &&
		    !(creature->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) && IsVillager(NULL) &&
		    GetPlayer() == creature->GetPlayer())
		{
			return false;
		}
	}
	if (!IsToy(creature) && CanBePickedUpByCreature(creature))
	{
		return true;
	}
	return false;
}

bool32_t MobileStatic::IsToyAwayFromHome(Creature* creature)
{
	if (IsToy(creature) && creature != NULL)
	{
		return GUtils::GetDistanceInMetres(creature->HomePos, Pos) > CREATURE_BRING_HOME_MIN_DISTANCE;
	}
	return false;
}

bool32_t Villager::CanBeHealedByCreature(Creature* creature)
{
	return GetLife() <= 0.7f;
}

bool32_t MobileStatic::CanBePickedUpByCreature(Creature* creature)
{
#ifdef VERSION_BW1WCI
	bool32_t canBePickedUp = false;
	if (IsToy(creature))
	{
		canBePickedUp = true;
	}
	MOBILE_STATIC_INFO type = ((const GMobileStaticInfo*)info)->BaseOnlyType;
	if (type >= MOBILE_STATIC_INFO_MARBLE1 && type <= MOBILE_STATIC_INFO_EGG)
	{
		canBePickedUp = true;
	}
	return canBePickedUp && !(Flags & GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP);
#else
	return IsToy(creature);
#endif
}

#ifdef VERSION_BW1WCI
bool32_t MobileObject::CanBePickedUpByCreature(Creature* creature)
{
	MOBILE_OBJECT_INFO type = GetInfo()->MobileObjectType;
	if (type >= MOBILE_OBJECT_BROTHERHOOD_RING_1 && type <= MOBILE_OBJECT_BROTHERHOOD_RING_3)
	{
		return true;
	}
	return Object::CanBePickedUpByCreature(creature);
}

#endif
bool32_t Creature::CanBePickedUpByCreature(Creature* creature)
{
	return false;
}

bool32_t MobileObject::IsMushroom(Creature* creature)
{
	MOBILE_OBJECT_INFO type = GetInfo()->MobileObjectType;
	return type == MOBILE_OBJECT_INFO_TOADSTOOL || type == MOBILE_OBJECT_INFO_MAGIC_MUSHROOM;
}

Abode* Town::GetMostImportantAbodeOnFire()
{
	Abode* found = NULL;
	for (Abode* abode = AbodeList.head; abode != NULL; abode = abode->next)
	{
		if (abode->IsOnFire())
		{
			if (abode->IsStoragePit(NULL) || abode->IsTownCentre())
			{
				return abode;
			}
			found = abode;
		}
	}
	return found;
}

bool32_t Villager::IsVillagerFarFromHome(Creature* creature)
{
	Abode* abode = GetAbode();
	if (abode != NULL)
	{
		return GUtils::GetDistanceInMetres(abode->Pos, Pos) > VILLAGER_FAR_FROM_HOME_DISTANCE;
	}
	return false;
}

bool32_t StoragePit::IsStoragePitWithFoodInIt(Creature* creature)
{
	if (Get2DRadius() <= creature->GetCreature3D()->GetStandingHeight())
	{
		for (uint32_t i = 0; i < MAX_FOOD_PILES; i++)
		{
			PileFood* pile = FoodPiles[i];
			if (pile != NULL &&
#ifndef VERSION_BW1W100
			    !(pile->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) &&
#endif
			    pile->ResourceAmount != 0)
			{
				return true;
			}
		}
	}
	return false;
}

#ifdef VERSION_BW1WCI
bool32_t Creature::CanBeKissedByCreature(Creature* creature)
{
	if (ConfinedToObject || creature->ConfinedToObject)
	{
		return false;
	}
	return IsCreatureAvailableForJointActivity(creature);
}
#endif
