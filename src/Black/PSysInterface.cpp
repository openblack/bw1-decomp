#include "GameTimeConstants.h"
#include "PSysInterface.h"

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For GGame */
#include "JPSysInterface.h"  /* For GJPSysInterface */
#include "PSysGlobal.h"      /* For PSysGlobal */

// BW1W120 0068e8f0 BW1M119 014191c0
void __stdcall GJLightningForkCallback(LH3DStorm* storm, LHPoint& pos, float radius);

uint32_t PSysInterface::PSysCheckSum;

void __stdcall GJLightningForkCallback(LH3DStorm* storm, LHPoint& pos, float radius)
{
	PSysGlobal::AddLightningStrike(pos, radius);
}

PSysInterface* PSysInterface::Create(Spell* spell, PARTICLE_TYPE particle_type, const LHPoint& position,
                                     const LHPoint& velocity, float strength, NET_GAME_TYPE game_type)
{
	return GJPSysInterface::Create(spell, particle_type, position, velocity, strength, game_type);
}

void PSysGlobal::StopAVISequence(SCRIPT_AVI_SEQUENCE sequence)
{
	if (sequence == SCRIPT_AVI_SEQUENCE_FALLING)
	{
		GGame::g_game->EndFallingSpellVideo();
	}
}
