#include "GameTimeConstants.h"
#include <Lionhead/LH3DLib/development/RPHolder.h>
#include "Forest.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For TWO_PI */

#include "BigForest.h"    /* For BigForest */
#include "FootpathLink.h" /* For FootpathLink */
#include "ForestInfo.h"   /* For GForestInfo */
#include "Game.h"         /* For GGame */
#include "GameOSFile.h"   /* For GameOSFile */
#include "Player.h"       /* For GPlayer */
#include "Rand.h"         /* For GAME_RAND */
#include "Script.h"       /* For SCRIPT_FEATURE_COMMANDS */
#include "Setup.h"        /* For GSetup */
#include "Town.h"         /* For Town */
#include "Utils.h"        /* For GUtils */
#include "WinCondition.h" /* For WC_GROW_TREES */

GForestInfo GForestInfo::Info;

uint32_t Forest::NextId = 1;
uint32_t Forest::LastTreeCreatedTurn = 0;

Forest::Forest(const MapCoords& coords, GameThing* creator)
	: Container(coords, GForestInfo::GetInfo(), creator == NULL ? NULL : creator->GetPlayer())
{
	IsScenic = false;
	FootpathLink = NULL;
	BigForestObject = NULL;
	GGame::g_game->GameLists.forests.AddToFirst(this);
	id = NextId++;
}

bool32_t Forest::IsFunctional()
{
	return IsAvailable() == true && GetCount() != 0;
}

uint32_t Forest::GetCreatureBeliefType()
{
	return 1;
}

uint32_t Forest::GetCreatureBeliefListType()
{
	return 0;
}

bool32_t Forest::IsSuitableForCreatureActivity()
{
	return true;
}

bool32_t Forest::IsActivityObjectWhichAngerAppliesTo(Creature* creature)
{
	return true;
}

const char* Forest::GetText()
{
	return "Forest";
}

bool32_t Forest::IsForest()
{
	return true;
}

bool32_t Forest::IsFootpathLink()
{
	return true;
}

GFootpathLink* Forest::GetFootpathLink()
{
	return FootpathLink;
}

uint32_t Forest::GetSaveType()
{
	return GAME_THING_TYPE_FOREST;
}

char* Forest::GetDebugText()
{
	return "Forest:";
}

Forest::Forest(const MapCoords& coords, uint32_t forest_id) : Container(coords, GForestInfo::GetInfo(), NULL)
{
	IsScenic = false;
	FootpathLink = NULL;
	BigForestObject = NULL;
	if (forest_id == 0)
	{
		id = NextId++;
	}
	else
	{
		id = forest_id;
		if (NextId < forest_id)
		{
			NextId = forest_id + 1;
		}
	}
	GGame::g_game->GameLists.forests.AddToFirst(this);
}

void Forest::ToBeDeleted(bool32_t delete_now)
{
	Trees0.ToBeDeletedAll();
	Trees1.ToBeDeletedAll();
	GGame::g_game->GameLists.forests.Remove(this);
	RemoveForestFromTowns(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

void Forest::ProcessForests()
{
	FOREACH_LH_LIST_HEAD_SAFE(Forest, forest, GGame::g_game->GameLists.forests)
	{
		forest->Process();
	}
}

void Forest::Process()
{
	if (BigForestObject == NULL && Trees0.GetSize() == 0 && Trees1.GetSize() == 0)
	{
		if (EmptyCountdown != 0)
		{
			EmptyCountdown--;
			if (EmptyCountdown < 2)
			{
				ToBeDeleted(false);
			}
		}
		else
		{
			EmptyCountdown = 2000;
		}
	}
	else if (IsScenic != true)
	{
		OrderedNode<SortTreesOnDistanceFromForest>* node = Trees1.GetHead();
		while (node != NULL)
		{
			OrderedNode<SortTreesOnDistanceFromForest>* next = node->next;
			SortTreesOnDistanceFromForest*              tree = node->GetData();
			if (tree->Process() == 0)
			{
				Trees1.Remove(tree);
				Trees0.Insert(tree);
			}
			node = next;
		}
		float chance = 2000.0f + (GAME_FLOAT_RAND(166, 1000.0f));
		float density = min(Trees0.GetSize() / 20.0f, 1.0f);
		float growth = density * ((GGame::g_game->GetGameTurn() - LastTreeCreatedTurn) / 300.0f);
		TurnsSinceTreeCreated++;
		if (chance < TurnsSinceTreeCreated * growth)
		{
			TurnsSinceTreeCreated = 0;
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
			Tree* tree = CreateNewTreeIfPossible();
			if (tree != NULL)
			{
				GPlayer* player = tree->Pos.CalculateMostInfluentialPlayer();
				if (player != NULL && !player->IsNeutral())
				{
					player->AddToCondition(WC_GROW_TREES, 1);
				}
			}
#else
			CreateNewTreeIfPossible();
#endif
		}
	}
}

Tree* Forest::CreateNewTreeIfPossible()
{
	long                                        count = GAME_RAND(191, Trees0.GetSize() / 2 + 1);
	OrderedNode<SortTreesOnDistanceFromForest>* node = Trees0.GetHead();
	while (count > 0 && node != NULL)
	{
		node = node->next;
		count--;
	}
	return TryToCreateTreeAt(node->GetData());
}

Tree* Forest::TryToCreateTreeAt(Tree* tree)
{
	MapCoords pos = tree->Pos;
	float     angle = (GAME_FLOAT_RAND(212, TWO_PI));
	for (float tries = 0.0f; tries < 32.0f; tries += 1.0f, angle += TWO_PI / 32)
	{
		uint32_t distance = GAME_RAND(215, 5) + 5;
		for (float i = 0.0f; i < 5.0f; i += 1.0f)
		{
			MapCoords newPos = pos + GUtils::GetPosFromAngle(angle, (float)distance);
			if (Tree::IsOkToCreateAtPos(newPos))
			{
				LastTreeCreatedTurn = GGame::g_game->GetGameTurn();
				return Tree::Create(newPos, tree->GetInfo(), this, GAME_FLOAT_RAND(222, 0.4f) + 0.8f,
				                    (GAME_FLOAT_RAND(222, TWO_PI)), 0.1f);
			}
			distance = (distance + 2) % 10;
		}
	}
	return NULL;
}

Forest* Forest::FindClosestForest(const MapCoords& pos, float max_distance, bool32_t empty_only)
{
	Forest* closest = NULL;
	for (Forest* forest = GGame::g_game->GameLists.forests.Get(); forest != NULL; forest = forest->next.Get())
	{
		float distance = GUtils::GetDistanceInMetres(pos, forest->Pos);
		if (distance < max_distance)
		{
			if (empty_only)
			{
				if (forest->GetCount() != 0 || forest->BigForestObject != NULL)
				{
					continue;
				}
			}
			else if (forest->GetCount() == 0)
			{
				continue;
			}
			max_distance = distance;
			closest = forest;
		}
	}
	return closest;
}

void Forest::RemoveTree(Tree* tree)
{
	SortTreesOnDistanceFromForest* sortTree = (SortTreesOnDistanceFromForest*)tree;
	if (tree->IsGrowing())
	{
		if (Trees1.GetSize() == 0 || !Trees1.Remove(sortTree))
		{
			Trees0.Remove(sortTree);
		}
	}
	else
	{
		if (Trees0.GetSize() == 0 || !Trees0.Remove(sortTree))
		{
			Trees1.Remove(sortTree);
		}
	}
}

void Forest::AddTree(Tree* tree)
{
	tree->forest = this;
	if (!tree->IsGrowing())
	{
		Trees0.Insert((SortTreesOnDistanceFromForest*)tree);
	}
	else
	{
		Trees1.Insert((SortTreesOnDistanceFromForest*)tree);
	}
}

float Forest::DecayTrees(long max_trees, float amount)
{
	float                                       total = 0.0f;
	long                                        count = 0;
	OrderedNode<SortTreesOnDistanceFromForest>* next;
	OrderedNode<SortTreesOnDistanceFromForest>* node;
	for (node = Trees1.GetHead(); node != NULL; node = next)
	{
		next = node->next;
		float decayed = node->GetData()->Decay(amount);
		if (decayed > 0.0f)
		{
			total += decayed;
			count++;
		}
	}
	for (node = Trees0.GetHead(); node != NULL; node = next)
	{
		next = node->next;
		float decayed = node->GetData()->Decay(amount);
		if (decayed > 0.0f)
		{
			total += decayed;
			count++;
		}
	}
	return total;
}

float Forest::GrowTrees(long max_trees, float amount)
{
	float                                       total = 0.0f;
	long                                        count = 0;
	OrderedNode<SortTreesOnDistanceFromForest>* next;
	OrderedNode<SortTreesOnDistanceFromForest>* node;
	for (node = Trees1.GetHead(); node != NULL; node = next)
	{
		next = node->next;
		float grown = node->GetData()->Grow(amount, false, false);
		if (grown > 0.0f)
		{
			total += grown;
			count++;
		}
	}
	for (node = Trees0.GetHead(); node != NULL; node = next)
	{
		next = node->next;
		float grown = node->GetData()->Grow(amount, false, false);
		if (grown > 0.0f)
		{
			total += grown;
			count++;
		}
	}
	return total;
}

Tree* Forest::GetTree(unsigned long index)
{
	if (index >= GetCount())
	{
		return NULL;
	}
	OrderedNode<SortTreesOnDistanceFromForest>* node;
	if (index < Trees1.GetSize())
	{
		for (node = Trees1.GetHead(); node != NULL; node = node->next)
		{
			if (index-- == 0)
			{
				return node->GetData();
			}
		}
	}
	index -= Trees1.GetSize();
	for (node = Trees0.GetHead(); node != NULL; node = node->next)
	{
		if (index-- == 0)
		{
			return node->GetData();
		}
	}
	return NULL;
}

Tree* Forest::GetNextTree(Tree* tree)
{
	OrderedNode<SortTreesOnDistanceFromForest>* node;
	if (tree == NULL)
	{
		if (Trees1.GetHead() != NULL)
		{
			return Trees1.GetHead()->GetData();
		}
		if (Trees0.GetHead() != NULL)
		{
			return Trees0.GetHead()->GetData();
		}
		return NULL;
	}
	for (node = Trees1.GetHead(); node != NULL; node = node->next)
	{
		if (node->GetData() == tree)
		{
			node = node->next;
			if (node != NULL)
			{
				return node->GetData();
			}
			if (Trees0.GetHead() != NULL)
			{
				return Trees0.GetHead()->GetData();
			}
			return NULL;
		}
	}
	for (node = Trees0.GetHead(); node != NULL; node = node->next)
	{
		if (node->GetData() == tree)
		{
			node = node->next;
			if (node != NULL)
			{
				return node->GetData();
			}
			return NULL;
		}
	}
	return NULL;
}

void Forest::StartTreeGrowing(Tree* tree)
{
	Trees0.Remove((SortTreesOnDistanceFromForest*)tree);
	Trees1.Insert((SortTreesOnDistanceFromForest*)tree);
	tree->Growing = true;
}

float Forest::GetHeightHighestTree()
{
	float                                       highest = 0.0f;
	OrderedNode<SortTreesOnDistanceFromForest>* next;
	OrderedNode<SortTreesOnDistanceFromForest>* node;
	for (node = Trees1.GetHead(); node != NULL; node = next)
	{
		next = node->next;
		float height = node->GetData()->GetHeight();
		highest = max(highest, height);
	}
	for (node = Trees0.GetHead(); node != NULL; node = next)
	{
		next = node->next;
		float height = node->GetData()->GetHeight();
		highest = max(highest, height);
	}
	return highest;
}

uint32_t Forest::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	uint32_t saved = CheckAndSetSaved();
	if (saved && IsScenic != true && GetWoodValue() != 0.0f)
	{
		MapCoords offset;
		char      text[200];
		char      coordText[100];
		if (&coords != NULL)
		{
			offset = Pos - coords;
		}
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_FOREST), id,
		        Pos.ConvertToText(coordText));
		GSetup::WriteToFile(this, file, text, strlen(text));
		if (GetFootpathLink() != NULL)
		{
			GetFootpathLink()->SaveObject(file, &coords);
		}
	}
	return saved;
}

float SortTreesOnDistanceFromForest::DistanceToForest()
{
	if (GetForest() == NULL)
	{
		return 0.0f;
	}
	return GUtils::GetDistanceInMetres(Pos, GetForest()->Pos);
}

void Forest::MoveTo(const MapCoords& coords)
{
	Pos = coords;
	LHOrderedLinkedList<SortTreesOnDistanceFromForest> sorted;
	OrderedNode<SortTreesOnDistanceFromForest>*        node;
	while ((node = Trees1.GetHead()) != NULL)
	{
		sorted.Insert(node->GetData());
		Trees1.Remove(node->GetData());
	}
	while ((node = sorted.GetHead()) != NULL)
	{
		Trees1.Insert(node->GetData());
		sorted.Remove(node->GetData());
	}
	while ((node = Trees0.GetHead()) != NULL)
	{
		sorted.Insert(node->GetData());
		Trees0.Remove(node->GetData());
	}
	while ((node = sorted.GetHead()) != NULL)
	{
		Trees0.Insert(node->GetData());
		sorted.Remove(node->GetData());
	}
}

Tree* Forest::GetForestCentreTree()
{
	Tree* growing = NULL;
	Tree* mature = NULL;
	if (Trees1.GetHead() != NULL)
	{
		growing = Trees1.GetHead()->GetData();
	}
	if (Trees0.GetHead() != NULL)
	{
		mature = Trees0.GetHead()->GetData();
	}
	if (growing == NULL)
	{
		return mature;
	}
	if (mature == NULL)
	{
		return growing;
	}
	float growingDistance = GUtils::GetDistanceInMetres(growing->Pos, Pos);
	float matureDistance = GUtils::GetDistanceInMetres(mature->Pos, Pos);
	return growingDistance < matureDistance ? growing : mature;
}

bool32_t Forest::AddFootpath(GFootpath* footpath)
{
	if (GetFootpathLink() == NULL)
	{
		FootpathLink = NEW(579) GFootpathLink;
	}
	GetFootpathLink()->AddFootpath(footpath);
	return true;
}

bool32_t Forest::RemoveFootpath(GFootpath* footpath)
{
	if (GetFootpathLink() == NULL)
	{
		FootpathLink->RemoveFootpath(footpath);
		return true;
	}
	return false;
}

uint32_t Forest::GetNearestPathTo(const MapCoords& coords, float max_distance, bool32_t backwards)
{
	return 0;
}

float Forest::GetDesireDistanceModifierForLair(float distance, float max_distance)
{
	GUtils::SigmoidThreshold(-0.9f, (float)(GetCount() / 20));
	return GUtils::SigmoidThreshold(-0.9f, -(distance / max_distance));
}

void Forest::UseFootpathIfNecessary(Living* living, const MapCoords& coords, unsigned char state)
{
	if (GetFootpathLink() != NULL)
	{
		GetFootpathLink()->UseFootpathIfNecessary(living, coords, state, this);
		return;
	}
	GameThingWithPos::UseFootpathIfNecessary(living, coords, state);
}

MapCoords Forest::GetNearestEdgeToPos(const MapCoords& pos)
{
	if (BigForestObject != NULL)
	{
		MapCoords edge = BigForestObject->GetNearestEdgeToPos(pos);
		return edge;
	}
	return Pos;
}

void Forest::RemoveForestFromTowns(Forest* forest)
{
	for (LHLinkedNode<Town*>* node = GGame::g_game->GameLists.TownList.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		node->payload->RemoveForest(forest);
	}
}

bool32_t Forest::Save(GameOSFile& file)
{
	if (Container::Save(file))
	{
		file.WriteIt(IsScenic);
		file.WritePtr(FootpathLink);
		file.WriteIt(id);
		file.WriteSafe(Trees0);
		file.WriteSafe(Trees1);
		file.WritePtr(BigForestObject);
		file.WriteIt(LastTreeCreatedTurn);
		file.WriteIt(NextId);
		return true;
	}
	return false;
}

bool32_t Forest::Load(GameOSFile& file)
{
	if (Container::Load(file))
	{
		file.ReadIt(IsScenic);
		file.ReadPtr((GameThing**)&FootpathLink);
		file.ReadIt(id);
		file.ReadSafe(Trees0);
		file.ReadSafe(Trees1);
		file.ReadPtr((GameThing**)&BigForestObject);
		file.ReadIt(LastTreeCreatedTurn);
		file.ReadIt(NextId);
		return true;
	}
	return false;
}

float Forest::GetWoodValue()
{
	float value = 0.0f;
	if (BigForestObject != NULL)
	{
		value = BigForestObject->GetWoodValue();
	}
	for (LHOrderedLinkedListIterator<SortTreesOnDistanceFromForest> iterator(Trees1); iterator.MoreToDo(); iterator++)
	{
		value += iterator.Get()->GetWoodValue();
	}
	for (LHOrderedLinkedListIterator<SortTreesOnDistanceFromForest> iterator0(Trees0); iterator0.MoreToDo();
	     iterator0++)
	{
		value += iterator0.Get()->GetWoodValue();
	}
	return value;
}

void Forest::OnClearMap()
{
	LastTreeCreatedTurn = 0;
	NextId = 1;
}
