#ifndef BW1_DECOMP_CREATURE_MENTAL_ATTRIBUTE_TEST_INCLUDED_H
#define BW1_DECOMP_CREATURE_MENTAL_ATTRIBUTE_TEST_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */
#include <string.h> /* For strcpy */

#include <re_common.h>                                 /* For ARRAY_SIZE, bool32_t */
#include <chlasm/CreatureEnum.h>                       /* For enum ATTRIBUTE_TYPE, enum CREATURE_ACTION */
#include <chlasm/Enum.h>                               /* For enum CREATURE_DESIRES */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>        /* For struct LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHOrderedLinkedList.h> /* For LHOrderedLinkedList */
#include <Lionhead/LHLib/ver5.0/LHStack.h>             /* For LHStack */

#include "Base.h"             /* For struct Base */
#include "GameThingWithPos.h" /* For enum CREATURE_BELIEF_TYPE */
#include "PlayerName.h"       /* For enum PLAYER_NAME */

enum DECISION_TREE_TYPE
{
	DECISION_TREE_TYPE_ACTIVITY_OBJECT = 0x0,
	DECISION_TREE_TYPE_ACTION_OBJECT = 0x1,
	DECISION_TREE_TYPE_ACTION = 0x2,
};

#define DECISION_TREE_COLLECTION_TYPES (DECISION_TREE_TYPE_ACTION_OBJECT + 1)

enum ATTRIBUTE_ALLEGIANCE
{
	ALLEGIANCE_FRIENDLY,
	ALLEGIANCE_ENEMY,
	ALLEGIANCE_ALLY,
	ALLEGIANCE_LAST
};

enum ATTRIBUTE_ORIGIN
{
	ORIGIN_NATURAL,
	ORIGIN_MAN_MADE,
	ORIGIN_MAGIC,
	ORIGIN_LAST
};

enum ATTRIBUTE_LIFE
{
	LIFE_LOW,
	LIFE_HIGH,
	LIFE_LAST
};

enum ATTRIBUTE_ON_FIRE
{
	ON_FIRE_IS_ON_FIRE,
	ON_FIRE_IS_NOT_ON_FIRE,
	ON_FIRE_LAST
};

enum ATTRIBUTE_TOWN_BELIEF
{
	TOWN_BELIEF_VERY_LOW,
	TOWN_BELIEF_LOW,
	TOWN_BELIEF_MEDIUM,
	TOWN_BELIEF_HIGH,
	TOWN_BELIEF_LAST
};

enum ATTRIBUTE_TOWN_SIZE
{
	TOWN_SIZE_SMALL,
	TOWN_SIZE_MEDIUM,
	TOWN_SIZE_LARGE,
	TOWN_SIZE_LAST
};

enum CREATURE_HEIGHT
{
	CREATURE_HEIGHT_VERY_SMALL,
	CREATURE_HEIGHT_SMALL,
	CREATURE_HEIGHT_MEDIUM,
	CREATURE_HEIGHT_BIG,
	CREATURE_HEIGHT_LAST
};

enum FOREST_SIZE
{
	FOREST_SIZE_SMALL,
	FOREST_SIZE_MEDIUM,
	FOREST_SIZE_LARGE,
	FOREST_SIZE_LAST
};

enum ABODE_BEING_BUILT
{
	ABODE_BEING_BUILT_IS_BEING_BUILT,
	ABODE_BEING_BUILT_IS_NOT_BEING_BUILT,
	ABODE_BEING_BUILT_LAST
};

enum ATTRIBUTE_BOOL
{
	ATTRIBUTE_BOOL_FALSE,
	ATTRIBUTE_BOOL_TRUE,
	ATTRIBUTE_BOOL_LAST
};

enum FINE_GRAINED_FEEDBACK
{
	FINE_GRAINED_FEEDBACK_NEGATIVE_5,
	FINE_GRAINED_FEEDBACK_NEGATIVE_4,
	FINE_GRAINED_FEEDBACK_NEGATIVE_3,
	FINE_GRAINED_FEEDBACK_NEGATIVE_2,
	FINE_GRAINED_FEEDBACK_NEGATIVE_1,
	FINE_GRAINED_FEEDBACK_NEUTRAL,
	FINE_GRAINED_FEEDBACK_POSITIVE_1,
	FINE_GRAINED_FEEDBACK_POSITIVE_2,
	FINE_GRAINED_FEEDBACK_POSITIVE_3,
	FINE_GRAINED_FEEDBACK_POSITIVE_4,
	FINE_GRAINED_FEEDBACK_POSITIVE_5,
	FINE_GRAINED_FEEDBACK_LAST
};

#define ATTRIBUTE_LIFE_LOW_LIMIT                  0.2f
#define ATTRIBUTE_TOWN_BELIEF_VERY_LOW_LIMIT      0.2f
#define ATTRIBUTE_TOWN_BELIEF_LOW_LIMIT           0.4f
#define ATTRIBUTE_TOWN_BELIEF_MEDIUM_LIMIT        0.6f
#define ATTRIBUTE_TOWN_SIZE_SMALL_POPULATION      20
#define ATTRIBUTE_TOWN_SIZE_MEDIUM_POPULATION     40
#define ATTRIBUTE_CREATURE_HEIGHT_VERY_SMALL_SIZE 0.25f
#define ATTRIBUTE_CREATURE_HEIGHT_SMALL_SIZE      0.75f
#define ATTRIBUTE_CREATURE_HEIGHT_MEDIUM_SIZE     1.25f
#define ATTRIBUTE_FOREST_SIZE_SMALL_TREES         10
#define ATTRIBUTE_FOREST_SIZE_MEDIUM_TREES        20

#define ATTRIBUTE_TEST_DISTINCTION_UTILITY 10

class CreatureLearningContext;
class CreatureLearningEpisode;

class Archive;
class Attribute;
class CreatureBelief;
class GameThingWithPos;
class GPlayer;

struct AttributeArrayEntry
{
	Attribute* Instance;
	char       Name[64];

	// BW1W120 inlined BW1M119 inlined
	AttributeArrayEntry(Attribute* const instance, const char* name)
	{
		Instance = instance;
		strcpy(Name, name);
	}
};

#define DECISION_TREE_MAX_EXAMPLES    16
#define ATTRIBUTE_TEST_MAX_ATTRIBUTES 24
#define DECISION_TREE_STACK_SIZE      256
#define DECISION_TREES_PER_TYPE       40
#define ATTRIBUTE_TEST_TEXT_LENGTH    1024
#define ATTRIBUTE_TEST_NO_RESULT      (-1)
#define LOG10_OF_2                    0.30103f

struct AttributeTest;
struct DecisionTreeAgenda;

struct AttributeChoice
{
	ATTRIBUTE_TYPE Attribute; /* 0x0 */
	float          Gain;
	AttributeTest* Test;

	// BW1W120 inlined BW1M119 inlined
	AttributeChoice(ATTRIBUTE_TYPE attribute, float gain, AttributeTest* test)
	{
		Attribute = attribute;
		Gain = gain;
		Test = test;
	}

	// BW1W120 inlined BW1M119 01251e50
	bool32_t operator<(const AttributeChoice& other) const { return Gain > other.Gain; }
};

struct AttributeValue
{
	ATTRIBUTE_TYPE Attribute;
	unsigned long  Value;

	// BW1W120 inlined BW1M119 inlined
	AttributeValue(ATTRIBUTE_TYPE attribute, unsigned long value)
	{
		Attribute = attribute;
		Value = value;
	}
};

struct AttributeTest
{
	static AttributeArrayEntry* AttributeArray[ATTRIBUTE_TYPE_LAST];
	// BW1W120 00bdea70
	static float FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_LAST];
	// BW1W120 00bdea9c
	static char FeedbackNames[FINE_GRAINED_FEEDBACK_LAST][64];
	// BW1W120 00bded5c
	static uint32_t MeshTable[OBJECT_TYPE_LAST];
	// BW1W120 00c831b8
	static char TextBuffer[ATTRIBUTE_TEST_TEXT_LENGTH];

	// BW1W120 00c83ab8
	static CreatureBelief* BeliefArray[CREATURE_BELIEF_TYPE_LAST];

	// BW1W120 004d52b0 BW1M119 012526c0
	static void CreateAttributeArray();
	// BW1W120 004d60e0 BW1M119 01252570
	static void CreateBeliefArray();
	// BW1W120 004d60b0 BW1M119 01252600
	static void DeleteAttributeArray();
	// BW1W120 004d6110 BW1M119 012524d0
	static void DeleteBeliefArray();

	LHLinkedList<CreatureLearningEpisode*>                 Examples; /* 0x0 */
	float                                                  Entropy;
	AttributeTest*                                         Parent;
	AttributeValue                                         ParentAttributeValue;
	bool32_t                                               NeedsChildren;
	LHStack<ATTRIBUTE_TYPE, ATTRIBUTE_TEST_MAX_ATTRIBUTES> AttributesToConsider;
	ATTRIBUTE_TYPE                                         TestedAttribute;
	LHLinkedList<AttributeTest*>                           Children;
	float                                                  Gain;
	int                                                    Result;

	// BW1W120 004d4c20 BW1M119 01254050
	AttributeTest(DECISION_TREE_TYPE tree_type, CREATURE_DESIRES desire, CREATURE_ACTION action);
	// BW1W120 004d4d30 BW1M119 01253cd0
	AttributeTest(DecisionTreeAgenda* agenda, LHLinkedList<CreatureLearningEpisode*>& examples);
	// BW1W120 004d4df0 BW1M119 01253b90
	AttributeTest(ATTRIBUTE_TYPE type, unsigned long value, AttributeTest* parent, DecisionTreeAgenda* agenda);
	// BW1W120 004d4e80 BW1M119 012538d0
	AttributeTest(AttributeTest* source, AttributeTest* parent);
	// BW1W120 004d4c90 BW1M119 01253e80
	~AttributeTest();

	// BW1W120 004d4f70 BW1M119 01253410
	void Construct(DecisionTreeAgenda* agenda);
	// BW1W120 004d6780 BW1M119 01251ce0
	void CalculateTestList(LHOrderedLinkedList<AttributeChoice>& choices);
	// BW1W120 004d6700 BW1M119 01251f30
	int FindCommonResult();
	// BW1W120 inlined BW1M119 01251ca0
	LHLinkedList<CreatureLearningEpisode*>& GetExamples() { return Examples; }
	// BW1W120 inlined BW1M119 012516e0
	LHStack<ATTRIBUTE_TYPE, ATTRIBUTE_TEST_MAX_ATTRIBUTES>& GetAttributesToConsider() { return AttributesToConsider; }
	// BW1W120 inlined BW1M119 01254740
	LHLinkedList<AttributeTest*>& GetChildren() { return Children; }
	// BW1W120 inlined BW1M119 01253af0
	AttributeValue& GetParentAttributeValue() { return ParentAttributeValue; }
	// BW1W120 inlined BW1M119 inlined
	float GetEntropy() { return Entropy; }
	// BW1W120 inlined BW1M119 inlined
	float GetGain() { return Gain; }
	// BW1W120 004d66e0 BW1M119 inlined
	bool32_t IsPure();
	// BW1W120 004d6a50 BW1M119 01251260
	void CreateChildren(DecisionTreeAgenda* agenda);
	// BW1W120 004d6b10 BW1M119 01250d90
	float CalculateEntropyGain(ATTRIBUTE_TYPE type);
	// BW1W120 004d68f0 BW1M119 01251930
	void InitialiseAttributesToConsider(DECISION_TREE_TYPE tree_type, CREATURE_DESIRES desire, CREATURE_ACTION action);
	// BW1W120 004d74a0 BW1M119 01250560
	char* CalculateText();
	// BW1W120 004d7640 BW1M119 01250440
	uint32_t CalculateMesh();
	// BW1W120 004d48d0 BW1M119 null
	int CalculateChecksum();
	// BW1W120 004d6fc0 BW1M119 null
	void Dump(int indent);
	// BW1W120 004d7100 BW1M119 null
	void DumpExamples(int indent);
	// BW1W120 004d73b0 BW1M119 null
	char* GetParentText();
	// BW1W120 004d7430 BW1M119 null
	char* GetTestText();

	// BW1W120 004d50f0 BW1M119 01253320
	static AttributeTest* CalculateTestForBelief(AttributeTest* test, CreatureBelief* belief);
	// BW1W120 004d5150 BW1M119 01252ea0
	static AttributeTest* FindBestNodeInTree(AttributeTest* root);
	// BW1W120 004d5280 BW1M119 01252e00
	static float CalculateUtility(AttributeTest* test, CreatureBelief* belief);
	// BW1W120 004d6cd0 BW1M119 01250b30
	static float CalculateEntropy(LHLinkedList<CreatureLearningEpisode*>& examples);
	// BW1W120 004d6e40 BW1M119 01250aa0
	static int GetFineGrainedFeedback(float feedback);
	// BW1W120 004d6ea0 BW1M119 012509f0
	static float Log2(float value);
	// BW1W120 004d6e20 BW1M119 inlined
	static bool32_t IsPositiveFeedback(float feedback);
	// BW1W120 004d6e70 BW1M119 inlined
	static bool32_t IsFeedbackLevel(float feedback, int level);
};

struct DecisionTree
{
	AttributeTest* Root; /* 0x0 */
	float          Cost;

	// BW1W120 004d4380 BW1M119 01254c90
	DecisionTree(DECISION_TREE_TYPE tree_type, CREATURE_DESIRES desire, CREATURE_ACTION action);
	// BW1W120 004d43d0 BW1M119 null
	DecisionTree(AttributeTest* root);

	// BW1W120 004d4ba0 BW1M119 inlined
	bool32_t IsBetterThan(DecisionTree& other);
	// BW1W120 004d4bd0 BW1M119 01254240
	AttributeTest* CalculateTestForBelief(CreatureBelief* belief);
	// BW1W120 004d4bf0 BW1M119 012541d0
	float CalculateUtility(CreatureBelief* belief);
	// BW1W120 004d4c10 BW1M119 01254170
	AttributeTest* FindBestNodeInTree();
	// BW1W120 004d4680 BW1M119 null
	int CalculateChecksum();
	// BW1W120 004d6fb0 BW1M119 null
	void Dump();

	// BW1W120 004d47c0 BW1M119 null
	static uint32_t CountNodes(AttributeTest* root);
};

struct DecisionTreeAgenda
{
	DECISION_TREE_TYPE TreeType; /* 0x0 */
	union {
		CREATURE_DESIRES Desire;
		CREATURE_ACTION  Action;
	};
	AttributeTest*                         CurrentNode;
	LHLinkedList<CreatureLearningEpisode*> Examples;
	DecisionTree                           BestTree;
	DecisionTree                           CurrentTree;

	// BW1W120 004d43f0 BW1M119 01254ba0
	DecisionTreeAgenda(DECISION_TREE_TYPE tree_type, CREATURE_DESIRES desire);
	// BW1W120 004d4440 BW1M119 null
	DecisionTreeAgenda(CREATURE_ACTION action);
	// BW1W120 004d4490 BW1M119 01254ab0
	~DecisionTreeAgenda();

#ifdef VERSION_BW1WCI
	// BW1WCI 0047f0f0 BW1MCI119 011fe3c0
	void Copy(DecisionTreeAgenda* destination);
#endif
	// BW1W120 004d4270 BW1M119 01255080
	void Initialise(LHLinkedList<CreatureLearningEpisode*>& examples);
	// BW1W120 004d42c0 BW1M119 01254e90
	void AddExample(CreatureLearningEpisode* episode);
	// BW1W120 004d4340 BW1M119 01254e20
	void ConstructBestTreeForExamples();
	// BW1W120 004d4350 BW1M119 01254d60
	void ConstructBestTreeForExamples(LHLinkedList<CreatureLearningEpisode*>& examples);
	// BW1W120 004d4520 BW1M119 inlined
	void Clear();
	// BW1W120 004d4550 BW1M119 012547d0
	void DeleteTree(AttributeTest* root);
	// BW1W120 004d4930 BW1M119 01254510
	void CopyTreeToTree(DecisionTree& source, DecisionTree& destination);
	// BW1W120 004d4b00 BW1M119 01254330
	void GoToNextSibling(AttributeTest* test);
	// BW1W120 004d4b80 BW1M119 012542b0
	void GoToFirstChild(AttributeTest* test);
	// BW1W120 004d6950 BW1M119 01251730
	bool32_t IsAttributeSuitable(ATTRIBUTE_TYPE type);
	// BW1W120 004e9250 BW1M119 0126bad0
	void Save(Archive& archive);
	// BW1W120 004e9290 BW1M119 inlined
	void Load(Archive& archive);
	// BW1W120 004e92d0 BW1M119 0126b9d0
	void SaveExamples(Archive& archive);
	// BW1W120 004e9340 BW1M119 0126b7d0
	void LoadExamples(Archive& archive);
	// BW1W120 004d6eb0 BW1M119 null
	void Dump();

	// BW1W120 004d6140 BW1M119 01252070
	static CreatureBelief* CreateBelief(CREATURE_BELIEF_TYPE type);
};

struct DecisionTreeAgendas
{
	DecisionTreeAgenda* contents[DECISION_TREES_PER_TYPE]; /* 0x0 */
};

struct DecisionTreeCollection
{
	DecisionTreeAgendas agendas[DECISION_TREE_COLLECTION_TYPES]; /* 0x0 */

	// BW1W120 004d7220 BW1M119 01250860
	DecisionTreeCollection();
	// BW1W120 004d7290 BW1M119 012507a0
	~DecisionTreeCollection();

	// BW1W120 004d7670 BW1M119 01250390
	float ConvertUtilityToUsefulness(float utility);
	// BW1W120 004d72e0 BW1M119 012506c0
	void CleanUp();
	// BW1W120 004d7310 BW1M119 null
	void Dump();
	// BW1W120 004d7340 BW1M119 null
	int CalculateChecksum();
	// BW1W120 004e9150 BW1M119 0126bc90
	void Save(Archive& archive);
	// BW1W120 004e9190 BW1M119 0126bb70
	void Load(Archive& archive);
	// BW1W120 004e1530 BW1M119 012672a0
	DecisionTreeAgenda* GetDecisionTreeFromContext(CreatureLearningContext* context);
	// BW1W120 inlined BW1M119 01272140
	float GetActivityObjectUtility(CreatureBelief* belief, CREATURE_DESIRES desire)
	{
		DecisionTreeAgenda* agenda = agendas[DECISION_TREE_TYPE_ACTIVITY_OBJECT].contents[desire];
		return agenda->BestTree.CalculateUtility(belief);
	}
	// BW1W120 inlined BW1M119 01271e00
	float GetActionObjectUtility(CreatureBelief* belief, CREATURE_DESIRES desire)
	{
		DecisionTreeAgenda* agenda = agendas[DECISION_TREE_TYPE_ACTION_OBJECT].contents[desire];
		return agenda->BestTree.CalculateUtility(belief);
	}
};

class Attribute : public Base
{
public:
	/* 0x8 */ uint32_t Value;

	// BW1W120 004cb6e0 BW1M119 01241370
	Attribute() {}

	// BW1W120 004cb6f0 BW1M119 01243290
	virtual const char* TypeName() { return "NULL"; }
	// BW1W120 004cb700 BW1M119 012432d0
	virtual uint32_t ValueRange() { return 0; }
	// BW1W120 004cb710 BW1M119 01243310
	virtual const char* ValueName(unsigned long value) { return "NULL"; }
	// BW1W120 004cb720 BW1M119 01243350
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player) {}
	// BW1W120 004cb730 BW1M119 012433a0
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_ERROR; }
	// BW1W120 004cb740 BW1M119 012433d0
	virtual bool32_t IsDynamic() { return false; }

	// BW1W120 inlined BW1M119 011e4ba0
	uint32_t GetValue() { return Value; }
};

class AttributeAllegiance : public Attribute
{
public:
	static char ValueNames[][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeAllegiance() {}
	// BW1W120 004cc8c0 BW1M119 inlined
	AttributeAllegiance(uint32_t value) { Value = value; }

	// BW1W120 004cb770 BW1M119 01250280
	virtual bool32_t IsDynamic() { return true; }
	// BW1W120 004cb780 BW1M119 012502c0
	virtual const char* TypeName() { return "Allegiance"; }
	// BW1W120 004cb790 BW1M119 0124deb0
	virtual uint32_t ValueRange() { return ALLEGIANCE_LAST; }
	// BW1W120 004cb7a0 BW1M119 01250300
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d38c0 BW1M119 0124ddb0
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cb7b0 BW1M119 01250350
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_ALLEGIANCE; }
};

class AttributeOrigin : public Attribute
{
public:
	static char ValueNames[][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeOrigin() {}
	// BW1W120 004cc8e0 BW1M119 inlined
	AttributeOrigin(uint32_t value) { Value = value; }

	// BW1W120 004cb7e0 BW1M119 012500d0
	virtual bool32_t IsDynamic() { return false; }
	// BW1W120 004cb7f0 BW1M119 01250110
	virtual const char* TypeName() { return "Origin"; }
	// BW1W120 004cb800 BW1M119 0124dd70
	virtual uint32_t ValueRange() { return ORIGIN_LAST; }
	// BW1W120 004cb810 BW1M119 01250150
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d3900 BW1M119 0124dca0
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cb820 BW1M119 012501a0
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_ORIGIN; }
};

class AttributeAnimate : public Attribute
{
public:
	// BW1W120 inlined BW1M119 inlined
	AttributeAnimate() {}
	// BW1W120 004cc900 BW1M119 inlined
	AttributeAnimate(uint32_t value) { Value = value; }

	// BW1W120 004cb850 BW1M119 0124ff20
	virtual bool32_t IsDynamic() { return false; }
	// BW1W120 004cb860 BW1M119 0124ff60
	virtual const char* TypeName() { return "Animate"; }
	// BW1W120 004cb870 BW1M119 0124dc60
	virtual uint32_t ValueRange() { return ATTRIBUTE_BOOL_LAST; }
	// BW1W120 004cb880 BW1M119 0124ffa0
	virtual const char* ValueName(unsigned long value) { return value == ATTRIBUTE_BOOL_TRUE ? "True" : "False"; }
	// BW1W120 004d3930 BW1M119 0124db90
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cb8a0 BW1M119 0124fff0
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_ANIMATE; }
};

class AttributeType : public Attribute
{
public:
	// BW1W120 inlined BW1M119 inlined
	AttributeType() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeType(uint32_t value) { Value = value; }

	// BW1W120 004cb8d0 BW1M119 0124fdc0
	virtual bool32_t IsDynamic() { return false; }
	// BW1W120 004cb8e0 BW1M119 0124fe00
	virtual const char* TypeName() { return "Type"; }
	// BW1W120 004cb8f0 BW1M119 0124db50
	virtual uint32_t ValueRange() { return CREATURE_BELIEF_TYPE_LAST; }
	// BW1W120 004d3990 BW1M119 0124da40
	virtual const char* ValueName(unsigned long value);
	// BW1W120 004d3960 BW1M119 0124da80
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cb900 BW1M119 0124fe40
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_TYPE; }
};

class AttributeLife : public Attribute
{
public:
	static char ValueNames[][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeLife() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeLife(uint32_t value) { Value = value; }

	// BW1W120 004cb930 BW1M119 0124fc20
	virtual bool32_t IsDynamic() { return true; }
	// BW1W120 004cb940 BW1M119 0124fc60
	virtual const char* TypeName() { return "Life"; }
	// BW1W120 004cb950 BW1M119 0124da00
	virtual uint32_t ValueRange() { return LIFE_LAST; }
	// BW1W120 004cb960 BW1M119 0124fca0
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d39a0 BW1M119 0124d8e0
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cb970 BW1M119 0124fce0
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_LIFE; }
};

class AttributeVillagerJob : public Attribute
{
public:
	// BW1W120 inlined BW1M119 inlined
	AttributeVillagerJob() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeVillagerJob(uint32_t value) { Value = value; }

	// BW1W120 004cb9a0 BW1M119 0124eb50
	virtual bool32_t IsDynamic() { return false; }
	// BW1W120 004cb9b0 BW1M119 0124eb90
	virtual const char* TypeName() { return "Job"; }
	// BW1W120 004cb9c0 BW1M119 0124ca10
	virtual uint32_t ValueRange() { return TOWN_DESIRE_INFO_LAST; }
	// BW1W120 004d3ec0 BW1M119 0124c8c0
	virtual const char* ValueName(unsigned long value);
	// BW1W120 004d3e60 BW1M119 0124c910
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cb9d0 BW1M119 0124ebe0
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_VILLAGER_JOB; }
};

class AttributeSex : public Attribute
{
public:
	static char ValueNames[][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeSex() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeSex(uint32_t value) { Value = value; }

	// BW1W120 004cba00 BW1M119 0124e9b0
	virtual bool32_t IsDynamic() { return false; }
	// BW1W120 004cba10 BW1M119 0124e9f0
	virtual const char* TypeName() { return "Sex"; }
	// BW1W120 004cba20 BW1M119 0124c880
	virtual uint32_t ValueRange() { return SEX_TYPE_LAST; }
	// BW1W120 004cba30 BW1M119 0124ea30
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d3ed0 BW1M119 0124c7a0
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cba40 BW1M119 0124ea70
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_SEX; }
};

class AttributeOnFire : public Attribute
{
public:
	static char ValueNames[][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeOnFire() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeOnFire(uint32_t value) { Value = value; }

	// BW1W120 004cba70 BW1M119 0124e280
	virtual bool32_t IsDynamic() { return true; }
	// BW1W120 004cba80 BW1M119 0124e2c0
	virtual const char* TypeName() { return "OnFire"; }
	// BW1W120 004cba90 BW1M119 0124c380
	virtual uint32_t ValueRange() { return ON_FIRE_LAST; }
	// BW1W120 004cbaa0 BW1M119 0124e300
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d4020 BW1M119 0124c290
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cbab0 BW1M119 0124e350
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_ABODE_ON_FIRE; }
};

class AttributePlayerNumber : public Attribute
{
public:
	// BW1W120 inlined BW1M119 inlined
	AttributePlayerNumber() {}
	// BW1W120 004cc920 BW1M119 inlined
	AttributePlayerNumber(uint32_t value) { Value = value; }

	// BW1W120 004cbae0 BW1M119 0124e110
	virtual bool32_t IsDynamic() { return false; }
	// BW1W120 004cbaf0 BW1M119 0124e150
	virtual const char* TypeName() { return "PlayerNumber"; }
	// BW1W120 004cbb00 BW1M119 0124c250
	virtual uint32_t ValueRange() { return _PLAYER_NAME_COUNT; }
	// BW1W120 004d40c0 BW1M119 0124c0c0
	virtual const char* ValueName(unsigned long value);
	// BW1W120 004d4070 BW1M119 0124c140
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cbb10 BW1M119 0124e1a0
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_PLAYER_NUMBER; }
};

class AttributeIsHarderThanMe : public Attribute
{
public:
	// BW1W120 inlined BW1M119 inlined
	AttributeIsHarderThanMe() {}
	// BW1W120 004cc940 BW1M119 inlined
	AttributeIsHarderThanMe(uint32_t value) { Value = value; }

	// BW1W120 004cbb40 BW1M119 0124df90
	virtual bool32_t IsDynamic()
	{
#ifdef VERSION_BW1WCI
		return false;
#else
		return true;
#endif
	}
	// BW1W120 004cbb50 BW1M119 0124dfe0
	virtual const char* TypeName()
	{
#ifdef VERSION_BW1WCI
		return "AnimalType";
#else
		return "IsHarderThanMe";
#endif
	}
	// BW1W120 004cbb60 BW1M119 0124c070
	virtual uint32_t ValueRange()
	{
#ifdef VERSION_BW1WCI
		return ANIMAL_INFO_LAST;
#else
		return ATTRIBUTE_BOOL_LAST;
#endif
	}
	// BW1W120 004d4160 BW1M119 0124beb0
	virtual const char* ValueName(unsigned long value);
	// BW1W120 004d40e0 BW1M119 0124bf10
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cbb70 BW1M119 0124e030
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_HARDER_THAN_ME; }
};

class AttributeCreatureType : public Attribute
{
public:
	// BW1W120 inlined BW1M119 inlined
	AttributeCreatureType() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeCreatureType(uint32_t value) { Value = value; }

	// BW1W120 004cbba0 BW1M119 0124bc30
	virtual bool32_t IsDynamic() { return true; }
	// BW1W120 004cbbb0 BW1M119 0124bc70
	virtual const char* TypeName() { return "CreatureType"; }
	// BW1W120 004cbbc0 BW1M119 0124bcb0
	virtual uint32_t ValueRange() { return CREATURE_TYPE_LAST; }
	// BW1W120 004d41d0 BW1M119 0124bd30
	virtual const char* ValueName(unsigned long value);
	// BW1W120 004d4180 BW1M119 0124bdb0
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cbbd0 BW1M119 0124bcf0
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_CREATURE_TYPE; }
};

class AttributeTribe : public Attribute
{
public:
	static char ValueNames[][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeTribe() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeTribe(uint32_t value) { Value = value; }

	// BW1W120 004cd650 BW1M119 0124fa70
	virtual bool32_t IsDynamic() { return false; }
	// BW1W120 004cd660 BW1M119 0124fab0
	virtual const char* TypeName() { return "Tribe"; }
	// BW1W120 004cd670 BW1M119 0124d8a0
	virtual uint32_t ValueRange() { return TRIBE_TYPE_LAST; }
	// BW1W120 004cd680 BW1M119 0124faf0
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d3a10 BW1M119 0124d7c0
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cd690 BW1M119 0124fb40
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_TRIBE; }
};

class AttributeTownReligiousBeliefInYou : public Attribute
{
public:
	static char ValueNames[][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeTownReligiousBeliefInYou() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeTownReligiousBeliefInYou(uint32_t value) { Value = value; }

	// BW1W120 004cd6c0 BW1M119 0124f880
	virtual bool32_t IsDynamic() { return true; }
	// BW1W120 004cd6d0 BW1M119 0124f8d0
	virtual const char* TypeName() { return "Belief"; }
	// BW1W120 004cd6e0 BW1M119 0124d770
	virtual uint32_t ValueRange() { return TOWN_BELIEF_LAST; }
	// BW1W120 004cd6f0 BW1M119 0124f920
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d3a60 BW1M119 0124d5f0
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cd700 BW1M119 0124f980
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_RELIGIOUS_BELIEF_IN_YOU; }
};

class AttributeWhatTownNeedsMost : public Attribute
{
public:
	// BW1W120 inlined BW1M119 inlined
	AttributeWhatTownNeedsMost() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeWhatTownNeedsMost(uint32_t value) { Value = value; }

	// BW1W120 004cd730 BW1M119 0124f6e0
	virtual bool32_t IsDynamic() { return true; }
	// BW1W120 004cd740 BW1M119 0124f730
	virtual const char* TypeName() { return "NeedsMost"; }
	// BW1W120 004cd750 BW1M119 0124d5a0
	virtual uint32_t ValueRange() { return TOWN_DESIRE_INFO_LAST; }
	// BW1W120 004d3b60 BW1M119 0124d430
	virtual const char* ValueName(unsigned long value);
	// BW1W120 004d3b10 BW1M119 0124d4b0
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cd760 BW1M119 0124f780
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_TOWN_NEEDS_MOST; }
};

class AttributeTownSize : public Attribute
{
public:
	static char ValueNames[][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeTownSize() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeTownSize(uint32_t value) { Value = value; }

	// BW1W120 004cd790 BW1M119 0124f520
	virtual bool32_t IsDynamic() { return false; }
	// BW1W120 004cd7a0 BW1M119 0124f560
	virtual const char* TypeName() { return "Size"; }
	// BW1W120 004cd7b0 BW1M119 0124d3f0
	virtual uint32_t ValueRange() { return TOWN_SIZE_LAST; }
	// BW1W120 004cd7c0 BW1M119 0124f5a0
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d3b80 BW1M119 0124d2e0
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004cd7d0 BW1M119 0124f5f0
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_TOWN_SIZE; }
};

class AttributeCreatureDominantDesire : public Attribute
{
public:
	// BW1W120 inlined BW1M119 inlined
	AttributeCreatureDominantDesire() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeCreatureDominantDesire(uint32_t value) { Value = value; }

	// BW1W120 004d5d60 BW1M119 0124f390
	virtual bool32_t IsDynamic() { return true; }
	// BW1W120 004d5d70 BW1M119 0124f3e0
	virtual const char* TypeName() { return "Desire"; }
	// BW1W120 004d5d80 BW1M119 0124d290
	virtual uint32_t ValueRange() { return INVALID_CREATURE_DESIRE + 1; }
	// BW1W120 004d3c50 BW1M119 0124d100
	virtual const char* ValueName(unsigned long value);
	// BW1W120 004d3bf0 BW1M119 0124d180
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004d5d90 BW1M119 0124f430
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_CREATURE_DOMINANT_DESIRE; }
};

class AttributeCreatureHeight : public Attribute
{
public:
	static char ValueNames[][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeCreatureHeight() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeCreatureHeight(uint32_t value) { Value = value; }

	// BW1W120 004d5dc0 BW1M119 0124f1b0
	virtual bool32_t IsDynamic() { return true; }
	// BW1W120 004d5dd0 BW1M119 0124f200
	virtual const char* TypeName() { return "Height"; }
	// BW1W120 004d5de0 BW1M119 0124d0b0
	virtual uint32_t ValueRange() { return CREATURE_HEIGHT_LAST; }
	// BW1W120 004d5df0 BW1M119 0124f250
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d3c70 BW1M119 0124cf70
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004d5e00 BW1M119 0124f2a0
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_CREATURE_HEIGHT; }
};

class AttributeCreatureSpellKnowledge : public Attribute
{
public:
	// BW1W120 inlined BW1M119 inlined
	AttributeCreatureSpellKnowledge() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeCreatureSpellKnowledge(uint32_t value) { Value = value; }

	// BW1W120 004d5e30 BW1M119 0124f020
	virtual bool32_t IsDynamic() { return true; }
	// BW1W120 004d5e40 BW1M119 0124f070
	virtual const char* TypeName() { return "Spell"; }
	// BW1W120 004d5e50 BW1M119 0124cf20
	virtual uint32_t ValueRange() { return MAGIC_TYPE_LAST + 1; }
	// BW1W120 004d3d60 BW1M119 0124cd90
	virtual const char* ValueName(unsigned long value);
	// BW1W120 004d3d10 BW1M119 0124ce20
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004d5e60 BW1M119 0124f0c0
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_CREATURE_SPELL_KNOWLEDGE; }
};

class AttributeCreatureWhatHeIsCarrying : public Attribute
{
public:
	// BW1W120 inlined BW1M119 inlined
	AttributeCreatureWhatHeIsCarrying() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeCreatureWhatHeIsCarrying(uint32_t value) { Value = value; }

	// BW1W120 004d5e90 BW1M119 0124ee80
	virtual bool32_t IsDynamic() { return true; }
	// BW1W120 004d5ea0 BW1M119 0124eed0
	virtual const char* TypeName() { return "Carrying"; }
	// BW1W120 004d5eb0 BW1M119 0124cd40
	virtual uint32_t ValueRange() { return OBJECT_TYPE_LAST; }
	// BW1W120 004d3de0 BW1M119 0124cbd0
	virtual const char* ValueName(unsigned long value);
	// BW1W120 004d3d80 BW1M119 0124cc30
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004d5ec0 BW1M119 0124ef20
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_CREATURE_CARRYING; }
};

class AttributeForestSize : public Attribute
{
public:
	static char ValueNames[][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeForestSize() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeForestSize(uint32_t value) { Value = value; }

	// BW1W120 004d5ef0 BW1M119 0124ecc0
	virtual bool32_t IsDynamic() { return true; }
	// BW1W120 004d5f00 BW1M119 0124ed00
	virtual const char* TypeName() { return "Size"; }
	// BW1W120 004d5f10 BW1M119 0124cb90
	virtual uint32_t ValueRange() { return FOREST_SIZE_LAST; }
	// BW1W120 004d5f20 BW1M119 0124ed40
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d3df0 BW1M119 0124ca50
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004d5f30 BW1M119 0124ed90
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_FOREST_SIZE; }
};

class AttributeMobileObjectType : public Attribute
{
public:
	static char ValueNames[MOBILE_OBJECT_INFO_LAST][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeMobileObjectType() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeMobileObjectType(uint32_t value) { Value = value; }

	// BW1W120 004d5f60 BW1M119 0124e7d0
	virtual bool32_t IsDynamic() { return false; }
	// BW1W120 004d5f70 BW1M119 0124e820
	virtual const char* TypeName() { return "Type"; }
	// BW1W120 004d5f80 BW1M119 0124c750
	virtual uint32_t ValueRange() { return ARRAY_SIZE(ValueNames); }
	// BW1W120 004d5f90 BW1M119 0124e870
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d3f20 BW1M119 0124c660
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004d5fa0 BW1M119 0124e8c0
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_MOBILE_OBJECT_TYPE; }
};

class AttributeAbodeType : public Attribute
{
public:
	static char ValueNames[][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeAbodeType() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeAbodeType(uint32_t value) { Value = value; }

	// BW1W120 004d5fd0 BW1M119 0124e610
	virtual bool32_t IsDynamic() { return false; }
	// BW1W120 004d5fe0 BW1M119 0124e650
	virtual const char* TypeName() { return "AbodeType"; }
	// BW1W120 004d5ff0 BW1M119 0124c610
	virtual uint32_t ValueRange() { return ABODE_TYPE_LAST; }
	// BW1W120 004d6000 BW1M119 0124e690
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d3f70 BW1M119 0124c520
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004d6010 BW1M119 0124e6e0
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_ABODE_TYPE; }
};

class AttributeAbodeBeingBuilt : public Attribute
{
public:
	static char ValueNames[][64];

	// BW1W120 inlined BW1M119 inlined
	AttributeAbodeBeingBuilt() {}
	// BW1W120 inlined BW1M119 inlined
	AttributeAbodeBeingBuilt(uint32_t value) { Value = value; }

	// BW1W120 004d6040 BW1M119 0124e440
	virtual bool32_t IsDynamic() { return true; }
	// BW1W120 004d6050 BW1M119 0124e490
	virtual const char* TypeName() { return "BeingBuilt"; }
	// BW1W120 004d6060 BW1M119 0124c4d0
	virtual uint32_t ValueRange() { return ABODE_BEING_BUILT_LAST; }
	// BW1W120 004d6070 BW1M119 0124e4e0
	virtual const char* ValueName(unsigned long value) { return ValueNames[value]; }
	// BW1W120 004d3fc0 BW1M119 0124c3c0
	virtual void UpdateValue(GameThingWithPos* thing, GPlayer* player);
	// BW1W120 004d6080 BW1M119 0124e530
	virtual ATTRIBUTE_TYPE GetType() { return ATTRIBUTE_TYPE_ABODE_BEING_BUILT; }
};

#endif /* BW1_DECOMP_CREATURE_MENTAL_ATTRIBUTE_TEST_INCLUDED_H */
