#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For the std::ctype<unsigned short>::id guard */
#endif
#include "PlayerComputer.h"

#include "Citadel.h"
#include "Game.h"
#include "GameOSFile.h"
#include "MapCoords.h"
#include "Object.h"
#include "Player.h"
#include "ScriptMarker.h"
#include "Utils.h"
#include "WorshipSite.h"
#include "WorshipSpellIcon.h"

#include <string.h>  /* For strlen, strncmp, strncpy, strrchr */
#include <windows.h> /* For min */

// BW1W120 00d4bd0c BW1M119 null
static uint32_t UnusedStatic = 0;

bool32_t GComputerPlayer::QueueAction(char* action, GameThing* object, GameThing* target)
{
	return GComputerPlayerQueue::Create(*this, action, object, target) != NULL;
}

bool GComputerPlayer::ForceAction(char* action, GameThing* object, GameThing* target, float desire)
{
	CPDesireNode* node = DecisionPlayer->FindDesireNode(action, 0);
	if (node != NULL)
	{
		if (strnicmp(action, COMPUTER_PLAYER_DIRECT_PREFIX, sizeof(COMPUTER_PLAYER_DIRECT_PREFIX) - 1) == 0)
		{
			node->RelevantObject = object;
			node->Argument.Thing = dynamic_cast<GameThingWithPos*>(target);
			if (node->CallPerformAction(this) == true)
			{
				PerformingForcedAction = true;
				return true;
			}
		}
		ScriptMarker* marker = dynamic_cast<ScriptMarker*>(target);
		if (marker != NULL)
		{
			return node->ForceAction(this, object, marker->Pos.GetLHPoint(), desire);
		}
		return node->ForceAction(this, object, target, desire);
	}
	return false;
}

bool GComputerPlayer::ForceAction(char* action, GameThing* object, float value, float desire)
{
	CPDesireNode* node = DecisionPlayer->FindDesireNode(action, 0);
	if (node != NULL)
	{
		return node->ForceAction(this, object, value, desire);
	}
	return false;
}

bool GComputerPlayer::ForceAction(char* action, GameThing* object, LHPoint point, float desire)
{
	CPDesireNode* node = DecisionPlayer->FindDesireNode(action, 0);
	if (node != NULL)
	{
		return node->ForceAction(this, object, point, desire);
	}
	return false;
}

bool GComputerPlayer::ForceAction(char* action, GameThing* object, MAGIC_TYPE magic_type, float desire)
{
	CPDesireNode* node = DecisionPlayer->FindDesireNode(action, 0);
	if (node != NULL)
	{
		WorshipSpellIcon* icon = NULL;
		GetSpellChargeDesireAndIcon(magic_type, &icon);
		if (icon != NULL)
		{
			return node->ForceAction(this, object, icon, desire);
		}
	}
	return false;
}

bool CPDesireNode::ForceAction(GComputerPlayer* player, GameThing* object, GameThing* target, float desire)
{
	Desire = desire;
	RelevantObject = object;
	if (IsCallPerformAction())
	{
		if (IsChildren())
		{
			if (target == NULL)
			{
				CallChildren(player);
			}
			else
			{
				Children.GetHead()->RelevantObject = target;
				Children.GetHead()->RelevantChild = Children.GetHead();
				RelevantChild = Children.GetHead();
			}
		}
		else if (Parent != NULL)
		{
			GetParent()->RelevantObject = object;
			RelevantObject = target;
		}
	}
	else
	{
		CallChildren(player);
		if (RelevantChild == this)
		{
			return false;
		}
	}
	if (PerformDecidedAction(player) == true)
	{
		player->PerformingForcedAction = true;
		return true;
	}
	return false;
}

bool CPDesireNode::ForceAction(GComputerPlayer* player, GameThing* object, LHPoint point, float desire)
{
	Desire = desire;
	RelevantObject = object;
	Argument.PointValue = point;
	if (IsCallPerformAction())
	{
		if (IsChildren())
		{
			Children.GetHead()->Argument.PointValue = point;
			RelevantChild = Children.GetHead();
		}
	}
	else
	{
		CallChildren(player);
	}
	if (PerformDecidedAction(player) == true)
	{
		player->PerformingForcedAction = true;
		return true;
	}
	return false;
}

bool CPDesireNode::ForceAction(GComputerPlayer* player, GameThing* object, float value, float desire)
{
	Desire = desire;
	RelevantObject = object;
	Argument.FloatValue = value;
	if (IsCallPerformAction())
	{
		if (IsChildren())
		{
			Children.GetHead()->Argument.FloatValue = value;
			RelevantChild = Children.GetHead();
		}
	}
	else
	{
		CallChildren(player);
	}
	if (PerformDecidedAction(player) == true)
	{
		player->PerformingForcedAction = true;
		return true;
	}
	return false;
}

bool GComputerPlayer::SetPersonality(char* name, float value)
{
	bool          found = false;
	unsigned long index = 0;
	CPDesireNode* node;
	while ((node = DecisionPlayer->FindDesireNode(name, index)) != NULL)
	{
		if (node != NULL)
		{
			node->Personality = value;
			found = true;
		}
		index++;
	}
	return found;
}

bool GComputerPlayer::SetSuppression(char* name, float value)
{
	bool          found = false;
	unsigned long index = 0;
	CPDesireNode* node;
	while ((node = DecisionPlayer->FindDesireNode(name, index)) != NULL)
	{
		if (node != NULL)
		{
			node->Suppression = value;
			found = true;
		}
		index++;
	}
	return found;
}

CPDesireNode* CPDecisionPlayer::FindDesireNode(char* name, unsigned long index)
{
	return CPDesireNode::FindDesireNode(name, index);
}

CPDesireNode* CPDesireNode::FindDesireNode(char* name, unsigned long& index)
{
	char*  suffix = strrchr(GetName(), ':');
	size_t length;
	if (suffix != NULL)
	{
		length = strlen(GetName()) - strlen(suffix);
	}
	else
	{
		length = strlen(GetName());
	}
	if (strncmp(GetName(), name, length) == 0)
	{
		if (index == 0)
		{
			return this;
		}
		index--;
	}
	for (LHLinkedNode<CPDesireNode*>* child = Children.GetStart(); child != NULL; child = child->next.Get())
	{
		CPDesireNode* node = child->payload->FindDesireNode(name, index);
		if (node != NULL)
		{
			return node;
		}
	}
	return NULL;
}

bool CPDesireNode::SaveNode(GameOSFile& file)
{
	file.Write(GetName(), strlen(GetName()) + 1, NULL);
	file.Write(&Personality, sizeof(Personality), NULL);
	for (LHLinkedNode<CPDesireNode*>* child = Children.GetStart(); child != NULL; child = child->next.Get())
	{
		if (!child->payload->SaveNode(file))
		{
			return false;
		}
	}
	return true;
}

bool CPDesireNode::LoadNode(GameOSFile& file)
{
	file.Read(GetName(), strlen(GetName()) + 1, NULL);
	file.Read(&Personality, sizeof(Personality), NULL);
	for (LHLinkedNode<CPDesireNode*>* child = Children.GetStart(); child != NULL; child = child->next.Get())
	{
		if (!child->payload->LoadNode(file))
		{
			return false;
		}
	}
	return true;
}

bool GComputerPlayer::SavePersonalltyTree(char* file_name)
{
	GameOSFile file;
	if (file.Open(file_name, LH_FILE_NEW) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	return DecisionPlayer->SaveNode(file);
}

bool GComputerPlayer::LoadPersonalltyTree(char* file_name)
{
	GameOSFile file;
	if (file.Open(file_name, LH_FILE_READ_WRITE) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	return DecisionPlayer->LoadNode(file);
}

GComputerPlayerQueue::GComputerPlayerQueue(char* name, GameThing* object, GameThing* target)
{
	strncpy(Name, name, sizeof(Name));
	Target = object;
	Target2 = target;
	QueuedTurn = GGame::g_game->GetGameTurn();
}

GComputerPlayerQueue::~GComputerPlayerQueue() {}

void GComputerPlayerQueue::Add(GComputerPlayer& player)
{
	player.Queue.AddToLast(this);
}

void GComputerPlayerQueue::Remove(GComputerPlayer& player)
{
	player.Queue.Remove(this);
}

GComputerPlayerQueue* GComputerPlayerQueue::Create(GComputerPlayer& player, char* name, GameThing* object,
                                                   GameThing* target)
{
	GComputerPlayerQueue* queue = NEW(358) GComputerPlayerQueue(name, object, target);
	if (queue != NULL)
	{
		queue->Add(player);
	}
	return queue;
}

void GComputerPlayerQueue::Destroy(GComputerPlayer& player)
{
	Remove(player);
}

bool GComputerPlayerQueue::ForceNext(GComputerPlayer& player)
{
	GComputerPlayerQueue* queue = player.Queue.head;
	if (queue != NULL)
	{
		bool result = player.ForceAction(queue->Name, queue->Target, queue->Target2, 1.0f);
		queue->Destroy(player);
		return result;
	}
	return false;
}

void GComputerPlayerQueue::ValidateAll(GComputerPlayer& player)
{
	GComputerPlayerQueue* queue = player.Queue.head;
	while (queue != NULL)
	{
		GComputerPlayerQueue* next = queue->next.Get();
		bool                  invalid = false;
		if (queue->Target != NULL && !queue->Target->IsAvailable())
		{
			invalid = true;
		}
		if ((queue->Target2 != NULL && !queue->Target2->IsAvailable()) || invalid)
		{
			queue->Destroy(player);
		}
		queue = next;
	}
}

bool32_t GComputerPlayerQueue::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteArray(Name, sizeof(Name));
		file.WritePtr(Target);
		file.WritePtr(Target2);
		file.WriteIt(QueuedTurn);
		return true;
	}
	return false;
}

bool32_t GComputerPlayerQueue::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadArray(Name);
		file.ReadPtr(&Target);
		file.ReadPtr(&Target2);
		file.ReadIt(QueuedTurn);
		return true;
	}
	return false;
}

bool32_t GComputerPlayer::DirectPerformPickupAndDropObject(CPDesireNode& node)
{
	Object*       object = dynamic_cast<Object*>(node.GetRelevantObject());
	ScriptMarker* marker = dynamic_cast<ScriptMarker*>(node.Argument.Thing);
	if (ValidateObject(object != NULL, "No Pickup object") && ValidateObject(marker != NULL, "No Drop Pos") &&
	    ActionPickupObject(object))
	{
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
			PlayerSubActionArgument::CreateList(NEW(456) PlayerSubActionArgument(marker->Pos.GetLHPoint()),
		                                        NEW(457) PlayerSubActionArgument(GetHandSpeed())));
		return true;
	}
	return false;
}

float GComputerPlayer::GetSpellChargeDesireAndIcon(MAGIC_TYPE type, WorshipSpellIcon** icon)
{
	Citadel* citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		WorshipSpellIcon* found = static_cast<WorshipSpellIcon*>(citadel->FindSpellIcon(type));
		if (found != NULL)
		{
			WorshipSite* site = found->GetWorshipSite();
			float missing = found->GetChantNeededForSpellSeed() - (site->GetChantsAvailable() + site->GetChantStore());
			float desire = 1.0f;
			if (missing >= 0.0f)
			{
				if (site->GetNumberVillagersWorshipping() != 0)
				{
					float charged =
						1.0f - min((missing + WORSHIP_SPELL_ICON_MIN_CHANTS) /
					                   (found->GetChantRequiredForSpellSeed() + WORSHIP_SPELL_ICON_MIN_CHANTS),
					               1.0f);
					desire = min((1.0f - charged * 0.5f) * charged * 2.0f + 0.25, 1.0);
				}
				else
				{
					desire = 0.0f;
				}
			}
			*icon = found;
			SetCastRequested(type);
			return desire;
		}
	}
	*icon = NULL;
	return 0.0f;
}

float GComputerPlayer::GetSpellAvailableTimeDesireAndIcon(MAGIC_TYPE type, WorshipSpellIcon** icon)
{
	*icon = NULL;
	Citadel* citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		WorshipSpellIcon* found = static_cast<WorshipSpellIcon*>(citadel->FindSpellIcon(type));
		if (found != NULL)
		{
			WorshipSite* site = found->GetWorshipSite();
			float        desire = found->GetChargeUpSpeedDesire();
			SetCastRequested(type);
			if (desire >= 1.0f ||
			    (site != NULL && site->IsBuilt() && site->IsRepaired() && site->GetNumberVillagersWorshipping() != 0))
			{
				*icon = found;
				return desire;
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::GetAttitudeToPlayer(GPlayer* player)
{
	return AttitudeToPlayer[player->GetPlayerNumber()]->Attitude;
}

void GComputerPlayer::SetAttitudeToPlayer(GPlayer* player, float attitude)
{
	AttitudeToPlayer[player->GetPlayerNumber()]->Attitude = attitude;
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeat(CPDesireNode& node)
{
	return 1.0f;
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayer(CPDesireNode& node)
{
	GPlayer* bestPlayer = NULL;
	float    bestDesire = 0.0f;
	for (GPlayer* player = GGame::g_game->GetNextActivePlayerAndNeutral(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayerAndNeutral(player))
	{
		if (player != GetPlayer() && !player->IsAllied(GetPlayer()))
		{
			float desire = GetPlayer()->CalculateDesireToAttack(player) * GetAttitudeToPlayer(player);
			if (desire > bestDesire || bestPlayer == NULL)
			{
				bestDesire = desire;
				bestPlayer = player;
			}
		}
	}
	if (bestPlayer != NULL)
	{
		node.RelevantObject = bestPlayer;
	}
	return min(bestDesire, 1.0f);
}

GPlayer* GComputerPlayer::FindPlayerWithBestAttitude(CPDesireNode& node)
{
	float    bestAttitude = 0.0f;
	GPlayer* bestPlayer = NULL;
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		if (player != GetPlayer())
		{
			float attitude = GetAttitudeToPlayer(player);
			if (attitude > bestAttitude)
			{
				bestAttitude = attitude;
				bestPlayer = player;
			}
		}
	}
	return bestPlayer;
}

Object* GComputerPlayer::FindFoodNearHand(CPDesireNode& node)
{
	MapCoords pos = GetHandPos();
	int       cellsLeft = COMPUTER_PLAYER_FOOD_SEARCH_CELLS;
	long      x = 1;
	long      z = 1;
	while (cellsLeft != 0)
	{
		for (Object* object = pos.FindType(OBJECT_TYPE_ANY, NULL); object != NULL;
		     object = pos.FindType(OBJECT_TYPE_ANY, object))
		{
			if (object->GetFoodValue(FOOD_TYPE_RESOURCE) != 0.0f)
			{
				return object;
			}
		}
		cellsLeft--;
		pos += *GUtils::Spiral(x, z);
	}
	return NULL;
}

bool32_t GComputerPlayer::ThrowSomethingAtPlayer(CPDesireNode& node)
{
	node.GetRelevantObject();
	node.GetParentObject();
	return false;
}

float GComputerPlayer::FindPlayerToGiveToAndReturnHowSensibleToGivePlayer(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::FindPlayerToTalkToAndReturnHowSensibleToTalkToPlayer(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::FindPlayerToThrowToAndReturnHowSensibleToThrowToPlayer(CPDesireNode& node)
{
	return 0.0f;
}

bool32_t GComputerPlayer::fn_00664D80(CPDesireNode& node)
{
	return false;
}

bool32_t GComputerPlayer::fn_00664D90(CPDesireNode& node)
{
	return false;
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnSuperiorCreature(CPDesireNode& node)
{
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		if (player != GetPlayer() && !player->IsAllied(GetPlayer()))
		{
			node.RelevantObject = player;
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnNumberOfSpells(CPDesireNode& node)
{
	return FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnSuperiorCreature(node);
}

float GComputerPlayer::FindPlayerToDefeatAndReturnHowSensibleToDefeatPlayerBasedOnNumberOfWorshippers(
	CPDesireNode& node)
{
	unsigned long myWorshippers = GetPlayer()->GetTotalWorshipers();
	unsigned long myPopulation = GetPlayer()->GetTotalPopulation();
	float         myRatio = (myWorshippers + COMPUTER_PLAYER_WORSHIPPER_RATIO_MIN_COUNT) /
	                        (myPopulation + COMPUTER_PLAYER_WORSHIPPER_RATIO_MIN_COUNT);
	float         bestRatio = myRatio;
	GPlayer*      bestPlayer = NULL;
	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		if (player != GetPlayer() && !player->IsAllied(GetPlayer()))
		{
			unsigned long worshippers = player->GetTotalWorshipers();
			unsigned long population = player->GetTotalPopulation();
			float         ratio = (myWorshippers + COMPUTER_PLAYER_WORSHIPPER_RATIO_MIN_COUNT) /
			                      (myPopulation + COMPUTER_PLAYER_WORSHIPPER_RATIO_MIN_COUNT);
			if (ratio > bestRatio)
			{
				bestRatio = ratio;
				bestPlayer = player;
			}
		}
	}
	if (bestPlayer != NULL)
	{
		node.RelevantObject = bestPlayer;
		return bestRatio - myRatio;
	}
	return 0.0f;
}
