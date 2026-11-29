#include "GameTimeConstants.h"
#include "TownDesire.h"
#include "TownDesireFlags.h"
#include "TownDesireInfo.h"
#include "Abode.h"
#include "AlignmentHistory.h"
#include "Artifact.h"
#include "Creche.h"
#include "DesireFunctions.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "Landscape.h"
#include "PlannedMultiMapFixed.h"
#include "Pot.h"
#include "Player.h"
#include "PrayerSiteInfo.h"
#include "Setup.h"
#include "StoragePit.h"
#include "Town.h"
#include "TownCentre.h"
#include "TownInfo.h"
#include "TownSpellIcon.h"
#include "TribeInfo.h"
#include "Utils.h"
#include "VillagerInfo.h"
#include "WorshipSite.h"
#include <stdlib.h>   /* For qsort */
#include <stdio.h>    /* For sprintf */
#include <string.h>   /* For _stricmp, strlen */
#include "SafeDisc.h" /* For SafeDiscMarker, SafeDiscRecord */

#include <windows.h> /* For max, min */

#if defined(VERSION_BW1W100)
static SafeDiscRecord Record = {
	/* Seed */ {{0x17, 0x33, 0x5f, 0x7a, 0x5f, 0x6d, 0x2b, 0x7a, 0x1e, 0x15, 0xca, 0xf4,
                 0xf5, 0x0a, 0x70, 0x6f, 0x5d, 0xcc, 0x7c, 0xe9, 0x73, 0xff, 0xdb, 0x63}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xa4, // runtime value
	/* Unk1 */ {0x65, 0x9a, 0x58, 0xb9, 0x98, 0xf9, 0xd2, 0xce, 0xdb, 0x48, 0x4d, 0xe7, 0xfe, 0xb7, 0xc7, 0xfd,
                0x31, 0x17, 0x42, 0xa4, 0xf6, 0x5b, 0xbc, 0xfa, 0x98, 0xd5, 0x36, 0x62, 0x9b, 0x7b, 0xb1},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x75, 0xda, 0xeb, 0x9c, 0xec, 0xb7, 0x85, 0x62, 0x76, 0xc7, 0x7d, 0x6a, 0x5e, 0x94, 0x03, 0xb5},
	/* ANext */ 0x097b43d3,    // runtime value
	/* BWrapVA */ 0x8443f04a,  // runtime value
	/* CDesc */ 0xfe02c731,    // runtime value
	/* DRuntime */ 0x7997a578, // runtime value
	/* EStatic */ 0xf34bfd3f,
	/* FStatic */ 0x6dab3056,
	/* Cookie */ {0x65, 0x18, 0xbc, 0x2f, 0x7c}, // runtime value
	/* Pad3 */ 0x00,
};
#elif defined(VERSION_BW1W110)
static SafeDiscRecord Record = {
	/* Seed */ {{0x24, 0x69, 0x72, 0x3c, 0x34, 0x76, 0xf3, 0x3c, 0x48, 0xe7, 0x65, 0x78,
                 0x8c, 0x81, 0x24, 0xb5, 0x91, 0xa4, 0xc9, 0xf1, 0xb4, 0x0d, 0x3c, 0x2e}},
	/* Pad0 */ {0x00, 0x00, 0x00, 0x00},
	/* Checksum */ 0xf9, // runtime value
	/* Unk1 */ {0xdf, 0x20, 0xa7, 0x21, 0x49, 0x93, 0xe3, 0x45, 0xa2, 0x15, 0x20, 0x69, 0x1b, 0x78, 0x5c, 0x8c,
                0x84, 0xea, 0x98, 0x50, 0x57, 0x6f, 0xd5, 0x05, 0x56, 0xcf, 0x11, 0x02, 0xf0, 0x1a, 0x4e},
	/* Type */ 0x00000010,
	/* Magic */ 0x419f56e7,
	/* Unk2 */ {0x72, 0x12, 0x21, 0x3e, 0xc3, 0x6b, 0x67, 0xe0, 0x58, 0xc8, 0x72, 0xf8, 0x70, 0x1e, 0x45, 0xe1},
	/* ANext */ 0xe0022488,    // runtime value
	/* BWrapVA */ 0x31143c18,  // runtime value
	/* CDesc */ 0x6e34c8dc,    // runtime value
	/* DRuntime */ 0xaa22949a, // runtime value
	/* EStatic */ 0x00000000,
	/* FStatic */ 0x216624a8,
	/* Cookie */ {0xcc, 0x16, 0x11, 0x60, 0xf0}, // runtime value
	/* Unk3 */ {0x7f, 0x83, 0x9c, 0x1a, 0xad, 0x7a, 0x0c, 0xf1},
};
#endif

GTownDesireInfo GTownDesireInfo::InfoList[TOWN_DESIRE_INFO_LAST];

bool TownDesireFlags::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t TownDesireFlags::CreatureMustAvoid(Creature*)
{
	return false;
}

GBaseInfo* GTownDesireInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = TOWN_DESIRE_INFO_LAST;
	return InfoList;
}

TownDesire::~TownDesire() {}

void TownDesire::Init(Town* town)
{
	this->town = town;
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
		Town& receiver = *town;
		DesireFunctionMinimum[desire] = (receiver.*functions->CalculateActualAmount)();
	}
	if (functions->CalculateDesiredAmount != NULL)
	{
		Town& receiver = *town;
		DesireFunctionMaximum[desire] = (receiver.*functions->CalculateDesiredAmount)();
	}
	Desire[desire] = CallDesireFunction(desire);
	const int signedChecksum = static_cast<int>(Town::CheckSum);
	Town::CheckSum = static_cast<int>(signedChecksum + Desire[desire]);
}

float TownDesire::CallDesireFunction(uint32_t desire)
{
	GetInfo(desire);
	DesireFunctions* functions = GetInfo(desire)->GetDesireFunctions();
	if (functions->CalculateDesire != NULL)
	{
		Town&           receiver = *town;
		const float     baseDesire = (receiver.*functions->CalculateDesire)();
		const ptrdiff_t tribe = town->GetTribe() - GTribeInfo::GetInfo();
		float           desireValue = GetInfo(desire)->TribeMultiplier[tribe];
		desireValue *= baseDesire;
		RawDesire[desire] = desireValue;
		desireValue *= GetDesireVillagerModification((TOWN_DESIRE_INFO)desire);
		CLAMP(desireValue, -1.0f, 1.0f);
		return desireValue;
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

TOWN_DESIRE_INFO TownDesire::GetMostSignificantRawDesire(float minimum)
{
	if (sorts2[0].Desire >= minimum)
	{
		return sorts2[0].Type;
	}
	return TOWN_DESIRE_INFO_NONE;
}

GTownDesireInfo* TownDesire::GetInfo(unsigned long desire) const
{
	return &GTownDesireInfo::GetInfo()[desire];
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

GTownDesireInfo* DesireSort::GetInfo() const
{
	return &GTownDesireInfo::GetInfo()[Type];
}

DesireFunctions* GTownDesireInfo::GetDesireFunctions() const
{
	return &DesireFunctions::GetInfo()[this - GTownDesireInfo::GetInfo()];
}

DesireSort* TownDesire::GetSortedDesire(uint32_t index)
{
	return &sorts[index];
}

float TownDesire::GetDesireSignificanceToVillager(TOWN_DESIRE_INFO desire)
{
	float significance =
		Desire[desire] + DesireCheat[desire] + DesireBoost[desire] - GetInfo(desire)->DesireTriggersVillagerAction;
	return max(significance, 0.0f);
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

uint32_t TownDesireFlags::Process()
{
	Desire = 0.0f;
	return true;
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

HELP_TEXT TownDesireFlags::GetToolTipForFlagDesire()
{
	switch (DesireType)
	{
	case TOWN_DESIRE_INFO_FOR_FOOD:
		return (HELP_TEXT)HELP_TEXT_TOOLTIP_FOOD_DESIRE;
	case TOWN_DESIRE_INFO_FOR_WOOD:
		return (HELP_TEXT)HELP_TEXT_TOOLTIP_WOOD_DESIRE;
	case TOWN_DESIRE_INFO_FOR_ABODES:
		return (HELP_TEXT)HELP_TEXT_TOOLTIP_EXPANSION_DESIRE;
	case TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING:
		return (HELP_TEXT)HELP_TEXT_TOOLTIP_CIVIC_BUILDING_DESIRE;
	case TOWN_DESIRE_INFO_FOR_PROTECTION:
		return (HELP_TEXT)HELP_TEXT_TOOLTIP_PROTECTION_DESIRE;
	case TOWN_DESIRE_INFO_FOR_MERCY:
		return (HELP_TEXT)HELP_TEXT_TOOLTIP_MERCY_DESIRE;
	case TOWN_DESIRE_INFO_FOR_CHILDREN:
		return (HELP_TEXT)HELP_TEXT_TOOLTIP_CHILDREN_DESIRE;
	}
	return HELP_TEXT_NONE;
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

float TownDesire::GetDesireVillagerModification(TOWN_DESIRE_INFO desire)
{
	DesireFunctions* functions = GetInfo(desire)->GetDesireFunctions();
	return (town->*functions->GetVillagerModification)(desire);
}

float Town::FoodGetDesireVillagerModification(TOWN_DESIRE_INFO desire_type)
{
	const float epsilon = 0.0001f;
	float       food = GVillagerInfo::GetInfo()[VILLAGER_INFO_AFRICAN_FARMER_MALE].MaxFoodCarried *
	                       desire.VillagerStateAmount[desire_type] +
	                   epsilon;
	food += GetStoragePit() != NULL ? GetStoragePit()->GetResource(RESOURCE_TYPE_FOOD) : 0.0f;
	float ratio = food / (CalculateFoodNeededForWholeTown() + epsilon);
	return 1.0f - min(1.0f, ratio);
}

float Town::WoodGetDesireVillagerModification(TOWN_DESIRE_INFO desire_type)
{
	const float epsilon = 0.0001f;
	float       wood = GVillagerInfo::GetInfo()[VILLAGER_INFO_AFRICAN_FARMER_MALE].MaxWoodCarried *
	                       desire.VillagerStateAmount[desire_type] +
	                   epsilon;
	wood += GetStoragePit() != NULL ? GetStoragePit()->GetResource(RESOURCE_TYPE_WOOD) : 0.0f;
	float ratio = wood / (CalculateMaximumWoodNeededForWholeTown() + epsilon);
	return 1.0f - min(1.0f, ratio);
}

void Town::ProcessAbodes()
{
	if (GGame::g_game->data.GetGameTurn() % GetInfo()->AbodeProcessIntervalInTurns == 0)
	{
		FOREACH_LH_LIST_HEAD(Abode, abode, AbodeList)
		{
			abode->Process();
#ifndef VERSION_BW1W100
			if (ZeroBaseInfluence)
			{
				continue;
			}
#endif
			influence += abode->GetInfluence();
		}
	}
}

void Town::ProcessSpellIcons()
{
	FOREACH_LH_LIST_HEAD(TownSpellIcon, icon, SpellIconList)
	{
		icon->Process();
	}
}

void Town::Draw()
{
	DrawTownArtifacts();
}

void Town::DrawTownArtifacts()
{
	FOREACH_LH_LIST_HEAD(TownArtifact, artifact, ArtifactList)
	{
		artifact->Draw();
	}
}

void Town::ProcessTownArtifacts()
{
	FOREACH_LH_LIST_HEAD_SAFE(TownArtifact, artifact, ArtifactList)
	{
		artifact->Process();
	}
}

float Town::CalculateInfluence(const MapCoords& pos, int)
{
	float distance = Pos.GetDistance(pos);
	if (distance < GetInfluence())
	{
		return GetInfluence();
	}
	return 0.0f;
}

int Town::CalculateFoodSpareForWorship()
{
	int food = 0;
	if (GetStoragePit() != NULL)
	{
		food = static_cast<int>(static_cast<float>(GetStoragePit()->GetResource(RESOURCE_TYPE_FOOD)) -
		                        stats.FoodReqiredForDinner);
		if (food < 0)
		{
			food = 0;
		}
	}
	return food;
}

int Town::CalculateActualAmountOfFood()
{
	int food = static_cast<int>(stats.TotalFood);
	if (GetStoragePit() != NULL)
	{
		food += GetStoragePit()->GetResource(RESOURCE_TYPE_FOOD);
	}
	else if (TemporaryResourceStorePots[RESOURCE_TYPE_FOOD] != NULL)
	{
		food += TemporaryResourceStorePots[RESOURCE_TYPE_FOOD]->GetResource(RESOURCE_TYPE_FOOD);
	}
	return food;
}

uint32_t Town::CalculateActualAmountForSupplyWorship()
{
	StoragePit* storagePit = GetStoragePit();
	if (storagePit != NULL)
	{
		WorshipSite* site = GetWorshipSite();
		if (site != NULL)
		{
			site->GetWorshipSpeed();
			return static_cast<uint32_t>(static_cast<float>(storagePit->GetResource(RESOURCE_TYPE_FOOD)));
		}
	}
	return 0;
}

uint32_t Town::CalculateDesiredAmountForSupplyWorship()
{
	return GetFoodNeededByWorshipSite();
}

float Town::CalculateFoodNeededForWholeTown()
{
	return GetInfo()->DinnerFoodReserveMultiplier * stats.FoodReqiredForDinner;
}

float Town::CalculateMaximumWoodNeededForWholeTown()
{
	return max(CalculateActualNumberOfBuildings() / GetInfo()->BuildingsPerWoodReserve, 1.0f) *
	       GetInfo()->MaximumWoodReserve;
}

float Town::CalculateMinimumWoodNeededForWholeTown()
{
	return max(CalculateActualNumberOfBuildings() / GetInfo()->BuildingsPerWoodReserve, 1.0f) *
	       GetInfo()->MinimumWoodReserve;
}

uint32_t Town::CalculateActualNumberOfBuildings()
{
	return AbodeList.count;
}

#if !defined(VERSION_BW1W100)
uint32_t Town::CalculateDesiredNumberOfBuildings()
{
	if (NearestTown != NULL)
	{
		uint32_t actualBuildings = CalculateActualNumberOfBuildings();
		uint32_t neighborBuildings = static_cast<Town*>(NearestTown)->CalculateActualNumberOfBuildings();
		if (neighborBuildings > actualBuildings)
		{
			return neighborBuildings;
		}
		return actualBuildings;
	}
	return CalculateActualNumberOfBuildings();
}
#endif

uint32_t Town::CalculateActualNumberOfAbodes()
{
	return stats.NumAbodes;
}

uint32_t Town::CalculateDesiredNumberOfAbodes()
{
	const float capacityBias = 0.001f;
	return (stats.GetAverageAbodeSize() + stats.NumAbodes + capacityBias) /
	       (stats.TotalSpaceLeftInAbodes + capacityBias);
}

uint32_t Town::CalculateActualNumberOfCivicBuildings()
{
	return stats.NumCivicBuildings;
}

uint32_t Town::CalculateDesiredNumberOfCivicBuildings()
{
	return stats.NumPlannedCivicBuildings;
}

float Town::CalculateDesireToSupplyWorkshop()
{
	return 0.0f;
}

float Town::CalculateDesireForSun()
{
	return 0.0f;
}

float Town::CalculateDesireForRain()
{
	return 0.0f;
}

float Town::CalculateDesireForSupplyWorship()
{
	return 0.0f;
}

float Town::CalculateDesireForProtection()
{
	return OtherInteractionTotal;
}

float Town::CalculateDesireForMercy()
{
	return OwnerInteractionTotal;
}

float Town::CalculateDesireForPlaytime()
{
	const uint32_t playtimeStartTurn = 4000;
	if (GetDesire(TOWN_DESIRE_INFO_FOR_FOOD) <
	        desire.GetInfo(TOWN_DESIRE_INFO_FOR_FOOD)->DesireTriggersVillagerAction &&
	    GetDesire(TOWN_DESIRE_INFO_FOR_WOOD) <
	        desire.GetInfo(TOWN_DESIRE_INFO_FOR_WOOD)->DesireTriggersVillagerAction &&
	    GetDesire(TOWN_DESIRE_INFO_FOR_ABODES) <
	        desire.GetInfo(TOWN_DESIRE_INFO_FOR_ABODES)->DesireTriggersVillagerAction &&
	    GetDesire(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING) <
	        desire.GetInfo(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING)->DesireTriggersVillagerAction &&
	    GetDesire(TOWN_DESIRE_INFO_TO_BUILD) <
	        desire.GetInfo(TOWN_DESIRE_INFO_TO_BUILD)->DesireTriggersVillagerAction &&
	    GGame::g_game->data.GetGameTurn() > playtimeStartTurn)
	{
		return 0.1f;
	}
	return 0.0f;
}

float Town::CalculateDesireForChildren()
{
	float need = 1.0f;
	float foodNeed = min(GetRawDesire(TOWN_DESIRE_INFO_FOR_FOOD), 1.0f);
	if (foodNeed > 0.0f)
	{
		need *= 1.0f - foodNeed;
	}
	float childRoom = stats.NumChildren < stats.MaxChildrenInAbodes ? 1.0f : 0.0f;
	float adultRoom = stats.NumAdults < stats.MaxVillagersInAbodes ? 1.0f : 0.5f;
	float protection = max(GetDesire(TOWN_DESIRE_INFO_FOR_PROTECTION), 0.0f);
	float mercy = max(GetDesire(TOWN_DESIRE_INFO_FOR_MERCY), 0.0f);
	float security = (1.0f - mercy) * (1.0f - protection);
	float alignment = GetPlayer() != NULL ? POWER(GetPlayer()->GetAlignmentValue(), 3) * 0.5f : 0.0f;
	need = (1.0f + alignment) * GetTribalPower(TRIBE_TYPE_INDIAN) * security * adultRoom * childRoom * need;
	if (creche == NULL || creche->IsFunctional() != true)
	{
		need *= 0.5f;
	}
	if (need < 0.0f)
	{
		return 0.0f;
	}
	if (need > 1.0f)
	{
		return 1.0f;
	}
	return need;
}

float Town::CalculateDesireForWonder()
{
	float belief = GetBeliefInPlayer(GetPlayer());
	float otherNeeds = GetDesire(TOWN_DESIRE_INFO_FOR_ABODES);
	otherNeeds += GetDesire(TOWN_DESIRE_INFO_FOR_WOOD);
	otherNeeds += GetDesire(TOWN_DESIRE_INFO_FOR_FOOD);
	return (1.0f - min(otherNeeds * 0.5f, 0.5f)) * belief;
}

void Town::ProcessTownEmergency()
{
	if (IsInStateOfEmergency())
	{
		if (LastAttackedTurn == GGame::g_game->data.GetGameTurn())
		{
			SetInStateOfEmergency();
		}
		if (worship_percentage != 0.0f)
		{
			WorshipPercentageBeforeEmergency = worship_percentage;
			SetWorshipPercentage(0.0f);
		}
	}
	else
	{
		StoragePit* storagePit = GetStoragePit();
		TownCentre* centre = GetTownCentre();
		if ((storagePit != NULL && storagePit->IsOnFire()) || (centre != NULL && centre->IsOnFire()))
		{
			SetInStateOfEmergency();
		}
		else
		{
			float previousWorship = WorshipPercentageBeforeEmergency;
			if (previousWorship != 0.0f && worship_percentage == 0.0f)
			{
				SetWorshipPercentage(previousWorship);
			}
			WorshipPercentageBeforeEmergency = 0.0f;
			EmergencyStartTurn = 0;
		}
	}
}

void Town::ProcessTownRepairs()
{
	float                 mostNeeded = 0.0f;
	Abode*                bestAbode = NULL;
	PlannedMultiMapFixed* bestPlanned = NULL;
	for (PlannedMultiMapFixed* planned = PlannedList.Get(); planned != NULL; planned = planned->next.Get())
	{
		if (planned->WasConstructed)
		{
			float need = planned->GetDesireToBeRepaired();
			if (need > mostNeeded)
			{
				mostNeeded = need;
				bestPlanned = planned;
			}
		}
	}
	for (Abode* abode = AbodeList.Get(); abode != NULL; abode = abode->next.Get())
	{
		if (abode->GetBuildingSite() == NULL && !abode->Damaged)
		{
			float need = abode->GetDesireToBeRepaired();
			if (need > mostNeeded)
			{
				mostNeeded = need;
				bestAbode = abode;
			}
		}
	}
	if (bestAbode != NULL)
	{
		bestAbode->Damaged = true;
		AddBuildingSite(bestAbode);
	}
	else if (bestPlanned != NULL)
	{
		AddBuildingSite(bestPlanned);
	}
}

BuildingSite* Town::GetBestRepairBuildingSite()
{
	float         bestDesire = 0.0f;
	BuildingSite* bestSite = NULL;
	for (LHLinkedNode<BuildingSite*>* node = BuildingSiteList.GetStart(); node != NULL; node = node->next.Get())
	{
		BuildingSite* site = node->payload;
		if (site->WasConstructed)
		{
			float desire = site->GetDesireToBeRepaired();
			if (desire > bestDesire)
			{
				bestDesire = desire;
				bestSite = site;
			}
		}
	}
	return bestSite;
}

bool32_t Town::IsInStateOfEmergency()
{
	return EmergencyStartTurn != 0 &&
	       GGame::g_game->data.GetGameTurn() - EmergencyStartTurn < GetInfo()->EmergencyDurationInTurns;
}

float Town::CalculateDesireToBuild()
{
	float need = 0.0f;
	for (LHLinkedNode<BuildingSite*>* node = BuildingSiteList.GetStart(); node != NULL; node = node->next.Get())
	{
		need += node->payload->GetDesireForVillagers();
	}
	return min(1.0f, need);
}

float Town::CalculateDesireToRepair()
{
	float need = 0.0f;
	for (Abode* abode = AbodeList.Get(); abode != NULL; abode = abode->next.Get())
	{
		need += abode->GetDesireToBeRepaired();
	}
	for (PlannedMultiMapFixed* planned = PlannedList.Get(); planned != NULL; planned = planned->next.Get())
	{
		need += planned->GetDesireToBeRepaired();
	}
	return min(1.0f, need);
}

float Town::BuildGetDesireVillagerModification(TOWN_DESIRE_INFO)
{
	float workers = 0.0001f;
	float maximumWorkers = 0.0001f;
	for (LHLinkedNode<BuildingSite*>* node = BuildingSiteList.GetStart(); node != NULL; node = node->next.Get())
	{
		workers += node->payload->BuildingWorkerCount;
		maximumWorkers += node->payload->GetMaxVillagersNeededToBuild();
	}
	float ratio = workers / maximumWorkers;
	return 1.0f - min(1.0f, ratio);
}

float Town::DefaultGetDesireVillagerModification(TOWN_DESIRE_INFO desire_type)
{
	float population = GetPopulation() + 0.00001;
	float ratio = desire.VillagerStateAmount[desire_type] / population;
	return 1.0f - min(1.0f, ratio);
}

float TownDesire::GetTemporaryDesireVillagerModification(TOWN_DESIRE_INFO desire)
{
	float population = town->stats.NumAdults + town->stats.NumChildren + 0.00001;
	float ratio = max(0.0f, VillagerStateAmount[desire] - PreviousVillagerStateAmount[desire]) / population;
	return 1.0f - min(1.0f, ratio);
}

float TownDesire::GetAlignmentChange()
{
	float alignmentChange = 0.0f;
	for (unsigned long i = 0; i < TOWN_DESIRE_INFO_LAST; ++i)
	{
		float desire = DesireCheat[i] + Desire[i] + DesireBoost[i];
		if (desire > GetInfo(i)->DesireAffectsAlignmentAfter)
		{
			++AlignmentChangeCount[i];
			float boundedProgress =
				min(1.0f, (float)AlignmentChangeCount[i] / (float)GetInfo(i)->MaxTimeForAlignmentChange);
			float         progress = POWER(boundedProgress, 3);
			unsigned long population = 0;
			for (GPlayer* player = GGame::g_game->GetNextActivePlayerAndNeutral(NULL); player != NULL;
			     player = GGame::g_game->GetNextActivePlayerAndNeutral(player))
			{
				population += player->GetTotalPopulation();
			}
			if (population != 0)
			{
				float populationShare = (double)town->GetPopulation() / (double)population;
				float change = progress * GetInfo(i)->HowImportantDesireIsToAlignment * populationShare * desire;
				CAlignmentHistory::History.Add(town, (TOWN_DESIRE_INFO)i, change);
				alignmentChange += change;
			}
		}
		else if (AlignmentChangeCount[i] != 0)
		{
			--AlignmentChangeCount[i];
		}
	}
	if (alignmentChange < -1.0f)
	{
		alignmentChange = -1.0f;
	}
	else if (alignmentChange > 1.0f)
	{
		alignmentChange = 1.0f;
	}
	return alignmentChange * town->GetInfo()->DesireAlignmentScale;
}

uint32_t TownDesire::SaveObject(LHOSFile& file, const MapCoords& offset)
{
	char     text[200];
	uint32_t townID = town->ID;
	for (uint32_t i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		if (DesireBoost[i] != 0.0f)
		{
			const char* desireName = DesireFunctions::GetInfo()[i].Name;
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_TOWN_DESIRE_BOOST), townID, desireName,
			        DesireBoost[i]);
			GSetup::WriteToFile(this, file, text, strlen(text));
		}
	}
	return true;
}
