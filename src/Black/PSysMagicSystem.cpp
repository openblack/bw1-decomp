#include "GameTimeConstants.h"
#include "PSysModifiers.h"
#include "PSysRules.h"
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include "PlayerSymbolSprite.h"
#include "PSysInterface.h"
#include "PSysProcessInfo.h"
#include "TownCentre.h"

uint32_t UR_LightSheetOnObject::AtomData::GetSaveType()
{
	return GAME_THING_TYPE_UR_LIGHT_SHEET_ON_OBJECT_ATOM_DATA;
}

uint32_t UR_VolFXOnObject::AtomData::GetSaveType()
{
	return GAME_THING_TYPE_UR_VOL_FX_ON_OBJECT_ATOM_DATA;
}

char* UR_LightSheetOnObject::AtomData::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

char* UR_VolFXOnObject::AtomData::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

void TownCentre::CreatePSys()
{
	if (psys != NULL)
	{
		delete psys;
		psys = NULL;
	}
	psys = PSysInterface::Create(NULL, PARTICLE_TYPE_TOWN_BELIEF, LHPoint(0.0f, 0.0f, 0.0f), LHPoint(0.0f, 0.0f, 0.0f),
	                             1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
	if (psys != NULL)
	{
		psys->AddTarget(this);
	}
	ProcessPSys();
}

void TownCentre::ProcessPSys()
{
	if (psys != NULL)
	{
		PSysProcessInfo info;
		psys->Process(info);
	}
}

void PlayerSymbolSprite::Release()
{
	delete this;
}

void PlayerSymbolSprite::SetScale(float scale)
{
	Halo->Size = scale * PLAYER_SYMBOL_HALO_SCALE;
	Symbol->Size = scale;
}

void PlayerSymbolSprite::SetPos(const LHPoint& pos)
{
	Symbol->pos = pos;
	Halo->pos = Symbol->pos;
}
