#include "RandomBuildingPlacement.h"

#include <math.h>
#include <stdio.h>
#include <windows.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LHFile/ver3.0/LHDir.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "Citadel.h"
#include "CitadelHeartInfo.h"
#include "Climate.h"
#include "ClimateInfo.h"
#include "Field.h"
#include "FieldTypeInfo.h"
#include "FishFarm.h"
#include "FishFarmInfo.h"
#include "Game.h"
#include "MapCoordsMeters.h"
#include "MobileStatic.h"
#include "MobileStaticInfo.h"
#include "OneOffSpellSeed.h"
#include "Player.h"
#include "Rand.h"
#include "RandomBuildingPlacementDefence.h"
#include "Rock.h"
#include "Setup.h"
#include "SetupGameData.h"
#include "Town.h"
#include "TownCentre.h"
#include "TribeInfo.h"
#include "WorshipSite.h"

SPELL_SEED_TYPE RandomBuildingPlacement::TownSpells[RANDOM_BUILDING_PLACEMENT_TOWN_SPELLS] = {
	SPELL_SEED_TYPE_WATER, //
	SPELL_SEED_TYPE_WOOD,  //
	SPELL_SEED_TYPE_HEAL,  //
	SPELL_SEED_TYPE_FOOD,  //
};

SPELL_SEED_TYPE RandomBuildingPlacement::TribeSpells[TRIBE_TYPE_LAST][RANDOM_BUILDING_PLACEMENT_TRIBE_SPELLS] = {
	{SPELL_SEED_TYPE_PHYSICAL_SHIELD, SPELL_SEED_TYPE_FIRE, SPELL_SEED_TYPE_LIGHTNING_BOLT}, //
	{SPELL_SEED_TYPE_SHIELD, SPELL_SEED_TYPE_STORM, SPELL_SEED_TYPE_LIGHTNING_BOLT},         //
	{SPELL_SEED_TYPE_STORM, SPELL_SEED_TYPE_WATER, SPELL_SEED_TYPE_FIRE},                    //
	{SPELL_SEED_TYPE_HEAL, SPELL_SEED_TYPE_NATURE, SPELL_SEED_TYPE_STORM},                   //
	{SPELL_SEED_TYPE_SHIELD, SPELL_SEED_TYPE_FIRE, SPELL_SEED_TYPE_LIGHTNING_BOLT},          //
	{SPELL_SEED_TYPE_PHYSICAL_SHIELD, SPELL_SEED_TYPE_FIRE, SPELL_SEED_TYPE_WATER},          //
	{SPELL_SEED_TYPE_NATURE, SPELL_SEED_TYPE_SHIELD, SPELL_SEED_TYPE_WOOD},                  //
	{SPELL_SEED_TYPE_FOOD, SPELL_SEED_TYPE_FIRE, SPELL_SEED_TYPE_LIGHTNING_BOLT},            //
	{SPELL_SEED_TYPE_WATER, SPELL_SEED_TYPE_FIRE, SPELL_SEED_TYPE_NATURE},                   //
};

// BW1W120 00d4f568 BW1M119 01b46dc0
static MapCoords Origin;

char                       RandomBuildingPlacement::FeatureFileName[0x100];
char                       RandomBuildingPlacement::BrushFileName[0x100];
int                        RandomBuildingPlacement::NumPlayers;
float                      RandomBuildingPlacement::FurthestTownDistance;
LH3DPolygonIsland*         RandomBuildingPlacement::Island;
setupgamedata              setupgamedata::Current;
int                        RandomBuildingPlacement::CentreY;
int                        RandomBuildingPlacement::CentreX;
float                      RandomBuildingPlacement::BrushRadius;
float                      RandomBuildingPlacement::BrushDepth;
float                      RandomBuildingPlacement::BrushWidth;
int                        RandomBuildingPlacement::NextTownID;
LH3DPolygonIsland::SPoint* RandomBuildingPlacement::CurrentPoint;
GPlayer*                   RandomBuildingPlacement::PlacementPlayer;

#ifndef VERSION_BW1W100
float RandomBuildingPlacement::GetSubtendedAngle(float inner_radius, float radius)
{
	float distance = inner_radius + radius;
	float hypotenuse = sqrt(distance * distance + radius * radius);
	return asin(radius / hypotenuse) * 2.0f;
}

void AltitudeRange::Calculate(const MapCoords& centre, float radius)
{
	float count = 0.0f;
	float total = 0.0f;
	Highest = 0.0f;
	Lowest = 255.0f;
	do
	{
		for (float angle = 0.0f; angle < TWO_PI; angle += PI_F / 10.0f)
		{
			MapCoords pos = centre;
			pos.SetMetersX(sin(angle) * radius + pos.MetersX());
			pos.SetMetersZ(cos(angle) * radius + pos.MetersZ());
			float altitude = LH3DIsland::GetAltitude(pos);
			total += altitude;
			count += 1.0f;
			if (altitude > Highest)
			{
				Highest = altitude;
			}
			if (altitude < Lowest)
			{
				Lowest = altitude;
			}
		}
		radius -= 2.0f;
	} while (radius > 0.0f);
	Range = Highest - Lowest;
	Average = total / count;
}

void RandomBuildingPlacement::PlaceAll(int num_players, int towns_per_player)
{
	NumPlayers = num_players;
	CreateCitadels(num_players, towns_per_player);
	if (setupgamedata::Current.RandomTownsAllowed)
	{
		CreateNeutralTowns();
	}
	if (setupgamedata::Current.FishAllowed)
	{
		CreateFishFarms();
	}
	if (setupgamedata::Current.any_one_shot_spell())
	{
		CreateOneShotSpells(5);
	}
	if (setupgamedata::Current.OneShotSpells[SETUP_GAME_DATA_NUM_SPELLS - 1])
	{
		bool      created = false;
		MapCoords centre;
		centre.SetMapX(CentreX);
		centre.SetMapZ(CentreY);
		for (float distance = 0.0f; distance <= 50.0f && !created; distance += 1.0f)
		{
			for (float angle = 0.0f; angle < TWO_PI; angle += PI_F / 50.0f)
			{
				MapCoords pos = centre;
				pos.SetMetersX(cos(angle) * distance + pos.MetersX());
				pos.SetMetersZ(sin(angle) * distance + pos.MetersZ());
				if (!pos.FindNearType(OBJECT_TYPE_MOBILE_STATIC, 4.0f) && !pos.FindNearType(OBJECT_TYPE_ABODE, 4.0f))
				{
					OneOffSpellSeed::Create(pos, SPELL_SEED_TYPE_BEAM_EXPLOSION, POWER_UP_TYPE_NONE, 1.0f);
					created = true;
					break;
				}
			}
		}
		if (!created)
		{
			OneOffSpellSeed::Create(centre, SPELL_SEED_TYPE_BEAM_EXPLOSION, POWER_UP_TYPE_NONE, 1.0f);
		}
	}
}

void RandomBuildingPlacement::CreateClimate(int climate_type)
{
	int maxX = 0;
	int maxZ = 0;
	int minX = LAND_MAP_SIZE;
	int minZ = LAND_MAP_SIZE;
	for (int x = 0; x < LAND_MAP_SIZE; x++)
	{
		for (int z = 0; z < LAND_MAP_SIZE; z++)
		{
			if (!LH3DIsland::IsWater(x, z))
			{
				maxX = max(maxX, x);
				minX = min(minX, x);
				maxZ = max(maxZ, z);
				minZ = min(minZ, z);
			}
		}
	}
	MapCoords centre;
	centre.SetMapX((minX + maxX) >> 1);
	centre.SetMapZ((minZ + maxZ) >> 1);
	LH3DIsland::GetAltitude(centre);
	maxX -= minX;
	maxZ -= minZ;
	float outerRadius = max(maxZ, maxX) * 10.0f;
	GClimate::Create(centre, &GClimateInfo::GetInfo()[climate_type], min(maxZ, maxX) * 10.0f, outerRadius,
	                 (GAME_FLOAT_RAND(235, TWO_PI)), GClimate::NextId);
}

void RandomBuildingPlacement::CreateCitadels(int num_players, int towns_per_player)
{
	MapCoords pos;
	CurrentPoint = Island->Group->Citadels.GetHead();
	CentreX = 0;
	CentreY = 0;
	int i;
	for (i = 0; i < num_players; i++)
	{
		GetCurrentPosition(&pos);
		Citadel::CreateCitadel(pos, GCitadelHeartInfo::GetInfo(), i, (GAME_FLOAT_RAND(248, TWO_PI)), 1.0f);
		CentreX += CurrentPoint->X;
		CentreY += CurrentPoint->Y;
		CurrentPoint = Island->Group->Citadels.FindNext(CurrentPoint);
	}
	CentreX /= num_players;
	CentreY /= num_players;
	CurrentPoint = Island->Group->Towns.GetHead();
	for (i = 0; i < num_players; i++)
	{
		if (setupgamedata::Current.CitadelTowns)
		{
			CreatePlayerTowns(i, towns_per_player);
		}
	}
}

void RandomBuildingPlacement::GetCurrentPosition(MapCoords* position)
{
	position->SetMapX(CurrentPoint->Y);
	position->SetMapZ(CurrentPoint->X);
}

void RandomBuildingPlacement::CreatePlayerTowns(int player_number, int count)
{
	MapCoords  pos;
	TRIBE_TYPE tribeType;
	while ((tribeType = (TRIBE_TYPE)GAME_RAND(266, TRIBE_TYPE_LAST)) == TRIBE_TYPE_AFRICAN)
	{
	}
	char* fileName = LoadRandomBrush(tribeType);
	for (int i = 0; i < count; i++)
	{
		GetCurrentPosition(&pos);
		MapCoords brushCentre;
		brushCentre.SetMetersZ(BrushWidth * 0.5f);
		brushCentre.SetMetersX(BrushDepth * 0.5f);
		pos -= brushCentre;
		PlacementPlayer = GGame::g_game->GetPlayer(player_number);
		GSetup::LoadMapFeaturesForPlayer(fileName, &pos, NULL);
		Town* town = GGame::g_game->GameLists.TownList.FindNext(NULL);
		town->belief.SetBelief(player_number, 4.0f);
		town->belief.Update(town);
		CreateFields(town, 3);
		town->ID = NextTownID;
		NextTownID++;
		CurrentPoint = Island->Group->Towns.FindNext(CurrentPoint);
		while ((tribeType = (TRIBE_TYPE)GAME_RAND(288, TRIBE_TYPE_LAST)) == TRIBE_TYPE_AFRICAN)
		{
		}
		fileName = LoadRandomBrush(tribeType);
		CreateTownResources(town, true);
		RandomBuildingPlacementDefence::Create(town, BrushRadius * 0.9f);
	}
	PlacementPlayer = NULL;
}

void RandomBuildingPlacement::CreateNeutralTowns()
{
	MapCoords  pos;
	TRIBE_TYPE tribeType;
	while ((tribeType = (TRIBE_TYPE)GAME_RAND(302, TRIBE_TYPE_LAST)) == TRIBE_TYPE_AFRICAN)
	{
	}
	char* fileName = LoadRandomBrush(tribeType);
	Town* firstTown = NULL;
	FurthestTownDistance = 0.0f;
	while (CurrentPoint != NULL)
	{
		GetCurrentPosition(&pos);
		MapCoords brushCentre;
		brushCentre.SetMetersZ(BrushWidth * 0.5f);
		brushCentre.SetMetersX(BrushDepth * 0.5f);
		pos -= brushCentre;
		GSetup::LoadMapFeaturesForPlayer(fileName, &pos, NULL);
		Town* town = GGame::g_game->GameLists.TownList.FindNext(NULL);
		if (firstTown == NULL)
		{
			firstTown = town;
		}
		TownCentre* townCentre = GGame::g_game->GameLists.TownCentres.FindNext(NULL);
		town->ID = NextTownID;
		NextTownID++;
		for (int player = 0; player < _PLAYER_NAME_COUNT; player++)
		{
			town->belief.SetBelief(player, 0.0f);
		}
		town->belief.SetBelief(GGame::g_game->GetNeutralPlayer()->GetPlayerNumber(), 0.0f);
		town->belief.Update(town);
		town->town_centre = townCentre;
		townCentre->SetTown(town);
		while ((tribeType = (TRIBE_TYPE)GAME_RAND(326, TRIBE_TYPE_LAST)) == TRIBE_TYPE_AFRICAN)
		{
		}
		fileName = LoadRandomBrush(tribeType);
		float nearestDistance = 10000.0f;
		for (int i = 0; i < NumPlayers; i++)
		{
			Citadel* citadel = GGame::g_game->GetPlayer(i)->GetCitadel();
			nearestDistance = min(citadel->Pos.GetDistance(pos), nearestDistance);
		}
		FurthestTownDistance = max(nearestDistance, FurthestTownDistance);
		RandomBuildingPlacementDefence::Create(town, BrushRadius * 1.2f);
		CurrentPoint = Island->Group->Towns.FindNext(CurrentPoint);
	}
	RandomBuildingPlacementDefence::ProcessAll();
	LHLinkedNode<RandomBuildingPlacementDefence*>* node;
	while ((node = RandomBuildingPlacementDefence::Defences.GetStart()) != NULL)
	{
		RandomBuildingPlacementDefence* defence = node->payload;
		RandomBuildingPlacementDefence::Defences.Remove(defence);
		delete defence;
	}
	Town* town = GGame::g_game->GameLists.TownList.FindNext(NULL);
	while (true)
	{
		CreateTownResources(town, false);
		if (town == firstTown)
		{
			break;
		}
		town = GGame::g_game->GameLists.TownList.FindNext(town);
	}
}

void RandomBuildingPlacement::CreateFishFarms()
{
	for (Town* town = GGame::g_game->GameLists.TownList.FindNext(NULL); town != NULL;
	     town = GGame::g_game->GameLists.TownList.FindNext(town))
	{
		for (float distance = 30.0f; distance < 300.0f; distance += 1.0f)
		{
			for (float angle = 0.0f; angle < TWO_PI; angle += PI_F / 90.0f)
			{
				MapCoords pos = town->Pos;
				pos.SetMetersX(cos(angle) * distance + pos.MetersX());
				pos.SetMetersZ(sin(angle) * distance + pos.MetersZ());
				float yAngle = (GAME_FLOAT_RAND(367, TWO_PI));
				if (GFishFarmInfo::GetInfo()->IsOkToCreateAtPos(pos, yAngle, 1.0f))
				{
					FishFarm::Create(pos, GFishFarmInfo::GetInfo(), town);
					distance = 400.0f;
					break;
				}
			}
		}
	}
}

float RandomBuildingPlacement::GetCitadelDistanceRatio(Town* town)
{
	float nearestDistance = 100000.0f;
	for (int i = 0; i < NumPlayers; i++)
	{
		Citadel* citadel = GGame::g_game->GetPlayer(i)->GetCitadel();
		nearestDistance = min(town->Pos.GetDistance(citadel->Pos), nearestDistance);
	}
	return 1.0f / FurthestTownDistance * nearestDistance;
}

void RandomBuildingPlacement::CreateTownResources(Town* town, bool owned)
{
	float       distanceRatio = GetCitadelDistanceRatio(town);
	TownCentre* townCentre = town->town_centre;
	CreateFields(town, 3);
	if (distanceRatio >= 0.2f && !owned)
	{
		if (distanceRatio < 0.25f)
		{
			if (setupgamedata::Current.RocksAllowed)
			{
				CreateRocks(town, 2);
			}
			else if (setupgamedata::Current.any_spell())
			{
				AddTribeSpells(town, NULL);
			}
		}
		else if (distanceRatio < 0.65f)
		{
			if (setupgamedata::Current.any_spell())
			{
				AddTribeSpells(town, NULL);
			}
			else if (setupgamedata::Current.RocksAllowed)
			{
				CreateRocks(town, 2);
			}
		}
		else if (distanceRatio < 1.0f)
		{
			if (setupgamedata::Current.any_spell())
			{
				AddTribeSpells(town, NULL);
			}
			if (setupgamedata::Current.RocksAllowed)
			{
				CreateRocks(town, 3);
			}
		}
	}
	else
	{
		WorshipSite* site = NULL;
		if (owned && town->GetPlayer() != NULL)
		{
			site = town->GetPlayer()->GetCitadel()->FindOrCreateWorshipSite(town);
			if (!site->IsBuilt())
			{
				site->SetPercentBuilt(1.0f);
			}
		}
		if (setupgamedata::Current.RocksAllowed)
		{
			CreateRocks(town, 3);
		}
		for (int i = 0; i < RANDOM_BUILDING_PLACEMENT_TOWN_SPELLS; i++)
		{
			townCentre->AddSpell(TownSpells[i]);
		}
		if (site != NULL)
		{
			site->AddTownSpells(town);
		}
	}
}

void RandomBuildingPlacement::CreateFields(Town* town, int count)
{
	const MapCoords centre = town->Pos;
	for (float distance = 20.0f; distance <= 200.0f; distance += 1.0f)
	{
		for (float angle = 0.0f; angle <= TWO_PI; angle += PI_F / 20.0f)
		{
			MapCoords pos = centre;
			pos.SetMetersZ(sin(angle) * distance + pos.MetersZ());
			pos.SetMetersX(cos(angle) * distance + pos.MetersX());
			if (!pos.FindNearType(OBJECT_TYPE_MOBILE_STATIC, GFieldTypeInfo::GetInfo()->GetMesh2DRadius(3.0f)) &&
			    !pos.FindNearType(OBJECT_TYPE_ABODE, GFieldTypeInfo::GetInfo()->GetMesh2DRadius(3.0f)) &&
			    !pos.FindNearType(OBJECT_TYPE_FIELD, GFieldTypeInfo::GetInfo()->GetMesh2DRadius(3.0f)))
			{
				Field::Create(pos, GFieldTypeInfo::GetInfo(), town, 0.0f, 1.0f, 0);
				if (count-- == 0)
				{
					return;
				}
			}
		}
	}
}

void RandomBuildingPlacement::CreateRocks(Town* town, int count)
{
	const MapCoords centre = town->Pos;
	for (float distance = 20.0f; distance <= 200.0f; distance += 1.0f)
	{
		for (float angle = 0.0f; angle <= TWO_PI; angle += PI_F / 20.0f)
		{
			MapCoords pos = centre;
			pos.SetMetersZ(sin(angle) * distance + pos.MetersZ());
			pos.SetMetersX(cos(angle) * distance + pos.MetersX());
			const GMobileStaticInfo* info = &GMobileStaticInfo::GetInfo()[MOBILE_STATIC_INFO_BOULDER1_SAND];
			if (!pos.FindNearType(OBJECT_TYPE_MOBILE_STATIC, info->GetMesh2DRadius(2.0f)) &&
			    !pos.FindNearType(OBJECT_TYPE_ABODE, info->GetMesh2DRadius(2.0f)))
			{
				MobileStatic::Create(pos, info, NULL, NULL, 0.0f, 1.0f);
				if (count-- == 0)
				{
					return;
				}
			}
		}
	}
}

void RandomBuildingPlacement::AddTribeSpells(Town* town, WorshipSite* site)
{
	TownCentre* townCentre = town->town_centre;
	int         spell = GAME_RAND(509, RANDOM_BUILDING_PLACEMENT_TRIBE_SPELLS);
	int         numAdded = 0;
	if (!setupgamedata::Current.any_spell_in_list(TribeSpells[town->GetTribe()->GetTribeType()],
	                                              RANDOM_BUILDING_PLACEMENT_TRIBE_SPELLS))
	{
		AddAllowedSpells(town, 2);
	}
	else if (townCentre != NULL)
	{
		if (townCentre->AddSpell(TribeSpells[town->GetTribe()->GetTribeType()][spell]))
		{
			numAdded++;
		}
		spell = (spell + 1) % RANDOM_BUILDING_PLACEMENT_TRIBE_SPELLS;
		if (townCentre->AddSpell(TribeSpells[town->GetTribe()->GetTribeType()][spell]))
		{
			numAdded++;
		}
		if (numAdded != 2)
		{
			spell = (spell + 1) % RANDOM_BUILDING_PLACEMENT_TRIBE_SPELLS;
			townCentre->AddSpell(TribeSpells[town->GetTribe()->GetTribeType()][spell]);
			numAdded++;
			if (numAdded != 2)
			{
				AddAllowedSpells(town, 2 - numAdded);
			}
		}
	}
	if (site != NULL)
	{
		site->AddTownSpells(town);
	}
}

void RandomBuildingPlacement::AddAllowedSpells(Town* town, int count)
{
	TownCentre* townCentre = town->town_centre;
	int         numAdded = 0;
	for (int i = 0; numAdded != count && i != SPELL_SEED_TYPE_LAST + 1; i++)
	{
		if (i < SPELL_SEED_TYPE_FLOCK_FLYING && setupgamedata::Current.Spells[i] &&
		    townCentre->AddSpell((SPELL_SEED_TYPE)i))
		{
			numAdded++;
		}
	}
}

void RandomBuildingPlacement::CreateOneShotSpells(int count)
{
	MapCoords centre;
	MapCoords pos;
	centre.SetMapX(CentreX);
	centre.SetMapZ(CentreY);
	int spell = GAME_RAND(562, SPELL_SEED_TYPE_FLOCK_FLYING);
	for (float distance = NumPlayers * 20, maxDistance = NumPlayers * 20 + 450; distance < maxDistance;
	     distance += 1.0f)
	{
		int tries;
		for (tries = 0; tries <= SPELL_SEED_TYPE_FLOCK_FLYING; tries++)
		{
			if (setupgamedata::Current.OneShotSpells[spell])
			{
				break;
			}
			spell++;
			if (spell == SPELL_SEED_TYPE_FLOCK_FLYING)
			{
				spell = 0;
			}
		}
		if (tries == SPELL_SEED_TYPE_FLOCK_FLYING)
		{
			return;
		}
		for (float turned = 0.0f, angle = (GAME_FLOAT_RAND(579, TWO_PI)); turned <= TWO_PI; turned += PI_F / 45.0f)
		{
			float offsetX = cos(angle) * distance;
			float offsetZ = sin(angle) * distance;
			pos = centre;
			pos.SetMetersX(pos.MetersX() + offsetX);
			pos.SetMetersZ(pos.MetersZ() + offsetZ);
			float altitude = LH3DIsland::GetAltitude(pos);
			if (altitude > 30.0f && altitude < 90.0f && !pos.FindNearType(OBJECT_TYPE_MOBILE_STATIC, 6.0f) &&
			    !pos.FindNearType(OBJECT_TYPE_ABODE, 6.0f))
			{
				OneOffSpellSeed::Create(pos, (SPELL_SEED_TYPE)spell, POWER_UP_TYPE_NONE, 1.0f);
				distance += 30.0f;
				setupgamedata::Current.OneShotSpells[spell] = false;
				if (count-- == 0)
				{
					return;
				}
				break;
			}
		}
	}
}

void RandomBuildingPlacement::CreateRocksBelowSlopes()
{
	for (int x = 0; x < LAND_MAP_SIZE; x++)
	{
		for (int z = 0; z < LAND_MAP_SIZE; z++)
		{
			MapCoords pos;
			pos.SetMapX(x);
			pos.SetMapZ(z);
			float altitude = LH3DIsland::GetAltitude(pos);
			if (altitude > 30.0f && altitude < 50.0f)
			{
				for (float angle = 0.0f; angle < TWO_PI; angle += QUARTER_PI_F)
				{
					MapCoords neighbour = pos;
					neighbour.AddToMapX((short)((float)(cos(angle) * 1.5) + 0.5f));
					neighbour.AddToMapZ((short)((float)(sin(angle) * 1.5) + 0.5f));
					if (LH3DIsland::GetAltitude(neighbour) > altitude + 10.0f &&
					    GMobileStaticInfo::GetInfo()[MOBILE_STATIC_INFO_BOULDER1_SAND].IsOkToCreateAtPos(neighbour,
					                                                                                     0.0f, 1.0f))
					{
						NEW(637)
						Rock(neighbour, &GMobileStaticInfo::GetInfo()[MOBILE_STATIC_INFO_BOULDER1_SAND], NULL, NULL,
						     (GAME_FLOAT_RAND(637, TWO_PI)), GAME_FLOAT_RAND(637, 0.2f) + 0.9f);
						break;
					}
				}
			}
		}
	}
}

char* RandomBuildingPlacement::LoadRandomBrush(TRIBE_TYPE tribe_type)
{
	int      numFiles = 0;
	LHOSFile file;
	LHDir    dir;
	sprintf(BrushFileName, RANDOM_BUILDING_PLACEMENT_BRUSHES_PATH "%s\\%s*.txt",
	        GTribeInfo::GetTribeTextArray()[GTribeInfo::GetInfo()[tribe_type].type],
	        GTribeInfo::GetTribeTextArray()[GTribeInfo::GetInfo()[tribe_type].type]);
	if (file.DirFindFirst(BrushFileName, &dir, FILE_ATTRIBUTE_NORMAL | FILE_ATTRIBUTE_ARCHIVE) == LH_FILE_RESULT_OK)
	{
		numFiles++;
		while (file.DirFindNext(&dir) == LH_FILE_RESULT_OK)
		{
			numFiles++;
		}
		file.DirFindEnd(&dir);
	}
	int number = GAME_RAND(745, numFiles) + 1;
	sprintf(BrushFileName, RANDOM_BUILDING_PLACEMENT_BRUSHES_PATH "%s\\%s_%u.txt",
	        GTribeInfo::GetTribeTextArray()[GTribeInfo::GetInfo()[tribe_type].type],
	        GTribeInfo::GetTribeTextArray()[GTribeInfo::GetInfo()[tribe_type].type], number);
	GSetup::LoadBrushSize(BrushFileName);
	return BrushFileName;
}

char* RandomBuildingPlacement::LoadRandomFeature(const char* name)
{
	int      numFiles = 0;
	LHOSFile file;
	LHDir    dir;
	sprintf(FeatureFileName, RANDOM_BUILDING_PLACEMENT_FEATURES_PATH "%s\\%s*.txt", name, name);
	if (file.DirFindFirst(FeatureFileName, &dir, FILE_ATTRIBUTE_NORMAL | FILE_ATTRIBUTE_ARCHIVE) == LH_FILE_RESULT_OK)
	{
		numFiles++;
		while (file.DirFindNext(&dir) == LH_FILE_RESULT_OK)
		{
			numFiles++;
		}
		file.DirFindEnd(&dir);
	}
	int number = GAME_RAND(768, numFiles) + 1;
	sprintf(FeatureFileName, RANDOM_BUILDING_PLACEMENT_BRUSHES_PATH "%s\\%s_%u.txt", name, name, number);
	sprintf(FeatureFileName, RANDOM_BUILDING_PLACEMENT_FEATURES_PATH "%s\\%s_%u.txt", name, name, number);
	GSetup::LoadBrushSize(FeatureFileName);
	return FeatureFileName;
}
#endif
