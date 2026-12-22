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

void GComputerPlayer::Init()
{
	if (DecisionPlayer == NULL)
	{
		DecisionPlayer = NEW(789) CPDecisionPlayer;
	}
	if (ActionState == NULL)
	{
		ActionState = NEW(804) PlayerActionState(this, Player->GetPlayerNumber(), GetHandSpeed());
	}
	ProcessAllDesires = false;
	WasBusy = true;
	field_0x1d4 = 0;
	NothingToDoTurn = 0;
	ProcessMode = COMPUTER_PLAYER_PROCESS_MODE_INTERRUPTIBLE;
	CreatureSizeMode = -1;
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

float GComputerPlayer::ActionEffectivenessAtPosTowards(const MapCoords& towards, const MapCoords& pos)
{
	float angle = pos.GetAngle(towards);
	return ActionEffectivenessAtPos(pos + GUtils::GetPosFromAngle(angle, HandSpeed * 2.0f));
}

void GComputerPlayer::ClearAction()
{
	ActionState->Clear();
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

float GComputerPlayer::GetDesireDistanceModifier(float distance, float max_distance)
{
	return GUtils::SigmoidThreshold(-0.9f, -(distance / max_distance));
}

float GComputerPlayer::GetDesireDistanceModifier(GameThingWithPos* object)
{
	return GetDesireDistanceModifier(GetHandPos().GetDistance(object->Pos), GetMaxDistance());
}

float GComputerPlayer::GetDesireDistanceModifier(const MapCoords& pos)
{
	return GetDesireDistanceModifier(GetHandPos().GetDistance(pos), GetMaxDistance());
}

float GComputerPlayer::GetMaxDistance()
{
	return GetPlayer()->InfluencePower;
}

void GComputerPlayer::DropObjectInHand(CPDesireNode& node)
{
	ActionState->DropObjectInHand();
}

void GComputerPlayer::SetCastRequested(MAGIC_TYPE type)
{
	CastRequestCount[type]++;
}

void GComputerPlayer::ClearCastRequested(MAGIC_TYPE type)
{
	CastRequestCount[type] = 0;
}

float GComputerPlayer::ActionEffectivenessAtPos(const MapCoords& pos)
{
	if (Influence::CalculatePlayerInfluence(pos, GetPlayer(), 0, INFL_CALC_TYPE_DEFAULT, 1) > 0.0f)
	{
		return 1.0f;
	}
	MapCoords nearest;
	nearest.Clear();
	if (GetPlayer()->FindNearestPosInsideInfluence(pos, nearest))
	{
		float distance = pos.GetDistance(nearest);
		float modifier = GUtils::GetDistanceModifier(
			distance, GetPlayer()->GetTempFirstInterfaceStatus()->influence->GetMaximumDistance());
		if (modifier >= 0.01)
		{
			return modifier * modifier;
		}
	}
	return 0.0f;
}

float GComputerPlayer::CastEffectivenessAtPos(const MapCoords& pos, MAGIC_TYPE type)
{
	return ActionEffectivenessAtPos(pos);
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

void GComputerPlayer::Reset()
{
	Active = false;
	if (Player != NULL && Player->type == PLAYER_TYPE_COMPUTER)
	{
		Player->type = PLAYER_TYPE_0;
	}
	Initialised = false;
	if (ActionState != NULL)
	{
		ActionState->OnClearMap();
	}
	Seen.ToBeDeletedAll();
	SpellCasts.ToBeDeletedAll();
	NothingToDoTurn = 0;
	LookAndLearn.DeleteEach();
	Queue.DeleteAll();
}

void GComputerPlayer::NewProcess()
{
	Pos = GetHandPos();
	ValidateSpells();
	ValidateLookAndLearn();
	GComputerSeen::ValidateAll(Seen);
	GComputerPlayerQueue::ValidateAll(*this);
	if (ActionState != NULL)
	{
		ActionState->CheckForDeletedObjectsInAgenda();
	}
	if (!Active || Paused || IsGameInPause())
	{
		return;
	}
	if (!Initialised)
	{
		InGameInit();
	}
	ProcessSeen();
	ProcessLeashes();
	fn_006573D0();
	if (ProcessMode == COMPUTER_PLAYER_PROCESS_MODE_SIMPLE)
	{
		if (ActionState->IsBusy())
		{
			ProcessActionState();
			return;
		}
		if (!DecisionsPaused)
		{
			return;
		}
		if (GComputerPlayerQueue::ForceNext(*this))
		{
			return;
		}
		if (DecisionPlayer->ProcessOneGameTurn(this) < COMPUTER_PLAYER_MIN_DESIRE)
		{
			return;
		}
		DecisionPlayer->PerformDecidedAction(this);
	}
	else if (ProcessMode == COMPUTER_PLAYER_PROCESS_MODE_INTERRUPTIBLE)
	{
		if (ActionState->IsBusy() || DecisionsPaused)
		{
			ProcessActionState();
			WasBusy = true;
			if (!DecisionsPaused)
			{
				float desire = DecisionPlayer->NewProcessOneGameTurn(this);
				if (!ActionState->Uninterruptible)
				{
					if (desire - DecisionPlayer->PerformedDesire > DecisionPlayer->PerformedDesire)
					{
						DecisionPlayer->PerformDecidedAction(this);
					}
				}
			}
			return;
		}
		if (GComputerPlayerQueue::ForceNext(*this))
		{
			return;
		}
		uint32_t nothingToDoTurn = NothingToDoTurn;
		if ((nothingToDoTurn != 0 &&
		     GGame::g_game->data.GameTurn - nothingToDoTurn < COMPUTER_PLAYER_THOUGHT_DELAY_TURNS) ||
		    WasBusy)
		{
			WasBusy = false;
			return;
		}
		if (DecisionPlayer->ProcessOneGameTurn(this) > 0.0f)
		{
			ActionState->Uninterruptible = false;
			DecisionPlayer->PerformDecidedAction(this);
			NothingToDoTurn = 0;
		}
		else
		{
			NothingToDoTurn = GGame::g_game->data.GameTurn;
		}
	}
}

// BW1W120 00c00b08 BW1M119 019992e0
static int ComputerPlayerSaveMarker = -1;

bool32_t GComputerPlayer::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WritePtr(Player);
		file.WritePtr(ActionState);
		file.WriteSafe(SpellCasts);
		file.WriteSafe(Seen);
		file.WriteSafe(Queue);
		file.WriteIt(HandSpeed);
		file.WriteIt(SeenRadius);
		file.WriteIt(MaxSeen);
		file.WriteIt(Initialised);
		file.WriteIt(ComputerPlayerSaveMarker);
		file.WriteArray(CastRequestCount, MAGIC_TYPE_LAST);
		file.WriteIt(MaxRequestedCastCost);
		file.WriteIt(Active);
		file.WriteIt(Paused);
		file.WriteIt(DecisionsPaused);
		file.WriteIt(CreatureSizeMode);
		file.WritePtrArray((GameThing**)AttitudeToPlayer, _PLAYER_NAME_COUNT);
		if (DecisionPlayer != NULL)
		{
			DecisionPlayer->Save(file);
		}
		return true;
	}
	return false;
}

bool32_t GComputerPlayer::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadPtr((GameThing**)&Player);
		DecisionPlayer = NULL;
		file.ReadPtr((GameThing**)&ActionState);
		file.ReadSafe(SpellCasts);
		file.ReadSafe(Seen);
		file.ReadSafe(Queue);
		file.ReadIt(HandSpeed);
		file.ReadIt(SeenRadius);
		file.ReadIt(MaxSeen);
		file.ReadIt(Initialised);
		file.ReadIt(ComputerPlayerSaveMarker);
		file.ReadArray(CastRequestCount);
		file.ReadIt(MaxRequestedCastCost);
		file.ReadIt(Active);
		file.ReadIt(Paused);
		file.ReadIt(DecisionsPaused);
		file.ReadIt(CreatureSizeMode);
		file.ReadPtrArray((GameThing**)AttitudeToPlayer);
		Init();
		if (DecisionPlayer != NULL)
		{
			DecisionPlayer->Load(file);
		}
		return true;
	}
	return false;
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

float GComputerPlayer::GetMyCreaturesDesireToLearnSpell(MAGIC_TYPE magic_type)
{
	if (GetPlayer() != NULL && GetPlayer()->GetCreature() != NULL)
	{
		float progress =
			min(1.0f, (float)GetPlayer()->GetCreature()->mind->learning.NumTimesMagicActionSeen[magic_type] /
		                  GetPlayer()->GetCreature()->NumTimesMagicActionMustBeSeenBeforeItIsLearnt(magic_type));
		return (1.0f - progress) * GetDesireToUseCreature();
	}
	return 0.0f;
}

void GComputerPlayer::ToBeDeleted(bool32_t delete_now)
{
	if (DecisionPlayer != NULL)
	{
		delete DecisionPlayer;
		DecisionPlayer = NULL;
	}
	if (ActionState != NULL)
	{
		ActionState->ToBeDeleted(delete_now);
		ActionState = NULL;
	}
	Seen.ToBeDeletedAll();
	for (int i = 0; i < _PLAYER_NAME_COUNT; i++)
	{
		if (AttitudeToPlayer[i] != NULL)
		{
			AttitudeToPlayer[i]->ToBeDeleted(false);
			AttitudeToPlayer[i] = NULL;
		}
	}
	if (GetPlayer() != NULL)
	{
		GetPlayer()->ComputerPlayer = NULL;
	}
	for (GComputerSpellCast* spellCast = SpellCasts.GetHead(); spellCast != NULL;)
	{
		GComputerSpellCast* next = SpellCasts.FindNext(spellCast);
		spellCast->ToBeDeleted(false);
		spellCast = next;
	}
	for (GComputerLookAndLearn* learn = LookAndLearn.Get(); learn != NULL;)
	{
		GComputerLookAndLearn* next = learn->next;
		delete learn;
		learn = next;
	}
	LookAndLearn.Clear();
	Queue.DeleteAll();
	GameThingWithPos::ToBeDeleted(delete_now);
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

void GComputerPlayer::ProcessSeen()
{
	if (Seen.count > MaxSeen && GGame::g_game->data.GameTurn % 500 == 0)
	{
		GComputerSeen::CleanList(Seen, 8000);
	}
	MapCoords handPos = GetHandPos();
	MapCoords coords = handPos;
	long      spiralX = 1;
	long      spiralZ = 1;
	int       count = 99999;
	while (count != 0)
	{
		if (coords.InBounds() && coords.ToMap() != NULL)
		{
			if (!(GUtils::GetDistanceInMetres(handPos, coords) < 10.0f + SeenRadius))
			{
				return;
			}
			for (Object* object = coords.FindType(OBJECT_TYPE_ANY, NULL); object != NULL;
			     object = coords.FindType(OBJECT_TYPE_ANY, object))
			{
				OneOffSpellSeed* seed = dynamic_cast<OneOffSpellSeed*>(object);
				if (seed != NULL)
				{
					object = seed;
				}
				GComputerSeen* toSee = GComputerSeen::GetComputerSeen(Seen, object);
				if (toSee != NULL)
				{
					GComputerSeen* seen = NEW(1248) GComputerSeen(toSee);
					Seen.Add(seen);
				}
			}
		}
		count--;
		coords += *GUtils::Spiral(spiralX, spiralZ);
	}
}

bool32_t GComputerPlayer::GiveChildGameThingToGameThing(CPDesireNode& node)
{
	GameThingWithPos* relevant = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	GameThingWithPos* child = dynamic_cast<GameThingWithPos*>(node.GetChildObject());
	if (!ValidateObject(child != NULL, "No from object") || !ValidateObject(relevant != NULL, "No to object"))
	{
		return false;
	}
	if (ActionPickupObject(child))
	{
		PlayerSubActionArgument* argument = NEW(1322) PlayerSubActionArgument(relevant);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
		                          PlayerSubActionArgument::CreateList(argument));
	}
	return true;
}

bool32_t GComputerPlayer::GiveChildObjectToRelevantObject(CPDesireNode& node)
{
	GameThingWithPos* child = dynamic_cast<GameThingWithPos*>(node.GetChildObject());
	GameThingWithPos* relevant = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	if (child != NULL && relevant != NULL && ActionPickupObject(child))
	{
		PlayerSubActionArgument* argument = NEW(1341) PlayerSubActionArgument(relevant);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
		                          PlayerSubActionArgument::CreateList(argument));
		return true;
	}
	return false;
}

float GComputerPlayer::FindSeenSpellSeed(MAGIC_TYPE magic_type, OneOffSpellSeed** seed)
{
	MapCoords        handPos = GetHandPos();
	float            best = 0.0f;
	OneOffSpellSeed* found = NULL;
	for (LHLinkedNode<GComputerSeen*>* node = Seen.GetStart(); node != NULL; node = node->next.Get())
	{
		OneOffSpellSeed* spellSeed = dynamic_cast<OneOffSpellSeed*>(node->payload);
		if (spellSeed != NULL && (magic_type == MAGIC_TYPE_NONE || magic_type == spellSeed->GetMagicInfo()->MagicType))
		{
			if (ActionEffectivenessAtPos(spellSeed->Pos) > 0.9f)
			{
				float modifier = GUtils::GetDistanceModifier(handPos.GetDistance(spellSeed->Pos), GetMaxDistance());
				if (modifier > best)
				{
					best = modifier;
					found = spellSeed;
				}
			}
		}
	}
	if (found != NULL)
	{
		*seed = found;
	}
	return best;
}

void GComputerPlayer::fn_006573D0() {}

void GComputerPlayer::InGameInit()
{
	Initialised = true;
	GPlayer* player = GetPlayer();
	if (player != NULL && player->citadel.Get() != NULL)
	{
		ActionState->HandPoint = player->citadel.Get()->Pos.GetLHPoint();
		if (player->citadel.Get() != NULL && player->citadel.Get()->GetCitadelHeart() != NULL &&
		    GetPlayer()->creature.Get() == NULL && GGame::g_game->SkirmishGame != 0 &&
		    !GGame::g_game->IsMultiplayerGame())
		{
			MapCoords coords;
			coords.Clear();
			coords = player->citadel.Get()->GetCitadelHeart()->Pos;
			coords.SetMetersX(coords.MetersX() + 50.0f);
			if (player->citadel.Get()->GetCitadelHeart() != NULL)
			{
				LHPoint position;
				player->citadel.Get()->GetCitadelHeart()->Game3dObject->GetExtraPos(CITADEL_HEART_ENTRANCE_EXTRA_POS,
				                                                                    &position);
				GLandscape::ConvertLandscapePointToMapCoord(position, coords);
			}
			CreateCreatureFromFile((CREATURE_TYPE)GAME_RAND(897, CREATURE_TYPE_LAST), coords,
			                       "ComputerControlledCreature");
		}
	}
	else
	{
		ActionState->HandPoint.Set(2150.0f, 0.0f, 2620.0f);
	}
	if (player != NULL && player != GGame::g_game->MyPlayer() && player->creature.Get() != NULL)
	{
		if (CreatureSizeMode >= 0 && GGame::g_game->MyPlayer()->creature.Get() != NULL)
		{
			float size = GGame::g_game->MyPlayer()->creature.Get()->GetCreature3D()->Size1;
			size = (GAME_FLOAT_RAND(914, 0.3f) + 0.9f) * size;
			player->creature.Get()->GetCreature3D()->SetSize(size);
			player->creature.Get()->physical->Size = size;
		}
		if (GetCreature() != NULL && player->type == PLAYER_TYPE_COMPUTER)
		{
			GetCreature()->BalanceKnowlegeForComputerPlayer();
		}
	}
	NothingToDoTurn = 0;
}

void GComputerPlayer::ProcessActionState()
{
	if (!ActionState->Process() && DecisionPlayer->RelevantChild != NULL)
	{
		DecisionPlayer->RelevantChild->Suppression *= 0.5f;
	}
	if (!ActionState->IsBusy())
	{
		PerformingForcedAction = false;
	}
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

GComputerLookAndLearn* GComputerPlayer::FindLookAndLearn(GameThing* object)
{
	for (GComputerLookAndLearn* learn = LookAndLearn.head; learn != NULL; learn = learn->next)
	{
		if (learn->Object == object)
		{
			return learn;
		}
	}
	return NULL;
}

void GComputerPlayer::AddLookAndLearn(CPDesireNode* node, GameThing* object, float& value, int count,
                                      unsigned long time)
{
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

bool32_t GComputerPlayer::ValidateObject(bool32_t valid, char* failure_text)
{
	return ActionState->ValidateSetup(valid, failure_text);
}

void GComputerPlayer::SetSpeed(float speed)
{
	HandSpeed = speed;
	if (ActionState != NULL)
	{
		ActionState->HandSpeed = speed;
	}
}

void GComputerPlayer::ForceComputerPlayerToPointAndPause(LHPoint& point)
{
	if (ActionState != NULL)
	{
		ClearAction();
		ActionState->HandSpeed = HandSpeed;
		ActionState->DropObjectInHand();
		PlayerSubActionArgument* argument = NEW(1475) PlayerSubActionArgument(point);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_SET_HAND_TO_POS, PlayerSubActionArgument::CreateList(argument));
		ActionState->AllSubActionsAddedNow();
		PerformingForcedAction = true;
		DecisionsPaused = true;
	}
}

void GComputerPlayer::ForceComputerPlayerToPointAndPauseDirectY(LHPoint& point)
{
	if (ActionState != NULL)
	{
		ClearAction();
		ActionState->HandSpeed = HandSpeed;
		ActionState->DropObjectInHand();
		PlayerSubActionArgument* argument = NEW(1490) PlayerSubActionArgument(point);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_SET_HAND_TO_POS_DIRECT_Y,
		                          PlayerSubActionArgument::CreateList(argument));
		ActionState->AllSubActionsAddedNow();
		PerformingForcedAction = true;
		DecisionsPaused = true;
	}
}

void GComputerPlayer::ForceComputerPlayerToMoveToPointAndPause(LHPoint& point, float hand_speed)
{
	if (ActionState != NULL)
	{
		ClearAction();
		ActionState->HandSpeed = hand_speed;
		ActionState->DropObjectInHand();
		PlayerSubActionArgument* argument = NEW(1505) PlayerSubActionArgument(point);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_POS, PlayerSubActionArgument::CreateList(argument));
		ActionState->AllSubActionsAddedNow();
		PerformingForcedAction = true;
		DecisionsPaused = true;
	}
}

void GComputerPlayer::ForceComputerPlayerToMoveToPointAndPauseDirectYInterpolation(LHPoint& point, float hand_speed)
{
	if (ActionState != NULL)
	{
		ClearAction();
		ActionState->HandSpeed = hand_speed;
		ActionState->DropObjectInHand();
		PlayerSubActionArgument* argument = NEW(1520) PlayerSubActionArgument(point);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_POS_DIRECT_Y_INTERPOLATION,
		                          PlayerSubActionArgument::CreateList(argument));
		ActionState->AllSubActionsAddedNow();
		PerformingForcedAction = true;
		DecisionsPaused = true;
	}
}

void GComputerPlayer::Pause(bool32_t paused)
{
	Paused = paused;
	DecisionsPaused = paused;
	SetSpeed(HandSpeed);
}

void GComputerPlayer::ClearActionAndQueue()
{
	ClearAction();
	Queue.DeleteAll();
}

void GComputerPlayer::RequestCast(MAGIC_TYPE type)
{
	SetCastRequested(type);
	float cost = GMagicInfo::Infos[type]->GetCreateCost();
	MaxRequestedCastCost = max(MaxRequestedCastCost, cost);
}

void GComputerPlayer::ProcessLeashes()
{
	Creature* creature = GetCreature();
	if (creature == NULL)
	{
		return;
	}
	GameThingWithPos* leashedTo = GetObjectCreatureLeashedTo();
	if (leashedTo == NULL)
	{
		return;
	}
	GLeashStatus* leash = GetCreature()->GetPlayer()->GetLeaderInterfaceStatus()->LeashStatus;
	if (leash->LeashType != LEASH_TYPE_EVIL)
	{
		return;
	}
	Creature* target = leashedTo->CastCreature();
	if (target == NULL)
	{
		return;
	}
	if (Influence::CalculatePlayerInfluence(target->Pos, GetPlayer(), 0, INFL_CALC_TYPE_DEFAULT, 1) <= 0.0f ||
	    GetCreature()->mind->agenda.CurrentPlan.CreatureDesire == CREATURE_DESIRE_TO_RESTORE_HEALTH)
	{
		leash->ObjectAttachedTo = NULL;
		leash->SetOn(creature, 0);
	}
}

bool GComputerPlayer::ActionPickupObject(GameThingWithPos* object)
{
	if (!(object->Flags &
	      (GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE | GAME_THING_WITH_POS_FLAG_IN_CREATURE_HAND)))
	{
		ActionState->AddSubAction(PLAYER_SUB_ACTION_PICK_UP_OBJECT,
		                          PlayerSubActionArgument::CreateList(NEW(1712) PlayerSubActionArgument(object),
		                                                              NEW(1713)
		                                                                  PlayerSubActionArgument(GetHandSpeed())));
		return true;
	}
	return false;
}

bool GComputerPlayer::IsGameInPause()
{
	HelpSystem* help = GGame::g_game->help_system;
	bool32_t    widescreen = help->WideScreen && help->WideScreenControl;
	if (Queue.count == 0 && !PerformingForcedAction)
	{
		if (help->WideScreen | widescreen)
		{
			return true;
		}
	}
	return false;
}

float GComputerPlayer::GetDesireToUseCreature()
{
	Creature* creature = GetCreature();
	if (creature != NULL)
	{
		GInterfaceStatus* interfaceStatus = creature->GetInterfaceStatusLeashOn();
		if (interfaceStatus != NULL)
		{
			float leashedTime =
				(float)(uint32_t)(GGame::g_game->data.GameTurn - interfaceStatus->LeashStatus->TimeAttached);
			if (leashedTime > 450.0f && !creature->IsFighting())
			{
				leashedTime = (leashedTime - 450.0f) * (1.0f / 450.0f);
				float             life = creature->GetLife() > 0.5f ? 1.0f : creature->GetLife();
				CreaturePhysical* body = creature->physical;
				float             rest = body->Exhaustion < 0.5f ? 1.0f : 1.0f - body->Exhaustion;
				float             energy = body->Energy > 0.5f ? 1.0f : body->Energy;
				float             desire = life * energy * rest;
				if (creature->mind->agenda.CurrentPlan.CreatureDesire == CREATURE_DESIRE_TO_RESTORE_HEALTH)
				{
					desire = 0.0f;
				}
				desire *= leashedTime;
				return min(desire, 1.0f);
			}
		}
		else
		{
			return 1.0f;
		}
	}
	return 0.0f;
}
