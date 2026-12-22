#include "Data.h"

#include <stdio.h> /* For fprintf */

#include <Lionhead/LHLib/ver5.0/LHRand.h>       /* For LHRand */
#include <Lionhead/LHLog/ver4.0/LHDebugStack.h> /* For GetCurrentStackString */

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For GGame */
#include "Global.h"          /* For GGlobal */
#include "ObjectInfo.h"      /* For GObjectInfo */
#include "RankInfo.h"        /* For GRankInfo */
#include "SquadInfo.h"       /* For GSquadInfo */

GData::GData()
{
	int rankValues[GRANK_INFO_COUNT][3] = {{0, 0x10000, 0x10000},
	                                       {0x200, 0x10000, 0x10000},
	                                       {0x600, 0x10000, 0x10000},
	                                       {0x200, 0x20000, 0x10000},
	                                       {0x600, 0x20000, 0x10000}};
	int squadValues[GSQUAD_INFO_COUNT][GSQUAD_INFO_NUM_SLOTS + 1] = {{3, 0, 1, 2}, {5, 0, 1, 2, 3, 4}};
	for (uint32_t i = 0; i < GRANK_INFO_COUNT; i++)
	{
		GRankInfo::GetInfo()[i].field_0x10 = rankValues[i][0];
		GRankInfo::GetInfo()[i].field_0x14 = rankValues[i][1];
		GRankInfo::GetInfo()[i].field_0x18 = rankValues[i][2];
	}
	for (uint32_t j = 0; j < GSQUAD_INFO_COUNT; j++)
	{
		GSquadInfo::GetInfo()[j].field_0x10 = squadValues[j][0];
		for (uint32_t k = 0; k < GSQUAD_INFO_NUM_SLOTS; k++)
			GSquadInfo::GetInfo()[j].field_0x14[k] = squadValues[j][1 + k];
	}
	InteractDesire = 0.0f;
	WorldPopulation = 0;
}

void GGame::SetupDataTables()
{
	for (int i = 0; i < OBJECT_TYPE_LAST; i++)
		GObjectInfo::Definitions[i].type = (OBJECT_TYPE)i;
}

uint32_t GData::Rand(uint32_t max, const char* src_file, uint32_t src_line)
{
	if (GGlobal::Global.debug.LogRand)
	{
		fprintf(GGame::g_game->RandLogFile, "Rand(). Seed %d, GameTurn %d, (%s:%d)\nStack: %s\n", RandSeed, GameTurn,
		        src_file, src_line, GetCurrentStackString());
	}
	if (max == 0)
		return 0;
	return LHRand(max, RandSeed);
}

float GData::FloatRand(float scale, const char* src_file, uint32_t src_line)
{
	if (GGlobal::Global.debug.LogRand)
	{
		fprintf(GGame::g_game->RandLogFile, "FloatRand(). Seed %d, GameTurn %d, (%s:%d)\nStack:%s\n", RandSeed,
		        GameTurn, src_file, src_line, GetCurrentStackString());
	}
	if (scale == 0.0f)
		return 0.0f;
	return LHRand(GDATA_FLOAT_RAND_RANGE, RandSeed) * scale * (1.0f / GDATA_FLOAT_RAND_RANGE);
}

void GData::Reset()
{
	RandSeed = 0;
	LocalRandSeed = 0;
	GameTurn = 0;
	RealGameTurn = 0;
#if defined(VERSION_BW1W130)
	GlovePlayedTurns = 0;
	PlayedTurns = 0;
#endif
	NumCreatedObjects = 0;
	FrameCount = 0;
	InteractDesire = 0.0f;
	WorldPopulation = 0;
}
