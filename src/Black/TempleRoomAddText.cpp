#include <ctype.h> /* For iswspace */

#include "TempleRoom.h"

#include <stdlib.h> /* For _wtoi */
#include <string.h> /* For memset, wcscat, wcscpy, wcslen, wcsncat, wcsncpy, wcsstr */

#include <chlasm/Enum.h>          /* For enum CREATURE_RECEIVE_SPELL_TYPE, CREATURE_DESIRES, VILLAGER_DISCIPLE */
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_ROOM_* */
#include <Lionhead/LH3DLib/development/LH3DText.h> /* For struct GatheringText */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>       /* For UNICODE_sprintf */

#include "Alignment.h"                  /* For class GAlignment */
#include "BindableAction.h"             /* For struct BindableAction */
#include "ColourConstants.h"            /* For White */
#include "ControlMap.h"                 /* For class ControlMap */
#include "Creature.h"                   /* For class Creature */
#include "CreatureAttitudeConstants.h"  /* For AttitudeFeedbackDecay */
#include "CreatureAttitudeToCreature.h" /* For class CreatureAttitudeToCreature */
#include "CreatureBeliefType.h"         /* For enum CREATURE_BELIEF_TYPE */
#include "CreatureMental.h"             /* For class CreatureMental */
#include "CreaturePhysical.h"           /* For class CreaturePhysical */
#include "CreatureReceiveSpell.h"       /* For struct CreatureReceiveSpell */
#include "GJUtils.h"                    /* For GJUtils::Min2 */
#include "Game.h"                       /* For class GGame */
#include "GameStats.h"                  /* For class GameStats */
#include "GameTimeConstants.h"          /* For SecondsPerYear */
#include "HelpText.h"                   /* For struct HelpTextData */
#include "Player.h"                     /* For class GPlayer */
#include "PlayerProfile.h"              /* For struct PlayerProfile */
#include "Setup.h"                      /* For SCRIPT_TEXT_NON_BREAKING_SPACE */
#include "Temple.h"                     /* For struct Temple */
#include "TimerConstants.h"             /* For MillisecondsPerSecond */

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 1)
#endif

#define TEMPLE_ROOM_LEVEL_COUNT        (HELP_TEXT_HOW_MUCH_05 - HELP_TEXT_HOW_MUCH_01 + 1)
#define TEMPLE_ROOM_SCROLL_TEXT_WIDTH  230
#define TEMPLE_ROOM_SCROLL_TEXT_ASPECT 1.75f

void TempleRoom::AddRawText(wchar_t* text, wchar_t* raw_text)
{
	if (wcslen(text) + wcslen(raw_text) < TEMPLE_ROOM_MAX_TEXT)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(raw_text, text);
		AddNewLine(text);
	}
}

#ifdef VERSION_BW1WCI
void TempleRoom::AddText(wchar_t* text, unsigned long help_text, unsigned long creature_index, Creature* room_creature)
#else
void TempleRoom::AddText(wchar_t* text, unsigned long help_text, unsigned long creature_index)
#endif
{
	if (help_text <= 0)
	{
		return;
	}
#ifdef VERSION_BW1WCI
	if (room_creature == NULL)
	{
		room_creature = GGame::g_game->MyPlayer()->GetCreature();
	}

#define TEMPLE_SCROLL_CREATURE room_creature
#else
#define TEMPLE_SCROLL_CREATURE GGame::g_game->MyPlayer()->GetCreature()
#endif

	switch (help_text)
	{
	case HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_DISCOVERED_CHALLENGES:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_DISCOVERED_CHALLENGES),
		                  GGame::g_game->temple->GetNumberOfChallenges());
		break;
	case HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_COMPLETED_CHALLENGES:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_COMPLETED_CHALLENGES),
		                  GGame::g_game->temple->GetNumberOfCompletedChallenges());
		break;
	case HELP_TEXT_ROOM_TOTAL_POPULATION:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_TOTAL_POPULATION),
		                  GGame::g_game->data.WorldPopulation);
		break;
	case HELP_TEXT_ROOM_PERCENT_OF_POPULATION_BELIEVE_IN_YOU:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERCENT_OF_POPULATION_BELIEVE_IN_YOU),
		                  GGame::g_game->MyPlayer()->GetProportionOfWorldPopulationWhoBelieveInMe() * 100.0f);
		break;
	case HELP_TEXT_ROOM_PERCENT_OF_POPULATION_THAT_ARE_MALE:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERCENT_OF_POPULATION_THAT_ARE_MALE),
		                  GGame::g_game->MyPlayer()->GetPercentageOfMalesInTheWorld() * 100.0f);
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_DEATHS_IN_YOUR_REGION:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_DEATHS_IN_YOUR_REGION),
		                  GGame::g_game->MyPlayer()->GetTotalDeathsInWholeWorld());
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_BIRTHS_IN_YOUR_REGION:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_BIRTHS_IN_YOUR_REGION),
		                  GGame::g_game->MyPlayer()->GetTotalBirthsInWholeWorld());
		break;
	case HELP_TEXT_PAUSE_STATS_108:
		if (GGame::g_game->MyPlayer() != NULL && GGame::g_game->MyPlayer()->GetStats() != NULL)
		{
			wchar_t statistic[512];
			memset(statistic, 0, sizeof(statistic));
			uint32_t sacrifices = GGame::g_game->MyPlayer()->GetStats()->TotalNumSacrifices;
			UNICODE_sprintf(statistic, L"%s: %i", HelpTextData::GetTextL(HELP_TEXT_PAUSE_STATS_108), sacrifices);
			SeeIfAnyCuttingUpOfTheTextNeedsDoing(statistic, text);
		}
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_BUILDINGS_BUILT:
		if (GameStats* gameStats = GGame::g_game->MyPlayer()->GetStats())
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_BUILDINGS_BUILT),
			                  gameStats->GetTotalBuildings());
		}
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_WONDERS_BUILT:
		if (GameStats* gameStats = GGame::g_game->MyPlayer()->GetStats())
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_WONDERS_BUILT),
			                  gameStats->GetTotalWonders());
		}
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_DISCIPLES:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_DISCIPLES),
		                  GGame::g_game->MyPlayer()->GetTotalNumberOfDisciples());
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_BUILDERS:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_BUILDERS),
		                  GGame::g_game->MyPlayer()->GetNumberOfDisciples(VILLAGER_DISCIPLE_BUILDER));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_BREEDERS:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_BREEDERS),
		                  GGame::g_game->MyPlayer()->GetNumberOfDisciples(VILLAGER_DISCIPLE_BREEDER));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_FISHERMEN:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_FISHERMEN),
		                  GGame::g_game->MyPlayer()->GetNumberOfDisciples(VILLAGER_DISCIPLE_FISHERMAN));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_FARMERS:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_FARMERS),
		                  GGame::g_game->MyPlayer()->GetNumberOfDisciples(VILLAGER_DISCIPLE_FARMER));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_FORESTERS:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_FORESTERS),
		                  GGame::g_game->MyPlayer()->GetNumberOfDisciples(VILLAGER_DISCIPLE_FORESTER));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_PROTECTORS:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_PROTECTORS),
		                  GGame::g_game->MyPlayer()->GetNumberOfDisciples(VILLAGER_DISCIPLE_PROTECTION));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_MISSIONARIES:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_MISSIONARIES),
		                  GGame::g_game->MyPlayer()->GetNumberOfDisciples(VILLAGER_DISCIPLE_MISSIONARY));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_CRAFTSMEN:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_CRAFTSMEN),
		                  GGame::g_game->MyPlayer()->GetNumberOfDisciples(VILLAGER_DISCIPLE_CRAFTSMAN));
		break;
	case HELP_TEXT_ROOM_NUMBER_OF_TRADERS:
		SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_NUMBER_OF_TRADERS),
		                  GGame::g_game->MyPlayer()->GetNumberOfDisciples(VILLAGER_DISCIPLE_TRADER));
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NAME:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteText(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NAME),
			               TEMPLE_SCROLL_CREATURE->name);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_AGE:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_AGE),
			                  TEMPLE_SCROLL_CREATURE->physical->GetAge());
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_HEALTH:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_HEALTH),
			                  TEMPLE_SCROLL_CREATURE->GetLife() * 100.0);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_ALIGNMENT:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteText(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_ALIGNMENT),
			               HelpTextData::GetTextL(HELP_TEXT_ALIGNMENT_01 +
			                                      GAlignment::GetDiscreteAlignmentValue(
													  TEMPLE_SCROLL_CREATURE->GetAlignment()->GetValue())));
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_ENERGY:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_ENERGY),
			                  TEMPLE_SCROLL_CREATURE->physical->GetEnergy() * 100.0);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_STRENGTH:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_STRENGTH),
			                  TEMPLE_SCROLL_CREATURE->physical->GetStrength() * 100.0);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_FATNESS:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_FATNESS),
			                  TEMPLE_SCROLL_CREATURE->physical->GetFatness() * 100.0);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_EXHAUSTION:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_EXHAUSTION),
			                  TEMPLE_SCROLL_CREATURE->physical->GetExhaustion() * 100.0);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_DEHYDRATION:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_DEHYDRATION),
			                  TEMPLE_SCROLL_CREATURE->physical->GetDehydration() * 100.0);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_ITCHINESS:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_ITCHINESS),
			                  TEMPLE_SCROLL_CREATURE->physical->GetItchiness() * 100.0);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_AMOUNTOFPOO:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_AMOUNTOFPOO),
			                  TEMPLE_SCROLL_CREATURE->physical->GetAmountOfPoo() * 100.0);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPEOPLEKILLED:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPEOPLEKILLED),
			                  TEMPLE_SCROLL_CREATURE->NumPeopleKilled);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFANIMALSKILLED:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFANIMALSKILLED),
			                  TEMPLE_SCROLL_CREATURE->NumAnimalsKilled);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFCREATURESKILLED:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFCREATURESKILLED),
			                  TEMPLE_SCROLL_CREATURE->NumCreaturesKilled);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESFOUGHT:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESFOUGHT),
			                  TEMPLE_SCROLL_CREATURE->NumBattlesFought);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESWON:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESWON),
			                  TEMPLE_SCROLL_CREATURE->NumBattlesWon);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPOOS:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPOOS),
			                  TEMPLE_SCROLL_CREATURE->NumPoos);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFMUSHROOMSEATEN:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFMUSHROOMSEATEN),
			                  TEMPLE_SCROLL_CREATURE->NumMushroomsEaten);
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_WARMTH:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			float    warmth = (TEMPLE_SCROLL_CREATURE->physical->GetWarmth() + 1.0f) * 0.5f;
			uint32_t level = warmth * TEMPLE_ROOM_LEVEL_COUNT;
			level = GJUtils::Min2(level, TEMPLE_ROOM_LEVEL_COUNT - 1U);
			SubstituteText(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_WARMTH),
			               HelpTextData::GetTextL(HELP_TEXT_HOW_WARM_01 + level));
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_ILLNESS:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			float    illness = TEMPLE_SCROLL_CREATURE->physical->Illness;
			uint32_t level = illness * TEMPLE_ROOM_LEVEL_COUNT;
			level = GJUtils::Min2(level, TEMPLE_ROOM_LEVEL_COUNT - 1U);
			SubstituteText(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_ILLNESS),
			               HelpTextData::GetTextL(HELP_TEXT_HOW_ILL_01 + level));
		}
		break;
	case HELP_TEXT_ROOM_CREATURE_SCROLL_SPELLS_RECEIVED:
		if (Creature* creature = TEMPLE_SCROLL_CREATURE)
		{
			bool32_t found = false;
			for (uint32_t i = 0; i < CREATURE_RECEIVE_SPELL_SLOTS; i++)
			{
				if (creature->ReceiveSpell->data[i].State != CREATURE_RECEIVE_SPELL_STATE_INACTIVE)
				{
					uint32_t spellText;
#ifdef VERSION_BW1WCI
					if (i >= CREATURE_RECEIVE_SPELL_ANTI_SPELL)
					{
						spellText = HELP_TEXT_CREATURE_RECEIVED_SPELL_17 + i - CREATURE_RECEIVE_SPELL_ANTI_SPELL;
					}
					else
#endif
					{
						spellText = HELP_TEXT_CREATURE_RECEIVED_SPELL_01 + i;
					}
					SubstituteText(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_SPELLS_RECEIVED),
					               HelpTextData::GetTextL(spellText));
					found = true;
					break;
				}
			}
			if (!found)
			{
				SubstituteText(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_CREATURE_SCROLL_SPELLS_RECEIVED),
				               HelpTextData::GetTextL(HELP_TEXT_DIALOG_ADDITION_101));
			}
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_GREEDY:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteText(
				text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_GREEDY),
				TEMPLE_SCROLL_CREATURE->mind->desires.GetTextSummarisingAttitudeToDesire(CREATURE_DESIRE_HUNGER));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_LETHARGIC:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteText(
				text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_LETHARGIC),
				TEMPLE_SCROLL_CREATURE->mind->desires.GetTextSummarisingAttitudeToDesire(CREATURE_DESIRE_TIREDNESS));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_ANGRY:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteText(
				text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_ANGRY),
				TEMPLE_SCROLL_CREATURE->mind->desires.GetTextSummarisingAttitudeToDesire(CREATURE_DESIRE_ANGER));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_COMPASSIONATE:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteText(
				text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_COMPASSIONATE),
				TEMPLE_SCROLL_CREATURE->mind->desires.GetTextSummarisingAttitudeToDesire(CREATURE_DESIRE_COMPASSION));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_TERRIFIED:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteText(
				text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_TERRIFIED),
				TEMPLE_SCROLL_CREATURE->mind->desires.GetTextSummarisingAttitudeToDesire(CREATURE_DESIRE_FEAR));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_PLAYFUL:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteText(
				text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_PLAYFUL),
				TEMPLE_SCROLL_CREATURE->mind->desires.GetTextSummarisingAttitudeToDesire(CREATURE_DESIRE_TO_PLAY));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_PLAYER:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			float alignment = TEMPLE_SCROLL_CREATURE->mind->AttitudeToPlayer.HowNicePlayerHasBeenToMe;
			SubstituteText(
				text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_PLAYER),
				HelpTextData::GetTextL(HELP_TEXT_ALIGNMENT_01 + GAlignment::GetDiscreteAlignmentValue(alignment)));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_START:
		if (Creature* creature = TEMPLE_SCROLL_CREATURE)
		{
			CreatureAttitudeToCreature* attitude = creature->mind->AttitudesToCreatures.GetAtPosition(creature_index);
			SubstituteText(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_START),
			               attitude->creature->name);
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_END:
		if (Creature* creature = TEMPLE_SCROLL_CREATURE)
		{
			CreatureAttitudeToCreature* attitude = creature->mind->AttitudesToCreatures.GetAtPosition(creature_index);
			float                       alignment = attitude->HowNice;
			SubstituteText(
				text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_END),
				HelpTextData::GetTextL(HELP_TEXT_ALIGNMENT_01 + GAlignment::GetDiscreteAlignmentValue(alignment)));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_HOW_MUCH_ATTENTION_PLAYER_HAS_GIVEN_ME:
		if (Creature* creature = TEMPLE_SCROLL_CREATURE)
		{
			float attention;
			if (creature->physical->NumGameTicksAlive != 0)
			{
				attention = (float)creature->mind->AttitudeToPlayer.TotalNumGameTicksPlayerHasBeenWatchingMe /
				            (float)creature->physical->NumGameTicksAlive;
			}
			else
			{
				attention = 0.0f;
			}
			uint32_t level = attention * TEMPLE_ROOM_LEVEL_COUNT;
			level = GJUtils::Min2(level, TEMPLE_ROOM_LEVEL_COUNT - 1U);
			SubstituteText(text,
			               HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_HOW_MUCH_ATTENTION_PLAYER_HAS_GIVEN_ME),
			               HelpTextData::GetTextL(HELP_TEXT_HOW_MUCH_01 + level));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_PERCEIVED_PLAYER_DESIRE:
		if (Creature* creature = TEMPLE_SCROLL_CREATURE)
		{
			CREATURE_DESIRES desire =
				creature->mind->AttitudeToPlayer.PerceivedPlayerDesires.GetDominantDesire(creature);
			if (desire < NUM_CREATURE_DESIRES)
			{
				SubstituteText(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_PERCEIVED_PLAYER_DESIRE),
				               HelpTextData::GetTextL(HELP_TEXT_CREATURE_CURRENT_DESIRE_FIRST_PERSON_01));
			}
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_HOW_WELL_I_KNOW_HIM:
		if (Creature* creature = TEMPLE_SCROLL_CREATURE)
		{
			CreatureAttitudeToCreature* attitude = creature->mind->AttitudesToCreatures.GetAtPosition(creature_index);
			float                       attention = attitude->HowMuchAttentionPaidToMe;
			uint32_t                    level = attention * TEMPLE_ROOM_LEVEL_COUNT;
			level = GJUtils::Min2(level, TEMPLE_ROOM_LEVEL_COUNT - 1U);
			SubstituteText(text,
			               HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_HOW_WELL_I_KNOW_HIM),
			               HelpTextData::GetTextL(HELP_TEXT_HOW_MUCH_01 + level));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_TOWNS:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_TOWNS),
			                  TEMPLE_SCROLL_CREATURE->mind->beliefs.GetNumBeliefsAboutType(CREATURE_BELIEF_TYPE_TOWN));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CREATURES:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CREATURES),
			                  TEMPLE_SCROLL_CREATURE->mind->AttitudesToCreatures.count);
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CITADELS:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(
				text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CITADELS),
				TEMPLE_SCROLL_CREATURE->mind->beliefs.GetNumBeliefsAboutType(CREATURE_BELIEF_TYPE_CITADEL));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FLOCKS:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FLOCKS),
			                  TEMPLE_SCROLL_CREATURE->mind->beliefs.GetNumBeliefsAboutType(CREATURE_BELIEF_TYPE_FLOCK));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FORESTS:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(
				text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FORESTS),
				TEMPLE_SCROLL_CREATURE->mind->beliefs.GetNumBeliefsAboutType(CREATURE_BELIEF_TYPE_FOREST));
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_KINDNESS:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_INNATE_KINDNESS),
			                  TEMPLE_SCROLL_CREATURE->mind->InnatePersonality.Niceness * 100.0f);
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_AGGRESSION:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_INNATE_AGGRESSION),
			                  TEMPLE_SCROLL_CREATURE->mind->InnatePersonality.Aggression * 100.0f);
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_LETHARGY:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_INNATE_LETHARGY),
			                  TEMPLE_SCROLL_CREATURE->mind->InnatePersonality.Lethargy * 100.0f);
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_FRIENDLINESS:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_INNATE_FRIENDLINESS),
			                  TEMPLE_SCROLL_CREATURE->mind->InnatePersonality.Friendliness * 100.0f);
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_COMMUNICATIVENESS:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_INNATE_COMMUNICATIVENESS),
			                  TEMPLE_SCROLL_CREATURE->mind->InnatePersonality.Communicativeness * 100.0f);
		}
		break;
	case HELP_TEXT_ROOM_PERSONALITY_INNATE_EXTROVERSION:
		if (TEMPLE_SCROLL_CREATURE != NULL)
		{
			SubstituteInteger(text, HelpTextData::GetTextL(HELP_TEXT_ROOM_PERSONALITY_INNATE_EXTROVERSION),
			                  TEMPLE_SCROLL_CREATURE->mind->InnatePersonality.Extroversion * 100.0f);
		}
		break;
	case HELP_TEXT_PLAYERTHANKS:
		SubstituteText(text, HelpTextData::GetTextL(HELP_TEXT_PLAYERTHANKS), PlayerProfile::Profile.CurrentProfile);
		break;
	default:
		if (wcslen(HelpTextData::GetTextL(help_text)) + wcslen(text) < TEMPLE_ROOM_MAX_TEXT)
		{
			wchar_t plain[2048];
			wcscpy(plain, HelpTextData::GetTextL(help_text));
			SeeIfAnyCuttingUpOfTheTextNeedsDoing(plain, text);
		}
		else
		{
			return;
		}
		break;
	}
	AddNewLine(text);
}

#undef TEMPLE_SCROLL_CREATURE

void TempleRoom::SubstituteInteger(wchar_t* text, wchar_t* source, unsigned long value)
{
#if defined(VERSION_BW1W100)
	wchar_t number[4];
#else
	wchar_t number[128];
#endif
	memset(number, 0, sizeof(number));
	wchar_t* rest = wcsstr(source, L"$I");
	if (rest == NULL)
	{
		rest = source + wcslen(source);
	}
	size_t length = wcslen(source);
	rest += 2;
	size_t restLength = wcslen(rest);
#if defined(VERSION_BW1WCI)
	wchar_t line[128];
#else
	wchar_t line[64];
#endif
	memset(line, 0, sizeof(line));
	wcsncat(line, source, length - restLength - 2);
	UNICODE_sprintf(number, L"%i", value);
	wcscat(line, number);
	wcsncat(line, rest, restLength);
	if (wcslen(text) + wcslen(line) < TEMPLE_ROOM_MAX_TEXT)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(line, text);
	}
}

void TempleRoom::SubstituteText(wchar_t* text, wchar_t* source, wchar_t* replacement)
{
	wchar_t* copy = NEW(733) wchar_t[wcslen(replacement) + 1];
	memset(copy, 0, wcslen(replacement) + 1);
	wchar_t* rest = wcsstr(source, L"$s");
	size_t   length = wcslen(source);
	rest += 2;
	size_t  restLength = wcslen(rest);
	wchar_t line[1024];
	memset(line, 0, sizeof(line));
	wcsncat(line, source, length - restLength - 2);
	UNICODE_sprintf(copy, L"%s", replacement);
	wcscat(line, copy);
	wcsncat(line, rest, restLength);
	delete copy;
	if (wcslen(text) + wcslen(line) < TEMPLE_ROOM_MAX_TEXT)
	{
		SeeIfAnyCuttingUpOfTheTextNeedsDoing(line, text);
	}
}

void TempleRoom::SeeIfAnyCuttingUpOfTheTextNeedsDoing(wchar_t* text, wchar_t* new_text)
{
	wchar_t line[1024];
	wcscpy(line, text);
	int gesture = -1;
	int key = -1;
	int length = wcslen(line);
	for (int i = 0; i < length; i++)
	{
		if (line[i] == L'$' || line[i] == L'/' || line[i] == L'\\')
		{
			if (line[i + 1] == L'g' || line[i + 1] == L'G')
			{
				line[i] = L'\0';
				i += 2;
				int start = i;
				while (i < length && !iswspace(line[i]))
				{
					i++;
				}
				wchar_t number[16];
				wcsncpy(number, line + start, i - start);
				number[i - start] = L'\0';
				gesture = _wtoi(number);
			}
			else if (line[i + 1] == L'm' || line[i + 1] == L'M')
			{
				line[i] = L'\0';
				i += 2;
				int start = i;
				while (i < length && !iswspace(line[i]))
				{
					i++;
				}
				wchar_t number[16];
				wcsncpy(number, line + start, i - start);
				number[i - start] = L'\0';
				key = _wtoi(number);
				if (key >= 0 && key < _BINDABLE_ACTION_SIZE)
				{
					wcscat(line, L"(");
					wchar_t keyText[256];
					wchar_t mouseText[256];
					keyText[0] = L'\0';
					mouseText[0] = L'\0';
					GGame::g_game->control_map->BindableActions[key].GetKeyText(keyText);
					GGame::g_game->control_map->BindableActions[key].GetMouseText(mouseText);
					if (keyText[0] != L'\0')
					{
						wcscat(line, keyText);
					}
					if (mouseText[0] != L'\0')
					{
						wchar_t* mouse = mouseText;
						while (iswspace(*mouse) && *mouse != L'\0')
						{
							mouse++;
						}
						if (*mouse == L'(')
						{
							mouse++;
						}
						if (mouse[wcslen(mouse) - 1] == L')')
						{
							mouse[wcslen(mouse) - 1] = L'\0';
						}
						if (*mouse != L'\0')
						{
							if (keyText[0] != L'\0')
							{
								wcscat(line, L" ");
							}
							wcscat(line, mouse);
						}
					}
					wcscat(line, L")");
				}
			}
			else
			{
				while (i < length && !iswspace(line[i]))
				{
					line[i] = SCRIPT_TEXT_NON_BREAKING_SPACE;
					i++;
				}
			}
		}
	}
	uint32_t width = TEMPLE_ROOM_SCROLL_TEXT_WIDTH;
	while (width >= TEMPLE_ROOM_SCROLL_TEXT_WIDTH)
	{
		width = ScrollFont->GetStringWidth(line, wcslen(line), ScrollLineHeight, TEMPLE_ROOM_SCROLL_TEXT_ASPECT);
		if (width >= TEMPLE_ROOM_SCROLL_TEXT_WIDTH)
		{
			float    ratio = (float)TEMPLE_ROOM_SCROLL_TEXT_WIDTH / width;
			uint32_t cut = wcslen(line) * ratio;
			for (uint32_t j = 0; j < wcslen(line); j++)
			{
				if ((line[j] == L' ' || line[j] == SCRIPT_TEXT_NON_BREAKING_SPACE) && (float)j / wcslen(line) < ratio)
				{
					cut = j;
				}
			}
			wcsncat(new_text, line, cut);
			AddNewLine(new_text);
			if (line[cut] == L' ' || line[cut] == SCRIPT_TEXT_NON_BREAKING_SPACE)
			{
				cut++;
			}
			wcscpy(line, line + cut);
		}
		else
		{
			wcscat(new_text, line);
			AddNewLine(new_text);
		}
	}
	if (gesture >= 0)
	{
		wchar_t marker[3];
		marker[0] = TEMPLE_ROOM_LINE_MARK_GESTURE;
		marker[1] = gesture + TEMPLE_ROOM_NUMBER_CHAR_BASE;
		marker[2] = L'\0';
		wcscat(new_text, marker);
		AddNewLine(new_text);
		AddNewLine(new_text);
	}
	if (key >= 0)
	{
		wchar_t marker[3];
		marker[0] = TEMPLE_ROOM_LINE_MARK_KEY;
		marker[1] = key + TEMPLE_ROOM_NUMBER_CHAR_BASE;
		marker[2] = L'\0';
		wcscat(new_text, marker);
		AddNewLine(new_text);
		AddNewLine(new_text);
	}
}
