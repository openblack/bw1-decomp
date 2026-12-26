#if defined(VERSION_BW1W100)
class CreatureBeliefAboutAbode;
class CreatureBelief;
class CreatureBeliefAboutContext;
class CreatureBeliefAboutFlock;
class CreatureBeliefAboutCitadel;
class CreatureBeliefAboutCreature;
class CreatureBeliefSmall;
class CreatureBeliefAboutForest;
class CreatureBeliefAboutVillager;
class CreatureBeliefAboutTown;
class AttributeCreatureDominantDesire;
class AttributeCreatureHeight;
class AttributeMobileObjectType;
class AttributeCreatureSpellKnowledge;
class AttributeAbodeType;
class AttributeCreatureWhatHeIsCarrying;
class AttributeForestSize;
class AttributeAbodeBeingBuilt;
#elif defined(VERSION_BW1W110)
class CreatureBeliefAboutCitadel;
class CreatureBelief;
class CreatureBeliefAboutCreature;
class CreatureBeliefAboutForest;
class CreatureBeliefSmall;
class CreatureBeliefAboutAbode;
class CreatureBeliefAboutVillager;
class CreatureBeliefAboutContext;
class CreatureBeliefAboutTown;
class CreatureBeliefAboutFlock;
class AttributeCreatureHeight;
class AttributeCreatureWhatHeIsCarrying;
class AttributeForestSize;
class AttributeAbodeBeingBuilt;
class AttributeMobileObjectType;
class AttributeCreatureSpellKnowledge;
class AttributeAbodeType;
class AttributeCreatureDominantDesire;
#elif defined(VERSION_BW1W130)
class CreatureBeliefAboutAbode;
class CreatureBelief;
class CreatureBeliefAboutVillager;
class CreatureBeliefAboutContext;
class CreatureBeliefAboutTown;
class CreatureBeliefAboutFlock;
class CreatureBeliefAboutCitadel;
class CreatureBeliefSmall;
class CreatureBeliefAboutCreature;
class CreatureBeliefAboutForest;
class AttributeForestSize;
class AttributeCreatureDominantDesire;
class AttributeCreatureHeight;
class AttributeMobileObjectType;
class AttributeCreatureSpellKnowledge;
class AttributeAbodeType;
class AttributeCreatureWhatHeIsCarrying;
class AttributeAbodeBeingBuilt;
#elif defined(VERSION_BW1WCI)
class CreatureBeliefSmall;
class CreatureBelief;
class CreatureBeliefAboutVillager;
class CreatureBeliefAboutTown;
class CreatureBeliefAboutFlock;
class CreatureBeliefAboutAbode;
class CreatureBeliefAboutCitadel;
class CreatureBeliefAboutContext;
class CreatureBeliefAboutCreature;
class CreatureBeliefAboutForest;
class AttributeCreatureHeight;
class AttributeMobileObjectType;
class AttributeAbodeType;
class AttributeCreatureDominantDesire;
class AttributeCreatureSpellKnowledge;
class AttributeCreatureWhatHeIsCarrying;
class AttributeAbodeBeingBuilt;
class AttributeForestSize;
#else
class CreatureBeliefAboutFlock;
class CreatureBelief;
class CreatureBeliefAboutCitadel;
class CreatureBeliefSmall;
class CreatureBeliefAboutCreature;
class CreatureBeliefAboutForest;
class CreatureBeliefAboutAbode;
class CreatureBeliefAboutVillager;
class CreatureBeliefAboutContext;
class CreatureBeliefAboutTown;
class AttributeMobileObjectType;
class AttributeAbodeType;
class AttributeCreatureDominantDesire;
class AttributeAbodeBeingBuilt;
class AttributeCreatureHeight;
class AttributeCreatureSpellKnowledge;
class AttributeCreatureWhatHeIsCarrying;
class AttributeForestSize;
#endif

#include "CreaturePlanConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "CreatureMentalAttributeTest.h"
#include "CreatureLearning.h"

#include "ColourConstants.h" /* For White */

#include <chlasm/Enum.h> /* For INVALID_CREATURE_DESIRE, MAGIC_TYPE_LAST, OBJECT_TYPE_LAST */

#include "Abode.h"
#include "Creature.h"
#include "CreatureMentalBelief.h"
#include "CreatureMentalDesire.h"
#include "Forest.h"

#include <Lionhead/LHLog/ver4.0/LHSPrintf.h> /* For LHSPrintf */
#include <chlasm/AllMeshes.h>                /* For enum MESH_LIST */
#include <math.h>

float AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_LAST] = {
	-1.0f, -0.8f, -0.6f, -0.4f, -0.2f, 0.0f, 0.2f, 0.4f, 0.6f, 0.8f, 1.0f,
};

char AttributeTest::FeedbackNames[FINE_GRAINED_FEEDBACK_LAST][64] = {
	"Totally Bad",   "Very Bad",   "Bad",  "Quite Bad", "Slightly Bad", "OK",
	"Slightly Good", "Quite Good", "Good", "Very Good", "Totally Good",
};

uint32_t AttributeTest::MeshTable[OBJECT_TYPE_LAST] = {
	0,
	MSH_F_FOREST,
	MSH_B_DUMMY_CITADEL,
	MSH_B_CELT_1,
	MSH_B_DUMMY_CITADEL,
	MSH_T_CEDAR,
	MSH_P_NORS_M_A_1,
	MSH_A_COW_1,
	0,
	0,
	0,
	0,
	MSH_O_ROCK_LIMESTONE,
	MSH_O_CREATURE_TURD,
	MSH_I_FOOD,
	0,
	MSH_S_GRAIN_PILE,
};

// BW1W120 004d69a0
static bool32_t IsBasicAttribute(ATTRIBUTE_TYPE type);
// BW1W120 004d6870
static void UpdateExamplesFromParent(AttributeTest* test, AttributeTest* parent, ATTRIBUTE_TYPE type,
                                     unsigned long value);
// BW1W120 004d69b0
static void UpdateAttributesToConsiderFromParent(AttributeTest* test, AttributeTest* parent, ATTRIBUTE_TYPE type,
                                                 unsigned long value, DecisionTreeAgenda* agenda);
// BW1W120 004d6130 BW1M119 inlined
static CreatureBelief* CreateBeliefOfType(CREATURE_BELIEF_TYPE type);
// BW1W120 004d7210 BW1M119 null
static void DumpText(int indent, const char* text);

void DecisionTreeAgenda::Initialise(LHLinkedList<CreatureLearningEpisode*>& examples)
{
	Clear();
	CurrentTree.Root = CurrentNode = NEW(16) AttributeTest(this, examples);
}

void DecisionTreeAgenda::AddExample(CreatureLearningEpisode* episode)
{
	if (Examples.count >= DECISION_TREE_MAX_EXAMPLES)
	{
		Examples.Remove(Examples.GetHead());
	}
	Examples.Add(episode);
}

void DecisionTreeAgenda::ConstructBestTreeForExamples()
{
	ConstructBestTreeForExamples(Examples);
}

void DecisionTreeAgenda::ConstructBestTreeForExamples(LHLinkedList<CreatureLearningEpisode*>& examples)
{
	Initialise(examples);
	while (true)
	{
		if (!CurrentNode->NeedsChildren)
		{
			break;
		}
		CurrentNode->Construct(this);
	}
}

DecisionTree::DecisionTree(DECISION_TREE_TYPE tree_type, CREATURE_DESIRES desire, CREATURE_ACTION action)
{
	Root = NEW(57) AttributeTest(tree_type, desire, action);
	Cost = 0.0f;
}

DecisionTree::DecisionTree(AttributeTest* root)
{
	Root = root;
	Cost = 0.0f;
}

DecisionTreeAgenda::DecisionTreeAgenda(DECISION_TREE_TYPE type, CREATURE_DESIRES desire)
	: BestTree(type, desire, (CREATURE_ACTION)0), CurrentTree(type, desire, (CREATURE_ACTION)0)
{
	Desire = desire;
	TreeType = type;
	CurrentNode = NULL;
}

DecisionTreeAgenda::DecisionTreeAgenda(CREATURE_ACTION action)
	: BestTree(DECISION_TREE_TYPE_ACTION, (CREATURE_DESIRES)0, action),
	  CurrentTree(DECISION_TREE_TYPE_ACTION, (CREATURE_DESIRES)0, action)
{
	Action = action;
	CurrentNode = NULL;
	TreeType = DECISION_TREE_TYPE_ACTION;
}

DecisionTreeAgenda::~DecisionTreeAgenda()
{
	Examples.DeleteAll();
	DeleteTree(CurrentTree.Root);
	DeleteTree(BestTree.Root);
}

CreatureLearningEpisode::~CreatureLearningEpisode()
{
	delete Context;
}

void DecisionTreeAgenda::Clear()
{
	DeleteTree(BestTree.Root);
	DeleteTree(CurrentTree.Root);
	BestTree.Root = CurrentTree.Root = CurrentNode = NULL;
}

void DecisionTreeAgenda::DeleteTree(AttributeTest* root)
{
	if (root)
	{
		LHLinkedList<AttributeTest*> nodes;
		uint32_t                     i = 0;
		nodes.AddToLast(root);
		for (; i < nodes.count; i++)
		{
			AttributeTest* test = nodes.GetNodeAtPosition(i)->payload;
			for (LHLinkedNode<AttributeTest*>* child = test->Children.GetStart(); child != NULL;
			     child = child->next.Get())
			{
				nodes.AddToLast(child->payload);
			}
			delete test;
		}
		nodes.RemoveAll();
	}
}

int DecisionTree::CalculateChecksum()
{
	int                          checksum = (int)(Cost * 1000.0f);
	LHLinkedList<AttributeTest*> nodes;
	uint32_t                     i = 0;
	nodes.AddToLast(Root);
	for (; i < nodes.count; i++)
	{
		AttributeTest* test = nodes.GetNodeAtPosition(i)->payload;
		for (LHLinkedNode<AttributeTest*>* child = test->Children.GetStart(); child != NULL; child = child->next.Get())
		{
			nodes.AddToLast(child->payload);
		}
		checksum += test->CalculateChecksum();
	}
	nodes.RemoveAll();
	return checksum;
}

uint32_t DecisionTree::CountNodes(AttributeTest* root)
{
	uint32_t                     count = 0;
	LHLinkedList<AttributeTest*> nodes;
	for (LHLinkedNode<AttributeTest*>* child = root->Children.GetStart(); child != NULL; child = child->next.Get())
	{
		nodes.Add(child->payload);
	}
	while (nodes.count > 0)
	{
		count++;
		AttributeTest* test = nodes.GetHead();
		for (LHLinkedNode<AttributeTest*>* child = test->Children.GetStart(); child != NULL; child = child->next.Get())
		{
			nodes.AddToLast(child->payload);
		}
		nodes.Remove(test);
	}
	return count;
}

int AttributeTest::CalculateChecksum()
{
	return (int)(Entropy * 1000.0f) - (int)(Gain * -1000.0f) + Result + Children.count + AttributesToConsider.Size() +
	       NeedsChildren + ParentAttributeValue.Value + ParentAttributeValue.Attribute + Examples.count;
}

void DecisionTreeAgenda::CopyTreeToTree(DecisionTree& source, DecisionTree& destination)
{
	uint32_t       i = 0;
	AttributeTest* copy = NULL;

	static LHStack<AttributeTest*, DECISION_TREE_STACK_SIZE> sources;
	static LHStack<AttributeTest*, DECISION_TREE_STACK_SIZE> parents;

	sources.Push(source.Root);
	parents.Push(NULL);
	destination.Root = NULL;
	for (; i < sources.Size(); i++)
	{
		AttributeTest* original = sources[i];
		AttributeTest* parent = parents[i];
		copy = NEW(219) AttributeTest(original, parent);
		if (destination.Root == NULL)
		{
			destination.Root = copy;
		}
		if (parent)
		{
			parent->Children.AddToLast(copy);
		}
		for (LHLinkedNode<AttributeTest*>* child = original->GetChildren().GetStart(); child != NULL;
		     child = child->next.Get())
		{
			sources.Push(child->payload);
			parents.Push(copy);
		}
	}
	sources.SetToZero();
	parents.SetToZero();
	destination.Cost = source.Cost;
}

void DecisionTreeAgenda::GoToNextSibling(AttributeTest* test)
{
	if (test)
	{
		while (true)
		{
			AttributeTest* parent = test->Parent;
			if (!parent)
			{
				break;
			}
			AttributeTest* next = parent->Children.FindNext(test);
			if (next)
			{
				CurrentNode = next;
				return;
			}
			test = parent;
		}
	}
	if (CurrentTree.IsBetterThan(BestTree))
	{
		DeleteTree(BestTree.Root);
		CopyTreeToTree(CurrentTree, BestTree);
	}
}

void DecisionTreeAgenda::GoToFirstChild(AttributeTest* test)
{
	CurrentNode = test->Children.GetStart()->payload;
}

bool32_t DecisionTree::IsBetterThan(DecisionTree& other)
{
	if (other.Root == NULL || Cost < other.Cost)
	{
		return true;
	}
	return false;
}

AttributeTest* DecisionTree::CalculateTestForBelief(CreatureBelief* belief)
{
	return AttributeTest::CalculateTestForBelief(Root, belief);
}

float DecisionTree::CalculateUtility(CreatureBelief* belief)
{
	return AttributeTest::CalculateUtility(Root, belief);
}

AttributeTest* DecisionTree::FindBestNodeInTree()
{
	return AttributeTest::FindBestNodeInTree(Root);
}

AttributeTest::AttributeTest(DECISION_TREE_TYPE tree_type, CREATURE_DESIRES desire, CREATURE_ACTION action)
	: ParentAttributeValue(ATTRIBUTE_TYPE_LAST, 0)
{
	Entropy = 0.0f;
	Gain = 0.0f;
	Parent = NULL;
	NeedsChildren = true;
	InitialiseAttributesToConsider(tree_type, desire, action);
	TestedAttribute = ATTRIBUTE_TYPE_LAST;
	Result = FINE_GRAINED_FEEDBACK_NEUTRAL;
}

AttributeTest::~AttributeTest()
{
	Examples.RemoveAll();
	Children.RemoveAll();
}

AttributeTest::AttributeTest(DecisionTreeAgenda* agenda, LHLinkedList<CreatureLearningEpisode*>& examples)
	: ParentAttributeValue(ATTRIBUTE_TYPE_LAST, 0)
{
	for (LHLinkedNode<CreatureLearningEpisode*>* node = examples.GetStart(); node != NULL; node = node->next.Get())
	{
		Examples.AddToLast(node->payload);
	}
	Entropy = CalculateEntropy(examples);
	Parent = NULL;
	NeedsChildren = true;
	InitialiseAttributesToConsider(agenda->TreeType, agenda->Desire, agenda->Action);
	TestedAttribute = ATTRIBUTE_TYPE_LAST;
	Result = ATTRIBUTE_TEST_NO_RESULT;
}

AttributeTest::AttributeTest(ATTRIBUTE_TYPE type, unsigned long value, AttributeTest* parent,
                             DecisionTreeAgenda* agenda)
	: ParentAttributeValue(ATTRIBUTE_TYPE_LAST, 0)
{
	UpdateExamplesFromParent(this, parent, type, value);
	Entropy = CalculateEntropy(Examples);
	Parent = parent;
	ParentAttributeValue.Attribute = type;
	ParentAttributeValue.Value = value;
	NeedsChildren = true;
	UpdateAttributesToConsiderFromParent(this, parent, type, value, agenda);
	TestedAttribute = ATTRIBUTE_TYPE_LAST;
	Result = ATTRIBUTE_TEST_NO_RESULT;
}

AttributeTest::AttributeTest(AttributeTest* source, AttributeTest* parent)
	: ParentAttributeValue(ATTRIBUTE_TYPE_LAST, 0)
{
	for (LHLinkedNode<CreatureLearningEpisode*>* node = source->GetExamples().GetStart(); node != NULL;
	     node = node->next.Get())
	{
		Examples.AddToLast(node->payload);
	}
	Entropy = source->GetEntropy();
	Parent = parent;
	ParentAttributeValue = source->GetParentAttributeValue();
	NeedsChildren = false;
	for (uint32_t i = 0; i < source->GetAttributesToConsider().Size(); i++)
	{
		AttributesToConsider.Push(source->GetAttributesToConsider()[i]);
	}
	TestedAttribute = source->TestedAttribute;
	Gain = source->GetGain();
	Result = source->Result;
}

void AttributeTest::Construct(DecisionTreeAgenda* agenda)
{
	if (AttributesToConsider.Size() == 0 || IsPure())
	{
		Result = FindCommonResult();
		agenda->CurrentTree.Cost += Entropy;
		agenda->GoToNextSibling(this);
	}
	else
	{
		LHOrderedLinkedList<AttributeChoice> choices;
		CalculateTestList(choices);
		AttributeChoice* best = choices.GetHead()->data;
		if (best->Gain > 0.0f)
		{
			TestedAttribute = best->Attribute;
			CreateChildren(agenda);
			Gain = best->Gain;
			agenda->GoToFirstChild(this);
		}
		else
		{
			Result = FindCommonResult();
			agenda->CurrentTree.Cost += Entropy;
			agenda->GoToNextSibling(this);
		}
		choices.DeleteAll();
	}
	NeedsChildren = false;
}

AttributeTest* AttributeTest::CalculateTestForBelief(AttributeTest* test, CreatureBelief* belief)
{
	while (test->Result == ATTRIBUTE_TEST_NO_RESULT)
	{
		unsigned long value;
		belief->FindAttributeValue(test->TestedAttribute, &value);
		for (LHLinkedNode<AttributeTest*>* child = test->Children.GetStart(); child != NULL; child = child->next.Get())
		{
			if (child->payload->ParentAttributeValue.Value == value)
			{
				test = child->payload;
				break;
			}
		}
	}
	return test;
}

AttributeTest* AttributeTest::FindBestNodeInTree(AttributeTest* root)
{
	AttributeTest*               best = NULL;
	int                          bestResult = ATTRIBUTE_TEST_NO_RESULT;
	LHLinkedList<AttributeTest*> queue;

	if (root)
	{
		queue.Add(root);
		while (queue.count > 0)
		{
			AttributeTest* current = queue.GetAtPosition(0);
			if (current->Result >= bestResult)
			{
				best = current;
				bestResult = current->Result;
			}
			queue.Remove(current);
			for (LHLinkedNode<AttributeTest*>* child = current->GetChildren().GetStart(); child != NULL;
			     child = child->next.Get())
			{
				queue.AddToLast(child->payload);
			}
		}
	}
	return best;
}

float AttributeTest::CalculateUtility(AttributeTest* test, CreatureBelief* belief)
{
	if (test)
	{
		return FineGrainedFeedbackValues[CalculateTestForBelief(test, belief)->Result];
	}
	return 0.0f;
}

AttributeArrayEntry* AttributeTest::AttributeArray[ATTRIBUTE_TYPE_LAST];

void AttributeTest::CreateAttributeArray()
{
	Attribute* attribute;

	attribute = NEW(565) AttributeAllegiance;
	AttributeArray[ATTRIBUTE_TYPE_ALLEGIANCE] = NEW(566) AttributeArrayEntry(attribute, "Allegiance");

	attribute = NEW(569) AttributeOrigin;
	AttributeArray[ATTRIBUTE_TYPE_ORIGIN] = NEW(570) AttributeArrayEntry(attribute, "Origin");

	attribute = NEW(573) AttributeAnimate;
	AttributeArray[ATTRIBUTE_TYPE_ANIMATE] = NEW(574) AttributeArrayEntry(attribute, "Animate?");

	attribute = NEW(577) AttributePlayerNumber;
	AttributeArray[ATTRIBUTE_TYPE_PLAYER_NUMBER] = NEW(578) AttributeArrayEntry(attribute, "PlayerNumber");

	attribute = NEW(581) AttributeIsHarderThanMe;
	AttributeArray[ATTRIBUTE_TYPE_HARDER_THAN_ME] = NEW(582) AttributeArrayEntry(attribute, "HarderThanMe");

	attribute = NEW(585) AttributeCreatureType;
	AttributeArray[ATTRIBUTE_TYPE_CREATURE_TYPE] = NEW(586) AttributeArrayEntry(attribute, "CreatureType");

	attribute = NEW(589) AttributeType;
	AttributeArray[ATTRIBUTE_TYPE_TYPE] = NEW(590) AttributeArrayEntry(attribute, "Type");

	attribute = NEW(593) AttributeLife;
	AttributeArray[ATTRIBUTE_TYPE_LIFE] = NEW(594) AttributeArrayEntry(attribute, "Life");

	attribute = NEW(597) AttributeTribe;
	AttributeArray[ATTRIBUTE_TYPE_TRIBE] = NEW(598) AttributeArrayEntry(attribute, "Tribe");

	attribute = NEW(601) AttributeTownReligiousBeliefInYou;
	AttributeArray[ATTRIBUTE_TYPE_RELIGIOUS_BELIEF_IN_YOU] =
		NEW(602) AttributeArrayEntry(attribute, "TownReligiousBelief");

	attribute = NEW(605) AttributeWhatTownNeedsMost;
	AttributeArray[ATTRIBUTE_TYPE_TOWN_NEEDS_MOST] = NEW(606) AttributeArrayEntry(attribute, "TownNeedsMost");

	attribute = NEW(609) AttributeTownSize;
	AttributeArray[ATTRIBUTE_TYPE_TOWN_SIZE] = NEW(610) AttributeArrayEntry(attribute, "TownSize");

	attribute = NEW(613) AttributeCreatureDominantDesire;
	AttributeArray[ATTRIBUTE_TYPE_CREATURE_DOMINANT_DESIRE] = NEW(614) AttributeArrayEntry(attribute, "CreatureDesire");

	attribute = NEW(617) AttributeCreatureHeight;
	AttributeArray[ATTRIBUTE_TYPE_CREATURE_HEIGHT] = NEW(618) AttributeArrayEntry(attribute, "Height");

	attribute = NEW(621) AttributeCreatureSpellKnowledge;
	AttributeArray[ATTRIBUTE_TYPE_CREATURE_SPELL_KNOWLEDGE] =
		NEW(622) AttributeArrayEntry(attribute, "CreatureSpellKnowledge");

	attribute = NEW(625) AttributeCreatureWhatHeIsCarrying;
	AttributeArray[ATTRIBUTE_TYPE_CREATURE_CARRYING] = NEW(626) AttributeArrayEntry(attribute, "CreatureCarryingWhat");

	attribute = NEW(629) AttributeForestSize;
	AttributeArray[ATTRIBUTE_TYPE_FOREST_SIZE] = NEW(630) AttributeArrayEntry(attribute, "ForestSize");

	attribute = NEW(633) AttributeVillagerJob;
	AttributeArray[ATTRIBUTE_TYPE_VILLAGER_JOB] = NEW(634) AttributeArrayEntry(attribute, "Job");

	attribute = NEW(637) AttributeSex;
	AttributeArray[ATTRIBUTE_TYPE_SEX] = NEW(638) AttributeArrayEntry(attribute, "Sex");

	attribute = NEW(641) AttributeMobileObjectType;
	AttributeArray[ATTRIBUTE_TYPE_MOBILE_OBJECT_TYPE] = NEW(642) AttributeArrayEntry(attribute, "SubType");

	attribute = NEW(645) AttributeAbodeType;
	AttributeArray[ATTRIBUTE_TYPE_ABODE_TYPE] = NEW(646) AttributeArrayEntry(attribute, "SubType");

	attribute = NEW(649) AttributeAbodeBeingBuilt;
	AttributeArray[ATTRIBUTE_TYPE_ABODE_BEING_BUILT] = NEW(650) AttributeArrayEntry(attribute, "AbodeBeingBuilt?");

	attribute = NEW(653) AttributeCreatureDominantDesire;
	AttributeArray[ATTRIBUTE_TYPE_ABODE_ON_FIRE] = NEW(654) AttributeArrayEntry(attribute, "OnFire?");
}

void AttributeTest::DeleteAttributeArray()
{
	for (uint32_t i = 0; i < ATTRIBUTE_TYPE_LAST; i++)
	{
		delete AttributeArray[i]->Instance;
		delete AttributeArray[i];
	}
}

CreatureBelief* AttributeTest::BeliefArray[CREATURE_BELIEF_TYPE_LAST];

void AttributeTest::CreateBeliefArray()
{
	for (uint32_t i = 0; i < CREATURE_BELIEF_TYPE_LAST; i++)
	{
		BeliefArray[i] = CreateBeliefOfType((CREATURE_BELIEF_TYPE)i);
	}
}

void AttributeTest::DeleteBeliefArray()
{
	for (uint32_t i = 0; i < CREATURE_BELIEF_TYPE_LAST; i++)
	{
		delete BeliefArray[i];
	}
}

static CreatureBelief* CreateBeliefOfType(CREATURE_BELIEF_TYPE type)
{
	return DecisionTreeAgenda::CreateBelief(type);
}

CreatureBelief* DecisionTreeAgenda::CreateBelief(CREATURE_BELIEF_TYPE type)
{
	switch (type)
	{
	case CREATURE_BELIEF_TYPE_TOWN:
		return NEW(700) CreatureBeliefAboutTown;
	case CREATURE_BELIEF_TYPE_FOREST:
		return NEW(703) CreatureBeliefAboutForest;
	case CREATURE_BELIEF_TYPE_CREATURE:
		return NEW(706) CreatureBeliefAboutCreature;
	case CREATURE_BELIEF_TYPE_VILLAGER:
		return NEW(709) CreatureBeliefAboutVillager;
	case CREATURE_BELIEF_TYPE_ABODE:
		return NEW(712) CreatureBeliefAboutAbode;
	case CREATURE_BELIEF_TYPE_CITADEL:
		return NEW(715) CreatureBeliefAboutCitadel;
	case CREATURE_BELIEF_TYPE_CONTEXT:
		return NEW(718) CreatureBeliefAboutContext;
	case CREATURE_BELIEF_TYPE_MOBILE_OBJECT:
		return NEW(721) CreatureBeliefSmall;
	case CREATURE_BELIEF_TYPE_FLOCK:
		return NEW(724) CreatureBeliefAboutFlock;
	default:
		return NEW(727) CreatureBeliefSmall;
	}
}

bool32_t AttributeTest::IsPure()
{
	return Entropy < 0.01f;
}

int AttributeTest::FindCommonResult()
{
	AttributeTest* test = this;
	while (test->Examples.count == 0)
	{
		test = test->Parent;
		if (!test)
		{
			return FINE_GRAINED_FEEDBACK_NEUTRAL;
		}
	}
	float total = 0.0f;
	for (LHLinkedNode<CreatureLearningEpisode*>* node = test->Examples.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		total += node->payload->Feedback;
	}
	float average = total / test->Examples.count;
	for (int i = 0; i < FINE_GRAINED_FEEDBACK_LAST; i++)
	{
		if (IsFeedbackLevel(average, i))
		{
			return i;
		}
	}
	return ATTRIBUTE_TEST_NO_RESULT;
}

void AttributeTest::CalculateTestList(LHOrderedLinkedList<AttributeChoice>& choices)
{
	for (uint32_t i = 0; i < AttributesToConsider.Size(); i++)
	{
		ATTRIBUTE_TYPE attribute = AttributesToConsider[i];
		choices.Insert(NEW(785) AttributeChoice(attribute, CalculateEntropyGain(attribute), this));
	}
}

static void UpdateExamplesFromParent(AttributeTest* test, AttributeTest* parent, ATTRIBUTE_TYPE type,
                                     unsigned long value)
{
	for (LHLinkedNode<CreatureLearningEpisode*>* node = parent->GetExamples().GetStart(); node != NULL;
	     node = node->next.Get())
	{
		CreatureBelief* belief = node->payload->Context->Belief;
		if (belief->SatisfiesAttributeTest(type, value) == ATTRIBUTE_TEST_RESULT_SATISFIED)
		{
			test->Examples.AddToLast(node->payload);
		}
	}
}

void AttributeTest::InitialiseAttributesToConsider(DECISION_TREE_TYPE tree_type, CREATURE_DESIRES desire,
                                                   CREATURE_ACTION action)
{
	if (tree_type >= DECISION_TREE_TYPE_ACTIVITY_OBJECT && tree_type <= DECISION_TREE_TYPE_ACTION_OBJECT)
	{
		for (uint32_t i = 0;
		     i < ARRAY_SIZE(CreatureDesireAttributeEntry::g_CreatureDesireAttributeEntries[desire].Attributes); i++)
		{
			ATTRIBUTE_TYPE attribute =
				(ATTRIBUTE_TYPE)CreatureDesireAttributeEntry::g_CreatureDesireAttributeEntries[desire].Attributes[i];
			if (attribute == ATTRIBUTE_TYPE_LAST)
			{
				break;
			}
			if (IsBasicAttribute(attribute))
			{
				AttributesToConsider.Push(attribute);
			}
		}
	}
}

bool32_t DecisionTreeAgenda::IsAttributeSuitable(ATTRIBUTE_TYPE type)
{
	if (TreeType >= DECISION_TREE_TYPE_ACTIVITY_OBJECT && TreeType <= DECISION_TREE_TYPE_ACTION_OBJECT)
	{
		for (uint32_t i = 0;
		     i < ARRAY_SIZE(CreatureDesireAttributeEntry::g_CreatureDesireAttributeEntries[Desire].Attributes); i++)
		{
			ATTRIBUTE_TYPE attribute =
				(ATTRIBUTE_TYPE)CreatureDesireAttributeEntry::g_CreatureDesireAttributeEntries[Desire].Attributes[i];
			if (attribute == ATTRIBUTE_TYPE_LAST)
			{
				break;
			}
			if (attribute == type)
			{
				return true;
			}
		}
	}
	return false;
}

static bool32_t IsBasicAttribute(ATTRIBUTE_TYPE type)
{
	return type <= ATTRIBUTE_TYPE_TYPE;
}

static void UpdateAttributesToConsiderFromParent(AttributeTest* test, AttributeTest* parent, ATTRIBUTE_TYPE type,
                                                 unsigned long value, DecisionTreeAgenda* agenda)
{
	for (uint32_t i = 0; i < parent->AttributesToConsider.Size(); i++)
	{
		if (parent->GetAttributesToConsider()[i] != type)
		{
			test->AttributesToConsider.Push(parent->GetAttributesToConsider()[i]);
		}
	}
	if (type == ATTRIBUTE_TYPE_TYPE)
	{
		CreatureBelief* belief = AttributeTest::BeliefArray[value];
		for (uint32_t j = 0; j < belief->GetNumAttributes(); j++)
		{
			ATTRIBUTE_TYPE attribute = belief->GetNthAttribute(j)->GetType();
			if (attribute != ATTRIBUTE_TYPE_TYPE && !IsBasicAttribute(attribute) &&
			    agenda->IsAttributeSuitable(attribute))
			{
				test->AttributesToConsider.Push(attribute);
			}
		}
	}
}

void AttributeTest::CreateChildren(DecisionTreeAgenda* agenda)
{
	for (uint32_t i = 0; i < AttributeArray[TestedAttribute]->Instance->ValueRange(); i++)
	{
		AttributeTest* child = NEW(959) AttributeTest(TestedAttribute, i, this, agenda);
		Children.AddToLast(child);
	}
}

float AttributeTest::CalculateEntropyGain(ATTRIBUTE_TYPE type)
{
	float entropy = Entropy;
	float remainder = 0.0f;
	float splitInfo = 0.0f;
	for (uint32_t value = 0; value < AttributeArray[type]->Instance->ValueRange(); value++)
	{
		LHLinkedList<CreatureLearningEpisode*> subset;
		for (LHLinkedNode<CreatureLearningEpisode*>* node = Examples.GetStart(); node != NULL; node = node->next.Get())
		{
			CreatureBelief* belief = node->payload->Context->Belief;
			switch (belief->SatisfiesAttributeTest(type, value))
			{
			case ATTRIBUTE_TEST_RESULT_SATISFIED:
				subset.Add(node->payload);
				break;
			case ATTRIBUTE_TEST_RESULT_NO_ATTRIBUTE:
				return 0.0f;
			}
		}
		float proportion = (float)subset.count / Examples.count;
		remainder += CalculateEntropy(subset) * proportion;
		if (proportion > 0.0f)
		{
			splitInfo -= Log2(proportion) * proportion;
		}
		subset.RemoveAll();
	}
	if (1.0f > splitInfo)
	{
		splitInfo = 1.0f;
	}
	return (entropy - remainder) / splitInfo;
}

float AttributeTest::CalculateEntropy(LHLinkedList<CreatureLearningEpisode*>& examples)
{
	if (examples.count == 0)
	{
		return 0.0f;
	}
	uint32_t coarseCounts[2];
	uint32_t fineCounts[FINE_GRAINED_FEEDBACK_LAST];
	memset(coarseCounts, 0, sizeof(coarseCounts));
	memset(fineCounts, 0, sizeof(fineCounts));
	for (LHLinkedNode<CreatureLearningEpisode*>* node = examples.GetStart(); node != NULL; node = node->next.Get())
	{
		float    feedback = node->payload->Feedback;
		bool32_t positive = IsPositiveFeedback(feedback);
		int      fine = GetFineGrainedFeedback(feedback);
		coarseCounts[positive]++;
		fineCounts[fine]++;
	}
	float total = examples.count;
	float coarseEntropy = 0.0f;
	float fineEntropy = 0.0f;
	for (int i = 0; i < 2; i++)
	{
		float proportion = coarseCounts[i] / total;
		if (proportion > 0.0f)
		{
			coarseEntropy -= Log2(proportion) * proportion;
		}
	}
	for (int j = 0; j < FINE_GRAINED_FEEDBACK_LAST; j++)
	{
		float proportion = fineCounts[j] / total;
		if (proportion > 0.0f)
		{
			fineEntropy -= Log2(proportion) * proportion;
		}
	}
	return (coarseEntropy * 2 + fineEntropy) * (1.0f / 3.0f);
}

bool32_t AttributeTest::IsPositiveFeedback(float feedback)
{
	return feedback >= 0.0f;
}

int AttributeTest::GetFineGrainedFeedback(float feedback)
{
	for (int i = 0; i < FINE_GRAINED_FEEDBACK_LAST; i++)
	{
		if (IsFeedbackLevel(feedback, i))
		{
			return i;
		}
	}
	return ATTRIBUTE_TEST_NO_RESULT;
}

bool32_t AttributeTest::IsFeedbackLevel(float feedback, int level)
{
	return fabs(feedback - FineGrainedFeedbackValues[level]) <= 0.25;
}

float AttributeTest::Log2(float value)
{
	return log10(value) / LOG10_OF_2;
}

void DecisionTreeAgenda::Dump()
{
	BestTree.Dump();
	DumpText(0, "Examples: \n");
	if (Examples.GetStart())
	{
		for (LHLinkedNode<CreatureLearningEpisode*>* node = Examples.GetStart(); node != NULL; node = node->next.Get())
		{
			CreatureLearningEpisode* episode = node->payload;
			CreatureBelief*          belief = episode->Context->Belief;
			DumpText(1, "-------------------------- Episode --------------------------\n");
			DumpText(1, "Object: \n");
			for (uint32_t i = 0; i < belief->GetNumAttributes(); i++)
			{
				Attribute* attribute = belief->GetNthAttribute(i);
				DumpText(2, LHSPrintf("Attribute %s: %s\n", AttributeTest::AttributeArray[attribute->GetType()]->Name,
				                      attribute->ValueName(attribute->GetValue())));
			}
			DumpText(1, LHSPrintf("Feedback: %.3f\n", episode->Feedback));
		}
	}
}

void DecisionTree::Dump()
{
	Root->Dump(1);
}

void AttributeTest::Dump(int indent)
{
	DumpText(indent, "-------------------------- AttributeTest --------------------------\n");
	DumpText(indent, LHSPrintf("Entropy: %.3f\n", Entropy));
	if (Parent)
	{
		DumpText(
			indent,
			LHSPrintf("ParentAttribute: %s and Value: %s\n", AttributeArray[ParentAttributeValue.Attribute]->Name,
		              AttributeArray[ParentAttributeValue.Attribute]->Instance->ValueName(ParentAttributeValue.Value)));
	}
	if (Result != ATTRIBUTE_TEST_NO_RESULT)
	{
		DumpExamples(indent);
		DumpText(indent, LHSPrintf("Result: %s\n", FeedbackNames[Result]));
	}
	else
	{
		DumpText(indent, LHSPrintf("DistinguishingAttribute: %s\n", AttributeArray[TestedAttribute]->Name));
		DumpText(indent, LHSPrintf("EntropyGain: %.3f\n", Gain));
		DumpText(indent, "Children:\n");
		for (LHLinkedNode<AttributeTest*>* child = Children.GetStart(); child != NULL; child = child->next.Get())
		{
			child->payload->Dump(indent + 1);
		}
	}
}

void AttributeTest::DumpExamples(int indent)
{
	if (Examples.GetStart())
	{
		DumpText(indent, "Examples: \n");
		for (LHLinkedNode<CreatureLearningEpisode*>* node = Examples.GetStart(); node != NULL; node = node->next.Get())
		{
			CreatureLearningEpisode* episode = node->payload;
			CreatureBelief*          belief = episode->Context->Belief;
			DumpText(indent + 1, "-------------------------- Episode --------------------------\n");
			DumpText(indent + 1, "Object: \n");
			for (uint32_t i = 0; i < belief->GetNumAttributes(); i++)
			{
				Attribute* attribute = belief->GetNthAttribute(i);
				DumpText(indent + 2, LHSPrintf("Attribute %s: %s\n", AttributeArray[attribute->GetType()]->Name,
				                               attribute->ValueName(attribute->GetValue())));
			}
			DumpText(indent + 1, LHSPrintf("Feedback: %.3f\n", episode->Feedback));
		}
	}
}

static void DumpText(int indent, const char* text) {}

DecisionTreeCollection::DecisionTreeCollection()
{
	for (int desire = 0; desire < DECISION_TREES_PER_TYPE; desire++)
	{
		agendas[DECISION_TREE_TYPE_ACTIVITY_OBJECT].contents[desire] =
			NEW(1209) DecisionTreeAgenda(DECISION_TREE_TYPE_ACTIVITY_OBJECT, (CREATURE_DESIRES)desire);
		agendas[DECISION_TREE_TYPE_ACTION_OBJECT].contents[desire] =
			NEW(1210) DecisionTreeAgenda(DECISION_TREE_TYPE_ACTION_OBJECT, (CREATURE_DESIRES)desire);
	}
}

DecisionTreeCollection::~DecisionTreeCollection()
{
	for (uint32_t desire = 0; desire < DECISION_TREES_PER_TYPE; desire++)
	{
		delete agendas[DECISION_TREE_TYPE_ACTIVITY_OBJECT].contents[desire];
		delete agendas[DECISION_TREE_TYPE_ACTION_OBJECT].contents[desire];
	}
}

void DecisionTreeCollection::CleanUp()
{
	for (uint32_t desire = 0; desire < DECISION_TREES_PER_TYPE; desire++)
	{
		agendas[DECISION_TREE_TYPE_ACTIVITY_OBJECT].contents[desire]->Clear();
		agendas[DECISION_TREE_TYPE_ACTION_OBJECT].contents[desire]->Clear();
	}
}

void DecisionTreeCollection::Dump()
{
	for (uint32_t desire = 0; desire < DECISION_TREES_PER_TYPE; desire++)
	{
		agendas[DECISION_TREE_TYPE_ACTIVITY_OBJECT].contents[desire]->Dump();
		agendas[DECISION_TREE_TYPE_ACTION_OBJECT].contents[desire]->Dump();
	}
}

int DecisionTreeCollection::CalculateChecksum()
{
	int checksum = 0;
	for (uint32_t desire = 0; desire < DECISION_TREES_PER_TYPE; desire++)
	{
		DecisionTreeAgenda* activityObject = agendas[DECISION_TREE_TYPE_ACTIVITY_OBJECT].contents[desire];
		int                 activityObjectChecksum =
			activityObject->CurrentTree.CalculateChecksum() + activityObject->BestTree.CalculateChecksum();
		DecisionTreeAgenda* actionObject = agendas[DECISION_TREE_TYPE_ACTION_OBJECT].contents[desire];
		int                 actionObjectChecksum =
			actionObject->CurrentTree.CalculateChecksum() + actionObject->BestTree.CalculateChecksum();
		checksum += activityObjectChecksum + actionObjectChecksum;
	}
	return checksum;
}

char* AttributeTest::GetParentText()
{
	static char text[256];
	if (Parent)
	{
		ATTRIBUTE_TYPE attribute = ParentAttributeValue.Attribute;
		sprintf(text, "%s: %s", AttributeArray[attribute]->Name,
		        AttributeArray[attribute]->Instance->ValueName(ParentAttributeValue.Value));
	}
	else
	{
		strcpy(text, "Root");
	}
	return text;
}

char* AttributeTest::GetTestText()
{
	static char text[ATTRIBUTE_TEST_TEXT_LENGTH];
	if (TestedAttribute != ATTRIBUTE_TYPE_LAST)
	{
		strcpy(text, AttributeArray[TestedAttribute]->Name);
	}
	else
	{
		sprintf(text, "%s (%.2f)", FeedbackNames[Result], Entropy);
	}
	return text;
}

char AttributeTest::TextBuffer[ATTRIBUTE_TEST_TEXT_LENGTH];

char* AttributeTest::CalculateText()
{
	char buffer[ATTRIBUTE_TEST_TEXT_LENGTH];

	TextBuffer[0] = '\0';
	AttributeTest* test = this;
	AttributeTest* parent = Parent;
	while (parent != NULL)
	{
		ATTRIBUTE_TYPE attribute = test->ParentAttributeValue.Attribute;
		sprintf(buffer, "%s: %s%c %s", AttributeArray[attribute]->Name,
		        AttributeArray[attribute]->Instance->ValueName(test->ParentAttributeValue.Value),
		        test == this ? ' ' : ',', TextBuffer);
		strcpy(TextBuffer, buffer);
		test = parent;
		parent = test->Parent;
	}
	if (Result == ATTRIBUTE_TEST_NO_RESULT)
	{
		if (TestedAttribute != ATTRIBUTE_TYPE_LAST)
		{
			sprintf(TextBuffer + strlen(TextBuffer), "(%s)", AttributeArray[TestedAttribute]->Name);
		}
	}
	else if (Parent == NULL)
	{
		strcpy(TextBuffer, "anything");
	}
	return TextBuffer;
}

uint32_t Creature::GetMeshForObjectType(OBJECT_TYPE type)
{
	switch (type)
	{
	case OBJECT_TYPE_ABODE:
		return MSH_B_CELT_1;
	case OBJECT_TYPE_VILLAGER:
		return MSH_P_NORS_M_A_1;
	case OBJECT_TYPE_ANIMAL:
		return MSH_A_COW_1;
	case OBJECT_TYPE_FOREST_TREE:
		return MSH_T_CEDAR;
	case OBJECT_TYPE_POT:
		return MSH_S_GRAIN_PILE;
	case OBJECT_TYPE_MOBILE_STATIC:
		return MSH_O_ROCK_LIMESTONE;
	default:
		return MSH_DUMMY;
	}
}

uint32_t AttributeTest::CalculateMesh()
{
	AttributeTest* test = this;
	AttributeTest* parent = Parent;
	while (parent != NULL)
	{
		if (test->ParentAttributeValue.Attribute == ATTRIBUTE_TYPE_TYPE)
		{
			return MeshTable[test->ParentAttributeValue.Value];
		}
		test = parent;
		parent = test->Parent;
	}
	return MSH_DUMMY;
}

float DecisionTreeCollection::ConvertUtilityToUsefulness(float utility)
{
	float usefulness;
	if (utility < 0.0f)
	{
		usefulness = (utility + 1.0f) * MinimumUsefulness;
	}
	else
	{
		usefulness = (1.0f - MinimumUsefulness) * utility + MinimumUsefulness;
	}
	if (usefulness < 0.0f)
	{
		return 0.0f;
	}
	float maxUsefulness = MinimumUsefulness * 1.25f;
	if (usefulness > maxUsefulness)
	{
		return maxUsefulness;
	}
	return usefulness;
}
