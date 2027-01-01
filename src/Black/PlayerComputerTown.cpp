#include <windows.h> /* For min, max */

#include "GameTimeConstants.h"
#include "PlayerComputer.h"

#include "Abode.h"
#include "BuildingSite.h"
#include "Citadel.h"
#include "Field.h"
#include "FieldTypeInfo.h"
#include "FishFarm.h"
#include "Forest.h"
#include "Game.h"
#include "InterfaceStatus.h"
#include "Object.h"
#include "PileResource.h"
#include "Player.h"
#include "Rand.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include "PlannedAbode.h"
#include "MagicEffectInfo.h"
#include "Scaffold.h"
#include "SubCollide.h"
#include "Totem.h"
#include "MultiMapFixed.h"
#include "ScaffoldInfo.h"
#include "AbodeInfo.h"
#include "SpellIcon.h"
#include "StoragePit.h"
#include "TotemStatue.h"
#include "Town.h"
#include "TownSpellIcon.h"
#include "TownCentre.h"
#include "Tree.h"
#include "TreeInfo.h"
#include "Utils.h"
#include "Villager.h"
#include "FireEffect.h"
#include "VillagerInfo.h"
#include "VillagerStateTableInfo.h"
#include "Workshop.h"
#include "WorshipSite.h"
#include "WorshipSpellIcon.h"

#if defined(VERSION_BW1W100)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) < 1452 ? (line) : (line) - 1)
#endif

float GComputerPlayer::FindTownThatHasBeedAttacked(GPlayer** attacker, Town** town)
{
	GPlayer* player = GetPlayer();
	float    bestDesire = 0.0f;
	*town = NULL;
	for (Town* playerTown = player->towns.head; playerTown != NULL; playerTown = playerTown->next)
	{
		for (uint32_t i = 0; i < _PLAYER_NAME_COUNT; i++)
		{
			PLAYER_TYPE type = GGame::g_game->GetPlayer(i)->type;
			if ((type == PLAYER_TYPE_HUMAN || type == PLAYER_TYPE_COMPUTER) && i != GetPlayer()->player_number)
			{
				float aggression = playerTown->PlayerInteract[i].Aggression;
				if (aggression > 0.0f)
				{
					float lastDamageTurn = playerTown->PlayerInteract[i].LastDamageTurn;
					float desire = min(aggression * 2.0f, 1.0f);
					float age = min(
						(GGame::g_game->GetGameTurn() - lastDamageTurn) / COMPUTER_PLAYER_ATTACK_MEMORY_TURNS, 1.0f);
					desire *= POWER(1.0f - age, 3);
					if (desire > bestDesire || *town == NULL)
					{
						*town = playerTown;
						bestDesire = desire;
						*attacker = GGame::g_game->GetPlayer(i);
					}
				}
			}
		}
	}
	return bestDesire;
}

float GComputerPlayer::FindTownToLookAfterAndReturnHowMuchTownNeedsFood(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDesire = 0.0f;
	for (Town* town = Player->towns.head; town != NULL; town = town->next)
	{
		float desire = town->GetDesire(TOWN_DESIRE_INFO_FOR_FOOD);
		if (desire > bestDesire)
		{
			bestDesire = desire;
			bestTown = town;
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		float    needed = bestTown->CalculateFoodNeededForWholeTown();
		uint32_t actual = bestTown->CalculateActualAmountOfFood();
		node.Argument.IntValue = needed - actual;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindTreeAndReturnWoodDesireAndNearness(CPDesireNode& node)
{
	MapCoords handPos = GetPlayer()->GetLeaderInterfaceStatus()->GetHandMapCoords();
	float     bestDesire = 0.0f;
	Tree*     bestTree = NULL;
	for (LHLinkedNode<GComputerSeen*>* seenNode = Seen.GetStart(); seenNode != NULL; seenNode = seenNode->next.Get())
	{
		GameThing* target = seenNode->payload->Target;
		Forest*    forest = dynamic_cast<Forest*>(target);
		if (forest != NULL)
		{
			float desire = forest->Trees0.GetSize();
			if (desire != 0.0f)
			{
				Tree* tree = forest->GetForestCentreTree();
				if (tree != NULL && !tree->IsControlledByScript())
				{
					desire *= tree->GetWoodValue() * ActionEffectivenessAtPos(tree->Pos);
					desire *= GetDesireDistanceModifier(tree->GetDistanceFromObject(handPos), GetMaxDistance());
					desire *= ActionEffectivenessAtPos(tree->Pos);
					if (desire > bestDesire)
					{
						bestDesire = desire;
						bestTree = tree;
					}
				}
			}
		}
		else
		{
			Tree* tree = dynamic_cast<Tree*>(target);
			if (tree != NULL && !tree->IsControlledByScript())
			{
				float desire = tree->GetInfo()->WoodValue;
				desire *= GetDesireDistanceModifier(tree->GetDistanceFromObject(handPos), GetMaxDistance());
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestTree = tree;
				}
			}
		}
	}
	if (bestTree != NULL)
	{
		node.RelevantObject = bestTree;
		return GetDesireDistanceModifier(bestTree);
	}
	return 0.0f;
}

float GComputerPlayer::FindTownToLookAfterAndReturnHowMuchTownNeedsWood(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDesire = 0.0f;
	for (Town* town = Player->towns.head; town != NULL; town = town->next)
	{
		if (town->GetStoragePit() != NULL)
		{
			float desire = town->GetDesire(TOWN_DESIRE_INFO_FOR_WOOD);
			if (desire > bestDesire)
			{
				bestDesire = desire;
				bestTown = town;
			}
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindFieldAndReturnHowNearIsField(CPDesireNode& node)
{
	Field* bestField = NULL;
	float  bestDesire = COMPUTER_PLAYER_MIN_FIELD_DESIRE;
	for (Town* town = Player->towns.head; town != NULL; town = town->next)
	{
		for (LHLinkedNode<Field*>* fieldNode = town->FieldList.GetStart(); fieldNode != NULL;
		     fieldNode = fieldNode->next.Get())
		{
			Field* field = fieldNode->payload;
			float  desire = (field->FoodAmount + COMPUTER_PLAYER_FOOD_RATIO_BIAS) /
			                (field->type_info->MaxFood + COMPUTER_PLAYER_FOOD_RATIO_BIAS);
			desire = desire * GUtils::GetDistanceModifier(GetHandPos().GetDistance(field->Pos),
			                                              COMPUTER_PLAYER_NEAR_RESOURCE_DISTANCE);
			desire = desire * ActionEffectivenessAtPos(field->Pos);
			if (desire > bestDesire)
			{
				bestDesire = desire;
				bestField = field;
			}
		}
	}
	if (bestField != NULL)
	{
		node.RelevantObject = bestField;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindFishFarmAndReturnHowNearIsFishFarm(CPDesireNode& node)
{
	FishFarm* bestFishFarm = NULL;
	float     bestDesire = 0.0f;
	for (Town* town = Player->towns.head; town != NULL; town = town->next)
	{
		for (LHLinkedNode<FishFarm*>* farmNode = town->FishFarms.GetStart(); farmNode != NULL;
		     farmNode = farmNode->next.Get())
		{
			FishFarm* fishFarm = farmNode->payload;
			float     desire = fishFarm->GetPercentFull();
			desire = desire * GUtils::GetDistanceModifier(GetHandPos().GetDistance(fishFarm->Pos),
			                                              COMPUTER_PLAYER_NEAR_RESOURCE_DISTANCE);
			desire = desire * ActionEffectivenessAtPos(fishFarm->Pos);
			if (desire > bestDesire)
			{
				bestDesire = desire;
				bestFishFarm = fishFarm;
			}
		}
	}
	if (bestFishFarm != NULL)
	{
		node.RelevantObject = bestFishFarm;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindPotOfOtherTownAndReturnOneMinusHowMuchTownDesiresFood(CPDesireNode& node)
{
	return FindOtherTownToGetResourceFrom(node, TOWN_DESIRE_INFO_FOR_FOOD);
}

float GComputerPlayer::FindPotOfOtherTownAndReturnOneMinusHowMuchTownDesiresWood(CPDesireNode& node)
{
	return FindOtherTownToGetResourceFrom(node, TOWN_DESIRE_INFO_FOR_WOOD);
}

float GComputerPlayer::FindOtherTownToGetResourceFrom(CPDesireNode& node, TOWN_DESIRE_INFO desire_type)
{
	GameThing* parent = node.GetParentObject();
	if (parent != NULL)
	{
		float         needed = node.Parent->Desire;
		float         amount = needed * COMPUTER_PLAYER_MAX_RESOURCE_TO_TAKE;
		float         bestDesire = 0.0f;
		Town*         bestTown = NULL;
		RESOURCE_TYPE resource = desire_type == TOWN_DESIRE_INFO_FOR_FOOD ? RESOURCE_TYPE_FOOD : RESOURCE_TYPE_WOOD;
		if (amount > COMPUTER_PLAYER_MIN_RESOURCE_TO_TAKE)
		{
			for (Town* town = Player->towns.head; town != NULL; town = town->next)
			{
				if (town != parent && town->GetStoragePit() != NULL &&
				    town->GetStoragePit()->GetResource(resource) > (uint32_t)amount)
				{
					float desire = min(town->GetRawDesire(desire_type), 1.0f);
					desire *= ActionEffectivenessAtPos(town->GetStoragePit()->Pos);
					if (desire < needed && 1.0f - desire > bestDesire)
					{
						bestDesire = 1.0f - desire;
						bestTown = town;
					}
				}
			}
			if (bestTown != NULL)
			{
				StoragePit* storagePit = bestTown->GetStoragePit();
				for (int i = (resource == RESOURCE_TYPE_FOOD ? MAX_FOOD_PILES : MAX_WOOD_PILES) - 1; i >= 0; i--)
				{
					PileResource* pile = storagePit->GetResourcePile(resource, i);
					if (pile != NULL && pile->ResourceAmount != 0)
					{
						node.Argument.FloatValue = amount;
						node.RelevantObject = pile;
						return bestDesire;
					}
				}
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForFoodSpell(CPDesireNode& node)
{
	const MapCoords* pos = NULL;
	Town*            town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		Object* storagePit = town->GetResourceDropObject(RESOURCE_TYPE_FOOD);
		if (storagePit != NULL)
		{
			pos = &storagePit->Pos;
		}
	}
	else
	{
		GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetParentObject());
		if (object != NULL)
		{
			pos = &object->Pos;
		}
	}
	return FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_FOOD, *pos);
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForWoodSpell(CPDesireNode& node)
{
	const MapCoords* pos = NULL;
	Town*            town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		Object* storagePit = town->GetResourceDropObject(RESOURCE_TYPE_WOOD);
		if (storagePit != NULL)
		{
			pos = &storagePit->Pos;
		}
	}
	else
	{
		GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetParentObject());
		if (object != NULL)
		{
			pos = &object->Pos;
		}
		else
		{
			BuildingSite* site = dynamic_cast<BuildingSite*>(node.GetParentObject());
			if (site != NULL && site->GetBuilding() != NULL)
			{
				pos = &site->GetBuilding()->Pos;
			}
		}
	}
	return FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_WOOD, *pos);
}

float GComputerPlayer::FindSpellIconAndReturnDesireToCast(CPDesireNode& node, MAGIC_TYPE type)
{
	const MapCoords* noPosition = NULL;
	return FindSpellIconAndReturnDesireToCast(node, type, *noPosition);
}

bool32_t GComputerPlayer::GiveObjectToStoragePit(CPDesireNode& node)
{
	Object* object = dynamic_cast<Object*>(node.GetChildObject());
	Town*   town = dynamic_cast<Town*>(node.GetRelevantObject());
	if (ValidateObject(object != NULL, "No Object") && ValidateObject(town != NULL, "No Object"))
	{
		Object* dropObject = town->GetResourceDropObject(object->GetResourceType());
		if (ValidateObject(dropObject != NULL, "No Place To Drop Object") && ActionPickupObject(object))
		{
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
				PlayerSubActionArgument::CreateList(NEW(378) PlayerSubActionArgument(dropObject)));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::GetFoodFromOtherTownForStoragePit(CPDesireNode& node)
{
	Object* object = dynamic_cast<Object*>(node.GetRelevantObject());
	Town*   town = dynamic_cast<Town*>(node.GetParentObject());
	if (ValidateObject(object != NULL, "No Object") && ValidateObject(town != NULL, "No Object"))
	{
		Object* dropObject = town->GetResourceDropObject(object->GetResourceType());
		if (ValidateObject(dropObject != NULL, "No Place To Drop Object"))
		{
			int amount = node.Argument.FloatValue;
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
				PlayerSubActionArgument::CreateList(NEW(403) PlayerSubActionArgument(object->Pos.GetLHPoint())));
			ActionState->AddSubAction(PLAYER_SUB_ACTION_CREATE_FOOD_FROM_CONTAINER,
			                          PlayerSubActionArgument::CreateList(NEW(405) PlayerSubActionArgument(object),
			                                                              NEW(406) PlayerSubActionArgument(amount)));
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
				PlayerSubActionArgument::CreateList(NEW(407) PlayerSubActionArgument(dropObject)));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::GetFoodFromOtherTownForObject(CPDesireNode& node)
{
	Object* object = dynamic_cast<Object*>(node.GetRelevantObject());
	Object* byObject = dynamic_cast<Object*>(node.GetParentObject());
	if (ValidateObject(object != NULL, "No Object") && ValidateObject(byObject != NULL, "No Object"))
	{
		int amount = node.Parent->Argument.IntValue;
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
			PlayerSubActionArgument::CreateList(NEW(429) PlayerSubActionArgument(object->Pos.GetLHPoint())));
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CREATE_FOOD_FROM_CONTAINER,
		                          PlayerSubActionArgument::CreateList(NEW(431) PlayerSubActionArgument(object),
		                                                              NEW(432) PlayerSubActionArgument(amount)));
		ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
		                          PlayerSubActionArgument::CreateList(NEW(433) PlayerSubActionArgument(byObject)));
		return true;
	}
	return false;
}

bool32_t GComputerPlayer::CastSpellInStoragePit(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	Town*             town = dynamic_cast<Town*>(node.GetParentObject());
	ValidateObject(icon != NULL, "No icon");
	if (icon != NULL)
	{
		MAGIC_TYPE type = icon->GetMagicType();
		if (ValidateObject(town != NULL, "No Town Set"))
		{
			Object* storagePit =
				town->GetResourceDropObject(type == MAGIC_TYPE_WOOD ? RESOURCE_TYPE_WOOD : RESOURCE_TYPE_FOOD);
			if (ValidateObject(storagePit != NULL, "No Town storage pit"))
			{
				CastSpellFromGestureOrIcon(icon);
				return CastSpell(storagePit, icon, 0.0f);
			}
		}
	}
	return false;
}

bool32_t GComputerPlayer::RaiseTotemInTown(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetRelevantObject());
	if (town != NULL && town->GetTownCentre() != NULL)
	{
		TotemStatue* statue = town->GetTownCentre()->totem_statue.Get();
		if (statue != NULL)
		{
			float raiseAmount = node.Argument.FloatValue;
			ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT,
			                          PlayerSubActionArgument::CreateList(NEW(478) PlayerSubActionArgument(statue),
			                                                              NEW(478)
			                                                                  PlayerSubActionArgument(GetHandSpeed())));
			ActionState->AddSubAction(PLAYER_SUB_ACTION_RAISE_TOTEM,
			                          PlayerSubActionArgument::CreateList(NEW(480) PlayerSubActionArgument(statue),
			                                                              NEW(481)
			                                                                  PlayerSubActionArgument(raiseAmount)));
			ActionState->AddSubAction(PLAYER_SUB_ACTION_WAIT,
			                          PlayerSubActionArgument::CreateList(NEW(482) PlayerSubActionArgument(3.0f)));
			return true;
		}
	}
	return false;
}

float GComputerPlayer::FindWorshipSiteAndReturnHowHungryIsWorshipSite(CPDesireNode& node)
{
	Citadel* citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		float        bestDesire = 0.0f;
		WorshipSite* bestSite = NULL;
		for (int siteIndex = 0; siteIndex < MAX_WORSHIP_SITES; siteIndex++)
		{
			WorshipSite* site = citadel->WorshipSites[siteIndex];
			if (site != NULL)
			{
				float desire = site->CalculateDesireForFood();
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestSite = site;
				}
			}
		}
		if (bestSite != NULL)
		{
			node.RelevantObject = bestSite;
			node.Argument.IntValue = bestSite->CalculateFoodNeededFromTown();
			return bestDesire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::GiveObjectToWorshipSite(CPDesireNode& node)
{
	GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetChildObject());
	WorshipSite*      site = dynamic_cast<WorshipSite*>(node.GetRelevantObject());
	if (object != NULL && site != NULL)
	{
		MapCoords foodPos;
		site->GetFoodPos(&foodPos);
		if (ActionPickupObject(object))
		{
			ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
			                          PlayerSubActionArgument::CreateList(NEW(533) PlayerSubActionArgument(site)));
			return true;
		}
	}
	return false;
}

float GComputerPlayer::FindBuildingSiteAndReturnHowMuchBuildingSiteNeedsWood(CPDesireNode& node)
{
	BuildingSite* bestSite = NULL;
	float         bestDesire = 0.0f;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		for (LHLinkedNode<BuildingSite*>* siteNode = town->BuildingSiteList.GetStart(); siteNode != NULL;
		     siteNode = siteNode->next.Get())
		{
			BuildingSite* site = siteNode->payload;
			if (site->IsAvailable() && site->GetBuilding() != NULL && site->GetWoodNeededToBuild() > 0.0f &&
			    (!site->IsBuilt() || site->GetDesireToBeRepaired() > 0.0f))
			{
				float woodRatio = min(site->GetResource(RESOURCE_TYPE_WOOD) / site->GetWoodNeededToBuild(), 1.0f);
				float woodRatioCubed = woodRatio;
				for (int i = 0; i < 2; i++)
				{
					woodRatioCubed *= woodRatio;
				}
				float desire = ActionEffectivenessAtPos(site->GetBuilding()->Pos) * (1.0f - woodRatioCubed);
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestSite = site;
				}
			}
		}
		if (bestSite != NULL)
		{
			node.RelevantObject = bestSite;
			return bestDesire;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindBuildingSiteAndReturnHowMuchBuildingSiteNeedsWorkers(CPDesireNode& node)
{
	BuildingSite* bestSite = NULL;
	float         bestDesire = 0.0f;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		for (LHLinkedNode<BuildingSite*>* siteNode = town->BuildingSiteList.GetStart(); siteNode != NULL;
		     siteNode = siteNode->next.Get())
		{
			BuildingSite* site = siteNode->payload;
			if (site->IsAvailable() && site->GetBuilding() != NULL && site->GetMaxVillagersNeededToBuild() > 0 &&
			    site->GetBuildersNeeded() > 0 && (!site->IsBuilt() || site->GetDesireToBeRepaired() > 0.0f))
			{
				float desire = site->GetDesireForVillagers();
				float builderRatio = min((float)town->stats.NumDisciples[VILLAGER_DISCIPLE_BUILDER] /
				                             site->GetMaxVillagersNeededToBuild(),
				                         1.0f);
				desire *= 1.0f - builderRatio;
				desire *= ActionEffectivenessAtPos(site->GetBuilding()->Pos);
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestSite = site;
				}
			}
		}
		if (bestSite != NULL)
		{
			node.RelevantObject = bestSite;
			return bestDesire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::GiveObjectToBuildingSite(CPDesireNode& node)
{
	GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetChildObject());
	BuildingSite*     site = dynamic_cast<BuildingSite*>(node.GetRelevantObject());
	if (object != NULL && site != NULL && site->IsAvailable())
	{
		MapCoords dropPos;
		site->GetPosForWoodDropOffNotIfOneThere(dropPos);
		if (ActionPickupObject(object))
		{
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
				PlayerSubActionArgument::CreateList(NEW(632) PlayerSubActionArgument(dropPos.GetLHPoint()),
			                                        NEW(632) PlayerSubActionArgument(GetHandSpeed())));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::GiveWoodToBuildingSite(CPDesireNode& node)
{
	GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetChildObject());
	BuildingSite*     site = dynamic_cast<BuildingSite*>(node.GetRelevantObject());
	if (object != NULL && site != NULL && site->IsAvailable())
	{
		MapCoords dropPos = site->GetResourceDropPosForComputerPlayer(RESOURCE_TYPE_WOOD);
		if (ActionPickupObject(object))
		{
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
				PlayerSubActionArgument::CreateList(NEW(651) PlayerSubActionArgument(dropPos.GetLHPoint()),
			                                        NEW(651) PlayerSubActionArgument(GetHandSpeed())));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::DropObjectByObject(CPDesireNode& node)
{
	GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetChildObject());
	GameThingWithPos* byObject = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	if (ValidateObject(object != NULL, "No Drop Object") && ValidateObject(byObject != NULL, "No By Object"))
	{
		float     angle = GUtils::Get3DAngleFromXZ(object->GetInteractPos(), byObject->GetInteractPos());
		float     distance = byObject->GetRadius() * (GAME_FLOAT_RAND(666, 0.25f) + 1.25) + object->GetRadius();
		MapCoords dropPos = byObject->Pos + GUtils::GetPosFromAngle(angle, distance);
		if (ActionPickupObject(object))
		{
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
				PlayerSubActionArgument::CreateList(NEW(671) PlayerSubActionArgument(dropPos.GetLHPoint()),
			                                        NEW(671) PlayerSubActionArgument(GetHandSpeed())));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::CastSpellOnWorshipSite(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	WorshipSite*      site = dynamic_cast<WorshipSite*>(node.GetParentObject());
	if (icon != NULL && site != NULL)
	{
		MAGIC_TYPE type = icon->GetMagicType();
		MapCoords  foodPos;
		site->GetFoodPos(&foodPos);
		CastSpellFromGestureOrIcon(icon);
		return CastSpell(foodPos, icon, 0.0f);
	}
	return false;
}

bool32_t GComputerPlayer::CastSpellOnBuildingSite(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	BuildingSite*     site = dynamic_cast<BuildingSite*>(node.GetParentObject());
	if (icon != NULL && site != NULL)
	{
		MapCoords dropPos = site->GetResourceDropPosForComputerPlayer(RESOURCE_TYPE_WOOD);
		CastSpellFromGestureOrIcon(icon);
		return CastSpell(dropPos, icon, 0.0f);
	}
	return false;
}

bool32_t GComputerPlayer::GetVillagersDesireToBePickedUp(Villager* villager, float& distance)
{
	if (villager->IsVillagerAvailable() && !villager->IsChild() && villager->IsReachable())
	{
		int   townDesire = GVillagerStateTableInfo::GetInfo()[villager->GetFinalState()].TownDesireType;
		float life = villager->GetLife();
		if (townDesire == TOWN_DESIRE_INFO_NONE && !(villager->Flags & VILLAGER_FLAG_AT_WORSHIP_SITE) &&
		    !villager->IsDisciple() && villager->building_site == NULL && !villager->IsControlledByScript())
		{
			float nearness =
				GUtils::GetDistanceModifier(GetHandPos().GetDistance(villager->GetInteractPos()), GetMaxDistance());
			float desire = villager->GetLife() * nearness;
			desire *= ActionEffectivenessAtPos(villager->Pos);
			if (desire > distance)
			{
				distance = nearness;
				return true;
			}
		}
	}
	return false;
}

float GComputerPlayer::FindFreeVillagerInTownAndReturnDesireToPickup(CPDesireNode& node)
{
	GameThing* thing = dynamic_cast<GameThing*>(node.GetParentObject());
	MapCoords  handPos = GetHandPos();
	float      bestDesire = 0.0f;
	Villager*  bestVillager = NULL;
	if (ValidateObject(thing != NULL, "No object"))
	{
		Town* town = thing->GetTown();
		if (town == NULL)
		{
			BuildingSite* site = dynamic_cast<BuildingSite*>(thing);
			if (site == NULL)
			{
				return 0.0f;
			}
			WorshipSite* worshipSite = dynamic_cast<WorshipSite*>(site->GetBuilding());
			if (worshipSite == NULL)
			{
				return 0.0f;
			}
			town = worshipSite->Towns.GetStart() != NULL ? worshipSite->Towns.GetStart()->payload : NULL;
		}
		if (ValidateObject(town != NULL, "No town"))
		{
			for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
			{
				for (Villager* villager = abode->villagers.head; villager != NULL; villager = villager->next)
				{
					if (GetVillagersDesireToBePickedUp(villager, bestDesire))
					{
						bestVillager = villager;
					}
				}
			}
			if (bestVillager != NULL)
			{
				node.RelevantObject = bestVillager;
				return bestDesire;
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindFreeBreederInTownAndReturnDesireToPickup(CPDesireNode& node)
{
	GameThing* thing = dynamic_cast<GameThing*>(node.GetParentObject());
	Town*      town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		bool      hasBreeder[SEX_TYPE_LAST];
		Villager* bestVillagers[SEX_TYPE_LAST];
		uint32_t  i;
		for (i = 0; i <= SEX_FEMALE; i++)
		{
			hasBreeder[i] = false;
			bestVillagers[i] = NULL;
		}
		for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
		{
			for (Villager* villager = abode->villagers.head; villager != NULL; villager = villager->next)
			{
				if (villager->IsVillagerAvailable() &&
				    (bool)((villager->Flags & VILLAGER_FLAG_AT_WORSHIP_SITE) ^ VILLAGER_FLAG_AT_WORSHIP_SITE) &&
				    !villager->IsReachable() && !villager->IsChild() && villager->IsSexuallyActive() == true &&
				    !villager->IsControlledByScript())
				{
					SEX_TYPE sex = villager->GetInfo()->sex;
					if (villager->IsDisciple())
					{
						if (villager->DiscipleType == VILLAGER_DISCIPLE_BREEDER)
						{
							hasBreeder[sex] = true;
						}
					}
					else if (bestVillagers[sex] == NULL)
					{
						bestVillagers[sex] = villager;
					}
				}
			}
		}
		for (i = 0; i <= SEX_FEMALE; i++)
		{
			if (!hasBreeder[i] && bestVillagers[i] != NULL)
			{
				node.RelevantObject = bestVillagers[i];
				return 1.0f;
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindFreeVillagerInAreaAndReturnDesireToPickup(CPDesireNode& node)
{
	MapCoords pos = GetHandPos();
	float     bestDesire = 0.0f;
	Villager* bestVillager = NULL;
	int       cellsLeft = COMPUTER_PLAYER_VILLAGER_SEARCH_CELLS;
	long      spiralX = 1;
	long      spiralZ = 1;
	while (cellsLeft != 0)
	{
		Villager* villager = NULL;
		while ((villager = (Villager*)pos.FindType(OBJECT_TYPE_VILLAGER, villager)) != NULL)
		{
			if (GetVillagersDesireToBePickedUp(villager, bestDesire))
			{
				bestVillager = villager;
			}
		}
		if (bestVillager != NULL)
		{
			node.RelevantObject = bestVillager;
			return bestDesire;
		}
		cellsLeft--;
		pos += *GUtils::Spiral(spiralX, spiralZ);
	}
	return 0.0f;
}

float GComputerPlayer::FindTownToDefendAndReturnHowMuchTownNeedsDefending(CPDesireNode& node)
{
	GPlayer* attacker = dynamic_cast<GPlayer*>(node.GetParentObject());
	Town*    town = NULL;
	float    desire = FindTownThatHasBeedAttacked(&attacker, &town);
	if (town != NULL)
	{
		node.RelevantObject = town;
		if (node.Parent != NULL && node.Parent->GetRelevantObject() == NULL)
		{
			node.Parent->RelevantObject = attacker;
		}
		return desire;
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForShieldSpell(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		float highest;
		float magic = 0.0f;
		float physical = 0.0f;
		if (town->GetHighestTownEffectMagicAndPhysical(highest, magic, physical))
		{
			MAGIC_TYPE type = MAGIC_TYPE_SHIELD;
			if (!(magic > physical))
			{
				type = MAGIC_TYPE_PHYSICAL_SHIELD;
			}
			MapCoords centre = town->GetAreaCentre();
			if (!IsSpellAtPos(centre, type, 0.0f))
			{
				WorshipSpellIcon* icon;
				float             desire = FindSpellIconAndReturnDesireToCast(type, centre, &icon) * highest * 2.0f;
				if (icon != NULL)
				{
					node.RelevantObject = icon;
					return desire;
				}
			}
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::CastShieldOnTownObject(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	Town*             town = dynamic_cast<Town*>(node.GetParentObject());
	if (ValidateObject(town != NULL, "No Town") && ValidateObject(icon != NULL, "No Town"))
	{
		if (!IsSpellAtPos(town->GetAreaCentre(), icon->GetMagicType(), 0.0f) && CastSpellFromGestureOrIcon(icon))
		{
			return CastSpell(town->GetAreaCentre(), icon, town->GetRadius());
		}
		ValidateObject(false, "Shield already there");
	}
	return false;
}

bool32_t GComputerPlayer::CastShieldOnObject(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	Object*           object = dynamic_cast<Object*>(node.GetParentObject());
	if (ValidateObject(object != NULL, "No Objects") && ValidateObject(icon != NULL, "No Town"))
	{
		if (!IsSpellAtPos(object->Pos, icon->GetMagicType(), 0.0f) && CastSpellFromGestureOrIcon(icon))
		{
			return CastSpell(object->Pos, icon, object->GetRadius() * COMPUTER_PLAYER_SHIELD_RADIUS_SCALE);
		}
		ValidateObject(false, "Shield already there");
	}
	return false;
}

float GComputerPlayer::FindTownAndReturnHowMuchIWantToTakeOver(CPDesireNode& node)
{
	GPlayer* player = dynamic_cast<GPlayer*>(node.GetParentObject());
	Town*    town = NULL;
	if (player != NULL)
	{
		float desire = FindBestTownToTakeOver(player, &town);
		if (town != NULL)
		{
			node.RelevantObject = town;
		}
		return desire;
	}
	return 0.0f;
}

float GComputerPlayer::FindAnyPlayersTownAndReturnHowMuchIWantToTakeOver(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDesire = 0.0f;
	for (GPlayer* player = GGame::g_game->GetNextPlayerAndNeutral(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayerAndNeutral(player))
	{
		if (player != GetPlayer() && !player->IsAllied(GetPlayer()))
		{
			Town* town;
			float desire = FindBestTownToTakeOver(player, &town);
			if (town != NULL && desire > bestDesire)
			{
				bestDesire = desire;
				bestTown = town;
			}
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
	}
	return bestDesire;
}

float GComputerPlayer::FindTownAndReturnHowMuchIWantToDestroy(CPDesireNode& node)
{
	return FindTownAndReturnHowMuchIWantToTakeOver(node);
}

float GComputerPlayer::FindBestTownToTakeOver(GPlayer* player, Town** best_town)
{
	float     population = GetPlayer()->TotalPopulation;
	MapCoords homePos = GetPlayer()->GetCitadel() != NULL ? GetPlayer()->GetCitadel()->Pos : GetHandPos();
	float     bestDesire = 0.0f;
	for (Town* town = player->towns.head; town != NULL; town = town->next)
	{
		float spellDesire = 0.0f;
		for (TownSpellIcon* icon = town->SpellIconList.head; icon != NULL; icon = icon->next)
		{
			if (!GetPlayer()->IsMagicTypeEnabled(icon->GetMagicType()))
			{
				spellDesire += 0.5f;
				if (CastRequestCount[icon->GetMagicType()] != 0)
				{
					spellDesire += 0.5f;
				}
			}
		}
		float populationRatio;
		if (population != 0.0f)
		{
			populationRatio = town->GetPopulation() / population;
		}
		else
		{
			populationRatio = spellDesire + 1.0f;
		}
		float defence = 0.0f;
		if (!player->IsNeutral())
		{
			if (GetPlayer()->GetInfluencePower() != 0.0f)
			{
				defence = min(1.0f, player->GetInfluencePower() / GetPlayer()->GetInfluencePower()) *
				          COMPUTER_PLAYER_MAX_DEFENCE;
			}
			else
			{
				defence = 0.0f;
			}
		}
		float nearness =
			GetDesireDistanceModifier(GetHandPos().GetDistance(town->Pos), COMPUTER_PLAYER_TAKE_OVER_DISTANCE) * 0.5f +
			0.5;
		float desire =
			town->GetDesireToBeTakenOver(GetPlayer()) * (populationRatio + spellDesire) * (1.0f - defence) * nearness;
		if (desire > bestDesire)
		{
			bestDesire = desire;
			*best_town = town;
		}
	}
	return min(bestDesire, 1.0f);
}

float GComputerPlayer::FindAbodeAndReturnDesireToRepair(CPDesireNode& node)
{
	float  lowestLife = 1.0f;
	Abode* weakestAbode = NULL;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
		{
			float life = abode->GetLife();
			float desire = ActionEffectivenessAtPos(abode->Pos) * life;
			if (desire < lowestLife)
			{
				lowestLife = desire;
				weakestAbode = abode;
			}
		}
	}
	if (weakestAbode != NULL)
	{
		node.RelevantObject = weakestAbode;
		float urgency = 1.0f - lowestLife * lowestLife;
		if (lowestLife < COMPUTER_PLAYER_REPAIR_LIFE_THRESHOLD)
		{
			urgency = 1.0f;
		}
		return urgency;
	}
	return 0.0f;
}

float GComputerPlayer::FindBurningAbodeAndReturnHowSensibleToReact(CPDesireNode& node)
{
	Abode* abode = dynamic_cast<Abode*>(node.GetParentObject());
	if (abode != NULL && abode->GetFireEffect() != NULL && abode->GetFireEffect()->IsAboveReactionTemperature())
	{
		node.RelevantObject = abode;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::FindDamagedAbodeAndReturnHowSensibleToReact(CPDesireNode& node)
{
	Abode* abode = dynamic_cast<Abode*>(node.GetParentObject());
	if (abode != NULL && abode->GetFireEffect() == NULL)
	{
		node.RelevantObject = abode;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::FindUnprotectedAbodeAndReturnHowSensibleToReact(CPDesireNode& node)
{
	Abode* abode = dynamic_cast<Abode*>(node.GetParentObject());
	if (abode != NULL)
	{
		bool isProtected;
		if (abode->GetFireEffect() != NULL)
		{
			isProtected = IsSpellAtPos(abode->Pos, MAGIC_TYPE_SHIELD, 0.0f);
		}
		else
		{
			isProtected = IsSpellAtPos(abode->Pos, MAGIC_TYPE_PHYSICAL_SHIELD, 0.0f);
		}
		if (!isProtected)
		{
			node.RelevantObject = abode;
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowPosibleIsShieldSpell(CPDesireNode& node)
{
	Abode* abode = dynamic_cast<Abode*>(node.GetParentObject());
	if (GetPlayer()->GetCitadel() != NULL)
	{
		MAGIC_TYPE type = MAGIC_TYPE_SHIELD;
		if (abode == NULL || abode->GetFireEffect() == NULL || IsSpellAtPos(abode->Pos, type, 0.0f))
		{
			type = MAGIC_TYPE_PHYSICAL_SHIELD;
			if (abode != NULL && IsSpellAtPos(abode->Pos, type, 0.0f))
			{
				return 0.0f;
			}
		}
		return FindSpellIconAndReturnDesireToCast(node, type, abode->Pos);
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForWaterSpell(CPDesireNode& node)
{
	const MapCoords* noPosition = NULL;
	return min(FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_WATER, *noPosition) * 2.0f, 1.0f);
}

float GComputerPlayer::FindScaffoldAndReturnHowSensibleToCombine(CPDesireNode& node)
{
	float abodesDesire = 0.0f;
	float civicDesire = 0.0f;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		abodesDesire += town->GetRawDesire(TOWN_DESIRE_INFO_FOR_ABODES);
		civicDesire += town->GetRawDesire(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING);
	}
	if (civicDesire > abodesDesire)
	{
		Scaffold* scaffold = NULL;
		FindScaffoldAndDesireToUse(&scaffold);
		if (scaffold != NULL)
		{
			node.RelevantObject = scaffold;
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindScaffoldAndReturnHowSuitibleToCombine(CPDesireNode& node)
{
	Scaffold* scaffold = dynamic_cast<Scaffold*>(node.GetParentObject());
	if (scaffold != NULL)
	{
		Scaffold* other = scaffold;
		FindScaffoldAndDesireToUse(&other);
		if (other != scaffold)
		{
			node.RelevantObject = other;
			return 1.0f;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::CombineTwoScaffolds(CPDesireNode& node)
{
	Scaffold* scaffold = dynamic_cast<Scaffold*>(node.GetRelevantObject());
	Scaffold* other = dynamic_cast<Scaffold*>(node.GetChildObject());
	if (ValidateObject(scaffold != NULL, "No First Scaffold") && ValidateObject(other != NULL, "No Second Scaffold"))
	{
		if (ActionPickupObject(scaffold))
		{
			ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
			                          PlayerSubActionArgument::CreateList(NEW(1268) PlayerSubActionArgument(other)));
			return true;
		}
	}
	return false;
}

float GComputerPlayer::FindScaffoldAndReturnHowSensibleToUse(CPDesireNode& node)
{
	Scaffold* scaffold = NULL;
	FindScaffoldAndDesireToUse(&scaffold);
	if (scaffold != NULL)
	{
		node.RelevantObject = scaffold;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::FindScaffoldAndDesireToUse(Scaffold** scaffold)
{
	MapCoords handPos = GetHandPos();
	float     bestDesire = 0.0f;
	Scaffold* bestScaffold = NULL;
	float     maxDistance = GetPlayer()->GetInfluencePower() + COMPUTER_PLAYER_SCAFFOLD_SEARCH_MARGIN;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
		{
			if (abode->IsWorkshop())
			{
				for (LHLinkedNode<Scaffold*>* scaffoldNode = ((Workshop*)abode)->Scaffolds.GetStart();
				     scaffoldNode != NULL; scaffoldNode = scaffoldNode->next.Get())
				{
					Scaffold* candidate = scaffoldNode->payload;
					if (candidate != NULL && candidate != *scaffold && candidate->IsAvailableToBeBuiltWith() &&
					    !candidate->IsInMagicHand() &&
					    !(candidate->Flags & GAME_THING_WITH_POS_FLAG_IN_CREATURE_HAND) && !candidate->IsFlying())
					{
						float distance = handPos.GetDistance(candidate->GetInteractPos());
						float nearness = GUtils::GetDistanceModifier(distance, maxDistance);
						float desire = nearness;
						switch (candidate->GetScaffoldValue())
						{
						case 1:
						case 2:
							desire = (town->GetRawDesire(TOWN_DESIRE_INFO_FOR_ABODES) * 0.75f + 0.25f) * nearness;
							if (town->stats.MaxVillagersInAbodes > COMPUTER_PLAYER_MAX_VILLAGERS_IN_ABODES)
							{
								desire = 0.0f;
							}
							break;
						case 3:
						case 4:
						case 5:
							desire = (town->GetRawDesire(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING) * 0.75 + 0.25) * nearness;
							break;
						case 7:
							desire = min(nearness * 2.0f, 1.0f);
							break;
						}
						desire *= ActionEffectivenessAtPos(candidate->Pos);
						if (desire > bestDesire)
						{
							bestDesire = desire;
							bestScaffold = candidate;
						}
					}
				}
			}
		}
	}
	if (bestScaffold != NULL)
	{
		*scaffold = bestScaffold;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindLocationAndReturnHowSuitibleToApply(CPDesireNode& node)
{
	Scaffold* scaffold = dynamic_cast<Scaffold*>(node.GetParentObject());
	if (scaffold != NULL)
	{
		uint32_t      scaffoldValue = scaffold->GetScaffoldValue();
		Town*         bestTown = NULL;
		float         bestDesire = 0.0f;
		MapCoords     bestPos;
		MapCoords     pos = scaffold->Pos;
		PlannedAbode* planned = PlannedAbode::CreateNoInit(pos, NULL, NULL, 0.0f, 1.0f);
		for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
		{
			float desire = 1.0f;
			if (scaffoldValue <= 2)
			{
				desire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_ABODES);
				if (town->stats.MaxVillagersInAbodes > COMPUTER_PLAYER_MAX_VILLAGERS_IN_ABODES)
				{
					desire = 0.0f;
				}
			}
			else if (scaffoldValue < 5)
			{
				desire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING);
			}
			else if (scaffoldValue == 7)
			{
				desire = 1.0f;
			}
			float radius = town->GetRadius();
			float distance = radius * 0.5f + GAME_FLOAT_RAND(1403, radius / 1.5f);
			float angle = GAME_FLOAT_RAND(1404, TWO_PI);
			for (int i = 0; i < 4; i++)
			{
				pos = town->GetAreaCentre() + GUtils::GetPosFromAngle(angle, distance);
#ifndef VERSION_BW1W100
				pos.MakeInBounds();
#endif
				if (town->TryToCreateNewBuildingAt(&planned, pos, scaffold->GetScaffoldValue(), TRIBE_TYPE_NONE, NULL,
				                                   -1, false) &&
				    !IsSlopeTOM(pos.MapX(), pos.MapZ()) && desire > bestDesire)
				{
					bestDesire = desire;
					bestTown = town;
					bestPos = pos;
				}
				angle += QUARTER_PI_F;
			}
		}
		planned->ToBeDeleted(false);
		if (bestTown != NULL)
		{
			node.RelevantObject = bestTown;
			node.Argument.PointValue = bestPos.GetLHPoint();
			return bestDesire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::DropObjectAtPos(CPDesireNode& node)
{
	GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	if (ValidateObject(object != NULL, "No Drop Object"))
	{
		CPDesireNode* child = node.GetRelevantChild();
		if (ValidateObject(child != NULL, "No Child Node"))
		{
			LHPoint dropPoint = child->Argument.PointValue;
			if (ActionPickupObject(object))
			{
				ActionState->AddSubAction(
					PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
					PlayerSubActionArgument::CreateList(NEW(1452) PlayerSubActionArgument(dropPoint),
				                                        NEW(1452) PlayerSubActionArgument(GetHandSpeed())));
				return true;
			}
		}
	}
	return false;
}

float GComputerPlayer::FindWorkShopAndReturnHowSensibleToFillWithWood(CPDesireNode& node)
{
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
		{
			if (abode->IsWorkshop())
			{
				Workshop* workshop = (Workshop*)abode;
				if (workshop->IsFunctional() && workshop->GetSpaceInStore() != 0 &&
				    workshop->GetResource(RESOURCE_TYPE_WOOD) < workshop->GetProduceInfo()->WoodValue)
				{
					node.RelevantObject = workshop;
					return workshop->GetSpaceInStore() / workshop->GetInfo()->MaxNumMobileObjectsToProduce;
				}
			}
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::PickupWoodFromPile(CPDesireNode& node)
{
	GameThingWithPos* pile = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	GameThingWithPos* toObject = dynamic_cast<GameThingWithPos*>(node.GetParentObject());
	if (toObject == NULL)
	{
		BuildingSite* site = dynamic_cast<BuildingSite*>(node.GetParentObject());
		if (site != NULL)
		{
			toObject = site->GetBuilding();
		}
	}
	if (ValidateObject(pile != NULL, "No Pile") && ValidateObject(toObject != NULL, "No to object") &&
	    ValidateObject(pile->GetResource(RESOURCE_TYPE_WOOD) > 0, "No wood in Object"))
	{
		int woodAmount = pile->GetResource(RESOURCE_TYPE_WOOD);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CREATE_WOOD_FROM_CONTAINER,
		                          PlayerSubActionArgument::CreateList(NEW(1504) PlayerSubActionArgument(pile),
		                                                              NEW(1504) PlayerSubActionArgument(woodAmount)));
		ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
		                          PlayerSubActionArgument::CreateList(NEW(1505) PlayerSubActionArgument(toObject)));
		return true;
	}
	return false;
}

float GComputerPlayer::FindSpellIconAndReturnHowSutibleToCastToImpress(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		GameThingWithPos* storagePit =
			(GameThingWithPos*)town->GetStoragePitObjectForComputerPlayer(RESOURCE_TYPE_FOOD);
		const MapCoords* pos = NULL;
		if (storagePit != NULL)
		{
			pos = &storagePit->Pos;
		}
		float             foodDesire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_FOOD);
		float             woodDesire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_WOOD);
		WorshipSpellIcon* woodIcon;
		float woodSpellDesire = FindSpellIconAndReturnDesireToCast(MAGIC_TYPE_WOOD, *pos, &woodIcon) * foodDesire;
		WorshipSpellIcon* foodIcon;
		float foodSpellDesire = FindSpellIconAndReturnDesireToCast(MAGIC_TYPE_FOOD, *pos, &foodIcon) * woodDesire;
		WorshipSpellIcon* icon;
		float             desire;
		if (foodSpellDesire > woodSpellDesire)
		{
			icon = foodIcon;
			desire = foodSpellDesire;
		}
		else if (woodSpellDesire != 0.0f)
		{
			icon = woodIcon;
			desire = woodSpellDesire;
		}
		else
		{
			return 0.0f;
		}
		if (icon != NULL && storagePit != NULL)
		{
			node.RelevantObject = icon;
			return desire;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForAggressiveSpell(CPDesireNode& node)
{
	MapCoords         pos;
	WorshipSpellIcon* icon;
	Town*             town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		MultiMapFixed* target = town->GetBestAttackObject(GetHandPos());
		if (target == NULL)
		{
			pos = town->GetAreaCentre();
		}
		else
		{
			pos = target->Pos;
		}
	}
	else
	{
		GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetParentObject());
		if (object != NULL)
		{
			pos = object->Pos;
		}
	}
	float desire = FindSpellIconAndReturnDesireToCast(&GComputerPlayer::BestAggressiveSpellToCast, pos, &icon);
	if (icon != NULL)
	{
		node.RelevantObject = icon;
	}
	return desire;
}

float GComputerPlayer::BestAggressiveSpellToCast(MAGIC_TYPE type, const MapCoords& pos)
{
	return GMagicEffectInfo::GetInfo()[type].AggressiveAttackValue;
}

bool32_t GComputerPlayer::AttackTownWithSpells(CPDesireNode& node)
{
	GameThing* parent = node.GetParentObject();
	ValidateObject(parent != NULL, "No town");
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	ValidateObject(icon != NULL, "No spell icon man");
	if (parent != NULL && icon != NULL)
	{
		Object* target;
		Town*   town = dynamic_cast<Town*>(parent);
		if (town != NULL)
		{
			target = town->GetBestAttackObject(GetHandPos());
			if (!ValidateObject(target != NULL, "Town has no object to attack"))
			{
				return false;
			}
		}
		else
		{
			target = dynamic_cast<Object*>(parent);
			if (!ValidateObject(target != NULL, "Not an reconized object to attack"))
			{
				return false;
			}
		}
		MAGIC_TYPE type = icon->GetMagicType();
		if (CastSpellFromGestureOrIcon(icon))
		{
			return CastSpell(target, icon, 0.0f);
		}
	}
	return false;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchItNeedsCharging(CPDesireNode& node)
{
	float             bestDesire = 0.0f;
	WorshipSpellIcon* bestIcon = NULL;
	Citadel*          citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		for (int siteIndex = 0; siteIndex < MAX_WORSHIP_SITES; siteIndex++)
		{
			WorshipSite* site = citadel->WorshipSites[siteIndex];
			if (site != NULL && site->IsBuilt() && site->GetNumberVillagersWorshipping() != 0)
			{
				for (WorshipSpellIcon* icon = site->IconList.head; icon != NULL; icon = icon->next)
				{
					if (!icon->Charging && icon->ChantStore == 0.0f)
					{
						uint32_t castRequests = CastRequestCount[icon->GetMagicType()];
						if (castRequests != 0)
						{
							float desire = min(castRequests / COMPUTER_PLAYER_MAX_CAST_REQUESTS, 1.0f);
							if (desire > bestDesire)
							{
								bestDesire = desire;
								bestIcon = icon;
							}
						}
					}
				}
			}
			else if (site != NULL && !site->IsBuilt() && site->IsRepaired())
			{
				site->BuildBy(1.0f);
			}
		}
		if (bestIcon != NULL)
		{
			node.RelevantObject = bestIcon;
			return bestDesire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::ChargeUpSpellIcon(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	if (ValidateObject(icon != NULL, "No spell icon man"))
	{
		MAGIC_TYPE type = icon->GetMagicType();
		if (GUtils::GetDistanceInMetres(GetHandPos(), icon->Pos) < COMPUTER_PLAYER_CHARGE_UP_MAX_DISTANCE)
		{
			ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT,
			                          PlayerSubActionArgument::CreateList(NEW(1708) PlayerSubActionArgument(icon)));
		}
		else
		{
			ActionState->AddSubAction(PLAYER_SUB_ACTION_MAKE_GESTURE,
			                          PlayerSubActionArgument::CreateList(NEW(1713) PlayerSubActionArgument(type),
			                                                              NEW(1714) PlayerSubActionArgument(0)));
		}
		ActionState->AddSubAction(PLAYER_SUB_ACTION_MAKE_WORSHIPPERS_CHANT_FOR_SPELL_NO_WAIT,
		                          PlayerSubActionArgument::CreateList(NEW(1717) PlayerSubActionArgument(type),
		                                                              NEW(1718) PlayerSubActionArgument(icon)));
		return true;
	}
	return false;
}

float GComputerPlayer::FindWorshipSiteAndReturnHowMuchWorshipSiteNeedsVillagers(CPDesireNode& node)
{
	WorshipSite* bestSite = NULL;
	float        bestDesire = 0.0f;
	Citadel*     citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		for (int siteIndex = 0; siteIndex < MAX_WORSHIP_SITES; siteIndex++)
		{
			WorshipSite* site = citadel->WorshipSites[siteIndex];
			if (site != NULL)
			{
				float desire = site->GetDesireForVillagerAvailableFromTown();
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestSite = site;
				}
			}
		}
		if (bestSite != NULL)
		{
			node.RelevantObject = bestSite;
			return bestDesire;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindTotemAndReturnDesireToRaise(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::FindVillagerAndReturnDesireToBeTakenToWorshipSite(CPDesireNode& node)
{
	WorshipSite* site = dynamic_cast<WorshipSite*>(node.GetParentObject());
	Villager*    bestVillager = NULL;
	float        bestDesire = 0.0f;
	if (site != NULL)
	{
		MapCoords gatePos;
		site->GetGatePos(&gatePos);
		for (LHLinkedNode<Town*>* townNode = site->Towns.GetStart(); townNode != NULL; townNode = townNode->next.Get())
		{
			Town* town = townNode->payload;
			float desire = town->GetDesireToGiveWorshippers();
			if (desire > bestDesire)
			{
				Villager* found = NULL;
				for (Abode* abode = town->AbodeList.head; abode != NULL && found == NULL; abode = abode->next)
				{
					for (Villager* villager = abode->villagers.head; villager != NULL; villager = villager->next)
					{
						if (villager->IsAvailableForWorshipSite(false) && villager->IsReachable() &&
						    gatePos.GetDistance(villager->Pos) > COMPUTER_PLAYER_TAKE_VILLAGER_MIN_DISTANCE &&
						    ActionEffectivenessAtPos(villager->Pos) > 0.0f)
						{
							found = villager;
							break;
						}
					}
				}
				if (found == NULL)
				{
					for (Villager* villager = town->HomelessList.head; villager != NULL; villager = villager->next)
					{
						if (villager->IsAvailableForWorshipSite(false) &&
						    gatePos.GetDistance(villager->Pos) > COMPUTER_PLAYER_TAKE_VILLAGER_MIN_DISTANCE)
						{
							found = villager;
							break;
						}
					}
				}
				if (found != NULL)
				{
					bestDesire = desire;
					bestVillager = found;
				}
			}
		}
		if (bestVillager != NULL)
		{
			node.RelevantObject = bestVillager;
			return bestDesire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::PerformTakeVillagerToWorshipSite(CPDesireNode& node)
{
	Villager*    villager = dynamic_cast<Villager*>(node.GetRelevantObject());
	WorshipSite* site = dynamic_cast<WorshipSite*>(node.GetParentObject());
	if (ValidateObject(villager != NULL, "No Villager") && ValidateObject(site != NULL, "No Worship Site"))
	{
		MapCoords gatePos;
		if (site->GetGatePos(&gatePos) && ActionPickupObject(villager))
		{
			ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
			                          PlayerSubActionArgument::CreateList(
										  NEW(1874) PlayerSubActionArgument(gatePos.GetLHPoint()),
										  NEW(1875) PlayerSubActionArgument(COMPUTER_PLAYER_TAKE_VILLAGER_HAND_SPEED)));
			ActionState->AddSubAction(PLAYER_SUB_ACTION_WAIT,
			                          PlayerSubActionArgument::CreateList(NEW(1877) PlayerSubActionArgument(1.0f)));
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
				PlayerSubActionArgument::CreateList(NEW(1879) PlayerSubActionArgument(gatePos.GetLHPoint()),
			                                        NEW(1880) PlayerSubActionArgument(GetHandSpeed())));
		}
		return true;
	}
	return false;
}

float GComputerPlayer::FindWorshipSiteAndReturnHowMuchWorshipSiteNeedsRest(CPDesireNode& node)
{
	WorshipSite* bestSite = NULL;
	float        bestDesire = 0.0f;
	Citadel*     citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		for (int siteIndex = 0; siteIndex < MAX_WORSHIP_SITES; siteIndex++)
		{
			WorshipSite* site = citadel->WorshipSites[siteIndex];
			if (site != NULL && site->GetNumberVillagersWorshipping() != 0)
			{
				float desire = site->CalculateDesireForRest();
				if (desire < COMPUTER_PLAYER_MIN_REST_DESIRE)
				{
					desire = 0.0f;
				}
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestSite = site;
				}
			}
		}
		if (bestSite != NULL)
		{
			node.RelevantObject = bestSite;
			return min(bestDesire * 2.0f, 1.0f);
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindVillagerAndReturnDesireToBeTakenToTown(CPDesireNode& node)
{
	WorshipSite* site = dynamic_cast<WorshipSite*>(node.GetParentObject());
	Villager*    bestVillager = NULL;
	float        bestDesire = 0.0f;
	if (site != NULL && site->CalculateDesireForRest() > COMPUTER_PLAYER_TAKE_VILLAGER_MIN_REST)
	{
		for (LHLinkedNode<Villager*>* villagerNode = site->Worshippers.GetStart(); villagerNode != NULL;
		     villagerNode = villagerNode->next.Get())
		{
			Villager* villager = villagerNode->payload;
			float     desire = 1.0f - villager->GetLife();
			if (desire > bestDesire && villager->GetTown() != NULL)
			{
				bestDesire = desire;
				bestVillager = villager;
			}
		}
		if (bestVillager != NULL)
		{
			node.RelevantObject = bestVillager;
			if (bestDesire > COMPUTER_PLAYER_TAKE_VILLAGER_MAX_DESIRE)
			{
				return 1.0f;
			}
			return bestDesire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::PerformTakeVillagerToTown(CPDesireNode& node)
{
	WorshipSite* site = dynamic_cast<WorshipSite*>(node.GetParentObject());
	Villager*    villager = dynamic_cast<Villager*>(node.GetRelevantObject());
	if (ValidateObject(villager != NULL, "No Villager") && ValidateObject(site != NULL, "No Worship Site") &&
	    ValidateObject(villager->GetTown() != NULL, "Villager has no town"))
	{
		Abode*    abode = villager->GetAbode();
		MapCoords dropPos;
		if (abode == NULL && villager->GetTown()->GetTownCentre() != NULL)
		{
			abode = villager->GetTown()->GetTownCentre();
		}
		if (abode != NULL)
		{
			float angle = GUtils::Get3DAngleFromXZ(abode->Pos, abode->GetArrivePos());
			float distance = abode->GetRadius() * COMPUTER_PLAYER_TOWN_DROP_RADIUS_SCALE + villager->GetRadius();
			dropPos = abode->Pos + GUtils::GetPosFromAngle(angle, distance);
		}
		else
		{
			dropPos = villager->GetTown()->Pos;
		}
		if (ActionPickupObject(villager))
		{
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
				PlayerSubActionArgument::CreateList(NEW(1990) PlayerSubActionArgument(dropPos.GetLHPoint()),
			                                        NEW(1991) PlayerSubActionArgument(GetHandSpeed())));
			return true;
		}
	}
	return false;
}

float GComputerPlayer::FindTownAndReturnDesireToDefendAgainstBeliefAttack(CPDesireNode& node)
{
	float bestDesire = 0.0f;
	Town* bestTown = NULL;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		float desire = town->belief.GetBeliefChangeInPlayerDesire(GetPlayer());
		float beliefNeeded = town->GetBeliefNeededOrLeft(GetPlayer());
		if (desire > 0.0f && beliefNeeded != 0.0f && desire > bestDesire)
		{
			bestDesire = desire;
			bestTown = town;
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnDesireToUseAgainsBeliefAttack(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetRelevantObject());
	if (town != NULL && town->GetTownBeliefAttackDefendObject() != NULL)
	{
		WorshipSpellIcon* icon = NULL;
		float             desire =
			FindSpellIconAndReturnDesireToCast(&GComputerPlayer::BestShieldSpellToCast, town->GetAreaCentre(), &icon);
		desire *= town->GetBeliefAttackImportanceMultiplier(GetPlayer());
		if (icon != NULL)
		{
			node.RelevantObject = icon;
			return desire;
		}
	}
	return 0.0f;
}

float GComputerPlayer::BestShieldSpellToCast(MAGIC_TYPE type, const MapCoords& pos)
{
	if (type == MAGIC_TYPE_SHIELD)
	{
		if (!IsSpellAtPos(pos, type, 0.0f))
		{
			return COMPUTER_PLAYER_SHIELD_DESIRE;
		}
	}
	else if (type == MAGIC_TYPE_PHYSICAL_SHIELD)
	{
		if (!IsSpellAtPos(pos, type, 0.0f))
		{
			return COMPUTER_PLAYER_PHYSICAL_SHIELD_DESIRE;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::CastShieldToDefendAgainstBeliefAttack(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	Town*             town = dynamic_cast<Town*>(node.GetParentObject());
	if (ValidateObject(town != NULL, "No Town") && ValidateObject(icon != NULL, "No Object"))
	{
		MAGIC_TYPE type = icon->GetMagicType();
		GameThing* defendObject = town->GetTownBeliefAttackDefendObject();
		if (ValidateObject(defendObject != NULL, "No town object to defend"))
		{
			CastSpellFromGestureOrIcon(icon);
			CastSpell(town->GetAreaCentre(), icon, town->GetRadius());
			return true;
		}
	}
	return false;
}

float GComputerPlayer::FindParentTownAndReturnDesireToFulfillFoodDesire(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		float rawDesire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_FOOD);
		float desire = town->GetBeliefAttackImportanceMultiplier(GetPlayer()) * rawDesire;
		node.RelevantObject = town;
		return min(desire, 1.0f);
	}
	return 0.0f;
}

float GComputerPlayer::FindParentTownAndReturnDesireToFulfillWoodDesire(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		float rawDesire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_WOOD);
		float desire = town->GetBeliefAttackImportanceMultiplier(GetPlayer()) * rawDesire;
		node.RelevantObject = town;
		return min(desire, 1.0f);
	}
	return 0.0f;
}

float GComputerPlayer::FindVillagerAndReturnDesireToMakeDisciple(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		if (town->stats.NumDisciples[VILLAGER_DISCIPLE_BREEDER] < COMPUTER_PLAYER_BREEDERS_PER_TOWN)
		{
			float desire = FindFreeBreederInTownAndReturnDesireToPickup(node);
			if (desire > 0.0f)
			{
				node.Argument.IntValue = VILLAGER_DISCIPLE_BREEDER;
				return desire;
			}
		}
		float    worshipPercentage = town->GetTotem() != NULL ? town->GetTotem()->GetWorshipPercentage() : 0.0f;
		float    totalDisciples = COMPUTER_PLAYER_DISCIPLE_RATIO_BIAS;
		uint32_t i;
		for (i = 0; i < VILLAGER_DISCIPLE_LAST; i++)
		{
			totalDisciples += town->stats.NumDisciples[i];
		}
		float bestDesire = 0.0f;
		int   bestDisciple = VILLAGER_DISCIPLE_NONE;
		for (i = VILLAGER_DISCIPLE_FARMER; i < VILLAGER_DISCIPLE_LAST; i++)
		{
			TOWN_DESIRE_INFO desireType = GVillagerInfo::GetDiscipleInfo()[i].desire_i_fulfil;
			if (desireType != TOWN_DESIRE_INFO_NONE)
			{
				float available = town->stats.NumAdults * (1.0f - worshipPercentage) * 0.5f;
				if (available != 0.0f)
				{
					float share =
						(1.0f - (town->stats.NumDisciples[i] + COMPUTER_PLAYER_DISCIPLE_RATIO_BIAS) / totalDisciples) *
						0.25;
					float ratio = min(totalDisciples / available, 1.0f);
					float desire = town->GetDesire(desireType) * (1.0f - ratio) * share;
					if (desire > bestDesire)
					{
						bestDesire = desire;
						bestDisciple = i;
					}
				}
			}
		}
		if (bestDisciple != VILLAGER_DISCIPLE_NONE)
		{
			float desire = FindFreeVillagerInTownAndReturnDesireToPickup(node) * bestDesire;
			node.Argument.IntValue = bestDisciple;
			return desire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::MakeVillagerDisciple(CPDesireNode& node)
{
	Villager* villager = dynamic_cast<Villager*>(node.GetRelevantObject());
	Town*     town = dynamic_cast<Town*>(node.GetParentObject());
	if (ValidateObject(villager != NULL, "No Villager") && ValidateObject(town != NULL, "No Town"))
	{
		villager->SetVillagerDisciple(NULL, (VILLAGER_DISCIPLE)node.Argument.IntValue, true);
		if (ActionPickupObject(villager))
		{
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
				PlayerSubActionArgument::CreateList(NEW(2202) PlayerSubActionArgument(villager->Pos.GetLHPoint()),
			                                        NEW(2202) PlayerSubActionArgument(GetHandSpeed())));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::CastSpellOnWorshippers(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	WorshipSite*      site = dynamic_cast<WorshipSite*>(node.GetParentObject());
	if (icon != NULL && site != NULL)
	{
		MAGIC_TYPE type = icon->GetMagicType();
		Villager*  weakestVillager = NULL;
		float      lowestLife = 1.0f;
		for (LHLinkedNode<Villager*>* villagerNode = site->Worshippers.GetStart(); villagerNode != NULL;
		     villagerNode = villagerNode->next.Get())
		{
			Villager* villager = villagerNode->payload;
			if (villager->GetFinalState() != VILLAGER_STATE_HIDING_AT_WORSHIP_SITE)
			{
				float life = villager->GetLife();
				if (life < lowestLife)
				{
					lowestLife = life;
					weakestVillager = villager;
				}
			}
		}
		if (ValidateObject(weakestVillager != NULL, "No villager to heal") && CastSpellFromGestureOrIcon(icon))
		{
			return CastSpell(weakestVillager->Pos, icon, 0.0f);
		}
	}
	return false;
}

float GComputerPlayer::FindTownAndReturnDesireToProtect(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDesire = 0.0f;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		float highest = 0.0f;
		float magic = 0.0f;
		float physical = 0.0f;
		if (town->GetHighestTownEffectMagicAndPhysical(highest, magic, physical) && highest > bestDesire)
		{
			MAGIC_TYPE type;
			if (physical > magic)
			{
				type = MAGIC_TYPE_PHYSICAL_SHIELD;
			}
			else
			{
				type = MAGIC_TYPE_SHIELD;
			}
			if (!IsSpellAtPos(town->GetAreaCentre(), type, 0.0f))
			{
				bestDesire = highest;
				bestTown = town;
			}
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindTownAndReturnHowMuchTownNeedsPopulation(CPDesireNode& node)
{
	uint32_t townCount = GetPlayer()->towns.count;
	if (townCount != 0)
	{
		uint32_t skip = GAME_RAND(2290, townCount);
		Town*    town;
		for (town = GetPlayer()->towns.Get(); town != NULL && skip != 0; town = town->next)
		{
			skip--;
		}
		for (uint32_t townsLeft = townCount; townsLeft != 0 && town != NULL; townsLeft--)
		{
			if (town->stats.NumDisciples[VILLAGER_DISCIPLE_BREEDER] < COMPUTER_PLAYER_BREEDERS_PER_TOWN)
			{
				node.RelevantObject = town;
				return 1.0f;
			}
			town = town->next;
			if (town == NULL)
			{
				town = GetPlayer()->towns.Get();
			}
		}
	}
	return 0.0f;
}
