#include <math.h>    /* For atan2f */
#include <stdio.h>   /* For fprintf, sprintf */
#include <stdlib.h>  /* For qsort */
#include <string.h>  /* For _stricmp, strlen */
#include <windows.h> /* For max, min */

#include "MapCoordsMeters.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "GameTimeConstants.h"
#include "TimerConstants.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>

#include "AlignmentHistory.h"
#include "Camera.h"
#include "Creature3D.h"
#include "DesireFunctions.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "GameStats.h"
#include "Global.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "Player.h"
#include "PrayerSiteInfo.h"
#include "Setup.h"
#include "SoundGuidance.h"
#include "StoragePit.h"
#include "Town.h"
#include "TownDesire.h"
#include "TownDesireFlags.h"
#include "TownDesireInfo.h"
#include "TownInfo.h"
#include "TribeInfo.h"
#include "Villager.h"
#include "VillagerInfo.h"

GTownDesireInfo GTownDesireInfo::InfoList[TOWN_DESIRE_INFO_LAST];

GBaseInfo* GTownDesireInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = TOWN_DESIRE_INFO_LAST;
	return InfoList;
}

DesireFunctions DesireFunctions::Infos[TOWN_DESIRE_INFO_LAST] = {
	DesireFunctions("Food", &Town::CalculateDesireForFood, NULL, NULL, &Villager::CheckSatisfyFoodDesire,
                    &Town::FoodGetDesireVillagerModification, false, true), //
	DesireFunctions("Wood", &Town::CalculateDesireForWood, NULL, NULL, &Villager::CheckSatisfyWoodDesire,
                    &Town::WoodGetDesireVillagerModification, false, true), //
	DesireFunctions("Playtime", &Town::CalculateDesireForPlaytime, NULL, NULL, &Villager::CheckSatisfyPlaytimeDesire,
                    &Town::DefaultGetDesireVillagerModification, true, false), //
	DesireFunctions("Protection", &Town::CalculateDesireForProtection, NULL, NULL, NULL,
                    &Town::DefaultGetDesireVillagerModification, true, false), //
	DesireFunctions("Mercy", &Town::CalculateDesireForMercy, NULL, NULL, NULL,
                    &Town::DefaultGetDesireVillagerModification, true, false), //
	DesireFunctions("Abodes", &Town::CalculateDesireForAbodes, &Town::CalculateActualNumberOfAbodes,
                    &Town::CalculateDesiredNumberOfAbodes, &Villager::CheckSatisfyAbodesDesire,
                    &Town::DefaultGetDesireVillagerModification, false, false), //
	DesireFunctions("Civic_Buildings", &Town::CalculateDesireForCivicBuildings,
                    &Town::CalculateActualNumberOfCivicBuildings, &Town::CalculateDesiredNumberOfCivicBuildings,
                    &Villager::CheckSatisfyCivicBuildings, &Town::DefaultGetDesireVillagerModification, false,
                    false), //
	DesireFunctions("Supply_Worship", &Town::CalculateDesireForSupplyWorship,
                    &Town::CalculateActualAmountForSupplyWorship, &Town::CalculateDesiredAmountForSupplyWorship,
                    &Villager::CheckSatisfySuppyWorship, &Town::DefaultGetDesireVillagerModification, false, false), //
	DesireFunctions("For_Children", &Town::CalculateDesireForChildren, NULL, NULL, NULL,
                    &Town::DefaultGetDesireVillagerModification, false, true), //
	DesireFunctions("To_Build", &Town::CalculateDesireToBuild, NULL, NULL, &Villager::CheckSatisfyToBuild,
                    &Town::BuildGetDesireVillagerModification, false, true), //
	DesireFunctions("For_Rain", &Town::CalculateDesireForRain, NULL, NULL, NULL,
                    &Town::DefaultGetDesireVillagerModification, false, false), //
	DesireFunctions("For_Sun", &Town::CalculateDesireForSun, NULL, NULL, NULL,
                    &Town::DefaultGetDesireVillagerModification, false, false), //
	DesireFunctions("Repair_Town", &Town::CalculateDesireToRepair, NULL, NULL, &Villager::CheckSatisfyToRepair,
                    &Town::DefaultGetDesireVillagerModification, false, true), //
	DesireFunctions("Suppy_Workshop", &Town::CalculateDesireToSupplyWorkshop, NULL, NULL,
                    &Villager::CheckSatisfySupplyWorkshop, &Town::DefaultGetDesireVillagerModification, false,
                    false), //
	DesireFunctions("For_Wonder", &Town::CalculateDesireForWonder, NULL, NULL, NULL,
                    &Town::DefaultGetDesireVillagerModification, false, false), //
	DesireFunctions("Relaxation", &Town::CalculateDesireForRelaxation, NULL, NULL, &Villager::CheckSatisfyRelaxation,
                    &Town::DefaultGetDesireVillagerModification, true, false), //
	DesireFunctions("Sleep", &Town::CalculateDesireForSleep, NULL, NULL, &Villager::CheckSatisfySleep,
                    &Town::DefaultGetDesireVillagerModification, true, false), //
};

TownDesire::TownDesire()
{
	SetToZero();
}

TownDesire::~TownDesire() {}

void TownDesire::Init(Town* town)
{
	this->town = town;
}

void TownDesire::SetToZero()
{
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		DesireFunctionMaximum[i] = 0.0f;
		DesireFunctionMinimum[i] = 0.0f;
		Desire[i] = 0.0f;
		DesireCheat[i] = 0.0f;
		DesireBoost[i] = 0.0f;
		AlignmentChangeCount[i] = 0;
	}
}

void TownDesire::LogDesiresForNetworkDebug()
{
	if (GGlobal::Global.debug.LogTownDesire)
	{
		if (GGlobal::Global.debug.LogTownDesire)
		{
			fprintf(GGame::g_game->TownDesireLogFile,
			        LHSPrintf("DESIRES: on game turn %d\n", GGame::g_game->data.GetGameTurn()));
		}
		if (GGlobal::Global.debug.LogTownDesire)
		{
			fprintf(GGame::g_game->TownDesireLogFile, "DesireCheat: ");
		}
		for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
		{
			if (GGlobal::Global.debug.LogTownDesire)
			{
				fprintf(GGame::g_game->TownDesireLogFile, LHSPrintf("%x ", getint(DesireCheat[i])));
			}
		}
		if (GGlobal::Global.debug.LogTownDesire)
		{
			fprintf(GGame::g_game->TownDesireLogFile, "\nDesireBoost: ");
		}

		for (i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
		{
			if (GGlobal::Global.debug.LogTownDesire)
			{
				fprintf(GGame::g_game->TownDesireLogFile, LHSPrintf("%x ", getint(DesireBoost[i])));
			}
		}
		if (GGlobal::Global.debug.LogTownDesire)
		{
			fprintf(GGame::g_game->TownDesireLogFile, "\nDesire: ");
		}

		for (i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
		{
			if (GGlobal::Global.debug.LogTownDesire)
			{
				fprintf(GGame::g_game->TownDesireLogFile, LHSPrintf("%x ", getint(Desire[i])));
			}
		}
		if (GGlobal::Global.debug.LogTownDesire)
		{
			fprintf(GGame::g_game->TownDesireLogFile, "\nRawDesire: ");
		}

		for (i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
		{
			if (GGlobal::Global.debug.LogTownDesire)
			{
				fprintf(GGame::g_game->TownDesireLogFile, LHSPrintf("%x ", getint(RawDesire[i])));
			}
		}
		if (GGlobal::Global.debug.LogTownDesire)
		{
			fprintf(GGame::g_game->TownDesireLogFile, "\nVillagerStateAmount: ");
		}

		for (i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
		{
			if (GGlobal::Global.debug.LogTownDesire)
			{
				fprintf(GGame::g_game->TownDesireLogFile, LHSPrintf("%x ", getint(VillagerStateAmount[i])));
			}
		}
		if (GGlobal::Global.debug.LogTownDesire)
		{
			fprintf(GGame::g_game->TownDesireLogFile, "\nVillagerStateCount: ");
		}

		for (i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
		{
			if (GGlobal::Global.debug.LogTownDesire)
			{
				fprintf(GGame::g_game->TownDesireLogFile, LHSPrintf("%x ", getint(VillagerStateCount[i])));
			}
		}
		if (GGlobal::Global.debug.LogTownDesire)
		{
			fprintf(GGame::g_game->TownDesireLogFile, "\n");
		}
	}
}

void TownDesire::Process()
{
	const uint32_t villagersOutsideWorship =
		town->GetPopulation() - town->NumVillagersOnWayToWorshipSite - town->WorshipCount;
	OverallDesire = static_cast<float>(villagersOutsideWorship);
	for (unsigned long i = 0; i < TOWN_DESIRE_INFO_LAST; ++i)
	{
		ProcessDesire(i);
	}
	SortDesires();
	SortRawDesires();
	LogDesiresForNetworkDebug();

	const uint32_t satisfactionSampleInterval = 50;
	if (GGame::g_game->data.GetGameTurn() % satisfactionSampleInterval != 0 || town == NULL)
	{
		return;
	}

	Town*    currentTown = town;
	GPlayer* player = currentTown->GetPlayer();
	if (player == NULL)
	{
		return;
	}

	const float housingNeed =
		max(RawDesire[TOWN_DESIRE_INFO_FOR_ABODES] + DesireBoost[TOWN_DESIRE_INFO_FOR_ABODES] +
	            DesireCheat[TOWN_DESIRE_INFO_FOR_ABODES],
	        RawDesire[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] + DesireBoost[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] +
	            DesireCheat[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING]);
	const float dangerNeed =
		max(RawDesire[TOWN_DESIRE_INFO_FOR_MERCY] + DesireBoost[TOWN_DESIRE_INFO_FOR_MERCY] +
	            DesireCheat[TOWN_DESIRE_INFO_FOR_MERCY],
	        RawDesire[TOWN_DESIRE_INFO_FOR_PROTECTION] + DesireBoost[TOWN_DESIRE_INFO_FOR_PROTECTION] +
	            DesireCheat[TOWN_DESIRE_INFO_FOR_PROTECTION]);
	const float foodNeed = RawDesire[TOWN_DESIRE_INFO_FOR_FOOD] + DesireBoost[TOWN_DESIRE_INFO_FOR_FOOD] +
	                       DesireCheat[TOWN_DESIRE_INFO_FOR_FOOD];
	const float foodNeedWeight = 2.0f;
	const float dissatisfaction =
		(foodNeed * foodNeedWeight + RawDesire[TOWN_DESIRE_INFO_FOR_WOOD] + DesireBoost[TOWN_DESIRE_INFO_FOR_WOOD] +
	     DesireCheat[TOWN_DESIRE_INFO_FOR_WOOD] + housingNeed + dangerNeed) /
		currentTown->GetInfo()->VillagerDissatisfactionDivisor;
	GameStats* stats = player->GetStats();
	++stats->NumVillagerSatisfactionSamples;
	stats->TotalVillagerSatisfaction += 1.0f - dissatisfaction;
	const bool exceedsGuidanceThreshold = dissatisfaction > currentTown->GetInfo()->VillagerUnhappyGuidanceThreshold;
	if (!exceedsGuidanceThreshold)
	{
		return;
	}

	GInterfaceStatus* status = GGame::g_game->MyInterfaceStatus();
	if (player->IsMemberOfThisPlayer(status))
	{
		const float guidanceStrengthOffset = 0.6f;
		status->guidance->HelpSpritesVillagerUnhappy(*town, dissatisfaction - guidanceStrengthOffset);
	}
}

void TownDesire::ProcessDesire(unsigned long desire)
{
	if (VillagerStateAmount[desire] < 0.0f)
	{
		VillagerStateAmount[desire] = 0.0f;
	}
	PreviousVillagerStateAmount[desire] = VillagerStateAmount[desire];
	PreviousVillagerStateCount[desire] = VillagerStateCount[desire];

	DesireFunctions* functions = GetInfo(desire)->GetDesireFunctions();
	if (functions->CalculateActualAmount != NULL)
	{
		Town&          receiver = *town;
		const uint32_t actualAmount = (receiver.*functions->CalculateActualAmount)();
		DesireFunctionMinimum[desire] = static_cast<float>(actualAmount);
	}
	if (functions->CalculateDesiredAmount != NULL)
	{
		Town&          receiver = *town;
		const uint32_t desiredAmount = (receiver.*functions->CalculateDesiredAmount)();
		DesireFunctionMaximum[desire] = static_cast<float>(desiredAmount);
	}
	const float calculatedDesire = CallDesireFunction(desire);
	Desire[desire] = calculatedDesire;
	const int previousChecksum = static_cast<int>(Town::CheckSum);
	const int updatedChecksum = static_cast<int>(previousChecksum + calculatedDesire);
	Town::CheckSum = static_cast<uint32_t>(updatedChecksum);
}

float TownDesire::CallDesireFunction(uint32_t desire)
{
	static_cast<void>(GetInfo(desire));
	DesireFunctions* functions = GetInfo(desire)->GetDesireFunctions();
	if (functions->CalculateDesire != NULL)
	{
		Town&           receiver = *town;
		const float     baseDesire = (receiver.*functions->CalculateDesire)();
		const ptrdiff_t tribeIndex = town->GetTribe() - GTribeInfo::GetInfo();
		float           rawDesire = GetInfo(desire)->TribeMultiplier[tribeIndex];
		rawDesire *= baseDesire;
		RawDesire[desire] = rawDesire;
		float adjustedDesire = rawDesire * GetDesireVillagerModification(static_cast<TOWN_DESIRE_INFO>(desire));
		CLAMP(adjustedDesire, -1.0f, 1.0f);
		return adjustedDesire;
	}
	return 0.0f;
}

TOWN_DESIRE_INFO TownDesire::GetMostDesired() const
{
	TOWN_DESIRE_INFO mostDesired = TOWN_DESIRE_INFO_NONE;
	float            best = 0.0f;
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		if (Desire[i] > best)
		{
			best = Desire[i];
			mostDesired = (TOWN_DESIRE_INFO)i;
		}
	}
	return mostDesired;
}

#ifndef VERSION_BW1W100
TOWN_DESIRE_INFO TownDesire::GetMostSignificantDesire(float minimum)
{
	if (sorts[0].Desire >= minimum)
	{
		return sorts2[0].Type;
	}
	return TOWN_DESIRE_INFO_NONE;
}
#endif

TOWN_DESIRE_INFO TownDesire::GetMostSignificantRawDesire(float minimum)
{
	if (sorts2[0].Desire >= minimum)
	{
		return sorts2[0].Type;
	}
	return TOWN_DESIRE_INFO_NONE;
}

#ifndef VERSION_BW1W100
void TownDesire::ShowDebugText(char* text)
{
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		TOWN_DESIRE_INFO type = sorts[i].Type;
		sprintf(text, "%s: Desire=%f, Amount=%f, Desired=%f, State=%f, Count=%f, Unmodified=%f\n",
		        GetInfo(type)->GetDesireFunctions()->Name, sorts[i].Desire, DesireFunctionMinimum[type],
		        DesireFunctionMaximum[type], VillagerStateAmount[type], VillagerStateCount[type], Desire[type]);
		GGlobal::Global.debug.SetMessage(text);
	}
}
#endif

GTownDesireInfo* TownDesire::GetInfo(unsigned long desire) const
{
	return &GTownDesireInfo::GetInfo()[desire];
}

#ifndef VERSION_BW1W100
bool32_t TownDesire::IsAnyDesireShowing()
{
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		if (GetTotalDesire(i) > GetInfo(i)->ShowsAfterPercent)
		{
			return true;
		}
	}
	return false;
}
#endif

bool32_t TownDesire::CheckVillagerNeededForTownDesire(Villager* villager, float trigger)
{
	if (trigger == 0.0f)
	{
		trigger = 0.001f;
	}
	bool32_t isChild = villager->IsChild();
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		GTownDesireInfo* info = sorts[i].GetInfo();
		float            threshold = min(info->DesireTriggersVillagerAction + trigger, 1.0f);
		if ((isChild && !info->GetDesireFunctions()->AllowChildren) ||
		    info->GetDesireFunctions()->CheckSatisfyDesire == NULL)
		{
			continue;
		}
		if (GetTemporaryDesireVillagerModification(static_cast<TOWN_DESIRE_INFO>(i)) * sorts[i].Desire <= threshold)
		{
			return false;
		}
		if ((villager->*info->GetDesireFunctions()->CheckSatisfyDesire)() == true)
		{
			return true;
		}
	}
	return false;
}

int TownDesire::QSortCompare(const void* a, const void* b)
{
	const DesireSort* first = (const DesireSort*)a;
	const DesireSort* second = (const DesireSort*)b;
	if (first->Desire < second->Desire)
	{
		return 1;
	}
	if (first->Desire == second->Desire)
	{
		return 0;
	}
	return -1;
}

void TownDesire::SortDesires()
{
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		sorts[i].Modifier = DesireCheat[i] + DesireBoost[i];
		sorts[i].Desire = Desire[i] + DesireCheat[i] + DesireBoost[i];
		sorts[i].Type = (TOWN_DESIRE_INFO)i;
	}
	qsort(sorts, TOWN_DESIRE_INFO_LAST, sizeof(DesireSort), QSortCompare);
}

void TownDesire::SortRawDesires()
{
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		sorts2[i].Modifier = DesireCheat[i];
		sorts2[i].Desire = RawDesire[i] + DesireBoost[i] + DesireCheat[i];
		sorts2[i].Type = (TOWN_DESIRE_INFO)i;
	}
	qsort(sorts2, TOWN_DESIRE_INFO_LAST, sizeof(DesireSort), QSortCompare);
}

#ifndef VERSION_BW1W100
GTownDesireInfo* TownDesire::GetMostSignificantBirthDesire(float minimum)
{
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		if (sorts[i].Desire >= minimum)
		{
			GTownDesireInfo* info = GetInfo(sorts[i].Type);
			if (info->AssociatedVillagerBirth[0] != VILLAGER_BASIC_INFO_NONE)
			{
				return info;
			}
		}
	}
	return NULL;
}

GTownDesireInfo* TownDesire::GetOtherBirthDesire(VILLAGER_BASIC_INFO excluded)
{
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		if (sorts[i].Desire >= 0.0)
		{
			GTownDesireInfo* info = GetInfo(sorts[i].Type);
			if (info->AssociatedVillagerBirth[0] != VILLAGER_BASIC_INFO_NONE &&
			    info->AssociatedVillagerBirth[0] != excluded)
			{
				return info;
			}
		}
	}
	return NULL;
}
#endif

float TownDesire::GetDesireVillagerModification(TOWN_DESIRE_INFO desire)
{
	DesireFunctions* functions = GetInfo(desire)->GetDesireFunctions();
	return (town->*functions->GetVillagerModification)(desire);
}

float Town::FoodGetDesireVillagerModification(TOWN_DESIRE_INFO desire_type)
{
	const GVillagerInfo& farmerInfo = GVillagerInfo::GetInfo()[VILLAGER_INFO_AFRICAN_FARMER_MALE];
	const float          supplyBias = 0.0001f;
	float availableFood = farmerInfo.MaxFoodCarried * desire.VillagerStateAmount[desire_type] + supplyBias;
	availableFood +=
		GetStoragePit() != NULL ? static_cast<float>(GetStoragePit()->GetResource(RESOURCE_TYPE_FOOD)) : 0.0f;
	float suppliedFraction = availableFood / (CalculateFoodNeededForWholeTown() + supplyBias);
	return 1.0f - min(1.0f, suppliedFraction);
}

float Town::WoodGetDesireVillagerModification(TOWN_DESIRE_INFO desire_type)
{
	const GVillagerInfo& farmerInfo = GVillagerInfo::GetInfo()[VILLAGER_INFO_AFRICAN_FARMER_MALE];
	const float          supplyBias = 0.0001f;
	float availableWood = farmerInfo.MaxWoodCarried * desire.VillagerStateAmount[desire_type] + supplyBias;
	availableWood +=
		GetStoragePit() != NULL ? static_cast<float>(GetStoragePit()->GetResource(RESOURCE_TYPE_WOOD)) : 0.0f;
	float suppliedFraction = availableWood / (CalculateMaximumWoodNeededForWholeTown() + supplyBias);
	return 1.0f - min(1.0f, suppliedFraction);
}

float Town::BuildGetDesireVillagerModification(TOWN_DESIRE_INFO)
{
	const float workerCountBias = 0.0001f;
	float       workers = workerCountBias;
	float       maximumWorkers = workerCountBias;
	for (LHLinkedNode<BuildingSite*>* node = BuildingSiteList.GetStart(); node != NULL; node = node->next.Get())
	{
		workers += static_cast<float>(node->payload->BuildingWorkerCount);
		maximumWorkers += static_cast<float>(node->payload->GetMaxVillagersNeededToBuild());
	}
	const float occupiedWorkerFraction = workers / maximumWorkers;
	return 1.0f - min(1.0f, occupiedWorkerFraction);
}

float Town::DefaultGetDesireVillagerModification(TOWN_DESIRE_INFO desire_type)
{
	const double populationBias = 0.00001;
	const float  population = static_cast<float>(GetPopulation() + populationBias);
	float        ratio = desire.VillagerStateAmount[desire_type] / population;
	return 1.0f - min(1.0f, ratio);
}

float TownDesire::GetTemporaryDesireVillagerModification(TOWN_DESIRE_INFO desire)
{
	float population = town->stats.NumAdults + town->stats.NumChildren + 0.00001;
	float ratio = max(0.0f, VillagerStateAmount[desire] - PreviousVillagerStateAmount[desire]) / population;
	return 1.0f - min(1.0f, ratio);
}

GTownDesireInfo* DesireSort::GetInfo() const
{
	return &GTownDesireInfo::GetInfo()[Type];
}

DesireFunctions* GTownDesireInfo::GetDesireFunctions() const
{
	return &DesireFunctions::GetInfo()[this - GTownDesireInfo::GetInfo()];
}

#ifndef VERSION_BW1W100
TOWN_DESIRE_INFO& operator++(TOWN_DESIRE_INFO& desire)
{
	return desire = (TOWN_DESIRE_INFO)(desire + 1);
}

TOWN_DESIRE_INFO& operator++(TOWN_DESIRE_INFO& desire, int)
{
	return desire = (TOWN_DESIRE_INFO)(desire + 1);
}
#endif

DesireSort* TownDesire::GetSortedDesire(uint32_t index)
{
	return &sorts[index];
}

#ifndef VERSION_BW1W100
float TownDesire::GetBeliefChange(unsigned long desire)
{
	float totalDesire = GetTotalDesire(desire);
	if (totalDesire < GetInfo(desire)->DesireValueGreaterCausesDecayInBelief)
	{
		return (GetInfo(desire)->DesireValueGreaterCausesDecayInBelief - totalDesire) *
		       GetInfo(desire)->DesireToBeliefScale;
	}
	return -(totalDesire * GetInfo(desire)->DesireToBeliefScale);
}
#endif

float TownDesire::GetDesireSignificanceToVillager(TOWN_DESIRE_INFO desire)
{
	float significance =
		Desire[desire] + DesireCheat[desire] + DesireBoost[desire] - GetInfo(desire)->DesireTriggersVillagerAction;
	return max(significance, 0.0f);
}

#ifndef VERSION_BW1W100
int TownDesire::IsVillagerJob(unsigned long desire)
{
	return DesireFunctions::GetInfo()[desire].VillagerJob;
}
#endif

float TownDesire::GetAlignmentChange()
{
	float alignmentChange = 0.0f;
	for (unsigned long desireIndex = 0; desireIndex < TOWN_DESIRE_INFO_LAST; ++desireIndex)
	{
		float combinedDesire = DesireCheat[desireIndex] + Desire[desireIndex] + DesireBoost[desireIndex];
		if (combinedDesire > GetInfo(desireIndex)->DesireAffectsAlignmentAfter)
		{
			++AlignmentChangeCount[desireIndex];
			float elapsedFraction = min(1.0f, static_cast<float>(AlignmentChangeCount[desireIndex]) /
			                                      static_cast<float>(GetInfo(desireIndex)->MaxTimeForAlignmentChange));
			float alignmentProgress = POWER(elapsedFraction, 3);
			unsigned long totalPopulation = 0;
			for (GPlayer* player = GGame::g_game->GetNextActivePlayerAndNeutral(NULL); player != NULL;
			     player = GGame::g_game->GetNextActivePlayerAndNeutral(player))
			{
				totalPopulation += player->GetTotalPopulation();
			}
			if (totalPopulation == 0)
			{
				continue;
			}
			float populationShare =
				static_cast<float>(static_cast<double>(town->GetPopulation()) / static_cast<double>(totalPopulation));
			float desireAlignmentChange = alignmentProgress * GetInfo(desireIndex)->HowImportantDesireIsToAlignment *
			                              populationShare * combinedDesire;
			CAlignmentHistory::History.Add(town, static_cast<TOWN_DESIRE_INFO>(desireIndex), desireAlignmentChange);
			alignmentChange += desireAlignmentChange;
		}
		else if (AlignmentChangeCount[desireIndex] != 0)
		{
			--AlignmentChangeCount[desireIndex];
		}
	}
	CLAMP(alignmentChange, -1.0f, 1.0f);
	return alignmentChange * town->GetInfo()->DesireAlignmentScale;
}

#ifndef VERSION_BW1W100
bool32_t TownDesire::HasWorshipSiteSlot(unsigned long desire)
{
	return GetInfo(desire)->WorshipSiteSlot >= 0;
}

TOWN_DESIRE_INFO TownDesire::GetMostSignificantWorshipSiteDesire(float& amount)
{
	amount = 0.0f;
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		if (HasWorshipSiteSlot(sorts[i].Type))
		{
			amount = sorts[i].Desire;
			return sorts[i].Type;
		}
	}
	return TOWN_DESIRE_INFO_NONE;
}
#endif

TownDesireFlags::TownDesireFlags(Town* town, const MapCoords& coords, TOWN_DESIRE_INFO type, unsigned long slot,
                                 MESH_LIST mesh)
	: Object(coords, GPrayerSiteInfo::GetInfo())
{
	DesireType = type;
	Slot = slot;
	Mesh = mesh;
	SetScale(GetDesireInfo()->WorshipSiteScale);
	ParentTown = town;
	HeightZoomer.SetPosition(0.0f);
}

TownDesireFlags::~TownDesireFlags()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
}

void TownDesireFlags::ToBeDeleted(bool32_t delete_now)
{
	Object::ToBeDeleted(delete_now);
}

bool TownDesireFlags::InteractsWithPhysicsObjects()
{
	return false;
}

uint32_t TownDesireFlags::Process()
{
	Desire = 0.0f;
	return true;
}

void TownDesireFlags::Draw()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->SnowLevelScale = 45;
		Game3dObject->MaxSnowLevel = 45;
	}
	if (IsShowing())
	{
		Desire = min(Desire, 1.0f);
		HeightZoomer.SetDestination(Desire, 1.0f);
		HeightZoomer.Update((int)LH3DTech::g_game_time_inc / 1000.0f);
		float     height = HeightZoomer.GetCurrentValue();
		MapCoords coords = Pos;
		coords.SetAltitude(coords.GetAltitude() + height * 4.4f);
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
		LHPoint toCamera;
		GGame::g_game->GetCamera()->GetPosition(toCamera);
		toCamera -= point;
		SetPositionOnMap(Game3dObject, coords, atan2f(toCamera.z, toCamera.x) + HALF_PI_F, 1.0f);
		LH3DIsland::GetColorAndSpecularWithFog(&Game3dObject->matrix.GetPos(), &Game3dObject->color,
		                                       &Game3dObject->specular);
		float growHeight = (1.0f - GetDesireInfo()->ShowsAfterPercent) / 5.0f;
		if (height < growHeight)
		{
			float scale =
				(height - GetDesireInfo()->ShowsAfterPercent) / (growHeight - GetDesireInfo()->ShowsAfterPercent);
			LHMatrix matrix = Game3dObject->matrix;
			Game3dObject->matrix.ScaleMatrixOnly(scale);
			Game3dObject->AddForDrawing(this);
			Game3dObject->matrix = matrix;
			return;
		}
		Game3dObject->AddForDrawing(this);
	}
	else
	{
		HeightZoomer.SetPosition(Desire);
	}
}

bool32_t TownDesireFlags::IsShowing()
{
	StoragePit* storagePit = ParentTown->GetStoragePit();
	if (storagePit != NULL && storagePit->IsAvailable() && storagePit->IsFunctional() &&
	    HeightZoomer.GetCurrentValue() >= GetDesireInfo()->ShowsAfterPercent)
	{
		return true;
	}
	return false;
}

GTownDesireInfo* TownDesireFlags::GetDesireInfo() const
{
	return &GTownDesireInfo::GetInfo()[DesireType];
}

void TownDesireFlags::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::CallVirtualFunctionsForCreation(coords);
	Game3dObject->SetCastDynamicShadow(false);
}

bool32_t TownDesireFlags::CreatureMustAvoid(Creature*)
{
	return false;
}

TownDesireFlags* TownDesireFlags::Create(Town* town, TOWN_DESIRE_INFO type, unsigned long slot)
{
	MapCoords        coords = town->GetTownNeedsPos(slot);
	TownDesireFlags* flags =
		NEW(1017) TownDesireFlags(town, coords, type, slot, GTownDesireInfo::GetInfo()[type].WorshipSiteMesh);
	if (flags != NULL)
	{
		flags->CallVirtualFunctionsForCreation(coords);
		Game3DObject* object = flags->Game3dObject;
		LHPoint       point;
		GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
		object->LH3DObject::SetPosition(point, 0.0f, 1.0f);
		return flags;
	}
	return NULL;
}

HELP_TEXT TownDesireFlags::GetQueryFirstEnumText()
{
	return GetDesireInfo()->HelpStartEnum;
}

HELP_TEXT TownDesireFlags::GetQueryLastEnumText()
{
	return GetDesireInfo()->HelpEndEnum;
}

unsigned long TownDesireFlags::GetQueryStatEnumText()
{
	return GetDesireInfo()->HelpStatEnum;
}

uint32_t TownDesireFlags::GetFOVHelpMessageSet()
{
	return GetDesireInfo()->HelpMessage;
}

uint32_t TownDesireFlags::GetFOVHelpCondition()
{
	return GetDesireInfo()->HelpCondition;
}

bool32_t TownDesireFlags::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WritePtr((GameThing*)ParentTown.Get());
		file.WriteIt(Slot);
		file.WriteIt(Desire);
		file.WriteIt(DesireType);
		file.WriteIt(Mesh);
		return true;
	}
	return false;
}

bool32_t TownDesireFlags::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadPtr((GameThing**)&ParentTown);
		file.ReadIt(Slot);
		file.ReadIt(Desire);
		file.ReadIt(DesireType);
		file.ReadIt(Mesh);
		return true;
	}
	return false;
}

float TownDesire::CalculateAverageTownNeeds()
{
	float needs = (RawDesire[TOWN_DESIRE_INFO_FOR_FOOD] + RawDesire[TOWN_DESIRE_INFO_FOR_WOOD] +
	               RawDesire[TOWN_DESIRE_INFO_FOR_PROTECTION] + RawDesire[TOWN_DESIRE_INFO_FOR_MERCY] +
	               RawDesire[TOWN_DESIRE_INFO_FOR_ABODES] + RawDesire[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] +
	               RawDesire[TOWN_DESIRE_INFO_FOR_SUPPLY_WORSHIP] + RawDesire[TOWN_DESIRE_INFO_TO_BUILD] +
	               RawDesire[TOWN_DESIRE_INFO_TO_REPAIR] + RawDesire[TOWN_DESIRE_INFO_TO_SUPPLY_WORKSHOP]) /
	              5.0f;
	if (needs < 0.0f)
	{
		return 0.0f;
	}
	if (needs > 1.0f)
	{
		return 1.0f;
	}
	return needs;
}

uint32_t TownDesire::SaveObject(LHOSFile& file, const MapCoords&)
{
	char           commandText[200];
	const uint32_t townId = town->ID;
	for (uint32_t desireIndex = 0; desireIndex < TOWN_DESIRE_INFO_LAST; desireIndex++)
	{
		if (DesireBoost[desireIndex] == 0.0f)
		{
			continue;
		}
		const char* desireName = DesireFunctions::GetInfo()[desireIndex].Name;
		sprintf(commandText, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_TOWN_DESIRE_BOOST), townId, desireName,
		        DesireBoost[desireIndex]);
		GSetup::WriteToFile(this, file, commandText, strlen(commandText));
	}
	return true;
}

int TownDesire::GetDesireFromText(char* desireName)
{
	int desireIndex = 0;
	for (const DesireFunctions* entry = DesireFunctions::GetInfo();
	     entry < &DesireFunctions::GetInfo()[TOWN_DESIRE_INFO_LAST]; ++entry)
	{
		if (_stricmp(desireName, entry->Name) == 0)
		{
			return desireIndex;
		}
		++desireIndex;
	}
	return TOWN_DESIRE_INFO_NONE;
}

HELP_TEXT TownDesireFlags::GetToolTipForFlagDesire()
{
	switch (DesireType)
	{
	case TOWN_DESIRE_INFO_FOR_FOOD:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_FOOD_DESIRE);
	case TOWN_DESIRE_INFO_FOR_WOOD:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_WOOD_DESIRE);
	case TOWN_DESIRE_INFO_FOR_ABODES:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_EXPANSION_DESIRE);
	case TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_CIVIC_BUILDING_DESIRE);
	case TOWN_DESIRE_INFO_FOR_PROTECTION:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_PROTECTION_DESIRE);
	case TOWN_DESIRE_INFO_FOR_MERCY:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_MERCY_DESIRE);
	case TOWN_DESIRE_INFO_FOR_CHILDREN:
		return static_cast<HELP_TEXT>(HELP_TEXT_TOOLTIP_CHILDREN_DESIRE);
	}
	return HELP_TEXT_NONE;
}
