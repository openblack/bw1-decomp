#include "HelpSystem.h"

#include "ColourConstants.h" /* For White */
#include "Game.h"
#include "GameInfo.h"
#include "GameThingWithPos.h"
#include "GameTimeConstants.h"
#include "HelpProfile.h"
#include "Rand.h"
#include "Script.h"

enum HELP_SYSTEM_MESSAGE_SET_TYPE
{
	HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED = 0,
	HELP_SYSTEM_MESSAGE_SET_TYPE_RANDOM = 1,
	HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY = 2,
	HELP_SYSTEM_MESSAGE_SET_TYPE_SCRIPT = 3,
};

struct HelpSystemMessageSetDefinition
{
	HELP_TEXT                    StartText;
	HELP_TEXT                    EndText;
	HELP_SYSTEM_MESSAGE_SET_TYPE Type;
	HELP_SET_CATEGORY            Category;
	char*                        Script;
};

// clang-format off
static HelpSystemMessageSetDefinition MessageSetDefinitions[HELP_SYSTEM_MESSAGE_SET_LAST] = {
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_NONE,               "MultiHelpJustTalkWithText"},
#ifdef VERSION_BW1WCI
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_01_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_01_TEXT_02,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_02_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_02_TEXT_07,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_03_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_03_TEXT_12,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_04_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_04_TEXT_04,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_05_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_05_TEXT_03,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_06_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_06_TEXT_03,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_07_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_07_TEXT_05,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_08_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_08_TEXT_08,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_09_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_09_TEXT_06,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_10_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_10_TEXT_05,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_11_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_11_TEXT_03,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_12_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_12_TEXT_02,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_13_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_13_TEXT_03,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_14_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_14_TEXT_04,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_CI_BANTER_SET_15_TEXT_01,               (HELP_TEXT)HELP_TEXT_CI_BANTER_SET_15_TEXT_04,               HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
#else
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_01_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_01_TEXT_04,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_02_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_02_TEXT_04,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_03_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_03_TEXT_04,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_04_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_04_TEXT_04,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_05_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_05_TEXT_02,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_06_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_06_TEXT_04,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_07_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_07_TEXT_05,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_08_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_08_TEXT_04,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_09_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_09_TEXT_07,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_10_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_10_TEXT_05,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_11_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_11_TEXT_04,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_12_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_12_TEXT_05,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_13_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_13_TEXT_05,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_14_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_14_TEXT_02,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_15_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_15_TEXT_06,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
#endif
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_16_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_16_TEXT_06,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_17_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_17_TEXT_05,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_18_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_18_TEXT_09,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_19_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_19_TEXT_06,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_20_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_20_TEXT_04,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_21_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_21_TEXT_04,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_22_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_22_TEXT_03,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_23_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_23_TEXT_07,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_24_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_24_TEXT_03,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_BANTER_SET_25_TEXT_01,                  (HELP_TEXT)HELP_TEXT_BANTER_SET_25_TEXT_05,                  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_BANTER,             "MultiBanter"},
	{(HELP_TEXT)HELP_TEXT_INTERFACE_LOOK_AT_LAND_01,              (HELP_TEXT)HELP_TEXT_INTERFACE_LOOK_AT_LAND_06,              HELP_SYSTEM_MESSAGE_SET_TYPE_RANDOM, HELP_SET_CATEGORY_INTERFACE,          "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_INTERFACE_NEAR_INCLUSION_DISTANCE_01,   (HELP_TEXT)HELP_TEXT_INTERFACE_NEAR_INCLUSION_DISTANCE_06,   HELP_SYSTEM_MESSAGE_SET_TYPE_RANDOM, HELP_SET_CATEGORY_INTERFACE,          "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_INTERFACE_LOOK_AT_SKY_01,               (HELP_TEXT)HELP_TEXT_INTERFACE_LOOK_AT_SKY_06,               HELP_SYSTEM_MESSAGE_SET_TYPE_RANDOM, HELP_SET_CATEGORY_INTERFACE,          "MultiHelpJustTalkWithText"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_INTERFACE,          "MultiHelpJustTalkWithText"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_INTERFACE,          "MultiHelpJustTalkWithText"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_INTERFACE,          "MultiHelpJustTalkWithText"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_INTERFACE,          "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_NOT_INTERESTED_01,             (HELP_TEXT)HELP_TEXT_QUESTION_NOT_INTERESTED_14,             HELP_SYSTEM_MESSAGE_SET_TYPE_RANDOM, HELP_SET_CATEGORY_VILLAGER_QUERY,     "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_NONBELIEVER_EXTRA_01, (HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_NONBELIEVER_EXTRA_05, HELP_SYSTEM_MESSAGE_SET_TYPE_RANDOM, HELP_SET_CATEGORY_VILLAGER_QUERY,     "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_CHILD_01,                      (HELP_TEXT)HELP_TEXT_QUESTION_CHILD_06,                      HELP_SYSTEM_MESSAGE_SET_TYPE_RANDOM, HELP_SET_CATEGORY_VILLAGER_QUERY,     "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_SCROLL_HIGHLIGHT_01,           (HELP_TEXT)HELP_TEXT_QUESTION_SCROLL_HIGHLIGHT_02,           HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_OBJECT_QUERY,       "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_SCROLL_HIGHLIGHT_NEW_01,       (HELP_TEXT)HELP_TEXT_QUESTION_SCROLL_HIGHLIGHT_NEW_10,       HELP_SYSTEM_MESSAGE_SET_TYPE_RANDOM, HELP_SET_CATEGORY_OBJECT_QUERY,       "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_VAGRANT_01,                    (HELP_TEXT)HELP_TEXT_QUESTION_VAGRANT_01,                    HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_VILLAGER_QUERY,     "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_NONE,        (HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_NONE,        HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_VILLAGER_QUERY,     "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_FARMER,      (HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_FARMER,      HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_VILLAGER_QUERY,     "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_FORESTER,    (HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_FORESTER,    HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_VILLAGER_QUERY,     "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_FISHERMAN,   (HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_FISHERMAN,   HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_VILLAGER_QUERY,     "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_BUILDER,     (HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_BUILDER,     HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_VILLAGER_QUERY,     "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_BREEDER,     (HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_NONE,        HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_VILLAGER_QUERY,     "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_PROTECTION,  (HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_PROTECTION,  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_VILLAGER_QUERY,     "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_MISSIONARY,  (HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_DISCIPLE_MISSIONARY,  HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_VILLAGER_QUERY,     "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_NONBELIEVER_EXTRA_01, (HELP_TEXT)HELP_TEXT_QUESTION_VILLAGER_NONBELIEVER_EXTRA_01, HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{(HELP_TEXT)HELP_TEXT_QUESTION_ABODE_INFO_WONDER_01,          (HELP_TEXT)HELP_TEXT_QUESTION_ABODE_INFO_WONDER_02,          HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_OBJECT_QUERY,       "HelpJustTalkMaybeWithSpirits"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_36,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_36,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_37,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_37,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_38,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_38,                            HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_39,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_39,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_40,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_40,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_41,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_41,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_45,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_45,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_42,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_42,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_43,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_43,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_44,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_44,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_09,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_09,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_10,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_10,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_11,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_11,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_12,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_12,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_13,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_14,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_15,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_16,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_17,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_17,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_18,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_18,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_19,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_19,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_FREEZE_01,          (HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_FREEZE_01,          HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_SMALL_01,           (HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_SMALL_01,           HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_BIG_01,             (HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_BIG_01,             HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_WEAK_01,            (HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_WEAK_01,            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_STRONG_01,          (HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_STRONG_01,          HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_INVISIBLE_01,       (HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_INVISIBLE_01,       HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_COMPASSION_01,      (HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_COMPASSION_01,      HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_ANGRY_01,           (HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_ANGRY_01,           HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_ITCHY_01,           (HELP_TEXT)HELP_TEXT_HAND_CREATURE_SPELL_ITCHY_01,           HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_22,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_23,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_21,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_21,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_FUNGUS_01,                         (HELP_TEXT)HELP_TEXT_HAND_FUNGUS_01,                         HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_MAGIC_MUSHROOM_01,                 (HELP_TEXT)HELP_TEXT_HAND_MAGIC_MUSHROOM_01,                 HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_26,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_26,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_POO_01,                            (HELP_TEXT)HELP_TEXT_HAND_POO_05,                            HELP_SYSTEM_MESSAGE_SET_TYPE_RANDOM, HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_28,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_28,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_29,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_29,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_24,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_24,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_25,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_25,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_27,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_27,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_ON_FIRE_01,                        (HELP_TEXT)HELP_TEXT_HAND_ON_FIRE_02,                        HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_30,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_35,                            HELP_SYSTEM_MESSAGE_SET_TYPE_RANDOM, HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_HAND_HELP_ORB_01,                       (HELP_TEXT)HELP_TEXT_HAND_HELP_ORB_01,                       HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND,            "MultiHelpJustTalkWithText"},
	{(HELP_TEXT)HELP_TEXT_NEW_HAND_01,                            (HELP_TEXT)HELP_TEXT_NEW_HAND_04,                            HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED,  HELP_SET_CATEGORY_IN_HAND_FIRST_TIME, "MultiHelpJustTalkWithText"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_SCRIPT, HELP_SET_CATEGORY_SPECIAL_GUIDE,      "TotemGuide"},
	{HELP_TEXT_NONE,                                              HELP_TEXT_NONE,                                              HELP_SYSTEM_MESSAGE_SET_TYPE_SCRIPT, HELP_SET_CATEGORY_SPECIAL_GUIDE,      "CitadelGuide"},
};
// clang-format on

void HelpSystem::SetSetSent(HELP_SYSTEM_MESSAGE_SET set)
{
	MessageSetSentTime[set] = GGame::g_game->data.GetGameTurn();
	TriggerCategory(MessageSetDefinitions[set].Category);
	MessageSetSentCount[set]++;
	LastMessageSet = set;
	LastMessageTime = GGame::g_game->data.GetGameTurn();
	GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_HELP_QUERY);
}

void HelpSystem::GetStartAndEndTextForSet(HELP_SYSTEM_MESSAGE_SET set, unsigned long* start_text,
                                          unsigned long* end_text, GameThingWithPos* thing)
{
	switch (MessageSetDefinitions[set].Type)
	{
	case HELP_SYSTEM_MESSAGE_SET_TYPE_FIXED:
		*start_text = MessageSetDefinitions[set].StartText;
		*end_text = MessageSetDefinitions[set].EndText;
		return;
	case HELP_SYSTEM_MESSAGE_SET_TYPE_RANDOM:
		*start_text = *end_text = GetRandomTextFromSet(set);
		return;
	case HELP_SYSTEM_MESSAGE_SET_TYPE_QUERY:
		if (thing != NULL)
		{
			*start_text = thing->GetQueryFirstEnumText();
			*end_text = thing->GetQueryLastEnumText();
			return;
		}
		break;
	}
	*start_text = *end_text = HELP_TEXT_NONE;
}

bool32_t HelpSystem::RunMessageSet(HELP_SYSTEM_MESSAGE_SET set, GameThingWithPos* thing)
{
	unsigned long startText;
	unsigned long endText;
	if (StopRunningScripts())
	{
		SetSetSent(set);
		if (MessageSetDefinitions[set].Type != HELP_SYSTEM_MESSAGE_SET_TYPE_SCRIPT)
		{
			GetStartAndEndTextForSet(set, &startText, &endText, thing);
			RunMessage(startText, endText, MessageSetDefinitions[set].Script);
		}
		else
		{
			RunMessage(MessageSetDefinitions[set].Script);
		}
		return true;
	}
	return false;
}

unsigned long HelpSystem::GetRandomTextFromSet(HELP_SYSTEM_MESSAGE_SET set)
{
	unsigned long startText = MessageSetDefinitions[set].StartText;
	unsigned long endText = MessageSetDefinitions[set].EndText;
	return startText + GRand::LocalRand(endText - startText + 1);
}

bool32_t HelpSystem::StopHelpScriptsForNewHelp()
{
	SCRIPT_TASK task = GGame::g_game->help_system->DialogueControlTask;
	if (task != SCRIPT_TASK_NONE)
	{
		if (GScript::GetLib()->GetScriptType(task) & (VMScriptType_Help | VMScriptType_MultiplayerHelp))
		{
			GScript::StopHelpScripts();
			return true;
		}
		return false;
	}
	GScript::StopHelpScripts();
	return true;
}

bool32_t HelpSystem::StopRunningScripts()
{
	return HelpSystem::StopHelpScriptsForNewHelp();
}

bool32_t HelpSystem::RunMessage(char* script)
{
	if (StopRunningScripts())
	{
		LastMessageTime = GGame::g_game->data.GetGameTurn();
		GGame::g_game->script->StartScript(script);
		return true;
	}
	return false;
}

bool32_t HelpSystem::RunMessage(unsigned long start_text, unsigned long end_text, char* script)
{
	if (start_text > end_text)
	{
		return false;
	}
	if (StopRunningScripts())
	{
		LastMessageTime = GGame::g_game->data.GetGameTurn();
		GScript::GetLib()->FLOAT_PUSH(start_text);
		GScript::GetLib()->FLOAT_PUSH(end_text);
		GGame::g_game->script->StartScript(script);
		return true;
	}
	return false;
}

bool32_t HelpSystem::RunMessage(unsigned long start_text, unsigned long end_text, GameThingWithPos* thing, char* script)
{
	if (start_text > end_text)
	{
		return false;
	}
	if (StopRunningScripts())
	{
		LastMessageTime = GGame::g_game->data.GetGameTurn();
		GScript::GetLib()->FLOAT_PUSH(start_text);
		GScript::GetLib()->FLOAT_PUSH(end_text);
		uint32_t id = GScript::AddScriptGameThing(thing, false);
		GScript::GetLib()->PUSH((void*)id, VMType_OBJECT);
		GGame::g_game->script->StartScript(script);
		return true;
	}
	return false;
}

bool32_t HelpSystem::HasTimeElaspedSinceMessageSent(HELP_SYSTEM_MESSAGE_SET set, float seconds) const
{
	int turns = GGame::g_game->data.GetGameTurn() - MessageSetSentTime[set];
	return GAME_TICKS_TO_REAL_WORLD_SECONDS(turns) > seconds;
}

bool32_t HelpSystem::HasTimeElapsedSinceCategoryTriggered(HELP_SET_CATEGORY category, float seconds) const
{
	int turns = GGame::g_game->data.GetGameTurn() - CategoryTriggerTime[category];
	return GAME_TICKS_TO_REAL_WORLD_SECONDS(turns) > seconds;
}

bool32_t HelpSystem::HasTimeElapsedSinceLastMessage(float seconds) const
{
	int turns = GGame::g_game->data.GetGameTurn() - LastMessageTime;
	return GAME_TICKS_TO_REAL_WORLD_SECONDS(turns) > seconds;
}
