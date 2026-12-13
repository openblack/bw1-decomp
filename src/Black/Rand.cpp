#include "Rand.h"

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
