#include "Rand.h"

#include <Lionhead/LHLib/ver5.0/LHRand.h>

#include "Data.h"
#include "Game.h"

uint32_t GRand::GameRand(uint32_t max, const char* src_file, uint32_t src_line)
{
	return GGame::g_game->data.Rand(max, src_file, src_line);
}

float GRand::GameFloatRand(float scale, const char* src_file, uint32_t src_line)
{
	if (scale == 0.0f)
		return 0.0f;
	return GGame::g_game->data.FloatRand(scale, src_file, src_line);
}

inline uint32_t GData::LocalRand(long max)
{
	if (max == 0)
		return 0;
	return LHRand(max, LocalRandSeed);
}

uint32_t GRand::LocalRand(long max)
{
	return GGame::g_game->data.LocalRand(max);
}

float GRand::LocalFloatRand(float scale)
{
	if (scale == 0.0f)
		return 0.0f;
	return GGame::g_game->data.LocalRand(GDATA_FLOAT_RAND_RANGE) * scale * (1.0f / GDATA_FLOAT_RAND_RANGE);
}
