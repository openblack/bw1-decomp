#if defined(VERSION_BW1W130)
class AttributeTownReligiousBeliefInYou;
class AttributeWhatTownNeedsMost;
class AttributeTownSize;
class AttributeTribe;
class AttributeAllegiance;
class Attribute;
class AttributeOnFire;
class AttributeOrigin;
class AttributeVillagerJob;
class AttributeAnimate;
class AttributeType;
class AttributeSex;
class CreatureLearningEpisode;
class AttributePlayerNumber;
class AttributeLife;
class AttributeIsHarderThanMe;
class AttributeCreatureType;
#elif defined(VERSION_BW1W110)
class AttributeTribe;
class AttributeTownReligiousBeliefInYou;
class AttributeWhatTownNeedsMost;
class AttributeTownSize;
class Attribute;
class AttributeAnimate;
class AttributeType;
class AttributeLife;
class AttributeVillagerJob;
class AttributeOnFire;
class AttributeSex;
class AttributePlayerNumber;
class CreatureLearningEpisode;
class AttributeIsHarderThanMe;
class AttributeAllegiance;
class AttributeCreatureType;
class AttributeOrigin;
#elif defined(VERSION_BW1WCI)
class AttributeTribe;
class AttributeTownReligiousBeliefInYou;
class AttributeWhatTownNeedsMost;
class AttributeTownSize;
class CreatureLearningEpisode;
class AttributePlayerNumber;
class Attribute;
class AttributeSex;
class AttributeIsHarderThanMe;
class AttributeCreatureType;
class AttributeAllegiance;
class AttributeOrigin;
class AttributeAnimate;
class AttributeType;
class AttributeLife;
class AttributeOnFire;
class AttributeVillagerJob;
#elif defined(VERSION_BW1W100)
class AttributeTownSize;
class AttributeTribe;
class AttributeTownReligiousBeliefInYou;
class AttributeWhatTownNeedsMost;
class Attribute;
class AttributeAnimate;
class AttributeType;
class AttributeLife;
class AttributeVillagerJob;
class AttributeSex;
class AttributePlayerNumber;
class AttributeIsHarderThanMe;
class CreatureLearningEpisode;
class AttributeCreatureType;
class AttributeAllegiance;
class AttributeOrigin;
class AttributeOnFire;
#else
class AttributeTownSize;
class AttributeTribe;
class AttributeTownReligiousBeliefInYou;
class AttributeWhatTownNeedsMost;
class AttributeLife;
class Attribute;
class AttributeVillagerJob;
class CreatureLearningEpisode;
class AttributeOnFire;
class AttributeSex;
class AttributeAllegiance;
class AttributePlayerNumber;
class AttributeOrigin;
class AttributeIsHarderThanMe;
class AttributeAnimate;
class AttributeCreatureType;
class AttributeType;
#endif

#include "GameTimeConstants.h"

#include "ColourConstants.h" /* For White */

#include "Creature.h"
#include "CreatureMentalAttributeTest.h"
#include "CreatureLearning.h"
#include "CreatureInfo.h"
#include "CreatureMental.h"
#include "CreatureMentalBelief.h"

#include <chlasm/Enum.h> /* For SEX_TYPE_LAST, TOWN_DESIRE_INFO_LAST, TRIBE_TYPE_LAST */

#include "GameThingWithPos.h" /* For CREATURE_BELIEF_TYPE_LAST */

void Creature::GiveCreatureInitialLessons()
{
	switch (GetInfo()->CreatureType)
	{
	case CREATURE_TYPE_APE:
		GiveCreatureInitialLessonAboutVillagersBeingNiceToEat();
		break;
	case CREATURE_TYPE_COW:
		GiveCreatureInitialLessonAboutVillagersBeingNiceToEat();
		break;
	case CREATURE_TYPE_TIGER:
		GiveCreatureInitialLessonAboutVillagersBeingNiceToEat();
		break;
	case CREATURE_TYPE_LEOPARD:
		GiveCreatureInitialLessonAboutVillagersBeingNiceToEat();
		break;
	case CREATURE_TYPE_WOLF:
		GiveCreatureInitialLessonAboutVillagersBeingNiceToEat();
		break;
	default:
		GiveCreatureInitialLessonAboutVillagersBeingNiceToEat();
		break;
	}
}

void Creature::GiveCreatureInitialLessonAboutVillagersBeingNiceToEat()
{
	Attribute*      allegiance = NEW(42) AttributeAllegiance(ALLEGIANCE_ENEMY);
	Attribute*      origin = NEW(45) AttributeOrigin(ORIGIN_NATURAL);
	Attribute*      animate = NEW(48) AttributeAnimate(ATTRIBUTE_BOOL_FALSE);
	Attribute*      playerNumber = NEW(51) AttributePlayerNumber(PLAYER_NAME_PLAYER_ONE);
	Attribute*      harderThanMe = NEW(54) AttributeIsHarderThanMe(ATTRIBUTE_BOOL_FALSE);
	Attribute*      creatureType = NEW(57) AttributeCreatureType(CREATURE_TYPE_APE);
	Attribute*      type = NEW(60) AttributeType(CREATURE_BELIEF_TYPE_VILLAGER);
	Attribute*      sex = NEW(63) AttributeSex(SEX_MALE);
	Attribute*      job = NEW(66) AttributeVillagerJob(VILLAGER_JOB_NONE);
	Attribute*      life = NEW(69) AttributeLife(LIFE_HIGH);
	Attribute*      onFire = NEW(72) AttributeOnFire(ON_FIRE_IS_NOT_ON_FIRE);
	CreatureBelief* belief = NEW(76) CreatureBeliefAboutVillager(
		allegiance, origin, animate, playerNumber, harderThanMe, creatureType, type, sex, job, life, onFire);
	CreatureLearningContext* context =
		NEW(82) CreatureLearningContext(LESSON_TYPE_ACTION_OBJECT, CREATURE_DESIRE_HUNGER, belief, NO_ACTION_SPECIFIED);
	CreatureLearningEpisode* episode = NEW(86)
		CreatureLearningEpisode(context, AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_POSITIVE_4]);
	if (mind->decision_tree_collection.agendas[DECISION_TREE_TYPE_ACTION_OBJECT]
	        .contents[CREATURE_DESIRE_HUNGER]
	        ->Examples.count == 0)
	{
		DecisionTreeAgenda* agenda =
			mind->decision_tree_collection.agendas[DECISION_TREE_TYPE_ACTION_OBJECT].contents[CREATURE_DESIRE_HUNGER];
		agenda->Examples.AddToLast(episode);
		agenda->ConstructBestTreeForExamples();
	}
	if (belief != NULL)
	{
		delete belief;
	}
}

void Creature::TestInitialLessons1()
{
	DecisionTreeAgenda* agenda =
		mind->decision_tree_collection.agendas[DECISION_TREE_TYPE_ACTION_OBJECT].contents[CREATURE_DESIRE_HUNGER];
	agenda->Examples.AddToLast(NEW(104) CreatureLearningEpisode(
		NEW(105) CreatureLearningContext(
			LESSON_TYPE_ACTION_OBJECT, CREATURE_DESIRE_HUNGER,
			NEW(108) CreatureBeliefAboutVillager(
				NEW(109) AttributeAllegiance(ALLEGIANCE_ENEMY), NEW(110) AttributeOrigin(ORIGIN_NATURAL),
				NEW(111) AttributeAnimate(ATTRIBUTE_BOOL_FALSE), NEW(112) AttributePlayerNumber(PLAYER_NAME_PLAYER_ONE),
				NEW(113) AttributeIsHarderThanMe(ATTRIBUTE_BOOL_FALSE),
				NEW(114) AttributeCreatureType(CREATURE_TYPE_APE),
				NEW(115) AttributeType(CREATURE_BELIEF_TYPE_VILLAGER), NEW(116) AttributeSex(SEX_MALE),
				NEW(117) AttributeVillagerJob(VILLAGER_JOB_NONE), NEW(118) AttributeLife(LIFE_HIGH),
				NEW(119) AttributeOnFire(ON_FIRE_IS_NOT_ON_FIRE)),
			NO_ACTION_SPECIFIED),
		AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_POSITIVE_4]));
	agenda->Examples.AddToLast(NEW(124) CreatureLearningEpisode(
		NEW(125) CreatureLearningContext(
			LESSON_TYPE_ACTION_OBJECT, CREATURE_DESIRE_HUNGER,
			NEW(128) CreatureBeliefAboutVillager(
				NEW(129) AttributeAllegiance(ALLEGIANCE_ENEMY), NEW(130) AttributeOrigin(ORIGIN_NATURAL),
				NEW(131) AttributeAnimate(ATTRIBUTE_BOOL_FALSE), NEW(132) AttributePlayerNumber(PLAYER_NAME_PLAYER_ONE),
				NEW(133) AttributeIsHarderThanMe(ATTRIBUTE_BOOL_FALSE),
				NEW(134) AttributeCreatureType(CREATURE_TYPE_APE), NEW(135) AttributeType(CREATURE_BELIEF_TYPE_ANIMAL),
				NEW(136) AttributeSex(SEX_MALE), NEW(137) AttributeVillagerJob(VILLAGER_JOB_NONE),
				NEW(138) AttributeLife(LIFE_HIGH), NEW(139) AttributeOnFire(ON_FIRE_IS_NOT_ON_FIRE)),
			NO_ACTION_SPECIFIED),
		AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_NEGATIVE_4]));
	agenda->Examples.AddToLast(NEW(144) CreatureLearningEpisode(
		NEW(145) CreatureLearningContext(
			LESSON_TYPE_ACTION_OBJECT, CREATURE_DESIRE_HUNGER,
			NEW(148) CreatureBeliefAboutVillager(
				NEW(149) AttributeAllegiance(ALLEGIANCE_ENEMY), NEW(150) AttributeOrigin(ORIGIN_MAN_MADE),
				NEW(151) AttributeAnimate(ATTRIBUTE_BOOL_FALSE), NEW(152) AttributePlayerNumber(PLAYER_NAME_PLAYER_ONE),
				NEW(153) AttributeIsHarderThanMe(ATTRIBUTE_BOOL_FALSE),
				NEW(154) AttributeCreatureType(CREATURE_TYPE_APE),
				NEW(155) AttributeType(CREATURE_BELIEF_TYPE_VILLAGER), NEW(156) AttributeSex(SEX_MALE),
				NEW(157) AttributeVillagerJob(VILLAGER_JOB_NONE), NEW(158) AttributeLife(LIFE_HIGH),
				NEW(159) AttributeOnFire(ON_FIRE_IS_NOT_ON_FIRE)),
			NO_ACTION_SPECIFIED),
		AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_NEGATIVE_4]));
	agenda->Examples.AddToLast(NEW(164) CreatureLearningEpisode(
		NEW(165) CreatureLearningContext(
			LESSON_TYPE_ACTION_OBJECT, CREATURE_DESIRE_HUNGER,
			NEW(168) CreatureBeliefAboutVillager(
				NEW(169) AttributeAllegiance(ALLEGIANCE_ENEMY), NEW(170) AttributeOrigin(ORIGIN_NATURAL),
				NEW(171) AttributeAnimate(ATTRIBUTE_BOOL_TRUE), NEW(172) AttributePlayerNumber(PLAYER_NAME_PLAYER_ONE),
				NEW(173) AttributeIsHarderThanMe(ATTRIBUTE_BOOL_FALSE),
				NEW(174) AttributeCreatureType(CREATURE_TYPE_APE),
				NEW(175) AttributeType(CREATURE_BELIEF_TYPE_VILLAGER), NEW(176) AttributeSex(SEX_MALE),
				NEW(177) AttributeVillagerJob(VILLAGER_JOB_NONE), NEW(178) AttributeLife(LIFE_HIGH),
				NEW(179) AttributeOnFire(ON_FIRE_IS_NOT_ON_FIRE)),
			NO_ACTION_SPECIFIED),
		AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_NEGATIVE_4]));
	agenda->ConstructBestTreeForExamples();
}

void Creature::TestInitialLessons2()
{
	DecisionTreeAgenda* agenda =
		mind->decision_tree_collection.agendas[DECISION_TREE_TYPE_ACTIVITY_OBJECT].contents[CREATURE_DESIRE_ANGER];
	agenda->Examples.AddToLast(NEW(193) CreatureLearningEpisode(
		NEW(194) CreatureLearningContext(
			LESSON_TYPE_ACTIVITY_OBJECT, CREATURE_DESIRE_ANGER,
			NEW(197) CreatureBeliefAboutTown(
				NEW(198) AttributeAllegiance(ALLEGIANCE_ENEMY), NEW(199) AttributeOrigin(ORIGIN_NATURAL),
				NEW(200) AttributeAnimate(ATTRIBUTE_BOOL_FALSE),
				NEW(201) AttributePlayerNumber(PLAYER_NAME_PLAYER_THREE),
				NEW(202) AttributeIsHarderThanMe(ATTRIBUTE_BOOL_FALSE),
				NEW(203) AttributeCreatureType(CREATURE_TYPE_APE),
				NEW(204) AttributeType(CREATURE_BELIEF_TYPE_VILLAGER),
				NEW(205) AttributeTownReligiousBeliefInYou(TOWN_BELIEF_VERY_LOW),
				NEW(206) AttributeWhatTownNeedsMost(TOWN_DESIRE_INFO_FOR_FOOD),
				NEW(207) AttributeTownSize(TOWN_SIZE_SMALL), NEW(208) AttributeTribe(TRIBE_TYPE_CELTIC)),
			NO_ACTION_SPECIFIED),
		AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_POSITIVE_4]));
	agenda->Examples.AddToLast(NEW(213) CreatureLearningEpisode(
		NEW(214) CreatureLearningContext(
			LESSON_TYPE_ACTIVITY_OBJECT, CREATURE_DESIRE_ANGER,
			NEW(217) CreatureBeliefAboutTown(
				NEW(218) AttributeAllegiance(ALLEGIANCE_ENEMY), NEW(219) AttributeOrigin(ORIGIN_NATURAL),
				NEW(220) AttributeAnimate(ATTRIBUTE_BOOL_FALSE), NEW(221) AttributePlayerNumber(PLAYER_NAME_PLAYER_ONE),
				NEW(222) AttributeIsHarderThanMe(ATTRIBUTE_BOOL_FALSE),
				NEW(223) AttributeCreatureType(CREATURE_TYPE_APE),
				NEW(224) AttributeType(CREATURE_BELIEF_TYPE_VILLAGER),
				NEW(225) AttributeTownReligiousBeliefInYou(TOWN_BELIEF_VERY_LOW),
				NEW(226) AttributeWhatTownNeedsMost(TOWN_DESIRE_INFO_FOR_FOOD),
				NEW(227) AttributeTownSize(TOWN_SIZE_SMALL), NEW(228) AttributeTribe(TRIBE_TYPE_CELTIC)),
			NO_ACTION_SPECIFIED),
		AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_NEGATIVE_4]));
	agenda->Examples.AddToLast(NEW(233) CreatureLearningEpisode(
		NEW(234) CreatureLearningContext(
			LESSON_TYPE_ACTIVITY_OBJECT, CREATURE_DESIRE_ANGER,
			NEW(237) CreatureBeliefAboutTown(
				NEW(238) AttributeAllegiance(ALLEGIANCE_ENEMY), NEW(239) AttributeOrigin(ORIGIN_NATURAL),
				NEW(240) AttributeAnimate(ATTRIBUTE_BOOL_FALSE),
				NEW(241) AttributePlayerNumber(PLAYER_NAME_PLAYER_THREE),
				NEW(242) AttributeIsHarderThanMe(ATTRIBUTE_BOOL_TRUE),
				NEW(243) AttributeCreatureType(CREATURE_TYPE_APE),
				NEW(244) AttributeType(CREATURE_BELIEF_TYPE_VILLAGER),
				NEW(245) AttributeTownReligiousBeliefInYou(TOWN_BELIEF_VERY_LOW),
				NEW(246) AttributeWhatTownNeedsMost(TOWN_DESIRE_INFO_FOR_FOOD),
				NEW(247) AttributeTownSize(TOWN_SIZE_SMALL), NEW(248) AttributeTribe(TRIBE_TYPE_CELTIC)),
			NO_ACTION_SPECIFIED),
		AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_NEGATIVE_4]));
	agenda->Examples.AddToLast(NEW(253) CreatureLearningEpisode(
		NEW(254) CreatureLearningContext(
			LESSON_TYPE_ACTIVITY_OBJECT, CREATURE_DESIRE_ANGER,
			NEW(257) CreatureBeliefAboutTown(
				NEW(258) AttributeAllegiance(ALLEGIANCE_FRIENDLY), NEW(259) AttributeOrigin(ORIGIN_NATURAL),
				NEW(260) AttributeAnimate(ATTRIBUTE_BOOL_FALSE),
				NEW(261) AttributePlayerNumber(PLAYER_NAME_PLAYER_THREE),
				NEW(262) AttributeIsHarderThanMe(ATTRIBUTE_BOOL_FALSE),
				NEW(263) AttributeCreatureType(CREATURE_TYPE_APE),
				NEW(264) AttributeType(CREATURE_BELIEF_TYPE_VILLAGER),
				NEW(265) AttributeTownReligiousBeliefInYou(TOWN_BELIEF_VERY_LOW),
				NEW(266) AttributeWhatTownNeedsMost(TOWN_DESIRE_INFO_FOR_FOOD),
				NEW(267) AttributeTownSize(TOWN_SIZE_SMALL), NEW(268) AttributeTribe(TRIBE_TYPE_CELTIC)),
			NO_ACTION_SPECIFIED),
		AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_NEGATIVE_4]));
	agenda->ConstructBestTreeForExamples();
}

void Creature::TestInitialLessons3()
{
	DecisionTreeAgenda* agenda =
		mind->decision_tree_collection.agendas[DECISION_TREE_TYPE_ACTIVITY_OBJECT].contents[CREATURE_DESIRE_TO_IMPRESS];
	agenda->Examples.AddToLast(NEW(282) CreatureLearningEpisode(
		NEW(283) CreatureLearningContext(
			LESSON_TYPE_ACTIVITY_OBJECT, CREATURE_DESIRE_TO_IMPRESS,
			NEW(286) CreatureBeliefAboutTown(
				NEW(287) AttributeAllegiance(ALLEGIANCE_ENEMY), NEW(288) AttributeOrigin(ORIGIN_NATURAL),
				NEW(289) AttributeAnimate(ATTRIBUTE_BOOL_FALSE), NEW(290) AttributePlayerNumber(PLAYER_NAME_PLAYER_ONE),
				NEW(291) AttributeIsHarderThanMe(ATTRIBUTE_BOOL_FALSE),
				NEW(292) AttributeCreatureType(CREATURE_TYPE_APE),
				NEW(293) AttributeType(CREATURE_BELIEF_TYPE_VILLAGER),
				NEW(294) AttributeTownReligiousBeliefInYou(TOWN_BELIEF_VERY_LOW),
				NEW(295) AttributeWhatTownNeedsMost(TOWN_DESIRE_INFO_FOR_FOOD),
				NEW(296) AttributeTownSize(TOWN_SIZE_SMALL), NEW(297) AttributeTribe(TRIBE_TYPE_CELTIC)),
			NO_ACTION_SPECIFIED),
		AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_NEGATIVE_4]));
	agenda->Examples.AddToLast(NEW(302) CreatureLearningEpisode(
		NEW(303) CreatureLearningContext(
			LESSON_TYPE_ACTIVITY_OBJECT, CREATURE_DESIRE_TO_IMPRESS,
			NEW(306) CreatureBeliefAboutTown(
				NEW(307) AttributeAllegiance(ALLEGIANCE_ENEMY), NEW(308) AttributeOrigin(ORIGIN_NATURAL),
				NEW(309) AttributeAnimate(ATTRIBUTE_BOOL_FALSE),
				NEW(310) AttributePlayerNumber(PLAYER_NAME_PLAYER_THREE),
				NEW(311) AttributeIsHarderThanMe(ATTRIBUTE_BOOL_FALSE),
				NEW(312) AttributeCreatureType(CREATURE_TYPE_APE),
				NEW(313) AttributeType(CREATURE_BELIEF_TYPE_VILLAGER),
				NEW(314) AttributeTownReligiousBeliefInYou(TOWN_BELIEF_VERY_LOW),
				NEW(315) AttributeWhatTownNeedsMost(TOWN_DESIRE_INFO_FOR_FOOD),
				NEW(316) AttributeTownSize(TOWN_SIZE_SMALL), NEW(317) AttributeTribe(TRIBE_TYPE_CELTIC)),
			NO_ACTION_SPECIFIED),
		AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_POSITIVE_4]));
	agenda->Examples.AddToLast(NEW(322) CreatureLearningEpisode(
		NEW(323) CreatureLearningContext(
			LESSON_TYPE_ACTIVITY_OBJECT, CREATURE_DESIRE_TO_IMPRESS,
			NEW(326) CreatureBeliefAboutTown(
				NEW(327) AttributeAllegiance(ALLEGIANCE_ENEMY), NEW(328) AttributeOrigin(ORIGIN_NATURAL),
				NEW(329) AttributeAnimate(ATTRIBUTE_BOOL_FALSE),
				NEW(330) AttributePlayerNumber(PLAYER_NAME_PLAYER_THREE),
				NEW(331) AttributeIsHarderThanMe(ATTRIBUTE_BOOL_FALSE),
				NEW(332) AttributeCreatureType(CREATURE_TYPE_APE),
				NEW(333) AttributeType(CREATURE_BELIEF_TYPE_VILLAGER),
				NEW(334) AttributeTownReligiousBeliefInYou(TOWN_BELIEF_HIGH),
				NEW(335) AttributeWhatTownNeedsMost(TOWN_DESIRE_INFO_FOR_FOOD),
				NEW(336) AttributeTownSize(TOWN_SIZE_SMALL), NEW(337) AttributeTribe(TRIBE_TYPE_CELTIC)),
			NO_ACTION_SPECIFIED),
		AttributeTest::FineGrainedFeedbackValues[FINE_GRAINED_FEEDBACK_NEGATIVE_4]));
	agenda->ConstructBestTreeForExamples();
}

void Creature::TestInitialLessons4() {}

void Creature::TestInitialLessons5() {}

void Creature::TestInitialLessons6() {}

void Creature::TestInitialLessons7() {}

void Creature::TestInitialLessons8() {}

void Creature::TestInitialLessons9() {}

void Creature::TestInitialLessons10() {}
