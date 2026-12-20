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
	if (town != NULL && town->town_centre != NULL)
	{
		TotemStatue* statue = town->town_centre->totem_statue.Get();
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

float GComputerPlayer::FindTownAndReturnHowMuchIWantToDestroy(CPDesireNode& node)
{
	return FindTownAndReturnHowMuchIWantToTakeOver(node);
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
