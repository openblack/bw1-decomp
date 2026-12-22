#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "PlayerComputer.h"
#include "PlayerComputerInfo.h"

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For GGame */
#include "MapCoordsMeters.h"
#include "CreatureAttitudeConstants.h"
#include "Citadel.h"
#include "CitadelHeart.h"
#include "Creature3D.h"
#include "CreaturePhysical.h"
#include "Game3DObject.h"
#include "HelpSystem.h"
#include "Influence.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "LeashStatus.h"
#include "Rand.h"
#include "ScriptMarker.h"
#include "VirtualInfluence.h"
#include "Creature.h"
#include "CreatureMental.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "MagicInfo.h"
#include "OneOffSpellSeed.h"
#include "Player.h" /* For class GPlayer */
#include "PlayerName.h"
#include "Utils.h"

#include <string.h> /* For memset */

int CPDesireNodeInfo::GetNumChildren()
{
	unsigned long i;
	for (i = 0; i < CP_DESIRE_NODE_MAX_CHILDREN; ++i)
	{
		if (ChildIndices[i] == -1)
		{
			break;
		}
	}
	return i;
}

CPDesireNode::CPDesireNode(CPDesireNodeInfo* info, CPDesireNode* parent)
{
	Suppression = 1.0f;
	Info = info;
	RelevantObject = NULL;
	RelevantChild = NULL;
	LastProcessedTurn = 0;
	LastPerformedTurn = 0;
	Desire = 0.0f;
	LearntValue = 0.0f;
	if (GetInfo() != NULL)
	{
		Personality = info->IntensityMultiplier;
	}
	Parent = parent;
	Enabled = true;
}

CPDesireNode::~CPDesireNode()
{
	Children.DeleteAll();
}

float CPDesireNode::CallProcessIntensity(GComputerPlayer* player)
{
	CPDesireNodeInfo* info = GetInfo();
	if (info != NULL && info->FindFunction != NULL)
	{
		return (player->*info->FindFunction)(*this);
	}
	return 0.0f;
}

GameThing* CPDesireNode::GetRelevantObject()
{
	if (RelevantObject != NULL)
	{
		return RelevantObject;
	}
	return GetParentObject();
}

GameThing* CPDesireNode::GetParentObject()
{
	if (Parent != NULL)
	{
		return Parent->GetRelevantObject();
	}
	return NULL;
}

CPDesireNode* CPDesireNode::GetRelevantChild()
{
	if (RelevantChild == this)
	{
		return NULL;
	}
	return RelevantChild;
}

GameThing* CPDesireNode::GetChildObject()
{
	CPDesireNode* node = this;
	while (node->RelevantChild != node)
	{
		node = node->RelevantChild;
	}
	return node->GetRelevantObject();
}

float CPDesireNode::Process(GComputerPlayer* player)
{
	UpdateSuppression();
	RelevantChild = NULL;
	RelevantObject = NULL;
	LastProcessedTurn = GGame::g_game->data.GameTurn;
	Desire = 0.0f;
	if (IsCallProcessIntensity())
	{
		Desire += CallProcessIntensity(player);
		RelevantChild = this;
		Desire = Desire * Personality * Suppression;
		if (Desire == 0.0f && !player->ProcessAllDesires)
		{
			return Desire;
		}
	}
	else if (Parent != NULL)
	{
		RelevantObject = Parent->GetRelevantObject();
	}
	CallChildren(player);
	return Desire;
}

void CPDesireNode::SetEnabledOfTree(bool32_t enabled)
{
	LHLinkedList<CPDesireNode*> nodes;
	nodes.Add(this);
	while (nodes.count > 0)
	{
		CPDesireNode* node = nodes.GetHead();
		node->Enabled = enabled;
		for (LHLinkedNode<CPDesireNode*>* child = node->Children.GetStart(); child != NULL; child = child->next.Get())
		{
			nodes.AddToEnd(child->payload);
		}
		nodes.Remove(node);
	}
}

void CPDesireNode::CallChildren(GComputerPlayer* player)
{
	LHLinkedNode<CPDesireNode*>* node = Children.GetStart();
	if (node == NULL)
	{
		return;
	}
	float best = 0.0f;
	for (; node != NULL; node = node->next.Get())
	{
		CPDesireNode* child = node->payload;
		if (Personality * Suppression >= best || player->ProcessAllDesires)
		{
			float desire = child->Process(player) * Personality * Suppression;
			if (desire > best)
			{
				best = desire;
				RelevantChild = child->RelevantChild;
			}
		}
	}
	if (IsCallProcessIntensity())
	{
		Desire = best * Desire;
	}
	else
	{
		Desire = best;
	}
}

void CPDesireNode::UpdateSuppression()
{
	if (Suppression != 1.0f)
	{
		float elapsed = (float)(GGame::g_game->data.GameTurn - LastProcessedTurn);
		float suppression = ((GetInfo()->SuppressionRecoveryFactor - 1.0f) * elapsed + 1.0f) * Suppression;
		Suppression = min(suppression, 1.0f);
	}
}

void CPDesireNode::ClearUnavailableObjects()
{
	if (RelevantObject != NULL && !RelevantObject->IsAvailable())
	{
		RelevantObject = NULL;
	}
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->ClearUnavailableObjects();
	}
}

float CPDesireNode::ProcessWhenApplicable(GComputerPlayer* player)
{
	if (IsProcessedThisGameTurn())
	{
		return Process(player);
	}
	return 0.0f;
}

bool32_t CPDesireNode::IsProcessedThisGameTurn()
{
	if (GetInfo()->ProcessIntervalTurns != 0)
	{
		uint32_t turn = GGame::g_game->data.GameTurn;
		return turn % GetInfo()->ProcessIntervalTurns == 0;
	}
	return true;
}

bool32_t CPDesireNode::PerformAction(GComputerPlayer* player)
{
	LastPerformedTurn = GGame::g_game->data.GameTurn;
	bool32_t result = false;
	if (IsCallPerformAction())
	{
		result = CallPerformAction(player);
	}
	else if (Parent != NULL)
	{
		result = Parent->PerformAction(player);
	}
	return result;
}

bool32_t CPDesireNode::IsCallProcessIntensity()
{
	return GetInfo() != NULL && GetInfo()->FindFunction != NULL;
}

bool32_t CPDesireNode::IsCallPerformAction()
{
	return GetInfo() != NULL && GetInfo()->PerformFunction != NULL;
}

bool32_t CPDesireNode::CallPerformAction(GComputerPlayer* player)
{
	if (GetInfo() != NULL && GetInfo()->PerformFunction != NULL)
	{
		player->ClearAction();
		bool32_t result = (player->*GetInfo()->PerformFunction)(*this);
		if (result)
		{
			Suppression = GetInfo()->SuppressionOnSuccess;
			player->ActionState->AllSubActionsAddedNow();
			return result;
		}
		Suppression = 0.01f;
	}
	return false;
}

int CPDesireNode::CallCheatFunction(GComputerPlayer* player)
{
	if (GetInfo() != NULL && GetInfo()->CheatFunction != NULL)
	{
		return (player->*GetInfo()->CheatFunction)(*this);
	}
	return 0;
}

CPDesireNodeInfo* CPDesireNode::GetInfo() const
{
	return Info;
}

CPDesireNode* CPDesireNode::GetRootNode()
{
	CPDesireNode* node = this;
	while (node->Parent != NULL)
	{
		node = node->Parent;
	}
	return node;
}

CPDesireNode* CPDesireNode::GetTopLayerNode()
{
	CPDesireNode* node = this;
	while (node->Parent != NULL && node->Parent->Parent != NULL)
	{
		node = node->Parent;
	}
	return node;
}

bool32_t CPDesireNode::IsInTree(CPDesireNode* node)
{
	if (node == this)
	{
		return true;
	}
	for (LHLinkedNode<CPDesireNode*>* child = Children.GetStart(); child != NULL; child = child->next.Get())
	{
		if (child->payload->IsInTree(node))
		{
			return true;
		}
	}
	return false;
}

float CPDesireNode::GetTimeSinceProcessed()
{
	if (GetInfo()->ProcessIntervalTurns != 0)
	{
		return min((float)(GGame::g_game->GetGameTurn() - LastProcessedTurn / GetInfo()->ProcessIntervalTurns), 1.0f);
	}
	return 1.0f;
}

bool32_t CPDesireNode::IsChildren()
{
	return Children.count > 0;
}

bool32_t CPDesireNode::PerformDecidedAction(GComputerPlayer* player)
{
	if (RelevantChild != NULL)
	{
		return RelevantChild->PerformAction(player);
	}
	return false;
}

bool32_t CPDesireNode::Save(GameOSFile& file)
{
	file.WriteIt(Suppression);
	file.WriteIt(Personality);
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->Save(file);
	}
	return true;
}

bool32_t CPDesireNode::Load(GameOSFile& file)
{
	file.ReadIt(Suppression);
	file.ReadIt(Personality);
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->Load(file);
	}
	return true;
}

CPObject::CPObject(PLAYER_ACTION action, unsigned long index, CPDesireNode* parent)
	: CPDesireNode(&CPObjectInfo::Infos[GetChildIndex(action, index)], parent)
{
	PLAYER_OBJECT object = (PLAYER_OBJECT)GetChildIndex(action, index);
}

long CPObject::GetChildIndex(unsigned long action, unsigned long index)
{
	return CPActionInfo::Infos[action].ChildIndices[index];
}

CPAction::CPAction(PLAYER_DESIRE desire, unsigned long index, CPDesireNode* parent)
	: CPDesireNode(&CPActionInfo::Infos[GetChildIndex(desire, index)], parent)
{
	PLAYER_ACTION action = (PLAYER_ACTION)GetChildIndex(desire, index);
	for (unsigned long i = 0; i < CPActionInfo::Infos[action].GetNumChildren(); ++i)
	{
		CPObject* child = NEW(524) CPObject(action, i, this);
		if (child != NULL)
		{
			Children.AddToEnd(child);
		}
	}
}

long CPAction::GetChildIndex(unsigned long desire, unsigned long index)
{
	return CPDesireInfo::Infos[desire].ChildIndices[index];
}

CPDesire::CPDesire(PLAYER_INTERACTS_WITH top_layer, unsigned long index, CPDesireNode* parent)
	: CPDesireNode(&CPDesireInfo::Infos[GetChildIndex(top_layer, index)], parent)
{
	PLAYER_DESIRE desire = (PLAYER_DESIRE)GetChildIndex(top_layer, index);
	for (unsigned long i = 0; i < CPDesireInfo::Infos[desire].GetNumChildren(); ++i)
	{
		CPAction* child = NEW(512) CPAction(desire, i, this);
		if (child != NULL)
		{
			Children.AddToEnd(child);
		}
	}
}

long CPDesire::GetChildIndex(unsigned long top_layer, unsigned long index)
{
	return CDesireTopLayerInfo::Infos[top_layer].ChildIndices[index];
}

CPDesireTopLayer::CPDesireTopLayer(PLAYER_INTERACTS_WITH top_layer, CPDesireNode* parent)
	: CPDesireNode(&CDesireTopLayerInfo::Infos[top_layer], parent)
{
	for (unsigned long i = 0; i < CDesireTopLayerInfo::Infos[top_layer].GetNumChildren(); ++i)
	{
		CPDesire* child = NEW(500) CPDesire(top_layer, i, this);
		if (child != NULL)
		{
			Children.AddToEnd(child);
		}
	}
}

// BW1W120 00d47f68 BW1M119 null
static CPDesireNodeInfo CPDecisionPlayerInfo("Master Decision Tree", NULL, NULL, NULL, 1.0f, 1.0f, 1.0f, 0);

CPDecisionPlayer::CPDecisionPlayer() : CPDesireNode(&CPDecisionPlayerInfo, NULL)
{
	for (uint32_t i = 0; i < PLAYER_INTERACTS_WITH_LAST; ++i)
	{
		CPDesireTopLayer* child = NEW(558) CPDesireTopLayer((PLAYER_INTERACTS_WITH)i, this);
		if (child != NULL)
		{
			Children.AddToEnd(child);
		}
	}
	field_0xac = 0;
	field_0xb0 = 0;
	PerformedDesire = 0.0f;
}

GComputerPlayer::GComputerPlayer(GPlayer* player, float hand_speed, float seen_radius, unsigned long max_seen)
{
	Player = player;
	HandSpeed = hand_speed;
	SeenRadius = seen_radius;
	MaxSeen = max_seen;
	NothingToDoTurn = 0;
	MaxRequestedCastCost = 0;
	DecisionPlayer = NULL;
	ActionState = NULL;
	WasBusy = true;
	ProcessAllDesires = false;
	field_0x1d4 = 0;
	Init();
	Initialised = false;
	Active = false;
	Paused = false;
	DecisionsPaused = false;
	memset(&ImpressiveMagicNeed, 0, 0xa0);
	memset(CastRequestCount, 0, sizeof(CastRequestCount));
	for (int i = 0; i < _PLAYER_NAME_COUNT; i++)
	{
		AttitudeToPlayer[i] = NEW(781) GComputerAttitudeToPlayer();
	}
}

SCRIPT_OBJECT_TYPE GComputerPlayer::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_COMPUTER_PLAYER;
}

void GComputerPlayer::Draw() {}

void GComputerPlayer::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

bool32_t GComputerAttitudeToPlayer::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(Attitude);
		return true;
	}
	return false;
}

bool32_t GComputerAttitudeToPlayer::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(Attitude);
		return true;
	}
	return false;
}

bool32_t GComputerSeen::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadPtr((GameThing**)&Target);
		file.ReadIt(SeenTurn);
		return true;
	}
	return false;
}

bool32_t GComputerSeen::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WritePtr(Target);
		file.WriteIt(SeenTurn);
		return true;
	}
	return false;
}

bool32_t GComputerSeen::IsTargetAvailable()
{
	return Target->IsAvailable();
}

void GComputerSeen::ValidateAll(LHLinkedList<GComputerSeen*>& list)
{
	LHLinkedNode<GComputerSeen*>* node = list.GetStart();
	while (node != NULL)
	{
		GComputerSeen*                seen = node->payload;
		LHLinkedNode<GComputerSeen*>* next = node->next.Get();
		if (!seen->IsTargetAvailable())
		{
			list.Remove(seen);
			seen->ToBeDeleted(false);
		}
		node = next;
	}
}

MapCoords GComputerPlayer::GetHandPos()
{
	return ActionState->Pos;
}

void GComputerPlayer::ValidateLookAndLearn()
{
	GComputerLookAndLearn* learn = LookAndLearn.head;
	while (learn != NULL)
	{
		GComputerLookAndLearn* next = learn->next;
		if (!learn->UpdateAndValidate())
		{
			LookAndLearn.Remove(learn);
			delete learn;
		}
		learn = next;
	}
}

bool GComputerAttitudeToPlayer::SaveAttitude(LHOSFile& file)
{
	file.Write(&Attitude, sizeof(Attitude), NULL);
	return true;
}

bool GComputerAttitudeToPlayer::LoadAttitude(LHOSFile& file)
{
	file.Read(&Attitude, sizeof(Attitude), NULL);
	return true;
}

void GComputerPlayer::OnEndOfClearMap()
{
	Reset();
	Init();
}

float CPDecisionPlayer::ProcessOneGameTurn(GComputerPlayer* player)
{
	player->field_0x1cc = 1;
	return Process(player);
}

bool32_t CPDecisionPlayer::PerformDecidedAction(GComputerPlayer* player)
{
	if (CPDesireNode::PerformDecidedAction(player))
	{
		PerformedDesire = Desire;
		return true;
	}
	return false;
}

float CPDecisionPlayer::NewProcessOneGameTurn(GComputerPlayer* player)
{
	float best = 0.0f;
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		CPDesireNode* child = node->payload;
		float         desire = child->ProcessWhenApplicable(player);
		if (desire > best)
		{
			RelevantChild = child->RelevantChild;
			best = desire;
			Desire = desire;
		}
	}
	return best;
}

GComputerSeen::GComputerSeen(GameThing* target)
{
	Target = target;
	SeenTurn = GGame::g_game->data.GameTurn;
}

void GComputerSeen::CleanList(LHLinkedList<GComputerSeen*>& list, unsigned long max_age)
{
	uint32_t now = GGame::g_game->data.GameTurn;
	for (LHLinkedNode<GComputerSeen*>* node = list.GetStart(); node != NULL;)
	{
		GComputerSeen*                seen = node->payload;
		LHLinkedNode<GComputerSeen*>* next = node->next.Get();
		if (now - seen->SeenTurn > max_age)
		{
			list.Remove(seen);
			seen->ToBeDeleted(false);
		}
		node = next;
	}
}

GComputerSeen* GComputerSeen::GetComputerSeen(LHLinkedList<GComputerSeen*>& list, GameThing* thing)
{
	if (thing != NULL && thing->IsAvailable())
	{
		GComputerSeen* seen = thing->GetComputerSeen();
		if (seen != NULL && seen->IsAvailable())
		{
			for (LHLinkedNode<GComputerSeen*>* node = list.GetStart(); node != NULL; node = node->next.Get())
			{
				if (node->payload->Target == seen)
				{
					return NULL;
				}
			}
			return seen;
		}
	}
	return NULL;
}

GComputerLookAndLearn::GComputerLookAndLearn(CPDesireNode* node, GameThing* object, float& value, int count,
                                             unsigned long time)
{
	next = NULL;
	Node = node;
	Object = object;
	Value = &value;
	LastValue = StartValue = value;
	StartTurn = GGame::g_game->data.GameTurn;
	Count = count;
}

bool32_t GComputerLookAndLearn::UpdateAndValidate()
{
	if (GGame::g_game->data.GameTurn - StartTurn > Duration)
	{
		if (*Value == StartValue && *Value == LastValue)
		{
			Node->LearntValue *= 0.5f;
		}
		return false;
	}
	if (Object != NULL && Object->IsAvailable())
	{
		if (*Value != LastValue)
		{
			Node->LearntValue += LastValue - *Value;
			CLAMP(Node->LearntValue, 0.0f, 1.0f);
			LastValue = *Value;
		}
		return true;
	}
	if (Count != 0)
	{
		Node->LearntValue += 1.0f;
		Node->LearntValue = Node->LearntValue < 1.0f ? 1.0f : Node->LearntValue;
		return false;
	}
	Node->LearntValue *= 0.5f;
	return false;
}
