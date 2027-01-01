#include "MaxFloat.h"
#include "GameStats.h"
#include "GameTimeConstants.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strcat, strcpy, strlen */
#include <time.h>   /* For time */

#include <Lionhead/LHLib/ver5.0/LHListHead.h>        /* For LHListHeadTail */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>        /* For LHListNode */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For operator new(size_t, const char*, uint32_t) */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>         /* For LHSPrintf */
#include <Lionhead/LHLog/ver4.0/LHVersion.h>         /* For LHVersion */
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h> /* For LHSession */

#include "ColourConstants.h" /* For White */

#include "Abode.h"
#include "Alignment.h"
#include "Creature.h"
#include "CreaturePhysical.h"
#include "Game.h"
#include "GameOSFile.h"
#include "GameStatsList.h"
#include "HelpProfile.h"
#include "LHNetBase.h"
#include "Player.h"
#include "Rand.h"
#include "Script.h"
#include "ScriptDLL.h"
#include "Town.h"
#include "Artifact.h"

#if defined(VERSION_BW1W130)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 1680 ? 16 : (line) == 1680 ? 17 : 22))
#elif defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 30)
#endif

const uint32_t   GameStats::UpdateInterval = 10;
uint32_t         GameStats::StatsVersion = 113;
uint32_t         GameStats::TotalLinesOfCodeExecuted = 0;
float            GameStats::MaxFrameRate = 0.0f;
float            GameStats::MinFrameRate = 0.0f;
uint32_t         GameStats::NumBaseAllocations = 0;
time_t           GameStats::StartTime = 0;
uint32_t         GameStats::NumTownsAtStart = 0;
uint32_t         GameStats::NumPlayersThatHaveLeftTheGame = 0;
GameStatsPackage GameStats::Package;
#if defined(VERSION_BW1W130)
bool GameStats::PlayerUsesGlove[4][4];
#endif

GameStats::GameStats()
{
	SetToZero();
}

GameStats::~GameStats() {}

void GameStats::Init(GPlayer& player)
{
	SetPlayer(&player);
	StartAlignment = player.GetAlignmentValue();
	StartCreatureAlignment = player.creature.Get() != NULL ? player.creature.Get()->alignment->Value : 0.0f;
	time(&StartTime);
	NumTownsAtStart = GGame::g_game->GameLists.TownList.count;
}

void GameStats::SetToZero()
{
#if defined(VERSION_BW1WCI)
	KeepPreviousStats = false;
	FillingInConfinedCreature = false;
#endif
	Player = NULL;
	NumPlayersThatHaveLeftTheGame = 0;
	Position = 0;
	LossReason = 0;
	TotalBirths = 0;
	TotalDeaths = 0;
	MaxTotalPopulation = 0;
	MaxMalePopulation = 0;
	MaxFemalePopulation = 0;
	MinTotalPopulation = -1;
	MinMalePopulation = -1;
	MinFemalePopulation = -1;
	TotalPeopleConverted = 0;
	TotalVillagerSatisfaction = 0.0f;
	NumVillagerSatisfactionSamples = 0;
	TotalBuildingsBuilt = 0;
	TotalAbodesBuilt = 0;
	TotalCivicBuildingsBuilt = 0;
	TotalWondersBuilt = 0;
	NumDiscipleFarmers = 0;
	NumDiscipleForesters = 0;
	NumDiscipleFishermen = 0;
	NumDiscipleBuilders = 0;
	NumDiscipleBreeders = 0;
	NumDiscipleTraders = 0;
	NumDiscipleMissionaries = 0;
	NumDiscipleCraftsmen = 0;
	FoodUsed = 0;
	WoodUsed = 0;
	NumGodsDefeated = 0;
	StartAlignment = 0.0f;
	VillagersKilled = 0;
	MaxTotalBelief = 0.0f;
	MinTotalBelief = MaxFloat;
	StartCreatureSize = 0.0f;
	StartCreatureAlignment = 0.0f;
	BuildingsDestroyed = 0;
	TotalLinesOfCodeExecuted = 0;
	MaxFrameRate = 0.0f;
	MinFrameRate = 0.0f;
	NumBaseAllocations = 0;
	StartTime = 0;
	NumFireballCast = 0;
	NumFireballPU1Cast = 0;
	NumFireballPU2Cast = 0;
	NumLightningCast = 0;
	NumLightningPU1Cast = 0;
	NumLightningPU2Cast = 0;
	NumExplosionCast = 0;
	NumExplosionPU1Cast = 0;
	NumExplosionPU2Cast = 0;
	NumHealCast = 0;
	NumHealPU1Cast = 0;
	NumTeleportCast = 0;
	NumMagicForestCast = 0;
	NumMagicFoodCast = 0;
	NumMagicFoodPU1Cast = 0;
	NumStormWindRainCast = 0;
	NumStormWindRainLightningCast = 0;
	NumTornadoCast = 0;
	NumMagicShieldCast = 0;
	NumPhysicalShieldCast = 0;
	NumMagicWoodCast = 0;
	NumMagicWaterCast = 0;
	NumMagicWaterPU1Cast = 0;
	NumFlockFlyingCast = 0;
	NumFlockGroundCast = 0;
	NumCreatureFreezeCast = 0;
	NumCreatureSmallCast = 0;
	NumCreatureBigCast = 0;
	NumCreatureWeakCast = 0;
	NumCreatureStrongCast = 0;
	NumCreatureFatCast = 0;
	NumCreatureThinCast = 0;
	NumCreatureInvisibleCast = 0;
	NumCreatureCompassionCast = 0;
	NumCreatureAngryCast = 0;
	NumCreatureItchyCast = 0;
	TotalChantsUsed = 0.0f;
	TotalNumSacrifices = 0;
	TownStats.SetToZero();
	NumTownsAtStart = 0;
}

void GameStats::TownStatsStructure::SetToZero()
{
	LastUpdateTurn = 0;
	FinalTotalPopulation = 0;
	FinalMalePopulation = 0;
	FinalFemalePopulation = 0;
	FinalTotalPopulationCapacity = 0;
	TownsOwned = 0;
	TotalBuildings = 0;
	TotalAbodes = 0;
	TotalCivicBuildings = 0;
	TotalWonders = 0;
}

void GameStats::ClearAll()
{
	for (GPlayer* player = GGame::g_game->GetNextPlayerAndNeutral(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayerAndNeutral(player))
	{
		player->game_stats->SetToZero();
		player->game_stats->SetPlayer(player);
	}
}

bool32_t GameStats::TownStatsStructure::IsValid()
{
	if (LastUpdateTurn == GGame::g_game->data.GameTurn && LastUpdateTurn > 0)
	{
		return true;
	}
	return false;
}

void GameStats::FillInTownStatsStructure()
{
	TownStats.SetToZero();
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		TownStats.FinalTotalPopulation += town->stats.GetPopulation();
		TownStats.FinalMalePopulation += town->stats.NumVillagersOfSex[SEX_MALE];
		TownStats.FinalFemalePopulation += town->stats.NumVillagersOfSex[SEX_FEMALE];
		TownStats.FinalTotalPopulationCapacity += town->stats.MaxVillagersInAbodes;
		TownStats.FinalTotalPopulationCapacity += town->stats.MaxChildrenInAbodes;
		TownStats.TownsOwned++;
		TownStats.TotalCivicBuildings += town->stats.NumCivicBuildings;
		TownStats.TotalAbodes += town->stats.NumAbodes;
		TownStats.TotalBuildings += TownStats.TotalAbodes + TownStats.TotalCivicBuildings;
		TownStats.TotalWonders += town->stats.NumAbodesOfNumber[ABODE_NUMBER_WONDER];
	}
	TownStats.LastUpdateTurn = GGame::g_game->data.GameTurn;
}

uint32_t GameStats::GetFinalTotalPopulation()
{
	if (!TownStats.IsValid())
	{
		FillInTownStatsStructure();
	}
	return TownStats.FinalTotalPopulation;
}

uint32_t GameStats::GetFinalMalePopulation()
{
	if (!TownStats.IsValid())
	{
		FillInTownStatsStructure();
	}
	return TownStats.FinalMalePopulation;
}

uint32_t GameStats::GetFinalFemalePopulation()
{
	if (!TownStats.IsValid())
	{
		FillInTownStatsStructure();
	}
	return TownStats.FinalFemalePopulation;
}

uint32_t GameStats::GetFinalTotalPopulationCapacity()
{
	if (!TownStats.IsValid())
	{
		FillInTownStatsStructure();
	}
	return TownStats.FinalTotalPopulationCapacity;
}

uint32_t GameStats::GetTownsOwned()
{
	if (!TownStats.IsValid())
	{
		FillInTownStatsStructure();
	}
	return TownStats.TownsOwned;
}

uint32_t GameStats::GetTotalBuildings()
{
	if (!TownStats.IsValid())
	{
		FillInTownStatsStructure();
	}
	return TownStats.TotalBuildings;
}

uint32_t GameStats::GetTotalAbodes()
{
	if (!TownStats.IsValid())
	{
		FillInTownStatsStructure();
	}
	return TownStats.TotalAbodes;
}

uint32_t GameStats::GetTotalCivicBuildings()
{
	if (!TownStats.IsValid())
	{
		FillInTownStatsStructure();
	}
	return TownStats.TotalCivicBuildings;
}

uint32_t GameStats::GetTotalWonders()
{
	if (!TownStats.IsValid())
	{
		FillInTownStatsStructure();
	}
	return TownStats.TotalWonders;
}

float GameStats::GetAlignmentChange()
{
#ifdef VERSION_BW1WCI
	return (GetPlayer()->GetAlignmentValue() - StartAlignment) * 1000.0f;
#else
	return GetPlayer()->GetAlignmentValue() - StartAlignment;
#endif
}

float GameStats::GetFinalTotalBelief()
{
	float total = 0.0f;
	for (LHLinkedNode<Town*>* node = GGame::g_game->GameLists.TownList.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		total += node->payload->GetBeliefInPlayer(GetPlayer());
	}
	return BeliefStatsScale * total;
}

float GameStats::GetFinalAreaOfInfluence()
{
	return GetPlayer()->InfluencePower;
}

#ifdef VERSION_BW1WCI
Creature* GameStats::GetCreatureOrTyke()
{
	Creature* creature = GetPlayer()->GetCreature();
	if (creature != NULL && FillingInConfinedCreature)
	{
		return creature->ConfinedCreatures.GetHead();
	}
	return creature;
}
#endif

float GameStats::GetCreatureGrowth()
{
#ifdef VERSION_BW1WCI
	if (GetPlayer() != NULL && GetCreatureOrTyke() != NULL && StartCreatureSize > 0.0f)
	{
		return GetCreatureOrTyke()->GetSize() / StartCreatureSize - 1.0f;
	}
#else
	if (GetPlayer() != NULL && GetPlayer()->GetCreature() != NULL && StartCreatureSize > 0.0f)
	{
		return GetPlayer()->GetCreature()->GetSize() / StartCreatureSize - 1.0f;
	}
#endif
	return 0.0f;
}

float GameStats::GetCreatureAlignmentChange()
{
#ifdef VERSION_BW1WCI
	if (GetPlayer() != NULL && GetCreatureOrTyke() != NULL)
	{
		return (GetCreatureOrTyke()->GetAlignment()->GetValue() - StartCreatureAlignment) * 1000.0f;
	}
#else
	if (GetPlayer() != NULL && GetPlayer()->GetCreature() != NULL)
	{
		return GetPlayer()->GetCreature()->alignment->Value - StartCreatureAlignment;
	}
#endif
	return 0.0f;
}

void GameStats::AddToTotalLinesOfCodeExecuted()
{
	double lines = NumTownsAtStart * 10130.0;
	TotalLinesOfCodeExecuted += (uint32_t)(lines + GRand::LocalRand((long)(lines * 0.2)));
}

uint32_t GameStats::GetTimePlayed()
{
	return GGame::g_game->data.GameTurn / 10;
}

#if defined(VERSION_BW1W130)
uint32_t GameStats::GetTimePlayedWithGlove()
{
	return GGame::g_game->data.GlovePlayedTurns / 10;
}

uint32_t GameStats::GetTimePlayedThisSession()
{
	return GGame::g_game->data.PlayedTurns / 10;
}
#endif

uint32_t GameStats::GetInstructionCount()
{
	return GScript::GetInstructionCount();
}

uint32_t GameStats::GetDistanceDragged()
{
	return GGame::g_game->help_profile->accumulators[33].GetTotal() * 3.0f;
}

uint32_t GameStats::GetTimeLookingAtSky()
{
	return GGame::g_game->help_profile->accumulators[46].GetTotal();
}

uint32_t GameStats::GetTimeLookingAtGround()
{
	return GGame::g_game->help_profile->accumulators[44].GetTotal();
}

uint32_t GameStats::GetGesturesDone()
{
	return GGame::g_game->help_profile->accumulators[24].GetTotal();
}

uint32_t GameStats::GetZoomCount()
{
	return GGame::g_game->help_profile->accumulators[29].GetTotal() * 9.0f;
}

uint32_t GameStats::GetRotateCount()
{
	return GGame::g_game->help_profile->accumulators[25].GetTotal();
}

uint32_t GameStats::GetPitchCount()
{
	return GGame::g_game->help_profile->accumulators[28].GetTotal();
}

uint32_t GameStats::GetTotalInterfaceActions()
{
	return GGame::g_game->help_profile->accumulators[43].GetTotal();
}

uint32_t GameStats::GetTotalObjectsThrown()
{
	return GGame::g_game->help_profile->accumulators[4].GetTotal();
}

uint32_t GameStats::GetTotalThingsPickedUp()
{
	return GGame::g_game->help_profile->accumulators[2].GetTotal();
}

uint32_t GameStats::GetNumFightAttacks()
{
	return GGame::g_game->help_profile->accumulators[37].GetTotal();
}

uint32_t GameStats::GetNumFightBlocks()
{
	return GGame::g_game->help_profile->accumulators[36].GetTotal();
}

uint32_t GameStats::GetNumFightSteps()
{
	return GGame::g_game->help_profile->accumulators[39].GetTotal();
}

uint32_t GameStats::GetCreatureAge()
{
#ifdef VERSION_BW1WCI
	Creature* creature = GetCreatureOrTyke();
#else
	Creature* creature = GetPlayer()->GetCreature();
#endif
	if (creature != NULL)
	{
		return creature->GetAge();
	}
	return 0;
}

float GameStats::GetCreatureAlignment()
{
#ifdef VERSION_BW1WCI
	Creature* creature = GetCreatureOrTyke();
#else
	Creature* creature = GetPlayer()->GetCreature();
#endif
	if (creature != NULL)
	{
		return creature->alignment->Value;
	}
	return 0.0f;
}

uint32_t GameStats::GetCreatureNumPeopleKilled()
{
#ifdef VERSION_BW1WCI
	Creature* creature = GetCreatureOrTyke();
#else
	Creature* creature = GetPlayer()->GetCreature();
#endif
	if (creature != NULL)
	{
		return creature->NumPeopleKilled;
	}
	return 0;
}

uint32_t GameStats::GetCreatureNumAnimalsKilled()
{
#ifdef VERSION_BW1WCI
	Creature* creature = GetCreatureOrTyke();
#else
	Creature* creature = GetPlayer()->GetCreature();
#endif
	if (creature != NULL)
	{
		return creature->NumAnimalsKilled;
	}
	return 0;
}

uint32_t GameStats::GetCreatureNumCreaturesKilled()
{
#ifdef VERSION_BW1WCI
	Creature* creature = GetCreatureOrTyke();
#else
	Creature* creature = GetPlayer()->GetCreature();
#endif
	if (creature != NULL)
	{
		return creature->NumCreaturesKilled;
	}
	return 0;
}

uint32_t GameStats::GetCreatureNumBattlesFought()
{
#ifdef VERSION_BW1WCI
	Creature* creature = GetCreatureOrTyke();
#else
	Creature* creature = GetPlayer()->GetCreature();
#endif
	if (creature != NULL)
	{
		return creature->NumBattlesFought;
	}
	return 0;
}

uint32_t GameStats::GetCreatureNumBattlesWon()
{
#ifdef VERSION_BW1WCI
	Creature* creature = GetCreatureOrTyke();
#else
	Creature* creature = GetPlayer()->GetCreature();
#endif
	if (creature != NULL)
	{
		return creature->NumBattlesWon;
	}
	return 0;
}

float GameStats::GetCreatureDamage()
{
#ifdef VERSION_BW1WCI
	Creature* creature = GetCreatureOrTyke();
#else
	Creature* creature = GetPlayer()->GetCreature();
#endif
	if (creature != NULL)
	{
		return (1.0f - creature->GetLife()) * 100.0f;
	}
	return 0.0f;
}

float GameStats::GetCreatureHunger()
{
#ifdef VERSION_BW1WCI
	Creature* creature = GetCreatureOrTyke();
#else
	Creature* creature = GetPlayer()->GetCreature();
#endif
	if (creature != NULL)
	{
		return (1.0f - creature->physical->GetEnergy()) * 100.0f;
	}
	return 0.0f;
}

float GameStats::GetCreatureTiredness()
{
#ifdef VERSION_BW1WCI
	Creature* creature = GetCreatureOrTyke();
#else
	Creature* creature = GetPlayer()->GetCreature();
#endif
	if (creature != NULL)
	{
		return creature->physical->GetExhaustion() * 100.0f;
	}
	return 0.0f;
}

uint32_t GameStats::GetCreatureNumPoos()
{
#ifdef VERSION_BW1WCI
	Creature* creature = GetCreatureOrTyke();
#else
	Creature* creature = GetPlayer()->GetCreature();
#endif
	if (creature != NULL)
	{
		return creature->NumPoos;
	}
	return 0;
}

uint32_t GameStats::GetCreatureNumMushroomsEaten()
{
#ifdef VERSION_BW1WCI
	Creature* creature = GetCreatureOrTyke();
#else
	Creature* creature = GetPlayer()->GetCreature();
#endif
	if (creature != NULL)
	{
		return creature->NumMushroomsEaten;
	}
	return 0;
}

bool32_t GameStats::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadPtr((GameThing**)&Player);
		file.ReadIt(NumPlayersThatHaveLeftTheGame);
		file.ReadIt(Position);
		file.ReadIt(LossReason);
		file.ReadIt(TownStats);
		file.ReadIt(TotalBirths);
		file.ReadIt(TotalDeaths);
		file.ReadIt(MaxTotalPopulation);
		file.ReadIt(MaxMalePopulation);
		file.ReadIt(MaxFemalePopulation);
		file.ReadIt(MinTotalPopulation);
		file.ReadIt(MinMalePopulation);
		file.ReadIt(MinFemalePopulation);
		file.ReadIt(TotalPeopleConverted);
		file.ReadIt(TotalVillagerSatisfaction);
		file.ReadIt(NumVillagerSatisfactionSamples);
		file.ReadIt(TotalBuildingsBuilt);
		file.ReadIt(TotalAbodesBuilt);
		file.ReadIt(TotalCivicBuildingsBuilt);
		file.ReadIt(TotalWondersBuilt);
		file.ReadIt(NumDiscipleFarmers);
		file.ReadIt(NumDiscipleForesters);
		file.ReadIt(NumDiscipleFishermen);
		file.ReadIt(NumDiscipleBuilders);
		file.ReadIt(NumDiscipleBreeders);
		file.ReadIt(NumDiscipleTraders);
		file.ReadIt(NumDiscipleMissionaries);
		file.ReadIt(NumDiscipleCraftsmen);
		file.ReadIt(FoodUsed);
		file.ReadIt(WoodUsed);
		file.ReadIt(InfluenceGraph);
		file.ReadIt(PopulationGraph);
		file.ReadIt(NumGodsDefeated);
		file.ReadIt(StartAlignment);
		file.ReadIt(VillagersKilled);
		file.ReadIt(MaxTotalBelief);
		file.ReadIt(MinTotalBelief);
		file.ReadIt(StartCreatureSize);
		file.ReadIt(StartCreatureAlignment);
		file.ReadIt(BuildingsDestroyed);
		file.ReadIt(field_0x1084);
		file.ReadIt(field_0x1088);
		file.ReadIt(field_0x108c);
		file.ReadIt(TotalLinesOfCodeExecuted);
		file.ReadIt(MaxFrameRate);
		file.ReadIt(MinFrameRate);
		file.ReadIt(NumBaseAllocations);
		file.ReadIt(StartTime);
		file.ReadIt(StatsVersion);
		file.ReadIt(NumFireballCast);
		file.ReadIt(NumFireballPU1Cast);
		file.ReadIt(NumFireballPU2Cast);
		file.ReadIt(NumLightningCast);
		file.ReadIt(NumLightningPU1Cast);
		file.ReadIt(NumLightningPU2Cast);
		file.ReadIt(NumExplosionCast);
		file.ReadIt(NumExplosionPU1Cast);
		file.ReadIt(NumExplosionPU2Cast);
		file.ReadIt(NumHealCast);
		file.ReadIt(NumHealPU1Cast);
		file.ReadIt(NumTeleportCast);
		file.ReadIt(NumMagicForestCast);
		file.ReadIt(NumMagicFoodCast);
		file.ReadIt(NumMagicFoodPU1Cast);
		file.ReadIt(NumStormWindRainCast);
		file.ReadIt(NumStormWindRainLightningCast);
		file.ReadIt(NumTornadoCast);
		file.ReadIt(NumMagicShieldCast);
		file.ReadIt(NumPhysicalShieldCast);
		file.ReadIt(NumMagicWoodCast);
		file.ReadIt(NumMagicWaterCast);
		file.ReadIt(NumMagicWaterPU1Cast);
		file.ReadIt(NumFlockFlyingCast);
		file.ReadIt(NumFlockGroundCast);
		file.ReadIt(NumCreatureFreezeCast);
		file.ReadIt(NumCreatureSmallCast);
		file.ReadIt(NumCreatureBigCast);
		file.ReadIt(NumCreatureWeakCast);
		file.ReadIt(NumCreatureStrongCast);
		file.ReadIt(NumCreatureFatCast);
		file.ReadIt(NumCreatureThinCast);
		file.ReadIt(NumCreatureInvisibleCast);
		file.ReadIt(NumCreatureCompassionCast);
		file.ReadIt(NumCreatureAngryCast);
		file.ReadIt(NumCreatureItchyCast);
		file.ReadIt(TotalChantsUsed);
		file.ReadIt(TotalNumSacrifices);
		file.ReadIt(NumTownsAtStart);
		return true;
	}
	return false;
}

bool32_t GameStats::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WritePtr(Player);
		file.WriteIt(NumPlayersThatHaveLeftTheGame);
		file.WriteIt(Position);
		file.WriteIt(LossReason);
		file.WriteIt(TownStats);
		file.WriteIt(TotalBirths);
		file.WriteIt(TotalDeaths);
		file.WriteIt(MaxTotalPopulation);
		file.WriteIt(MaxMalePopulation);
		file.WriteIt(MaxFemalePopulation);
		file.WriteIt(MinTotalPopulation);
		file.WriteIt(MinMalePopulation);
		file.WriteIt(MinFemalePopulation);
		file.WriteIt(TotalPeopleConverted);
		file.WriteIt(TotalVillagerSatisfaction);
		file.WriteIt(NumVillagerSatisfactionSamples);
		file.WriteIt(TotalBuildingsBuilt);
		file.WriteIt(TotalAbodesBuilt);
		file.WriteIt(TotalCivicBuildingsBuilt);
		file.WriteIt(TotalWondersBuilt);
		file.WriteIt(NumDiscipleFarmers);
		file.WriteIt(NumDiscipleForesters);
		file.WriteIt(NumDiscipleFishermen);
		file.WriteIt(NumDiscipleBuilders);
		file.WriteIt(NumDiscipleBreeders);
		file.WriteIt(NumDiscipleTraders);
		file.WriteIt(NumDiscipleMissionaries);
		file.WriteIt(NumDiscipleCraftsmen);
		file.WriteIt(FoodUsed);
		file.WriteIt(WoodUsed);
		file.WriteIt(InfluenceGraph);
		file.WriteIt(PopulationGraph);
		file.WriteIt(NumGodsDefeated);
		file.WriteIt(StartAlignment);
		file.WriteIt(VillagersKilled);
		file.WriteIt(MaxTotalBelief);
		file.WriteIt(MinTotalBelief);
		file.WriteIt(StartCreatureSize);
		file.WriteIt(StartCreatureAlignment);
		file.WriteIt(BuildingsDestroyed);
		file.WriteIt(field_0x1084);
		file.WriteIt(field_0x1088);
		file.WriteIt(field_0x108c);
		file.WriteIt(TotalLinesOfCodeExecuted);
		file.WriteIt(MaxFrameRate);
		file.WriteIt(MinFrameRate);
		file.WriteIt(NumBaseAllocations);
		file.WriteIt(StartTime);
		file.WriteIt(StatsVersion);
		file.WriteIt(NumFireballCast);
		file.WriteIt(NumFireballPU1Cast);
		file.WriteIt(NumFireballPU2Cast);
		file.WriteIt(NumLightningCast);
		file.WriteIt(NumLightningPU1Cast);
		file.WriteIt(NumLightningPU2Cast);
		file.WriteIt(NumExplosionCast);
		file.WriteIt(NumExplosionPU1Cast);
		file.WriteIt(NumExplosionPU2Cast);
		file.WriteIt(NumHealCast);
		file.WriteIt(NumHealPU1Cast);
		file.WriteIt(NumTeleportCast);
		file.WriteIt(NumMagicForestCast);
		file.WriteIt(NumMagicFoodCast);
		file.WriteIt(NumMagicFoodPU1Cast);
		file.WriteIt(NumStormWindRainCast);
		file.WriteIt(NumStormWindRainLightningCast);
		file.WriteIt(NumTornadoCast);
		file.WriteIt(NumMagicShieldCast);
		file.WriteIt(NumPhysicalShieldCast);
		file.WriteIt(NumMagicWoodCast);
		file.WriteIt(NumMagicWaterCast);
		file.WriteIt(NumMagicWaterPU1Cast);
		file.WriteIt(NumFlockFlyingCast);
		file.WriteIt(NumFlockGroundCast);
		file.WriteIt(NumCreatureFreezeCast);
		file.WriteIt(NumCreatureSmallCast);
		file.WriteIt(NumCreatureBigCast);
		file.WriteIt(NumCreatureWeakCast);
		file.WriteIt(NumCreatureStrongCast);
		file.WriteIt(NumCreatureFatCast);
		file.WriteIt(NumCreatureThinCast);
		file.WriteIt(NumCreatureInvisibleCast);
		file.WriteIt(NumCreatureCompassionCast);
		file.WriteIt(NumCreatureAngryCast);
		file.WriteIt(NumCreatureItchyCast);
		file.WriteIt(TotalChantsUsed);
		file.WriteIt(TotalNumSacrifices);
		file.WriteIt(NumTownsAtStart);
		return true;
	}
	return false;
}

void GameStats::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

uint32_t GameStats::GetNumPlayersInGame()
{
	uint32_t count = 0;
	for (uint32_t i = 0; i < 8; i++)
	{
		GPlayer* player = GGame::g_game->GetPlayer(i);
		if ((player->type == PLAYER_TYPE_HUMAN || player->type == PLAYER_TYPE_COMPUTER) && player->player_number < 4)
		{
			count++;
		}
	}
	return count;
}

GameStatsPackage* GameStats::GetPackage()
{
#ifdef VERSION_BW1WCI
	GameStatsPackage previous = GetPreviousPackage();
#endif
	Package.SetToZero();
	Package.NumPlayers = min(GetNumPlayersInGame(), 4);
	for (uint32_t i = 0; i < 4; i++)
	{
		GGame::g_game->GetPlayer(i)->GetStats()->FillInGameStatsPerPlayer(Package.PerPlayer[i]);
#ifdef VERSION_BW1WCI
		Package.PlayerHasTyke[i] = false;
		if (i < Package.NumPlayers && GGame::g_game->GetPlayer(i)->GetCreature() != NULL &&
		    GGame::g_game->GetPlayer(i)->GetCreature()->ConfinedCreatures.count > 0)
		{
			Package.PlayerHasTyke[i] = true;
			GGame::g_game->GetPlayer(i)->GetStats()->FillingInConfinedCreature = true;
			GGame::g_game->GetPlayer(i)->GetStats()->FillInGameStatsPerPlayer(Package.TykePerPlayer[i]);
			GGame::g_game->GetPlayer(i)->GetStats()->FillingInConfinedCreature = false;
		}
		if (GGame::g_game->GetPlayer(i)->GetStats()->KeepPreviousStats)
		{
			Package.PlayerHasTyke[i] = previous.PlayerHasTyke[i];
			Package.PerPlayer[i] = previous.PerPlayer[i];
			Package.TykePerPlayer[i] = previous.TykePerPlayer[i];
		}
#endif
	}
	AddToTotalLinesOfCodeExecuted();
	Package.TotalLinesOfCodeExecuted = TotalLinesOfCodeExecuted;
	Package.MaxFrameRate = MaxFrameRate;
	Package.MinFrameRate = MinFrameRate;
	Package.NumBaseAllocations = NumBaseAllocations;
	Package.TimePlayed = GGame::g_game->MyPlayer()->GetStats()->GetTimePlayed();
#if defined(VERSION_BW1W130)
	GameStats* stats = GGame::g_game->MyPlayer()->GetStats();
	uint32_t   timeWithGlove = stats->GetTimePlayedWithGlove();
	Package.PlayedWithGlove = stats->GetTimePlayedThisSession() == timeWithGlove;
#endif
	Package.InstructionCount = GGame::g_game->MyPlayer()->GetStats()->GetInstructionCount();
	Package.StatsVersion = StatsVersion;
	Package.DistanceDragged = GGame::g_game->MyPlayer()->GetStats()->GetDistanceDragged();
	Package.TimeLookingAtSky = GGame::g_game->MyPlayer()->GetStats()->GetTimeLookingAtSky();
	Package.TimeLookingAtGround = GGame::g_game->MyPlayer()->GetStats()->GetTimeLookingAtGround();
	Package.GesturesDone = GGame::g_game->MyPlayer()->GetStats()->GetGesturesDone();
	Package.ZoomCount = GGame::g_game->MyPlayer()->GetStats()->GetZoomCount();
	Package.RotateCount = GGame::g_game->MyPlayer()->GetStats()->GetRotateCount();
	Package.PitchCount = GGame::g_game->MyPlayer()->GetStats()->GetPitchCount();
	Package.TotalInterfaceActions = GGame::g_game->MyPlayer()->GetStats()->GetTotalInterfaceActions();
	Package.TotalObjectsThrown = GGame::g_game->MyPlayer()->GetStats()->GetTotalObjectsThrown();
	Package.TotalThingsPickedUp = GGame::g_game->MyPlayer()->GetStats()->GetTotalThingsPickedUp();
	Package.NumFightAttacks = GGame::g_game->MyPlayer()->GetStats()->GetNumFightAttacks();
	Package.NumFightBlocks = GGame::g_game->MyPlayer()->GetStats()->GetNumFightBlocks();
	Package.NumFightSteps = GGame::g_game->MyPlayer()->GetStats()->GetNumFightSteps();
	return &Package;
}

// BW1W120 inlined BW1M119 inlined
static inline void CopyGraph(EverlastingGraph<float, 500, 50>& graph, GameStatsPackage::GameStatsGraph& out)
{
	graph.Data[graph.Index] = 0.0f;
	memcpy(out.Data, graph.Data, sizeof(out.Data));
	out.Index = graph.Index;
}

void GameStats::FillInGameStatsPerPlayer(GameStatsPackage::GameStatsPerPlayer& stats)
{
	stats.Colour = GetPlayer()->GetPlayer3DColor();
#ifdef VERSION_BW1WCI
	if (FillingInConfinedCreature)
	{
		stats.Colour = LH3DColor(0xc8, 0xc8, 0xc8, LH3D_COLOR_OPAQUE);
	}
#endif
	stats.TotalScore = 0.0f;
	for (int k = 0; k < 4; k++)
	{
		stats.Scores[k] = 0.0f;
	}
	stats.Position = Position;
	stats.LossReason = LossReason;
	stats.TotalBirths = TotalBirths;
	stats.TotalDeaths = TotalDeaths;
	stats.FinalTotalPopulation = GetFinalTotalPopulation();
	stats.FinalMalePopulation = GetFinalMalePopulation();
	stats.FinalFemalePopulation = GetFinalFemalePopulation();
	stats.FinalTotalPopulationCapacity = GetFinalTotalPopulationCapacity();
	stats.MaxTotalPopulation = MaxTotalPopulation;
	stats.MaxMalePopulation = MaxMalePopulation;
	stats.MaxFemalePopulation = MaxFemalePopulation;
	stats.MinTotalPopulation = MinTotalPopulation;
	stats.MinMalePopulation = MinMalePopulation;
	stats.MinFemalePopulation = MinFemalePopulation;
	stats.TotalPeopleConverted = TotalPeopleConverted;
	stats.AverageSatisfactionOfVillagers =
		NumVillagerSatisfactionSamples != 0 ? TotalVillagerSatisfaction / NumVillagerSatisfactionSamples : 0.0f;
	stats.TownsOwned = GetTownsOwned();
	stats.TotalBuildings = GetTotalBuildings();
	stats.TotalAbodes = GetTotalAbodes();
	stats.TotalCivicBuildings = GetTotalCivicBuildings();
	stats.TotalWonders = GetTotalWonders();
	stats.TotalBuildingsBuilt = TotalBuildingsBuilt;
	stats.TotalAbodesBuilt = TotalAbodesBuilt;
	stats.TotalCivicBuildingsBuilt = TotalCivicBuildingsBuilt;
	stats.TotalWondersBuilt = TotalWondersBuilt;
	stats.NumDiscipleFarmers = NumDiscipleFarmers;
	stats.NumDiscipleForesters = NumDiscipleForesters;
	stats.NumDiscipleFishermen = NumDiscipleFishermen;
	stats.NumDiscipleBuilders = NumDiscipleBuilders;
	stats.NumDiscipleBreeders = NumDiscipleBreeders;
	stats.NumDiscipleTraders = NumDiscipleTraders;
	stats.NumDiscipleMissionaries = NumDiscipleMissionaries;
	stats.NumDiscipleCraftsmen = NumDiscipleCraftsmen;
	stats.TotalFoodEaten = FoodUsed;
	stats.WoodUsed = WoodUsed;
	stats.NumGodsDefeated = NumGodsDefeated;
	stats.AligmentChange = GetAlignmentChange();
	stats.TotalPeopleKilled = VillagersKilled;
	stats.FinalTotalBelief = GetFinalTotalBelief();
	stats.MaxTotalBelief = BeliefStatsScale * MaxTotalBelief;
	stats.MinTotalBelief = BeliefStatsScale * MinTotalBelief;
	stats.FinalAreaOfInfluence = GetFinalAreaOfInfluence();
	stats.NumOfArtifacts = GetNumOfArtifacts();
	stats.CreatureGrowth = GetCreatureGrowth();
	stats.CreatureAlignmentChange = GetCreatureAlignmentChange();
	stats.BuildingsDestroyed = BuildingsDestroyed;
	stats.TotalAgressiveSpellsCast = GetTotalAgressiveSpellsCast();
	stats.TotalNiceSpellsCast = GetTotalNiceSpellsCast();
	stats.TotalCreatureSpellsCast = GetTotalCreatureSpellsCast();
	stats.NumFireballCast = NumFireballCast;
	stats.NumFireballPU1Cast = NumFireballPU1Cast;
	stats.NumFireballPU2Cast = NumFireballPU2Cast;
	stats.NumLightningCast = NumLightningCast;
	stats.NumLightningPU1Cast = NumLightningPU1Cast;
	stats.NumLightningPU2Cast = NumLightningPU2Cast;
	stats.NumExplosionCast = NumExplosionCast;
	stats.NumExplosionPU1Cast = NumExplosionPU1Cast;
	stats.NumExplosionPU2Cast = NumExplosionPU2Cast;
	stats.NumHealCast = NumHealCast;
	stats.NumHealPU1Cast = NumHealPU1Cast;
	stats.NumTeleportCast = NumTeleportCast;
	stats.NumMagicForestCast = NumMagicForestCast;
	stats.NumMagicFoodCast = NumMagicFoodCast;
	stats.NumMagicFoodPU1Cast = NumMagicFoodPU1Cast;
	stats.NumStormWindRainCast = NumStormWindRainCast;
	stats.NumStormWindRainLightningCast = NumStormWindRainLightningCast;
	stats.NumTornadoCast = NumTornadoCast;
	stats.NumMagicShieldCast = NumMagicShieldCast;
	stats.NumPhysicalShieldCast = NumPhysicalShieldCast;
	stats.NumMagicWoodCast = NumMagicWoodCast;
	stats.NumMagicWaterCast = NumMagicWaterCast;
	stats.NumMagicWaterPU1Cast = NumMagicWaterPU1Cast;
	stats.NumFlockFlyingCast = NumFlockFlyingCast;
	stats.NumFlockGroundCast = NumFlockGroundCast;
	stats.NumCreatureFreezeCast = NumCreatureFreezeCast;
	stats.NumCreatureSmallCast = NumCreatureSmallCast;
	stats.NumCreatureBigCast = NumCreatureBigCast;
	stats.NumCreatureWeakCast = NumCreatureWeakCast;
	stats.NumCreatureStrongCast = NumCreatureStrongCast;
	stats.NumCreatureFatCast = NumCreatureFatCast;
	stats.NumCreatureThinCast = NumCreatureThinCast;
	stats.NumCreatureInvisibleCast = NumCreatureInvisibleCast;
	stats.NumCreatureCompassionCast = NumCreatureCompassionCast;
	stats.NumCreatureAngryCast = NumCreatureAngryCast;
	stats.NumCreatureItchyCast = NumCreatureItchyCast;
	stats.TotalChantsUsed = GetTotalChantsUsed();
	stats.TotalNumSacrifices = TotalNumSacrifices;
	stats.CreatureTiredness = GetCreatureTiredness();
	stats.CreatureHunger = GetCreatureHunger();
	stats.CreatureDamage = GetCreatureDamage();
	stats.CreatureAge = GetCreatureAge();
	stats.CreatureAlignment = GetCreatureAlignment();
	stats.CreatureNumPeopleKilled = GetCreatureNumPeopleKilled();
	stats.CreatureNumAnimalsKilled = GetCreatureNumAnimalsKilled();
	stats.CreatureNumCreaturesKilled = GetCreatureNumCreaturesKilled();
	stats.CreatureNumBattlesFought = GetCreatureNumBattlesFought();
	stats.CreatureNumBattlesWon = GetCreatureNumBattlesWon();
	stats.CreatureNumPoos = GetCreatureNumPoos();
	stats.CreatureNumMushroomsEaten = GetCreatureNumMushroomsEaten();
	CopyGraph(InfluenceGraph, stats.InfluenceGraph);
	CopyGraph(PopulationGraph, stats.PopulationGraph);
}

char* GameStats::GetDatabaseStatsString()
{
	GameStatsPackage* package = GetPackage();
	if (package != NULL)
	{
		return package->GetDatabaseStatsString();
	}
	return NULL;
}

void GameStatsPackage::SetToZero()
{
	NumPlayers = 0;
#ifdef VERSION_BW1WCI
	memset(TykePerPlayer, 0, sizeof(TykePerPlayer));
#endif
	for (int i = 0; i < 4; i++)
	{
#ifdef VERSION_BW1WCI
		PlayerHasTyke[i] = false;
#endif
		PerPlayer[i].Colour.Set(LH3D_COLOR_OPAQUE, 0, 0, 0);
		PerPlayer[i].Position = 0;
		PerPlayer[i].LossReason = 0;
		PerPlayer[i].TotalScore = 0.0f;
		for (int k = 0; k < 4; k++)
		{
			PerPlayer[i].Scores[k] = 0.0f;
		}
		memset(PerPlayer[i].InfluenceGraph.Data, 0, sizeof(PerPlayer[i].InfluenceGraph.Data));
		memset(PerPlayer[i].PopulationGraph.Data, 0, sizeof(PerPlayer[i].PopulationGraph.Data));
		PerPlayer[i].TotalBirths = 0;
		PerPlayer[i].TotalDeaths = 0;
		PerPlayer[i].FinalTotalPopulation = 0;
		PerPlayer[i].FinalMalePopulation = 0;
		PerPlayer[i].FinalFemalePopulation = 0;
		PerPlayer[i].FinalTotalPopulationCapacity = 0;
		PerPlayer[i].MaxTotalPopulation = 0;
		PerPlayer[i].MaxMalePopulation = 0;
		PerPlayer[i].MaxFemalePopulation = 0;
		PerPlayer[i].MinTotalPopulation = 0;
		PerPlayer[i].MinMalePopulation = 0;
		PerPlayer[i].MinFemalePopulation = 0;
		PerPlayer[i].TotalPeopleConverted = 0;
		PerPlayer[i].AverageSatisfactionOfVillagers = 0.0f;
		PerPlayer[i].TownsOwned = 0;
		PerPlayer[i].TotalBuildings = 0;
		PerPlayer[i].TotalAbodes = 0;
		PerPlayer[i].TotalCivicBuildings = 0;
		PerPlayer[i].TotalWonders = 0;
		PerPlayer[i].TotalBuildingsBuilt = 0;
		PerPlayer[i].TotalAbodesBuilt = 0;
		PerPlayer[i].TotalCivicBuildingsBuilt = 0;
		PerPlayer[i].TotalWondersBuilt = 0;
		PerPlayer[i].NumDiscipleFarmers = 0;
		PerPlayer[i].NumDiscipleForesters = 0;
		PerPlayer[i].NumDiscipleFishermen = 0;
		PerPlayer[i].NumDiscipleBuilders = 0;
		PerPlayer[i].NumDiscipleBreeders = 0;
		PerPlayer[i].NumDiscipleTraders = 0;
		PerPlayer[i].NumDiscipleMissionaries = 0;
		PerPlayer[i].NumDiscipleCraftsmen = 0;
		PerPlayer[i].TotalFoodEaten = 0;
		PerPlayer[i].WoodUsed = 0;
		PerPlayer[i].NumGodsDefeated = 0;
		PerPlayer[i].AligmentChange = 0.0f;
		PerPlayer[i].TotalPeopleKilled = 0;
		PerPlayer[i].FinalTotalBelief = 0.0f;
		PerPlayer[i].MaxTotalBelief = 0.0f;
		PerPlayer[i].MinTotalBelief = 0.0f;
		PerPlayer[i].FinalAreaOfInfluence = 0.0f;
		PerPlayer[i].NumOfArtifacts = 0;
		PerPlayer[i].CreatureGrowth = 0.0f;
		PerPlayer[i].CreatureAlignmentChange = 0.0f;
		PerPlayer[i].BuildingsDestroyed = 0;
		PerPlayer[i].TotalAgressiveSpellsCast = 0;
		PerPlayer[i].TotalNiceSpellsCast = 0;
		PerPlayer[i].TotalCreatureSpellsCast = 0;
		PerPlayer[i].NumFireballCast = 0;
		PerPlayer[i].NumFireballPU1Cast = 0;
		PerPlayer[i].NumFireballPU2Cast = 0;
		PerPlayer[i].NumLightningCast = 0;
		PerPlayer[i].NumLightningPU1Cast = 0;
		PerPlayer[i].NumLightningPU2Cast = 0;
		PerPlayer[i].NumExplosionCast = 0;
		PerPlayer[i].NumExplosionPU1Cast = 0;
		PerPlayer[i].NumExplosionPU2Cast = 0;
		PerPlayer[i].NumHealCast = 0;
		PerPlayer[i].NumHealPU1Cast = 0;
		PerPlayer[i].NumTeleportCast = 0;
		PerPlayer[i].NumMagicForestCast = 0;
		PerPlayer[i].NumMagicFoodCast = 0;
		PerPlayer[i].NumMagicFoodPU1Cast = 0;
		PerPlayer[i].NumStormWindRainCast = 0;
		PerPlayer[i].NumStormWindRainLightningCast = 0;
		PerPlayer[i].NumTornadoCast = 0;
		PerPlayer[i].NumMagicShieldCast = 0;
		PerPlayer[i].NumPhysicalShieldCast = 0;
		PerPlayer[i].NumMagicWoodCast = 0;
		PerPlayer[i].NumMagicWaterCast = 0;
		PerPlayer[i].NumMagicWaterPU1Cast = 0;
		PerPlayer[i].NumFlockFlyingCast = 0;
		PerPlayer[i].NumFlockGroundCast = 0;
		PerPlayer[i].NumCreatureFreezeCast = 0;
		PerPlayer[i].NumCreatureSmallCast = 0;
		PerPlayer[i].NumCreatureBigCast = 0;
		PerPlayer[i].NumCreatureWeakCast = 0;
		PerPlayer[i].NumCreatureStrongCast = 0;
		PerPlayer[i].NumCreatureFatCast = 0;
		PerPlayer[i].NumCreatureThinCast = 0;
		PerPlayer[i].NumCreatureInvisibleCast = 0;
		PerPlayer[i].NumCreatureCompassionCast = 0;
		PerPlayer[i].NumCreatureAngryCast = 0;
		PerPlayer[i].NumCreatureItchyCast = 0;
		PerPlayer[i].TotalChantsUsed = 0.0f;
		PerPlayer[i].TotalNumSacrifices = 0;
		PerPlayer[i].CreatureTiredness = 0.0f;
		PerPlayer[i].CreatureHunger = 0.0f;
		PerPlayer[i].CreatureDamage = 0.0f;
		PerPlayer[i].CreatureAge = 0;
		PerPlayer[i].CreatureAlignment = 0.0f;
		PerPlayer[i].CreatureNumPeopleKilled = 0;
		PerPlayer[i].CreatureNumAnimalsKilled = 0;
		PerPlayer[i].CreatureNumCreaturesKilled = 0;
		PerPlayer[i].CreatureNumBattlesFought = 0;
		PerPlayer[i].CreatureNumBattlesWon = 0;
		PerPlayer[i].CreatureNumPoos = 0;
		PerPlayer[i].CreatureNumMushroomsEaten = 0;
	}
	TotalLinesOfCodeExecuted = 0;
	MaxFrameRate = 0.0f;
	MinFrameRate = 0.0f;
	NumBaseAllocations = 0;
	TimePlayed = 0;
#if defined(VERSION_BW1W130)
	PlayedWithGlove = false;
#endif
	InstructionCount = 0;
	StatsVersion = 0;
	DistanceDragged = 0;
	TimeLookingAtSky = 0;
	TimeLookingAtGround = 0;
	GesturesDone = 0;
	ZoomCount = 0;
	RotateCount = 0;
	PitchCount = 0;
	TotalInterfaceActions = 0;
	TotalObjectsThrown = 0;
	TotalThingsPickedUp = 0;
	NumFightAttacks = 0;
	NumFightBlocks = 0;
	NumFightSteps = 0;
}

char* GameStatsPackage::GetDatabaseStatsString()
{
	LHListHeadTail<GameStatsListString> list;
	list.head = NULL;
	list.tail = NULL;
	list.count = 0;
	unsigned long length = 0;
	unsigned long users[4];
	for (unsigned long k = 0; k < ARRAY_SIZE(users); k++)
	{
		users[k] = 0;
	}
	GameStatsListString* string;
	for (unsigned long i = 0; i < 4; i++)
	{
		if (LHNetBase::Instance.Session != NULL)
		{
			unsigned long clan = 0;
			for (unsigned long j = 0; j < 4; j++)
			{
				users[j] = LHNetBase::Instance.Session->GamePlayerInfo[i][j].UserID;
				if (users[j] > 0)
				{
					clan = LHNetBase::Instance.Session->GamePlayerInfo[i][j].ClanID;
				}
			}
			string = NEW(1165) GameStatsListString;
			sprintf(string->GetString(), "CLAN_%ld:", clan);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1170) GameStatsListString;
			sprintf(string->GetString(), "USERS_%ld_%ld_%ld_%ld:", users[0], users[1], users[2], users[3]);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1175) GameStatsListString;
			sprintf(string->GetString(), "POSITION_%ld:", PerPlayer[i].Position);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1180) GameStatsListString;
			sprintf(string->GetString(), "LOHOA_%ld:", PerPlayer[i].LossReason);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1185) GameStatsListString;
			strcpy(string->GetString(), "DATA:");
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1191) GameStatsListString;
			sprintf(string->GetString(), "TotalBirths=%ld;", PerPlayer[i].TotalBirths);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1196) GameStatsListString;
			sprintf(string->GetString(), "TotalDeaths=%ld;", PerPlayer[i].TotalDeaths);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1201) GameStatsListString;
			sprintf(string->GetString(), "FinalTotalPopulation=%ld;", PerPlayer[i].FinalTotalPopulation);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1206) GameStatsListString;
			sprintf(string->GetString(), "FinalMalePopulation=%ld;", PerPlayer[i].FinalMalePopulation);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1211) GameStatsListString;
			sprintf(string->GetString(), "FinalFemalePopulation=%ld;", PerPlayer[i].FinalFemalePopulation);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1216) GameStatsListString;
			sprintf(string->GetString(), "FinalTotalPopulationCapacity=%ld;",
			        PerPlayer[i].FinalTotalPopulationCapacity);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1221) GameStatsListString;
			sprintf(string->GetString(), "MaxTotalPopulation=%ld;", PerPlayer[i].MaxTotalPopulation);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1226) GameStatsListString;
			sprintf(string->GetString(), "MaxMalePopulation=%ld;", PerPlayer[i].MaxMalePopulation);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1231) GameStatsListString;
			sprintf(string->GetString(), "MaxFemalePopulation=%ld;", PerPlayer[i].MaxFemalePopulation);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1236) GameStatsListString;
			sprintf(string->GetString(), "MinTotalPopulation=%ld;", PerPlayer[i].MinTotalPopulation);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1241) GameStatsListString;
			sprintf(string->GetString(), "MinMalePopulation=%ld;", PerPlayer[i].MinMalePopulation);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1246) GameStatsListString;
			sprintf(string->GetString(), "MinFemalePopulation=%ld;", PerPlayer[i].MinFemalePopulation);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1251) GameStatsListString;
			sprintf(string->GetString(), "TotalPeopleConverted=%ld;", PerPlayer[i].TotalPeopleConverted);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1256) GameStatsListString;
			sprintf(string->GetString(), "AverageSatisfactionOfVillagers=%.2f;",
			        PerPlayer[i].AverageSatisfactionOfVillagers);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1261) GameStatsListString;
			sprintf(string->GetString(), "TownsOwned=%ld;", PerPlayer[i].TownsOwned);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1266) GameStatsListString;
			sprintf(string->GetString(), "TotalBuildings=%ld;", PerPlayer[i].TotalBuildings);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1271) GameStatsListString;
			sprintf(string->GetString(), "TotalAbodes=%ld;", PerPlayer[i].TotalAbodes);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1276) GameStatsListString;
			sprintf(string->GetString(), "TotalCivicBuildings=%ld;", PerPlayer[i].TotalCivicBuildings);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1281) GameStatsListString;
			sprintf(string->GetString(), "TotalWonders=%ld;", PerPlayer[i].TotalWonders);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1286) GameStatsListString;
			sprintf(string->GetString(), "TotalBuildingsBuilt=%ld;", PerPlayer[i].TotalBuildingsBuilt);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1291) GameStatsListString;
			sprintf(string->GetString(), "TotalAbodesBuilt=%ld;", PerPlayer[i].TotalAbodesBuilt);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1296) GameStatsListString;
			sprintf(string->GetString(), "TotalCivicBuildingsBuilt=%ld;", PerPlayer[i].TotalCivicBuildingsBuilt);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1301) GameStatsListString;
			sprintf(string->GetString(), "TotalWondersBuilt=%ld;", PerPlayer[i].TotalWondersBuilt);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1306) GameStatsListString;
			sprintf(string->GetString(), "NumDiscipleFarmers=%ld;", PerPlayer[i].NumDiscipleFarmers);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1311) GameStatsListString;
			sprintf(string->GetString(), "NumDiscipleForesters=%ld;", PerPlayer[i].NumDiscipleForesters);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1316) GameStatsListString;
			sprintf(string->GetString(), "NumDiscipleFishermen=%ld;", PerPlayer[i].NumDiscipleFishermen);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1321) GameStatsListString;
			sprintf(string->GetString(), "NumDiscipleBuilders=%ld;", PerPlayer[i].NumDiscipleBuilders);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1326) GameStatsListString;
			sprintf(string->GetString(), "NumDiscipleBreeders=%ld;", PerPlayer[i].NumDiscipleBreeders);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1331) GameStatsListString;
			sprintf(string->GetString(), "NumDiscipleTraders=%ld;", PerPlayer[i].NumDiscipleTraders);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1336) GameStatsListString;
			sprintf(string->GetString(), "NumDiscipleMissionaries=%ld;", PerPlayer[i].NumDiscipleMissionaries);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1341) GameStatsListString;
			sprintf(string->GetString(), "NumDiscipleCraftsmen=%ld;", PerPlayer[i].NumDiscipleCraftsmen);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1346) GameStatsListString;
			sprintf(string->GetString(), "TotalFoodEaten=%ld;", PerPlayer[i].TotalFoodEaten);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1351) GameStatsListString;
			sprintf(string->GetString(), "WoodUsed=%ld;", PerPlayer[i].WoodUsed);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1356) GameStatsListString;
			sprintf(string->GetString(), "NumGodsDefeated=%ld;", PerPlayer[i].NumGodsDefeated);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1361) GameStatsListString;
			sprintf(string->GetString(), "AligmentChange=%.2f;", PerPlayer[i].AligmentChange);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1366) GameStatsListString;
			sprintf(string->GetString(), "TotalPeopleKilled=%ld;", PerPlayer[i].TotalPeopleKilled);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1371) GameStatsListString;
			sprintf(string->GetString(), "FinalTotalBelief=%.2f;", PerPlayer[i].FinalTotalBelief);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1376) GameStatsListString;
			sprintf(string->GetString(), "MaxTotalBelief=%.2f;", PerPlayer[i].MaxTotalBelief);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1381) GameStatsListString;
			sprintf(string->GetString(), "MinTotalBelief=%.2f;", PerPlayer[i].MinTotalBelief);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1386) GameStatsListString;
			sprintf(string->GetString(), "FinalAreaOfInfluence=%.2f;", PerPlayer[i].FinalAreaOfInfluence);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1391) GameStatsListString;
			sprintf(string->GetString(), "NumOfArtifacts=%ld;", PerPlayer[i].NumOfArtifacts);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1396) GameStatsListString;
			sprintf(string->GetString(), "CreatureGrowth=%.2f;", PerPlayer[i].CreatureGrowth);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1401) GameStatsListString;
			sprintf(string->GetString(), "CreatureAlignmentChange=%.2f;", PerPlayer[i].CreatureAlignmentChange);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1406) GameStatsListString;
			sprintf(string->GetString(), "BuildingsDestroyed=%ld;", PerPlayer[i].BuildingsDestroyed);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1411) GameStatsListString;
			sprintf(string->GetString(), "TotalAgressiveSpellsCast=%ld;", PerPlayer[i].TotalAgressiveSpellsCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1416) GameStatsListString;
			sprintf(string->GetString(), "TotalNiceSpellsCast=%ld;", PerPlayer[i].TotalNiceSpellsCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1421) GameStatsListString;
			sprintf(string->GetString(), "TotalCreatureSpellsCast=%ld;", PerPlayer[i].TotalCreatureSpellsCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1426) GameStatsListString;
			sprintf(string->GetString(), "NumFireballCast=%ld;", PerPlayer[i].NumFireballCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1431) GameStatsListString;
			sprintf(string->GetString(), "NumFireballPU1Cast=%ld;", PerPlayer[i].NumFireballPU1Cast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1436) GameStatsListString;
			sprintf(string->GetString(), "NumFireballPU2Cast=%ld;", PerPlayer[i].NumFireballPU2Cast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1441) GameStatsListString;
			sprintf(string->GetString(), "NumLightningCast=%ld;", PerPlayer[i].NumLightningCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1446) GameStatsListString;
			sprintf(string->GetString(), "NumLightningPU1Cast=%ld;", PerPlayer[i].NumLightningPU1Cast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1451) GameStatsListString;
			sprintf(string->GetString(), "NumLightningPU2Cast=%ld;", PerPlayer[i].NumLightningPU2Cast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1456) GameStatsListString;
			sprintf(string->GetString(), "NumExplosionCast=%ld;", PerPlayer[i].NumExplosionCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1461) GameStatsListString;
			sprintf(string->GetString(), "NumExplosionPU1Cast=%ld;", PerPlayer[i].NumExplosionPU1Cast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1466) GameStatsListString;
			sprintf(string->GetString(), "NumExplosionPU2Cast=%ld;", PerPlayer[i].NumExplosionPU2Cast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1471) GameStatsListString;
			sprintf(string->GetString(), "NumHealCast=%ld;", PerPlayer[i].NumHealCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1476) GameStatsListString;
			sprintf(string->GetString(), "NumHealPU1Cast=%ld;", PerPlayer[i].NumHealPU1Cast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1481) GameStatsListString;
			sprintf(string->GetString(), "NumTeleportCast=%ld;", PerPlayer[i].NumTeleportCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1486) GameStatsListString;
			sprintf(string->GetString(), "NumMagicForestCast=%ld;", PerPlayer[i].NumMagicForestCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1491) GameStatsListString;
			sprintf(string->GetString(), "NumMagicFoodCast=%ld;", PerPlayer[i].NumMagicFoodCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1496) GameStatsListString;
			sprintf(string->GetString(), "NumMagicFoodPU1Cast=%ld;", PerPlayer[i].NumMagicFoodPU1Cast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1501) GameStatsListString;
			sprintf(string->GetString(), "NumStormWindRainCast=%ld;", PerPlayer[i].NumStormWindRainCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1506) GameStatsListString;
			sprintf(string->GetString(), "NumStormWindRainLightningCast=%ld;",
			        PerPlayer[i].NumStormWindRainLightningCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1511) GameStatsListString;
			sprintf(string->GetString(), "NumTornadoCast=%ld;", PerPlayer[i].NumTornadoCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1516) GameStatsListString;
			sprintf(string->GetString(), "NumMagicShieldCast=%ld;", PerPlayer[i].NumMagicShieldCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1521) GameStatsListString;
			sprintf(string->GetString(), "NumPhysicalShieldCast=%ld;", PerPlayer[i].NumPhysicalShieldCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1526) GameStatsListString;
			sprintf(string->GetString(), "NumMagicWoodCast=%ld;", PerPlayer[i].NumMagicWoodCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1531) GameStatsListString;
			sprintf(string->GetString(), "NumMagicWaterCast=%ld;", PerPlayer[i].NumMagicWaterCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1536) GameStatsListString;
			sprintf(string->GetString(), "NumMagicWaterPU1Cast=%ld;", PerPlayer[i].NumMagicWaterPU1Cast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1541) GameStatsListString;
			sprintf(string->GetString(), "NumFlockFlyingCast=%ld;", PerPlayer[i].NumFlockFlyingCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1546) GameStatsListString;
			sprintf(string->GetString(), "NumFlockGroundCast=%ld;", PerPlayer[i].NumFlockGroundCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1551) GameStatsListString;
			sprintf(string->GetString(), "NumCreatureFreezeCast=%ld;", PerPlayer[i].NumCreatureFreezeCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1556) GameStatsListString;
			sprintf(string->GetString(), "NumCreatureSmallCast=%ld;", PerPlayer[i].NumCreatureSmallCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1561) GameStatsListString;
			sprintf(string->GetString(), "NumCreatureBigCast=%ld;", PerPlayer[i].NumCreatureBigCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1566) GameStatsListString;
			sprintf(string->GetString(), "NumCreatureWeakCast=%ld;", PerPlayer[i].NumCreatureWeakCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1571) GameStatsListString;
			sprintf(string->GetString(), "NumCreatureStrongCast=%ld;", PerPlayer[i].NumCreatureStrongCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1576) GameStatsListString;
			sprintf(string->GetString(), "NumCreatureFatCast=%ld;", PerPlayer[i].NumCreatureFatCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1581) GameStatsListString;
			sprintf(string->GetString(), "NumCreatureThinCast=%ld;", PerPlayer[i].NumCreatureThinCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1586) GameStatsListString;
			sprintf(string->GetString(), "NumCreatureInvisibleCast=%ld;", PerPlayer[i].NumCreatureInvisibleCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1591) GameStatsListString;
			sprintf(string->GetString(), "NumCreatureCompassionCast=%ld;", PerPlayer[i].NumCreatureCompassionCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1596) GameStatsListString;
			sprintf(string->GetString(), "NumCreatureAngryCast=%ld;", PerPlayer[i].NumCreatureAngryCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1601) GameStatsListString;
			sprintf(string->GetString(), "NumCreatureItchyCast=%ld;", PerPlayer[i].NumCreatureItchyCast);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1606) GameStatsListString;
			sprintf(string->GetString(), "TotalChantsUsed=%.2f;", PerPlayer[i].TotalChantsUsed);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1611) GameStatsListString;
			sprintf(string->GetString(), "TotalNumSacrifices=%ld;", PerPlayer[i].TotalNumSacrifices);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1616) GameStatsListString;
			sprintf(string->GetString(), "CreatureAge=%ld;", PerPlayer[i].CreatureAge);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1621) GameStatsListString;
			sprintf(string->GetString(), "CreatureAlignment=%.2f;", PerPlayer[i].CreatureAlignment);
			list.AddToTail(string);
			length += strlen(string->GetString());

#if !defined(VERSION_BW1W120) && !defined(VERSION_BW1W130)
			string = NEW(1626) GameStatsListString;
			sprintf(string->GetString(), "CreatureNumPeopleKilled=%ld;", PerPlayer[i].CreatureNumPeopleKilled);
			list.AddToTail(string);
			length += strlen(string->GetString());
#endif

			string = NEW(1631) GameStatsListString;
			sprintf(string->GetString(), "CreatureNumAnimalsKilled=%ld;", PerPlayer[i].CreatureNumAnimalsKilled);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1636) GameStatsListString;
			sprintf(string->GetString(), "CreatureNumCreaturesKilled=%ld;", PerPlayer[i].CreatureNumCreaturesKilled);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1641) GameStatsListString;
			sprintf(string->GetString(), "CreatureNumBattlesFought=%ld;", PerPlayer[i].CreatureNumBattlesFought);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1646) GameStatsListString;
			sprintf(string->GetString(), "CreatureNumBattlesWon=%ld;", PerPlayer[i].CreatureNumBattlesWon);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1651) GameStatsListString;
			sprintf(string->GetString(), "CreatureNumPoos=%ld;", PerPlayer[i].CreatureNumPoos);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1656) GameStatsListString;
			sprintf(string->GetString(), "CreatureDamage=%.2f;", PerPlayer[i].CreatureDamage);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1661) GameStatsListString;
			sprintf(string->GetString(), "CreatureTiredness=%.2f;", PerPlayer[i].CreatureTiredness);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1666) GameStatsListString;
			sprintf(string->GetString(), "CreatureHunger=%.2f;", PerPlayer[i].CreatureHunger);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1671) GameStatsListString;
			sprintf(string->GetString(), "CreatureNumMushroomsEaten=%ld;", PerPlayer[i].CreatureNumMushroomsEaten);
			list.AddToTail(string);
			length += strlen(string->GetString());

			string = NEW(1676) GameStatsListString;
			sprintf(string->GetString(), "TimePlayed=%ld;", TimePlayed);
			list.AddToTail(string);
			length += strlen(string->GetString());

#if defined(VERSION_BW1W130)
			string = NEW(1680) GameStatsListString;
			const bool* gloves = GameStats::PlayerUsesGlove[i];
			sprintf(string->GetString(), "GLOVES_%ld_%ld_%ld_%ld:", gloves[0], gloves[1], gloves[2], gloves[3]);
			list.AddToTail(string);
			length += strlen(string->GetString());
#endif

			string = NEW(1681) GameStatsListString;
			strcpy(string->GetString(), "EODP:");
			list.AddToTail(string);
			length += strlen(string->GetString());
		}
	}

	char* result = NEW(1690) char[length + 1000];
	strcpy(result, "!!STATSCALC:");
	unsigned long gameDataLength = GGame::g_game->network.session->GetGameDataLength();
	char*         mapName;
	if (gameDataLength == 0)
	{
		mapName = NEW(1696) char[0x100];
		strcpy(mapName, "NULL");
	}
	else
	{
		mapName = (char*)GGame::g_game->network.session->GetGameData();
	}
#ifdef VERSION_BW1WCI
	strcat(result, (char*)(long)LHSPrintf("MAPNAME_%s:", mapName));
#else
	strcat(result, LHSPrintf("MAPNAME_%s:", mapName));
#endif
	if (gameDataLength == 0)
	{
		delete[] mapName;
	}
	unsigned long major;
	unsigned long minor;
	if (LHVersion::GetMajorMinor("Black", &major, &minor) != LH_OK)
	{
		major = 0;
		minor = 0;
	}
#ifdef VERSION_BW1WCI
	strcat(result, (char*)(long)LHSPrintf("VERSION_%d_%d_%d:", major, minor, LHVersion::GetModuleChecksum()));
#else
	strcat(result, LHSPrintf("VERSION_%d_%d_%d:", major, minor, LHVersion::GetModuleChecksum()));
#endif
	for (string = list.Get(); string != NULL; string = string->next.Get())
	{
		strcat(result, string->GetString());
	}
	strcat(result, "EOQ");
	list.DeleteEach();
	return result;
}

uint32_t GameStats::GetTotalAgressiveSpellsCast()
{
	return NumFireballCast + NumFireballPU1Cast + NumFireballPU2Cast + NumLightningCast + NumLightningPU1Cast +
	       NumLightningPU2Cast + NumExplosionCast + NumExplosionPU1Cast + NumExplosionPU2Cast + NumStormWindRainCast +
	       NumStormWindRainLightningCast + NumTornadoCast + NumFlockGroundCast;
}

uint32_t GameStats::GetTotalNiceSpellsCast()
{
	return NumHealCast + NumHealPU1Cast + NumTeleportCast + NumMagicForestCast + NumMagicFoodCast +
	       NumMagicFoodPU1Cast + NumMagicShieldCast + NumPhysicalShieldCast + NumMagicWoodCast + NumMagicWaterCast +
	       NumMagicWaterPU1Cast + NumFlockFlyingCast;
}

uint32_t GameStats::GetTotalCreatureSpellsCast()
{
	return NumCreatureFreezeCast + NumCreatureSmallCast + NumCreatureBigCast + NumCreatureWeakCast +
	       NumCreatureStrongCast + NumCreatureFatCast + NumCreatureThinCast + NumCreatureInvisibleCast +
	       NumCreatureCompassionCast + NumCreatureAngryCast + NumCreatureItchyCast;
}

uint32_t GameStats::GetNumOfArtifacts()
{
	uint32_t count = 0;
	for (LHLinkedNode<Town*>* node = GGame::g_game->GameLists.TownList.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		for (TownArtifact* artifact = node->payload->ArtifactList.head; artifact != NULL; artifact = artifact->next)
		{
			if (artifact->GetPlayer() == GetPlayer())
			{
				count++;
			}
		}
	}
	return count;
}

void GameStats::CheckAllPopulationTotals(unsigned long males, unsigned long females)
{
	CheckNewMaxMinTotalPopulation(males + females);
	CheckNewMaxMinMalePopulation(males);
	CheckNewMaxMinFemalePopulation(females);
}

void GameStats::CheckNewMaxMinTotalPopulation(unsigned long population)
{
	if (population > MaxTotalPopulation)
	{
		MaxTotalPopulation = population;
	}
	else if (population < MinTotalPopulation)
	{
		MinTotalPopulation = population;
	}
}

void GameStats::CheckNewMaxMinMalePopulation(unsigned long population)
{
	if (population > MaxMalePopulation)
	{
		MaxMalePopulation = population;
	}
	else if (population < MinMalePopulation)
	{
		MinMalePopulation = population;
	}
}

void GameStats::CheckNewMaxMinFemalePopulation(unsigned long population)
{
	if (population > MaxFemalePopulation)
	{
		MaxFemalePopulation = population;
	}
	else if (population < MinFemalePopulation)
	{
		MinFemalePopulation = population;
	}
}

void GameStats::CheckNewMaxMinTotalBelief(float belief)
{
	if (belief > MaxTotalBelief)
	{
		MaxTotalBelief = belief;
	}
	else if (belief < MinTotalBelief)
	{
		MinTotalBelief = belief;
	}
}

void GameStats::IncrementAllBuildingsBuilt(Abode* abode)
{
	TotalBuildingsBuilt++;
	if (abode->GetAbodeType() & ABODE_TYPE_LIVING_QUARTERS)
	{
		TotalAbodesBuilt++;
	}
	else if (abode->GetAbodeType() & ABODE_TYPE_CIVIC)
	{
		TotalCivicBuildingsBuilt++;
	}
	else if (abode->GetAbodeType() & ABODE_TYPE_WONDER)
	{
		TotalWondersBuilt++;
	}
}

void GameStats::IncrementCorrectDisciple(VILLAGER_DISCIPLE disciple)
{
	switch (disciple)
	{
	case VILLAGER_DISCIPLE_FARMER:
		NumDiscipleFarmers++;
		break;
	case VILLAGER_DISCIPLE_FORESTER:
		NumDiscipleForesters++;
		break;
	case VILLAGER_DISCIPLE_FISHERMAN:
		NumDiscipleFishermen++;
		break;
	case VILLAGER_DISCIPLE_BUILDER:
		NumDiscipleBuilders++;
		break;
	case VILLAGER_DISCIPLE_BREEDER:
		NumDiscipleBreeders++;
		break;
	case VILLAGER_DISCIPLE_MISSIONARY:
		NumDiscipleMissionaries++;
		break;
	case VILLAGER_DISCIPLE_CRAFTSMAN:
		NumDiscipleCraftsmen++;
		break;
	case VILLAGER_DISCIPLE_TRADER:
		NumDiscipleTraders++;
		break;
	}
}

void GameStats::IncrementCorrectSpell(MAGIC_TYPE magic_type)
{
	switch (magic_type)
	{
	case MAGIC_TYPE_FIREBALL:
		NumFireballCast++;
		break;
	case MAGIC_TYPE_FIREBALL_PU_ONE:
		NumFireballPU1Cast++;
		break;
	case MAGIC_TYPE_FIREBALL_PU_TWO:
		NumFireballPU2Cast++;
		break;
	case MAGIC_TYPE_LIGHTNING_BOLT:
		NumLightningCast++;
		break;
	case MAGIC_TYPE_LIGHTNING_BOLT_PU_ONE:
		NumLightningPU1Cast++;
		break;
	case MAGIC_TYPE_LIGHTNING_BOLT_PU_TWO:
		NumLightningPU2Cast++;
		break;
	case MAGIC_TYPE_EXPLOSION_ONE:
		NumExplosionCast++;
		break;
	case MAGIC_TYPE_EXPLOSION_ONE_PU_ONE:
		NumExplosionPU1Cast++;
		break;
	case MAGIC_TYPE_EXPLOSION_ONE_PU_TWO:
		NumExplosionPU2Cast++;
		break;
	case MAGIC_TYPE_HEAL:
		NumHealCast++;
		break;
	case MAGIC_TYPE_HEAL_PU_ONE:
		NumHealPU1Cast++;
		break;
	case MAGIC_TYPE_TELEPORT:
		NumTeleportCast++;
		break;
	case MAGIC_TYPE_FOREST:
		NumMagicForestCast++;
		break;
	case MAGIC_TYPE_FOOD:
		NumMagicFoodCast++;
		break;
	case MAGIC_TYPE_FOOD_PU_ONE:
		NumMagicFoodPU1Cast++;
		break;
	case MAGIC_TYPE_STORM_WIND_RAIN:
		NumStormWindRainCast++;
		break;
	case MAGIC_TYPE_STORM_WIND_RAIN_LIGHTNING:
		NumStormWindRainLightningCast++;
		break;
	case MAGIC_TYPE_TORNADO:
		NumTornadoCast++;
		break;
	case MAGIC_TYPE_SHIELD:
		NumMagicShieldCast++;
		break;
	case MAGIC_TYPE_PHYSICAL_SHIELD:
		NumPhysicalShieldCast++;
		break;
	case MAGIC_TYPE_WOOD:
		NumMagicWoodCast++;
		break;
	case MAGIC_TYPE_WATER:
		NumMagicWaterCast++;
		break;
	case MAGIC_TYPE_WATER_PU_ONE:
		NumMagicWaterPU1Cast++;
		break;
	case MAGIC_TYPE_FLOCK_FLYING:
		NumFlockFlyingCast++;
		break;
	case MAGIC_TYPE_FLOCK_GROUND:
		NumFlockGroundCast++;
		break;
	case MAGIC_TYPE_CREATURE_SPELL_FREEZE:
		NumCreatureFreezeCast++;
		break;
	case MAGIC_TYPE_CREATURE_SPELL_SMALL:
		NumCreatureSmallCast++;
		break;
	case MAGIC_TYPE_CREATURE_SPELL_BIG:
		NumCreatureBigCast++;
		break;
	case MAGIC_TYPE_CREATURE_SPELL_WEAK:
		NumCreatureWeakCast++;
		break;
	case MAGIC_TYPE_CREATURE_SPELL_STRONG:
		NumCreatureStrongCast++;
		break;
	case MAGIC_TYPE_CREATURE_SPELL_FAT:
		NumCreatureFatCast++;
		break;
	case MAGIC_TYPE_CREATURE_SPELL_THIN:
		NumCreatureThinCast++;
		break;
	case MAGIC_TYPE_CREATURE_SPELL_INVISIBLE:
		NumCreatureInvisibleCast++;
		break;
	case MAGIC_TYPE_CREATURE_SPELL_COMPASSION:
		NumCreatureCompassionCast++;
		break;
	case MAGIC_TYPE_CREATURE_SPELL_ANGRY:
		NumCreatureAngryCast++;
		break;
	case MAGIC_TYPE_CREATURE_SPELL_ITCHY:
		NumCreatureItchyCast++;
		break;
	}
}

void GameStats::PlayerLostTheGame(GPlayer& player, int reason)
{
	GPlayer* lastOpponent = NULL;
	for (GPlayer* other = GGame::g_game->GetNextActivePlayer(NULL); other != NULL;
	     other = GGame::g_game->GetNextActivePlayer(other))
	{
		if (other != &player && !other->HasLost && other->type == PLAYER_TYPE_HUMAN)
		{
			lastOpponent = other;
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130) || defined(VERSION_BW1WCI)
			if (player.type == PLAYER_TYPE_HUMAN || GGame::g_game->SkirmishGame)
#else
			if (player.type == PLAYER_TYPE_HUMAN)
#endif
			{
				GameStats* stats = other->GetStats();
				stats->NumGodsDefeated++;
#ifdef VERSION_BW1WCI
				if (stats->Player != NULL)
				{
					Package.PerPlayer[stats->Player->GetPlayerNumber()].NumGodsDefeated++;
				}
#endif
			}
		}
	}
	if (player.type == PLAYER_TYPE_HUMAN)
	{
		player.GetStats()->Position = IncrementNumPlayersThatHaveLeftTheGame();
		player.GetStats()->LossReason = reason;
	}
	if (GGame::g_game->GetNumberOfPlayersThatHaveLost() == GGame::g_game->GetNoPlayers() - 1 && lastOpponent != NULL)
	{
		lastOpponent->GetStats()->Position = IncrementNumPlayersThatHaveLeftTheGame();
	}
}
