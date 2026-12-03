#ifndef BW1_DECOMP_CREATURE_HELP_ENTRY_INCLUDED_H
#define BW1_DECOMP_CREATURE_HELP_ENTRY_INCLUDED_H

#include <chlasm/CreatureEnum.h> /* For enum CREATURE_HELP_TYPE, CREATURE_TUTORIAL_LAST */
#include <re_common.h>           /* For bool32_t */

// Forward Declares

class Creature;
class GInterfaceStatus;

struct CreatureHelpEntry
{
	char     Name[256];
	uint32_t MinHelpLevel;
	void (*Script)(Creature* creature, unsigned long help);
	uint32_t HelpCount;
	GInterfaceStatus* (Creature::*Condition)();
	bool32_t Stackable;
	bool32_t SingleEntry;

	// BW1W120 009d9ba8
	static CreatureHelpEntry HelpTable[CREATURE_HELP_TYPE_LAST];
	// BW1W120 00c82854
	static bool32_t (Creature::* TutorialConditions[CREATURE_TUTORIAL_LAST])();
	// BW1W120 004ca740 BW1M119 0123d620
	static void RunScriptShowIncreaseSource(Creature* creature, unsigned long help);
	// BW1W120 004ca790 BW1M119 0123d550
	static void RunScriptShowDecreaseSource(Creature* creature, unsigned long help);
	// BW1W120 004ca7e0 BW1M119 0123d480
	static void RunScriptShowIncreaseDesire(Creature* creature, unsigned long help);
	// BW1W120 004ca830 BW1M119 0123d3b0
	static void RunScriptShowDecreaseDesire(Creature* creature, unsigned long help);
	// BW1W120 004ca880 BW1M119 0123d2d0
	static void RunScriptShowIncreaseOpinion(Creature* creature, unsigned long help);
	// BW1W120 004ca8d0 BW1M119 0123d1f0
	static void RunScriptShowDecreaseOpinion(Creature* creature, unsigned long help);
	// BW1W120 004ca920 BW1M119 0123d110
	static void RunScriptShowLearnNormalAction(Creature* creature, unsigned long help);
	// BW1W120 004ca970 BW1M119 0123d010
	static void RunScriptShowLearnMagicAction(Creature* creature, unsigned long help);
	// BW1W120 004ca9d0 BW1M119 0123cf20
	static void RunScriptShowNearlyLearntNormalAction(Creature* creature, unsigned long help);
	// BW1W120 004caa20 BW1M119 0123ce20
	static void RunScriptShowNearlyLearntMagicAction(Creature* creature, unsigned long help);
	// BW1W120 004caa80 BW1M119 0123cce0
	static void RunScriptCurrentDesire(Creature* creature, unsigned long help);
	// BW1W120 004cab40 BW1M119 0123cc10
	static void RunScriptShowReceivedSpell(Creature* creature, unsigned long help);
	// BW1W120 004cab90 BW1M119 0123cb40
	static void RunScriptShowFinishedSpell(Creature* creature, unsigned long help);
	// BW1W120 004cabe0 BW1M119 0123ca70
	static void RunScriptShowTutorial(Creature* creature, unsigned long help);
	// BW1W120 004cac30 BW1M119 0123ca10
	static void RunScriptShowStageInitial(Creature* creature, unsigned long help);
	// BW1W120 004cac40 BW1M119 0123c970
	static void RunScriptShowStageLearnToEat(Creature* creature, unsigned long help);
	// BW1W120 004cac70 BW1M119 0123c8d0
	static void RunScriptShowStagePunishment(Creature* creature, unsigned long help);
	// BW1W120 004caca0 BW1M119 0123c820
	static void RunScriptShowStageLeashPullAndPickup(Creature* creature, unsigned long help);
	// BW1W120 004cacd0 BW1M119 0123c770
	static void RunScriptShowStageLeashAttachToHouse(Creature* creature, unsigned long help);
	// BW1W120 004cad00 BW1M119 0123c6c0
	static void RunScriptShowStageLeashGoodAndEvil(Creature* creature, unsigned long help);
	// BW1W120 004cad30 BW1M119 0123c620
	static void RunScriptShowStageLearnSpell(Creature* creature, unsigned long help);
	// BW1W120 004cad60 BW1M119 0123c570
	static void RunScriptShowStageLearnToImpressTown(Creature* creature, unsigned long help);
	// BW1W120 004cad90 BW1M119 0123c4d0
	static void RunScriptShowStageMeetGuide(Creature* creature, unsigned long help);
	// BW1W120 004cadc0 BW1M119 0123c420
	static void RunScriptShowStageFriendsWithGuide(Creature* creature, unsigned long help);
	// BW1W120 004cadf0 BW1M119 0123c370
	static void RunScriptShowStageGuideExplainsHistory(Creature* creature, unsigned long help);
	// BW1W120 004cae20 BW1M119 0123c2d0
	static void RunScriptShowStageLearnToFight(Creature* creature, unsigned long help);
	// BW1W120 004cae50 BW1M119 0123c220
	static void RunScriptShowStageLearnToHelpTown(Creature* creature, unsigned long help);
	// BW1W120 004cae80 BW1M119 0123c0f0
	static void RunScriptShowStageFullyMature(Creature* creature, unsigned long help);
	// BW1W120 004caf00 BW1M119 0123bff0
	static void RunScriptShowCurrentSource(Creature* creature, unsigned long help);
	// BW1W120 004caf70 BW1M119 0123bf20
	static void RunScriptShowPhysicalProblem(Creature* creature, unsigned long help);
	// BW1W120 004cafc0 BW1M119 0123be70
	static void RunScriptShowMentalProblem(Creature* creature, unsigned long help);
	// BW1W120 004cb000 BW1M119 0123bd90
	static void RunScriptShowHasntLearntNormalAction(Creature* creature, unsigned long help);
	// BW1W120 004cb050 BW1M119 0123bcb0
	static void RunScriptShowTownAttitudeToCreature(Creature* creature, unsigned long help);
	// BW1W120 004cb0a0 BW1M119 0123bbc0
	static void RunScriptShowCannotLearnActionInThisDevelopmentPhase(Creature* creature, unsigned long help);
	// BW1W120 004cb0f0 BW1M119 0123bae0
	static void RunScriptShowDevelopmentCriteria(Creature* creature, unsigned long help);
	// BW1W120 004cb140 BW1M119 0123ba10
	static void RunScriptMessedUpAction(Creature* creature, unsigned long help);
	// BW1W120 004cb190 BW1M119 0123b930
	static void RunScriptShowCantLearnNormalActionYet(Creature* creature, unsigned long help);
	// BW1W120 004cb1e0 BW1M119 0123b850
	static void RunScriptShowCantLearnMagicActionYet(Creature* creature, unsigned long help);
	// BW1W120 004cb230 BW1M119 0123b740
	static void RunScriptMiscellaneousStackedHelp(Creature* creature, unsigned long help);
	// BW1W120 004cb2a0 BW1M119 0123b660
	static void RunScriptMiscellaneousUnStackedHelp(Creature* creature, unsigned long help);
	// BW1W120 004cb2f0 BW1M119 0123b550
	static void RunScriptFailureExplanation(Creature* creature, unsigned long help);
};

static uint32_t HelpEntryReserved;

#endif /* BW1_DECOMP_CREATURE_HELP_ENTRY_INCLUDED_H */
